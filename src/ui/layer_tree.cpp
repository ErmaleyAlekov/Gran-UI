#include "gran/ui/node.hpp"

namespace gran::ui
{
    // Подменю построитель кладёт единственным ребёнком пункта (так требует схема) / The builder puts a submenu as the only item child (the schema requires so)
    Node* submenuOf(const Node& item) noexcept
    {
        if (item.kind != ElementKind::MENU_ITEM || item.children.empty())
            return nullptr;
        Node* last = item.children.back().get();
        if (last->kind != ElementKind::POPUP)
            return nullptr;
        return last;
    }

    bool locallyVisible(const Node& node) noexcept
    {
        if (node.content.wizardPart == WizardPart::PAGE && node.parent
            && node.parent->content.wizardPart == WizardPart::DIALOG && node.parent->content.option != node.id)
            return false;
        if (node.parent && node.parent->kind == ElementKind::EXPANDER && node.kind == ElementKind::STACK
            && !node.parent->content.checked)
            return false;
        return node.visible && node.content.relevant && (!node.parent || !node.parent->suppressWebFallback);
    }

    bool insideSuppressedWebFallback(const Node& node) noexcept
    {
        for (const Node* parent = node.parent; parent; parent = parent->parent)
        {
            if (parent->suppressWebFallback)
                return true;
        }
        return false;
    }

    // Скрытый предок прячет всё поддерево (закрытый слой — тоже) / A hidden ancestor hides the whole subtree (a closed layer too)
    bool isShown(const Node& node) noexcept
    {
        for (const Node* current = &node; current != nullptr; current = current->parent)
        {
            if (!locallyVisible(*current))
                return false;
        }
        return true;
    }

    // Значение из разметки сохраняется, даже если такого пункта (пока) нет: подпись тогда пуста
    // The value from the markup is kept even if there is no such item (yet): the label is empty then
    void syncComboBoxes(Node& subtree)
    {
        if (subtree.kind == ElementKind::COMBO_BOX)
        {
            std::string value = subtree.content.option;
            Node* item = findOption(subtree, value);
            selectOption(subtree, item);
            if (!item && subtree.content.editableCombo)
                subtree.content.text = value;
            if (subtree.content.picker != PickerKind::NONE) subtree.content.text = value;
            subtree.content.option = value;
        }
        for (const std::unique_ptr<Node>& child : subtree.children)
            syncComboBoxes(*child);
    }
}
