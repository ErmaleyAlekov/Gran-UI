#ifndef GRAN_UI_PICKER_HPP
#define GRAN_UI_PICKER_HPP
#include "gran/ui/node.hpp"

namespace gran::ui
{
    // Ячейки календаря и палитры остаются на месте при смене страницы.
    // Calendar and palette cells keep their identities across page changes.
    void buildPicker(Node& control);
    void refreshCalendar(Node& control);
    void refreshTime(Node& control);
    bool navigatePicker(Node& control, const Node& item);
    Node& pickerItems(Node& control);
    std::string paddedNumber(int value, std::size_t width);
    void setTags(Node& control, const std::string& values);
    bool editTag(Node& control, Node& part);
}
#endif
