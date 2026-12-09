#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/capi/gran.h"
#include "gran/capi/internal/bridge.hpp"
#include "gran/platform/host.hpp"
#include "gran/render/internal/scene_internal.hpp"

namespace
{
    // Панель принимает ввод, находит текст и возвращает фокус редактору после закрытия.
    // The panel accepts input, finds text and hands focus back to the editor on close.
    void testCodeSearchPanel()
    {
        using namespace gran;
        using namespace gran::platform;
        AppOptions options;
        options.headless = true;
        options.backend = rhi::BackendKind::NONE;
        Application app(options);
        app.loadString(u8"<Window width='480' height='240'><CodeEditor id='code' value='ёж 日 ёж'/></Window>");
        AppDriver driver(app);
        driver.start();
        auto& editor = *app.find("code");
        app.focus(&editor);
        const auto closed = render::internal::contentRect(editor);
        driver.press(Key::F, MODIFIER_CONTROL);
        auto& query = *ui::searchField(editor, ui::SearchPart::QUERY);
        auto& replacement = *ui::searchField(editor, ui::SearchPart::REPLACEMENT);
        TEST_ASSERT(query.visible && !replacement.visible);
        const auto findView = render::internal::contentRect(editor);
        TEST_ASSERT(query.layout.frame.width > 0 && query.layout.frame.y < findView.y && findView.y > closed.y);
        driver.type(u8"ёж");
        TEST_ASSERT(query.content.text == u8"ёж" && editor.content.codeMatch.begin == 0 && editor.content.codeMatch.end == 4);
        driver.press(Key::F3, MODIFIER_SHIFT);
        TEST_ASSERT(editor.content.codeMatch.begin == 9);
        driver.press(Key::ENTER);
        TEST_ASSERT(editor.content.codeMatch.begin == 0);
        driver.press(Key::A, MODIFIER_CONTROL);
        driver.type("absent");
        TEST_ASSERT(!editor.content.codeMatch.version && ui::searchField(editor, ui::SearchPart::STATUS)->visible);
        driver.press(Key::A, MODIFIER_CONTROL);
        driver.type(u8"ёж");
        TEST_ASSERT(editor.content.codeMatch.version && !ui::searchField(editor, ui::SearchPart::STATUS)->visible);
        if (editor.content.codeMatch.begin != 0) driver.press(Key::ENTER);
        TEST_ASSERT(editor.content.codeMatch.begin == 0);
        driver.press(Key::H, MODIFIER_CONTROL);
        TEST_ASSERT(replacement.visible && render::internal::contentRect(editor).y > findView.y);
        driver.click(replacement);
        driver.type(u8"猫");
        driver.press(Key::ENTER);
        TEST_ASSERT(editor.content.text == u8"猫 日 ёж");
        driver.press(Key::ESCAPE);
        TEST_ASSERT(!query.visible && !replacement.visible);
        driver.press(Key::END, hostOs() == HostOs::MACOS ? 0 : MODIFIER_CONTROL);
        driver.type("!");
        TEST_ASSERT(editor.content.text == u8"猫 日 ёж!");
    }

    // Действия C ABI работают до запуска окна и используют единый шаг отмены.
    // The C ABI commands work before the window runs and use one undo step.
    void testCodeSearchCommands()
    {
        gran_app* handle = nullptr;
        TEST_ASSERT(gran_app_create(nullptr, &handle) == GRAN_OK);
        const std::unique_ptr<gran_app, decltype(&gran_app_destroy)> app(handle, gran_app_destroy);
        TEST_ASSERT(gran_app_load(handle, u8"<Window><CodeEditor id='code' value='ааа 日 аа'/></Window>", 0) == GRAN_OK);
        auto& editor = *handle->application.find("code");
        TEST_ASSERT(gran_app_command(handle, "codeSetQuery", "code", u8"аа") == GRAN_OK);
        TEST_ASSERT(gran_app_command(handle, "codeFindNext", "code", nullptr) == GRAN_OK);
        TEST_ASSERT(editor.content.codeMatch.begin == 0 && editor.content.codeMatch.end == 4);
        TEST_ASSERT(gran_app_command(handle, "codeFindPrevious", "code", nullptr) == GRAN_OK);
        TEST_ASSERT(editor.content.codeMatch.begin == 11 && editor.content.codeMatch.end == 15);
        TEST_ASSERT(gran_app_command(handle, "codeSetReplacement", "code", "") == GRAN_OK);
        TEST_ASSERT(gran_app_command(handle, "codeReplaceAll", "code", nullptr) == GRAN_OK);
        TEST_ASSERT(editor.content.text == u8"а 日 ");
        TEST_ASSERT(editor.content.history && editor.content.history->steps.count() == 1);
        editor.content.history->activeField = &editor;
        TEST_ASSERT(editor.content.history->steps.undo());
        editor.content.history->activeField = nullptr;
        TEST_ASSERT(editor.content.text == u8"ааа 日 аа");
    }

