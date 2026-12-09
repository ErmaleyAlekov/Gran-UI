#ifndef GRAN_TEXT_GRAPHEME_HPP
#define GRAN_TEXT_GRAPHEME_HPP

#include <cstddef>
#include <string_view>
#include <vector>

namespace gran::text
{
    // Байтовые границы расширенных графем Unicode 17, включая 0 и конец строки.
    // Испорченные байты разбираются через decodeUtf8. Пустая строка даёт одну границу 0.
    // Unicode 17 extended grapheme boundaries as byte offsets, including 0 and the end.
    // Invalid bytes are read through decodeUtf8. An empty string has a single boundary at 0.
    std::vector<std::size_t> graphemeBoundaries(std::string_view text);

    // Предыдущая граница относительно любого байта; для начала строки возвращается 0.
    // Previous boundary relative to any byte offset; returns 0 at the start of the string.
    std::size_t previousGrapheme(std::string_view text, std::size_t position) noexcept;

    // Следующая байтовая граница от начала известной графемы без выделения памяти.
    // The next byte boundary from a known grapheme start, without allocating memory.
    std::size_t nextGrapheme(std::string_view text, std::size_t boundary) noexcept;
}

#endif
