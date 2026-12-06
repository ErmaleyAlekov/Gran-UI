#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/internal/app_state.hpp"
#include "gran/core/gran_exception.hpp"

namespace
{
    gran::AppOptions headless()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void deadlines()
    {
        gran::Application::State state;
        state.options = headless();
        auto& win = gran::app::addWindow(state, gran::markup::loadMarkupString(
            "<Window><ComboBox><MenuItem value='a' text='A'/></ComboBox></Window>", {}), ".");
        gran::app::createGraphics(win);
        win.pendingToast = "Saved";
        win.toastDurationMs = 2500;
        TEST_ASSERT(gran::app::updateToast(win, 10));
        TEST_ASSERT((win.document.root->stateMask & gran::style::stateBit(gran::style::State::OPEN)) == 0);
        TEST_ASSERT_NEAR(gran::app::windowSleep(win, 11), 1.5, 0.001);
        auto* first = win.router->openLayers().back().node;
        TEST_ASSERT(!gran::app::updateToast(win, 12));
        win.pendingToast = "Sent";
        TEST_ASSERT(gran::app::updateToast(win, 12));
        TEST_ASSERT(win.router->openLayers().size() == 1 && win.router->openLayers().back().node == first);
        TEST_ASSERT(gran::a11y::accessibleName(*first) == "Sent");
        TEST_ASSERT(!gran::app::updateToast(win, 12.5));
        TEST_ASSERT(gran::app::updateToast(win, 14.5));
        TEST_ASSERT(!first->visible && win.router->openLayers().empty());
        TEST_ASSERT(gran::app::toastWait(win, 15) < 0 && !gran::app::updateToast(win, 15));
    }

    void toastCommand()
    {
        gran::Application app{headless()};
        app.loadString(R"(<Window width="320" height="200"><Button id="save"
            onClick="gran:showToast:save:Settings saved"><Text>Save</Text></Button></Window>)");
        auto& save = *app.find("save");
        app.showToast(save, "Starting");
        gran::AppDriver driver(app);
        driver.start();
        driver.settle();
        const auto& state = driver.window().state();
        const auto count = state.announcements;
        TEST_ASSERT(count == 1);
        TEST_ASSERT(gran::a11y::accessibleName(save) == "Save");
        TEST_ASSERT(app.saveMarkup().find("Starting") == std::string::npos);
        driver.click(save);
        const auto& layers = state.accessTree->router->openLayers();
        TEST_ASSERT(layers.size() == 1 && state.announcements == count + 1);
        const auto* toast = layers.back().node;
        const auto frame = toast->layout.frame;
        TEST_ASSERT(toast->content.popupPassive && gran::a11y::accessibleName(*toast) == "Settings saved");
        TEST_ASSERT_NEAR(frame.x + frame.width, 304, 0.001);
        TEST_ASSERT_NEAR(frame.y + frame.height, 184, 0.001);
        TEST_ASSERT(!gran::input::within(gran::a11y::nodeAt(*state.accessTree, {frame.x + 2, frame.y + 2}), *toast));
        TEST_ASSERT_THROWS(app.showToast(save, ""), gran::GranException);
        TEST_ASSERT_THROWS(app.showToast(save, "Saved", 0), gran::GranException);
    }

    void localTarget()
    {
        gran::Application app{headless()};
        const char* markup = R"(<Window><Stack id="panel"><Button id="save"
            onClick="gran:showToast:panel:Saved">Save</Button></Stack></Window>)";
        app.loadString(markup);
        app.openWindowString(markup);
        gran::AppDriver driver(app);
        driver.start();
        const auto& first = driver.window(0).state();
        const auto& second = driver.window(1).state();
        driver.click(*gran::ui::findNode(*second.accessTree->root, "save"));
        TEST_ASSERT(first.announcements == 0 && second.announcements == 1);
        TEST_ASSERT(first.accessTree->router->openLayers().empty());
        TEST_ASSERT(second.accessTree->router->openLayers().size() == 1);
    }
}

namespace suites
{
    void registerToastTests(test::TestRunner& runner)
    {
        runner.add("toast: replace, expiry and window sleep", deadlines);
        runner.add("toast: command, announcement and passive layout", toastCommand);
        runner.add("toast: target in the invoking window", localTarget);
    }
}
