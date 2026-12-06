#include "gran/markup/internal/build_context.hpp"
#include "gran/style/value_parsers.hpp"
#include "gran/ui/chart.hpp"
#include "beresta.hpp"

namespace gran::markup::internal
{
    void readChart(const beresta::Element& element, ui::Node& node, BuildContext& context)
    {
        auto chart = std::make_shared<ui::ChartState>();
        auto kind = element.getAttribute("kind").value_or("line");
        if (kind == "bar") chart->kind = ui::ChartKind::BAR;
        else if (kind == "area") chart->kind = ui::ChartKind::AREA;
        else if (kind == "pie") chart->kind = ui::ChartKind::PIE;
        chart->labelField = element.getAttribute("labelField").value_or("");
        chart->xField = element.getAttribute("xField").value_or("");
        chart->legend = style::parseBoolean(element.getAttribute("legend").value_or("true"));
        chart->stacked = style::parseBoolean(element.getAttribute("stacked").value_or("false"));
        for (auto* child = firstElementChild(element); child; child = nextElementSibling(*child))
        {
            if (child->getLocalName() != "ChartSeries") continue;
            auto field = child->getAttribute("field").value_or("");
            auto color = ui::chartColor(chart->series.size());
            if (auto value = child->getAttribute("color")) color = style::parseColor(substituteTokens(*value, context));
            chart->series.push_back({field, child->getAttribute("title").value_or(field), color});
        }
        node.content.chart = std::move(chart);
    }
}
