#include "gran/render/internal/gauge_paint.hpp"

#include <algorithm>
#include <cmath>

namespace gran::render::internal
{
    namespace
    {
        struct Dial
        {
            Vec2 center;
            float radius, thickness;
            Vec2 point(float fraction, float length) const
            {
                constexpr double radians = 3.141592653589793 / 180;
                auto angle = (145 + fraction * 250) * radians;
                return {center.x + length * float(std::cos(angle)), center.y + length * float(std::sin(angle))};
            }
            void band(const GaugePaint& paint, float from, float to, Color color) const
            {
                const int steps = int(std::clamp(std::ceil((to-from)*4.37f*std::sqrt(radius)),1.0f,160.0f));
                auto start = point(from,radius);
                for (int i=1; i<=steps; ++i)
                {
                    auto end = point(from+(to-from)*i/steps,radius);
                    emitBar({start,end,thickness},color,paint.state,paint.scene);
                    const float d = thickness;
                    emitBox({{end.x-d/2,end.y-d/2,d,d},d/2,color,{},0},0,paint.state,paint.scene);
                    start = end;
                }
            }
        };
    }

    void paintRadialGauge(const GaugePaint& paint)
    {
        const auto& node = paint.node;
        const auto box = paint.box;
        const float labels = std::min(box.height*0.38f,node.computed.fontSize*3.2f);
        const float r = std::min(box.width*0.44f,(box.height-labels)*0.56f);
        if (!(r>0)) return;
        Dial dial{{box.x+box.width*0.5f,box.y+r*1.12f},r,std::max(1.0f,r*0.095f)};
        auto neutral = node.computed.color; neutral.a *= 0.18f;
        dial.band(paint,0,1,neutral);
        for (const auto& range : node.content.gauge->ranges)
            dial.band(paint,paint.fraction(range.from),paint.fraction(range.to),range.color);
        float value = paint.fraction(node.content.value);
        if (node.content.gauge->ranges.empty() && value>0) dial.band(paint,0,value,node.computed.accentColor);
        for (int i=0; i<=4; ++i)
            emitBar({dial.point(i*0.25f,r*0.80f),dial.point(i*0.25f,r*0.9f),1},node.computed.color,paint.state,paint.scene);
        emitBar({dial.center,dial.point(value,r*0.87f),std::max(1.5f,r*0.045f)},node.computed.color,paint.state,paint.scene);
        const float hub = std::max(3.0f,r*0.12f);
        emitBox({{dial.center.x-hub/2,dial.center.y-hub/2,hub,hub},hub/2,node.computed.color,{},0},0,paint.state,paint.scene);
        const float y = box.y+box.height-labels;
        paint.label(ui::numberBoxText(node.content.minimum),{box.x,y,box.width*0.5f,labels*0.5f},text::TextAlignment::START);
        paint.label(ui::numberBoxText(node.content.maximum),{box.x+box.width*0.5f,y,box.width*0.5f,labels*0.5f},text::TextAlignment::END);
        paint.label(ui::gaugeReading(node),{box.x,y+labels*0.5f,box.width,labels*0.5f},text::TextAlignment::CENTER);
    }
}
