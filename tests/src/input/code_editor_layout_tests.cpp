#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/platform/host.hpp"
#include "gran/render/text_engine.hpp"

namespace
{
    // Пересчёт длины строки сдвигает последующие строки вперёд и назад.
    // Remeasuring a line moves later rows both forward and backward.
    void testEditorRowIndex()
    {
        gran::render::internal::EditorRows rows(1000);
        rows.measure(2, 5);
        rows.measure(800, 3);
        TEST_ASSERT(rows.count() == 1006);
        TEST_ASSERT(rows.start(2) == 2 && rows.start(3) == 7);
        TEST_ASSERT(rows.lineAt(2) == 2 && rows.lineAt(6) == 2 && rows.lineAt(7) == 3);
        TEST_ASSERT(rows.lineAt(rows.start(800) + 2) == 800);
        rows.measure(2, 0);
        TEST_ASSERT(rows.count() == 1002);
        TEST_ASSERT(rows.start(800) == 800 && rows.lineAt(802) == 800);
        rows.replace(10, 10, 12);
        TEST_ASSERT(rows.start(803) - rows.start(802) == 3);
        rows.replace(10, 12, 10);
        TEST_ASSERT(rows.count() == 1002 && rows.lineAt(802) == 800);
    }

    // Все строки длинные, но при прокрутке формируются только строки около окна.
    // Every line is long, but scrolling shapes only the lines near the viewport.
    void testEditorViewportLayout()
    {
        gran::text::FontLibrary fonts;
        gran::render::TextEngine engine(fonts);
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::TEXT_AREA;
        node.content.codeEditor = true;
        node.layout.frame.height = 64;
        node.content.rows = 5000;
        for (int line = 0; line < 1000; ++line)
            node.content.text += "one two three four five six seven eight nine ten eleven twelve\n";
        const auto first = engine.measureText(node, 100).height;
        auto& editor = engine.editorFor(node, 100);
        TEST_ASSERT(!editor.lines.empty() && editor.lines.size() <= 6);
        TEST_ASSERT(editor.lines.at(0).layout.lines.size() > 1);
        TEST_ASSERT(editor.lines.count(500) == 0);
        engine.endFrame();
        node.layout.scrollOffset.y = 9000;
        TEST_ASSERT(engine.measureText(node, 100).height > first);
        engine.endFrame();
        TEST_ASSERT(editor.lines.count(0) == 0);
        TEST_ASSERT(!editor.lines.empty() && editor.lines.size() <= 6);
        TEST_ASSERT(engine.editorFor(node, 400).lines.empty());
        node.layout.scrollOffset.y = 0;
        engine.measureText(node, 400);
        node.content.text[0] = 'O';
        engine.measureText(node, 400);
        TEST_ASSERT(engine.editorFor(node, 400).lines.at(0).text.front() == 'O');
    }

    // Стрелка и щелчок используют визуальную строку, а колесо обновляет высоту после замера.
    // Arrow navigation and hit testing use visual rows, and the wheel updates height after measuring.
    void testEditorWrappedInput()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        std::string markup = R"(<Window width="240" height="180"><Stack><CodeEditor id="code" width="100" height="64"><![CDATA[)";
        for (int row = 0; row < 200; ++row)
            markup += "one two three four five six seven eight nine ten eleven twelve\n";
        app.loadString(markup + "]]></CodeEditor></Stack></Window>");
        gran::AppDriver driver(app);
        driver.start();
        auto& node = *app.find("code");
        const auto lineEnd = node.content.text.find('\n');
        const auto documentModifier = gran::platform::hostOs() == gran::platform::HostOs::MACOS
            ? std::uint8_t{0} : static_cast<std::uint8_t>(gran::platform::MODIFIER_CONTROL);
        driver.click(node);
        driver.press(gran::platform::Key::HOME, documentModifier);
        driver.press(gran::platform::Key::DOWN);
        TEST_ASSERT(node.content.caret > 0 && node.content.caret < lineEnd);
        const float initialHeight = node.layout.contentSize.height;
        gran::platform::Event wheel{};
        wheel.kind = gran::platform::EventKind::MOUSE_WHEEL;
        wheel.position = driver.centerOf(node);
        wheel.wheel.y = -20;
        driver.window().pushEvent(wheel);
        driver.settle();
        TEST_ASSERT(node.layout.scrollOffset.y > 0 && node.layout.contentSize.height > initialHeight);
        driver.click(node);
        TEST_ASSERT(node.content.caret > lineEnd);
        driver.press(gran::platform::Key::END, documentModifier);
        driver.settle();
        TEST_ASSERT(node.content.caret == node.content.text.size());
        const auto box = node.layout.frame;
        TEST_ASSERT(node.layout.contentSize.height - node.layout.scrollOffset.y <= box.height + 2.0f + node.computed.padding.bottom);
    }
}

namespace suites
{
    void registerCodeEditorLayoutTests(test::TestRunner& runner)
    {
        runner.add("code editor: visual row index grows and shrinks", testEditorRowIndex);
        runner.add("code editor: lazy viewport, resize and edit", testEditorViewportLayout);
        runner.add("code editor: wrapped navigation, wheel and hit test", testEditorWrappedInput);
    }
}
