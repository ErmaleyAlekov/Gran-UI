#include "framework/test_framework.hpp"
#include "support/font_samples.hpp"
#include "support/generated_inputs.hpp"
#include "support/input_file.hpp"
#include "support/jpeg_samples.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/image/image.hpp"
#include "gran/text/font_face.hpp"
#include "gran/utils/mapped_file.hpp"
#include "gran/utils/png_writer.hpp"
#include <cmath>

namespace
{
    // После начала скана разрешён неполный JPEG с заполнением пропущенных блоков.
    // Once a scan starts, a partial JPEG may be decoded with missing blocks filled in.
    void checkPartialJpeg(const std::uint8_t* data, std::size_t size, std::size_t length)
    {
        const std::vector<std::uint8_t> prefix(data, data + length);
        const auto full = gran::image::decodeJpeg(data, size, "reference.jpg");
        try
        {
            const auto image = gran::image::decodeJpeg(prefix.data(), prefix.size(), "short.jpg");
            TEST_ASSERT(image.width == full.width && image.height == full.height);
            TEST_ASSERT(image.pixels.size() == full.pixels.size());
        }
        catch (const gran::GranException& error)
        {
            TEST_ASSERT(error.getCode() == gran::ErrorCode::IMAGE);
        }
    }

    // Отдельные буферы позволяют ASan заметить чтение за концом префикса.
    // Separate buffers let ASan detect reads beyond each prefix.
    void truncatedMedia()
    {
        auto rng = support::inputGenerator();
        const std::uint8_t pixel[] = {30, 60, 90, 255};
        const auto png = gran::encodePng(pixel, sizeof(pixel), 1, 1);
        const auto font = font_samples::buildFont(std::vector<font_samples::Bytes>(3, font_samples::squareGlyph()));
        support::InputFile input("truncated.ttf");
        const auto path = input.path.u8string();
        TEST_ASSERT(png.size() > 13 && font.size() > 64);
        TEST_ASSERT(jpeg_samples::PROGRESSIVE_420_SIZE > 128 && jpeg_samples::BASELINE_420_SIZE > 128);
        for (unsigned round = 0; round < support::inputRounds(); ++round)
        {
            const auto* jpeg = (round % 2 != 0) ? jpeg_samples::PROGRESSIVE_420 : jpeg_samples::BASELINE_420;
            const std::vector<std::uint8_t> p(png.begin(), png.begin() + 1 + rng() % (png.size() - 13));
            const std::vector<std::uint8_t> j(jpeg, jpeg + 1 + rng() % 128);
            TEST_ASSERT_THROWS(gran::image::decodePng(p.data(), p.size(), "short.png"), gran::GranException);
            TEST_ASSERT_THROWS(gran::image::decodeJpeg(j.data(), j.size(), "short.jpg"), gran::GranException);
            input.write(font.data(), 1 + rng() % 64);
            auto mapped = gran::MappedFile::open(path);
            TEST_ASSERT_THROWS(gran::text::FontFace::load(std::move(mapped), 0, path), gran::GranException);
        }
    }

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
            TEST_ASSERT(size > 2);
            checkPartialJpeg(data, size, 1 + rng() % (size - 2));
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
        runner.add("generated media: truncated PNG, JPEG and TrueType", truncatedMedia);
    }
}
