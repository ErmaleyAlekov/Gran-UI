#include "gran/app/internal/layout_panel.hpp"

#include <iomanip>
#include <locale>
#include <sstream>

namespace gran::app::panel
{
    // Время окна фиксируется вместе с причиной перерисовки узла.
    // Snapshot the window timing alongside the node's redraw reason.
    static std::string frameTime(const AppWindow& win)
    {
        if (!win.lastFrameMilliseconds) return i18n::format(Message::LAST_FRAME_UNRECORDED);
        std::ostringstream value;
        value.imbue(std::locale::classic());
        value << std::fixed << std::setprecision(3) << *win.lastFrameMilliseconds;
        return i18n::format(Message::LAST_FRAME_TIME, {value.str()});
    }

    // Снимок последнего явного изменения выбранного узла при открытии.
    // Snapshot the selected node's last explicit change when opening the inspector.
    void redrawReasonPage(Element& tabs, const ui::Node& target, const AppWindow& win)
    {
        auto& rows = page(tabs, Message::REDRAW_REASON);
        rows.setAttribute("id", "layout-redraw-reason");
        const auto add = [&](Message reason) { child(rows, "Text").setTextContent(i18n::format(reason)); };
        if (target.lastChange & ui::DIRTY_STYLE) add(Message::REDRAW_STYLE);
        if (target.lastChange & ui::DIRTY_LAYOUT) add(Message::REDRAW_LAYOUT);
        if (target.lastChange & ui::DIRTY_PAINT) add(Message::REDRAW_PAINT);
        if (!target.lastChange) add(Message::REDRAW_UNRECORDED);
        auto& timing = child(rows, "Text");
        timing.setAttribute("id", "layout-last-frame-time");
        timing.setTextContent(frameTime(win));
    }
}
