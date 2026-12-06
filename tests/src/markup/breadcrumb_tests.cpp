#include "framework/test_framework.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/a11y/access_tree.hpp"

namespace suites
{
    // Переход по пути мышью и клавиатурой / Follow the path using the pointer and keyboard.
    void testBreadcrumbNavigation()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app{options};
        app.loadFile("samples/breadcrumbs.xml");
        gran::AppDriver driver(app);
        driver.start();
        auto* link = app.find("home.link");
        auto* current = app.find("folder");
        auto* open = app.find("openFolder");
        TEST_ASSERT(link && current && open);
        TEST_ASSERT(link->kind == gran::ui::ElementKind::BUTTON && gran::ui::isShown(*current));
        app.focus(link);
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(!gran::ui::isShown(*current) && gran::ui::isShown(*open));
        TEST_ASSERT(driver.window().state().accessTree->focus == open);
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(gran::ui::isShown(*link) && gran::ui::isShown(*current));
        TEST_ASSERT(driver.window().state().accessTree->focus == link);
        driver.click(*link);
        TEST_ASSERT(gran::ui::isShown(*open));
    }

    void testHiddenNavigationFocus()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app{options};
        app.loadString(R"(<Window><Resources>
            <Variable name="showPath" type="boolean" value="true"/>
            </Resources><Stack>
            <Button id="before">Before</Button>
            <Stack visible="{$showPath}">
              <Button id="path" onClick="gran:setVariable:showPath:false">Path</Button>
            </Stack>
            <Button id="after">After</Button>
            </Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        app.focus(app.find("path"));
        driver.press(gran::platform::Key::ENTER);
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("after"));
    }
}
