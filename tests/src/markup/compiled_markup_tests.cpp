#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/app/application.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/markup/compiled_markup.hpp"
#include "gran/markup/live_document.hpp"
#include "gran/res/resources.hpp"
#include "beresta.hpp"

#include <chrono>
#include <filesystem>
#include <fstream>

namespace
{
    const unsigned char SOURCE[] = u8R"(<?xml version="1.0" encoding="UTF-8"?>
<Window xmlns:meta="urn:gran:compile-fixture">
  <Resources><Style name="highlight" color="#1255aa"/></Resources>
  <Text id="example">До <Span style="highlight"><![CDATA[<&>]]></Span> после &amp; конец.</Text>
</Window>)";

    // Реестр хранит заимствованные байты; массивы теста живут до конца процесса.
    // The registry borrows bytes; the test buffers live until process exit.
    void mountBytes(const char* path, const unsigned char* data, std::size_t size)
    {
        const gran::res::Entry entry{path, data, size};
        gran::res::mount({"compiled-markup-test", &entry, 1});
    }

    const std::vector<std::uint8_t>& compiledBytes()
    {
        mountBytes("compile-fixture/plain.xml", SOURCE, sizeof(SOURCE) - 1);
        static const auto bytes = gran::markup::compileMarkupFile("res:/compile-fixture/plain.xml");
        return bytes;
    }

    // Сохраняются структура DOM, текстовые узлы, позиции, имена и ссылки на стили.
    // Preserve DOM structure, mixed content, source positions, namespace names, and style references.
    void testCompiledMarkupMatchesXml()
    {
        const auto& bytes = compiledBytes();
        mountBytes("compile-fixture/ready.granc", bytes.data(), bytes.size());
        const auto source = gran::markup::loadMarkupFile("res:/compile-fixture/plain.xml", {});
        const auto compiled = gran::markup::loadMarkupFile("res:/compile-fixture/ready.granc", {});
        TEST_ASSERT(source.root && compiled.root && source.dom->isEqualNode(*compiled.dom));
        TEST_ASSERT(source.root->content.text == compiled.root->content.text);
        TEST_ASSERT(compiled.styles.find("highlight") != nullptr && source.baseDirectory == compiled.baseDirectory);
        const auto* sourceElement = source.root->domElement;
        const auto* compiledElement = compiled.root->domElement;
        TEST_ASSERT(sourceElement && compiledElement);
        TEST_ASSERT(compiledElement->lookupNamespaceURI("meta") == "urn:gran:compile-fixture");
        TEST_ASSERT(compiledElement->getSourceLocation().line == sourceElement->getSourceLocation().line);
        TEST_ASSERT(compiledElement->getSourceLocation().column == sourceElement->getSourceLocation().column);
        TEST_ASSERT(compiledElement->getSourceLocation().line == 4);
        gran::Application app;
        app.loadFile("res:/compile-fixture/ready.granc");
        auto* text = app.find("example");
        TEST_ASSERT(text && text->content.text == source.root->content.text);
        app.setMarkupAttribute(*text, "lineHeight", "2");
        TEST_ASSERT(app.markupAttribute(*text, "lineHeight") == "2");
        TEST_ASSERT(app.saveMarkup().find("lineHeight=\"2\"") != std::string::npos);
    }

    // Отдельно повреждаем версию и контрольную сумму полезной нагрузки.
    // Corrupt the version and the payload checksum independently.
    void testCompiledMarkupRejectsBadHeaderAndPayload()
    {
        const auto& bytes = compiledBytes();
        TEST_ASSERT(bytes.size() > 24);
        static const auto obsolete = [&] {
            auto result = bytes;
            result[8] = 0;
            return result;
        }();
        static const auto corrupt = [&] {
            auto result = bytes;
            result.back() ^= 1;
            return result;
        }();
        mountBytes("compile-fixture/obsolete.granc", obsolete.data(), obsolete.size());
        mountBytes("compile-fixture/corrupt.granc", corrupt.data(), corrupt.size());
        TEST_ASSERT_THROWS(gran::markup::loadMarkupFile("res:/compile-fixture/obsolete.granc", {}), gran::GranException);
        TEST_ASSERT_THROWS(gran::markup::loadMarkupFile("res:/compile-fixture/corrupt.granc", {}), gran::GranException);
    }

    // Удаляем только созданные этим тестом файлы, даже если проверка завершилась исключением.
    // Remove only files created by this test, even after an assertion fails.
    struct ExportFiles
    {
        std::filesystem::path folder = std::filesystem::temp_directory_path() /
            ("gran-compiled-export-" + std::to_string(std::chrono::steady_clock::now().time_since_epoch().count()));
        std::filesystem::path compiled = folder / "window.GRANC";
        std::filesystem::path xml = folder / "window.xml";
        bool owned = std::filesystem::create_directory(folder);

        ~ExportFiles()
        {
            if (!owned) return;
            std::error_code error;
            std::filesystem::remove(compiled, error);
            std::filesystem::remove(xml, error);
            std::filesystem::remove(folder, error);
        }
    };

    // Запрещённый экспорт не должен менять ни байты, ни возможность повторной загрузки.
    // A rejected export must preserve both the bytes and the ability to load them again.
    void testCompiledMarkupSurvivesXmlExport()
    {
        ExportFiles files;
        TEST_ASSERT(files.owned);
        const auto& bytes = compiledBytes();
        std::ofstream output(files.compiled, std::ios::binary);
        output.write(reinterpret_cast<const char*>(bytes.data()), static_cast<std::streamsize>(bytes.size()));
        output.close();
        TEST_ASSERT(output.good());
        gran::Application edited;
        const auto compiledPath = files.compiled.u8string();
        edited.loadFile(compiledPath);
        auto* chosen = edited.find("example");
        TEST_ASSERT(chosen);
        edited.setMarkupAttribute(*chosen, "lineHeight", "2");
        TEST_ASSERT_THROWS(edited.saveMarkupFile(compiledPath), gran::GranException);
        std::vector<std::uint8_t> unchanged;
        TEST_ASSERT(gran::res::readFile(compiledPath, unchanged) && unchanged == bytes);
        gran::Application loaded;
        loaded.loadFile(compiledPath);
        TEST_ASSERT(loaded.find("example") && !loaded.markupAttribute(*loaded.find("example"), "lineHeight"));
        edited.saveMarkupFile(files.xml.u8string());
        loaded.loadFile(files.xml.u8string());
        TEST_ASSERT(loaded.find("example") && loaded.markupAttribute(*loaded.find("example"), "lineHeight") == "2");
    }
}

namespace suites
{
    void registerCompiledMarkupTests(test::TestRunner& runner)
    {
        runner.add("compiled markup: live DOM is equivalent to XML", testCompiledMarkupMatchesXml);
        runner.add("compiled markup: rejects obsolete version and corrupt payload", testCompiledMarkupRejectsBadHeaderAndPayload);
        runner.add("compiled markup: protects uppercase artifact during XML export", testCompiledMarkupSurvivesXmlExport);
    }
}
