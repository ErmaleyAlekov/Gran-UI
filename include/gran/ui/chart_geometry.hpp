#pragma once

#include "gran/ui/chart.hpp"

namespace gran::ui::internal
{
    constexpr auto AXIS = static_cast<std::size_t>(-1);
    std::string chartNumber(long double value);
    std::string category(const ChartState& data, std::size_t row);
    void chartLegend(const ChartState& data, ChartPlot& plot);
    void cartesianChart(const ChartState& data, ChartPlot& plot);
    void pieChart(const ChartState& data, ChartPlot& plot);
    ChartMark polygonMark(std::vector<Vec2> points, Color color, std::size_t series, std::size_t row);
}
