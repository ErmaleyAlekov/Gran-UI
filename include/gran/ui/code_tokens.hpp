#pragma once

#include "gran/utils/color.hpp"

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

namespace gran::ui
{
    // Полуинтервал в байтах UTF-8 исходного текста / Half-open range of source text in UTF-8 bytes.
    struct CodeToken
    {
        std::size_t begin, end;
        Color color;
    };
    struct Node;
    struct CodeSnapshot { std::string text; std::uint64_t version; };

    // На UI-потоке: копия для фонового анализа, затем условная публикация результата.
    // On the UI thread: copy for background analysis, then conditionally publish its result.
    CodeSnapshot codeSnapshot(const Node& node);
    bool setCodeTokens(Node& node, std::uint64_t version, std::vector<CodeToken> tokens);
}
