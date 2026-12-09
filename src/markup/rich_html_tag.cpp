#include "gran/markup/internal/rich_html.hpp"

namespace gran::markup::internal
{
    static std::string_view attrValue(std::string_view& token)
    {
        if (token.empty() || token.front() != '=') return {};
        token = htmlTrim(token.substr(1));
        if (token.empty()) return {};
        const char quote = token.front();
        const bool quoted = quote == '\'' || quote == '"';
        if (quoted) token.remove_prefix(1);
        auto end = quoted ? token.find(quote) : token.find_first_of(" \t\n\r\f");
        auto value = token.substr(0, end);
        token = end == token.npos ? std::string_view{} : token.substr(end + (quoted ? 1 : 0));
        return value;
    }

    void readHtmlTag(std::string_view token, HtmlNode& element)
    {
        auto end = token.find_first_of(" \t\n\r\f/");
        element.tag = htmlLower(token.substr(0, end));
        token = end == token.npos ? std::string_view{} : htmlTrim(token.substr(end));
        while (!token.empty())
        {
            end = token.find_first_of(" \t\n\r\f=/");
            if (end == 0) { token = htmlTrim(token.substr(1)); continue; }
            auto name = htmlLower(token.substr(0, end));
            token = end == token.npos ? std::string_view{} : htmlTrim(token.substr(end));
            auto value = attrValue(token);
            if (name == "style" || name == "src" || name == "alt" || name == "start" || name == "colspan"
                || name == "rowspan" || name == "href")
                element.attributes.emplace(std::move(name), decodeHtml(value));
            token = htmlTrim(token);
        }
    }
}
