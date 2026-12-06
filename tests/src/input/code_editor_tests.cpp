#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/text/internal/piece_table.hpp"
#include <stdexcept>

namespace
{
    gran::AppOptions editorOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void testCodeEditorLiteralAndBinding()
    {
        gran::Application app(editorOptions());
        app.loadString(R"(<Window><Resources>
          <Variable name="source" type="string" value="first"/>
        </Resources><Stack>
          <CodeEditor id="literal"><![CDATA[

  {$source}
{field}
]]></CodeEditor>
          <CodeEditor id="bound" value="{$source}"/>
          <CodeEditor id="empty" value="">
          </CodeEditor>
        </Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& literal = *app.find("literal");
        const auto& bound = *app.find("bound");
        TEST_ASSERT(literal.content.codeEditor);
        TEST_ASSERT(literal.content.text == "\n\n  {$source}\n{field}\n");
        TEST_ASSERT(bound.content.text == "first");
        TEST_ASSERT(app.find("empty")->content.text.empty());
        app.setVariable("source", "second");
        app.refreshBindings();
        driver.settle();
        TEST_ASSERT(bound.content.text == "second");
        TEST_ASSERT(literal.content.text == "\n\n  {$source}\n{field}\n");
        driver.click(bound);
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type("typed");
        TEST_ASSERT(bound.content.text == "typed");
        TEST_ASSERT(app.variable("source") == "typed");
    }

    void testCodeEditorInputUndoAndReadOnly()
    {
        using namespace gran::platform;
        gran::Application app(editorOptions());
        app.loadString(R"(<Window width="320" height="240"><Stack>
          <CodeEditor id="editor" value="old"/>
          <CodeEditor id="locked" readOnly="true" value="keep"/>
        </Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        const auto& locked = *app.find("locked");
        driver.click(editor);
        driver.press(Key::A, MODIFIER_CONTROL);
        driver.type("new");
        driver.press(Key::ENTER);
        TEST_ASSERT(editor.content.text == "new\n");
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == "new");
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == "old");
        driver.click(locked);
        driver.press(Key::A, MODIFIER_CONTROL);
        driver.type("ignored");
        driver.press(Key::ENTER);
        TEST_ASSERT(locked.content.text == "keep");
    }

    void testCodeEditorLengthLimits()
    {
        gran::Application app(editorOptions());
        app.loadString(u8R"(<Window><Resources>
          <Variable name="source" type="string" value="абв"/>
        </Resources><Stack>
          <CodeEditor id="bound" maxLength="4" value="{$source}"/>
          <CodeEditor id="literal" maxLength="4"><![CDATA[абвг]]></CodeEditor>
        </Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& bound = *app.find("bound");
        TEST_ASSERT(bound.content.text == u8"абв");
        TEST_ASSERT(app.find("literal")->content.text == u8"абвг");
        driver.click(bound);
        driver.press(gran::platform::Key::END);
        driver.type(u8"гд");
        TEST_ASSERT(bound.content.text == u8"абвг");
        TEST_ASSERT(app.variable("source") == u8"абвг");
        TEST_ASSERT_THROWS(app.loadString(u8R"(<Window>
          <CodeEditor maxLength="4"><![CDATA[абвгд]]></CodeEditor>
        </Window>)"), gran::MarkupException);
    }

    void testCodeEditorTemplateCopies()
    {
        gran::Application app(editorOptions());
        app.loadString(R"(<Window width="320" height="240"><Resources>
          <Data name="documents"><Item field="One"/><Item field="Two"/></Data>
        </Resources><Stack><Stack id="editors" items="documents"><ItemTemplate>
          <CodeEditor><![CDATA[{field}]]></CodeEditor>
        </ItemTemplate></Stack></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& editors = app.find("editors")->children;
        TEST_ASSERT(editors.size() == 2);
        TEST_ASSERT(editors[0]->content.codeEditor && editors[1]->content.codeEditor);
        TEST_ASSERT(editors[0]->content.text == "{field}" && editors[1]->content.text == "{field}");
        driver.click(*editors[0]);
        driver.press(gran::platform::Key::A, gran::platform::MODIFIER_CONTROL);
        driver.type("changed");
        TEST_ASSERT(editors[0]->content.text == "changed");
        TEST_ASSERT(editors[1]->content.text == "{field}");
    }

    // Внешнее значение той же длины также начинает новую историю.
    // An external value of the same length also starts a new history.
    void testCodeEditorDocumentHistory()
    {
        using namespace gran::platform;
        gran::Application app(editorOptions());
        app.loadString(u8R"(<Window><Resources>
          <Variable name="source" type="string" value="абв"/>
        </Resources><CodeEditor id="editor" value="{$source}"/></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto& editor = *app.find("editor");
        driver.click(editor);
        driver.press(Key::END);
        driver.press(Key::ENTER);
        const auto lines = [&]() -> const auto& { return editor.content.codeDocument.lines(editor.content.text); };
        TEST_ASSERT(lines().lineCount() == 2);
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(lines().lineText(0) == u8"абв");
        TEST_ASSERT(lines().lineCount() == 1);
        driver.press(Key::Z, MODIFIER_CONTROL | MODIFIER_SHIFT);
        TEST_ASSERT(lines().lineCount() == 2);
        TEST_ASSERT(lines().lineStart(1) == editor.content.text.size());
        app.setVariable("source", u8"где!");
        app.refreshBindings();
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(editor.content.text == u8"где!");
        TEST_ASSERT(lines().lineText(0) == u8"где!");
        driver.press(Key::BACKSPACE);
        TEST_ASSERT(lines().lineText(0) == u8"где");
        driver.press(Key::Z, MODIFIER_CONTROL);
        TEST_ASSERT(lines().lineText(0) == u8"где!");
    }

    void testCodeEditRollback()
    {
        gran::text::internal::CodeDocument document;
        const std::string original = "one\ntwo";
        const auto version = document.version(original);
        const auto* pieces = &document.lines(original);
        const auto* folds = document.folds(original).get();
        TEST_ASSERT_THROWS(document.edited(original, 0, 3, "first\nline",
            [](const std::string&) { throw std::logic_error("test commit cancellation"); }), std::logic_error);
        TEST_ASSERT(document.observedVersion() == version && document.revision() == 0);
        TEST_ASSERT(document.knownFolds() == folds);
        TEST_ASSERT(pieces->lineCount() == 2 && pieces->lineText(0) == "one");
        TEST_ASSERT(document.edited(original, 0, 3, "first\nline") == "first\nline\ntwo");
    }
}

namespace suites
{
    void registerCodeEditorTests(test::TestRunner& runner)
    {
        runner.add("code editor: literal CDATA and separate value binding", testCodeEditorLiteralAndBinding);
        runner.add("code editor: input, undo and read-only text", testCodeEditorInputUndoAndReadOnly);
        runner.add("code editor: length limits for expressions and literal text", testCodeEditorLengthLimits);
        runner.add("code editor: independent literal template copies", testCodeEditorTemplateCopies);
        runner.add("code editor: document history after external replacement", testCodeEditorDocumentHistory);
        runner.add("code editor: canceled edit retains document and line index", testCodeEditRollback);
    }
}
