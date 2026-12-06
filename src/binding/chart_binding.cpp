#include "gran/binding/internal/chart_binding.hpp"
#include "gran/data/internal/cell_formats.hpp"

#include <cmath>
#include <cstdlib>
#include <limits>
#include <locale.h>
#include <type_traits>

#ifdef __APPLE__
#include <xlocale.h>
#endif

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
            std::string decimal;
            if (value.find(',') != value.npos || !data::internal::normalizeNumber(value, decimal))
                return std::numeric_limits<double>::quiet_NaN();
            // Явная локаль сохраняет десятичную точку и субнормальные значения / An explicit locale preserves the decimal point and subnormal values
#ifdef _WIN32
            static const std::unique_ptr<std::remove_pointer_t<_locale_t>, decltype(&_free_locale)>
                locale(_create_locale(LC_NUMERIC, "C"), _free_locale);
            const double parsed = locale ? _strtod_l(decimal.c_str(), nullptr, locale.get()) : NAN;
#else
            static const std::unique_ptr<std::remove_pointer_t<locale_t>, decltype(&freelocale)>
                locale(newlocale(LC_NUMERIC_MASK, "C", nullptr), freelocale);
            const double parsed = locale ? strtod_l(decimal.c_str(), nullptr, locale.get()) : NAN;
#endif
            const bool nonzero = decimal.find_first_of("123456789") < decimal.find('e');
            return std::isfinite(parsed) && (parsed != 0 || !nonzero) ? parsed : std::numeric_limits<double>::quiet_NaN();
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
