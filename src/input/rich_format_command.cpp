#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/text_history.hpp"
#include "gran/ui/rich_format.hpp"

namespace gran::input::internal
{
    static void recordFormat(ui::Node& input, std::shared_ptr<const ui::RichFormat> next)
    {
        auto& content = input.content;
        auto history = content.history;
        if (!history || history->expectedText != content.text)
        {
            history = std::make_shared<ui::TextHistory>();
            history->expectedText = content.text;
            history->steps.setLimit(FIELD_UNDO_LIMIT);
        }
        const auto restore = [target = history.get(), caret = content.caret, anchor = content.anchor](const auto& format, bool moved)
        {
            auto& field = *target->activeField;
            field.content.richFormat = format;
            field.content.richTypingMoved = moved;
            field.content.caret = caret;
            field.content.anchor = anchor;
            ui::markDirty(field, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        };
        history->steps.push(std::make_unique<undo::ActionStep>(
            [restore, before = content.richFormat, moved = content.richTypingMoved] { restore(before, moved); },
            [restore, next] { restore(next, false); }));
        content.history = std::move(history);
    }

    bool formatSelection(RouterState& state, ui::Node& input, bool bold)
    {
        if (input.kind != ui::ElementKind::TEXT_AREA || !ui::hasSpans(input))
            return false;
        if (input.content.readOnly || !input.content.relevant)
            return true;
        syncEditorRuns(input);
        auto next = ui::toggleRichFormat(input, bold);
        if (!ui::fitsRichLayout(runLengths(input), next.get())) return true;
        if (input.content.undoable) recordFormat(input, next);
        else input.content.history.reset();
        input.content.richFormat = std::move(next);
        input.content.richTypingMoved = false;
        ui::markDirty(input, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        textChanged(state, input);
        return true;
    }
}
