#pragma once

#include "gran/utils/color.hpp"
#include "gran/utils/geometry.hpp"
#include "gran/vector/shape.hpp"

#include <memory>
#include <string>
#include <vector>

namespace gran::ui
{
    struct Node;
    enum class ChartKind { LINE, BAR, PIE, AREA };
    struct ChartSeries { std::string field, title; Color color; };
    struct ChartRow { std::string label; double x; std::vector<double> values; };
    struct ChartLabel { Vec2 origin; float width; std::string text; bool centerOnTick = false; };
    struct ChartMark
    {
        enum Kind { BOX, DOT, LINE, FILL, SECTOR } kind;
        Rect box;
        Vec2 end;
        Color color;
        std::size_t series, row;
        std::shared_ptr<vector::Shape> shape;
        double angle = 0, sweep = 0;
    };
    struct ChartPlot
    {
        Rect box, plot;
        float fontSize = 0;
        std::vector<ChartMark> marks;
        std::vector<ChartLabel> labels;
    };
    struct ChartState
    {
        ChartKind kind = ChartKind::LINE;
        std::string labelField, xField;
        bool stacked = false, legend = true;
        std::vector<ChartSeries> series;
        std::vector<ChartRow> rows;
        mutable std::shared_ptr<ChartPlot> plot;
    };
    Color chartColor(std::size_t index) noexcept;
    const ChartPlot& chartPlot(const Node& node);
    std::string chartTooltip(const Node& node, Vec2 point);
}
