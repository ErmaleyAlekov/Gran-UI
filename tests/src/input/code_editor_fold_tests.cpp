#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/capi/internal/bridge.hpp"
#include "gran/platform/host.hpp"
#include "gran/render/internal/scene_internal.hpp"
#include "gran/text/internal/code_folds.hpp"

namespace
{
    // Скобки в строках и комментариях не открывают и не закрывают блоки.
    // Brackets in strings and comments do not start or finish blocks.
    void testAutomaticFolds()
    {
        using namespace gran::text::internal;
        const auto blocks = automaticCodeFolds("outer {\n\"}\" // {\n/* [\n*/\ninner [\ncontent\n]\n}\n");
        TEST_ASSERT(blocks.size() == 2);
        TEST_ASSERT(blocks[0].firstLine == 0 && blocks[0].lastLine == 7);
        TEST_ASSERT(blocks[1].firstLine == 4 && blocks[1].lastLine == 6);
        const auto indent = automaticCodeFolds("root:\n\touter\n\n\t\tleaf\n\tpeer\nend\n");
        TEST_ASSERT(indent.size() == 2);
        TEST_ASSERT(indent[0].firstLine == 0 && indent[0].lastLine == 4);
        TEST_ASSERT(indent[1].firstLine == 1 && indent[1].lastLine == 3);
        const auto branches = automaticCodeFolds("if (ok) {\nfirst();\n} else {\nsecond();\n}");
        TEST_ASSERT(branches.size() == 2);
        TEST_ASSERT(branches[0].firstLine == 0 && branches[0].lastLine == 1);
        TEST_ASSERT(branches[1].firstLine == 2 && branches[1].lastLine == 4);
    }

    // Внутренний блок остаётся свёрнутым после раскрытия внешнего блока.
    // The inner block stays collapsed when the outer block is reopened.
    void testNestedFoldsAndRows()
    {
        gran::text::internal::FoldMap map;
        map.blocks = {{0, 4}, {1, 3}};
        TEST_ASSERT(map.toggle(1) && map.toggle(0));
        TEST_ASSERT(map.hidden.size() == 1 && map.hiding(3) && map.hiding(3)->firstLine == 0);
        TEST_ASSERT(map.toggle(0));
        TEST_ASSERT(map.hidden.size() == 1 && map.hiding(3) && map.hiding(3)->firstLine == 1 && !map.hiding(1));
        gran::render::internal::EditorRows rows(6);
        rows.measure(1, 2);
        rows.measure(3, 4);
        rows.setFolds(map.hidden);
        TEST_ASSERT(rows.count() == 5);
        TEST_ASSERT(rows.start(1) == 1 && rows.start(4) == 3);
        TEST_ASSERT(rows.lineAt(1) == 1 && rows.lineAt(2) == 1 && rows.lineAt(3) == 4);
        TEST_ASSERT(rows.next(1) == 4 && rows.previous(4) == 1);
        TEST_ASSERT(map.reveal(3) && map.hidden.empty());
        rows.setFolds(map.hidden);
        TEST_ASSERT(rows.count() == 10 && rows.lineAt(rows.start(3)) == 3);
        gran::ui::Node editor;
        editor.content.codeEditor = true;
        editor.content.text = "preamble\nouter {\nbody\n}\n";
        auto& doc = editor.content.codeDocument;
        TEST_ASSERT(gran::ui::toggleCodeFold(editor, 1));
        editor.content.text = doc.edited(editor.content.text, 0, 0, "new line\n");
        const auto& shifted = doc.folds(editor.content.text);
        TEST_ASSERT(shifted->hiding(3) && shifted->hiding(3)->firstLine == 2);
    }