    // Старая позиция не применяется после внешней замены документа той же длины.
    // A former match position is not reused after an equal-length external text change.
    void testCodeSearchInvalidationAndLimits()
    {
        gran::Application app;
        app.loadString(u8"<Window><Stack><CodeEditor id='code' maxLength='6' value='ёж кот'/><CodeEditor id='locked' readOnly='true' value='ёж'/></Stack></Window>");
        auto& editor = *app.find("code");
        auto& locked = *app.find("locked");
        TEST_ASSERT(app.codeSearch(editor, "codeSetQuery", "absent"));
        TEST_ASSERT(app.codeSearch(editor, "codeShowFind"));
        TEST_ASSERT(gran::ui::searchField(editor, gran::ui::SearchPart::STATUS)->visible);
        TEST_ASSERT(app.codeSearch(editor, "codeCloseFind"));
        app.codeSearch(editor, "codeSetQuery", u8"ёж");
        app.codeSearch(editor, "codeFindNext");
        editor.content.text = u8"кот ёж";
        app.codeSearch(editor, "codeSetReplacement", u8"ёжик");
        app.codeSearch(editor, "codeReplace");
        TEST_ASSERT(editor.content.text == u8"кот ёж" && !editor.content.history);
        app.codeSearch(editor, "codeSetReplacement", u8"ёж!");
        app.codeSearch(editor, "codeReplace");
        TEST_ASSERT(editor.content.text == u8"кот ёж" && !editor.content.history);
        app.codeSearch(editor, "codeSetReplacement", u8"да");
        app.codeSearch(editor, "codeReplace");
        TEST_ASSERT(editor.content.text == u8"кот да");
        app.codeSearch(locked, "codeSetQuery", u8"ёж");
        app.codeSearch(locked, "codeSetReplacement", u8"да");
        app.codeSearch(locked, "codeReplaceAll");
        TEST_ASSERT(locked.content.text == u8"ёж" && !locked.content.history);
    }

    void testCodeSearchGraphemeSelection()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString(u8"<Window><CodeEditor id='code' value='e\u0301x'/></Window>");
        gran::AppDriver driver(app);
        driver.start();
        auto& editor = *app.find("code");
        TEST_ASSERT(app.codeSearch(editor, "codeShowFind"));
        TEST_ASSERT(app.codeSearch(editor, "codeSetQuery", u8"\u0301"));
        driver.settle();
        TEST_ASSERT(editor.content.codeMatch.begin == 1 && editor.content.codeMatch.end == 3);
        TEST_ASSERT(editor.content.anchor == 0 && editor.content.caret == 3);
        TEST_ASSERT(app.codeSearch(editor, "codeReplace"));
        TEST_ASSERT(editor.content.text == "ex");
    }
}

namespace suites
{
    void registerCodeEditorSearchTests(test::TestRunner& runner)
    {
        runner.add("code editor search: keyboard panel, live query and replace", testCodeSearchPanel);
        runner.add("code editor search: C commands and non-overlapping single undo", testCodeSearchCommands);
        runner.add("code editor search: stale match, length and read-only", testCodeSearchInvalidationAndLimits);
        runner.add("code editor search: grapheme selection retains exact match", testCodeSearchGraphemeSelection);
    }
}
