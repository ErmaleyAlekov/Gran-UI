#include "gran/render/internal/editor_rows.hpp"

#include <algorithm>

namespace gran::render::internal
{
    void EditorRows::setFolds(const std::vector<ui::CodeFold>& hidden)
    {
        std::vector<Hidden> projection;
        projection.reserve(hidden.size());
        std::size_t before = 0;
        for (auto block : hidden)
        {
            const auto after = before + unfolded(block.lastLine + 1) - unfolded(block.firstLine + 1);
            projection.push_back({block, before, after});
            before = after;
        }
        _hidden = std::move(projection);
    }

    std::size_t EditorRows::start(std::size_t line) const noexcept
    {
        auto it = std::lower_bound(_hidden.begin(), _hidden.end(), line,
            [](const Hidden& span, auto pos) { return span.block.lastLine < pos; });
        if (it == _hidden.end()) return unfolded(line) - (_hidden.empty() ? 0 : _hidden.back().after);
        return unfolded(std::min(line, it->block.firstLine + 1)) - it->before;
    }

    std::size_t EditorRows::next(std::size_t line) const noexcept
    {
        auto it = std::lower_bound(_hidden.begin(), _hidden.end(), line,
            [](const Hidden& span, auto pos) { return span.block.lastLine < pos; });
        return it != _hidden.end() && it->block.firstLine <= line ? it->block.lastLine + 1 : line + 1;
    }

    std::size_t EditorRows::previous(std::size_t line) const noexcept
    {
        if (!line) return 0;
        auto index = line - 1;
        auto it = std::lower_bound(_hidden.begin(), _hidden.end(), index,
            [](const Hidden& span, auto pos) { return span.block.lastLine < pos; });
        return it != _hidden.end() ? std::min(index, it->block.firstLine) : index;
    }
}