    // Ошибочный пакет не удаляет опубликованные диапазоны и их состояние.
    // An invalid batch leaves the published ranges and their state intact.
    void testCodeFoldABI()
    {
        gran_app* handle = nullptr;
        TEST_ASSERT(gran_app_create(nullptr, &handle) == GRAN_OK);
        const std::unique_ptr<gran_app, decltype(&gran_app_destroy)> app(handle, gran_app_destroy);
        TEST_ASSERT(gran_app_load(handle, "<Window><CodeEditor id='code'><![CDATA[a\nb\nc\nd\ne]]></CodeEditor></Window>", 0) == GRAN_OK);
        uint64_t version = 0;
        char* snapshot = nullptr;
        TEST_ASSERT(gran_code_editor_snapshot(handle, "code", &version, &snapshot) == GRAN_OK);
        gran_string_free(snapshot);
        const gran_code_fold ranges[]{{1, 2}, {0, 3}};
        int applied = 0;
        TEST_ASSERT(gran_code_editor_set_folds(handle, "code", version, ranges, 2, &applied) == GRAN_OK && applied);
        TEST_ASSERT(gran_app_command(handle, "codeToggleFold", "code", "1") == GRAN_OK);
        const gran_code_fold crossing[]{{0, 2}, {1, 3}};
        TEST_ASSERT(gran_code_editor_set_folds(handle, "code", version, crossing, 2, &applied) == GRAN_INVALID_ARGUMENT && !applied);
        auto& editor = *handle->application.find("code");
        auto& doc = editor.content.codeDocument;
        TEST_ASSERT(doc.folds(editor.content.text)->blocks.size() == 2 && doc.folds(editor.content.text)->hiding(2));
        TEST_ASSERT(gran_code_editor_set_folds(handle, "code", version, ranges, 2, &applied) == GRAN_OK && applied);
        TEST_ASSERT(doc.folds(editor.content.text)->hiding(2));
        const gran_update update{"code", "text", "A\nb\nc\nd\ne"};
        TEST_ASSERT(gran_app_apply(handle, &update, 1) == GRAN_OK);
        TEST_ASSERT(gran_code_editor_set_folds(handle, "code", version, ranges, 2, &applied) == GRAN_OK && !applied);
        TEST_ASSERT(!doc.folds(editor.content.text)->external && doc.folds(editor.content.text)->hidden.empty());
    }

    // Нажатие по маркеру учитывает преобразование редактора и не сдвигает каретку вниз.
    // A gutter click accounts for the editor transform and does not move the caret down.
    void clickFirstFold(gran::AppDriver& driver, const gran::ui::Node& node)
    {
        using namespace gran;
        const auto box = render::internal::contentRect(node);
        text::FontLibrary fonts;
        render::TextEngine engine(fonts);
        const auto& layout = engine.editorFor(node, box.width);
        TEST_ASSERT(layout.markerWidth > 0);
        const auto point = affineApply(ui::nodeToWindow(node), {box.x + layout.gutter - layout.markerWidth / 2,
            box.y + node.computed.fontSize * node.computed.lineHeight / 2});
        platform::Event event{};
        event.position = point;
        event.button = platform::MouseButton::LEFT;
        event.kind = platform::EventKind::MOUSE_DOWN;
        driver.window().pushEvent(event);
        event.kind = platform::EventKind::MOUSE_UP;
        driver.window().pushEvent(event);
        driver.settle();
    }

    void testCodeFoldNavigation()
    {
        using namespace gran;
        using namespace gran::platform;
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        app.loadString("<Window width='520' height='270'><CodeEditor id='code' width='300' height='130' transform='scale(1.2)'><![CDATA[head\nneedle\ninner\nafter\ntail]]></CodeEditor></Window>");
        AppDriver driver(app);
        driver.start();
        auto& node = *app.find("code");
        auto& field = node.content;
        auto& doc = field.codeDocument;
        app.focus(&node);
        TEST_ASSERT(ui::setCodeFolds(node, doc.version(field.text), {{0, 2}, {3, 4}}));
        driver.settle();
        clickFirstFold(driver, node);
        TEST_ASSERT(doc.folds(field.text)->hiding(1) && field.caret == 0);
        driver.press(Key::DOWN);
        TEST_ASSERT(field.caret == field.text.find("after"));
        TEST_ASSERT(ui::toggleCodeFold(node, 3));
        driver.press(Key::END, hostOs() == HostOs::MACOS ? 0 : MODIFIER_CONTROL);
        TEST_ASSERT(field.caret == field.text.size() && !doc.folds(field.text)->hiding(4));
        app.codeSearch(node, "codeSetQuery", "needle");
        app.codeSearch(node, "codeFindNext");
        TEST_ASSERT(field.codeMatch.begin == field.text.find("needle") && !doc.folds(field.text)->hiding(1));
        TEST_ASSERT(ui::toggleCodeFold(node, 0) && ui::toggleCodeFold(node, 3));
        app.codeSearch(node, "codeSetQuery", "head\nneedle\ninner\nafter\ntail");
        app.codeSearch(node, "codeFindNext");
        TEST_ASSERT(field.codeMatch.begin == 0 && field.codeMatch.end == field.text.size());
        TEST_ASSERT(!doc.folds(field.text)->hiding(1) && !doc.folds(field.text)->hiding(4));
    }
}

namespace suites
{
    void registerCodeEditorFoldTests(test::TestRunner& runner)
    {
        runner.add("code editor folds: automatic brackets and indentation", testAutomaticFolds);
        runner.add("code editor folds: nested state and visual rows", testNestedFoldsAndRows);
        runner.add("code editor folds: C ranges are atomic and versioned", testCodeFoldABI);
        runner.add("code editor folds: transformed gutter, navigation and reveal", testCodeFoldNavigation);
    }
}
