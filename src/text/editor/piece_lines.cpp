#include "gran/text/internal/piece_table.hpp"

#include <algorithm>
#include <stdexcept>

namespace gran::text::internal
{
    std::size_t PieceTable::lineStart(std::size_t line) const
    {
        if (line >= lineCount()) throw std::out_of_range("line");
        if (line == 0) return 0;
        auto piece = std::lower_bound(_pieces.begin(), _pieces.end(), line,
            [](const Piece& p, std::size_t n) { return p.breaks < n; });
        const auto& breaks = source(piece->span).breaks;
        auto first = std::lower_bound(breaks.begin(), breaks.end(), piece->span.start);
        const auto previous = piece == _pieces.begin() ? 0 : (piece - 1)->breaks;
        return piece->end - piece->span.length + first[line - previous - 1] - piece->span.start + 1;
    }

    std::size_t PieceTable::lineOf(std::size_t byte) const
    {
        if (byte > size()) throw std::out_of_range("offset");
        if (byte == size()) return lineCount() - 1;
        const auto index = pieceAt(byte);
        const auto& piece = _pieces[index];
        const auto& breaks = source(piece.span).breaks;
        auto first = std::lower_bound(breaks.begin(), breaks.end(), piece.span.start);
        const auto local = byte - (piece.end - piece.span.length);
        auto end = std::lower_bound(first, breaks.end(), piece.span.start + local);
        return (index ? _pieces[index - 1].breaks : 0) + static_cast<std::size_t>(end - first);
    }

    std::string PieceTable::lineText(std::size_t line) const
    {
        const auto at = lineStart(line);
        const bool terminated = line + 1 < lineCount();
        const auto end = terminated ? lineStart(line + 1) - 1 : size();
        auto text = read(at, end - at);
        if (terminated && !text.empty() && text.back() == '\r') text.pop_back();
        return text;
    }

    bool PieceTable::boundary(std::size_t byte) const noexcept
    {
        if (byte >= size()) return byte == size();
        const auto& p = _pieces[pieceAt(byte)];
        auto local = p.span.start + (byte - (p.end - p.span.length));
        return (static_cast<unsigned char>(source(p.span).bytes[local]) & 0xc0) != 0x80;
    }
}
