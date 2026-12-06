#include "gran/text/internal/piece_table.hpp"

#include <stdexcept>

namespace gran::text::internal
{
    bool PieceTable::needsCompaction() const noexcept
    {
        constexpr std::size_t allowance = 64 * 1024;
        const auto halfStored = _original.bytes.size() / 2 + _added.bytes.size() / 2;
        return halfStored > size() && halfStored - size() > allowance;
    }

    bool PieceTable::equals(std::string_view text) const noexcept
    {
        if (size() != text.size()) return false;
        for (const Piece& piece : _pieces)
        {
            const Span span = piece.span;
            if (text.substr(0, span.length) != std::string_view(source(span).bytes).substr(span.start, span.length))
                return false;
            text.remove_prefix(span.length);
        }
        return true;
    }

    void PieceTable::replaceWithoutHistory(std::size_t start, std::size_t length, std::string_view text,
        const std::function<void()>& prepareCommit)
    {
        if (start > size() || length > size() - start) throw std::out_of_range("range");
        if (!boundary(start) || !boundary(start + length)) throw std::invalid_argument("UTF-8");
        const auto bytes = _added.bytes.size(), breaks = _added.breaks.size();
        std::vector<Span> added;
        if (!text.empty()) added.push_back({true, bytes, text.size()});
        _added.append(text);
        try { splice(start, length, added, prepareCommit); }
        catch (...)
        {
            _added.bytes.resize(bytes);
            _added.breaks.resize(breaks);
            throw;
        }
        _history.clear();
        _cursor = 0;
    }
}
