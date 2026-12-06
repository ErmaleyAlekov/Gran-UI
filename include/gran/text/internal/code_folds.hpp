#pragma once

#include "gran/ui/code_folds.hpp"

#include <string_view>

namespace gran::text::internal
{
    std::vector<ui::CodeFold> automaticCodeFolds(std::string_view text);
    struct FoldMap
    {
        std::vector<ui::CodeFold> blocks, collapsed, hidden;
        std::uint64_t generation = 0;
        bool external = false;
        const ui::CodeFold* at(std::size_t line) const noexcept;
        const ui::CodeFold* hiding(std::size_t line) const noexcept;
        bool toggle(std::size_t line);
        bool reveal(std::size_t line);
        void rebuild();
    };
}
