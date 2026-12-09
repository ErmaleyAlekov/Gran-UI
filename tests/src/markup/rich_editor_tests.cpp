#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "support/layout_helpers.hpp"
#include "gran/ui/node.hpp"
#include "gran/render/text_engine.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/app/commands.hpp"

namespace
{
    constexpr const char* styledEditor = u8"<Window><RichTextEditor id=\"editor\">  а\n<Span fontWeight=\"700\">бв</Span> г</RichTextEditor></Window>";

    gran::AppOptions editorOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void assertStyledEditor(const gran::ui::Node& editor)
    {
        TEST_ASSERT(editor.content.text == u8"  а\nбв г");
        TEST_ASSERT(gran::ui::hasSpans(editor));
        const auto runs = gran::render::textRunsOf(editor);
        TEST_ASSERT(runs.size() == 3);
        TEST_ASSERT(runs[0].begin == 0 && runs[0].end == 5);
        TEST_ASSERT(runs[1].begin == 5 && runs[1].end == 9);
        TEST_ASSERT(runs[2].begin == 9 && runs[2].end == 12);
        TEST_ASSERT(runs[1].style.weight == 700);
    }

    void testRichEditorBasic()
    {
        auto doc = support::layoutMarkup(styledEditor, 400, 300);
        const auto* editor = gran::ui::findNode(*doc.root, "editor");
        TEST_ASSERT(editor != nullptr);
        assertStyledEditor(*editor);
    }

    void testRichEditorEditAndUndo()
    {
        gran::Application app(editorOptions());
        app.loadString(styledEditor);
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        assertStyledEditor(editor);

        driver.click(editor);
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type(u8"ю");
        TEST_ASSERT(editor.content.text == u8"ю");

        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL);
        assertStyledEditor(editor);

        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL | gran::platform::MODIFIER_SHIFT);
        TEST_ASSERT(editor.content.text == u8"ю");
    }

    void testRichEditorReadOnly()
    {
        gran::Application app(editorOptions());
        app.loadString(R"(<Window><RichTextEditor id="editor" readOnly="true">Привет</RichTextEditor></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");

        driver.click(editor);
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type("Здравствуйте");

        TEST_ASSERT(editor.content.text == u8"Привет");
    }

    void testRichEditorExternalText()
    {
        gran::Application app(editorOptions());
        app.loadString(styledEditor);
        gran::AppDriver driver(app);
        driver.start();
        auto& editor = *app.find("editor");
        driver.click(editor);
        gran::app::writeProperty(app, editor, "text", "replacement");
        driver.type("x");
        driver.type("y");
        TEST_ASSERT(editor.content.text == "replacementxy");
        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == "replacement");
        TEST_ASSERT(editor.children.front()->content.text == editor.content.text);
        driver.press(gran::platform::Key::Z, gran::platform::MODIFIER_CONTROL | gran::platform::MODIFIER_SHIFT);
        TEST_ASSERT(editor.children.front()->content.text == "replacementxy");
    }

    void testRichEditorGraphemeSelection()
    {
        gran::Application app(editorOptions());
        app.loadString(u8"<Window><RichTextEditor id='editor'><Span>e</Span><Span fontWeight='700'>\u0301</Span><Span>x</Span></RichTextEditor></Window>");
        gran::AppDriver driver(app);
        driver.start();
        auto& editor = *app.find("editor");
        driver.click(editor);
        editor.content.caret = editor.content.anchor = 0;
        using Key = gran::platform::Key;
        driver.press(Key::RIGHT);
        TEST_ASSERT(editor.content.caret == 3 && editor.content.anchor == 3);
        driver.press(Key::LEFT, gran::platform::MODIFIER_SHIFT);
        TEST_ASSERT(editor.content.caret == 0 && editor.content.anchor == 3);
        driver.press(Key::DELETE_KEY);
        TEST_ASSERT(editor.content.text == "x");
        driver.press(Key::Z, gran::platform::MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == u8"e\u0301x" && editor.content.caret == 0 && editor.content.anchor == 3);
        editor.content.caret = editor.content.anchor = 3;
        driver.press(Key::BACKSPACE);
        TEST_ASSERT(editor.content.text == "x" && editor.content.caret == 0);
    }
}

namespace suites
{
    void registerRichEditorTests(test::TestRunner& runner)
    {
        runner.add("rich editor: basic with spans", testRichEditorBasic);
        runner.add("rich editor: edit and undo", testRichEditorEditAndUndo);
        runner.add("rich editor: read-only", testRichEditorReadOnly);
        runner.add("rich editor: external text and grouped typing", testRichEditorExternalText);
        runner.add("rich editor: editing a grapheme across adjacent spans", testRichEditorGraphemeSelection);
    }
}
