#pragma once

#include "gran/a11y/access_tree.hpp"

namespace gran::a11y
{
    struct ScrollAxis
    {
        double viewport = 0.0;
        double range = 0.0;
        double offset = 0.0;

        double percent() const noexcept { return range > 0.0 ? 100.0 * offset / range : -1.0; }
        double viewPercent() const noexcept { return range > 0.0 ? 100.0 * viewport / (range + viewport) : 100.0; }
    };

    // Геометрия области прокрутки после компоновки / Scroll viewport geometry after layout.
    ScrollAxis scrollAxis(const ui::Node& node, bool vertical) noexcept;
    bool applyScroll(ui::Node& node, const AccessRequest& request) noexcept;
}
