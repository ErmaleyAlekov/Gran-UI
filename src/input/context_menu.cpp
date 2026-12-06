#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/text_history.hpp"
#include "gran/core/i18n.hpp"

#include <cmath>
#include <memory>

namespace gran::input
{
    namespace
    {
        // Встроенные команды; номер команды хранится в content.value пункта / The built-in commands; the command number is kept in the item content.value
        enum class Command : int { UNDO, REDO, COPY, PASTE, SELECT_ALL };

        // Пункт меню с текстом из каталога сообщений (язык интерфейса) / A menu item with the text from the message catalog (the interface language)
        void addItem(ui::Node& menu, i18n::Message text, Command command)
        {
            std::unique_ptr<ui::Node> item = std::make_unique<ui::Node>();

            item->kind = ui::ElementKind::MENU_ITEM;
            item->content.text = i18n::format(text);
            item->content.value = static_cast<float>(command);
            ui::appendChild(menu, std::move(item));
        }

        /*
        ** Доступность пунктов по цели (порядок детей — как Command): отменить и повторить — есть шаги в истории поля,
        ** копировать — есть выделение (не пароль), вставить — поле не только для чтения.
        **
        ** The item availability by the target (the children order is as Command): undo and redo — the field history has steps,
        ** copy — there is a selection (not a password), paste — a field that is not read-only.
        */
        void prepareItems(RouterState& state, ui::Node& target)
        {
            std::size_t from = 0;
            std::size_t to = 0;
            bool selected = !target.content.password && (internal::selectionRange(target.content, from, to)
                || state.documentSelection.slices.count(&target) != 0);
            bool field = ui::isTextField(target);
            const std::vector<std::unique_ptr<ui::Node>>& items = state.contextMenu->children;

            ui::setEnabled(*items[0], field && internal::canUndoText(target));
            ui::setEnabled(*items[1], field && internal::canRedoText(target));
            ui::setEnabled(*items[2], selected);
            ui::setEnabled(*items[3], field && !target.content.readOnly);
            ui::setEnabled(*items[4], !target.content.text.empty());
        }
    }

    // Меню создаётся один раз и только скрывается и показывается / The menu is created once and is only hidden and shown
    ui::Node* createContextMenu(ui::Node& root)
    {
        std::unique_ptr<ui::Node> menu = std::make_unique<ui::Node>();

        menu->kind = ui::ElementKind::POPUP;
        menu->visible = false;
        addItem(*menu, i18n::Message::MENU_UNDO, Command::UNDO);
        addItem(*menu, i18n::Message::MENU_REDO, Command::REDO);
        addItem(*menu, i18n::Message::MENU_COPY, Command::COPY);
        addItem(*menu, i18n::Message::MENU_PASTE, Command::PASTE);
        addItem(*menu, i18n::Message::MENU_SELECT_ALL, Command::SELECT_ALL);
        ui::Node& added = ui::appendChild(root, std::move(menu));
        ui::markDirty(added, ui::DIRTY_STYLE | ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        return &added;
    }

    /*
    ** Правый щелчок, как в браузере: внутри выделения оно сохраняется, вне — каретка встаёт
    ** в точку щелчка; поле получает фокус. Меню открывается в точке мыши.
    **
    ** A right click, as in a browser: inside the selection it is kept, outside — the caret stands
    ** at the click point; a field gets the focus. The menu opens at the mouse point.
    */
    void contextClick(RouterState& state, const platform::Event& event)
    {
        ui::Node* hit = pickNode(state, event.position);
        ui::Node* control = controlOf(hit);
        std::size_t from = 0;
        std::size_t to = 0;

        if (control != nullptr && disabled(control))
            control = nullptr;
        ui::Node* target = textTarget(hit, control);
        if (target == nullptr || state.contextMenu == nullptr || state.text == nullptr)
            return;
        std::size_t offset = state.text->offsetAt(*target, event.position);
        bool inside = state.selection == target && internal::selectionRange(target->content, from, to)
            && offset >= from && offset <= to;
        const auto slice = state.documentSelection.slices.find(target);
        if (slice != state.documentSelection.slices.end())
        {
            const auto range = currentSlice(target->content.text, slice->second);
            inside = offset >= range.from && offset <= range.to;
        }
        platform::Event press = event;
        press.clicks = 1;
        press.modifiers = 0;
        if (!inside)
            beginTextSelection(state, *target, press);
        state.selecting = nullptr;
        if (ui::isTextField(*target))
            changeFocus(state, target);
        prepareItems(state, *target);
        state.contextTarget = target;
        openLayer(state, *state.contextMenu, Rect{event.position.x, event.position.y, 0.0f, 0.0f}, false);
    }

    // Команда выполняется над целью меню; отмена, повтор и вставка — только в поле / The command runs on the menu target; undo, redo and pasting — only into a field
    bool runContextCommand(RouterState& state, const ui::Node& item)
    {
        if (state.contextMenu == nullptr || item.parent != state.contextMenu || state.contextTarget == nullptr)
            return false;
        const float value = item.content.value;
        if (!(value >= static_cast<float>(Command::UNDO) && value <= static_cast<float>(Command::SELECT_ALL))
            || value != std::trunc(value))
            return true;
        const auto command = static_cast<Command>(static_cast<int>(value));
        ui::Node& target = *state.contextTarget;
        if (command == Command::UNDO && ui::isTextField(target))
            internal::undoText(state, target);
        else if (command == Command::REDO && ui::isTextField(target))
            internal::redoText(state, target);
        else if (command == Command::COPY)
            internal::copySelection(state, target);
        else if (command == Command::PASTE && ui::isTextField(target) && state.window != nullptr)
            insertText(state, target, state.window->clipboardText());
        else if (command == Command::SELECT_ALL)
            selectAll(state, target);
        return true;
    }
}
