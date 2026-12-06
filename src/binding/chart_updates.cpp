#include "gran/binding/internal/chart_binding.hpp"

#include <iterator>

namespace gran::binding
{
    void ChartBinding::inserted(std::size_t index, std::size_t count)
    {
        auto& rows = _node.content.chart->rows;
        if (index > rows.size() || _source.size() - rows.size() != count) { refresh(); return; }
        std::vector<ui::ChartRow> added;
        added.reserve(count);
        for (auto i = index; i < index + count; ++i) added.push_back(row(i));
        rows.insert(rows.begin() + index, std::make_move_iterator(added.begin()), std::make_move_iterator(added.end()));
        invalidate();
    }

    void ChartBinding::removed(std::size_t index, std::size_t count)
    {
        auto& rows = _node.content.chart->rows;
        if (index > rows.size() || count > rows.size() - index || rows.size() - count != _source.size()) { refresh(); return; }
        rows.erase(rows.begin() + index, rows.begin() + index + count);
        invalidate();
    }

    void ChartBinding::changed(std::size_t index) { changedRange(index, 1); }

    void ChartBinding::changedRange(std::size_t index, std::size_t count)
    {
        auto& rows = _node.content.chart->rows;
        if (rows.size() != _source.size() || index > rows.size() || count > rows.size() - index) { refresh(); return; }
        invalidate();
        for (auto i = index; i < index + count; ++i) rows[i] = row(i);
    }

    void ChartBinding::moved(std::size_t, std::size_t, std::size_t) { refresh(); }
    void ChartBinding::reordered(const std::vector<std::size_t>&) { refresh(); }
}
