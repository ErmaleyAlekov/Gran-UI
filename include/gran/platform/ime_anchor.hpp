#ifndef GRAN_PLATFORM_IME_ANCHOR_HPP
#define GRAN_PLATFORM_IME_ANCHOR_HPP

#include "gran/utils/geometry.hpp"

namespace gran::platform
{
    // Логические координаты клиентской области. Пустой area снимает привязку.
    // Logical client coordinates. An empty area clears the anchor.
    struct ImeAnchor
    {
        Rect area{};
        Vec2 baseline{};
    };
}

#endif
