#include "gran/text/internal/piece_table.hpp"

#include <algorithm>
#include <stdexcept>

namespace gran::text::internal
{
    std::vector<PieceTable::Span> PieceTable::spans(std::size_t at, std::size_t length) const
    {
        if (at > size() || length > size() - at) throw std::out_of_range("range");
        std::vector<Span> result;
        for (auto i = pieceAt(at); length; ++i)
        {
            const auto& piece = _pieces[i];
            const auto skip = at - (piece.end - piece.span.length);
            const auto count = std::min(length, piece.span.length - skip);
            result.push_back({piece.span.added, piece.span.start + skip, count});
            at += count;
            length -= count;
        }
        return result;
    }

    void PieceTable::addPiece(std::vector<Piece>& pieces, Span span) const
    {
        if (!span.length) return;
        const auto& breaks = source(span).breaks;
        auto begin = std::lower_bound(breaks.begin(), breaks.end(), span.start);
        auto end = std::lower_bound(begin, breaks.end(), span.start + span.length);
        const auto count = static_cast<std::size_t>(end - begin);
        if (!pieces.empty())
        {
            auto& last = pieces.back();
            if (last.span.added == span.added && last.span.start + last.span.length == span.start)
            {
                last.span.length += span.length;
                last.end += span.length;
                last.breaks += count;
                return;
            }
        }
        pieces.push_back({span, (pieces.empty() ? 0 : pieces.back().end) + span.length,
            (pieces.empty() ? 0 : pieces.back().breaks) + count});
    }

    void PieceTable::splice(std::size_t at, std::size_t length, const std::vector<Span>& insert,
        const std::function<void()>& prepareCommit)
    {
        std::vector<Piece> next;
        for (auto span : spans(0, at)) addPiece(next, span);
        for (auto span : insert) addPiece(next, span);
        for (auto span : spans(at + length, size() - at - length)) addPiece(next, span);
        _pieces.swap(next);
        try { if (prepareCommit) prepareCommit(); }
        catch (...) { _pieces.swap(next); throw; }
    }

    std::string PieceTable::read(std::size_t start, std::size_t length) const
    {
        const auto parts = spans(start, length);
        std::string result;
        result.reserve(length);
        for (auto part : parts) result.append(source(part).bytes, part.start, part.length);
        return result;
    }
}
