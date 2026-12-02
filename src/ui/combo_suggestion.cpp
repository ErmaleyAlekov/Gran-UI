#include "gran/ui/node.hpp"
#include <algorithm>

namespace gran::ui
{
    // Свободное значение переживает обновление привязки и пересборку списка.
    // A free value survives binding updates and list rebuilds.
    bool setComboValue(Node& combo, const std::string& value)
    {
        if (combo.content.picker != PickerKind::NONE)
        {
            if (combo.content.option == value && combo.content.text == value) return false;
            combo.content.text = combo.content.option = value;
            markDirty(combo, DIRTY_LAYOUT | DIRTY_PAINT);
            return true;
        }
        Node* item = findOption(combo, value);
        if (item || !combo.content.editableCombo)
            return selectOption(combo, item);
        if (combo.content.option == value && combo.content.text == value)
            return false;
        if (Node* list = comboList(combo))
            for (const auto& child : list->children) setChecked(*child, false);
        combo.content.text = combo.content.option = value;
        combo.content.caret = combo.content.anchor = value.size();
        combo.content.history.reset();
        markDirty(combo, DIRTY_LAYOUT | DIRTY_PAINT);
        return true;
    }

    // Подсказки используют текущий список, включая пункты из модели данных.
    // Suggestions use the current list, including data-backed options.
    Node* comboSuggestion(Node& combo, const std::string& prefix) noexcept
    {
        if (combo.content.picker == PickerKind::COLOR) return nullptr;
        Node* list = comboList(combo);
        if (!list || prefix.empty())
            return nullptr;
        for (const auto& item : list->children)
        {
            if (item->kind == ElementKind::MENU_ITEM && item->enabled && item->visible
                && item->content.text.compare(0, prefix.size(), prefix) == 0)
                return item.get();
        }
        return nullptr;
    }

    // Полная подпись задаёт значение пункта. Свободный текст сам служит значением.
    // An exact label supplies its option value. Free text is its own value.
    void syncComboText(Node& combo)
    {
        if (combo.content.picker == PickerKind::COLOR)
        {
            const auto& text = combo.content.text;
            if (text.size() != 7 || text.front() != '#' || !std::all_of(text.begin() + 1, text.end(), [](char c) {
                return (c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F');
            })) return;
        }
        Node* list = comboList(combo);
        if (!list)
        {
            combo.content.option = combo.content.text;
            return;
        }
        Node* match = nullptr;
        for (const auto& item : list->children)
        {
            if (!match && item->kind == ElementKind::MENU_ITEM && item->enabled && item->visible
                && item->content.text == combo.content.text)
                match = item.get();
            setChecked(*item, item.get() == match);
        }
        combo.content.option = match ? optionValue(*match) : combo.content.text;
    }
}
