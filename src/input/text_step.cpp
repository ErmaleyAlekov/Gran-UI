#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/text_history.hpp"

#include <algorithm>
#include <stdexcept>
#include <utility>

namespace gran::input::internal
{
    namespace
    {
        // Вид объединения шагов текста (в стеке поля других видов нет) / The text step merge kind (a field stack has no other kinds)
        constexpr int TEXT_MERGE_ID = 1;

        // Замена участка и новое выделение; ширина текста влияет на компоновку / Replacing a part and the new selection; the text width affects layout
        ui::NodeContent& replacePart(ui::TextHistory& history, std::size_t position, const std::string& before,
            const std::string& after, const std::vector<std::size_t>& lengths)
        {
            if (history.activeField == nullptr)
                throw std::logic_error("Text history has no active field");
            ui::Node& field = *history.activeField;
            ui::NodeContent& content = field.content;

            if (position > content.text.size() || before.size() > content.text.size() - position
                || content.text.compare(position, before.size(), before) != 0)
                throw std::logic_error("Text history does not match the active field");
            std::string expected;
            std::string next = editedText(content, position, before.size(), after,
                [&](const std::string& value) { expected = value; });
            if (!lengths.empty() && lengths.size() != runLengths(field).size())
                throw std::logic_error("Rich text history does not match the active field");
            auto parts = splitRunText(next, lengths);
            commitRuns(field, parts);
            content.text.swap(next);
            history.expectedText.swap(expected);
            ui::markDirty(field, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            return content;
        }
    }

    TextStep::TextStep(ui::TextHistory& history, const ui::Node& field, const TextEdit& edit, std::string removed,
        std::size_t selectedSuffix)
        : _history(history), _position(edit.from), _removed(std::move(removed)), _inserted(edit.inserted),
          _caretBefore(field.content.caret), _anchorBefore(field.content.anchor),
          _selectedSuffix(std::min(selectedSuffix, _inserted.size())), _kind(edit.kind),
          _runsBefore(runLengths(field)), _runsAfter(editedRunLengths(field, edit)),
          _formatBefore(field.content.richFormat), _formatAfter(edit.formatAfter),
          _typingMovedBefore(field.content.richTypingMoved), _time(std::chrono::steady_clock::now())
    {
    }

    // Вставленное заменяется удалённым, выделение — как до правки / The inserted part is replaced with the removed one, the selection is as before the edit
    void TextStep::undo()
    {
        auto& content = replacePart(_history, _position, _inserted, _removed, _runsBefore);
        content.caret = _caretBefore;
        content.richFormat = _formatBefore;
        content.richTypingMoved = _typingMovedBefore;
        content.anchor = _anchorBefore;
    }

    // Повтор восстанавливает выделенный суффикс / Redo restores the selected suffix
    void TextStep::redo()
    {
        auto& content = replacePart(_history, _position, _removed, _inserted, _runsAfter);
        content.caret = _position + _inserted.size();
        content.richFormat = _formatAfter;
        content.richTypingMoved = false;
        content.anchor = content.caret - _selectedSuffix;
        content.caret = ceilBoundary(content.text, content.caret);
        content.anchor = ceilBoundary(content.text, content.anchor);
    }

    int TextStep::mergeId() const noexcept
    {
        return TEXT_MERGE_ID;
    }
}
