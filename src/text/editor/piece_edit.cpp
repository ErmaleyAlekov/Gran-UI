#include "gran/text/internal/piece_table.hpp"

#include <stdexcept>

namespace gran::text::internal
{
    bool PieceTable::replace(std::size_t start, std::size_t length, std::string_view text)
    {
        if (start > size() || length > size() - start) throw std::out_of_range("range");
        if (!boundary(start) || !boundary(start + length)) throw std::invalid_argument("UTF-8");
        if (length == text.size() && read(start, length) == text) return false;
        Edit edit{start, length, text.size(), spans(start, length), {}};
        if (!text.empty()) edit.inserted.push_back({true, _added.bytes.size(), text.size()});
        const auto previousBytes = _added.bytes.size(), previousBreaks = _added.breaks.size();
        const auto previousHistory = _history.size();
        _added.append(text);
        try
        {
            if (_cursor == _history.size()) _history.emplace_back();
            splice(start, length, edit.inserted);
        }
        catch (...)
        {
            _added.bytes.resize(previousBytes);
            _added.breaks.resize(previousBreaks);
            _history.resize(previousHistory);
            throw;
        }
        _history[_cursor++] = std::move(edit);
        _history.resize(_cursor);
        return true;
    }

    bool PieceTable::replaceSelection(Selection& selection, std::string_view text)
    {
        const bool reversed = selection.anchor > selection.caret;
        const auto start = reversed ? selection.caret : selection.anchor;
        const auto end = reversed ? selection.anchor : selection.caret;
        const bool changed = replace(start, end - start, text);
        if (changed) _history[_cursor - 1].reversed = reversed;
        selection = {start + text.size(), start + text.size()};
        return changed;
    }

    bool PieceTable::undo(Selection* restored)
    {
        if (!_cursor) return false;
        const auto& edit = _history[_cursor - 1];
        splice(edit.at, edit.insertedSize, edit.removed);
        --_cursor;
        if (restored)
        {
            const auto end = edit.at + edit.removedSize;
            *restored = edit.reversed ? Selection{end, edit.at} : Selection{edit.at, end};
        }
        return true;
    }

    bool PieceTable::redo(Selection* restored)
    {
        if (_cursor == _history.size()) return false;
        const auto& edit = _history[_cursor];
        splice(edit.at, edit.removedSize, edit.inserted);
        ++_cursor;
        if (restored) *restored = {edit.at + edit.insertedSize, edit.at + edit.insertedSize};
        return true;
    }
}
