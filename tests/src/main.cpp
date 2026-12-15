#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/core/i18n.hpp"

#include <cstdio>
#include <string_view>

namespace suites { void registerImeAnchorTests(test::TestRunner& runner); }

namespace
{
    // Функция регистрации одного набора тестов
    // The registration function of one test suite
    using SuiteRegistrar = void (*)(test::TestRunner&);

    // Все наборы в порядке запуска: новый набор достаточно добавить сюда
    // All suites in the run order: a new suite only needs to be added here
    const SuiteRegistrar SUITES[] = {
        suites::registerCapiTests, suites::registerVersionTests,
        suites::registerI18nTests, suites::registerGeometryTests, suites::registerUriListTests, suites::registerReloadTests, suites::registerLiveAppTests, suites::registerComponentTests, suites::registerExpressionTests, suites::registerBuiltinCommandTests, suites::registerWindowOwnerTests, suites::registerTaskPoolTests, suites::registerLogTests, suites::registerResourceTests, suites::registerSettingsTests, suites::registerShortcutTests, suites::registerShortcutSymbolsTests, suites::registerHeadlessWindowTests, suites::registerAppDriverTests, suites::registerDriverFieldTests, suites::registerTextStepTests, suites::registerDriverKeyTests, suites::registerTextKeyTests, suites::registerFontDamageTests, suites::registerGraphemeTests, suites::registerInflateLimitTests, suites::registerAppDriverLifeTests, suites::registerCommandTests, suites::registerUndoStackTests, suites::registerTextUndoTests, suites::registerAppUndoTests, suites::registerPixelCompareTests, suites::registerAdapterChoiceTests,
        suites::registerWindowFrameTests, suites::registerPlatformFrameTests, suites::registerStyleNumberTests, suites::registerStyleColorTests,
        suites::registerStylePaintTests, suites::registerStyleMotionTests,
        suites::registerStyleTrackTests, suites::registerMarkupTests, suites::registerCustomizationTests,
        suites::registerLayoutCreationTests,
        suites::registerImeAnchorTests,
        suites::registerPieceTableTests,
        suites::registerCodeEditorTests,
        suites::registerCodeEditorLayoutTests,
        suites::registerCodeEditorTokenTests,
        suites::registerCodeEditorSearchTests,
        suites::registerCodeEditorFoldTests,
        suites::registerChartTests,
        suites::registerHmiTests,
        suites::registerLayoutEditModeTests,
        suites::registerLayoutComputedStyleTests,
        suites::registerLayoutFramesTests,
        suites::registerLayoutRedrawReasonTests,
        suites::registerLayoutFrameTimeTests,
        suites::registerLayoutXPathTests,
        suites::registerLayoutAttributeTests,
        suites::registerCompiledMarkupTests,
        suites::registerLayoutInspectionNodeTests,
        suites::registerLayoutInspectionTreeTests,
        suites::registerLayoutGpuCountersTests,
        suites::registerAppDriverXPathTests,
        suites::registerAppDriverWaitTests,
        suites::registerLayoutPreviewTests,
        suites::registerNumberBoxTests,
        suites::registerComboBoxTests,
        suites::registerFormControlsTests,
        suites::registerProfileRuntimeTests,
        suites::registerProfileSafetyTests, suites::registerProfileMacroTests,
        suites::registerLayoutStackTests, suites::registerLayoutGridTests, suites::registerUtf8PngTests, suites::registerJpegTests, suites::registerVectorShapeTests,
        suites::registerMappedFileTests, suites::registerPathTextTests, suites::registerFileSystemTests, suites::registerFileSystemEdgeTests, suites::registerTextSelectionTests, suites::registerAccessibilityTests, suites::registerAccessActionTests,
        suites::registerPasswordMaskTests, suites::registerTextAreaTests, suites::registerRichTextTests, suites::registerRichEditorTests, suites::registerRichExportTests, suites::registerRichFormatTests, suites::registerRichImportTests, suites::registerPopupTests, suites::registerLayerOrderTests, suites::registerMenuBarTests, suites::registerMenuAccessTests, suites::registerToolBarTests, suites::registerStatusBarTests, suites::registerFeedbackTests, suites::registerExpanderTests, suites::registerWizardTests, suites::registerToastTests, suites::registerControlMotionTests, suites::registerSplitterTests, suites::registerDocumentTabsTests, suites::registerDockTests, suites::registerFrameRebuildTests, suites::registerDockFloatTests, suites::registerWin32KeyMenuTests, suites::registerDialogTests, suites::registerWidgetTests, suites::registerEventRoutingTests, suites::registerEventInputTests, suites::registerDataListTests, suites::registerModelSignalTests, suites::registerSelectionModelTests, suites::registerTreeSelectionTests, suites::registerSortFilterTests, suites::registerCellValueTests, suites::registerDataSourceTests, suites::registerModelMarkupTests, suites::registerListBindingTests, suites::registerWebViewTests, suites::registerIncrementalLayoutTests, suites::registerExtentIndexTests, suites::registerVariableListTests, suites::registerScrollBarTests, suites::registerDataGridTests, suites::registerGridLayoutTextTests, suites::registerGridColumnTests, suites::registerGridReviewTests, suites::registerGridEditTests, suites::registerGridEditMoreTests, suites::registerColumnFilterTests, suites::registerTreeViewTests, suites::registerTreeGridTests, suites::registerGridAccessTests, suites::registerUiaGridTests, suites::registerCellEditEventTests, suites::registerFlexAutoMinTests, suites::registerFlexFreeSpaceTests, suites::registerEarlyReviewTests, suites::registerAtlasUploadTests, suites::registerLayoutCacheTests, suites::registerInputBoundsTests, suites::registerTimerQueueTests, suites::registerKeyframeTests, suites::registerKeyframeAnimatorTests, suites::registerChatJsonTests, suites::registerChatInputReviewTests, suites::registerChatStreamTests, suites::registerChatMarkdownTests
    };
}

/*
** Точка входа тестов: регистрирует все наборы и запускает их.
** Код возврата 0 — всё прошло, 1 — есть упавшие тесты.
**
** The test entry point: registers all suites and runs them.
** Exit code 0 — everything passed, 1 — there are failed tests.
*/
int main(int argc, char** argv)
{
    test::TestRunner runner;

    test::enableUtf8Console();
    // Тексты ошибок в тестах сверяются по-русски — независимо от языка сборки
    // Tests compare error texts in Russian — regardless of the build language
    gran::i18n::setLanguage("ru");
    if (argc == 1)
    {
        for (SuiteRegistrar registrar : SUITES)
            registrar(runner);
    }
    else if (argc == 2 && std::string_view(argv[1]) == "--parsers")
    {
        const SuiteRegistrar parsers[] = {
            suites::registerFontDamageTests, suites::registerUtf8PngTests, suites::registerJpegTests,
            suites::registerInflateLimitTests, suites::registerVectorShapeTests, suites::registerMarkupTests,
            suites::registerExpressionTests, suites::registerStylePaintTests, suites::registerGraphemeTests,
            suites::registerDataSourceTests, suites::registerChatJsonTests
        };
        for (SuiteRegistrar registrar : parsers)
            registrar(runner);
    }
    else
    {
        std::fputs("Usage: gran_tests [--parsers]\n", stderr);
        return 2;
    }
    if (runner.runAll() != 0)
        return 1;
    return 0;
}
