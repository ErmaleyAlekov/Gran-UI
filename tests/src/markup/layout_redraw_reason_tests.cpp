#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/ui/node.hpp"
#include "gran/core/i18n.hpp"
#include "gran/style/style_sheet.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Canvas id="container">
        <Box id="sample" customizable="style" width="150" height="70"/>
    </Canvas></Window>)";

    // Ищем строку среди текстовых узлов вкладки.
    // Find a row among the tab's text nodes.
    bool hasReason(const gran::ui::Node& rows, gran::i18n::Message message)
    {
        const auto text = gran::i18n::format(message);
        for (const auto& row : rows.children)
            if (row->kind == gran::ui::ElementKind::TEXT && row->content.text == text) return true;
        return false;
    }

    // Открываем вкладку через обычный жест выбора элемента.
    // Open the tab through the normal element selection gesture.
    gran::ui::Node& openReasons(gran::Application& app, gran::AppDriver& driver, const gran::ui::Node& sample)
    {
        driver.click(sample, gran::platform::MouseButton::RIGHT);
        auto* rows = app.find("layout-redraw-reason");
        TEST_ASSERT(rows && rows->parent && rows->parent->parent);
        auto* tab = rows->parent->parent;
        auto* header = gran::ui::headerOfPage(*tab);
        TEST_ASSERT(header && !header->content.checked);
        support::clickTabHeader(driver, *header);
        TEST_ASSERT(header->visible && header->content.checked && tab->visible);
        return *rows;
    }

    // Последний набор причин заменяет предыдущий целиком.
    // The latest set of reasons replaces the entire previous set.
    void checkReasons(const gran::ui::Node& rows, std::uint8_t expected)
    {
        using gran::i18n::Message;
        TEST_ASSERT(hasReason(rows, Message::REDRAW_STYLE) == ((expected & gran::ui::DIRTY_STYLE) != 0));
        TEST_ASSERT(hasReason(rows, Message::REDRAW_PAINT) == ((expected & gran::ui::DIRTY_PAINT) != 0));
        TEST_ASSERT(hasReason(rows, Message::REDRAW_LAYOUT) == ((expected & gran::ui::DIRTY_LAYOUT) != 0));
        TEST_ASSERT(hasReason(rows, Message::REDRAW_UNRECORDED) == (expected == 0));
    }

    // Меняем причину после каждого кадра и проверяем локализованные строки.
    // Change the reason after each frame and check the localized rows.
    void testLayoutRedrawReason()
    {
        using namespace gran;
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(MARKUP);
        gran::AppDriver driver(app);
        driver.start();
        app.setEditMode(true);
        auto* sample = app.find("sample");
        auto* container = app.find("container");
        TEST_ASSERT(sample && container && sample->layout.frame.width == 150 && sample->lastChange == 0);
        checkReasons(openReasons(app, driver, *sample), 0);
        driver.press(platform::Key::ESCAPE);
        style::setDeclaration(sample->declared.base, style::PropertyId::WIDTH, style::Length{160, style::LengthUnit::PIXELS});
        ui::markDirty(*sample, ui::DIRTY_STYLE);
        ui::requestPaint(*sample);
        ui::requestPaint(*container);
        driver.settle();
        TEST_ASSERT((sample->dirty & ui::DIRTY_STYLE) == 0 && sample->layout.frame.width == 160);
        checkReasons(openReasons(app, driver, *sample), ui::DIRTY_STYLE | ui::DIRTY_PAINT);
        driver.press(platform::Key::ESCAPE);
        ui::markDirty(*container, ui::DIRTY_PAINT);
        TEST_ASSERT(container->lastChange == ui::DIRTY_PAINT);
        ui::markDirty(*sample, ui::DIRTY_LAYOUT | ui::DIRTY_DESCENDANT);
        ui::markDirty(*sample, ui::DIRTY_DESCENDANT);
        driver.settle();
        TEST_ASSERT((sample->dirty & ui::DIRTY_LAYOUT) == 0 && container->lastChange == ui::DIRTY_PAINT);
        checkReasons(openReasons(app, driver, *sample), ui::DIRTY_LAYOUT);
    }
}

namespace suites
{
    void registerLayoutRedrawReasonTests(test::TestRunner& runner)
    {
        runner.add("layout: redraw reason inspection", testLayoutRedrawReason);
    }
}
