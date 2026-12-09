#ifndef GRAN_UI_RICH_FORMAT_HPP
#define GRAN_UI_RICH_FORMAT_HPP

#include "gran/ui/node.hpp"

#include <utility>

namespace gran::ui
{
    struct InlineFont
    {
        int weight = -1;
        int italic = -1;
    };

    struct RichFormat
    {
        std::vector<std::pair<std::size_t, InlineFont>> changes;
        std::size_t typingAt = std::string::npos;
        InlineFont typing;
    };

    struct StyledRun
    {
        const Node* span;
        std::size_t begin;
        std::size_t end;
        int weight;
        int italic;
    };

    std::vector<StyledRun> styledRuns(const Node& editor);
    bool fitsRichLayout(const std::vector<std::size_t>& lengths, const RichFormat* format);
    std::shared_ptr<const RichFormat> replaceRichFormat(const Node& editor, std::size_t from,
        std::size_t to, std::size_t inserted);
    std::shared_ptr<const RichFormat> toggleRichFormat(const Node& editor, bool bold);
}

#endif
