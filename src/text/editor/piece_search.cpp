#include "gran/text/internal/piece_table.hpp"

namespace gran::text::internal
{
    // Поиск Кнута — Морриса — Пратта переходит через стыки без склейки документа.
    // Knuth–Morris–Pratt searches across pieces without joining the document.
    std::size_t PieceTable::find(std::string_view needle, std::size_t start) const
    {
        if (start > size() || needle.size() > size() - start) return std::string::npos;
        if (needle.empty()) return start;
        std::vector<std::size_t> prefix(needle.size());
        for (std::size_t i = 1, j = 0; i < needle.size(); ++i)
        {
            while (j && needle[i] != needle[j]) j = prefix[j - 1];
            if (needle[i] == needle[j]) ++j;
            prefix[i] = j;
        }
        std::size_t matched = 0;
        for (auto i = pieceAt(start); i < _pieces.size(); ++i)
        {
            const auto& piece = _pieces[i];
            const auto& bytes = source(piece.span).bytes;
            for (; start < piece.end; ++start)
            {
                const char ch = bytes[piece.span.start + (start - (piece.end - piece.span.length))];
                while (matched && ch != needle[matched]) matched = prefix[matched - 1];
                if (ch == needle[matched] && ++matched == needle.size()) return start - (matched - 1);
            }
        }
        return std::string::npos;
    }
}
