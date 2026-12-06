#pragma once

#include "gran/utils/color.hpp"

#include <string>
#include <vector>

namespace gran::ui
{
    struct Node;
    struct GaugeRange { float from, to; Color color; std::string label; };
    struct GaugeSpec
    {
        bool radial = false;
        std::string unit;
        std::vector<GaugeRange> ranges;
    };
    const GaugeRange* gaugeRange(const Node& node) noexcept;
    std::string gaugeReading(const Node& node);
}
