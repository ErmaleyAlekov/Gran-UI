#pragma once

#include "gran/ui/chart_geometry.hpp"

namespace gran::ui::internal
{
    struct ChartAxes
    {
        Rect plot;
        double unit = 1, low = 0, high = 0;
        double xUnit = 1, xLow = 0, xHigh = 0;
        bool numeric = false;
        float x(const ChartState& data, std::size_t row) const;
        float y(double normalized) const;
    };
    ChartAxes chartAxes(const ChartState& data, ChartPlot& plot);
}
