#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

namespace gran::ui
{
    struct Node;
    enum class SearchPart { NONE, QUERY, PREVIOUS, NEXT, CLOSE, REPLACEMENT, REPLACE, ALL, STATUS };
    struct CodeMatch
    {
        std::size_t begin = 0, end = 0;
        std::uint64_t version = 0;
    };
    void ensureSearchFields(Node& editor);
    Node* searchField(const Node& editor, SearchPart part) noexcept;
    void showSearchFields(Node& editor, bool visible, bool replace);
    float searchHeight(const Node& editor, float available) noexcept;
}
