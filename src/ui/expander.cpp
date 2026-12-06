#include "gran/ui/node.hpp"

namespace gran::ui
{
    // Первая кнопка управляет следующим за ней стеком содержимого.
    // The leading button controls the content stack that follows it.
    bool isExpanderHeader(const Node& node) noexcept
    {
        return node.kind == ElementKind::BUTTON && node.parent && node.parent->kind == ElementKind::EXPANDER
            && !node.parent->children.empty() && node.parent->children.front().get() == &node;
    }

    bool setExpanded(Node& expander, bool expanded)
    {
        if (expander.kind != ElementKind::EXPANDER || expander.content.checked == expanded)
            return false;
        setChecked(expander, expanded);
        markDirty(expander, DIRTY_LAYOUT | DIRTY_PAINT);
        return true;
    }
}
