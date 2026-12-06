#include "gran/render/internal/scene_internal.hpp"
#include "gran/ui/chart_geometry.hpp"
#include <algorithm>

namespace gran::render::internal
{
    void paintChart(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        const auto& chart = ui::chartPlot(node);
        auto inner = pushClip(chart.box, {}, state, context);
        for (const auto& mark : chart.marks)
            if (mark.shape) paintShape(*mark.shape, mark.box, mark.color, inner, context);
        for (const auto& mark : chart.marks)
        {
            if (mark.shape) continue;
            if (mark.kind == ui::ChartMark::LINE)
            {
                const bool axis = mark.series == ui::internal::AXIS;
                Color color = axis ? node.computed.color : mark.color;
                if (axis) color.a *= 0.24f;
                emitBar({{mark.box.x,mark.box.y}, mark.end, axis ? 1.0f : 2.0f}, color, inner, context);
            }
            else emitBox({mark.box, mark.kind == ui::ChartMark::DOT ? mark.box.width * 0.5f : 0, mark.color, {}, 0},
                0, inner, context);
        }
        auto style = textStyleOf(node);
        style.size = chart.fontSize;
        style.wrap = false;
        style.ellipsis = true;
        style.maxLines = 1;
        style.align = text::TextAlignment::START;
        for (const auto& label : chart.labels)
        {
            auto text = text::layoutText(label.text, style, label.width, context.resources.text.fonts());
            auto origin = label.origin;
            if (label.centerOnTick)
                origin.x = std::clamp(origin.x - text.width * 0.5f, chart.box.x,
                    std::max(chart.box.x, chart.box.x + chart.box.width - text.width));
            paintGlyphs(text, origin, {node.computed.color,style.size}, inner, context);
        }
    }
}
