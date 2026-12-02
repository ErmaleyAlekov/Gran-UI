#include "gran/app/internal/app_state.hpp"

namespace gran::app
{
    // Сообщения, отправленные до создания браузера, уходят в него сразу (он сам ждёт загрузки страницы)
    // Messages sent before the browser was created go into it at once (it waits for the page load itself)
    void openWebView(AppWindow& win, WebSlot& slot)
    {
        platform::WebViewOptions options;

        slot.created = true;
        // Без ОС браузеру некуда встать: элемент остаётся подложкой, как в сборке без браузера
        // Without an OS the browser has nowhere to go: the element stays a placeholder, as in a build without a browser
        if (win.shared.options.headless)
            return;
        if (!slot.node->suppressWebFallback)
        {
            slot.webFailed(0);
            return;
        }
        options.devTools = win.shared.options.debugLayer;
        slot.view = platform::createWebView(*win.window, slot, options);
    }

    void flushWebOutbox(WebSlot& slot)
    {
        while (slot.view && !slot.outbox.empty())
        {
            slot.view->postMessage(slot.outbox.front());
            slot.outbox.erase(slot.outbox.begin());
        }
    }

    /*
    ** Адрес важнее HTML: при source в браузер уходит адрес, иначе — текст тега как HTML.
    ** Передаётся только изменившееся (Application::navigate и loadHtml меняют узел).
    **
    ** The address wins over HTML: with source the browser gets the address, otherwise the tag text as HTML.
    ** Only the changed one is passed (Application::navigate and loadHtml change the node).
    */
    void sendContent(AppWindow& win, WebSlot& slot)
    {
        const ui::NodeContent& content = slot.node->content;

        if (!content.source.empty())
        {
            if (slot.contentSent && content.source == slot.source)
                return;
            slot.view->navigate(webSourceUrl(content.source, win.document.baseDirectory));
        }
        else
        {
            if (slot.contentSent && slot.source.empty() && content.text == slot.html)
                return;
            slot.view->loadHtml(content.text);
        }
        slot.source = content.source;
        slot.html = content.text;
        slot.contentSent = true;
    }
}
