#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/render/ime_anchor.hpp"
#include "gran/ui/node.hpp"

namespace
{
    void testImeAnchorEmptyInput()
    {
        gran::text::FontLibrary fonts;
        gran::render::TextEngine engine(fonts);
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::INPUT;
        node.layout.frame = {10, 20, 140, 40};
        node.computed.padding.left = 7;
        node.computed.padding.top = 3;
        node.computed.fontSize = 16;
        node.computed.lineHeight = 1.25f;
        const auto anchor = gran::render::imeAnchor(engine, node);
        TEST_ASSERT_NEAR(anchor.area.x, 17.0f);
        TEST_ASSERT_NEAR(anchor.area.height, 20.0f);
        TEST_ASSERT_NEAR(anchor.baseline.x, anchor.area.x);
        TEST_ASSERT(anchor.baseline.y > anchor.area.y);
        node.computed.lineHeight = 0;
        TEST_ASSERT(gran::render::imeAnchor(engine, node).area.height > 0);
        node.content.readOnly = true;
        const auto readOnly = gran::render::imeAnchor(engine, node);
        TEST_ASSERT(readOnly.area.width == 0 && readOnly.area.height == 0);
    }

    void testImeAnchorUtf8WrapAndScroll()
    {
        gran::text::FontLibrary fonts;
        gran::render::TextEngine engine(fonts);
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::TEXT_AREA;
        node.layout.frame = {10, 20, 45, 48};
        node.content.text = u8"🌍\nword word word word word word";
        node.content.caret = std::string(u8"🌍").size();
        const auto afterEmoji = gran::render::imeAnchor(engine, node);
        ++node.content.caret;
        const auto secondLine = gran::render::imeAnchor(engine, node);
        TEST_ASSERT_NEAR(secondLine.area.y - afterEmoji.area.y, secondLine.area.height);
        TEST_ASSERT_NEAR(secondLine.area.x, node.layout.frame.x);
        node.content.caret = node.content.text.size();
        const auto wrapped = gran::render::imeAnchor(engine, node);
        TEST_ASSERT(wrapped.area.y > secondLine.area.y);
        node.layout.scrollOffset.y = 18;
        const auto scrolled = gran::render::imeAnchor(engine, node);
        TEST_ASSERT_NEAR(scrolled.area.y, wrapped.area.y - 18.0f);
        TEST_ASSERT_NEAR(scrolled.baseline.y, wrapped.baseline.y - 18.0f);
    }

    void testImeAnchorCodeEditorGutter()
    {
        gran::text::FontLibrary fonts;
        gran::render::TextEngine engine(fonts);
        gran::ui::Node node;
        node.kind = gran::ui::ElementKind::TEXT_AREA;
        node.layout.frame = {10, 20, 220, 100};
        node.content.text = "first\nsecond";
        const auto plain = gran::render::imeAnchor(engine, node);
        node.content.codeEditor = true;
        const auto code = gran::render::imeAnchor(engine, node);
        TEST_ASSERT(code.area.x > plain.area.x);
        node.content.caret = 6;
        const auto secondLine = gran::render::imeAnchor(engine, node);
        TEST_ASSERT_NEAR(secondLine.area.x, code.area.x);
        TEST_ASSERT_NEAR(secondLine.area.y - code.area.y, code.area.height);
    }

    void testImeAnchorInheritedTransform()
    {
        gran::text::FontLibrary fonts;
        gran::render::TextEngine engine(fonts);
        gran::ui::Node parent;
        auto& node = gran::ui::appendChild(parent, std::make_unique<gran::ui::Node>());
        node.kind = gran::ui::ElementKind::TEXT_AREA;
        node.layout.frame = {11, 13, 150, 90};
        const auto initial = gran::render::imeAnchor(engine, node);
        parent.computed.transform.push_back({gran::style::TransformKind::TRANSLATE, 23, 31});
        const auto translated = gran::render::imeAnchor(engine, node);
        TEST_ASSERT_NEAR(translated.area.x, initial.area.x + 23.0f);
        TEST_ASSERT_NEAR(translated.area.y, initial.area.y + 31.0f);
        TEST_ASSERT_NEAR(translated.area.height, initial.area.height);
        TEST_ASSERT_NEAR(translated.baseline.x, initial.baseline.x + 23.0f);
        TEST_ASSERT_NEAR(translated.baseline.y, initial.baseline.y + 31.0f);
    }
}

namespace suites
{
    void registerImeAnchorTests(test::TestRunner& runner)
    {
        runner.add("ime anchor: empty input and read-only", testImeAnchorEmptyInput);
        runner.add("ime anchor: UTF-8, wrap and scroll", testImeAnchorUtf8WrapAndScroll);
        runner.add("ime anchor: code editor gutter", testImeAnchorCodeEditorGutter);
        runner.add("ime anchor: inherited transform", testImeAnchorInheritedTransform);
    }
}
