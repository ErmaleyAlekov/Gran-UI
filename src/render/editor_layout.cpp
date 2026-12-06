#include "gran/render/text_engine.hpp"

#include <algorithm>
#include <cmath>

namespace gran::render::internal
{
    const EditorLine& EditorLayout::resolve(std::size_t line, text::FontLibrary& fonts)
    {
        auto found = lines.find(line);
        if (found == lines.end())
        {
            auto value = document.lock()->lineText(line);
            auto layout = text::layoutText(value, style, width, fonts);
            found = lines.emplace(line, EditorLine{std::move(value), std::move(layout), frame}).first;
            rows.measure(line, found->second.layout.lines.size());
        }
        found->second.frame = frame;
        return found->second;
    }

    void EditorLayout::visit(float top, float height, text::FontLibrary& fonts)
    {
        const double step = style.size * style.lineHeight;
        if (!(step > 0) || !(height > 0)) return;
        const auto first = static_cast<std::size_t>(std::clamp(std::floor(top / step), 0.0, double(rows.count() - 1)));
        const double end = std::ceil((double(top) + height) / step);
        const auto count = document.lock()->lineCount();
        for (auto line = rows.lineAt(first); line < count && rows.start(line) < end; line = rows.next(line))
            resolve(line, fonts);
    }
}

namespace gran::render
{
    internal::EditorLayout& TextEngine::editorFor(const ui::Node& node, float maxWidth)
    {
        const auto& model = node.content.codeDocument;
        auto doc = model.snapshot(node.content.text);
        auto style = textStyleOf(node);
        auto key = layoutKey({}, style, maxWidth);
        auto& editor = _editors[&node];
        const auto& folds = model.folds(node.content.text);
        const float marker = folds->blocks.empty() ? 0.0f : std::min(style.size, maxWidth * 0.2f);
        const auto digits = std::to_string(doc->lineCount()).size();
        if (editor.document.lock() == doc && editor.styleKey == key && editor.digits == digits && editor.markerWidth == marker &&
            editor.revision + 1 == model.revision())
        {
            auto change = model.changedLines();
            editor.rows.setFolds({});
            editor.folds.reset();
            editor.rows.replace(change.first, change.oldLast, change.newLast);
            editor.lines.clear();
            editor.revision = model.revision();
        }
        if (editor.document.lock() != doc || editor.revision != model.revision() || editor.styleKey != key || editor.markerWidth != marker)
        {
            editor = internal::EditorLayout{};
            editor.document = doc;
            editor.revision = model.revision();
            editor.styleKey = std::move(key);
            editor.style = style;
            editor.rows = internal::EditorRows(doc->lineCount());
            float digitWidth = 0;
            for (char digit = '0'; digit <= '9'; ++digit)
                digitWidth = std::max(digitWidth, text::layoutText(std::string(1, digit), style, INFINITY, _fonts).width);
            editor.digits = digits;
            editor.markerWidth = marker;
            editor.gutter = std::min(maxWidth * 0.5f, std::ceil(digitWidth * digits + style.size + marker));
            editor.width = std::max(1.0f, maxWidth - editor.gutter);
        }
        if (editor.folds != folds)
        {
            editor.rows.setFolds(folds->hidden);
            editor.folds = folds;
        }
        editor.frame = _frame;
        return editor;
    }
}
