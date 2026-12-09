#include "gran/render/internal/editor_navigation.hpp"
#include "gran/render/internal/scene_internal.hpp"

#include <algorithm>
#include <cmath>

namespace gran::render::internal
{
    namespace
    {
        struct Cursor
        {
            EditorLayout& editor;
            std::shared_ptr<const EditorLayout::Document> document;
            std::size_t line;
            const EditorLine& shaped;
            text::CaretStop stop;
        };

        Cursor locate(TextEngine& engine, const ui::Node& node, std::size_t byte)
        {
            auto& editor = engine.editorFor(node, contentRect(node).width);
            auto document = editor.document.lock();
            byte = std::min(byte, document->size());
            auto line = document->lineOf(byte);
            if (auto* block = editor.folds->hiding(line)) line = block->firstLine;
            auto& shaped = editor.resolve(line, engine.fonts());
            const auto offset = std::min(byte - document->lineStart(line), shaped.text.size());
            return {editor, document, line, shaped, caretStopAt(shaped.layout, offset, shaped.text)};
        }

        std::size_t nearest(const EditorLine& line, std::size_t row, float x)
        {
            auto index = nearestStop(line.layout, static_cast<std::uint32_t>(row), x, line.text);
            return index == line.layout.carets.size() ? 0 : caretStopOffset(line.layout, index, line.text);
        }
    }

    std::size_t editorHit(TextEngine& engine, const ui::Node& node, Vec2 local)
    {
        auto box = contentRect(node);
        auto& editor = engine.editorFor(node, box.width);
        const auto step = editor.style.size * editor.style.lineHeight;
        if (!(step > 0)) return 0;
        editor.visit(node.layout.scrollOffset.y, box.height, engine.fonts());
        const double y = local.y - box.y + node.layout.scrollOffset.y;
        auto row = static_cast<std::size_t>(std::clamp(std::floor(y / step), 0.0, double(editor.rows.count() - 1)));
        auto line = editor.rows.lineAt(row);
        auto& shaped = editor.resolve(line, engine.fonts());
        return editor.document.lock()->lineStart(line) + nearest(shaped, row - editor.rows.start(line), local.x - box.x - editor.gutter);
    }

    float editorCaretTop(TextEngine& engine, const ui::Node& node)
    {
        auto cursor = locate(engine, node, node.content.caret);
        const float step = cursor.editor.style.size * cursor.editor.style.lineHeight;
        const auto box = contentRect(node);
        auto row = [&]() { return cursor.editor.rows.start(cursor.line) + cursor.stop.line; };
        if (step > 0 && (row() + 1) * step > node.layout.scrollOffset.y + box.height)
        {
            auto visible = std::size_t(cursor.stop.line) + 1;
            for (auto line = cursor.line; line && visible * step < box.height; )
            {
                line = cursor.editor.rows.previous(line);
                const auto& previous = cursor.editor.resolve(line, engine.fonts());
                visible += std::max<std::size_t>(1, previous.layout.lines.size());
            }
        }
        return float(row()) * step;
    }

    platform::ImeAnchor editorImeAnchor(TextEngine& engine, const ui::Node& node)
    {
        const auto box = contentRect(node);
        auto cursor = locate(engine, node, node.content.caret);
        const auto step = cursor.editor.style.size * cursor.editor.style.lineHeight;
        const auto origin = box.y + float(cursor.editor.rows.start(cursor.line) * double(step) - node.layout.scrollOffset.y);
        const auto x = box.x + cursor.editor.gutter + cursor.stop.x;
        const auto y = origin + cursor.stop.line * step;
        const auto& lines = cursor.shaped.layout.lines;
        const auto baseline = cursor.stop.line < lines.size() ? origin + lines[cursor.stop.line].baseline : y + step;
        return {{x, y, 1.5f, step}, {x, baseline}};
    }

    std::size_t editorEdge(TextEngine& engine, const ui::Node& node, std::size_t offset, bool end)
    {
        auto cursor = locate(engine, node, offset);
        const auto& layout = cursor.shaped.layout;
        const auto base = cursor.document->lineStart(cursor.line);
        for (std::size_t i = 0; i < layout.carets.size(); ++i)
        {
            const auto index = end ? layout.carets.size() - i - 1 : i;
            if (layout.carets[index].line == cursor.stop.line && usableStop(layout, index, cursor.shaped.text))
                return base + caretStopOffset(layout, index, cursor.shaped.text);
        }
        return base;
    }

    std::size_t editorMove(TextEngine& engine, const ui::Node& node, std::size_t offset, int distance, float& x)
    {
        auto cursor = locate(engine, node, offset);
        if (std::isnan(x)) x = cursor.stop.x;
        std::int64_t row = std::int64_t(cursor.stop.line) + distance;
        auto line = cursor.line;
        for (;;)
        {
            const auto& shaped = cursor.editor.resolve(line, engine.fonts());
            auto count = std::int64_t(std::max<std::size_t>(1, shaped.layout.lines.size()));
            if (row >= 0 && row < count)
                return cursor.document->lineStart(line) + nearest(shaped, std::size_t(row), x);
            if (row >= count)
            {
                auto next = cursor.editor.rows.next(line);
                if (next == cursor.document->lineCount()) return cursor.document->lineStart(line) + shaped.text.size();
                line = next;
                row -= count;
            }
            else
            {
                if (!line) return 0;
                line = cursor.editor.rows.previous(line);
                const auto& previous = cursor.editor.resolve(line, engine.fonts());
                row += std::int64_t(std::max<std::size_t>(1, previous.layout.lines.size()));
            }
        }
    }
}
