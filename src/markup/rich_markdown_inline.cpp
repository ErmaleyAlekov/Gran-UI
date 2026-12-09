#include "gran/markup/internal/rich_markdown.hpp"
#include "gran/markup/internal/rich_text_write.hpp"
#include "gran/markup/internal/rich_html.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

namespace gran::markup::internal
{
    static bool isPunctuation(char ch)
    {
        return (ch >= '!' && ch <= '/') || (ch >= ':' && ch <= '@') ||
            (ch >= '[' && ch <= '`') || (ch >= '{' && ch <= '~');
    }

    static void spend(std::size_t& budget)
    {
        if (!budget) throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
        --budget;
    }

    static std::size_t closer(std::string_view line, std::string_view mark, std::size_t pos, std::size_t& budget)
    {
        while (pos < line.size())
        {
            spend(budget);
            if (line[pos] == '\\' && pos + 1 < line.size()) { pos += 2; continue; }
            if (line[pos] == mark.front() && line.substr(pos, mark.size()) == mark) return pos;
            ++pos;
        }
        return line.npos;
    }

    static bool imageToken(std::string_view line, std::size_t& pos, std::string& html, std::size_t& budget)
    {
        if (line.substr(pos, 2) != "![") return false;
        auto split = closer(line, "](", pos + 2, budget);
        if (split == line.npos) return false;
        int depth = 1;
        auto end = split + 2;
        for (; end < line.size(); ++end)
        {
            spend(budget);
            if (line[end] == '\\' && end + 1 < line.size()) ++end;
            else if (line[end] == '(') ++depth;
            else if (line[end] == ')' && --depth == 0) break;
        }
        if (end == line.size()) return false;
        auto dest = htmlTrim(line.substr(split + 2, end - split - 2));
        auto space = dest.find_first_of(" \t");
        if (!dest.empty() && dest.front() == '<' && dest.find('>') != dest.npos)
            dest = dest.substr(1, dest.find('>') - 1);
        else dest = dest.substr(0, space);
        std::string alt;
        for (auto i = pos + 2; i < split; ++i)
        {
            if (line[i] == '\\' && i + 1 < split && isPunctuation(line[i + 1])) ++i;
            alt += line[i];
        }
        html += "<img alt=\"" + htmlEscape(alt) + "\" src=\"" + htmlEscape(dest) + "\">";
        pos = end + 1;
        return true;
    }

    static bool markdownCode(std::string_view line, std::size_t& pos, std::string& html, std::size_t& budget)
    {
        if (line[pos] != '`') return false;
        auto start = pos;
        while (pos < line.size() && line[pos] == '`') ++pos;
        auto fence = line.substr(start, pos - start);
        auto end = pos;
        while (end < line.size())
        {
            spend(budget);
            if (line[end] != '`') { ++end; continue; }
            auto next = line.find_first_not_of('`', end);
            if (next == line.npos) next = line.size();
            if (next - end == fence.size()) break;
            end = next;
        }
        if (end == line.size()) end = line.npos;
        if (end == line.npos) { html += fence; return true; }
        html += "<code style=\"white-space:pre-wrap\">" + htmlEscape(line.substr(pos, end - pos)) + "</code>";
        pos = end + fence.size();
        return true;
    }

    static std::string inlineRange(std::string_view line, unsigned level, std::size_t& budget)
    {
        std::string html;
        for (std::size_t pos = 0; pos < line.size();)
        {
            char ch = line[pos];
            if (ch == '\\' && pos + 1 < line.size() && isPunctuation(line[pos + 1]))
            { html += htmlEscape(line.substr(pos + 1, 1)); pos += 2; continue; }
            if (markdownCode(line, pos, html, budget) || (ch == '!' && imageToken(line, pos, html, budget))) continue;
            if ((ch == '*' || ch == '_') && level < 16)
            {
                auto count = std::size_t{1};
                while (count < 3 && pos + count < line.size() && line[pos + count] == ch) ++count;
                auto mark = line.substr(pos, count);
                auto end = closer(line, mark, pos + count, budget);
                if (end != line.npos && end > pos + count && line[pos + count] != ' ' && line[end - 1] != ' ')
                {
                    html += count == 3 ? "<strong><em>" : count == 2 ? "<strong>" : "<em>";
                    html += inlineRange(line.substr(pos + count, end - pos - count), level + 1, budget);
                    html += count == 3 ? "</em></strong>" : count == 2 ? "</strong>" : "</em>";
                    pos = end + count;
                    continue;
                }
            }
            if (ch == '<' && pos + 1 < line.size() && (line[pos + 1] == '/' || ((line[pos + 1] | 32) >= 'a' && (line[pos + 1] | 32) <= 'z')))
            {
                auto end = closer(line, ">", pos + 1, budget);
                if (end != line.npos) { html += line.substr(pos, end - pos + 1); pos = end + 1; continue; }
            }
            html += htmlEscape(line.substr(pos++, 1));
        }
        return html;
    }

    std::string markdownInline(std::string_view line)
    {
        std::size_t budget = 32 * line.size() + 128;
        return inlineRange(line, 0, budget);
    }
}
