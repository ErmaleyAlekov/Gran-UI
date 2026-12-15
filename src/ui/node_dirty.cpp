#include "gran/ui/node.hpp"
#include <atomic>

namespace gran::ui
{
    // Родители получают рабочие флаги для обхода поддерева.
    // Ancestors receive work flags for the subtree traversal.
    static void propagateDirty(Node& node, std::uint8_t flags) noexcept
    {
        std::uint8_t upward = DIRTY_DESCENDANT;
        node.dirty |= flags;
        if (flags & DIRTY_LAYOUT) upward |= DIRTY_LAYOUT | DIRTY_PAINT;
        for (Node* ancestor = node.parent; ancestor; ancestor = ancestor->parent)
        {
            if ((ancestor->dirty & upward) == upward) break;
            ancestor->dirty |= upward;
        }
    }

    // Причина сохраняется и после обработки рабочих флагов кадра.
    // The reason survives processing of the current frame's work flags.
    void markDirty(Node& node, std::uint8_t flags) noexcept
    {
        const auto reason = static_cast<std::uint8_t>(flags & (DIRTY_STYLE | DIRTY_LAYOUT | DIRTY_PAINT));
        if (reason)
        {
            static std::atomic<std::uint64_t> nextFrame{1};
            Node* root = &node;
            while (root->parent) root = root->parent;
            if (!root->redrawFrame) root->redrawFrame = nextFrame.fetch_add(1, std::memory_order_relaxed);
            if (node.lastChangeFrame != root->redrawFrame) node.lastChange = 0;
            node.lastChangeFrame = root->redrawFrame;
            node.lastChange |= reason;
        }
        propagateDirty(node, flags);
    }

    // Пересчёт стиля может потребовать компоновки внутри того же обновления.
    // Resolving style may require layout within the same update.
    void invalidateLayoutAfterStyle(Node& node) noexcept
    {
        propagateDirty(node, DIRTY_LAYOUT);
    }
}
