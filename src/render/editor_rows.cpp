#include "gran/render/internal/editor_rows.hpp"

#include <algorithm>

namespace gran::render::internal
{
    EditorRows::EditorRows(std::size_t lines) : _extra(std::max<std::size_t>(1, lines) + 1) {}

    std::size_t EditorRows::unfolded(std::size_t line) const noexcept
    {
        auto index = std::min(line, _extra.size() - 1);
        auto result = index;
        for (; index; index &= index - 1) result += _extra[index];
        return result;
    }

    std::size_t EditorRows::count() const noexcept { return start(_extra.size() - 1); }

    void EditorRows::replace(std::size_t first, std::size_t oldLast, std::size_t newLast)
    {
        if (oldLast == newLast)
        {
            for (auto line = first; line <= oldLast; ++line) measure(line, 1);
            return;
        }
        const auto count = _extra.size() - 1;
        EditorRows next(count - oldLast + newLast);
        for (std::size_t line = 0; line < count; ++line)
        {
            if (line >= first && line <= oldLast) continue;
            const auto measured = start(line + 1) - start(line);
            if (measured > 1) next.measure(line < first ? line : line - oldLast + newLast, measured);
        }
        _extra.swap(next._extra);
    }

    std::size_t EditorRows::lineAt(std::size_t row) const noexcept
    {
        std::size_t first = 0, end = _extra.size() - 1;
        while (first + 1 < end)
        {
            auto middle = first + (end - first) / 2;
            if (start(middle) <= row) first = middle;
            else end = middle;
        }
        return first;
    }

    void EditorRows::measure(std::size_t line, std::size_t rows)
    {
        if (line >= _extra.size() - 1) return;
        const auto old = unfolded(line + 1) - unfolded(line);
        rows = std::max<std::size_t>(1, rows);
        for (auto index = line + 1; index < _extra.size(); index += index & (~index + 1))
            _extra[index] = rows >= old ? _extra[index] + (rows - old) : _extra[index] - (old - rows);
    }
}
