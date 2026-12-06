#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/a11y/access_tree.hpp"

namespace
{
    gran::AppOptions headless()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    constexpr char DOCUMENT[] = R"(<Window><Resources><Variable name="open" type="boolean" value="false"/></Resources>
        <Stack><Expander id="group" expanded="{$open}" onChange="changed"><Button id="header">Details</Button>
        <Stack><Input id="field" onBlur="commit"/><Text id="hidden" visible="false">Private</Text></Stack></Expander>
        <Button id="after">Next</Button></Stack></Window>)";

    void toggleAndBind()
    {
        gran::Application app{headless()};
        app.loadString(DOCUMENT);
        gran::AppDriver driver(app);
        driver.start();
        auto& header = *app.find("header");
        auto& field = *app.find("field");
        int changes = 0;
        app.onAction("changed", [&](gran::ui::Node&) { ++changes; });
        TEST_ASSERT(!gran::ui::isShown(field) && gran::a11y::expandStateOf(header) == gran::a11y::ExpandState::COLLAPSED);
        const float closedY = app.find("after")->layout.frame.y;
        driver.click(header);
        TEST_ASSERT(changes == 1 && app.variable("open") == "true");
        TEST_ASSERT(gran::ui::isShown(field) && !gran::ui::isShown(*app.find("hidden")));
        TEST_ASSERT(app.find("after")->layout.frame.y > closedY);
        app.focus(&header);
        driver.press(gran::platform::Key::SPACE);
        TEST_ASSERT(changes == 2 && app.variable("open") == "false" && !gran::ui::isShown(field));
        TEST_ASSERT_NEAR(app.find("after")->layout.frame.y, closedY, 0.001);
    }

    void accessibleExpansion()
    {
        using namespace gran;
        Application app{headless()};
        app.loadString(DOCUMENT);
        AppDriver driver(app);
        driver.start();
        auto& tree = *driver.window().state().accessTree;
        auto& header = *app.find("header");
        auto& field = *app.find("field");
        TEST_ASSERT((a11y::patternsOf(header) & a11y::PATTERN_EXPAND) != 0);
        a11y::postRequest(tree, {a11y::Request::EXPAND, &header, {}, 0});
        driver.settle();
        app.focus(&field);
        a11y::postRequest(tree, {a11y::Request::COLLAPSE, &header, {}, 0});
        driver.settle();
        TEST_ASSERT(tree.focus == &header && !a11y::contains(tree, &field));
        app.setVariableBoolean("open", true);
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(a11y::contains(tree, &field) && a11y::expandStateOf(header) == a11y::ExpandState::EXPANDED);
        app.focus(&field);
        int commits = 0;
        app.onAction("commit", [&](ui::Node&) { ++commits; });
        app.setVariableBoolean("open", false);
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(commits == 1 && tree.focus == &header);
        driver.type("x");
        TEST_ASSERT(field.content.text.empty() && tree.focus == &header);
    }

    void cancelSliderDrag()
    {
        using namespace gran;
        Application app{headless()};
        app.loadString(R"(<Window><Expander expanded="true" id="group"><Button>Details</Button>
            <Stack><Slider id="range" width="160"/></Stack></Expander></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& slider = *app.find("range");
        platform::Event event;
        event.kind = platform::EventKind::MOUSE_DOWN;
        event.button = platform::MouseButton::LEFT;
        event.position = driver.centerOf(slider);
        driver.window().pushEvent(event);
        driver.settle();
        app.capturePointer(slider);
        const float before = slider.content.value;
        ui::setExpanded(*app.find("group"), false);
        event.kind = platform::EventKind::MOUSE_MOVE;
        event.position.x += 50;
        driver.window().pushEvent(event);
        event.kind = platform::EventKind::MOUSE_UP;
        driver.window().pushEvent(event);
        driver.settle();
        TEST_ASSERT(slider.content.value == before);
    }
}

namespace suites
{
    void registerExpanderTests(test::TestRunner& runner)
    {
        runner.add("expander: pointer, keyboard, binding and layout", toggleAndBind);
        runner.add("expander: accessibility and focus after external collapse", accessibleExpansion);
        runner.add("expander: collapsing releases a captured slider", cancelSliderDrag);
    }
}
