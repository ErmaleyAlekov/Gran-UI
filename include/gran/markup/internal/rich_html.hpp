#ifndef GRAN_MARKUP_INTERNAL_RICH_HTML_HPP
#define GRAN_MARKUP_INTERNAL_RICH_HTML_HPP

#include "gran/ui/node.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/ui/rich_block.hpp"
#include <map>
#include <string_view>

namespace gran::markup::internal
{
    struct HtmlNode
    {
        std::string tag;
        std::string text;
        std::map<std::string, std::string> attributes;
        std::vector<HtmlNode> children;
    };

    HtmlNode parseRichHtml(std::string_view source);
    std::string decodeHtml(std::string_view text);
    std::string htmlLower(std::string_view text);
    std::string_view htmlTrim(std::string_view text);
    void readHtmlTag(std::string_view token, HtmlNode& element);
    enum class HtmlWhitespace { Collapse, Preserve, PreLine };
    void applyHtmlStyle(const HtmlNode& element, style::PropertySet& font, HtmlWhitespace& whitespace);
    std::unique_ptr<ui::Node> richNode(ui::ElementKind kind, const std::string& tag);
    std::unique_ptr<ui::Node> richImage(const HtmlNode& element, const RichImportOptions& options);
    void finishRichBlocks(ui::Node& node);
    int htmlInteger(const HtmlNode& element, const char* name, int fallback, int maximum);
}

#endif
