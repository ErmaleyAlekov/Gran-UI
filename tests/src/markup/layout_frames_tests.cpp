#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Canvas>
        <Box id="sample" customizable="style" width="150" height="70" left="20" top="30"
            padding="3 5 7 11" borderWidth="2 4 6 8"/>
    </Canvas></Window>)";

    // Координаты тестовой разметки целые, поэтому сравниваем точный текст.
    // The fixture uses integer coordinates, so compare the exact text.
    bool hasCoordinate(const gran::ui::Node& group, const char* name, int value)
    {
        const std::string text = std::string(name) + ": " + std::to_string(value) + "px";
        for (const auto& row : group.children)
            if (row->kind == gran::ui::ElementKind::TEXT && row->content.text == text) return true;
        return false;
    }

    // Сверяем все стороны, включая независимые суммы отступов и границ.
    // Check every coordinate, including independent sums of padding and borders.
    void checkFrames(gran::ui::Node& panel, const gran::Rect& frame)
    {
        const auto* outer = gran::ui::findNode(panel, "layout-frame-outer");
        const auto* content = gran::ui::findNode(panel, "layout-frame-content");
        TEST_ASSERT(outer && content && outer->parent == &panel && content->parent == &panel);
        const auto x = static_cast<int>(frame.x);
        const auto y = static_cast<int>(frame.y);
        const auto width = static_cast<int>(frame.width);
        const auto height = static_cast<int>(frame.height);
        TEST_ASSERT(hasCoordinate(*outer, "x", x) && hasCoordinate(*outer, "y", y));
        TEST_ASSERT(hasCoordinate(*outer, "width", width) && hasCoordinate(*outer, "height", height));
        TEST_ASSERT(hasCoordinate(*content, "x", x + 19) && hasCoordinate(*content, "y", y + 5));
        TEST_ASSERT(hasCoordinate(*content, "width", width - 28) && hasCoordinate(*content, "height", height - 18));
    }

    // Проверяем точные значения фреймов и отступов.
    // Check exact frame values and margins.
    void testLayoutFrames()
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
        const auto frame = sample->layout.frame;
        TEST_ASSERT(frame.x == 20 && frame.y == 30 && frame.width == 150 && frame.height == 70);
        driver.click(*sample, gran::platform::MouseButton::RIGHT);
        auto* panel = app.find("layout-frames");
        TEST_ASSERT(panel && panel->parent && panel->parent->parent);
        auto* tab = panel->parent->parent;
        auto* header = gran::ui::headerOfPage(*tab);
        TEST_ASSERT(header && !header->content.checked);
        const auto* dialog = gran::ui::popupOf(panel);
        const auto* button = header->visible ? header : gran::ui::toolBarMore(*header->parent);
        TEST_ASSERT(dialog && button && button->visible && gran::rectContains(dialog->layout.frame, driver.centerOf(*button)));
        support::clickTabHeader(driver, *header);
        TEST_ASSERT(header->content.checked && tab->visible);
        checkFrames(*panel, frame);
    }
}

namespace suites
{
    void registerLayoutFramesTests(test::TestRunner& runner)
    {
        runner.add("layout: frames inspection", testLayoutFrames);
    }
}
