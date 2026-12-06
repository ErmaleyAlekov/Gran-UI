#ifndef GRAN_UI_LAYER_VISIT_HPP
#define GRAN_UI_LAYER_VISIT_HPP

#include "gran/ui/node.hpp"

namespace gran::ui
{
    // Видимые слои в порядке документа, без рекурсии. Посетитель не меняет структуру дерева.
    // Visible layers in document order, without recursion. The visitor keeps the tree structure intact.
    template<class NodeType, class Visitor>
    void visitVisibleLayers(NodeType& root, Visitor&& visit)
    {
        std::vector<NodeType*> pending{&root};
        while (!pending.empty())
        {
            NodeType* node = pending.back();
            pending.pop_back();
            if (!locallyVisible(*node))
                continue;
            if (isLayer(*node))
                visit(*node);
            for (auto it = node->children.rbegin(); it != node->children.rend(); ++it)
                pending.push_back(it->get());
        }
    }
}

#endif
