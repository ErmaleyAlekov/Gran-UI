#pragma once

#include "gran/render/internal/editor_rows.hpp"
#include "gran/text/internal/piece_table.hpp"
#include "gran/text/internal/code_folds.hpp"
#include "gran/text/text_layout.hpp"

#include <unordered_map>

namespace gran::render::internal
{
    struct EditorLine
    {
        std::string text;
        text::TextLayout layout;
        std::uint32_t frame = 0;
    };

    struct EditorLayout
    {
        using Document = text::internal::PieceTable;
        std::weak_ptr<const Document> document;
        std::shared_ptr<const text::internal::FoldMap> folds;
        float markerWidth = 0;
        std::uint64_t revision = 0;
        std::string styleKey;
        text::TextStyle style;
        EditorRows rows{};
        float width = 0, gutter = 0;
        std::size_t digits = 0;
        std::uint32_t frame = 0;
        std::unordered_map<std::size_t, EditorLine> lines;

        const EditorLine& resolve(std::size_t line, text::FontLibrary& fonts);
        void visit(float top, float height, text::FontLibrary& fonts);
    };
}
