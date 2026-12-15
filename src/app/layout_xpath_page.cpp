#include "gran/app/internal/layout_panel.hpp"
#include "gran/app/commands.hpp"

namespace gran::app::panel
{
    // Поле и результат принадлежат текущему диалогу.
    // Both the query and its result belong to the current dialog.
    void xpathPage(Element& tabs)
    {
        auto& rows = page(tabs, Message::INSPECT_XPATH);
        auto& query = field(rows, "layout-xpath-query", Message::INSPECT_XPATH_QUERY, false);
        query.setAttribute("value", "//Button");
        button(rows, "xpath", Message::INSPECT_XPATH_RUN);
        auto& result = child(rows, "Text");
        result.setAttribute("id", "layout-xpath-result");
        result.setAttribute("textWrap", "wrap");
    }

    // Ошибка заменяет предыдущий результат, поле выражения остаётся доступно.
    // An error replaces the previous result while keeping the query editable.
    void runXPath(AppWindow& win, ui::Node& panel)
    {
        auto* output = ui::findNode(panel, "layout-xpath-result");
        if (!output) return;
        std::string result;
        try
        {
            result = queryWindowTree(*win.document.root, value(panel, "layout-xpath-query"));
        }
        catch (const std::exception& error)
        {
            result = i18n::format(Message::INSPECT_XPATH_ERROR, {error.what()});
        }
        writeProperty(*win.shared.owner, *output, "text", result);
    }
}
