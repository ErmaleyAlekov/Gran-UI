#include "gran/markup/internal/rich_markdown.hpp"
#include "gran/markup/internal/rich_html.hpp"
#include "gran/markup/internal/rich_text_write.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

namespace gran::markup::internal
{
    struct ListLevel { std::size_t indent; bool ordered; };

    static bool listMarker(std::string_view text, std::size_t& marker, bool& ordered)
    {
        if (text.size() < 2) return false;
        ordered = text.front() >= '0' && text.front() <= '9';
        marker = ordered ? text.find_first_not_of("0123456789") : 0;
        if (marker == text.npos || marker > 9 || marker + 1 >= text.size()) return false;
        bool valid = ordered ? text[marker] == '.' || text[marker] == ')' :
            text[marker] == '-' || text[marker] == '*' || text[marker] == '+';
        if (!valid || (text[marker + 1] != ' ' && text[marker + 1] != '\t')) return false;
        marker += 2;
        return true;
    }

    static void endList(std::vector<ListLevel>& levels, std::string& html)
    {
        html += levels.back().ordered ? "</li></ol>" : "</li></ul>";
        levels.pop_back();
    }

    static bool rawHtml(std::string_view text)
    {
        if (text.size() < 3 || text.front() != '<') return false;
        const auto ch = text[text[1] == '/' ? 2 : 1];
        return ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || text[1] == '!' || text[1] == '?')
            && text.find('>') != text.npos;
    }

    static bool tableContinuation(std::string_view line)
    {
        auto text = htmlTrim(line);
        if (text.find('|') == text.npos) return false;
        auto heading = text.find_first_not_of('#');
        std::size_t marker = 0;
        bool ordered = false;
        auto tag = text.substr(text.front() == '<' && text.substr(0, 2) == "</" ? 2 : 1);
        tag = tag.substr(0, tag.find_first_of(" \t/>"));
        const std::string blockTags = " div p pre blockquote ul ol li table tr th td h1 h2 h3 h4 h5 h6 ";
        bool htmlBlock = rawHtml(text) && (text[1] == '!' || text[1] == '?'
            || blockTags.find(" " + htmlLower(tag) + " ") != blockTags.npos);
        return !(heading >= 1 && heading <= 6 && heading < text.size() && text[heading] == ' ')
            && text.substr(0, 2) != "> " && text.substr(0, 3) != "```" && text.substr(0, 3) != "~~~"
            && !htmlBlock && !listMarker(text, marker, ordered);
    }

    static void listItem(std::string_view line, std::size_t indent, std::vector<ListLevel>& levels, std::string& html)
    {
        std::size_t marker = 0;
        bool ordered = false;
        listMarker(line, marker, ordered);
        while (!levels.empty() && (indent < levels.back().indent || (indent == levels.back().indent && ordered != levels.back().ordered)))
            endList(levels, html);
        if (levels.empty() || indent > levels.back().indent)
        {
            levels.push_back({indent, ordered});
            html += ordered ? "<ol start=\"" + std::string(line.substr(0, marker - 2)) + "\"><li>" : "<ul><li>";
        }
        else html += "</li><li>";
        html += markdownInline(htmlTrim(line.substr(marker)));
    }

    static std::vector<std::string_view> splitLines(std::string_view source)
    {
        std::vector<std::string_view> lines;
        while (!source.empty())
        {
            if (lines.size() >= 200000)
                throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
            auto end = source.find('\n');
            auto line = source.substr(0, end);
            if (!line.empty() && line.back() == '\r') line.remove_suffix(1);
            lines.push_back(line);
            if (end == source.npos) break;
            source.remove_prefix(end + 1);
        }
        return lines;
    }

    std::string markdownHtml(std::string_view source)
    {
        if (source.size() > 16 * 1024 * 1024)
            throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
        auto lines = splitLines(source);
        std::string html, fence;
        std::vector<ListLevel> lists;
        bool paragraph = false;
        bool hardBreak = false;
        for (std::size_t i = 0; i < lines.size(); ++i)
        {
            auto line = lines[i];
            auto text = htmlTrim(line);
            if (!fence.empty())
            {
                if (text.size() >= fence.size() && text.find_first_not_of(fence.front()) == text.npos)
                { html += "</code></pre>"; fence.clear(); }
                else html += htmlEscape(line) + "\n";
                continue;
            }
            bool ordered = false;
            std::size_t marker = 0;
            if (listMarker(text, marker, ordered))
            {
                if (paragraph) { html += "</p>"; paragraph = false; }
                listItem(text, text.data() - line.data(), lists, html);
                continue;
            }
            while (!lists.empty()) endList(lists, html);
            auto heading = text.find_first_not_of('#');
            bool title = heading >= 1 && heading <= 6 && heading < text.size() && text[heading] == ' ';
            bool code = text.substr(0, 3) == "```" || text.substr(0, 3) == "~~~";
            bool table = i + 1 < lines.size() && text.find('|') != text.npos && markdownSeparator(lines[i + 1])
                && markdownCells(text).size() == markdownCells(lines[i + 1]).size();
            bool raw = rawHtml(text);
            bool quote = text.substr(0, 2) == "> ";
            if (paragraph && (text.empty() || title || code || table || raw || quote))
            { html += "</p>"; paragraph = false; }
            if (text.empty()) continue;
            if (code)
            {
                fence = std::string(text.substr(0, text.find_first_not_of(text.front())));
                html += "<pre><code>";
            }
            else if (table)
            {
                html += "<table>" + markdownTableRow(text, true);
                ++i;
                while (i + 1 < lines.size() && tableContinuation(lines[i + 1])) html += markdownTableRow(lines[++i], false);
                html += "</table>";
            }
            else if (raw) html += std::string(line) + "\n";
            else if (title) html += "<h" + std::to_string(heading) + ">" + markdownInline(htmlTrim(text.substr(heading))) + "</h" + std::to_string(heading) + ">";
            else if (quote) html += "<blockquote>" + markdownInline(text.substr(2)) + "</blockquote>";
            else
            {
                html += paragraph ? (hardBreak ? "" : " ") : "<p>";
                html += markdownInline(text);
                hardBreak = line.size() >= 2 && line.substr(line.size() - 2) == "  ";
                if (hardBreak) html += "<br>";
                paragraph = true;
            }
        }
        if (!fence.empty()) html += "</code></pre>";
        if (paragraph) html += "</p>";
        while (!lists.empty()) endList(lists, html);
        return html;
    }
}

namespace gran::markup
{
    std::unique_ptr<ui::Node> importRichTextMarkdown(std::string_view markdown, const RichImportOptions& options)
    {
        return importRichTextHtml(internal::markdownHtml(markdown), options);
    }
}
