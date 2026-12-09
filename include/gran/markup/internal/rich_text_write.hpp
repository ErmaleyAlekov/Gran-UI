#ifndef GRAN_MARKUP_INTERNAL_RICH_TEXT_WRITE_HPP
#define GRAN_MARKUP_INTERNAL_RICH_TEXT_WRITE_HPP

#include "gran/ui/node.hpp"

namespace gran::markup::internal
{
    std::string runCss(const style::ComputedStyle& style, const style::ComputedStyle& base);
    std::string htmlEscape(std::string_view text);
    std::string richBlockHtml(const ui::Node& node, const std::string& destination);
    std::string richBlockMarkdown(const ui::Node& node, const std::string& destination);
}

#endif
