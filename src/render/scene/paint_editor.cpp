#include "gran/render/internal/scene_internal.hpp"

#include <algorithm>
#include <cmath>

namespace gran::render::internal
{
    namespace
    {
        void number(const EditorLayout& editor, std::size_t logical, Vec2 origin, const GlyphPaint& paint,
            const PaintState& state, SceneContext& context)
        {
            auto style = editor.style;
            style.align = text::TextAlignment::END;
            style.wrap = false;
            auto label = text::layoutText(std::to_string(logical + 1), style,
                std::max(0.0f, editor.gutter - editor.markerWidth - style.size * 0.5f), context.resources.text.fonts());
            paintGlyphs(label, origin, paint, state, context);
            if (editor.folds->at(logical))
            {
                style.align = text::TextAlignment::CENTER;
                auto marker = text::layoutText(editor.folds->hiding(logical + 1) ? u8"▸" : u8"▾",
                    style, editor.markerWidth, context.resources.text.fonts());
                origin.x += editor.gutter - editor.markerWidth;
                paintGlyphs(marker, origin, paint, state, context);
            }
        }

        struct VisibleLine
        {
            const ui::Node& node;
            const EditorLine& line;
            std::size_t base, first, end;
            Vec2 origin;
            float step;
        };

        void selection(const VisibleLine& view, const PaintState& state, SceneContext& context)
        {
            const auto& field = view.node.content;
            auto* query = ui::searchField(view.node, ui::SearchPart::QUERY);
            const bool match = query && query->visible && field.codeMatch.version && field.codeMatch.version == field.codeDocument.observedVersion();
            if (!match && (context.resources.selection != &view.node || field.caret == field.anchor)) return;
            auto from = std::min(field.caret, field.anchor), to = std::max(field.caret, field.anchor);
            if (match && context.resources.selection != &view.node) { from = field.codeMatch.begin; to = field.codeMatch.end; }
            const auto& layout = view.line.layout;
            for (auto row = view.first; row < view.end; ++row)
            {
                const auto firstStop = std::lower_bound(layout.carets.begin(), layout.carets.end(), row,
                    [](const text::CaretStop& stop, std::size_t line) { return stop.line < line; });
                const auto endStop = std::upper_bound(firstStop, layout.carets.end(), row,
                    [](std::size_t line, const text::CaretStop& stop) { return line < stop.line; });
                if (firstStop == endStop) continue;
                const auto first = static_cast<std::size_t>(firstStop - layout.carets.begin());
                const auto last = static_cast<std::size_t>(endStop - layout.carets.begin() - 1);
                const auto byte = [&](std::size_t i) { return view.base + caretStopOffset(layout, i, view.line.text); };
                if (to <= byte(first) || from > byte(last)) continue;
                float left = layout.carets[first].x, right = left;
                for (auto i = first; i <= last; ++i)
                {
                    const auto offset = byte(i);
                    if (offset <= from) left = layout.carets[i].x;
                    right = layout.carets[i].x;
                    if (offset >= to) break;
                }
                if (last + 1 == layout.carets.size() && to > byte(last)) right += layout.fontSize * 0.3f;
                if (right <= left) continue;
                float unit = 1;
                auto rect = placeInstance(state, {view.origin.x + left, view.origin.y + row * view.step,
                    right - left, view.step}, context.scale, unit);
                auto color = view.node.computed.accentColor;
                color.a *= 0.35f;
                rect.kind = KIND_RECT;
                rect.fill = colorPackPremultiplied(color);
                context.scene.instances.push_back(rect);
            }
        }

        void drawLine(const VisibleLine& view, const PaintState& state, SceneContext& context)
        {
            const auto& layout = view.line.layout;
            if (view.first >= view.end) return;
            selection(view, state, context);
            auto lower = [&](float y) {
                return std::lower_bound(layout.glyphs.begin(), layout.glyphs.end(), y,
                    [](const text::PositionedGlyph& glyph, float baseline) { return glyph.y < baseline; });
            };
            auto first = lower(layout.lines[view.first].baseline);
            auto last = view.end == layout.lines.size() ? layout.glyphs.end() : lower(layout.lines[view.end].baseline);
            const auto* tokens = view.node.content.codeDocument.tokens();
            while (first != last)
            {
                auto next = last;
                Color color = view.node.computed.color;
                if (tokens)
                {
                    const auto byte = view.base + first->cluster;
                    auto token = std::upper_bound(tokens->begin(), tokens->end(), byte,
                        [](std::size_t pos, const ui::CodeToken& span) { return pos < span.end; });
                    if (token != tokens->end())
                    {
                        const bool inside = byte >= token->begin;
                        if (inside) color = token->color;
                        const auto boundary = (inside ? token->end : token->begin) - view.base;
                        next = std::lower_bound(first + 1, last, boundary,
                            [](const text::PositionedGlyph& glyph, std::size_t end) { return glyph.cluster < end; });
                    }
                }
                paintGlyphs(layout, view.origin, {color, layout.fontSize, ALL_RUNS,
                    std::size_t(first - layout.glyphs.begin()), std::size_t(next - layout.glyphs.begin())}, state, context);
                first = next;
            }
        }
    }

    void paintCodeEditor(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        const Rect box = contentRect(node);
        auto& engine = context.resources.text;
        auto& editor = engine.editorFor(node, box.width);
        const float step = editor.style.size * editor.style.lineHeight;
        if (!(step > 0) || !(box.height > 0) || !(box.width > 0)) return;
        const float top = node.layout.scrollOffset.y;
        editor.visit(top, box.height, engine.fonts());
        auto doc = editor.document.lock();
        auto first = std::size_t(std::clamp(std::floor(double(top) / step), 0.0, double(editor.rows.count() - 1)));
        auto end = std::size_t(std::clamp(std::ceil((double(top) + box.height) / step), 0.0, double(editor.rows.count())));
        const auto inner = pushClip({box.x + editor.gutter, box.y, box.width - editor.gutter, box.height}, {}, state, context);
        const auto margin = pushClip({box.x, box.y, editor.gutter, box.height}, {}, state, context);
        for (auto logical = editor.rows.lineAt(first); logical < doc->lineCount() && editor.rows.start(logical) < end;
             logical = editor.rows.next(logical))
        {
            auto& line = editor.resolve(logical, engine.fonts());
            auto start = editor.rows.start(logical);
            Vec2 origin{box.x + editor.gutter, box.y + float(start * double(step) - top)};
            if (start >= first) number(editor, logical, {box.x, origin.y}, {node.computed.color, editor.style.size}, margin, context);
            auto base = doc->lineStart(logical);
            drawLine({node, line, base, first > start ? first - start : 0,
                std::min(line.layout.lines.size(), end - start), origin, step}, inner, context);
            if (context.resources.caret == &node && logical == doc->lineOf(std::min(node.content.caret, doc->size())))
            {
                auto caret = caretStopAt(line.layout, std::min(node.content.caret - base, line.text.size()), line.text);
                if (start + caret.line >= first && start + caret.line < end)
                    paintCaret(node, {origin.x + caret.x, origin.y + caret.line * step}, step, inner, context);
            }
        }
        if (node.content.text.empty() && !displayedText(node).empty())
        {
            auto color = node.computed.color;
            color.a *= 0.5f;
            paintGlyphs(engine.layoutFor(node, editor.width), {box.x + editor.gutter, box.y}, {color, editor.style.size}, inner, context);
        }
    }
}
