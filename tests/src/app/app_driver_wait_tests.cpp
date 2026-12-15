#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

#include <chrono>
#include <stdexcept>
#include <thread>

namespace
{
    using namespace std::chrono_literals;
    using gran::i18n::format;
    using gran::i18n::Message;

    struct Fixture
    {
        gran::AppOptions options{makeOptions()};
        gran::Application app{options};
        gran::AppDriver driver{app};

        Fixture()
        {
            app.loadString(R"(<Window><Box id="root"/></Window>)");
            driver.start();
        }

        static gran::AppOptions makeOptions()
        {
            gran::AppOptions result;
            result.headless = true;
            result.backend = gran::rhi::BackendKind::NONE;
            return result;
        }
    };

    // Проверяем код и текст диагностики, не привязываясь к точности часов ОС.
    // Check the diagnostic code and text without relying on OS clock granularity.
    void checkError(const std::function<void()>& action, gran::ErrorCode code, const std::string& message)
    {
        try
        {
            action();
        }
        catch (const gran::GranException& error)
        {
            TEST_ASSERT(error.getCode() == code && error.getMessage() == message);
            return;
        }
        TEST_ASSERT(false);
    }

    // Нулевой срок проверяет условие один раз без обработки очереди.
    // A zero timeout checks the condition once without processing the queue.
    void testWaitUntilChecksImmediately()
    {
        Fixture fixture;
        unsigned checks = 0;
        bool posted = false;
        fixture.app.post([&posted] { posted = true; });
        fixture.driver.waitUntil([&checks] { return ++checks == 1; }, 0ms, "true immediately");
        TEST_ASSERT(checks == 1 && !posted);
        const auto isPosted = [&posted] { return posted; };
        checkError([&] { fixture.driver.waitUntil(isPosted, 0ms, "queued callback"); },
            gran::ErrorCode::LIMIT_EXCEEDED, format(Message::APP_DRIVER_WAIT_TIMEOUT, {"0", "queued callback"}));
        TEST_ASSERT(!posted);
        fixture.driver.waitUntil(isPosted, 1000ms, "queued callback");
        TEST_ASSERT(posted);
    }

    // После простоя цикл доходит до таймера и отличает таймаут от закрытия окна.
    // After idle the loop reaches its timer and distinguishes timeout from window closure.
    void testWaitUntilRunsTimersAndReportsExit()
    {
        Fixture fixture;
        bool fired = false;
        fixture.app.setTimeout(0.025, [&fired] { fired = true; });
        fixture.driver.waitUntil([&fired] { return fired; }, 2000ms, "delayed timer");
        TEST_ASSERT(fired);
        const auto never = [] { return false; };
        checkError([&] { fixture.driver.waitUntil(never, 4ms, "positive timeout"); },
            gran::ErrorCode::LIMIT_EXCEEDED, format(Message::APP_DRIVER_WAIT_TIMEOUT, {"4", "positive timeout"}));
        auto* root = fixture.app.find("root");
        TEST_ASSERT(root);
        fixture.app.setTimeout(0.0, [&fixture, root] { fixture.app.closeWindow(*root); });
        checkError([&] { fixture.driver.waitUntil(never, 1000ms, "quit before readiness"); },
            gran::ErrorCode::INVALID_ARGUMENT, format(Message::APP_DRIVER_WAIT_QUIT, {"quit before readiness"}));
        bool called = false;
        const auto ready = [&called] { called = true; return true; };
        checkError([&] { fixture.driver.waitUntil(ready, 0ms, "already quit"); },
            gran::ErrorCode::INVALID_ARGUMENT, format(Message::APP_DRIVER_WAIT_QUIT, {"already quit"}));
        TEST_ASSERT(!called);
    }

    // Ошибки аргументов отличаются от исключения пользовательского условия.
    // Invalid arguments are distinct from exceptions raised by the caller's predicate.
    void testWaitUntilValidatesAndPropagates()
    {
        Fixture fixture;
        using Code = gran::ErrorCode;
        checkError([&] { fixture.driver.waitUntil({}, 100ms, "empty predicate"); },
            Code::INVALID_ARGUMENT, format(Message::APP_DRIVER_WAIT_ARGUMENT, {"empty predicate"}));
        bool called = false;
        const auto predicate = [&called] { return called = true; };
        checkError([&] { fixture.driver.waitUntil(predicate, -1ms, "negative timeout"); },
            Code::INVALID_ARGUMENT, format(Message::APP_DRIVER_WAIT_ARGUMENT, {"negative timeout"}));
        TEST_ASSERT(!called);
        const auto throws = []() -> bool { throw std::logic_error("predicate error"); };
        TEST_ASSERT_THROWS(fixture.driver.waitUntil(throws, 0ms, "throwing predicate"), std::logic_error);
        const auto slow = [] { std::this_thread::sleep_for(10ms); return true; };
        checkError([&] { fixture.driver.waitUntil(slow, 1ms, "late success"); },
            Code::LIMIT_EXCEEDED, format(Message::APP_DRIVER_WAIT_TIMEOUT, {"1", "late success"}));
    }
}

namespace suites
{
    void registerAppDriverWaitTests(test::TestRunner& runner)
    {
        runner.add("driver: wait checks immediately without consuming events", testWaitUntilChecksImmediately);
        runner.add("driver: wait processes timers and reports timeout or quit", testWaitUntilRunsTimersAndReportsExit);
        runner.add("driver: wait validates arguments and propagates predicate errors", testWaitUntilValidatesAndPropagates);
    }
}
