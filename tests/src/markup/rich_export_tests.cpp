#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "support/layout_helpers.hpp"
#include "gran/ui/node.hpp"
#include "gran/markup/rich_text.hpp"

namespace
{
    void testRichTextMarkdownExport()
    {
        const char* markup = "<Window><RichTextEditor id=\"text\"><Span fontWeight=\"700\">bold</Span> * [text]</RichTextEditor></Window>";
        auto doc = support::layoutMarkup(markup, 400, 300);
        const auto* text = gran::ui::findNode(*doc.root, "text");

        TEST_ASSERT(text != nullptr);
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(*text), "**bold** \\* \\[text\\]");
        auto cyrillic = support::layoutMarkup("<Window><RichTextEditor id=\"r\">я<Span fontWeight=\"700\">бло</Span>ко</RichTextEditor></Window>", 400, 300);
        const auto* editor = gran::ui::findNode(*cyrillic.root, "r");
        TEST_ASSERT(editor != nullptr);
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(*editor), "я**бло**ко");
    }

    void testRichTextMarkdownExportEscaping()
    {
        const char* markup = "<Window><RichTextEditor id=\"text\"><Span color=\"#663399\">  &amp;&lt;&gt;&quot;\nnext</Span></RichTextEditor></Window>";
        auto doc = support::layoutMarkup(markup, 400, 300);
        const auto* text = gran::ui::findNode(*doc.root, "text");

        TEST_ASSERT(text != nullptr);
        const auto html = gran::markup::richTextHtml(*text);
        TEST_ASSERT_EQ(html, "<div style=\"white-space:pre-wrap\"><span style=\"color:#663399ff;\">  &amp;&lt;&gt;&quot;&#10;next</span></div>");
        TEST_ASSERT(gran::markup::richTextMarkdown(*text) == html);
    }

    void testRichTextMarkdownExportMixedStyles()
    {
        const char* markup = "<Window><RichTextEditor id=\"text\"><Span fontWeight=\"700\" fontStyle=\"italic\">both</Span></RichTextEditor></Window>";
        auto doc = support::layoutMarkup(markup, 400, 300);
        const auto* text = gran::ui::findNode(*doc.root, "text");

        TEST_ASSERT(text != nullptr);
        TEST_ASSERT_EQ(gran::markup::richTextMarkdown(*text), "***both***");
        TEST_ASSERT(gran::markup::richTextHtml(*text).find("font-weight:700;font-style:italic;") != std::string::npos);
    }

    void testRichExportFamiliesAndUnicode()
    {
        const char* markup = "<Window><RichTextEditor id=\"r\"><Span fontWeight=\"700\">&#160;word</Span>"
            "<Span fontFamily=\"Segoe UI, monospace\">code</Span></RichTextEditor></Window>";
        auto doc = support::layoutMarkup(markup, 400, 300);
        const auto& editor = *gran::ui::findNode(*doc.root, "r");
        const auto html = gran::markup::richTextHtml(editor);
        TEST_ASSERT(html.find("font-family:'Segoe UI',monospace;") != std::string::npos);
        TEST_ASSERT(gran::markup::richTextMarkdown(editor) == html);
    }
}

namespace suites
{
    void registerRichExportTests(test::TestRunner& runner)
    {
        runner.add("richtext: markdown export", testRichTextMarkdownExport);
        runner.add("richtext: markdown export escaping", testRichTextMarkdownExportEscaping);
        runner.add("richtext: markdown export mixed styles", testRichTextMarkdownExportMixedStyles);
        runner.add("richtext: font list and unicode boundaries", testRichExportFamiliesAndUnicode);
    }
}
