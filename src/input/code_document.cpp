#include "gran/input/internal/text_history.hpp"
#include "gran/text/internal/piece_table.hpp"
#include <atomic>

namespace gran::text::internal
{
    CodeDocument& CodeDocument::operator=(const CodeDocument& other) noexcept
    {
        if (this != &other) *this = CodeDocument{};
        return *this;
    }
    namespace
    {
        std::uint64_t nextVersion() noexcept
        {
            static std::atomic<std::uint64_t> counter{0};
            return counter.fetch_add(1, std::memory_order_relaxed) + 1;
        }
    }

    std::uint64_t CodeDocument::version(std::string_view current) const
    {
        lines(current);
        return _version;
    }

    std::shared_ptr<const PieceTable> CodeDocument::snapshot(std::string_view current) const
    {
        lines(current);
        return _pieces;
    }

    const PieceTable& CodeDocument::lines(std::string_view current) const
    {
        if (!_pieces || !_pieces->equals(current))
        {
            _pieces = std::make_shared<PieceTable>(current);
            _version = nextVersion();
            _tokens.reset();
            _folds.reset();
            _pendingFolds.clear();
        }
        else if (_pieces->needsCompaction()) _pieces = std::make_shared<PieceTable>(current);
        return *_pieces;
    }

    std::string CodeDocument::edited(std::string_view current, std::size_t from, std::size_t length, std::string_view inserted,
        const std::function<void(const std::string&)>& prepareCommit)
    {
        lines(current);
        auto pieces = _pieces.use_count() > 1 ? std::make_shared<PieceTable>(current) : _pieces;
        const auto first = pieces->lineOf(from), oldLast = pieces->lineOf(from + length);
        std::vector<ui::CodeFold> collapsed;
        if (_folds && !_folds->external) collapsed = _folds->collapsed;
        std::string result;
        pieces->replaceWithoutHistory(from, length, inserted, [&]
        {
            result = pieces->read(0, pieces->size());
            if (prepareCommit) prepareCommit(result);
        });
        _pieces = std::move(pieces);
        _changed = {first, oldLast, _pieces->lineOf(from + inserted.size())};
        if (_folds) _pendingFolds.swap(collapsed);
        shiftAutomaticFolds();
        ++_revision;
        _version = nextVersion();
        _tokens.reset();
        _folds.reset();
        return result;
    }
}

namespace gran::input::internal
{
    std::string editedText(ui::NodeContent& content, std::size_t from, std::size_t length, std::string_view inserted,
        const std::function<void(const std::string&)>& prepareCommit)
    {
        if (!content.codeEditor)
        {
            std::string next = content.text;
            next.replace(from, length, inserted);
            if (prepareCommit) prepareCommit(next);
            return next;
        }
        return content.codeDocument.edited(content.text, from, length, inserted, prepareCommit);
    }
}
