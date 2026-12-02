#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/app/internal/web_slots.hpp"
#include "gran/app/internal/app_state.hpp"
#include "gran/platform/internal/web_message_limits.hpp"
#include <string_view>
#include <stdexcept>
#ifdef GRAN_HAS_WEBVIEW2
#include <windows.h>
#include <objbase.h>
#include <thread>
#endif

namespace
{
    struct RecordingView final : gran::platform::WebView
    {
        std::string received;
        bool interrupt = true;
        void navigate(const std::string&) override {}
        void loadHtml(const std::string&) override {}
        void setBounds(const gran::Rect&, const gran::Rect&) override {}
        void setVisible(bool) override {}
        void postMessage(const std::string& message) override
        {
            if (message == "B" && interrupt)
            {
                interrupt = false;
                throw std::runtime_error("interrupted");
            }
            received += message;
        }
    };

    void testWebQueueRetry()
    {
        gran::Application::State state;
        gran::app::AppWindow window(state);
        gran::ui::Node page;
        gran::app::WebSlot slot(window, page);
        slot.view = std::make_unique<RecordingView>();
        slot.outbox = {"A", "B", "C"};
        TEST_ASSERT_THROWS(gran::app::flushWebOutbox(slot), std::runtime_error);
        TEST_ASSERT(slot.outbox.size() == 2 && slot.outbox.front() == "B");
        gran::app::flushWebOutbox(slot);
        TEST_ASSERT(slot.outbox.empty() && static_cast<RecordingView&>(*slot.view).received == "ABC");
    }

    void testWebQueueLimits()
    {
        gran::Application app;
        app.loadString(R"(<Window><WebView id="page"/></Window>)");
        auto& page = *app.find("page");
        gran::Application::State state;
        gran::app::AppWindow window(state);
        gran::app::WebSlot slot(window, page);
        const std::string oversized(gran::platform::WEB_TEXT_LIMIT + 1, 'x');
        TEST_ASSERT_THROWS(app.postWebMessage(page, oversized), gran::GranException);
        slot.webMessage(oversized);
        TEST_ASSERT(state.webInbox.empty());
        for (std::size_t i = 0; i < gran::platform::WEB_QUEUE_LIMIT; ++i)
        {
            app.postWebMessage(page, "pending");
            slot.webMessage("accepted");
        }
        TEST_ASSERT_THROWS(app.postWebMessage(page, "overflow"), gran::GranException);
        slot.webMessage("overflow");
        TEST_ASSERT(state.webInbox.size() == gran::platform::WEB_QUEUE_LIMIT);
        TEST_ASSERT(state.webInbox.back().text == "accepted");
    }

    void testWebSourceUrl()
    {
        TEST_ASSERT(gran::app::webSourceUrl("https://example.org/a?b=1", "C:/web") == "https://example.org/a?b=1");
        TEST_ASSERT(gran::app::webSourceUrl("about:blank", "C:/web") == "about:blank");
        TEST_ASSERT(gran::app::webSourceUrl("data:text/html,x", "C:/web") == "data:text/html,x");
#ifdef _WIN32
        TEST_ASSERT(gran::app::webSourceUrl("page.html", "C:/web") == "file:///C:/web/page.html");
        TEST_ASSERT(gran::app::webSourceUrl("my page#1.html", "C:/web") == "file:///C:/web/my%20page%231.html");
        TEST_ASSERT(gran::app::webSourceUrl("C:/abs/x.html", "C:/web") == "file:///C:/abs/x.html");
#else
        TEST_ASSERT(gran::app::webSourceUrl("page.html", "/web") == "file:///web/page.html");
        TEST_ASSERT(gran::app::webSourceUrl("my page#1.html", "/web") == "file:///web/my%20page%231.html");
        TEST_ASSERT(gran::app::webSourceUrl("/abs/x.html", "/web") == "file:///abs/x.html");
#endif
    }

