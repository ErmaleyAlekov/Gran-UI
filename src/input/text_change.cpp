#include "gran/input/internal/text_history.hpp"
#include "gran/input/internal/text_cursor.hpp"
#include "gran/utils/utf8.hpp"
#include "gran/ui/rich_format.hpp"

#include <algorithm>
#include <memory>

namespace gran::input::internal
{
    namespace
    {
        // Маска допускает незаконченный префикс. # — цифра, ? — один символ, обратная косая экранирует литерал.
        // A mask accepts an incomplete prefix. # is a digit, ? is one character, backslash escapes a literal.
        bool matchesMask(std::string_view text, std::string_view mask) noexcept
        {
            std::size_t symbol = 0;
            std::size_t token = 0;
            while (symbol < text.size())
            {
                if (token == mask.size())
                    return false;
                char32_t pattern = decodeUtf8(mask, token);
                char32_t value = decodeUtf8(text, symbol);
                if (pattern == '?' || (pattern == '#' && value >= '0' && value <= '9'))
                    continue;
                if (pattern == '#')
                    return false;
                if (pattern == '\\' && token < mask.size())
                    pattern = decodeUtf8(mask, token);
                if (value != pattern)
                    return false;
            }
            return true;
        }

        /*
        ** Шаг пишется до замены: ему нужны каретка и выделение «до». Поле с undo="false" историю не ведёт
        ** (и прежнюю, если атрибут сменили из кода, отпускает).
        **
        ** The step is recorded before the replacement: it needs the caret and the selection "before". A field with undo="false"
        ** keeps no history (and lets the former one go if the attribute was changed from code).
        */
        std::shared_ptr<ui::TextHistory> recordEdit(ui::Node& input, const TextEdit& edit, std::size_t selectedSuffix)
        {
            auto history = input.content.history;

            if (history == nullptr || history->expectedText != input.content.text)
            {
                history = std::make_shared<ui::TextHistory>();
                history->steps.setLimit(FIELD_UNDO_LIMIT);
            }
            std::string removed = input.content.text.substr(edit.from, edit.to - edit.from);
            history->steps.push(std::make_unique<TextStep>(*history, input, edit, std::move(removed), selectedSuffix));
            return history;
        }
    }

    // Границы правки ограничены текстом: вызывающие берут их из каретки и выделения / The edit bounds are clamped by the text: the callers take them from the caret and the selection
    bool applyEdit(RouterState& state, ui::Node& input, const TextEdit& edit, std::size_t selectedSuffix)
    {
        ui::NodeContent& content = input.content;
        std::size_t to = std::min(edit.to, content.text.size());
        std::size_t from = std::min(edit.from, to);

        if (content.readOnly || !content.relevant || (from == to && edit.inserted.empty()))
            return false;
        if (!content.inputMask.empty() && !matchesMask(std::string(content.text).replace(from, to - from, edit.inserted), content.inputMask))
            return false;
        std::vector<std::string> parts;
        TextEdit actual{from, to, edit.inserted, edit.kind};
        if (ui::hasSpans(input))
        {
            syncEditorRuns(input);
            actual.formatAfter = ui::replaceRichFormat(input, from, to, edit.inserted.size());
            const auto lengths = editedRunLengths(input, actual);
            if (!ui::fitsRichLayout(lengths, actual.formatAfter.get())) return false;
            parts = splitRunText(std::string(content.text).replace(from, to - from, edit.inserted), lengths);
        }
        if (content.undoable)
        {
            std::string expected;
            std::shared_ptr<ui::TextHistory> history;
            std::string next = editedText(content, from, to - from, edit.inserted, [&](const std::string& value)
            {
                expected = value;
                history = recordEdit(input, actual, selectedSuffix);
            });
            content.text.swap(next);
            history->expectedText.swap(expected);
            content.history = std::move(history);
        }
        else
        {
            if (content.codeEditor)
                content.text = editedText(content, from, to - from, edit.inserted);
            else
                content.text.replace(from, to - from, edit.inserted);
            content.history.reset();
        }
        commitRuns(input, parts);
        content.richFormat = std::move(actual.formatAfter);
        content.richTypingMoved = false;
        content.caret = from + edit.inserted.size();
        content.anchor = content.caret - std::min(selectedSuffix, edit.inserted.size());
        content.caret = ceilBoundary(content.text, content.caret);
        content.anchor = ceilBoundary(content.text, content.anchor);
        textChanged(state, input);
        return true;
    }

    void breakTyping(ui::Node& node) noexcept
    {
        node.content.richTypingMoved = true;
        if (node.content.history)
            node.content.history->steps.breakMerge();
    }

    // Сверяем байты целиком: внешняя замена может оставить ту же длину / Compare all bytes: an external replacement may leave the length intact
    ui::TextHistory* currentHistory(ui::Node& input)
    {
        ui::TextHistory* history = input.content.history.get();

        if (history != nullptr && history->expectedText != input.content.text)
        {
            input.content.history.reset();
            return nullptr;
        }
        return history;
    }
}
