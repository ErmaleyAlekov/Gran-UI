#include "gran/markup/internal/rich_html.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

namespace gran::markup::internal
{
    static std::size_t tagEnd(std::string_view source, std::size_t pos)
    {
        char quote = 0;
        for (; pos < source.size(); ++pos)
        {
            char ch = source[pos];
            if (quote) { if (ch == quote) quote = 0; }
            else if (ch == '\'' || ch == '"') quote = ch;
            else if (ch == '>') return pos;
        }
        return source.npos;
    }

    static void closeTag(std::vector<HtmlNode*>& stack, const std::string& tag)
    {
        for (auto i = stack.size(); i > 1; --i)
            if (stack[i - 1]->tag == tag) { stack.resize(i - 1); return; }
    }

    static bool isVoid(const std::string& tag)
    {
        return tag == "br" || tag == "img" || tag == "hr" || tag == "link" || tag == "meta" ||
            tag == "input" || tag == "area" || tag == "base" || tag == "col" || tag == "embed" ||
            tag == "param" || tag == "source" || tag == "track" || tag == "wbr";
    }

    static bool readToken(std::string_view token, std::vector<HtmlNode*>& stack)
    {
        if (token.empty() || token.front() == '!' || token.front() == '?') return false;
        if (token.front() == '/')
        {
            auto name = htmlTrim(token.substr(1));
            closeTag(stack, htmlLower(name.substr(0, name.find_first_of(" \t\r\n"))));
            return false;
        }
        HtmlNode node;
        bool empty = token.back() == '/';
        readHtmlTag(empty ? token.substr(0, token.size() - 1) : token, node);
        if (node.tag == "li" || node.tag == "tr" || node.tag == "td" || node.tag == "th")
        {
            for (auto i = stack.size(); i > 1; --i)
            {
                const auto& ancestor = stack[i - 1]->tag;
                if (ancestor == "table" || (node.tag == "li" && (ancestor == "ul" || ancestor == "ol"))
                    || ((node.tag == "td" || node.tag == "th") && ancestor == "tr")) break;
                if (ancestor == node.tag || ((ancestor == "th" || ancestor == "td") && (node.tag == "th" || node.tag == "td")))
                { stack.resize(i - 1); break; }
            }
        }
        if (node.tag == "p" && stack.back()->tag == "p") stack.pop_back();
        auto& child = stack.back()->children.emplace_back(std::move(node));
        if (!empty && !isVoid(child.tag)) stack.push_back(&child);
        return true;
    }

    HtmlNode parseRichHtml(std::string_view source)
    {
        if (source.size() > 16 * 1024 * 1024)
            throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
        const auto lower = htmlLower(source);
        HtmlNode root;
        std::vector<HtmlNode*> stack{&root};
        std::size_t count = 0;
        for (std::size_t pos = 0; pos < source.size();)
        {
            if (++count > 200000 || stack.size() > 256)
                throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
            auto start = source.find('<', pos);
            if (start != pos)
            {
                auto& text = stack.back()->children.emplace_back();
                text.text = decodeHtml(source.substr(pos, start - pos));
                if (start == source.npos) break;
            }
            if (source.substr(start, 4) == "<!--")
            {
                auto end = source.find("-->", start + 4);
                pos = end == source.npos ? source.size() : end + 3;
                continue;
            }
            char lead = start + 1 < source.size() ? lower[start + 1] : 0;
            if ((lead < 'a' || lead > 'z') && lead != '/' && lead != '!' && lead != '?')
            {
                stack.back()->children.emplace_back().text = "<";
                pos = start + 1;
                continue;
            }
            auto end = tagEnd(source, start + 1);
            if (end == source.npos) { stack.back()->children.emplace_back().text = decodeHtml(source.substr(start)); break; }
            readToken(htmlTrim(source.substr(start + 1, end - start - 1)), stack);
            pos = end + 1;
            auto tag = stack.back()->tag;
            if (tag == "script" || tag == "style" || tag == "title")
            {
                auto close = lower.find("</" + tag, pos);
                if (close == lower.npos) break;
                pos = close;
            }
        }
        return root;
    }
}