    void testWebViewBehavior()
    {
        gran::Application app;
        app.loadString(R"(<Window><Stack><WebView id="w" width="100" height="80" source="https://example.org"/><Text id="t">x</Text></Stack></Window>)");

        auto* w = app.find("w");
        TEST_ASSERT(w != nullptr);
        TEST_ASSERT(w->kind == gran::ui::ElementKind::WEB_VIEW);
        TEST_ASSERT(w->content.source == "https://example.org");

        app.navigate(*w, "about:blank");
        TEST_ASSERT(w->content.source == "about:blank");

        app.loadHtml(*w, "<p>hi</p>");
        TEST_ASSERT(w->content.source.empty());
        TEST_ASSERT(w->content.text == "<p>hi</p>");

        app.postWebMessage(*w, "m");

        auto* t = app.find("t");
        TEST_ASSERT_THROWS(app.postWebMessage(*t, "m"), gran::GranException);
        TEST_ASSERT_THROWS(app.navigate(*t, "about:blank"), gran::GranException);
    }

    void testWebViewFallbackMarkup()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        TEST_ASSERT(app.variable("webViewAvailable") == "false");
        app.setVariableBoolean("webViewAvailable", true);
        TEST_ASSERT(app.variable("webViewAvailable") == "false");
        app.loadString(R"(<Window><Stack>
            <WebView id="external" source="about:blank"><Text id="fallback" width="80" height="25">External fallback</Text></WebView>
            <WebView id="inline"><![CDATA[<p>Inline HTML</p>]]><Text>Inline fallback</Text></WebView>
            <Text id="online" visible="{$webViewAvailable}">Online</Text>
            </Stack></Window>)");
        auto* external = app.find("external");
        const auto* html = app.find("inline");
        const auto* fallback = app.find("fallback");
        TEST_ASSERT(external != nullptr && html != nullptr && fallback != nullptr);
        TEST_ASSERT(external->content.source == "about:blank" && external->content.text.empty());
        TEST_ASSERT(html->content.text == "<p>Inline HTML</p>" && html->children.size() == 1);
        auto& added = app.appendMarkup(*external, R"(<Button>Retry</Button>)");
        TEST_ASSERT(added.parent == external && external->content.text.empty());
        gran::AppDriver driver(app);
        driver.start();
        TEST_ASSERT(fallback->layout.frame.width == 80.0f && fallback->layout.frame.height == 25.0f);
        TEST_ASSERT(app.find("online") && !app.find("online")->visible);
    }

    void testWebViewFailureRestoresOnlyAffectedFallback()
    {
        gran::Application::State state;
        gran::app::AppWindow window(state);
        gran::ui::Node first;
        gran::ui::Node second;
        gran::ui::Node fallback;
        gran::ui::Node authorHidden;
        gran::ui::Node otherFallback;
        first.kind = second.kind = gran::ui::ElementKind::WEB_VIEW;
        fallback.parent = &first;
        authorHidden.parent = &first;
        authorHidden.visible = false;
        otherFallback.parent = &second;
        first.suppressWebFallback = second.suppressWebFallback = true;
        auto& failed = gran::app::webSlot(window, first);
        auto& working = gran::app::webSlot(window, second);
        failed.view = std::make_unique<RecordingView>();
        working.view = std::make_unique<RecordingView>();
        TEST_ASSERT(!gran::ui::locallyVisible(fallback) && !gran::ui::locallyVisible(otherFallback));
        failed.webFailed(0);
        gran::app::applyWebFailures(window);
        TEST_ASSERT(failed.view == nullptr && working.view != nullptr);
        TEST_ASSERT(gran::ui::locallyVisible(fallback) && !gran::ui::locallyVisible(otherFallback));
        TEST_ASSERT(!gran::ui::locallyVisible(authorHidden));
    }

    void testWebViewMarkupException()
    {
        gran::Application app;
        TEST_ASSERT_THROWS(app.loadString(R"(<Window><WebView source="a.html">текст</WebView></Window>)"), gran::MarkupException);
    }

#ifdef GRAN_HAS_WEBVIEW2
    // Отдельный поток изолирует режим COM от других тестов.
    // A dedicated thread isolates the COM apartment mode from other tests.
    void testWebViewUnavailableInMta()
    {
        HRESULT initialized = E_UNEXPECTED;
        bool available = true;
        std::thread worker([&initialized, &available]() {
            initialized = CoInitializeEx(nullptr, COINIT_MULTITHREADED);
            if (SUCCEEDED(initialized))
            {
                available = gran::platform::webViewAvailable();
                CoUninitialize();
            }
        });
        worker.join();
        TEST_ASSERT(SUCCEEDED(initialized));
        TEST_ASSERT(!available);
    }
#endif
}

namespace suites
{
    void registerWebViewTests(test::TestRunner& runner)
    {
        runner.add("web source url: basic functionality", testWebSourceUrl);
        runner.add("web view: basic behavior", testWebViewBehavior);
        runner.add("web view: bounded queues", testWebQueueLimits);
        runner.add("web view: retry pending messages", testWebQueueRetry);
        runner.add("web view: markup exception", testWebViewMarkupException);
        runner.add("web view: fallback markup and layout", testWebViewFallbackMarkup);
        runner.add("web view: fallback failure isolation", testWebViewFailureRestoresOnlyAffectedFallback);
#ifdef GRAN_HAS_WEBVIEW2
        runner.add("web view: MTA cannot host WebView2", testWebViewUnavailableInMta);
#endif
    }
}
