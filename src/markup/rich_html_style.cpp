#include "gran/markup/internal/rich_html.hpp"
#include "gran/core/gran_exception.hpp"

namespace gran::markup::internal
{
    using P = style::PropertyId;

    static void setCss(style::PropertySet& font, P id, std::string_view value)
    {
        if ((id == P::FONT_SIZE || id == P::LETTER_SPACING) && value.size() >= 2 && value.substr(value.size() - 2) == "px")
            value.remove_suffix(2);
        try { style::setDeclaration(font, id, style::parsePropertyValue(style::propertyInfo(id), value)); }
        catch (const GranException& error)
        {
            if (error.getCode() != ErrorCode::STYLE_VALUE) throw;
        }
    }

    static void readCss(std::string_view text, style::PropertySet& font, HtmlWhitespace& whitespace)
    {
        static const std::pair<std::string_view, P> names[] = {
            {"color", P::COLOR}, {"background-color", P::BACKGROUND}, {"font-weight", P::FONT_WEIGHT},
            {"font-style", P::FONT_STYLE}, {"font-family", P::FONT_FAMILY}, {"font-size", P::FONT_SIZE},
            {"text-decoration", P::TEXT_DECORATION}, {"line-height", P::LINE_HEIGHT}, {"letter-spacing", P::LETTER_SPACING}
        };
        while (!text.empty())
        {
            std::size_t end = 0;
            char quote = 0;
            for (; end < text.size(); ++end)
            {
                char ch = text[end];
                if (ch == '\\' && end + 1 < text.size()) ++end;
                else if (quote) { if (quote == ch) quote = 0; }
                else if (ch == '\'' || ch == '"') quote = ch;
                else if (ch == ';') break;
            }
            auto entry = text.substr(0, end);
            text.remove_prefix(std::min(text.size(), end + 1));
            auto colon = entry.find(':');
            if (colon == entry.npos) continue;
            auto key = htmlLower(htmlTrim(entry.substr(0, colon)));
            const auto value = htmlTrim(entry.substr(colon + 1));
            if (key == "white-space")
            {
                const auto mode = htmlLower(value);
                if (mode == "pre" || mode == "pre-wrap" || mode == "break-spaces") whitespace = HtmlWhitespace::Preserve;
                else if (mode == "normal" || mode == "nowrap") whitespace = HtmlWhitespace::Collapse;
                else if (mode == "pre-line") whitespace = HtmlWhitespace::PreLine;
            }
            for (const auto& property : names)
                if (key == property.first) setCss(font, property.second, value);
        }
    }

    void applyHtmlStyle(const HtmlNode& element, style::PropertySet& font, HtmlWhitespace& whitespace)
    {
        const auto& tag = element.tag;
        if (tag == "b" || tag == "strong" || tag == "th") style::setDeclaration(font, P::FONT_WEIGHT, 700);
        if (tag == "i" || tag == "em") style::setDeclaration(font, P::FONT_STYLE, 1);
        if (tag == "u") setCss(font, P::TEXT_DECORATION, "underline");
        if (tag == "s" || tag == "del" || tag == "strike") setCss(font, P::TEXT_DECORATION, "line-through");
        if (tag == "code" || tag == "pre") setCss(font, P::FONT_FAMILY, "monospace");
        auto css = element.attributes.find("style");
        if (css != element.attributes.end()) readCss(css->second, font, whitespace);
    }
}
