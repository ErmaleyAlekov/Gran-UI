#pragma once

#include "gran/ui/node.hpp"

namespace gran::app
{
    // Перенос программного потомка при замене его родителя из разметки.
    // Move a programmatic descendant when its authored parent is replaced.
    struct AttributeChild
    {
        ui::Node* child;
        ui::Node* destination;
        std::unique_ptr<ui::Node> owned;
    };

    std::vector<AttributeChild> planAttributeChildren(ui::Node& current, ui::Node& replacement);
    void detachAttributeChildren(std::vector<AttributeChild>& plan);
    void restoreAttributeChildren(std::vector<AttributeChild>& plan);
}
