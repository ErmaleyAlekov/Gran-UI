#include "framework/test_framework.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/a11y/scroll.hpp"

#ifdef _WIN32
#include "gran/platform/win32/internal/uia_element.hpp"
#include <limits>
#endif

namespace
{
    const char* const MARKUP = R"(<Window width="400" height="400"><Stack>
      <ComboBox id="combo"><MenuItem text="One"/></ComboBox>
      <Tabs id="tabs"><Tab text="One" value="one"><Text>A</Text></Tab><Tab text="Two" value="two"><Text>B</Text></Tab></Tabs>
      <Scroll id="area" direction="vertical" height="100" padding="10"><Box height="400"/></Scroll>
    </Stack></Window>)";

    gran::AppOptions options()
    {
        gran::AppOptions setup;
        setup.headless = true;
        setup.backend = gran::rhi::BackendKind::NONE;
        return setup;
    }

    void controls()
    {
        using namespace gran;
        Application app(options());
        app.loadString(MARKUP);
        AppDriver driver(app);
        driver.start();
        auto& tree = *driver.window().state().accessTree;
        auto* combo = app.find("combo");
        TEST_ASSERT(a11y::patternsOf(*combo) & a11y::PATTERN_EXPAND);
        TEST_ASSERT(a11y::postRequest(tree, {a11y::Request::EXPAND, combo, {}, 0.0f}));
        driver.settle();
        TEST_ASSERT(a11y::expandStateOf(*combo) == a11y::ExpandState::EXPANDED);
        TEST_ASSERT(a11y::postRequest(tree, {a11y::Request::COLLAPSE, combo, {}, 0.0f}));
        driver.settle();
        TEST_ASSERT(a11y::expandStateOf(*combo) == a11y::ExpandState::COLLAPSED);
        auto& tabs = *app.find("tabs");
        TEST_ASSERT(a11y::patternsOf(tabs) & a11y::PATTERN_SELECTION);
        TEST_ASSERT(a11y::selectedItems(tabs).size() == 1);
        auto* header = tabs.children.front()->children.back().get();
        TEST_ASSERT(a11y::postRequest(tree, {a11y::Request::SELECT, header, {}, 0.0f}));
        driver.settle();
        TEST_ASSERT(a11y::selectedItems(tabs).front() == header);
    }

    void scroll()
    {
        using namespace gran;
        Application app(options());
        app.loadString(MARKUP);
        AppDriver driver(app);
        driver.start();
        auto& area = *app.find("area");
        TEST_ASSERT(a11y::scrollAxis(area, false).percent() == -1.0);
        TEST_ASSERT(a11y::scrollAxis(area, true).viewport == 80.0);
        a11y::AccessRequest req{a11y::Request::SET_SCROLL_PERCENT, &area, {}, 0.0f};
        req.vertical = 50;
        auto& tree = *driver.window().state().accessTree;
        TEST_ASSERT(a11y::postRequest(tree, req));
        driver.settle();
        TEST_ASSERT(a11y::scrollAxis(area, true).percent() == 50.0);
        req.kind = a11y::Request::SCROLL_BY;
        req.horizontal = 0;
        req.vertical = -2;
        TEST_ASSERT(a11y::postRequest(tree, req));
        driver.settle();
        TEST_ASSERT(area.layout.scrollOffset.y == 80.0f);
    }
}

namespace suites
{
#ifdef _WIN32
    void nativeOverflowSelection()
    {
        using namespace gran;
        Application app(options());
        app.loadString(R"(<Window width="150" height="120"><Tabs width="55" id="tabs" overflowMenu="true">
          <Tab text="A long selected page"><Text>A</Text></Tab><Tab text="Another page"><Text>B</Text></Tab></Tabs></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& tabs = *app.find("tabs");
        TEST_ASSERT(a11y::overflowSelection(*tabs.children.front()->children.front()));
        auto host = std::make_shared<platform::win32::UiaHost>();
        host->tree = driver.window().state().accessTree;
        auto* provider = platform::win32::elementFor(host, &tabs);
        SAFEARRAY* items = nullptr;
        TEST_ASSERT(provider->GetSelection(&items) == S_OK && items);
        LONG index = 0;
        IUnknown* item = nullptr;
        TEST_ASSERT(SafeArrayGetElement(items, &index, &item) == S_OK && item);
        ISelectionItemProvider* selection = nullptr;
        TEST_ASSERT(item->QueryInterface(__uuidof(ISelectionItemProvider), reinterpret_cast<void**>(&selection)) == S_OK);
        BOOL selected = FALSE;
        TEST_ASSERT(selection->get_IsSelected(&selected) == S_OK && selected);
        selection->Release();
        item->Release();
        SafeArrayDestroy(items);
        provider->Release();
    }

    void nativeScroll()
    {
        using namespace gran;
        Application app(options());
        app.loadString(MARKUP);
        AppDriver driver(app);
        driver.start();
        auto host = std::make_shared<platform::win32::UiaHost>();
        host->tree = driver.window().state().accessTree;
        auto& area = *app.find("area");
        auto* element = platform::win32::elementFor(host, &area);
        IUnknown* pattern = nullptr;
        TEST_ASSERT(element->GetPatternProvider(UIA_ScrollPatternId, &pattern) == S_OK && pattern);
        IScrollProvider* provider = nullptr;
        TEST_ASSERT(pattern->QueryInterface(__uuidof(IScrollProvider), reinterpret_cast<void**>(&provider)) == S_OK);
        double percent = 0;
        TEST_ASSERT(provider->get_HorizontalScrollPercent(&percent) == S_OK && percent == -1.0);
        TEST_ASSERT(provider->SetScrollPercent(-1, std::numeric_limits<double>::quiet_NaN()) == E_INVALIDARG);
        TEST_ASSERT(provider->SetScrollPercent(-1, 100) == S_OK);
        driver.settle();
        TEST_ASSERT(provider->get_VerticalScrollPercent(&percent) == S_OK && percent == 100);
        area.enabled = false;
        TEST_ASSERT(provider->Scroll(ScrollAmount_NoAmount, ScrollAmount_NoAmount) == static_cast<HRESULT>(UIA_E_ELEMENTNOTENABLED));
        provider->Release();
        pattern->Release();
        element->Release();
    }
#endif
    void registerControlPatternTests(test::TestRunner& runner)
    {
        runner.add("access controls: combo and tab patterns", controls);
        runner.add("access controls: scroll percentages and page increments", scroll);
#ifdef _WIN32
        runner.add("access controls: native ScrollPattern", nativeScroll);
        runner.add("access controls: selected tab in overflow menu", nativeOverflowSelection);
#endif
    }
}
