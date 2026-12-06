#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace gran::ui
{
    struct Node;
    // Номера логических строк с нуля, обе границы включены / Inclusive zero-based logical line numbers.
    struct CodeFold { std::size_t firstLine, lastLine; };
    bool setCodeFolds(Node& node, std::uint64_t version, std::vector<CodeFold> ranges);
    void useAutomaticCodeFolds(Node& node);
    bool toggleCodeFold(Node& node, std::size_t line);
    void revealCodeOffset(Node& node, std::size_t offset);
    void revealCodeRange(Node& node, std::size_t first, std::size_t end);
}
