#include "gran/app/internal/app_state.hpp"
#include "gran/core/i18n.hpp"
#include "gran/platform/internal/web_message_limits.hpp"

#include <cstdio>
#include "gran/log/log.hpp"

namespace gran::app
{
    namespace
    {
        // Код ОС шестнадцатеричным (HRESULT так и ищут в документации) / The OS code in hexadecimal (an HRESULT is looked up this way)
        std::string hexCode(long long code)
        {
            char text[20] = {};

            std::snprintf(text, sizeof(text), "%08llX", static_cast<unsigned long long>(code) & 0xFFFFFFFFull);
            return text;
        }
    }

    WebSlot::WebSlot(AppWindow& owner, ui::Node& webView) noexcept
        : window(owner), node(&webView)
    {
    }

    // Вызывается из колбэка браузера: исключение (нехватка памяти) не выходит наружу — строка теряется
    // Called from a browser callback: an exception (out of memory) does not escape — the string is lost
    void WebSlot::webMessage(const std::string& message) noexcept
    {
        if (!platform::webQueueAccepts(window.shared.webInbox.size(), message.size()))
            return;
        try
        {
            window.shared.webInbox.push_back(WebMessage{node, message});
        }
        catch (...)
        {
            return;
        }
    }

    // Сообщение — один раз на слот: повторные отказы того же браузера не засоряют журнал
    // The message is once per slot: repeated refusals of the same browser do not clutter the log
    void WebSlot::webFailed(long long code) noexcept
    {
        if (failed)
            return;
        failed = true;
        window.changed = true;
        try
        {
            // Код 0 — браузера нет в сборке (заглушка web_view_fallback.cpp) / The code 0 — the build has no browser (the web_view_fallback.cpp stub)
            if (code == 0)
                log::write(log::Level::WARNING, "webview", i18n::format(i18n::Message::WEBVIEW_NOT_BUILT));
            else
                log::write(log::Level::WARNING, "webview", i18n::format(i18n::Message::WEBVIEW_UNAVAILABLE, {hexCode(code)}));
        }
        catch (...)
        {
            return;
        }
    }
}
