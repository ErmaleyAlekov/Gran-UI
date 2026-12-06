#include "gran/ui/chart_geometry.hpp"

#include <algorithm>
#include <cmath>

namespace gran::ui::internal
{
    ChartMark polygonMark(std::vector<Vec2> points, Color color, std::size_t series, std::size_t row)
    {
        auto shape = std::make_shared<vector::Shape>();
        vector::Path path;
        path.verbs.assign(points.size(), vector::Verb::LINE);
        path.verbs.front() = vector::Verb::MOVE;
        path.verbs.push_back(vector::Verb::CLOSE);
        auto min = points.front(), max = min;
        for (auto p : points)
        {
            min.x = std::min(min.x, p.x); min.y = std::min(min.y, p.y);
            max.x = std::max(max.x, p.x); max.y = std::max(max.y, p.y);
        }
        path.points = std::move(points);
        shape->paths.push_back(std::move(path));
        shape->viewBox = {min.x, min.y, max.x - min.x, max.y - min.y};
        shape->id = vector::nextShapeId();
        return {ChartMark::FILL, shape->viewBox, {}, color, series, row, std::move(shape)};
    }

    void pieChart(const ChartState& data, ChartPlot& plot)
    {
        if (data.series.empty()) return;
        double largest = 0;
        for (auto& row : data.rows) largest = std::max(largest, row.values.front());
        if (!(largest > 0)) return;
        double sum = 0;
        for (auto& row : data.rows) if (row.values.front() > 0) sum += row.values.front() / largest;
        constexpr double tau = 6.283185307179586;
        const float r = 0.47f * std::min(plot.plot.width, plot.plot.height);
        if (!(r > 0)) return;
        Vec2 center{plot.plot.x + plot.plot.width * 0.5f, plot.plot.y + plot.plot.height * 0.5f};
        double angle = -tau * 0.25;
        for (std::size_t i = 0; i < data.rows.size(); ++i)
        {
            const auto value = data.rows[i].values.front();
            if (!(value > 0)) continue;
            const auto sweep = tau * (value / largest) / sum;
            const int steps = int(std::clamp(std::ceil(sweep * std::sqrt(std::max(1.0f, r))), 2.0, 1024.0));
            std::vector<Vec2> points{center};
            for (int j = 0; j <= steps; ++j)
            {
                auto a = angle + sweep * j / steps;
                points.push_back({center.x + float(r * std::cos(a)), center.y + float(r * std::sin(a))});
            }
            auto mark = polygonMark(std::move(points), i ? chartColor(i) : data.series[0].color, 0, i);
            mark.kind = ChartMark::SECTOR; mark.angle = angle; mark.sweep = sweep; mark.end = center;
            plot.marks.push_back(std::move(mark));
            angle += sweep;
        }
    }
}
