#include "gran/ui/chart_axes.hpp"

#include <algorithm>
#include <cmath>

namespace gran::ui::internal
{
    static void bars(const ChartState& data, ChartPlot& layout, const ChartAxes& axes)
    {
        const float slot = axes.plot.width / data.rows.size();
        const float width = slot * 0.8f / (data.stacked ? 1 : data.series.size());
        for (std::size_t r = 0; r < data.rows.size(); ++r)
        {
            double pos = 0, neg = 0;
            for (std::size_t s = 0; s < data.series.size(); ++s)
            {
                const auto v = data.rows[r].values[s] / axes.unit;
                if (!std::isfinite(v) || v == 0) continue;
                double& base = v > 0 ? pos : neg;
                float from = axes.y(base), to = axes.y(base + v);
                const auto x = axes.plot.x + (r + 0.1f) * slot + (data.stacked ? 0 : s * width);
                layout.marks.push_back({ChartMark::BOX, {x, std::min(from,to),width,std::fabs(from-to)}, {},
                    data.series[s].color, s, r, {}});
                if (data.stacked) base += v;
            }
        }
    }

    static void lines(const ChartState& data, std::size_t s, const ChartAxes& axes, ChartPlot& layout)
    {
        std::vector<Vec2> run;
        auto color = data.series[s].color;
        auto finish = [&]() {
            if (data.kind == ChartKind::AREA && run.size() > 1)
            {
                run.push_back({run.back().x, axes.y(0)});
                run.push_back({run.front().x, axes.y(0)});
                auto fill = color;
                fill.a *= 0.32f;
                layout.marks.push_back(polygonMark(std::move(run), fill, s, AXIS));
            }
            run.clear();
        };
        for (std::size_t r = 0; r < data.rows.size(); ++r)
        {
            auto value = data.rows[r].values[s];
            if (!std::isfinite(value) || (axes.numeric && !std::isfinite(data.rows[r].x))) { finish(); continue; }
            Vec2 point{axes.x(data,r), axes.y(value / axes.unit)};
            if (!run.empty()) layout.marks.push_back({ChartMark::LINE, {run.back().x,run.back().y,0,0},point,color,s,r,{}});
            layout.marks.push_back({ChartMark::DOT,{point.x-2.5f,point.y-2.5f,5,5},point,color,s,r,{}});
            run.push_back(point);
        }
        finish();
    }

    void cartesianChart(const ChartState& data, ChartPlot& layout)
    {
        auto axes = chartAxes(data, layout);
        if (data.rows.empty() || data.series.empty() || axes.plot.width <= 0 || axes.plot.height <= 0) return;
        if (axes.numeric && !std::isfinite(axes.xLow)) return;
        const auto p = axes.plot;
        const auto n = std::max<std::size_t>(1, std::min(data.rows.size(), std::size_t(p.width / (5 * layout.fontSize))));
        const float labelWidth = p.width / n;
        for (std::size_t i = 0; i < n; ++i)
        {
            auto r = n == 1 ? 0 : std::size_t(std::round(double(i) * (data.rows.size() - 1) / (n - 1)));
            double t = n == 1 || (axes.numeric && axes.xLow == axes.xHigh) ? 0.5 : double(i)/(n-1);
            float x = axes.numeric ? p.x + float(t) * p.width : axes.x(data,r);
            auto label = axes.numeric ? chartNumber((axes.xLow + (axes.xHigh - axes.xLow)*t)*axes.xUnit) : category(data,r);
            layout.labels.push_back({{x,p.y+p.height+2},labelWidth,std::move(label),true});
            if (axes.numeric && axes.xLow == axes.xHigh) break;
        }
        if (data.kind == ChartKind::BAR) bars(data,layout,axes);
        else for (std::size_t s=0; s<data.series.size(); ++s) lines(data,s,axes,layout);
    }
}
