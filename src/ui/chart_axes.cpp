#include "gran/ui/chart_axes.hpp"

#include <algorithm>
#include <cmath>
#include <limits>

namespace gran::ui::internal
{
    float ChartAxes::x(const ChartState& data, std::size_t row) const
    {
        double t = (row + 0.5) / data.rows.size();
        if (numeric) t = xHigh == xLow ? 0.5 : (data.rows[row].x / xUnit - xLow) / (xHigh - xLow);
        return plot.x + float(t) * plot.width;
    }

    float ChartAxes::y(double normalized) const
    {
        return plot.y + float((high - normalized) / (high - low)) * plot.height;
    }

    static void bounds(const ChartState& data, ChartAxes& axes)
    {
        double largest = 0, xLargest = 0;
        for (const auto& row : data.rows)
        {
            if (axes.numeric && !std::isfinite(row.x)) continue;
            xLargest = std::max(xLargest, std::fabs(row.x));
            for (auto v : row.values) if (std::isfinite(v)) largest = std::max(largest, std::fabs(v));
        }
        axes.unit = largest > 0 ? largest : 1;
        axes.xUnit = xLargest > 0 ? xLargest : 1;
        axes.xLow = std::numeric_limits<double>::infinity();
        axes.xHigh = -axes.xLow;
        for (const auto& row : data.rows)
        {
            if (axes.numeric && !std::isfinite(row.x)) continue;
            if (std::isfinite(row.x))
            {
                axes.xLow = std::min(axes.xLow, row.x / axes.xUnit);
                axes.xHigh = std::max(axes.xHigh, row.x / axes.xUnit);
            }
            double plus = 0, minus = 0;
            for (auto v : row.values)
            {
                if (!std::isfinite(v)) continue;
                v /= axes.unit;
                if (data.kind == ChartKind::BAR && data.stacked) { if (v >= 0) plus += v; else minus += v; }
                else { plus = std::max(plus, v); minus = std::min(minus, v); }
            }
            axes.low = std::min(axes.low, minus); axes.high = std::max(axes.high, plus);
        }
        if (axes.high == axes.low) axes.high = 1;
    }

    static std::string scaledLabel(double value, double unit)
    {
        auto product = static_cast<long double>(value) * unit;
        if (std::isfinite(product)) return chartNumber(product);
        const auto reduced = value * (unit * 1e-300);
        const auto exponent = int(std::floor(std::log10(std::fabs(reduced))));
        return chartNumber(reduced / std::pow(10.0, exponent)) + "e+" + std::to_string(300 + exponent);
    }

    ChartAxes chartAxes(const ChartState& data, ChartPlot& layout)
    {
        const auto f = layout.fontSize;
        auto box = layout.plot;
        float left = std::min(f * 4.8f, box.width * 0.28f), bottom = std::min(f * 1.7f, box.height * 0.28f);
        ChartAxes axes;
        axes.plot = {box.x + left, box.y + f * 0.5f, std::max(0.f, box.width - left - 3),
            std::max(0.f, box.height - bottom - f * 0.5f)};
        layout.plot = axes.plot;
        axes.numeric = data.kind != ChartKind::BAR && !data.xField.empty();
        bounds(data, axes);
        const auto p = axes.plot;
        int ticks = p.height >= 5 * f ? 4 : (p.height >= f ? 1 : 0);
        for (int i = 0; i <= ticks; ++i)
        {
            const double fraction = ticks ? static_cast<double>(i) / ticks : 0.5;
            const auto value = axes.low + (axes.high - axes.low) * fraction;
            float y = axes.y(value);
            layout.marks.push_back({ChartMark::LINE, {p.x,y,0,0}, {p.x+p.width,y}, {}, AXIS, AXIS, {}});
            layout.labels.push_back({{box.x,y-f*0.55f}, std::max(1.f,left-3), scaledLabel(value, axes.unit)});
        }
        layout.marks.push_back({ChartMark::LINE, {p.x,p.y,0,0}, {p.x,p.y+p.height}, {}, AXIS, AXIS, {}});
        return axes;
    }
}
