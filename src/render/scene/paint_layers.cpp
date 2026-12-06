#include "gran/ui/layer_visit.hpp"
#include "gran/render/internal/scene_internal.hpp"

#include "gran/input/input_router.hpp"

#include <cmath>

namespace gran::render::internal
{
    namespace
    {
        // Размах стрелки в кеглях текста узла / The arrow span in the node font sizes
        constexpr float MARK_SIZE = 0.28f;

        /*
        ** Затемнение под модальным диалогом: прямоугольник на всё окно цветом scrim, умноженным
        ** на прозрачность диалога (затемнение появляется и исчезает вместе с ним).
        **
        ** The dimming under a modal dialog: a rectangle over the whole window in the scrim color multiplied
        ** by the dialog opacity (the dimming appears and disappears together with it).
        */
        void paintScrim(const ui::Node& dialog, const PaintState& base, SceneContext& context)
        {
            Color color = dialog.computed.scrim;

            color.a *= dialog.computed.opacity * base.opacity;
            if (color.a <= 0.0f)
                return;
            emitBox(ControlBox{context.viewport, 0.0f, color, color, 0.0f}, 0.0f, base, context);
        }

        void paintLayer(const ui::Node& layer, const PaintState& base, SceneContext& context)
        {
            if (layer.kind == ui::ElementKind::DIALOG)
                paintScrim(layer, base, context);
            context.layer = &layer;
            paintNode(layer, base, context);
            context.layer = nullptr;
        }
    }

    // В окне рисуем по порядку открытия, в отдельной сцене без маршрутизатора — по порядку документа.
    // A window paints layers in opening order; a standalone scene without a router uses document order.
    void paintPopups(const ui::Node& node, const PaintState& base, SceneContext& context)
    {
        if (context.resources.openLayers)
        {
            for (const input::OpenLayer& entry : *context.resources.openLayers)
            {
                if (ui::isShown(*entry.node))
                    paintLayer(*entry.node, base, context);
            }
            return;
        }
        ui::visitVisibleLayers(node, [&](const ui::Node& layer) { paintLayer(layer, base, context); });
    }

    // Стрелка — в середине правого отступа (ComboBox) или у правого края содержимого (пункт с подменю); у пункта без подменю — подпись сочетания
    // The arrow is in the middle of the right padding (a ComboBox) or at the right content edge (an item with a submenu); an item without a submenu gets the shortcut label
    void paintMark(const ui::Node& node, const PaintState& state, SceneContext& context)
    {
        const style::ComputedStyle& style = node.computed;
        Rect content = contentRect(node);
        float size = std::round(style.fontSize * MARK_SIZE * 2.0f) * 0.5f;
        Chevron mark{Vec2{content.x + content.width - size, content.y + content.height * 0.5f}, Vec2{1.0f, 0.0f},
            size, colorWithOpacity(style.color, 0.65f)};

        if (ui::isExpanderHeader(node))
        {
            mark.center.x = content.x + content.width + style.padding.right * 0.5f;
            if (node.parent->content.checked) mark.direction = Vec2{0.0f, 1.0f};
        }
        if (node.kind == ui::ElementKind::MENU_ITEM && (ui::submenuOf(node) == nullptr || ui::isMenuBarItem(node)))
        {
            paintShortcut(node, state, context);
            return;
        }
        if (node.kind == ui::ElementKind::TAB_HEADER || node.kind == ui::ElementKind::DOCK_TITLE)
        {
            paintTabClose(node, state, context);
            return;
        }
        if (node.kind == ui::ElementKind::COMBO_BOX)
        {
            mark.center.x = content.x + content.width + style.padding.right * 0.5f;
            mark.direction = Vec2{0.0f, 1.0f};
        }
        // Кнопка «ещё» панели: стрелка вниз по центру / The toolbar "more" button: a down arrow in the center
        if (node.kind == ui::ElementKind::TOOL_MORE)
        {
            mark.center.x = content.x + content.width * 0.5f;
            mark.direction = Vec2{0.0f, 1.0f};
        }
        emitChevron(mark, state, context);
    }
}
