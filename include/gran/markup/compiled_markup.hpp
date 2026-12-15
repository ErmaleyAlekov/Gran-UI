#ifndef GRAN_MARKUP_COMPILED_MARKUP_HPP
#define GRAN_MARKUP_COMPILED_MARKUP_HPP

#include <cstdint>
#include <string>
#include <vector>

namespace gran::markup
{
    // Расширение .granc в любом регистре / The .granc extension in any case
    bool isCompiledMarkupPath(const std::string& path);
    // Проверяет окно и возвращает файл .granc для поставки рядом с его зависимостями.
    // Validate a window and return its .granc artifact for deployment alongside its dependencies.
    std::vector<std::uint8_t> compileMarkupFile(const std::string& path);
}

#endif
