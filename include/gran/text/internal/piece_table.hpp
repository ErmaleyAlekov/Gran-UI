#pragma once

#include <functional>

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

namespace gran::text::internal
{
    // Смещения в байтах UTF-8. Строки с нуля, LF завершает строку, CRLF сохраняется.
    // UTF-8 byte offsets. Lines are zero-based, LF terminates a line, CRLF is preserved.
    class PieceTable
    {
    public:
        explicit PieceTable(std::string_view original = {});
        PieceTable(const PieceTable&) = delete;
        PieceTable& operator=(const PieceTable&) = delete;
        std::size_t size() const noexcept;
        std::size_t lineCount() const noexcept;
        std::size_t lineStart(std::size_t line) const;
        std::size_t lineOf(std::size_t byte) const;
        std::string read(std::size_t start, std::size_t length) const;
        std::string lineText(std::size_t line) const;
        std::size_t find(std::string_view needle, std::size_t start = 0) const;
        struct Selection
        {
            std::size_t anchor = 0, caret = 0;
        };
        bool replace(std::size_t start, std::size_t length, std::string_view text);
        // Историей редактора управляет UndoStack поля / The field's UndoStack owns editor history.
        void replaceWithoutHistory(std::size_t start, std::size_t length, std::string_view text,
            const std::function<void()>& prepareCommit = {});
        bool equals(std::string_view text) const noexcept;
        bool needsCompaction() const noexcept;
        bool replaceSelection(Selection& selection, std::string_view text);
        bool undo(Selection* restored = nullptr);
        bool redo(Selection* restored = nullptr);

    private:
        struct Source
        {
            std::string bytes;
            std::vector<std::size_t> breaks;
            void append(std::string_view text);
        };
        struct Span
        {
            bool added;
            std::size_t start, length;
        };
        struct Piece
        {
            Span span;
            std::size_t end, breaks;
        };
        struct Edit
        {
            std::size_t at, removedSize, insertedSize;
            std::vector<Span> removed, inserted;
            bool reversed = false;
        };
        const Source& source(Span span) const noexcept { return span.added ? _added : _original; }
        std::size_t pieceAt(std::size_t byte) const noexcept;
        bool boundary(std::size_t byte) const noexcept;
        std::vector<Span> spans(std::size_t at, std::size_t length) const;
        void addPiece(std::vector<Piece>& pieces, Span span) const;
        void splice(std::size_t at, std::size_t length, const std::vector<Span>& insert,
            const std::function<void()>& prepareCommit = {});
        Source _original, _added;
        std::vector<Piece> _pieces;
        std::vector<Edit> _history;
        std::size_t _cursor = 0;
    };
}
