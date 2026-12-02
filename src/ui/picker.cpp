#include "gran/ui/picker.hpp"
#include "gran/style/property.hpp"

namespace gran::ui
{
    Node& pickerItems(Node& control)
    {
        return control.content.picker == PickerKind::CALENDAR ? control : *comboList(control);
    }

    std::string paddedNumber(int value, std::size_t width)
    {
        std::string digits = std::to_string(value);
        return std::string(width > digits.size() ? width - digits.size() : 0, '0') + digits;
    }

    namespace
    {
        void gridTracks(Node& node, style::PropertyId id, int count)
        {
            std::string tracks = "auto";
            for (int i = 1; i < count; ++i) tracks += ",auto";
            style::setDeclaration(node.declared.base, id, style::parsePropertyValue(style::propertyInfo(id), tracks));
        }

        void buildCells(Node& list, int rows, int columns)
        {
            gridTracks(list, style::PropertyId::ROWS, rows);
            gridTracks(list, style::PropertyId::COLUMNS, columns);
            for (int i = 0; i < rows * columns; ++i)
            {
                auto cell = std::make_unique<Node>();
                cell->kind = ElementKind::MENU_ITEM;
                style::setDeclaration(cell->declared.base, style::PropertyId::GRID_ROW, i / columns);
                style::setDeclaration(cell->declared.base, style::PropertyId::GRID_COLUMN, i % columns);
                appendChild(list, std::move(cell));
            }
        }

        void buildColors(Node& list)
        {
            constexpr const char* colors[] = {"#000000","#444444","#888888","#ffffff","#ff0000","#ff8800",
                "#ffff00","#008000","#00ffff","#0000ff","#800080","#ff00ff"};
            buildCells(list, 4, 3);
            for (std::size_t i = 0; i < list.children.size(); ++i)
            {
                Node& cell = *list.children[i];
                cell.content.text = cell.content.option = colors[i];
                const auto& background = style::propertyInfo(style::PropertyId::BACKGROUND);
                style::setDeclaration(cell.declared.base, background.id, style::parsePropertyValue(background, colors[i]));
                const auto& foreground = style::propertyInfo(style::PropertyId::COLOR);
                const bool dark = i == 0 || i == 1 || i == 7 || i == 9 || i == 10;
                style::setDeclaration(cell.declared.base, foreground.id, style::parsePropertyValue(foreground, dark ? "#ffffff" : "#000000"));
            }
        }
    }

    void buildPicker(Node& control)
    {
        Node& list = pickerItems(control);
        if (control.content.picker == PickerKind::COLOR)
        {
            control.content.editableCombo = true;
            buildColors(list);
        }
        else if (control.content.picker == PickerKind::TIME)
        {
            buildCells(list, 10, 6);
            refreshTime(control);
        }
        else
        {
            if (control.content.picker == PickerKind::CALENDAR) control.content.option = control.content.text;
            buildCells(list, 7, 7);
            refreshCalendar(control);
        }
        control.content.text = control.content.option;
    }
}
