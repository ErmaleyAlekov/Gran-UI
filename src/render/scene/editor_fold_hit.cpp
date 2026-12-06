#include "gran/render/internal/scene_internal.hpp"

#include <cmath>

namespace gran::render
{
    bool toggleEditorFoldAt(TextEngine& engine, ui::Node& node, Vec2 local)
    {
        if (!node.content.codeEditor) return false;
        auto box = internal::contentRect(node);
        auto& editor = engine.editorFor(node, box.width);
        if (local.x < box.x + editor.gutter - editor.markerWidth || local.x >= box.x + editor.gutter ||
            local.y < box.y || local.y >= box.y + box.height) return false;
        const double step = editor.style.size * editor.style.lineHeight;
        if (!(step > 0)) return false;
        editor.visit(node.layout.scrollOffset.y, box.height, engine.fonts());
        const double y = std::floor((local.y - box.y + node.layout.scrollOffset.y) / step);
        if (!(y >= 0 && y < editor.rows.count())) return false;
        auto row = std::size_t(y), line = editor.rows.lineAt(row);
        return editor.rows.start(line) == row && ui::toggleCodeFold(node, line);
    }
}
