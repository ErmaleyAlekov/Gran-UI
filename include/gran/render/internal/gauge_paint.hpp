#pragma once

#include "gran/render/internal/scene_internal.hpp"
#include "gran/ui/gauge.hpp"

namespace gran::render::internal
{
    struct GaugePaint
    {
        const ui::Node& node;
        Rect box;
        PaintState state;
        SceneContext& scene;
        float fraction(float value) const;
        void label(const std::string& text, Rect area, text::TextAlignment align) const;
    };
    void paintRadialGauge(const GaugePaint& paint);
}
