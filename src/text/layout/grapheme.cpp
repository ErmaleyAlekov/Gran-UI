#include "gran/text/grapheme.hpp"
#include "gran/utils/utf8.hpp"

#include <algorithm>
#include <cstdint>
#include <iterator>

namespace gran::text
{
    namespace
    {
        enum class Gcb : std::uint8_t
        {
            OTHER, CR, LF, CONTROL, EXTEND, ZWJ, REGIONAL_INDICATOR, PREPEND,
            SPACING_MARK, L, V, T, LV, LVT
        };

        enum class Indic : std::uint8_t { NONE, CONSONANT, EXTEND, LINKER };

        struct Properties
        {
            Gcb boundary = Gcb::OTHER;
            Indic indic = Indic::NONE;
            bool pictographic = false;
        };

        // Верхние биты первого слова хранят три свойства, нижние 21 — начало диапазона.
        // The first word holds three properties in its high bits and the range start in its low 21 bits.
        struct Range { std::uint32_t startAndBits; char32_t last; };
        constexpr std::uint32_t codePointMask = 0x1FFFFFu;

#include "grapheme_data.inc"

        // Хвосты контекста, используемые правилами Indic, emoji ZWJ и региональных индикаторов.
        // The context tails used by the Indic, emoji ZWJ, and regional indicator rules.
        struct Context
        {
            Gcb previous = Gcb::OTHER;
            Indic indic = Indic::NONE;
            bool pictographicPrefix = false;
            bool pictographicBeforeZwj = false;
            bool oddRegionalIndicators = false;
        };

        // Типы LV и LVT вычисляются для готовых слогов Хангыль.
        // LV and LVT are derived for precomposed Hangul syllables.
        Properties lookup(char32_t codePoint) noexcept
        {
            if (codePoint >= 0xAC00 && codePoint <= 0xD7A3)
            {
                if ((codePoint - 0xAC00) % 28 == 0) return {Gcb::LV};
                return {Gcb::LVT};
            }
            const auto* range = std::lower_bound(std::begin(graphemeRanges), std::end(graphemeRanges), codePoint,
                [](const Range& entry, char32_t symbol) { return entry.last < symbol; });
            if (range == std::end(graphemeRanges) || codePoint < (range->startAndBits & codePointMask)) return {};
            const auto bits = range->startAndBits >> 21;
            return {static_cast<Gcb>(bits & 15), static_cast<Indic>((bits >> 4) & 3), (bits & 64) != 0};
        }

        // Правила GB3–GB999 применяются в порядке UAX #29.
        // Rules GB3–GB999 are applied in UAX #29 order.
        bool breakBefore(const Context& context, Properties next) noexcept
        {
            const auto left = context.previous;
            const auto right = next.boundary;
            if (left == Gcb::CR && right == Gcb::LF) return false;
            if ((left >= Gcb::CR && left <= Gcb::CONTROL) || (right >= Gcb::CR && right <= Gcb::CONTROL)) return true;
            if (left == Gcb::L && (right == Gcb::L || right == Gcb::V || right == Gcb::LV || right == Gcb::LVT))
                return false;
            if ((left == Gcb::LV || left == Gcb::V) && (right == Gcb::V || right == Gcb::T)) return false;
            if ((left == Gcb::LVT || left == Gcb::T) && right == Gcb::T) return false;
            if (right == Gcb::EXTEND || right == Gcb::ZWJ || right == Gcb::SPACING_MARK || left == Gcb::PREPEND)
                return false;
            if (context.indic == Indic::LINKER && next.indic == Indic::CONSONANT) return false;
            if (context.pictographicBeforeZwj && next.pictographic) return false;
            return !(context.oddRegionalIndicators && right == Gcb::REGIONAL_INDICATOR);
        }

        // Сохраняем нужный контекст за один проход, без поиска назад по строке.
        // Keep the required context in one pass, without rescanning the string backwards.
        void advance(Context& context, Properties next) noexcept
        {
            context.previous = next.boundary;
            context.oddRegionalIndicators = next.boundary == Gcb::REGIONAL_INDICATOR && !context.oddRegionalIndicators;
            context.pictographicBeforeZwj = next.boundary == Gcb::ZWJ && context.pictographicPrefix;
            context.pictographicPrefix = next.pictographic || (next.boundary == Gcb::EXTEND && context.pictographicPrefix);
            if (next.indic == Indic::CONSONANT || next.indic == Indic::NONE)
                context.indic = next.indic;
            else if (next.indic == Indic::LINKER && context.indic != Indic::NONE)
                context.indic = Indic::LINKER;
        }
    }

    std::size_t nextGrapheme(std::string_view text, std::size_t position) noexcept
    {
        Context context;
        if (position >= text.size()) return text.size();
        advance(context, lookup(decodeUtf8(text, position)));
        while (position < text.size())
        {
            const auto start = position;
            const auto next = lookup(decodeUtf8(text, position));
            if (breakBefore(context, next)) return start;
            advance(context, next);
        }
        return text.size();
    }

    std::size_t previousGrapheme(std::string_view text, std::size_t position) noexcept
    {
        position = std::min(position, text.size());
        if (!position) return 0;
        std::size_t start = position - 1;
        while (start > 0)
        {
            // Начинаем повтор автомата с доказанной границы двух соседних скаляров.
            // Replay the state machine from a proven break between adjacent scalars.
            while (start && (static_cast<unsigned char>(text[start]) & 0xc0) == 0x80) --start;
            if (!start) break;
            std::size_t left = start - 1;
            while (left && (static_cast<unsigned char>(text[left]) & 0xc0) == 0x80) --left;
            auto offset = left;
            const auto preceding = lookup(decodeUtf8(text, offset));
            if (offset == start)
            {
                const auto right = lookup(decodeUtf8(text, offset));
                Context context;
                advance(context, preceding);
                // GB9c и GB11 зависят от префикса, GB12/13 — от чётности RI.
                // GB9c and GB11 depend on a prefix, GB12/13 on RI parity.
                const bool needsPrefix = (right.indic == Indic::CONSONANT &&
                    (preceding.indic == Indic::EXTEND || preceding.indic == Indic::LINKER))
                    || (right.pictographic && preceding.boundary == Gcb::ZWJ);
                if (!needsPrefix && breakBefore(context, right)) break;
            }
            start = left;
        }
        for (;;)
        {
            const auto next = nextGrapheme(text, start);
            if (next >= position) return start;
            start = next;
        }
    }

    std::vector<std::size_t> graphemeBoundaries(std::string_view text)
    {
        std::vector<std::size_t> boundaries{0};
        for (std::size_t position = 0; position < text.size();)
        {
            position = nextGrapheme(text, position);
            boundaries.push_back(position);
        }
        return boundaries;
    }
}
