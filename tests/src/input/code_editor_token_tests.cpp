#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/capi/gran.h"
#include "gran/capi/internal/bridge.hpp"
#include "gran/render/internal/scene_internal.hpp"
#include "gran/rhi/null/null_backend.hpp"

#include <algorithm>
#include <cstring>
#include <limits>

namespace
{
    // Отклонённый пакет сохраняет опубликованный набор и сбрасывает флаг применения.
    // A rejected batch preserves the published ranges and clears the applied flag.
    void testCodeTokenAbi()
    {
        gran_app* handle = nullptr;
        TEST_ASSERT(gran_app_create(nullptr, &handle) == GRAN_OK);
        const std::unique_ptr<gran_app, decltype(&gran_app_destroy)> app(handle, gran_app_destroy);
        TEST_ASSERT(gran_app_load(handle, u8"<Window><CodeEditor id='code' value='ёж'/></Window>", 0) == GRAN_OK);
        uint64_t version = 0;
        char* text = nullptr;
        TEST_ASSERT(gran_code_editor_snapshot(handle, "code", &version, &text) == GRAN_OK);
        const std::unique_ptr<char, decltype(&gran_string_free)> snapshot(text, gran_string_free);
        TEST_ASSERT(snapshot && std::strcmp(snapshot.get(), u8"ёж") == 0);
        auto& doc = handle->application.find("code")->content.codeDocument;
        const gran_code_token valid{0, 2, 1, 0, 0, 1};
        int applied = 0;
        TEST_ASSERT(gran_code_editor_set_tokens(handle, "code", version, &valid, 1, &applied) == GRAN_OK && applied);
        const gran_code_token invalid[]{{0, 2, 0, 1, 0, 1}, {2, 3, 0, 1, 0, 1}};
        TEST_ASSERT(gran_code_editor_set_tokens(handle, "code", version, invalid, 2, &applied) == GRAN_INVALID_ARGUMENT);
        TEST_ASSERT(!applied && doc.tokens() && doc.tokens()->size() == 1 && doc.tokens()->front().color.r == 1);
        const gran_code_token invalidColor{0, 2, 0, 0, 0, std::numeric_limits<float>::quiet_NaN()};
        TEST_ASSERT(gran_code_editor_set_tokens(handle, "code", version, &invalidColor, 1, &applied) == GRAN_INVALID_ARGUMENT);
        const gran_update update{"code", "text", u8"уж"};
        TEST_ASSERT(gran_app_apply(handle, &update, 1) == GRAN_OK);
        const gran_update restore{"code", "text", u8"ёж"};
        TEST_ASSERT(gran_app_apply(handle, &restore, 1) == GRAN_OK);
        TEST_ASSERT(gran_code_editor_set_tokens(handle, "code", version, &valid, 1, &applied) == GRAN_OK);
        TEST_ASSERT(!applied && !doc.tokens());
    }

    // Один диапазон задаёт цвет глифов на нескольких визуальных строках.
    // One span colors glyphs on multiple visual rows.
    void testCodeTokenScene()
    {
        using namespace gran;
        rhi::NullBackend backend;
        text::FontLibrary fonts;
        render::TextEngine engine(fonts);
        text::GlyphAtlas atlas;
        render::GradientRamps ramps;
        render::ImageStore images(backend, {});
        render::SceneResources resources{engine, atlas, ramps, images};
        render::Scene scene;
        ui::Node node;
        node.kind = ui::ElementKind::TEXT_AREA;
        node.content.codeEditor = true;
        node.content.text = "abcdefghijklm Z";
        node.computed.color = Color{0, 0, 1, 1};
        node.layout.frame = {0, 0, 50, 200};
        const auto snapshot = ui::codeSnapshot(node);
        const Color red{1, 0, 0, 1};
        TEST_ASSERT(ui::setCodeTokens(node, snapshot.version, {{0, 13, red}}));
        ui::Node copied;
        copied.content = node.content;
        TEST_ASSERT(!ui::setCodeTokens(copied, snapshot.version, {{0, 13, red}}));
        render::buildScene(node, {}, 1, resources, scene);
        const auto packedRed = colorPackPremultiplied(red);
        const auto packedBlue = colorPackPremultiplied(node.computed.color);
        float firstRed = -1;
        bool wrapped = false;
        bool ordinary = false;
        std::uint32_t textClip = 0;
        for (const auto& instance : scene.instances)
        {
            if (instance.kind != render::KIND_GLYPH) continue;
            if (instance.fill == packedRed)
            {
                if (firstRed < 0) firstRed = instance.rect[1];
                textClip = instance.clip;
                wrapped |= instance.rect[1] > firstRed + node.computed.fontSize;
            }
            else if (instance.fill == packedBlue && textClip != 0 && instance.clip == textClip)
                ordinary = true;
        }
        TEST_ASSERT(wrapped);
        TEST_ASSERT(ordinary);
        node.content.text.front() = 'x';
        render::buildScene(node, {}, 1, resources, scene);
        TEST_ASSERT(std::none_of(scene.instances.begin(), scene.instances.end(), [packedRed](const auto& instance) {
            return instance.kind == render::KIND_GLYPH && instance.fill == packedRed;
        }));
    }

    // Публикация без входных событий запрашивает ровно один новый кадр.
    // Publishing without input events requests exactly one new frame.
    void testCodeTokenFrame()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran::Application app(options);
        app.loadString("<Window><CodeEditor id='code' value='text'/></Window>");
        gran::AppDriver driver(app);
        driver.start();
        driver.settle();
        auto& node = *app.find("code");
        const auto version = gran::ui::codeSnapshot(node).version;
        const auto before = driver.nullStats()->frames;
        TEST_ASSERT(gran::ui::setCodeTokens(node, version, {{0, 4, {1, 0, 0, 1}}}));
        TEST_ASSERT(driver.step() && driver.nullStats()->frames == before + 1);
        TEST_ASSERT(driver.step() && driver.nullStats()->frames == before + 1);
    }
}

namespace suites
{
    void registerCodeEditorTokenTests(test::TestRunner& runner)
    {
        runner.add("code editor tokens: ABI snapshot, validation and stale batch", testCodeTokenAbi);
        runner.add("code editor tokens: glyph colors across soft wraps", testCodeTokenScene);
        runner.add("code editor tokens: publication requests a frame", testCodeTokenFrame);
    }
}
