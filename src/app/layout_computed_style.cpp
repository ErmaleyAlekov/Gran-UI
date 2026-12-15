#include "gran/app/internal/layout_panel.hpp"

#include <limits>
#include <locale>
#include <sstream>

namespace gran::app::panel
{
    // Значения свойств используют десятичную точку в обеих локалях.
    // Property values use a decimal point in both locales.
    std::string number(float value)
    {
        std::ostringstream out;
        out.imbue(std::locale::classic());
        out.precision(std::numeric_limits<float>::max_digits10);
        out << value;
        return out.str();
    }

    // Проценты и auto сохраняются до этапа компоновки.
    // Percentages and auto remain unresolved until layout.
    static std::string length(style::Length value)
    {
        if (value.unit == style::LengthUnit::AUTO) return "auto";
        return number(value.value) + (value.unit == style::LengthUnit::PERCENT ? "%" : "px");
    }

    // Имена свойств соответствуют атрибутам разметки.
    // Property names match the markup attributes.
    static void property(Element& rows, const char* name, const std::string& value)
    {
        child(rows, "Text").setTextContent(std::string(name) + ": " + value);
    }

    // Снимок каскада выбранного узла в момент открытия инспектора.
    // Snapshot the selected node's cascade when opening the inspector.
    void computedStylePage(Element& tabs, const style::ComputedStyle& computed)
    {
        auto& rows = page(tabs, Message::LAYOUT_COMPUTED_STYLE);
        rows.setAttribute("id", "layout-computed-style");
        property(rows, "width", length(computed.width));
        property(rows, "height", length(computed.height));
        property(rows, "grow", number(computed.grow));
        property(rows, "shrink", number(computed.shrink));
        property(rows, "spacing", number(computed.spacing) + "px");
        property(rows, "zIndex", std::to_string(computed.zIndex));
        property(rows, "opacity", number(computed.opacity));
        property(rows, "fontFamily", computed.fontFamily);
        property(rows, "fontSize", number(computed.fontSize) + "px");
        property(rows, "fontWeight", std::to_string(computed.fontWeight));
        property(rows, "lineHeight", number(computed.lineHeight));
        property(rows, "letterSpacing", number(computed.letterSpacing) + "px");
    }
}
