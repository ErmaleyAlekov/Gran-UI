#include "gran/input/input_router.hpp"

namespace gran::input
{
    namespace
    {
        ui::Node* inactiveContainer(ui::Node* node) noexcept
        {
            ui::Node* group = nullptr;
            for (; node && node->parent; node = node->parent)
            {
                auto& parent = *node->parent;
                if (node->kind == ui::ElementKind::STACK && parent.kind == ui::ElementKind::EXPANDER && !parent.content.checked)
                    group = &parent;
                if (node->content.wizardPart == ui::WizardPart::PAGE && parent.content.wizardPart == ui::WizardPart::DIALOG
                    && !ui::locallyVisible(*node))
                    group = &parent;
            }
            return group;
        }

        // Во время кадра обработчики не вызываются: отмену перетаскивания доставит очередь событий.
        // Frame processing queues drag cancellation events for later delivery.
        void cancelHiddenDrag(RouterState& state)
        {
            auto& drag = state.nodeDrag;
            if (!inactiveContainer(drag.source) && !inactiveContainer(drag.zone)) return;
            platform::Event event;
            event.position = state.pointer;
            if (drag.active && drag.zone)
            {
                queueEvent(state, dragEvent(state, ui::EventType::DRAG_LEAVE, *drag.zone, event));
                setNodeState(*drag.zone, style::stateBit(style::State::DROP_TARGET), false);
            }
            if (drag.active && drag.source)
            {
                queueEvent(state, dragEvent(state, ui::EventType::DRAG_END, *drag.source, event));
                setNodeState(*drag.source, style::stateBit(style::State::DRAGGING), false);
            }
            drag = NodeDrag{};
        }
    }

    // Скрытое тело перестаёт принимать ввод, фокус переходит на наружный видимый заголовок.
    // A collapsed body stops receiving input; focus returns to the outer visible header.
    void repairHiddenInput(RouterState& state)
    {
        if (inactiveContainer(state.capture)) state.capture = nullptr;
        if (inactiveContainer(state.drag)) state.drag = nullptr;
        if (inactiveContainer(state.scrollDrag)) state.scrollDrag = nullptr;
        if (inactiveContainer(state.pressed)) changePressed(state, nullptr);
        if (inactiveContainer(state.hover)) changeHover(state, nullptr);
        if (inactiveContainer(state.selection)) clearSelection(state);
        if (inactiveContainer(state.selecting)) state.selecting = nullptr;
        cancelHiddenDrag(state);
        auto* parent = inactiveContainer(state.focus);
        if (!parent) return;
        if (parent->content.wizardPart == ui::WizardPart::DIALOG)
        {
            auto* next = nextFocusable(*parent, nullptr, false);
            changeFocus(state, next);
            if (next && ui::isTextField(*next)) state.selection = next;
            return;
        }
        auto* fallback = parent->children.front().get();
        if (!ui::isExpanderHeader(*fallback) || !ui::isShown(*fallback) || disabled(fallback))
            fallback = nullptr;
        changeFocus(state, fallback);
    }

    bool changeExpansion(RouterState& state, ui::Node& header, bool expanded)
    {
        auto& group = *header.parent;
        if (!ui::setExpanded(group, expanded))
            return false;
        repairHiddenInput(state);
        if (!group.content.onChange.empty())
            state.actions->action(group.content.onChange, group);
        return true;
    }

    bool InputRouter::settleHiddenInput()
    {
        for (const auto& layer : _state.layers)
            if (layer.node->content.wizardPart == ui::WizardPart::DIALOG) ui::refreshWizard(*layer.node);
        repairHiddenInput(_state);
        if (_state.focus && !ui::isShown(*_state.focus))
        {
            auto* scope = modalLayer(_state);
            auto* target = nextFocusable(scope ? *scope : *_state.root, _state.focus, false);
            clearSelection(_state);
            changeFocus(_state, target);
            if (target && ui::isTextField(*target)) _state.selection = target;
        }
        if (!_state.focus || disabled(_state.focus))
        {
            auto* dialog = modalLayer(_state);
            if (dialog && dialog->content.wizardPart == ui::WizardPart::DIALOG)
            {
                auto* target = nextFocusable(*dialog, nullptr, false);
                clearSelection(_state);
                changeFocus(_state, target);
                if (target && ui::isTextField(*target)) _state.selection = target;
            }
        }
        if (_state.pending.empty()) return false;
        flushEvents(_state);
        return true;
    }
}
