#include "render_tests.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/core/gran_exception.hpp"

#include <cstdint>
#include <iostream>
#include <vector>

namespace render_tests
{
    namespace
    {
        // Пиксель RGBA близок к цвету (допуск на сглаживание и округление sRGB) / An RGBA pixel is close to a colour (a tolerance for antialiasing and sRGB rounding)
        bool near(const std::vector<std::uint8_t>& rgba, std::uint32_t width, std::uint32_t x, std::uint32_t y,
            const std::uint8_t (&color)[3])
        {
            std::size_t at = (static_cast<std::size_t>(y) * width + x) * 4;

            for (std::size_t channel = 0; channel < 3; ++channel)
            {
                int diff = static_cast<int>(rgba[at + channel]) - static_cast<int>(color[channel]);
                if (diff < -3 || diff > 3)
                    return false;
            }
            return true;
        }

        /*
        ** Красное окно 64×48 с зелёным квадратом 20×20 от (10, 10): кадр вне экрана должен совпасть по размеру
        ** и цветам в двух точках. scale — масштаб окна (размер кадра растёт, точки берутся в пикселях устройства).
        **
        ** A red 64×48 window with a green 20×20 square from (10, 10): the offscreen frame must match by size
        ** and colours at two points. scale is the window scale (the frame size grows, the points are in device pixels).
        */
        bool checkFrame(gran::AppDriver& driver, unsigned scale)
        {
            const std::uint8_t red[3] = {255, 0, 0};
            const std::uint8_t green[3] = {0, 255, 0};
            std::vector<std::uint8_t> rgba;
            std::uint32_t width = 0;
            std::uint32_t height = 0;

            if (!driver.readFrame(0, rgba, width, height) || width != 64 * scale || height != 48 * scale)
            {
                std::cout << "[FAIL] headless: frame size " << width << "x" << height << "\n";
                return false;
            }
            if (!near(rgba, width, 2 * scale, 2 * scale, red) || !near(rgba, width, 20 * scale, 20 * scale, green))
            {
                std::cout << "[FAIL] headless: frame colours at scale " << scale << "\n";
                return false;
            }
            return true;
        }

        // Один изменённый альфа-канал лежит точно на границе допуска.
        // A single changed alpha channel lies exactly on the tolerance boundary.
        bool checkComparison(gran::AppDriver& driver, const gran::image::Image& captured)
        {
            auto reference = captured;
            auto& alpha = reference.pixels[3];
            if (alpha >= 7) alpha = static_cast<std::uint8_t>(alpha - 7);
            else alpha = static_cast<std::uint8_t>(alpha + 7);
            const auto accepted = driver.compareFrame(0, reference, 7);
            const auto rejected = driver.compareFrame(0, reference, 6);
            return accepted.sameSize && accepted.differentPixels == 0 && accepted.maxDelta == 7
                && rejected.sameSize && rejected.differentPixels == 1 && rejected.maxDelta == 7;
        }

        // Окно того же размера, но другого цвета не должно совпасть с кадром главного.
        // A same-sized window in a different color must differ from the main window's frame.
        bool checkOtherWindow(gran::AppDriver& driver, const gran::image::Image& captured)
        {
            gran::image::Image other;
            if (!driver.readFrame(1, other.pixels, other.width, other.height)) return false;
            const auto matching = driver.compareFrame(1, other, 0);
            const auto different = driver.compareFrame(1, captured, 0);
            return matching.sameSize && matching.differentPixels == 0 && matching.maxDelta == 0
                && different.sameSize && different.differentPixels > 0 && different.maxDelta > 0;
        }

        // Цикл меняет поверхность до очереди post и рисует кадр после неё.
        // The loop resizes the surface before the posted task and renders after it.
        bool checkResizeTransition(gran::Application& app, gran::AppDriver& driver, const gran::image::Image& before)
        {
            bool rejected = false;
            driver.window(0).changeScale(2.0f);
            app.post([&] {
                try
                {
                    driver.compareFrame(0, before, 0);
                }
                catch (const gran::GranException& error)
                {
                    rejected = error.getCode() == gran::ErrorCode::GPU;
                }
            });
            driver.settle();
            if (!rejected || !checkFrame(driver, 2)) return false;
            return !driver.compareFrame(0, before, 255).sameSize;
        }
    }

    /*
    ** Безоконное окно + бэкенд вне экрана выбранного API (шаг M2): приложение рисует как обычно, тест читает
    ** кадр через AppDriver::readFrame, затем меняет масштаб окна — кадр пересоздаётся в новом размере.
    **
    ** A windowless window + an offscreen backend of the chosen API (step M2): the application draws as usual, the test reads
    ** the frame via AppDriver::readFrame, then changes the window scale — the frame is recreated in the new size.
    */
    bool runHeadless(const Options& options)
    {
        gran::AppOptions appOptions;

        appOptions.headless = true;
        appOptions.backend = options.backend;
        appOptions.forceWarp = options.warp;
        gran::Application app(appOptions);
        app.loadString(R"(<Window width="64" height="48" background="#ff0000"><Canvas>)"
            R"(<Box left="10" top="10" width="20" height="20" background="#00ff00"/></Canvas></Window>)");
        app.openWindowString(R"(<Window width="64" height="48" background="#0000ff"><Box/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        if (!checkFrame(driver, 1))
            return false;
        gran::image::Image before;
        if (!driver.readFrame(0, before.pixels, before.width, before.height) || before.pixels.size() < 4
            || !checkComparison(driver, before) || !checkOtherWindow(driver, before))
        {
            std::cout << "[FAIL] headless: frame comparison with tolerance or window selection\n";
            return false;
        }
        if (!checkResizeTransition(app, driver, before))
        {
            std::cout << "[FAIL] headless: comparison between resize and the next frame\n";
            return false;
        }
        std::cout << "[ OK ] headless: offscreen frame through AppDriver\n";
        return true;
    }
}
