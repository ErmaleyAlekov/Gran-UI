#include "gran/ui/chart_geometry.hpp"
#include "gran/ui/node.hpp"

#include <cmath>

namespace gran::ui
{
    std::string chartTooltip(const Node& node, Vec2 point)
    {
        const auto& chart = *node.content.chart;
        const auto& plot = chartPlot(node);
        const ChartMark* chosen = nullptr;
        float best = 49;
        for (auto it = plot.marks.rbegin(); it != plot.marks.rend(); ++it)
        {
            const auto& mark = *it;
            if (mark.series == internal::AXIS || mark.row == internal::AXIS) continue;
            const auto& box = mark.box;
            if (mark.kind == ChartMark::BOX && point.x >= box.x && point.x <= box.x + box.width &&
                point.y >= box.y && point.y <= box.y + box.height) { chosen = &mark; break; }
            const float dx = point.x - mark.end.x, dy = point.y - mark.end.y;
            auto distance = dx*dx + dy*dy;
            if (mark.kind == ChartMark::DOT && distance < best) { chosen = &mark; best = distance; }
            if (mark.kind != ChartMark::SECTOR) continue;
            const auto radius = 0.47f * std::min(plot.plot.width, plot.plot.height);
            if (distance > radius * radius) continue;
            double angle = std::atan2(dy, dx);
            if (angle < -1.5707963267948966) angle += 6.283185307179586;
            if (angle >= mark.angle && angle < mark.angle + mark.sweep) { chosen = &mark; break; }
        }
        if (!chosen) return {};
        const auto row = chosen->row, series = chosen->series;
        return internal::category(chart,row) + " · " + chart.series[series].title + " " +
            internal::chartNumber(chart.rows[row].values[series]);
    }
}
