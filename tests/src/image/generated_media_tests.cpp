#include "framework/test_framework.hpp"
#include "support/font_samples.hpp"
#include "support/generated_inputs.hpp"
#include "support/input_file.hpp"
#include "support/jpeg_samples.hpp"
#include "gran/image/image.hpp"
#include "gran/text/font_face.hpp"
#include "gran/utils/mapped_file.hpp"
#include "gran/utils/png_writer.hpp"
#include <cmath>

namespace
{
    void generatedPng()
    {
        auto rng = support::inputGenerator();
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            const auto w = 1u + rng() % 32, h = 1u + rng() % 32;
            std::vector<std::uint8_t> pixels(w * h * 4);
            for (auto& channel : pixels) channel = static_cast<std::uint8_t>(rng());
            const auto png = gran::encodePng(pixels.data(), pixels.size(), w, h);
            const auto decoded = gran::image::decodePng(png.data(), png.size(), "generated.png");
            for (std::size_t p = 0; p < pixels.size(); p += 4)
                for (unsigned channel = 0; channel < 3; ++channel)
                    pixels[p + channel] = static_cast<std::uint8_t>(std::lround(pixels[p + channel] * (pixels[p + 3] / 255.0)));
            TEST_ASSERT(decoded.width == w && decoded.height == h && decoded.pixels == pixels);
        }
    }

    void generatedJpeg()
    {
        auto rng = support::inputGenerator();
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            const bool progressive = rng() % 2;
            const auto* data = progressive ? jpeg_samples::PROGRESSIVE_420 : jpeg_samples::BASELINE_420;
            const auto size = progressive ? jpeg_samples::PROGRESSIVE_420_SIZE : jpeg_samples::BASELINE_420_SIZE;
            const auto reference = gran::image::decodeJpeg(data, size, "reference.jpg");
            const auto count = static_cast<std::uint8_t>(rng() % 64);
            std::vector<std::uint8_t> jpeg{0xff, 0xd8, 0xff, 0xfe, 0, static_cast<std::uint8_t>(count + 2)};
            for (unsigned i = 0; i < count; ++i) jpeg.push_back('A' + rng() % 26);
            jpeg.insert(jpeg.end(), data + 2, data + size);
            const auto decoded = gran::image::decodeJpeg(jpeg.data(), jpeg.size(), "generated.jpg");
            TEST_ASSERT(decoded.pixels == reference.pixels && decoded.width == reference.width && decoded.height == reference.height);
        }
    }

    void generatedFont()
    {
        auto rng = support::inputGenerator();
        support::InputFile input("glyphs.ttf");
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            const std::uint16_t count = static_cast<std::uint16_t>(3 + rng() % 12);
            std::vector<font_samples::Bytes> glyphs(count, font_samples::squareGlyph());
            auto bytes = font_samples::buildFont(glyphs);
            input.write(bytes.data(), bytes.size());
            const auto path = input.path.u8string();
            const auto face = gran::text::FontFace::load(gran::MappedFile::open(path), 0, path);
            gran::text::Outline outline;
            TEST_ASSERT(face->glyphCount() == count);
            TEST_ASSERT(face->outline(static_cast<std::uint16_t>(rng() % count), outline));
            TEST_ASSERT(outline.points.size() == 4 && outline.contourEnds.size() == 1);
        }
    }
}

namespace suites
{
    void registerGeneratedMediaTests(test::TestRunner& runner)
    {
        runner.add("generated media: PNG pixel round trip", generatedPng);
        runner.add("generated media: JPEG comment preserves pixels", generatedJpeg);
        runner.add("generated media: TrueType glyph directory", generatedFont);
    }
}
