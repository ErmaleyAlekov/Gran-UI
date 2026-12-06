#include "gran/ui/chart_geometry.hpp"

#include <algorithm>

namespace gran::ui::internal
{
    void chartLegend(const ChartState& data, ChartPlot& chart)
    {
        if (data.series.empty()) return;
        const bool pie = data.kind == ChartKind::PIE;
        std::vector<std::size_t> entries;
        const auto total = pie ? data.rows.size() : data.series.size();
        for (std::size_t i = 0; i < total; ++i)
            if (!pie || data.rows[i].values[0] > 0) entries.push_back(i);
        if (entries.empty()) return;
        auto& box = chart.plot;
        const float f = chart.fontSize, step = f * 1.6f;
        const auto columns = std::max<std::size_t>(1, std::min(entries.size(), std::size_t(box.width / (f * 7))));
        const auto rows = std::min((entries.size() + columns - 1) / columns,
            std::max<std::size_t>(1, std::size_t(box.height * 0.32f / step)));
        const auto cells = rows * columns;
        const float width = box.width / columns, height = std::min(box.height, rows * step);
        box.height -= height;
        for (std::size_t i = 0; i < std::min(cells,entries.size()); ++i)
        {
            const auto index = entries[i];
            Vec2 origin{box.x + (i % columns) * width, box.y + box.height + (i / columns) * step};
            if (i + 1 == cells && entries.size() > cells)
            {
                chart.labels.push_back({origin,width,"+" + std::to_string(entries.size()-i)});
                break;
            }
            auto color = pie && index ? chartColor(index) : data.series[pie ? 0 : index].color;
            chart.marks.push_back({ChartMark::BOX,{origin.x,origin.y+f*0.35f,f*0.7f,f*0.7f},{},color,AXIS,index,{}});
            origin.x += f;
            chart.labels.push_back({origin,std::max(1.f,width-f-2),pie ? category(data,index) : data.series[index].title});
        }
    }
}
