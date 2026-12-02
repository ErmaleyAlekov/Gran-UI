#include "gran/ui/node.hpp"

#include <algorithm>
#include <limits>
#include <locale>
#include <sstream>
#include <cmath>

namespace gran::ui
{
    // Частичная запись, бесконечность и число вне диапазона оставляют прежнее значение.
    // Partial input, infinity and out-of-range values keep the committed number.
    bool parseNumberBox(const NodeContent& content, float& value)
    {
        std::istringstream input(content.text);
        input.imbue(std::locale::classic());
        return (input >> std::noskipws >> value) && input.eof() && std::isfinite(value)
            && value >= content.minimum && value <= content.maximum;
    }

    float numberBoxDraft(const NodeContent& content)
    {
        float value = 0;
        return parseNumberBox(content, value) ? value : content.value;
    }

    // Обычным дробям хватает семи цифр. Для близких значений сохраняем точность float.
    // Seven digits suffice for common fractions. Preserve float precision for nearby values.
    std::string numberBoxText(float value)
    {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out.precision(7);
        out << value;
        std::istringstream check(out.str());
        check.imbue(std::locale::classic());
        float parsed = 0;
        if ((check >> parsed) && parsed == value)
            return out.str();
        out.str({});
        out.precision(std::numeric_limits<float>::max_digits10);
        out << value;
        return out.str();
    }

    // Внешняя запись заменяет черновик целиком / An external write replaces the entire draft
    bool setNumberBoxValue(Node& node, float value)
    {
        auto& content = node.content;
        if (!std::isfinite(value) || content.minimum > content.maximum)
            return false;
        value = std::min(content.maximum, std::max(content.minimum, value));
        const bool changed = content.value != value;
        content.text = numberBoxText(value);
        content.value = value;
        content.originalNumberText.reset();
        content.history.reset();
        content.caret = content.anchor = content.text.size();
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
        return changed;
    }

    // Одинаковая область для рисования и нажатия / Shared area for painting and hit testing
    Rect numberBoxStrip(const Node& node) noexcept
    {
        Rect strip = rectDeflate(node.layout.frame, node.computed.borderWidth);
        const float width = std::min(strip.width, node.computed.fontSize * 1.5f);
        strip.x += strip.width - width;
        strip.width = width;
        return strip;
    }
}
