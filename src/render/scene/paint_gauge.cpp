#include "gran/render/internal/gauge_paint.hpp"

#include <algorithm>

namespace gran::render::internal
{
    float GaugePaint::fraction(float value) const
    {
        const auto& field = node.content;
        return float(std::clamp((double(value) - field.minimum) / (double(field.maximum) - field.minimum), 0.0, 1.0));
    }

    void GaugePaint::label(const std::string& value, Rect area, text::TextAlignment align) const
    {
        if (area.width <= 0 || area.height <= 0 || value.empty()) return;
        auto style = textStyleOf(node);
        style.align = align; style.wrap = false; style.ellipsis = true; style.maxLines = 1;
        auto layout = text::layoutText(value, style, area.width, scene.resources.text.fonts());
        Vec2 origin{area.x,area.y + (area.height - layout.height) * 0.5f};
        paintGlyphs(layout, origin, {node.computed.color,style.size}, pushClip(area,{},state,scene), scene);
    }

    static void linear(const GaugePaint& paint)
    {
        const auto& node = paint.node;
        auto box = paint.box;
        float d = std::min(box.height * 0.17f,node.computed.fontSize);
        float y = box.y + box.height * 0.52f;
        Color neutral = node.computed.color;
        neutral.a *= 0.18f;
        auto band = [&](float from, float to, Color color) {
            emitBox({{box.x+box.width*from,y,(to-from)*box.width,d},0,color,{},0},0,paint.state,paint.scene);
        };
        band(0,1,neutral);
        for (const auto& range : node.content.gauge->ranges) band(paint.fraction(range.from),paint.fraction(range.to),range.color);
        const float position = paint.fraction(node.content.value);
        if (node.content.gauge->ranges.empty()) band(0,position,node.computed.accentColor);
        const auto x = box.x + (box.width - 2) * position + 1;
        emitBar({{x,y-d*0.45f},{x,y+d*1.45f},2},node.computed.color,paint.state,paint.scene);
        paint.label(ui::gaugeReading(node),{box.x,box.y,box.width,box.height*0.42f},text::TextAlignment::START);
        const float h = box.height * 0.28f;
        paint.label(ui::numberBoxText(node.content.minimum),{box.x,box.y+box.height-h,box.width*0.5f,h},text::TextAlignment::START);
        paint.label(ui::numberBoxText(node.content.maximum),{box.x+box.width*0.5f,box.y+box.height-h,box.width*0.5f,h},text::TextAlignment::END);
    }

    void paintGauge(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        auto box = contentRect(node);
        if (!node.content.gauge || box.width < 2 || box.height < 2) return;
        GaugePaint paint{node,box,pushClip(box,{},state,context),context};
        if (node.content.gauge->radial) paintRadialGauge(paint);
        else linear(paint);
    }

    void paintSignal(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        auto box = contentRect(node);
        if (box.width <= 0 || box.height <= 0) return;
        GaugePaint paint{node,box,pushClip(box,{},state,context),context};
        const float d = std::min({box.width,box.height,node.computed.fontSize});
        emitBox({{box.x,box.y+(box.height-d)*0.5f,d,d},d*0.5f,node.computed.accentColor,{},0},0,paint.state,context);
        const float inset = d + node.computed.fontSize * 0.5f;
        if (box.width <= inset) return;
        Rect label{box.x+inset,box.y,box.width-inset,box.height};
        const auto& layout = context.resources.text.layoutFor(node,label.width);
        const float insetY = std::max(0.0f, (label.height - layout.height) * 0.5f);
        paintGlyphs(layout,{label.x,label.y+insetY},{node.computed.color,layout.fontSize},
            pushClip(label,{},paint.state,context),context);
    }
}
