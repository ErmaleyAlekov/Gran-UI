#ifndef GRAN_MARKUP_INTERNAL_COMPILED_DOM_HPP
#define GRAN_MARKUP_INTERNAL_COMPILED_DOM_HPP

#include "gran/markup/compiled_markup.hpp"
#include "beresta.hpp"

namespace gran::markup::internal
{
    constexpr unsigned char COMPILED_MAGIC[] = {'G','R','A','N','C','\r','\n',0x1a};
    constexpr std::uint32_t COMPILED_VERSION = 1;
    constexpr std::size_t COMPILED_HEADER = 24;
    constexpr std::size_t MAX_COMPILED_BYTES = 64 * 1024 * 1024;
    constexpr unsigned MAX_COMPILED_DEPTH = 256;
    constexpr unsigned MAX_COMPILED_NODES = 1000000;
    enum class Record : std::uint8_t { ELEMENT, TEXT, CDATA, COMMENT, INSTRUCTION, DOCTYPE };

    // Формат фиксирует порядок байтов и типы записей независимо от ABI библиотеки.
    // The format fixes byte order and record tags independently of the library ABI.
    std::vector<std::uint8_t> encodeDocument(const beresta::Document& doc);
    beresta::Document decodeDocument(const std::vector<std::uint8_t>& bytes);
    beresta::Document readCompiledFile(const std::string& path);
    std::uint32_t compiledSchemaId();
    [[noreturn]] void invalidCompiled();
}
#endif
