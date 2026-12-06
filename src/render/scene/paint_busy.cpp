#include "gran/render/internal/scene_internal.hpp"

#include <algorithm>
#include <cmath>

namespace gran::render::internal
{
    // Восемь точек в пределах квадрата, яркость движется по окружности.
    // Eight dots fit the square; the highlight travels around the ring.
    void paintBusyIndicator(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        const Rect box = contentRect(node);
        const float size = std::min(box.width, box.height);
        if (size <= 0.0f)
            return;
        const float diameter = size * 0.20f;
        const float radius = (size - diameter) * 0.5f;
        const float phase = std::max(0.0f, node.controlPosition);
        for (int index = 0; index < 8; ++index)
        {
            const float angle = static_cast<float>(index) * 0.78539816f;
            const float x = box.x + (box.width - diameter) * 0.5f + radius * std::sin(angle);
            const float y = box.y + (box.height - diameter) * 0.5f - radius * std::cos(angle);
            const float age = std::fmod(1.0f + phase - static_cast<float>(index) / 8.0f, 1.0f);
            const auto color = colorWithOpacity(node.computed.accentColor, 1.0f - 0.78f * age);
            emitBox(ControlBox{Rect{x, y, diameter, diameter}, diameter * 0.5f, color, Color{}, 0.0f},
                0.0f, state, context);
        }
    }
}
