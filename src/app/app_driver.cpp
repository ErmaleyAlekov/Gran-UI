#include "gran/app/app_driver.hpp"
#include "gran/app/internal/app_state.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

#include <thread>

namespace gran
{
    namespace
    {
        /*
        ** Шаг цикла; если он завершил приложение (закрыто главное окно) — состояние окон и настройки сохраняются,
        ** как в конце run(). Раньше водитель этого не делал, и сохранение раскладки нельзя было проверить тестом.
        **
        ** A loop step; if it finished the application (the main window was closed) — the window state and the settings are saved,
        ** as at the end of run(). Previously the driver did not do it, and saving the layout could not be checked by a test.
        */
        app::LoopStep stepOnce(Application::State& current)
        {
            app::LoopStep result = app::runLoopStep(current, false);

            if (result == app::LoopStep::QUIT || current.quit)
                app::saveSettings(current);
            return result;
        }
    }

    // Как начало run(): без разметки — та же ошибка, затем окна и их первый кадр
    // As the start of run(): without markup — the same error, then the windows and their first frame
    void AppDriver::start()
    {
        Application::State& current = state();

        if (current.running && !current.driverScope)
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CAPI_BUSY));
        if (current.windows.empty())
            throw GranException(ErrorCode::MARKUP, i18n::format(i18n::Message::APP_NO_MARKUP));
        app::openWindows(current);
        // Повторный start: старое время снимается до нового, иначе его деструктор снял бы получателя пробуждений
        // A repeated start: the old time is removed before the new one, otherwise its destructor would remove the wake target
        current.driverScope.reset();
        current.driverScope = std::make_unique<app::RunScope>(current);
    }

    bool AppDriver::step()
    {
        Application::State& current = state();

        if (current.quit)
            return false;
        return stepOnce(current) != app::LoopStep::QUIT;
    }

    // Обычно хватает двух-трёх шагов: событие → кадр → кадр после отложенных уведомлений
    // Usually two or three steps are enough: an event → a frame → a frame after the deferred notifications
    unsigned AppDriver::settle(unsigned limit)
    {
        Application::State& current = state();
        unsigned steps = 0;

        while (steps < limit && !current.quit)
        {
            ++steps;
            if (stepOnce(current) != app::LoopStep::BUSY)
                break;
        }
        return steps;
    }

    void AppDriver::waitUntil(const std::function<bool()>& predicate, std::chrono::milliseconds timeout,
                              const std::string& description)
    {
        using namespace std::chrono;
        using Message = i18n::Message;
        auto& initial = state();
        if (!predicate || timeout < milliseconds::zero())
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::APP_DRIVER_WAIT_ARGUMENT, {description}));

        const auto startTime = steady_clock::now();
        const auto elapsed = [&] { return duration_cast<milliseconds>(steady_clock::now() - startTime); };
        const auto checkQuit = [&](bool quit) {
            if (quit)
                throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::APP_DRIVER_WAIT_QUIT, {description}));
        };
        const auto ready = [&] {
            const bool met = predicate();
            checkQuit(state().quit);
            return met && (timeout == milliseconds::zero() || elapsed() < timeout);
        };
        checkQuit(initial.quit);
        if (ready()) return;
        while (elapsed() < timeout)
        {
            auto& current = state();
            const auto result = stepOnce(current);
            checkQuit(result == app::LoopStep::QUIT || current.quit);
            if (elapsed() >= timeout) break;
            if (ready()) return;
            // При простое уступаем поток; следующий шаг проверит таймеры и события всех окон.
            // Yield while idle. The next step checks timers and events in every window.
            if (result == app::LoopStep::IDLE && elapsed() < timeout)
                std::this_thread::sleep_for(milliseconds(1));
        }
        throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(Message::APP_DRIVER_WAIT_TIMEOUT,
                            {std::to_string(timeout.count()), description}));
    }
}
