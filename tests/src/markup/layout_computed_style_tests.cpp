#include "framework/test_framework.hpp"
#include "support/layout_helpers.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/ui/node.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Stack fontSize="23">
        <Text id="sample" customizable="style" letterSpacing="10.15625">Sample</Text>
    </Stack></Window>)";

    // Ищем строку среди текстовых узлов вкладки.
    // Find a row among the tab's text nodes.
    bool hasStyleRow(const gran::ui::Node& rows, const char* text)
    {
        for (const auto& row : rows.children)
            if (row->kind == gran::ui::ElementKind::TEXT && row->content.text == text) return true;
        return false;
    }

    // Открываем вкладку и проверяем унаследованное и явно заданное значения.
    // Open the tab and check the inherited and explicitly set values.
    void testLayoutComputedStyle()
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
        auto* layoutComputedStyle = app.find("layout-computed-style");
        TEST_ASSERT(layoutComputedStyle);
        auto* tab = layoutComputedStyle->parent->parent;
        auto* header = gran::ui::headerOfPage(*tab);
        TEST_ASSERT(header && !header->content.checked);
        support::clickTabHeader(driver, *header);
        TEST_ASSERT(header->content.checked && tab->visible);
        TEST_ASSERT(hasStyleRow(*layoutComputedStyle, "fontSize: 23px"));
        TEST_ASSERT(hasStyleRow(*layoutComputedStyle, "letterSpacing: 10.15625px"));
    }
}

namespace suites
{
    void registerLayoutComputedStyleTests(test::TestRunner& runner)
    {
        runner.add("layout: computed style inspection", testLayoutComputedStyle);
    }
}
