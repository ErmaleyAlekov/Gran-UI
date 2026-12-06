#include "gran/ui/gauge.hpp"
#include "gran/ui/node.hpp"

namespace gran::ui
{
    const GaugeRange* gaugeRange(const Node& node) noexcept
    {
        if (!node.content.gauge) return nullptr;
        const float value = node.content.value;
        for (const auto& range : node.content.gauge->ranges)
            if (value >= range.from && (value < range.to || (value == range.to && value == node.content.maximum)))
                return &range;
        return nullptr;
    }

    std::string gaugeReading(const Node& node)
    {
        std::string text = numberBoxText(node.content.value);
        if (!node.content.gauge) return text;
        const auto& unit = node.content.gauge->unit;
        if (!unit.empty()) text += " " + unit;
        const auto* range = gaugeRange(node);
        if (range && !range->label.empty()) text += " · " + range->label;
        return text;
    }
}
