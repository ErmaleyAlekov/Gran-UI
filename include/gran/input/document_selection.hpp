#pragma once

#include "gran/ui/node.hpp"

#include <unordered_map>

namespace gran::input
{
    struct TextSlice
    {
        std::size_t from = 0, to = 0;
    };

    // Порядок документа нужен для буфера обмена, индекс — для отрисовки за один обход.
    // Document order serves the clipboard; the index keeps selection painting linear.
    struct DocumentSelection
    {
        std::vector<const ui::Node*> order;
        std::unordered_map<const ui::Node*, TextSlice> slices;
    };

    struct RouterState;
    bool selectableDocumentText(const ui::Node& node) noexcept;
    bool extendDocumentSelection(RouterState& state, ui::Node& end, std::size_t endByte);
    TextSlice currentSlice(const std::string& text, TextSlice range) noexcept;
    std::string selectedDocumentText(const DocumentSelection& selection);
}
