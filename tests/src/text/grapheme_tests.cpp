#include "framework/test_framework.hpp"
#include "suites/test_suites.hpp"
#include "gran/input/internal/text_cursor.hpp"
#include "gran/text/grapheme.hpp"
#include "gran/utils/utf8.hpp"

#include <cstdint>
#include <iterator>
#include <string>

namespace
{
#include "grapheme_break_test.inc"

    // Воспроизводим каждый официальный случай через байтовые границы UTF-8.
    // Replay each official case in terms of UTF-8 byte boundaries.
    void testUnicodeGraphemeBreaks()
    {
        constexpr std::uint32_t boundaryFlag = 1u << 21;
        std::size_t cases = 0;
        for (std::size_t offset = 0; offset < std::size(graphemeBreakCases); ++cases)
        {
            const auto count = graphemeBreakCases[offset++];
            TEST_ASSERT(count <= std::size(graphemeBreakCases) - offset);
            std::string input;
            std::vector<std::size_t> expected;
            for (std::size_t index = 0; index < count; ++index)
            {
                const auto point = graphemeBreakCases[offset++];
                if ((point & boundaryFlag) != 0) expected.push_back(input.size());
                gran::appendUtf8(input, static_cast<char32_t>(point & (boundaryFlag - 1)));
            }
            expected.push_back(input.size());
            for (std::size_t i = 1; i < expected.size(); ++i)
                for (std::size_t byte = expected[i - 1] + 1; byte <= expected[i]; ++byte)
                    TEST_ASSERT(gran::text::previousGrapheme(input, byte) == expected[i - 1]);
            if (gran::text::graphemeBoundaries(input) != expected)
                throw test::TestFailure("GraphemeBreakTest case " + std::to_string(cases + 1));
        }
        TEST_ASSERT(cases == 766);
    }

    // Ошибка UTF-8 потребляет один байт; границы всё ещё относятся к исходной строке.
    // A UTF-8 error consumes one byte; boundaries still refer to the original string.
    void testInvalidUtf8GraphemeBreaks()
    {
        const std::string_view input = "a\x80\xCC\x81\xC0\xAF" "b";
        const std::vector<std::size_t> expected{0, 1, 4, 5, 6, 7};
        const std::vector<std::size_t> empty{0};
        TEST_ASSERT(gran::text::graphemeBoundaries({}) == empty);
        TEST_ASSERT(gran::text::graphemeBoundaries(input) == expected);
        TEST_ASSERT(gran::text::nextGrapheme(input, 1) == 4);
        TEST_ASSERT(gran::text::nextGrapheme(input, input.size()) == input.size());
    }

    void testGraphemeWordNavigation()
    {
        using namespace gran::input::internal;
        std::size_t from = 0;
        std::size_t to = 0;
        wordBounds(u8"e\u0301!", 1, from, to);
        TEST_ASSERT(from == 0 && to == 3);
        std::string word;
        for (unsigned index = 0; index < 4096; ++index) word += u8"\u044F";
        const auto wordEnd = word.size();
        for (unsigned index = 0; index < 4096; ++index) word += u8"\u00A0";
        TEST_ASSERT(wordStartBefore(word, word.size()) == 0);
        TEST_ASSERT(wordEndAfter(word, 0) == wordEnd);
        TEST_ASSERT(wordNextStart(word, 0) == word.size());
        TEST_ASSERT(paragraphStart("a\r\nb", 3, true) == 0);
        TEST_ASSERT(paragraphEnd("a\r\nb", 1, true) == 4);
    }
}

namespace suites
{
    void registerGraphemeTests(test::TestRunner& runner)
    {
        runner.add("text: Unicode 17 extended grapheme boundaries", testUnicodeGraphemeBreaks);
        runner.add("text: grapheme boundaries with invalid UTF-8", testInvalidUtf8GraphemeBreaks);
        runner.add("text: word and paragraph moves respect grapheme boundaries", testGraphemeWordNavigation);
    }
}
