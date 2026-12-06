#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/code_search.hpp"
#include "gran/markup/form.hpp"

#include <algorithm>

namespace gran::input::internal
{
    namespace
    {
        // Байт продолжения UTF-8 (10xxxxxx) / A UTF-8 continuation byte (10xxxxxx)
        bool isContinuation(char byte) noexcept
        {
            return (static_cast<unsigned char>(byte) & 0xC0) == 0x80;
        }
    }

    // Назад через байты продолжения / Backward through the continuation bytes
    std::size_t previousBoundary(const std::string& text, std::size_t position) noexcept
    {
        position = std::min(position, text.size());
        if (position == 0)
            return 0;
        --position;
        while (position > 0 && isContinuation(text[position]))
            --position;
        return position;
    }

    // Вперёд через байты продолжения / Forward through the continuation bytes
    std::size_t nextBoundary(const std::string& text, std::size_t position) noexcept
    {
        if (position >= text.size())
            return text.size();
        ++position;
        while (position < text.size() && isContinuation(text[position]))
            ++position;
        return position;
    }

    // Ширина текста влияет на компоновку (auto-размер), поэтому DIRTY_LAYOUT / The text width affects layout (an auto size), hence DIRTY_LAYOUT
    void textChanged(RouterState& state, ui::Node& input)
    {
        if (input.content.searchPart == ui::SearchPart::QUERY && input.parent && input.parent->content.codeEditor)
        {
            auto& owner = *input.parent;
            if (owner.content.codeMatch.version) owner.content.caret = std::min(owner.content.codeMatch.begin, owner.content.text.size());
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
