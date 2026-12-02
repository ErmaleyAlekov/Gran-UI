#include "gran/ui/picker.hpp"

#include <charconv>

namespace gran::ui
{
    // Сначала выбирается час, затем одна из шестидесяти минут.
    // Select an hour first, then one of sixty minutes.
    void refreshTime(Node& control)
    {
        int hour = control.content.pickerHour;
        auto& cells = pickerItems(control).children;
        for (std::size_t i = 0; i < cells.size(); ++i)
        {
            auto& cell = *cells[i];
            cell.visible = hour >= 0 || i < 24;
            cell.content.text = paddedNumber(static_cast<int>(i), 2);
            cell.content.option = hour < 0 ? cell.content.text : paddedNumber(hour, 2) + ":" + cell.content.text;
            cell.content.accessibleName = cell.content.option;
            markDirty(cell, DIRTY_LAYOUT | DIRTY_PAINT);
        }
    }

    bool navigatePicker(Node& control, const Node& item)
    {
        auto& c = control.content;
        if (c.picker == PickerKind::TIME && c.pickerHour < 0)
        {
            const auto& option = item.content.option;
            const char* end = option.data() + option.size();
            int hour = 0;
            const auto parsed = std::from_chars(option.data(), end, hour);
            if (parsed.ec != std::errc{} || parsed.ptr != end || hour < 0 || hour >= 24)
                return true;
            c.pickerHour = hour;
            refreshTime(control);
            return true;
        }
        if ((c.picker == PickerKind::DATE || c.picker == PickerKind::CALENDAR) && item.content.option.empty())
        {
            auto& cells = pickerItems(control).children;
            if (cells.size() < 49) return false;
            if (&item == cells[0].get()) --c.pickerMonth;
            if (&item == cells[6].get()) ++c.pickerMonth;
            if (c.pickerMonth == 0) { --c.pickerYear; c.pickerMonth = 12; }
            if (c.pickerMonth == 13) { ++c.pickerYear; c.pickerMonth = 1; }
            refreshCalendar(control);
            return true;
        }
        return false;
    }
}
