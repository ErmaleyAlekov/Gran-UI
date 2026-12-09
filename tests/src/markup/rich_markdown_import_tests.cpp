#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/ui/rich_block.hpp"
#include "gran/ui/rich_format.hpp"

namespace
{
    gran::AppOptions importOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void testRichMarkdownImportEditing()
    {
        gran::Application app(importOptions());
        app.loadString(R"(<Window width="420" height="300"><Stack id="host"><RichTextEditor id="source"><Span fontWeight="700">bold</Span> and <Span fontWeight="700" fontStyle="italic">both</Span> * [text] {field}</RichTextEditor><RichTextEditor id="fallback"><Span color="#663399">  color&#10;next</Span></RichTextEditor></Stack></Window>)");
        gran::AppDriver driver(app);
        driver.start();
        const auto markdown = gran::markup::richTextMarkdown(*app.find("source"));
        TEST_ASSERT_EQ(markdown, "**bold** and ***both*** \\* \\[text\\] \\{field\\}");
        const auto& document = app.append(*app.find("host"), gran::markup::importRichTextMarkdown(markdown));
        driver.settle();
        TEST_ASSERT(document.children.size() == 1);
        const auto& paragraph = *document.children.front();
        TEST_ASSERT(paragraph.kind == gran::ui::ElementKind::TEXT_AREA);
        TEST_ASSERT_EQ(paragraph.content.text, "bold and both * [text] {field}");
        const auto runs = gran::ui::styledRuns(paragraph);
        TEST_ASSERT(runs.size() == 4);
        TEST_ASSERT(runs[0].weight == 700 && runs[0].italic == 0);
        TEST_ASSERT(runs[2].weight == 700 && runs[2].italic == 1);
        TEST_ASSERT(runs.back().span->content.bindings.empty());

        const auto fallback = gran::markup::richTextMarkdown(*app.find("fallback"));
        TEST_ASSERT(fallback.find("#663399ff") != std::string::npos);
        const auto& colorDocument = app.append(*app.find("host"), gran::markup::importRichTextMarkdown(fallback));
        driver.settle();
        TEST_ASSERT_EQ(colorDocument.children.front()->content.text, "  color\nnext");
        const auto html = gran::markup::richTextHtml(colorDocument);
        TEST_ASSERT(html.find("color:#663399ff;") != std::string::npos);
        TEST_ASSERT(html.find("  color&#10;next") != std::string::npos);
    }

    void testRichMarkdownImportBlocks()
    {
        const auto document = gran::markup::importRichTextMarkdown(R"(3. outer
   - nested

| Header 1 | Header 2 |
|----------|----------|
<b>Cell 1</b> | Cell 2
~~~cpp | example
  {field} **literal**
next
~~~
)");
        TEST_ASSERT(document->children.size() == 3);
        const auto& ordered = *document->children[0];
        TEST_ASSERT(ordered.content.richBlock->tag == "ol" && ordered.content.richBlock->start == 3);
        const auto& item = *ordered.children.front();
        TEST_ASSERT_EQ(item.children.front()->content.text, "3.");
        TEST_ASSERT_EQ(item.children.back()->content.richBlock->tag, "ul");
        TEST_ASSERT_EQ(item.children.back()->children.front()->children.back()->content.text, "nested");
        const auto& table = *document->children[1];
        TEST_ASSERT(table.kind == gran::ui::ElementKind::GRID && table.children.size() == 4);
        TEST_ASSERT_EQ(table.children[0]->content.richBlock->tag, "th");
        TEST_ASSERT_EQ(table.children[3]->children.front()->content.text, "Cell 2");
        const auto& code = *document->children[2];
        TEST_ASSERT(code.kind == gran::ui::ElementKind::TEXT_AREA);
        TEST_ASSERT_EQ(code.content.text, "  {field} **literal**\nnext\n");
    }

    void testRichMarkdownImportImages()
    {
        constexpr const char* url = "https://example.invalid/image.png";
        const gran::markup::RichImportOptions options{"assets", "requestImportedImage"};
        const auto document = gran::markup::importRichTextMarkdown(
            "![a\\]b](local.png)\n\n![Remote](https://example.invalid/image.png)", options);
        TEST_ASSERT(document->children.size() == 2);
        const auto& local = *document->children[0];
        const auto& remote = *document->children[1];
        TEST_ASSERT(local.kind == gran::ui::ElementKind::IMAGE && local.content.source.find("assets") == 0);
        TEST_ASSERT_EQ(local.content.richBlock->source, "local.png");
        TEST_ASSERT_EQ(local.content.richBlock->alt, "a]b");
        TEST_ASSERT(remote.kind == gran::ui::ElementKind::BUTTON && remote.content.source.empty());
        TEST_ASSERT_EQ(remote.content.richBlock->source, url);
        TEST_ASSERT_EQ(remote.content.onClick, options.requestImageAction);
    }

    void testMarkdownComparison()
    {
        auto doc = gran::markup::importRichTextMarkdown("< b > c");
        TEST_ASSERT(doc->children.size() == 1);
        TEST_ASSERT_EQ(doc->children.front()->content.text, "< b > c");
    }
}

namespace suites
{
    void registerRichMarkdownImportTests(test::TestRunner& runner)
    {
        runner.add("rich markdown import: native and HTML round trips", testRichMarkdownImportEditing);
        runner.add("rich markdown import: nested lists, table and code", testRichMarkdownImportBlocks);
        runner.add("rich markdown import: local and remote images", testRichMarkdownImportImages);
        runner.add("rich markdown import: literal comparison", testMarkdownComparison);
    }
}
