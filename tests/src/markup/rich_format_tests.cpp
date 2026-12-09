#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/app/commands.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/ui/rich_format.hpp"

namespace
{
    using namespace gran::platform;

    constexpr const char* styledEditor = R"(<Window><RichTextEditor id="editor"><Span id="run">abcd</Span></RichTextEditor></Window>)";
    constexpr auto redoModifiers = MODIFIER_CONTROL | MODIFIER_SHIFT;

    gran::AppOptions editorOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void selectMiddle(gran::AppDriver& driver, const gran::ui::Node& editor)
    {
        driver.click(editor);
        driver.press(Key::HOME);
        driver.press(Key::RIGHT);
        driver.press(Key::RIGHT, MODIFIER_SHIFT);
        driver.press(Key::RIGHT, MODIFIER_SHIFT);
        TEST_ASSERT(editor.content.anchor == 1 && editor.content.caret == 3);
    }

    void assertMiddleFormat(const gran::ui::Node& editor, std::size_t shift, int italic)
    {
        const auto runs = gran::ui::styledRuns(editor);
        TEST_ASSERT(runs.size() == 3);
        TEST_ASSERT(runs[0].begin == 0 && runs[0].end == 1 + shift);
        TEST_ASSERT(runs[1].begin == 1 + shift && runs[1].end == 3 + shift);
        TEST_ASSERT(runs[2].begin == 3 + shift && runs[2].end == 4 + shift);
        TEST_ASSERT(runs[0].weight == 400 && runs[0].italic == 0);
        TEST_ASSERT(runs[1].weight == 700 && runs[1].italic == italic);
        TEST_ASSERT(runs[2].weight == 400 && runs[2].italic == 0);
    }

    void testRichFormatSelection()
    {
        gran::Application app(editorOptions());
        app.loadString(styledEditor);
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        const auto* span = app.find("run");
        TEST_ASSERT(span != nullptr);
        selectMiddle(driver, editor);

        driver.press(Key::B, MODIFIER_CONTROL);
        assertMiddleFormat(editor, 0, 0);
        driver.press(Key::I, MODIFIER_CONTROL);
        assertMiddleFormat(editor, 0, 1);
        TEST_ASSERT(editor.content.text == "abcd");
        TEST_ASSERT(editor.content.anchor == 1 && editor.content.caret == 3);
        TEST_ASSERT(app.find("run") == span && editor.children.front().get() == span);
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(editor), "a***bc***d");
        TEST_ASSERT(gran::markup::richTextHtml(editor).find("font-weight:700;font-style:italic;\">bc</span>") != std::string::npos);

        driver.press(Key::Z, MODIFIER_CONTROL);
        assertMiddleFormat(editor, 0, 0);
        driver.press(Key::Z, redoModifiers);
        assertMiddleFormat(editor, 0, 1);
    }

    void testRichFormatTextHistory()
    {
        gran::Application app(editorOptions());
        app.loadString(styledEditor);
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        selectMiddle(driver, editor);
        driver.press(Key::B, MODIFIER_CONTROL);
        driver.press(Key::I, MODIFIER_CONTROL);

        driver.press(Key::HOME);
        driver.type("Z");
        TEST_ASSERT(editor.content.text == "Zabcd");
        assertMiddleFormat(editor, 1, 1);
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == "abcd");
        assertMiddleFormat(editor, 0, 1);
        driver.press(Key::Z, redoModifiers);
        TEST_ASSERT(editor.content.text == "Zabcd");
        assertMiddleFormat(editor, 1, 1);
    }

    void testRichFormatTypingAndReadOnly()
    {
        gran::Application app(editorOptions());
        app.loadString(R"(<Window><Stack><RichTextEditor id="editor"><Span>ab</Span></RichTextEditor><RichTextEditor id="locked" readOnly="true"><Span>abcd</Span></RichTextEditor></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        driver.click(editor);
        driver.press(Key::END);
        driver.press(Key::B, MODIFIER_CONTROL);
        driver.type("cd");
        TEST_ASSERT(editor.content.text == "abcd");
        const auto runs = gran::ui::styledRuns(editor);
        TEST_ASSERT(runs.size() == 2);
        TEST_ASSERT(runs[0].end == 2 && runs[0].weight == 400);
        TEST_ASSERT(runs[1].begin == 2 && runs[1].end == 4 && runs[1].weight == 700);

        const auto& locked = *app.find("locked");
        selectMiddle(driver, locked);
        driver.press(Key::B, MODIFIER_CONTROL);
        driver.press(Key::I, MODIFIER_CONTROL);
        driver.type("x");
        TEST_ASSERT(locked.content.text == "abcd");
        const auto lockedRuns = gran::ui::styledRuns(locked);
        TEST_ASSERT(lockedRuns.size() == 1);
        TEST_ASSERT(lockedRuns[0].weight == 400 && lockedRuns[0].italic == 0);
    }
}

namespace suites
{
    static void testRichFormatExternalSpan()
    {
        gran::Application app(editorOptions());
        app.loadString(styledEditor);
        gran::AppDriver driver(app);
        driver.start();
        auto& editor = *app.find("editor");
        selectMiddle(driver, editor);
        driver.press(Key::I, MODIFIER_CONTROL);
        gran::app::writeProperty(app, *app.find("run"), "text", u8"яблоко");
        TEST_ASSERT_EQ(editor.content.text, u8"яблоко");
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(editor), u8"яблоко");
        driver.press(Key::END);
        driver.press(Key::B, MODIFIER_CONTROL);
        driver.press(Key::LEFT);
        driver.press(Key::RIGHT);
        driver.type("X");
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(editor), u8"яблокоX");
    }

    void registerRichFormatTests(test::TestRunner& runner)
    {
        runner.add("rich format: selection and export", testRichFormatSelection);
        runner.add("rich format: text history", testRichFormatTextHistory);
        runner.add("rich format: typing and read-only", testRichFormatTypingAndReadOnly);
        runner.add("rich format: external span and caret movement", testRichFormatExternalSpan);
    }
}
