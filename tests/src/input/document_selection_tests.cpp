#include "framework/test_framework.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"

namespace
{
    void drag(gran::AppDriver& driver, gran::Vec2 a, gran::Vec2 b)
    {
        using namespace gran::platform;
        Event event;
        event.kind = EventKind::MOUSE_DOWN;
        event.position = a;
        event.button = MouseButton::LEFT;
        driver.window().pushEvent(event);
        driver.settle();
        event.kind = EventKind::MOUSE_MOVE;
        event.position = b;
        driver.window().pushEvent(event);
        driver.settle();
        event.kind = EventKind::MOUSE_UP;
        driver.window().pushEvent(event);
        driver.settle();
        driver.press(Key::C, MODIFIER_CONTROL);
    }
}

namespace suites
{
    void testDocumentSelection()
    {
        using namespace gran;
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        app.loadString(R"(<Window width="300" height="320"><Stack><Text id="a">Привет</Text>
          <Button><Text>Control</Text></Button><Text visible="false">Hidden</Text>
          <Input password="true" value="Secret"/><Text>Средняя строка</Text>
          <Text id="b"><Span>Финиш</Span></Text></Stack></Window>)");
        AppDriver driver(app);
        driver.start();
        auto& a = *app.find("a");
        auto& b = *app.find("b");
        Vec2 begin{a.layout.frame.x + 0.1f, driver.centerOf(a).y};
        Vec2 end{b.layout.frame.x + b.layout.frame.width - 0.1f, driver.centerOf(b).y};
        drag(driver, begin, end);
        TEST_ASSERT(driver.window().clipboardText() == u8"Привет\nСредняя строка\nФиниш");
        drag(driver, end, begin);
        TEST_ASSERT(driver.window().clipboardText() == u8"Привет\nСредняя строка\nФиниш");
        b.content.text = u8"€€€€";
        driver.press(platform::Key::C, platform::MODIFIER_CONTROL);
        TEST_ASSERT(driver.window().clipboardText() == u8"Привет\nСредняя строка\n€€€");
        b.enabled = false;
        driver.press(platform::Key::C, platform::MODIFIER_CONTROL);
        TEST_ASSERT(driver.window().clipboardText() == u8"Привет\nСредняя строка");
        app.remove(b);
        driver.window().setClipboardText("empty");
        driver.press(platform::Key::C, platform::MODIFIER_CONTROL);
        TEST_ASSERT(driver.window().clipboardText() == "empty");
    }
}
