#include "gran/app/internal/layout_panel.hpp"
#include "gran/layout/internal/layout_internal.hpp"

namespace gran::app::panel
{
    // Геометрия выражена в логических пикселях компоновщика.
    // Geometry is expressed in logical layout pixels.
    static void frameRow(Element& group, const char* name, float value)
    {
        child(group, "Text").setTextContent(std::string(name) + ": " + number(value) + "px");
    }

    // Каждая группа описывает один прямоугольник в координатах компоновки.
    // Each group describes one rectangle in layout coordinates.
    static void frameGroup(Element& rows, const char* id, Message title, const Rect& frame)
    {
        auto& group = child(rows, "Stack");
        group.setAttribute("id", id);
        child(group, "Text").setTextContent(i18n::format(title));
        frameRow(group, "x", frame.x);
        frameRow(group, "y", frame.y);
        frameRow(group, "width", frame.width);
        frameRow(group, "height", frame.height);
    }

    // Оба прямоугольника фиксируются перед открытием диалога.
    // Capture both rectangles before opening the dialog.
    void layoutFramesPage(Element& tabs, const ui::Node& target)
    {
        auto& rows = page(tabs, Message::LAYOUT_FRAMES);
        rows.setAttribute("id", "layout-frames");
        rows.setAttribute("spacing", "8");
        const auto frame = target.layout.frame;
        const auto content = rectDeflate(frame, layout::internal::contentInsets(target.computed));
        frameGroup(rows, "layout-frame-outer", Message::LAYOUT_OUTER_FRAME, frame);
        frameGroup(rows, "layout-frame-content", Message::LAYOUT_CONTENT_FRAME, content);
    }
}
