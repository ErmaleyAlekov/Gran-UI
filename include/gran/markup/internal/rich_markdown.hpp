#ifndef GRAN_MARKUP_INTERNAL_RICH_MARKDOWN_HPP
#define GRAN_MARKUP_INTERNAL_RICH_MARKDOWN_HPP

#include <string>
#include <string_view>
#include <vector>

namespace gran::markup::internal
{
    std::string markdownInline(std::string_view line);
    std::vector<std::string_view> markdownCells(std::string_view line);
    bool markdownSeparator(std::string_view line);
    std::string markdownTableRow(std::string_view line, bool heading);
}

#endif
