#include "gran/input/input_router.hpp"
#include "gran/ui/data_grid.hpp"

namespace gran::input
{
    namespace
    {
        // Узел отсекает потомков (overflow: hidden или прокрутка) / The node clips its descendants (overflow: hidden or a scroll)
        bool clipsChildren(const ui::Node& node) noexcept
        {
            return node.kind == ui::ElementKind::SCROLL
                || node.computed.overflow == static_cast<int>(style::Overflow::HIDDEN);
        }

        /*
        ** Точка приходит в координатах родителя и переводится обратным преобразованием узла
        ** в его координаты компоновки (поворот, масштаб, сдвиг CSS). Дети проверяются в обратном
        ** порядке (верхний нарисован последним). Вне отсекающего узла его потомков не видно;
        ** вне обычного — потомки ещё могут выступать за его край.
        **
        ** The point comes in the parent coordinates and is turned by the node inverse transform
        ** into its layout coordinates (the CSS rotation, scale, shift). The children are checked in reverse
        ** order (the top one is painted last). Outside a clipping node its descendants are not visible;
        ** outside a plain one the descendants may still stick out of its edge.
        */
        struct HitPath
        {
            Affine2D matrix;
            Vec2 point;
            float minimum = 0;
            bool invertible = true;
        };

        ui::Node* hitNode(ui::Node& node, Vec2 windowPoint, HitPath path, const ui::Node* layer)
        {
            Affine2D inverse;

            // Слой (Popup, Dialog) проверяется отдельно (hitLayer), до дерева / A layer (a Popup, a Dialog) is checked separately (hitLayer), before the tree
            if (ui::isLayer(node) && &node != layer)
                return nullptr;
            if (!ui::locallyVisible(node)) return nullptr;
            if (node.minimumHitSize >= 0) path.minimum = node.minimumHitSize;
            const auto transform = ui::nodeTransform(node);
            path.matrix = affineMultiply(path.matrix, transform);
            path.invertible = path.invertible && affineInvert(transform, inverse);
            if (path.invertible) path.point = affineApply(inverse, path.point);
            const bool inside = path.invertible && rectContains(node.layout.frame, path.point);
            if (!inside && clipsChildren(node))
                return ui::minimumHitPoint(node, path.matrix, path.minimum, windowPoint, path.point) ? &node : nullptr;
            for (std::size_t index = node.children.size(); index > 0; --index)
            {
                // Ячейка строки таблицы ловит мышь, только где видна (столбец вне окна прокрутки, под закреплёнными — нет)
                // A table line cell catches the mouse only where it is visible (a column outside the scroll viewport, under the frozen ones — no)
                if (!ui::gridCellVisibleAt(node, index - 1, path.point.x))
                    continue;
                ui::Node* hit = hitNode(*node.children[index - 1], windowPoint, path, layer);
                if (hit != nullptr)
                    return hit;
            }
            if (inside || ui::minimumHitPoint(node, path.matrix, path.minimum, windowPoint, path.point))
                return &node;
            return nullptr;
        }
    }

    // Попадание от корня / A hit from the root
    ui::Node* hitTest(ui::Node& root, Vec2 point)
    {
        return hitNode(root, point, {{}, point, ui::inheritedHitSize(root.parent)}, nullptr);
    }

    // Слой живёт в координатах окна: преобразования предков не применяются / A layer lives in window coordinates: the ancestor transforms are not applied
    ui::Node* hitLayer(ui::Node& popup, Vec2 point)
    {
        if (ui::insideSuppressedWebFallback(popup))
            return nullptr;
        return hitNode(popup, point, {{}, point, ui::inheritedHitSize(popup.parent)}, &popup);
    }
}
