#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/app_driver.hpp"
#include "gran/app/application.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/ui/rich_block.hpp"
#include "gran/ui/rich_format.hpp"

namespace
{
    constexpr const char* hostMarkup = R"(<Window width="420" height="300"><Stack id="host"/></Window>)";

    gran::AppOptions importOptions()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        return options;
    }

    void testRichImportEditing()
    {
        gran::Application app(importOptions());
        app.loadString(hostMarkup);
        gran::AppDriver driver(app);
        driver.start();
        auto detached = gran::markup::importRichTextHtml(R"(<html><head>hidden<title>header</title></head><body><p><unknown onClick="unsafe">{field}</unknown> <strong>bold</strong><script>ignored</script></p></body></html>)");
        const auto& document = app.append(*app.find("host"), std::move(detached));
        driver.settle();
        TEST_ASSERT(document.children.size() == 1);
        const auto& paragraph = *document.children.front();
        TEST_ASSERT(paragraph.kind == gran::ui::ElementKind::TEXT_AREA);
        TEST_ASSERT_EQ(paragraph.content.text, "{field} bold");
        const auto runs = gran::ui::styledRuns(paragraph);
        TEST_ASSERT(runs.size() == 2 && runs.back().weight == 700);
        TEST_ASSERT(runs.front().span->content.onClick.empty());
        TEST_ASSERT(runs.front().span->content.bindings.empty());

        driver.click(paragraph);
        driver.press(gran::platform::Key::END);
        driver.type("!");
        TEST_ASSERT_EQ(paragraph.content.text, "{field} bold!");
        const auto exported = gran::markup::richTextHtml(document);
        TEST_ASSERT(exported.find("{field}") != std::string::npos);
        TEST_ASSERT(exported.find("font-weight:700;\"> bold!</span>") != std::string::npos);
        TEST_ASSERT(exported.find("ignored") == std::string::npos && exported.find("header") == std::string::npos);
    }

    void testRichImportBlocks()
    {
        const auto document = gran::markup::importRichTextHtml(R"(<ol start="3"><li>outer<ul><li>nested</li></ul></li></ol><table><tr><th rowspan="2">a</th><td colspan="2">b</td></tr><tr><td>c</td></tr></table>)");
        TEST_ASSERT(document->children.size() == 2);
        const auto& list = *document->children[0];
        TEST_ASSERT(list.content.richBlock->tag == "ol" && list.content.richBlock->start == 3);
        const auto& item = *list.children.front();
        TEST_ASSERT_EQ(item.children.front()->content.text, "3.");
        TEST_ASSERT_EQ(item.children.back()->content.richBlock->tag, "ul");
        TEST_ASSERT_EQ(item.children.back()->children.front()->children.front()->content.text, u8"•");
        const auto& table = *document->children[1];
        TEST_ASSERT(table.kind == gran::ui::ElementKind::GRID && table.children.size() == 3);
        TEST_ASSERT(table.children[0]->content.richBlock->rowSpan == 2);
        TEST_ASSERT(table.children[1]->content.richBlock->columnSpan == 2);
        const auto& lastCell = *table.children[2];
        const auto* column = gran::style::findDeclaration(lastCell.declared.base, gran::style::PropertyId::GRID_COLUMN);
        TEST_ASSERT(column != nullptr && std::get<int>(*column) == 1);
        TEST_ASSERT(lastCell.content.richBlock->row == 1);
        const auto exported = gran::markup::richTextHtml(*document);
        TEST_ASSERT(exported.find("<ol start=\"3\">") != std::string::npos);
        TEST_ASSERT(exported.find("<th rowspan=\"2\">") != std::string::npos);
        TEST_ASSERT(exported.find("<td colspan=\"2\">") != std::string::npos);
    }

    void testRichImportImages()
    {
        constexpr const char* url = "https://example.invalid/image.png";
        const gran::markup::RichImportOptions options{"assets", "requestImportedImage"};
        const auto localDocument = gran::markup::importRichTextHtml(R"(<img src="local.png" alt="Local">)", options);
        const auto& local = *localDocument->children.front();
        TEST_ASSERT(local.kind == gran::ui::ElementKind::IMAGE);
        TEST_ASSERT_EQ(local.content.richBlock->source, "local.png");
        TEST_ASSERT(local.content.source.find("assets") == 0 && local.content.onClick.empty());

        gran::Application app(importOptions());
        app.loadString(hostMarkup);
        int requests = 0;
        app.onAction(options.requestImageAction, [&](gran::ui::Node& node)
        {
            TEST_ASSERT_EQ(node.content.richBlock->source, url);
            ++requests;
        });
        gran::AppDriver driver(app);
        driver.start();
        auto detached = gran::markup::importRichTextHtml(R"(<img src="https://example.invalid/image.png" alt="Remote">)", options);
        const auto& document = app.append(*app.find("host"), std::move(detached));
        driver.settle();
        const auto& remote = *document.children.front();
        TEST_ASSERT(remote.kind == gran::ui::ElementKind::BUTTON && remote.content.source.empty());
        TEST_ASSERT(requests == 0);
        driver.click(remote);
        TEST_ASSERT(requests == 1);
    }

    void testImportedWhitespaceDeclarations()
    {
        auto doc = gran::markup::importRichTextHtml(
            "<p style='--my-white-space: pre'>  a  b</p>"
            "<p style='--my-white-space: normal; WHITE-SPACE: pre-wrap'>  a  b</p>"
            "<p style='white-space: pre; white-space: normal'>  a  b</p>"
            "<p style='white-space: pre-line'> a  b \r\n <b> c</b></p>");
        TEST_ASSERT(doc->children.size() == 4);
        TEST_ASSERT_EQ(doc->children[3]->content.text, "a b\nc");
        TEST_ASSERT_EQ(doc->children[0]->content.text, "a b");
        TEST_ASSERT_EQ(doc->children[1]->content.text, "  a  b");
        TEST_ASSERT_EQ(doc->children[2]->content.text, "a b");
    }

    void testImportedTableLayout()
    {
        gran::Application app(importOptions());
        app.loadString(hostMarkup);
        gran::AppDriver driver(app);
        driver.start();
        auto source = "<p></p><p style='white-space: pre-wrap'>  a  b</p><table><tr><td>one<td>two<tr><td>three</tr><tr></tr></table>";
        auto& doc = app.append(*app.find("host"), gran::markup::importRichTextHtml(source));
        driver.settle();
        TEST_ASSERT(doc.children.size() == 3);
        TEST_ASSERT(gran::ui::hasSpans(*doc.children[0]));
        TEST_ASSERT_EQ(doc.children[1]->content.text, "  a  b");
        auto& table = *doc.children[2];
        TEST_ASSERT(table.children.size() == 3);
        TEST_ASSERT(table.children[2]->layout.frame.y > table.children[0]->layout.frame.y);
        TEST_ASSERT(gran::markup::richTextHtml(table).find("<tr></tr></table>") != std::string::npos);
    }
}

namespace suites
{
    void registerRichMarkdownImportTests(test::TestRunner& runner);

    void registerRichImportTests(test::TestRunner& runner)
    {
        runner.add("rich import: editable HTML and literal content", testRichImportEditing);
        runner.add("rich import: nested lists and table spans", testRichImportBlocks);
        runner.add("rich import: local and remote images", testRichImportImages);
        runner.add("rich import: white-space declarations", testImportedWhitespaceDeclarations);
        runner.add("rich import: implicit cells and visible table rows", testImportedTableLayout);
        registerRichMarkdownImportTests(runner);
    }
}
