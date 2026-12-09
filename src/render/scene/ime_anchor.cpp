#include "gran/render/ime_anchor.hpp"
#include "gran/render/internal/editor_navigation.hpp"
#include "gran/render/internal/scene_internal.hpp"

namespace gran::render
{
    static platform::ImeAnchor textAnchor(TextEngine& engine, const ui::Node& node)
    {
        const auto box = internal::contentRect(node);
        const auto& layout = engine.layoutFor(node, box.width);
        const auto origin = internal::textOrigin(node, layout, box);
        text::CaretStop stop;
        if (!node.content.text.empty())
            stop = internal::caretStopAt(layout, toDisplayOffset(node, node.content.caret), displayedText(node));
        const auto step = node.computed.fontSize * node.computed.lineHeight;
        const auto x = origin.x + stop.x;
        const auto y = origin.y + stop.line * step;
        const auto baseline = stop.line < layout.lines.size() ? origin.y + layout.lines[stop.line].baseline : y + step;
        return {{x, y, 1.5f, step}, {x, baseline}};
    }

    platform::ImeAnchor imeAnchor(TextEngine& engine, const ui::Node& node)
    {
        if (!ui::isTextField(node) || !ui::isShown(node) || node.content.readOnly) return {};
        for (auto* ancestor = &node; ancestor; ancestor = ancestor->parent)
            if (!ancestor->enabled || !ancestor->content.relevant) return {};
        auto anchor = node.content.codeEditor ? internal::editorImeAnchor(engine, node) : textAnchor(engine, node);
        if (anchor.area.height <= 0) anchor.area.height = 1.0f;
        const auto transform = ui::nodeToWindow(node);
        anchor.area = affineBounds(transform, anchor.area);
        anchor.baseline = affineApply(transform, anchor.baseline);
        return anchor;
    }
}
