#pragma once

#include <cstddef>
#include <vector>
#include "gran/ui/code_folds.hpp"

namespace gran::render::internal
{
    // Неизмеренная строка занимает один ряд / An unmeasured logical line occupies one visual row.
    class EditorRows
    {
    public:
        explicit EditorRows(std::size_t lines = 1);
        std::size_t start(std::size_t line) const noexcept;
        std::size_t lineAt(std::size_t row) const noexcept;
        void measure(std::size_t line, std::size_t rows);
        void replace(std::size_t first, std::size_t oldLast, std::size_t newLast);
        std::size_t count() const noexcept;
        void setFolds(const std::vector<ui::CodeFold>& hidden);
        std::size_t next(std::size_t line) const noexcept;
        std::size_t previous(std::size_t line) const noexcept;

    private:
        std::vector<std::size_t> _extra;
        struct Hidden { ui::CodeFold block; std::size_t before, after; };
        std::vector<Hidden> _hidden;
        std::size_t unfolded(std::size_t line) const noexcept;
    };
}
