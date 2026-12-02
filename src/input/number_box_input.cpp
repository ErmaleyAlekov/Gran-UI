#include "gran/input/input_router.hpp"

#include <algorithm>

namespace gran::input
{
    // Сначала обновить число и текст, затем вызвать действие / Publish both the number and text before the action
    bool changeNumberBox(RouterState& state, ui::Node& node, float value)
    {
        const bool changed = ui::setNumberBoxValue(node, value);
        state.actions->editingChanged();
        if (changed && !node.content.onChange.empty())
            state.actions->action(node.content.onChange, node);
        return changed;
    }

    // Стрелка применяет шаг к введённому числу / An arrow steps from the typed number
    void commitNumberBox(RouterState& state, ui::Node& node, int direction)
    {
        const auto& content = node.content;
        float parsed = 0;
        if (!direction && content.originalNumberText && !ui::parseNumberBox(content, parsed))
        {
            node.content.text = *content.originalNumberText;
            node.content.caret = node.content.anchor = node.content.text.size();
            ui::markDirty(node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            return;
        }
        double value = ui::numberBoxDraft(content) + static_cast<double>(content.step) * direction;
        value = std::clamp(value, static_cast<double>(content.minimum), static_cast<double>(content.maximum));
        changeNumberBox(state, node, static_cast<float>(value));
    }

    bool numberBoxKey(RouterState& state, ui::Node& node, platform::Key key)
    {
        if (key != platform::Key::UP && key != platform::Key::DOWN && key != platform::Key::ENTER)
            return false;
        commitNumberBox(state, node, int(key == platform::Key::UP) - int(key == platform::Key::DOWN));
        return true;
    }

    int numberBoxArrow(const ui::Node& node, Vec2 point) noexcept
    {
        if (node.kind != ui::ElementKind::NUMBER_BOX)
            return 0;
        const Rect strip = ui::numberBoxStrip(node);
        const Vec2 local = ui::pointerToNode(node, point);
        if (!rectContains(strip, local))
            return 0;
        return local.y < strip.y + strip.height * 0.5f ? 1 : -1;
    }
}
