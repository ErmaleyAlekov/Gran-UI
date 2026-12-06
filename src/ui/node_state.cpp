#include "gran/ui/node_state.hpp"
#include "gran/markup/form.hpp"
#include "node_state_walk.hpp"

namespace gran::ui
{
    namespace
    {
        // Виды с состоянием пользователя; остальные узлы в снимок не попадают / The kinds with a user state; the other nodes do not get into the snapshot
        bool keepsState(const Node& node) noexcept
        {
            if (node.content.wizardPart == WizardPart::DIALOG) return true;
            if (node.content.tagBox || node.content.picker == PickerKind::CALENDAR || node.content.form) return true;
            switch (node.kind)
            {
                case ElementKind::INPUT: case ElementKind::TEXT_AREA: case ElementKind::CHECKBOX:
                case ElementKind::RADIO_BUTTON: case ElementKind::SWITCH: case ElementKind::SLIDER:
                case ElementKind::PROGRESS_BAR: case ElementKind::COMBO_BOX: case ElementKind::TABS:
                case ElementKind::NUMBER_BOX: case ElementKind::SCROLL: case ElementKind::EXPANDER:
                    return true;
                default:
                    return false;
            }
        }

        // Состояние одного узла: копируется всё нужное, неважное для вида просто не читается при возврате
        // One node state: everything needed is copied, what does not matter for the kind is simply not read on restoring
        SavedState saveNode(const Node& node)
        {
            SavedState saved;

            saved.kind = node.kind;
            saved.text = node.content.text;
            saved.caret = node.content.caret;
            saved.anchor = node.content.anchor;
            saved.history = node.content.history;
            saved.checked = node.content.checked;
            saved.value = node.content.value;
            saved.upperValue = node.content.upperValue;
            saved.rangeSlider = node.content.rangeSlider;
            saved.tagBox = node.content.tagBox;
            saved.picker = node.content.picker;
            saved.editableCombo = node.content.editableCombo;
            if (node.content.form && node.content.fieldPath.empty())
                saved.form = std::make_shared<markup::FormDocument>(*node.content.form);
            saved.option = node.content.option;
            saved.scroll = node.layout.scrollOffset;
            return saved;
        }

        // Обход в глубину с ключами; key — ключ самого узла / A depth-first walk with keys; key is the key of the node itself
        void captureNode(const Node& node, const std::string& key, const std::string& path,
            const Node* focused, TreeState& state)
        {
            if (keepsState(node) || &node == focused)
                state.pathKeys.emplace(path, key);
            if (keepsState(node))
                state.nodes[key] = saveNode(node);
            if (&node == focused)
            {
                state.focus = key;
                state.hasFocus = true;
            }
        }
    }

    // Ключ корня — его id или пустая строка: снимок и возврат начинают с одного и того же корня
    // The root key is its id or an empty string: the snapshot and the restoring start from the same root
    TreeState captureState(const Node& subtree, const Node* focused)
    {
        TreeState state;

        internal::walkState(subtree, [&](const Node& node, const std::string& key, const std::string& path) {
            captureNode(node, key, path, focused, state);
        });
        return state;
    }
}
