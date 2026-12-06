#include "gran/markup/internal/build_context.hpp"
#include "gran/core/i18n.hpp"
#include "gran/style/value_parsers.hpp"
#include "gran/ui/gauge.hpp"
#include "beresta.hpp"

#include <algorithm>
#include <cmath>

namespace gran::markup::internal
{
    void readGauge(const beresta::Element& element, ui::Node& node, BuildContext& context)
    {
        auto spec = std::make_shared<ui::GaugeSpec>();
        spec->radial = element.getAttribute("kind").value_or("linear") == "radial";
        spec->unit = element.getAttribute("unit").value_or("");
        auto& value = node.content;
        auto invalid = [&] { throwElementError(element, i18n::format(i18n::Message::GAUGE_INVALID_RANGE)); };
        if (!std::isfinite(value.minimum) || !std::isfinite(value.maximum) || !(value.minimum < value.maximum)) invalid();
        value.value = std::clamp(value.value, value.minimum, value.maximum);
        for (auto* child = firstElementChild(element); child; child = nextElementSibling(*child))
        {
            if (child->getLocalName() != "GaugeRange") continue;
            auto from = style::parseNumber(child->getAttribute("from").value_or(""));
            auto to = style::parseNumber(child->getAttribute("to").value_or(""));
            if (!(value.minimum <= from && from < to && to <= value.maximum)) invalid();
            auto color = style::parseColor(substituteTokens(child->getAttribute("color").value_or(""),context));
            spec->ranges.push_back({from,to,color,child->getAttribute("label").value_or("")});
        }
        std::sort(spec->ranges.begin(), spec->ranges.end(), [](const auto& a, const auto& b) { return a.from < b.from; });
        for (std::size_t i = 1; i < spec->ranges.size(); ++i)
            if (spec->ranges[i].from < spec->ranges[i-1].to) invalid();
        value.gauge = std::move(spec);
    }
}
