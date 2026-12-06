#include "gran/ui/node.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/text/internal/piece_table.hpp"

#include <algorithm>

namespace gran::ui
{
    namespace
    {
        void requireRange(bool valid)
        {
            if (!valid) throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CODE_FOLD_ARGUMENT));
        }
    }

    bool setCodeFolds(Node& node, std::uint64_t version, std::vector<CodeFold> ranges)
    {
        requireRange(node.content.codeEditor);
        auto& model = node.content.codeDocument;
        if (model.version(node.content.text) != version) return false;
        auto count = model.lines(node.content.text).lineCount();
        std::sort(ranges.begin(), ranges.end(), [](auto a, auto b) { return a.firstLine < b.firstLine; });
        std::vector<CodeFold> stack;
        for (auto range : ranges)
        {
            requireRange(range.firstLine < range.lastLine && range.lastLine < count);
            while (!stack.empty() && stack.back().lastLine < range.firstLine) stack.pop_back();
            requireRange(stack.empty() || (range.firstLine != stack.back().firstLine && range.lastLine <= stack.back().lastLine));
            stack.push_back(range);
        }
        auto map = std::make_shared<text::internal::FoldMap>();
        map->blocks = std::move(ranges);
        map->external = true;
        if (auto* previous = model.knownFolds())
            for (auto block : previous->collapsed)
            {
                auto* same = map->at(block.firstLine);
                if (same && same->lastLine == block.lastLine) map->collapsed.push_back(block);
            }
        map->rebuild();
        model.publishFolds(std::move(map));
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
        return true;
    }

    void useAutomaticCodeFolds(Node& node)
    {
        requireRange(node.content.codeEditor);
        node.content.codeDocument.publishFolds({});
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
    }

    bool toggleCodeFold(Node& node, std::size_t line)
    {
        requireRange(node.content.codeEditor);
        auto& field = node.content;
        auto& doc = field.codeDocument.lines(field.text);
        const auto& source = field.codeDocument.folds(field.text);
        if (!source->at(line) || source->hiding(line)) return false;
        auto map = std::make_shared<text::internal::FoldMap>(*source);
        map->toggle(line);
        for (auto* position : {&field.anchor, &field.caret})
        {
            auto block = map->hiding(doc.lineOf(std::min(*position, doc.size())));
            if (block) *position = doc.lineStart(block->firstLine) + doc.lineText(block->firstLine).size();
        }
        field.codeDocument.publishFolds(std::move(map));
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
        return true;
    }

    void revealCodeRange(Node& node, std::size_t first, std::size_t last)
    {
        if (!node.content.codeEditor) return;
        auto& field = node.content;
        auto& doc = field.codeDocument.lines(field.text);
        auto from = doc.lineOf(std::min(first, doc.size()));
        auto to = doc.lineOf(std::min(last > first ? last - 1 : first, doc.size()));
        const auto& source = field.codeDocument.folds(field.text);
        auto intersects = [from, to](CodeFold block) { return block.firstLine < to && block.lastLine >= from; };
        if (std::none_of(source->hidden.begin(), source->hidden.end(), intersects)) return;
        auto map = std::make_shared<text::internal::FoldMap>(*source);
        map->collapsed.erase(std::remove_if(map->collapsed.begin(), map->collapsed.end(), intersects), map->collapsed.end());
        map->rebuild();
        field.codeDocument.publishFolds(std::move(map));
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
    }

    void revealCodeOffset(Node& node, std::size_t offset) { revealCodeRange(node, offset, offset); }
}
