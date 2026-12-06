#pragma once

#include "gran/ui/code_tokens.hpp"
#include "gran/text/internal/code_folds.hpp"

#include <memory>
#include <functional>
#include <cstdint>
#include <string>
#include <string_view>

namespace gran::text::internal
{
    class PieceTable;

    class CodeDocument
    {
    public:
        CodeDocument() = default;
        CodeDocument(const CodeDocument&) noexcept {}
        CodeDocument& operator=(const CodeDocument& other) noexcept;
        CodeDocument(CodeDocument&&) noexcept = default;
        CodeDocument& operator=(CodeDocument&&) noexcept = default;
        const PieceTable& lines(std::string_view current) const;
        std::shared_ptr<const PieceTable> snapshot(std::string_view current) const;
        std::uint64_t revision() const noexcept { return _revision; }
        struct ChangedLines { std::size_t first, oldLast, newLast; };
        ChangedLines changedLines() const noexcept { return _changed; }
        std::uint64_t version(std::string_view current) const;
        std::uint64_t observedVersion() const noexcept { return _version; }
        void publish(std::vector<ui::CodeToken> tokens);
        const std::vector<ui::CodeToken>* tokens() const noexcept { return _tokens.get(); }
        const std::shared_ptr<const FoldMap>& folds(std::string_view current) const;
        const FoldMap* knownFolds() const noexcept { return _folds.get(); }
        void publishFolds(std::shared_ptr<const FoldMap> folds) noexcept { _folds = std::move(folds); _pendingFolds.clear(); }
        std::string edited(std::string_view current, std::size_t from, std::size_t length, std::string_view inserted,
            const std::function<void(const std::string&)>& prepareCommit = {});

    private:
        mutable std::shared_ptr<PieceTable> _pieces;
        std::uint64_t _revision = 0;
        ChangedLines _changed{};
        mutable std::uint64_t _version = 0;
        mutable std::shared_ptr<const std::vector<ui::CodeToken>> _tokens;
        mutable std::shared_ptr<const FoldMap> _folds;
        mutable std::vector<ui::CodeFold> _pendingFolds;
        void shiftAutomaticFolds();
    };
}
