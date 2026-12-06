#include "gran/text/internal/piece_table.hpp"
#include "gran/utils/utf8.hpp"

#include <algorithm>
#include <stdexcept>

namespace gran::text::internal
{
    void PieceTable::Source::append(std::string_view text)
    {
        for (std::size_t pos = 0; pos < text.size();)
        {
            const auto previous = pos;
            if (decodeUtf8(text, pos) == REPLACEMENT_CHARACTER && pos == previous + 1)
                throw std::invalid_argument("UTF-8");
        }
        const auto start = bytes.size();
        const auto lines = static_cast<std::size_t>(std::count(text.begin(), text.end(), '\n'));
        if (lines > breaks.max_size() - breaks.size()) throw std::length_error("line index");
        const auto required = breaks.size() + lines;
        if (required > breaks.capacity())
        {
            const auto growth = std::min(breaks.capacity(), breaks.max_size() - breaks.capacity());
            breaks.reserve(std::max(required, breaks.capacity() + growth));
        }
        bytes.append(text);
        for (std::size_t i = 0; i < text.size(); ++i)
            if (text[i] == '\n') breaks.push_back(start + i);
    }

    PieceTable::PieceTable(std::string_view original)
    {
        _original.append(original);
        if (!original.empty()) addPiece(_pieces, {false, 0, original.size()});
    }

    std::size_t PieceTable::size() const noexcept
    {
        return _pieces.empty() ? 0 : _pieces.back().end;
    }

    std::size_t PieceTable::lineCount() const noexcept
    {
        return _pieces.empty() ? 1 : 1 + _pieces.back().breaks;
    }

    std::size_t PieceTable::pieceAt(std::size_t byte) const noexcept
    {
        auto it = std::upper_bound(_pieces.begin(), _pieces.end(), byte,
            [](std::size_t offset, const Piece& piece) { return offset < piece.end; });
        return static_cast<std::size_t>(it - _pieces.begin());
    }
}
