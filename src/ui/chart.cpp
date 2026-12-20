#include "gran/ui/chart_geometry.hpp"
#include "gran/ui/node.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace gran::ui
{
    Color chartColor(std::size_t index) noexcept
    {
        constexpr unsigned colors[] = {0x3877cc, 0xd76b30, 0x258572, 0x9957b5, 0xb78916, 0xa74565};
        auto rgb = colors[index % 6];
        return colorFromBytes(static_cast<std::uint8_t>(rgb >> 16),
            static_cast<std::uint8_t>((rgb >> 8) & 255), static_cast<std::uint8_t>(rgb & 255), 255);
    }

    const ChartPlot& chartPlot(const Node& node)
    {
        auto& data = *node.content.chart;
        Rect box = rectDeflate(rectDeflate(node.layout.frame, node.computed.borderWidth), node.computed.padding);
        const float font = std::clamp(node.computed.fontSize, 8.0f, 32.0f);
        if (data.plot && data.plot->box.x == box.x && data.plot->box.y == box.y && data.plot->box.width == box.width &&
            data.plot->box.height == box.height && data.plot->fontSize == font) return *data.plot;
        auto result = std::make_shared<ChartPlot>();
        result->box = result->plot = box;
        result->fontSize = font;
        if (box.width >= 2 && box.height >= 2)
        {
            if (data.legend) internal::chartLegend(data, *result);
            if (data.kind == ChartKind::PIE) internal::pieChart(data, *result);
            else internal::cartesianChart(data, *result);
        }
        data.plot = std::move(result);
        return *data.plot;
    }

    std::string internal::chartNumber(long double value)
    {
        std::ostringstream output;
        output.imbue(std::locale::classic());
        output << std::setprecision(5) << value;
        return output.str();
    }

    std::string internal::category(const ChartState& data, std::size_t row)
    {
        return data.rows[row].label.empty() ? std::to_string(row + 1) : data.rows[row].label;
    }
}
