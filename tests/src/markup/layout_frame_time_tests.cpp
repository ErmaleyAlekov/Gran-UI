#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/ui/node.hpp"
#include "gran/app/internal/layout_panel.hpp"

namespace
{
    constexpr auto MARKUP = R"(<Window><Stack>
        <Box id="sample" customizable="style" width="120" height="60"/>
    </Stack></Window>)";

    // Проверяем отображение времени последнего кадра в инспекторе.
    // Check the display of the last frame time in the inspector.
    void testLayoutFrameTime()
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
        auto* layoutFrameTime = app.find("layout-last-frame-time");
        const auto* rows = app.find("layout-redraw-reason");
        TEST_ASSERT(layoutFrameTime && rows && layoutFrameTime->parent == rows);
        TEST_ASSERT(layoutFrameTime->kind == gran::ui::ElementKind::TEXT && !layoutFrameTime->content.text.empty());
        TEST_ASSERT(layoutFrameTime->content.text != gran::i18n::format(gran::i18n::Message::LAST_FRAME_UNRECORDED));
    }

    // Сериализуем ту же вкладку, которую строит инспектор для переданного окна.
    // Serialize the same tab the inspector builds for the supplied window.
    std::string redrawPageXml(const gran::app::AppWindow& window)
    {
        gran::app::panel::Element tabs("Tabs");
        gran::ui::Node node;
        gran::app::panel::redrawReasonPage(tabs, node, window);
        std::string xml;
        tabs.serialize(xml);
        return xml;
    }

    // Независимость окон проверяем на заданных значениях без сравнения времени выполнения.
    // Prove window isolation with supplied values and without comparing execution times.
    void testRedrawReasonPage()
    {
        using namespace gran::i18n;
        gran::Application::State state;
        gran::app::AppWindow first(state);
        gran::app::AppWindow second(state);
        TEST_ASSERT(redrawPageXml(first).find(format(Message::LAST_FRAME_UNRECORDED)) != std::string::npos);
        first.lastFrameMilliseconds = 12.5;
        second.lastFrameMilliseconds = 52.125;
        first.deviceLost = true;
        gran::app::renderFrame(first, false);
        TEST_ASSERT(first.deviceLost && first.lastFrameMilliseconds == 12.5);
        const auto firstText = format(Message::LAST_FRAME_TIME, {"12.500"});
        const auto secondText = format(Message::LAST_FRAME_TIME, {"52.125"});
        const auto firstXml = redrawPageXml(first);
        const auto secondXml = redrawPageXml(second);
        TEST_ASSERT(firstXml.find(firstText) != std::string::npos && firstXml.find(secondText) == std::string::npos);
        TEST_ASSERT(secondXml.find(secondText) != std::string::npos && secondXml.find(firstText) == std::string::npos);
    }
}

namespace suites
{
    void registerLayoutFrameTimeTests(test::TestRunner& runner)
    {
        runner.add("layout: frame time inspection", testLayoutFrameTime);
        runner.add("layout: redraw reason page", testRedrawReasonPage);
    }
}
