#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include <atomic>
#include <chrono>
#include <memory>
#include <thread>

namespace
{
    void testAppDriverLifeAfterApp()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        std::unique_ptr<gran::Application> app = std::make_unique<gran::Application>(options);
        app->loadString(R"(<Window width="300" height="200"><Button id="ok" onClick="save">OK</Button></Window>)");
        gran::AppDriver driver(*app);
        driver.start();
        app.reset();

        TEST_ASSERT_THROWS(driver.step(), gran::GranException);
        TEST_ASSERT_THROWS(driver.settle(), gran::GranException);
        TEST_ASSERT_THROWS(driver.windowCount(), gran::GranException);
    }

    void testAppDriverBeforeApp()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        int saveCount = 0;
        app.loadString(R"(<Window width="300" height="200"><Button id="ok" onClick="save">OK</Button></Window>)");
        app.onAction("save", [&saveCount](gran::ui::Node&) { ++saveCount; });

        {
            gran::AppDriver driver(app);
            driver.start();
            driver.click(*app.find("ok"));
        }

        gran::AppDriver second(app);
        second.start();
        second.click(*app.find("ok"));

        TEST_ASSERT(saveCount == 2);
    }

    void testRunExitDeadline()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        options.exitAfter = 0.25;

        for (int i = 0; i < 2; ++i)
        {
            gran::Application app(options);
            app.loadString(R"(<Window width="300" height="200"><Text>test</Text></Window>)");
            bool completed = false, watchdog = false;
            app.post([&] {
                app.setTimeout(1.0, [&] { watchdog = true; app.close(); });
                app.post([&] {
                    completed = true;
                    if (i != 0) app.close();
                });
            });
            TEST_ASSERT(app.run() == 0);
            TEST_ASSERT(completed && !watchdog);
        }

        gran::Application app(options);
        app.loadString(R"(<Window width="300" height="200"><Text>test</Text></Window>)");
        gran::AppDriver driver(app);
        bool completed = false;
        driver.start();
        app.post([&] { app.post([&] { completed = true; }); });
        driver.step();
        driver.step();
        TEST_ASSERT(completed);
    }

    void testRunRejectsReentry()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        options.exitAfter = 0.25;
        gran::Application app(options);
        app.loadString(R"(<Window width="300" height="200"><Text>test</Text></Window>)");
        gran::AppDriver driver(app);
        bool checked = false;
        app.post([&] {
            app.setTimeout(1.0, [&] { app.close(); });
            TEST_ASSERT_THROWS(app.run(), gran::GranException);
            TEST_ASSERT_THROWS(driver.start(), gran::GranException);
            checked = true;
        });
        TEST_ASSERT(app.run() == 0);
        TEST_ASSERT(checked);
    }

    void testAppDriverDoubleStart()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(R"(<Window width="300" height="200"><Button id="ok" onClick="save">OK</Button></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        driver.start();

        std::atomic<bool> flag = false;
        std::thread([&app, &flag]() {
            app.post([&flag]() { flag = true; });
        }).join();

        // Повторный start не снял получателя пробуждений: post разбудил окно, ожидание не длится 2 с
        // A repeated start did not remove the wake target: post woke the window, the wait does not last 2 s
        std::chrono::steady_clock::time_point before = std::chrono::steady_clock::now();
        driver.window(0).waitEvents(2.0);
        TEST_ASSERT(std::chrono::steady_clock::now() - before < std::chrono::seconds(1));
        driver.settle();

        TEST_ASSERT(flag);
    }
}

namespace suites
{
    void registerAppDriverLifeTests(test::TestRunner& runner)
    {
        runner.add("driver life: after app", testAppDriverLifeAfterApp);
        runner.add("driver life: before app", testAppDriverBeforeApp);
        runner.add("driver life: double start", testAppDriverDoubleStart);
        runner.add("driver life: exit deadline per run", testRunExitDeadline);
        runner.add("driver life: reject run reentry", testRunRejectsReentry);
    }
}
