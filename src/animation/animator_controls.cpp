#include "gran/animation/animator.hpp"

#include <algorithm>
#include <cmath>

namespace gran::animation
{
    // Один ход на элемент. Смена направления начинается из последнего показанного положения.
    // One run per control. A reversal starts at the last painted position.
    void Animator::syncControl(ui::Node& node)
    {
        using K = ui::ElementKind;
        if (node.kind == K::BUSY_INDICATOR || (node.kind == K::PROGRESS_BAR && node.content.indeterminate))
        {
            _controls.try_emplace(&node, ControlRun{0.0f, 0.0f, _now});
            return;
        }
        if (node.kind == K::PROGRESS_BAR)
        {
            _controls.erase(&node);
            node.controlPosition = -1.0f;
        }
        if (node.kind != K::SWITCH)
            return;
        const float target = static_cast<float>(node.content.checked);
        if (node.controlPosition < 0.0f)
            node.controlPosition = target;
        if (node.controlPosition == target)
        {
            _controls.erase(&node);
            return;
        }
        auto record = _controls.find(&node);
        if (record == _controls.end() || record->second.target != target)
            _controls[&node] = ControlRun{node.controlPosition, target, _now};
    }

    // Только видимые индикаторы удерживают цикл кадров. Бегунок в конце снимается с учёта.
    // Only visible indicators keep frames running. Finished switches leave the active set.
    bool Animator::tickControls()
    {
        bool running = false;
        for (auto it = _controls.begin(); it != _controls.end();)
        {
            ui::Node& node = *it->first;
            const ControlRun& run = it->second;
            const bool shown = ui::isShown(node);
            const double elapsed = std::max(0.0, _now - run.start);
            if (node.kind == ui::ElementKind::SWITCH)
            {
                const float t = shown ? static_cast<float>(std::min(1.0, elapsed / 0.15)) : 1.0f;
                node.controlPosition = t == 1.0f ? run.target : run.from + (run.target - run.from) * t;
                ui::markDirty(node, ui::DIRTY_PAINT);
                if (t == 1.0f)
                {
                    it = _controls.erase(it);
                    continue;
                }
            }
            else if (shown)
            {
                node.controlPosition = static_cast<float>(std::fmod(elapsed / 1.2 + 0.5, 1.0));
                ui::markDirty(node, ui::DIRTY_PAINT);
            }
            running = running || shown;
            ++it;
        }
        return running;
    }
}
