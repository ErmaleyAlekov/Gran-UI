#include "gran/render/internal/scene_internal.hpp"

#include <algorithm>

namespace gran::render::internal
{
    // Черновик и каретка ограничены полем слева от стрелок.
    // Clip the draft and caret to the text area left of the arrows.
    void paintNumberBox(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        const Rect strip = ui::numberBoxStrip(node);
        const float size = std::min(strip.width * 0.3f, strip.height * 0.16f);
        const Rect textArea = contentRect(node);
        if (textArea.width > 0.0f && textArea.height > 0.0f)
            paintText(node, pushClip(textArea, {}, state, context), context);
        if (size <= 0.0f)
            return;
        Chevron arrow{{strip.x + strip.width * 0.5f, strip.y + strip.height * 0.25f},
            {0.0f, -1.0f}, size, node.computed.color};
        emitChevron(arrow, state, context);
        arrow.center.y += strip.height * 0.5f;
        arrow.direction.y = 1.0f;
        emitChevron(arrow, state, context);
    }
}
