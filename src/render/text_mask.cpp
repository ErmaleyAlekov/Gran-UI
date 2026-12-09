#include "gran/render/text_engine.hpp"
#include "gran/text/grapheme.hpp"

#include <string_view>

namespace gran::render
{
    // Маска действует только у непустого поля пароля.
    // Only a non-empty password input is masked.
    bool isPasswordMasked(const ui::Node& node) noexcept
    {
        return node.kind == ui::ElementKind::INPUT && node.content.password && !node.content.text.empty();
    }

    // Завершённые графемы до offset, каждая — одна точка / Complete graphemes before offset, one dot each
    std::size_t toDisplayOffset(const ui::Node& node, std::size_t offset) noexcept
    {
        const std::string& text = node.content.text;

        if (!isPasswordMasked(node))
            return offset;
        std::size_t dots = 0;
        for (std::size_t position = 0; position < text.size();)
        {
            position = gran::text::nextGrapheme(text, position);
            if (position > offset) break;
            ++dots;
        }
        return dots * PASSWORD_MASK_BYTES;
    }

    // Байт показа / 3 = номер графемы / A display byte / 3 is the grapheme index
    std::size_t toContentOffset(const ui::Node& node, std::size_t offset) noexcept
    {
        const std::string& text = node.content.text;
        std::size_t dots = offset / PASSWORD_MASK_BYTES;
        std::size_t position = 0;

        if (!isPasswordMasked(node))
            return offset;
        for (std::size_t index = 0; index < dots && position < text.size(); ++index)
            position = gran::text::nextGrapheme(text, position);
        return position;
    }
}
