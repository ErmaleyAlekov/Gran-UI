#include "gran/ui/layer_visit.hpp"
#include "gran/input/input_router.hpp"
#include <unordered_set>

namespace gran::input
{
    const std::vector<OpenLayer>& InputRouter::openLayers() const noexcept
    {
        return _state.layers;
    }

    const ui::Node* InputRouter::nodeAt(Vec2 point) const
    {
        return pickNode(_state, point);
    }

    // Видимые по привязке слои лежат в порядке документа под явно открытыми слоями.
    // Layers shown through bindings stay in document order below explicitly opened layers.
    void InputRouter::syncVisibleLayers()
    {
        std::unordered_set<const ui::Node*> opened;
        for (const auto& layer : _state.layers)
            if (!layer.fromVisibility && layer.node->visible) opened.insert(layer.node);
        std::vector<OpenLayer> ordered;
        ui::visitVisibleLayers(*_state.root, [&](ui::Node& node)
        {
            if (!opened.count(&node))
                ordered.push_back({&node, nullptr, true});
        });
        for (const auto& layer : _state.layers)
            if (!layer.fromVisibility && layer.node->visible) ordered.push_back(layer);
        _state.layers.swap(ordered);
    }
}
