#include "gran/input/input_router.hpp"

#include <vector>

namespace gran::input
{
    namespace
    {
        /*
        ** Принимает ли узел фокус Tab. Из группы «один из» (радиокнопки, вкладки) — только отмеченный:
        ** внутри группы ходят стрелками, и Tab переходит к следующему элементу за группой.
        **
        ** Whether the node takes the Tab focus. From a "one of" group (radio buttons, tabs) — only the marked one:
        ** the arrows move inside the group, and Tab goes to the next control after the group.
        */
        bool focusable(ui::Node& node)
        {
            ui::ElementKind kind = node.kind;

            if (kind == ui::ElementKind::RADIO_BUTTON || kind == ui::ElementKind::TAB_HEADER)
                return ui::choiceTabStop(node);
            return kind == ui::ElementKind::BUTTON || kind == ui::ElementKind::CHECKBOX || kind == ui::ElementKind::SWITCH
                || kind == ui::ElementKind::SLIDER || ui::isTextField(node)
                || kind == ui::ElementKind::MENU_ITEM || kind == ui::ElementKind::COMBO_BOX || kind == ui::ElementKind::TOOL_MORE
                || kind == ui::ElementKind::SPLITTER_HANDLE || kind == ui::ElementKind::DOCK_TITLE || ui::isWindowButton(node)
                || !node.content.selection.empty();
        }

        // Скрытая ветвь задаёт позицию прежнего фокуса в обходе / A hidden subtree marks the former focus position in tree order
        const ui::Node* focusMarker(const ui::Node& root, const ui::Node* current) noexcept
        {
            const ui::Node* marker = current;
            for (auto* node = current; node; node = node->parent)
            {
                if (!ui::locallyVisible(*node) || !node->enabled) marker = node;
                if (node == &root) return marker;
            }
            return nullptr;
        }

        // Реальные элементы и позиция прежнего фокуса идут по порядку дерева / Eligible controls and the former focus position follow tree order
        void collectFocusable(ui::Node& node, const ui::Node* marker, std::vector<ui::Node*>& result)
        {
            std::vector<ui::Node*> pending{&node};
            while (!pending.empty())
            {
                auto* current = pending.back();
                pending.pop_back();
                const bool available = ui::locallyVisible(*current) && current->enabled;
                if (current == marker || (available && focusable(*current)))
                    result.push_back(current);
                if (!available) continue;
                for (auto child = current->children.rbegin(); child != current->children.rend(); ++child)
                    pending.push_back(child->get());
            }
        }
    }

    // Tab и Shift+Tab идут по кругу; без текущего — первый или последний / Tab and Shift+Tab go around; without a current one — the first or the last
    ui::Node* nextFocusable(ui::Node& root, const ui::Node* current, bool backward)
    {
        if (disabled(&root))
            return nullptr;
        std::vector<ui::Node*> candidates;
        std::size_t position = 0;

        const auto* marker = focusMarker(root, current);
        collectFocusable(root, marker, candidates);
        if (candidates.empty())
            return nullptr;
        while (position < candidates.size() && candidates[position] != marker)
            ++position;
        if (position == candidates.size())
        {
            if (backward)
                return candidates.back();
            return candidates.front();
        }
        if (candidates.size() == 1 && (!ui::locallyVisible(*candidates.front()) || !candidates.front()->enabled
            || !focusable(*candidates.front())))
            return nullptr;
        if (backward)
            return candidates[(position + candidates.size() - 1) % candidates.size()];
        return candidates[(position + 1) % candidates.size()];
    }
}
