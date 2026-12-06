#include "gran/a11y/scroll.hpp"

#include <algorithm>
#include <cmath>

namespace gran::a11y
{
    ScrollAxis scrollAxis(const ui::Node& node, bool vertical) noexcept
    {
        ScrollAxis axis;
        if (node.kind != ui::ElementKind::SCROLL || node.children.empty()) return axis;
        const auto direction = node.content.direction;
        if (direction == (vertical ? ui::ScrollDirection::HORIZONTAL : ui::ScrollDirection::VERTICAL)) return axis;
        const auto viewport = rectDeflate(rectDeflate(node.layout.frame, node.computed.borderWidth), node.computed.padding);
        axis.viewport = vertical ? viewport.height : viewport.width;
        if (axis.viewport <= 0.0) return {};
        const double content = vertical ? node.layout.contentSize.height : node.layout.contentSize.width;
        axis.range = std::max(0.0, content - axis.viewport);
        axis.offset = std::clamp<double>(vertical ? node.layout.scrollOffset.y : node.layout.scrollOffset.x, 0.0, axis.range);
        return axis;
    }

    namespace
    {
        // Обе оси проверяются до изменения узла / Validate both axes before changing the node.
        bool updateAxis(const ScrollAxis& axis, double amount, bool relative, float& offset) noexcept
        {
            if (amount == (relative ? 0.0 : -1.0)) return true;
            if (!std::isfinite(amount) || axis.range <= 0.0) return false;
            if (relative && (std::floor(amount) != amount || std::abs(amount) > 2.0)) return false;
            if (!relative && (amount < 0.0 || amount > 100.0)) return false;
            const double step = std::abs(amount) == 2.0 ? axis.viewport : std::min(40.0, axis.viewport);
            const double next = relative ? axis.offset + std::copysign(step, amount) : axis.range * amount / 100.0;
            offset = static_cast<float>(std::clamp(next, 0.0, axis.range));
            return true;
        }
    }

    bool applyScroll(ui::Node& node, const AccessRequest& request) noexcept
    {
        if (node.kind != ui::ElementKind::SCROLL) return false;
        Vec2 next = node.layout.scrollOffset;
        const bool relative = request.kind == Request::SCROLL_BY;
        if (!updateAxis(scrollAxis(node, false), request.horizontal, relative, next.x)
            || !updateAxis(scrollAxis(node, true), request.vertical, relative, next.y)) return false;
        if (next.x == node.layout.scrollOffset.x && next.y == node.layout.scrollOffset.y) return false;
        node.layout.scrollOffset = next;
        ui::markDirty(node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        return true;
    }
}
