#include "framework/test_framework.hpp"
#include "support/generated_inputs.hpp"
#include "support/input_file.hpp"
#include "support/layout_helpers.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/data/json_reader.hpp"
#include "gran/vector/shape.hpp"
#include <numeric>
#include <sstream>

namespace
{
    void incompleteDocuments()
    {
        auto rng = support::inputGenerator();
        support::InputFile input("incomplete.svg");
        const std::string svg = R"(<svg viewBox="0 0 8 8"><path d="M0 0 L8 0 L0 8 Z"/></svg>)";
        const std::string xml = "<Window><Stack><Text>abc</Text></Stack></Window>";
        const std::string json = R"({"values":[1,-23,456]})";
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            const auto prefix = xml.substr(0, 1 + rng() % (xml.size() - 1));
            TEST_ASSERT_THROWS(support::layoutMarkup(prefix.c_str(), 400, 300), gran::MarkupException);
            const auto style = "<Window><Resources><Style name=\"s\" padding=\"" + std::to_string(rng() % 20)
                + "bad\"/></Resources><Stack style=\"s\"/></Window>";
            TEST_ASSERT_THROWS(support::layoutMarkup(style.c_str(), 400, 300), gran::MarkupException);
            input.write(svg.data(), 1 + rng() % (svg.size() - 1));
            TEST_ASSERT_THROWS(gran::vector::loadSvgFile(input.path.u8string()), gran::GranException);
            std::istringstream stream(json.substr(0, 1 + rng() % (json.size() - 1)));
            gran::data::JsonReader reader(stream, "incomplete.json");
            TEST_ASSERT_THROWS(while (reader.next() != gran::data::JsonToken::END) {}, gran::DataException);
        }
    }

    void generatedMarkupStyle()
    {
        auto rng = support::inputGenerator();
        for (unsigned i = 0; i < support::inputRounds(); ++i)
        {
            const auto padding = rng() % 15;
            const auto count = 1 + rng() % 8;
            std::string xml = "<Window><Resources><Style name=\"s\" padding=\"" + std::to_string(padding)
                + "\"/></Resources><Stack id=\"stack\" style=\"s\">";
            for (unsigned n = 0; n < count; ++n) xml += "<Text>item " + std::to_string(n) + "</Text>";
            auto doc = support::layoutMarkup((xml + "</Stack></Window>").c_str(), 400, 300);
            const auto& stack = support::nodeById(doc, "stack");
            TEST_ASSERT_NEAR(stack.computed.padding.top, static_cast<float>(padding));
            TEST_ASSERT(stack.children.size() == count);
            TEST_ASSERT_EQ(stack.children.back()->content.text, "item " + std::to_string(count - 1));
        }
    }

    void generatedJson()
    {
        auto rng = support::inputGenerator();
        using Token = gran::data::JsonToken;
        for (unsigned i = 0; i < support::inputRounds(); ++i)
        {
            std::vector<std::string> numbers;
            std::string json = "{\"values\":[";
            const auto count = rng() % 16;
            for (unsigned n = 0; n < count; ++n)
            {
                numbers.push_back(std::to_string(static_cast<int>(rng() % 10001) - 5000));
                json += (n ? "," : "") + numbers.back();
            }
            std::istringstream input(json + "]}");
            gran::data::JsonReader reader(input, "generated.json");
            TEST_ASSERT(reader.next() == Token::BEGIN_OBJECT);
            TEST_ASSERT(reader.next() == Token::NAME && reader.value() == "values");
            TEST_ASSERT(reader.next() == Token::BEGIN_ARRAY);
            for (const auto& expected : numbers) TEST_ASSERT(reader.next() == Token::NUMBER && reader.value() == expected);
            TEST_ASSERT(reader.next() == Token::END_ARRAY);
            TEST_ASSERT(reader.next() == Token::END_OBJECT);
            TEST_ASSERT(reader.next() == Token::END);
        }
    }

    void generatedSvg()
    {
        auto rng = support::inputGenerator();
        support::InputFile input("triangle.svg");
        for (unsigned i = 0; i < support::inputRounds(); ++i)
        {
            const auto size = 2 + rng() % 31;
            const auto side = std::to_string(size);
            const auto svg = "<svg viewBox=\"0 0 " + side + " " + side + "\"><path d=\"M0 0 L" + side
                + " 0 L0 " + side + " Z\"/></svg>";
            input.write(svg.data(), svg.size());
            auto shape = gran::vector::loadSvgFile(input.path.u8string());
            TEST_ASSERT(shape && shape->paths.size() == 1);
            const auto extent = static_cast<float>(size);
            TEST_ASSERT_NEAR(shape->viewBox.width, extent);
            gran::text::GlyphBitmap bitmap;
            TEST_ASSERT(gran::vector::rasterizeShape(*shape, extent, extent, bitmap));
            const auto coverage = std::accumulate(bitmap.coverage.begin(), bitmap.coverage.end(), 0u);
            const auto fullSquare = size * size * 255u;
            TEST_ASSERT(coverage > fullSquare / 4 && coverage < 3 * fullSquare / 4);
        }
    }
}

namespace suites
{
    void registerGeneratedDocumentTests(test::TestRunner& runner)
    {
        runner.add("generated documents: markup and styles", generatedMarkupStyle);
        runner.add("generated documents: JSON array round trip", generatedJson);
        runner.add("generated documents: SVG triangle", generatedSvg);
        runner.add("generated documents: incomplete XML, SVG, JSON and invalid style", incompleteDocuments);
    }
}
