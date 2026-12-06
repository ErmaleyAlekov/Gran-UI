#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/a11y/access_tree.hpp"
#include "gran/core/gran_exception.hpp"
#include <stdexcept>

namespace
{
    constexpr char DOCUMENT[] = R"(<Window width="500" height="340"><Stack>
        <Button id="start" onClick="gran:showDialog:setup">Start</Button>
        <Wizard id="setup" width="340" onChange="changed" onSubmit="finish" accessibleName="Setup">
          <WizardPage id="account"><Input id="name"/></WizardPage>
          <WizardPage id="skipped" visible="false"><Text>Skip</Text></WizardPage>
          <WizardPage id="confirm"><Button id="check">Check</Button></WizardPage>
        </Wizard></Stack></Window>)";

    gran::AppOptions headless()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    gran::ui::Node& nav(gran::ui::Node& wizard, gran::ui::WizardPart part)
    {
        for (auto& footer : wizard.children)
            if (footer->content.wizardPart == gran::ui::WizardPart::FOOTER)
                for (auto& button : footer->children)
                    if (button->content.wizardPart == part) return *button;
        throw std::logic_error("missing wizard navigation button");
    }

    void navigate()
    {
        using namespace gran;
        Application app{headless()};
        app.loadString(DOCUMENT);
        AppDriver driver(app);
        driver.start();
        auto& dialog = *app.find("setup");
        auto& back = nav(dialog, ui::WizardPart::BACK);
        auto& next = nav(dialog, ui::WizardPart::NEXT);
        int changes = 0, submits = 0;
        app.onAction("changed", [&](ui::Node&) { ++changes; });
        app.onAction("finish", [&](ui::Node&) { ++submits; });
        driver.click(*app.find("start"));
        TEST_ASSERT(!back.enabled && ui::isShown(*app.find("name")) && !ui::isShown(*app.find("check")));
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("name"));
        driver.click(next);
        TEST_ASSERT(back.enabled && dialog.content.option == "confirm" && changes == 1);
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("check"));
        driver.click(back);
        TEST_ASSERT(dialog.content.option == "account" && changes == 2);
        driver.click(next);
        app.focus(&next);
        driver.press(platform::Key::ENTER);
        TEST_ASSERT(submits == 1 && !dialog.visible && dialog.content.option == "confirm");
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("start"));
    }

    void cancelAndEdit()
    {
        using namespace gran;
        Application app{headless()};
        app.loadString(DOCUMENT);
        AppDriver driver(app);
        driver.start();
        auto& dialog = *app.find("setup");
        int submits = 0;
        app.onAction("finish", [&](ui::Node&) { ++submits; });
        app.setMarkupAttribute(dialog, "start", "confirm");
        driver.click(*app.find("start"));
        TEST_ASSERT(dialog.content.option == "confirm");
        driver.click(nav(dialog, ui::WizardPart::CANCEL));
        TEST_ASSERT(!dialog.visible && submits == 0);
        driver.click(*app.find("start"));
        driver.press(platform::Key::ESCAPE);
        TEST_ASSERT(!dialog.visible && submits == 0);
        TEST_ASSERT_THROWS(app.setMarkupAttribute(dialog, "start", "missing"), GranException);
    }

    void rebuildOpenWizard()
    {
        using namespace gran;
        Application app{headless()};
        app.loadString(DOCUMENT);
        AppDriver driver(app);
        driver.start();
        auto& dialog = *app.find("setup");
        driver.click(*app.find("start"));
        driver.click(nav(dialog, ui::WizardPart::NEXT));
        app.setMarkupAttribute(dialog, "width", "360");
        driver.step();
        TEST_ASSERT(dialog.visible && dialog.content.option == "confirm");
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("check"));
        app.remove(*app.find("confirm"));
        driver.step();
        TEST_ASSERT(dialog.visible && dialog.content.option == "account");
        TEST_ASSERT(driver.window().state().accessTree->focus == app.find("name"));
    }
}

namespace suites
{
    void registerWizardTests(test::TestRunner& runner)
    {
        runner.add("wizard: modal navigation, focus and finish", navigate);
        runner.add("wizard: cancel, escape and declared first page", cancelAndEdit);
        runner.add("wizard: rebuild open dialog and remove focused page", rebuildOpenWizard);
    }
}
