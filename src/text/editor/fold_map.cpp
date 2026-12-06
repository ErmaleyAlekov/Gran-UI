#include "gran/text/internal/code_document.hpp"

#include <algorithm>

namespace gran::text::internal
{
    void CodeDocument::shiftAutomaticFolds()
    {
        const auto change = changedLines();
        auto out = _pendingFolds.begin();
        for (auto block : _pendingFolds)
        {
            if (block.lastLine >= change.first)
            {
                if (block.firstLine <= change.oldLast) continue;
                block.firstLine = block.firstLine - change.oldLast + change.newLast;
                block.lastLine = block.lastLine - change.oldLast + change.newLast;
            }
            *out++ = block;
        }
        _pendingFolds.erase(out, _pendingFolds.end());
    }

    const std::shared_ptr<const FoldMap>& CodeDocument::folds(std::string_view current) const
    {
        if (!_folds)
        {
            auto map = std::make_shared<FoldMap>();
            map->blocks = automaticCodeFolds(current);
            for (auto block : _pendingFolds)
            {
                auto* found = map->at(block.firstLine);
                if (found && found->lastLine == block.lastLine) map->collapsed.push_back(block);
            }
            map->rebuild();
            _pendingFolds.clear();
            _folds = std::move(map);
        }
        return _folds;
    }

    const ui::CodeFold* FoldMap::at(std::size_t line) const noexcept
    {
        auto it = std::lower_bound(blocks.begin(), blocks.end(), line, [](auto block, auto value) { return block.firstLine < value; });
        return it != blocks.end() && it->firstLine == line ? &*it : nullptr;
    }

    const ui::CodeFold* FoldMap::hiding(std::size_t line) const noexcept
    {
        auto it = std::lower_bound(hidden.begin(), hidden.end(), line, [](auto block, auto value) { return block.lastLine < value; });
        return it != hidden.end() && it->firstLine < line ? &*it : nullptr;
    }

    void FoldMap::rebuild()
    {
        hidden.clear();
        for (auto block : collapsed)
            if (hidden.empty() || hidden.back().lastLine < block.firstLine) hidden.push_back(block);
        ++generation;
    }

    bool FoldMap::toggle(std::size_t line)
    {
        const auto* block = at(line);
        if (!block || hiding(line)) return false;
        auto it = std::lower_bound(collapsed.begin(), collapsed.end(), line, [](auto range, auto pos) { return range.firstLine < pos; });
        if (it != collapsed.end() && it->firstLine == line) collapsed.erase(it);
        else collapsed.insert(it, *block);
        rebuild();
        return true;
    }

    bool FoldMap::reveal(std::size_t line)
    {
        if (!hiding(line)) return false;
        collapsed.erase(std::remove_if(collapsed.begin(), collapsed.end(), [line](auto range) {
            return range.firstLine < line && line <= range.lastLine;
        }), collapsed.end());
        rebuild();
        return true;
    }
}
