#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/code_search.hpp"
#include "gran/markup/form.hpp"

#include "gran/text/grapheme.hpp"

#include <algorithm>

namespace gran::input::internal
{
    std::size_t previousBoundary(const std::string& text, std::size_t position) noexcept
    {
        return gran::text::previousGrapheme(text, position);
    }

    std::size_t nextBoundary(const std::string& text, std::size_t position) noexcept
    {
        return gran::text::nextGrapheme(text, position);
    }

    std::size_t ceilBoundary(const std::string& text, std::size_t position) noexcept
    {
        if (position == 0 || position >= text.size()) return std::min(position, text.size());
        return nextBoundary(text, previousBoundary(text, position));
    }

    std::size_t floorBoundary(const std::string& text, std::size_t position) noexcept
    {
        if (position == 0 || position >= text.size()) return std::min(position, text.size());
        const auto previous = previousBoundary(text, position);
        if (nextBoundary(text, previous) == position) return position;
        return previous;
    }

    // Ширина текста влияет на компоновку (auto-размер), поэтому DIRTY_LAYOUT / The text width affects layout (an auto size), hence DIRTY_LAYOUT
    void textChanged(RouterState& state, ui::Node& input)
    {
        if (input.content.searchPart == ui::SearchPart::QUERY && input.parent && input.parent->content.codeEditor)
        {
            auto& owner = *input.parent;
            if (owner.content.codeMatch.version)
                owner.content.caret = floorBoundary(owner.content.text, owner.content.codeMatch.begin);
            owner.content.codeMatch = {};
            findCodeMatch(owner, false);
        }
        if (input.content.editableCombo)
            ui::syncComboText(input);
        if (input.content.form)
            markup::validateFormField(input);
        ui::markDirty(input, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        // История поля изменилась: команды отмены пересчитывают включённость / The field history changed: the undo commands recompute their enabled state
        state.actions->editingChanged();
        if (input.kind != ui::ElementKind::NUMBER_BOX && !input.content.onChange.empty())
            state.actions->action(input.content.onChange, input);
    }
}
