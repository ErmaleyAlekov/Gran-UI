#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/commands.hpp"
#include "gran/app/internal/layout_panel.hpp"
#include "gran/markup/markup_loader.hpp"

#include <array>

namespace
{
    constexpr auto MARKUP = R"(<Window><Stack>
        <Box id="sample" customizable="style" width="120" height="60"/>
    </Stack></Window>)";
    constexpr std::array<const char*, 5> COUNTERS{
        "layout-gpu-atlas", "layout-gpu-textures", "layout-gpu-buffers", "layout-gpu-budget", "layout-gpu-usage"
    };

    // Сверяем каждое поле по его идентификатору и локализованному формату.
    // Check each field by its ID and localized format.
    void checkValues(gran::ui::Node& rows, const std::array<const char*, 5>& expected)
    {
        using namespace gran::i18n;
        for (std::size_t i = 0; i < COUNTERS.size(); ++i)
        {
            const auto* value = gran::ui::findNode(rows, COUNTERS[i]);
            TEST_ASSERT(value && value->kind == gran::ui::ElementKind::TEXT);
            if (expected[i])
                TEST_ASSERT(value->content.text == format(Message::GPU_BYTES, {expected[i]}));
            else
                TEST_ASSERT(value->content.text == format(Message::GPU_UNAVAILABLE));
        }
    }

    // Собираем вкладку штатным построителем без обращения к GPU.
    // Build the tab through its normal builder without accessing a GPU.
    void checkPage(const gran::rhi::VideoMemoryInfo& info, const std::array<const char*, 5>& expected)
    {
        gran::app::panel::Element tabs("Tabs");
        gran::app::panel::gpuCountersPage(tabs, info, 1048576, true);
        std::string xml;
        tabs.serialize(xml);
        auto document = gran::markup::loadMarkupString(MARKUP, {});
        auto fragment = gran::markup::buildFragment(xml, document);
        auto* rows = gran::ui::findNode(*fragment, "layout-gpu-counters");
        TEST_ASSERT(rows);
        checkValues(*rows, expected);
    }

    // Доступный ноль отличается от значения, которое бэкенд не предоставляет.
    // An available zero differs from a number the backend cannot provide.
    void testGpuCountersPage()
    {
        gran::rhi::VideoMemoryInfo info;
        info.budgetAvailable = true;
        info.resourceBytesAvailable = true;
        info.budgetBytes = 8589934592ULL;
        info.usageBytes = 4294967297ULL;
        info.textureBytes = 2097152;
        checkPage(info, {"1048576", "2097152", "0", "8589934592", "4294967297"});
        info.budgetAvailable = false;
        checkPage(info, {"1048576", "2097152", "0", nullptr, nullptr});
        info.resourceBytesAvailable = false;
        checkPage(info, {"1048576", nullptr, nullptr, nullptr, nullptr});
    }

    // Обновление счётчиков без GPU не закрывает вкладку.
    // Refreshing counters without a GPU keeps the tab open.
    void testLayoutGpuCounters()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(MARKUP);
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        auto* sample = app.find("sample");
        TEST_ASSERT(sample);
        driver.click(*sample, gran::platform::MouseButton::RIGHT);
        auto* rows = app.find("layout-gpu-counters");
        TEST_ASSERT(rows && rows->parent && rows->parent->parent);
        auto* header = gran::ui::headerOfPage(*rows->parent->parent);
        TEST_ASSERT(header);
        support::clickTabHeader(driver, *header);
        checkValues(*rows, {});
        auto* atlas = gran::ui::findNode(*rows, COUNTERS.front());
        auto* refresh = rows->children.front().get();
        TEST_ASSERT(atlas && refresh && refresh->content.onClick == "gran:layout:refreshGpu");
        gran::app::writeProperty(app, *atlas, "text", "sample");
        driver.click(*refresh);
        TEST_ASSERT(header->content.checked && app.find("layout-gpu-counters") == rows);
        checkValues(*rows, {});
    }

    // Фон без настраиваемого узла всё равно открывает диагностику окна.
    // A background with no customizable target still opens window diagnostics.
    void testGpuCountersOnBackground()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(R"(<Window><Box id="background"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        auto* background = app.find("background");
        TEST_ASSERT(background);
        driver.click(*background, gran::platform::MouseButton::RIGHT);
        auto* rows = app.find("layout-gpu-counters");
        TEST_ASSERT(rows && !app.find("layout-computed-style"));
        checkValues(*rows, {});
    }
}

namespace suites
{
    void registerLayoutGpuCountersTests(test::TestRunner& runner)
    {
        runner.add("layout: gpu counters page", testGpuCountersPage);
        runner.add("layout: gpu counters inspection and refresh", testLayoutGpuCounters);
        runner.add("layout: gpu counters from window background", testGpuCountersOnBackground);
    }
}
