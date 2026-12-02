#include "gran/ui/picker.hpp"
#include "gran/data/cell_value.hpp"
#include <ctime>

namespace gran::ui
{
    namespace
    {
        int monthDays(int year, int month)
        {
            constexpr int lengths[] = {31,28,31,30,31,30,31,31,30,31,30,31};
            const bool leap = year % 4 == 0 && (year % 100 != 0 || year % 400 == 0);
            return lengths[month - 1] + (month == 2 && leap);
        }

        int mondayOffset(int year, int month)
        {
            constexpr int offsets[] = {0,3,2,5,0,3,5,1,4,6,2,4};
            if (month < 3) --year;
            return (year + year / 4 - year / 100 + year / 400 + offsets[month - 1]) % 7;
        }

        void initialMonth(NodeContent& content)
        {
            std::string date = content.option;
            if (data::normalizeValue(data::ColumnType::DATE, date) && date.size() == 10)
            {
                content.pickerYear = std::stoi(date.substr(0, 4));
                content.pickerMonth = std::stoi(date.substr(5, 2));
                return;
            }
            const auto now = std::time(nullptr);
            std::tm local{};
#ifdef _WIN32
            localtime_s(&local, &now);
#else
            localtime_r(&now, &local);
#endif
            content.pickerYear = local.tm_year + 1900;
            content.pickerMonth = local.tm_mon + 1;
        }
    }

    void refreshCalendar(Node& control)
    {
        auto& c = control.content;
        if (c.pickerMonth == 0) initialMonth(c);
        auto& items = pickerItems(control).children;
        if (items.size() < 49) return;
        const auto month = paddedNumber(c.pickerYear, 4) + "-" + paddedNumber(c.pickerMonth, 2);
        const int first = mondayOffset(c.pickerYear, c.pickerMonth);
        for (int i = 0; i < 49; ++i)
        {
            auto& cell = *items[i];
            int day = i - 6 - first;
            bool valid = i >= 7 && day > 0 && day <= monthDays(c.pickerYear, c.pickerMonth);
            cell.visible = valid || i == 0 || i == 3 || i == 6;
            cell.content.option = valid ? month + "-" + paddedNumber(day, 2) : std::string{};
            cell.content.text = valid ? std::to_string(day) : i == 0 ? "‹" : i == 6 ? "›" : month;
            cell.content.accessibleName = valid ? cell.content.option : cell.content.text;
            setEnabled(cell, i != 3 && !(i == 0 && month == "0001-01") && !(i == 6 && month == "9999-12"));
            setChecked(cell, valid && cell.content.option == c.option);
            markDirty(cell, DIRTY_LAYOUT | DIRTY_PAINT);
        }
    }
}
