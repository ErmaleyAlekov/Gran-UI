#include "gran/binding/internal/chart_binding.hpp"

#include <charconv>
#include <cmath>
#include <limits>

namespace gran::binding
{
    namespace
    {
        double number(const data::Record& record, const std::string& field)
        {
            auto found = record.find(field);
            if (found == record.end()) return std::numeric_limits<double>::quiet_NaN();
            std::string_view value = found->second;
            auto start = value.find_first_not_of(" \t\r\n");
            if (start == value.npos) return std::numeric_limits<double>::quiet_NaN();
            value = value.substr(start, value.find_last_not_of(" \t\r\n") - start + 1);
            if (value.front() == '+') value.remove_prefix(1);
            double parsed = 0;
            const auto end = value.data() + value.size();
            auto result = std::from_chars(value.data(), end, parsed);
            return result.ec == std::errc{} && result.ptr == end && std::isfinite(parsed)
                ? parsed : std::numeric_limits<double>::quiet_NaN();
        }
    }

    ui::ChartRow ChartBinding::row(std::size_t index) const
    {
        const auto& chart = *_node.content.chart;
        const auto& record = _source.at(index);
        auto label = record.find(chart.labelField);
        ui::ChartRow row{label == record.end() ? "" : label->second, number(record, chart.xField), {}};
        for (const auto& series : chart.series) row.values.push_back(number(record, series.field));
        return row;
    }

    ChartBinding::ChartBinding(ui::Node& node, data::ListSource& source) : _node(node), _source(source)
    {
        auto chart = std::make_shared<ui::ChartState>(*node.content.chart);
        node.content.chart = std::move(chart);
        refresh();
        _source.subscribe(this);
    }

    ChartBinding::~ChartBinding() { _source.unsubscribe(this); }

    void ChartBinding::invalidate()
    {
        _node.content.chart->plot.reset();
        ui::markDirty(_node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
    }

    void ChartBinding::refresh()
    {
        std::vector<ui::ChartRow> rows;
        rows.reserve(_source.size());
        for (std::size_t i = 0; i < _source.size(); ++i) rows.push_back(row(i));
        _node.content.chart->rows.swap(rows);
        invalidate();
    }
}
