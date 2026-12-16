#include "framework/test_framework.hpp"
#include "support/generated_inputs.hpp"
#include "support/input_file.hpp"
#include "gran/markup/compiled_markup.hpp"
#include "gran/markup/markup_loader.hpp"
#include "gran/markup/theme.hpp"
#include "gran/ui/style_pass.hpp"
#include "beresta.hpp"

namespace
{
    // Геометрия дерева, типы элементов, значения и положение текста меняются с seed.
    // Vary the tree shape, element types, values and text positions with the seed.
    std::string windowXml(std::mt19937& rng, unsigned padding)
    {
        std::string xml = rng() % 2 ? "<?xml version=\"1.0\"?>\n" : "";
        xml += "<Window xmlns:meta=\"urn:gran:test\"><Resources><Style name=\"s\" padding=\"";
        xml += std::to_string(padding) + "\"/></Resources>\n";
        const unsigned depth = 1 + rng() % 5;
        for (unsigned i = 0; i < depth; ++i) xml += "<Stack>\n";
        const unsigned count = 1 + rng() % 12;
        for (unsigned i = 0; i < count; ++i)
        {
            const auto id = "item" + std::to_string(i);
            const auto value = std::to_string(rng() % 10000);
            if (rng() % 2)
                xml.append("<Text id=\"").append(id).append("\" style=\"s\">до &amp; <Span><![CDATA[<")
                    .append(value).append(">]]></Span> после</Text>\n");
            else
                xml.append("<!-- button --><Button style=\"s\" id=\"").append(id)
                    .append("\" text=\"OK &amp; ").append(value).append("\"/>\n");
        }
        for (unsigned i = 0; i < depth; ++i) xml += "</Stack>";
        return xml + "</Window>";
    }

    void compareNodes(const gran::ui::Node& xml, const gran::ui::Node& compiled, float padding)
    {
        TEST_ASSERT(xml.kind == compiled.kind && xml.id == compiled.id);
        TEST_ASSERT_EQ(xml.content.text, compiled.content.text);
        if (!xml.id.empty())
            for (const auto* node : {&xml, &compiled})
            {
                const auto& p = node->computed.padding;
                TEST_ASSERT(p.left == padding && p.right == padding && p.top == padding && p.bottom == padding);
            }
        TEST_ASSERT((xml.domElement == nullptr) == (compiled.domElement == nullptr));
        if (xml.domElement)
        {
            const auto& expected = xml.domElement->getSourceLocation();
            const auto& actual = compiled.domElement->getSourceLocation();
            TEST_ASSERT(expected.line == actual.line && expected.column == actual.column);
        }
        TEST_ASSERT(xml.children.size() == compiled.children.size());
        for (std::size_t i = 0; i < xml.children.size(); ++i)
            compareNodes(*xml.children[i], *compiled.children[i], padding);
    }

    // Вычисляем стили после загрузки любым из двух путей.
    // Resolve styles after loading through either path.
    gran::markup::UiDocument loadStyledWindow(const std::string& path)
    {
        auto document = gran::markup::loadMarkupFile(path, {});
        const auto& theme = gran::markup::defaultTheme();
        if (document.root)
            gran::ui::resolveStyles(*document.root, gran::markup::windowStyle(theme, document.window), theme.kinds);
        return document;
    }

    void generatedCompiledWindows()
    {
        auto rng = support::inputGenerator();
        support::InputFile source("window.xml"), artifact("window.granc");
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            try
            {
                const unsigned padding = 1 + rng() % 15;
                const auto xml = windowXml(rng, padding);
                source.write(xml.data(), xml.size());
                const auto bytes = gran::markup::compileMarkupFile(source.path.u8string());
                artifact.write(bytes.data(), bytes.size());
                const auto expected = loadStyledWindow(source.path.u8string());
                const auto actual = loadStyledWindow(artifact.path.u8string());
                TEST_ASSERT(expected.dom->isEqualNode(*actual.dom));
                TEST_ASSERT(expected.root && actual.root);
                compareNodes(*expected.root, *actual.root, static_cast<float>(padding));
            }
            catch (const std::exception& error)
            {
                throw std::runtime_error("GRAN_TEST_SEED=" + std::to_string(support::inputSeed())
                    + ", round=" + std::to_string(round) + ": " + error.what());
            }
        }
    }
}

namespace suites
{
    void registerGeneratedCompiledTests(test::TestRunner& runner)
    {
        runner.add("generated documents: XML and compiled window equivalence", generatedCompiledWindows);
    }
}
