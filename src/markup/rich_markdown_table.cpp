#include "gran/markup/internal/rich_markdown.hpp"
#include "gran/markup/internal/rich_html.hpp"

namespace gran::markup::internal
{
    std::vector<std::string_view> markdownCells(std::string_view line)
    {
        line = htmlTrim(line);
        if (!line.empty() && line.front() == '|') line.remove_prefix(1);
        std::vector<std::string_view> cells;
        std::size_t start = 0;
        for (std::size_t i = 0; i < line.size(); ++i)
        {
            if (line[i] == '\\' && i + 1 < line.size()) { ++i; continue; }
            if (line[i] != '|') continue;
            cells.push_back(htmlTrim(line.substr(start, i - start)));
            start = i + 1;
        }
        if (start < line.size()) cells.push_back(htmlTrim(line.substr(start)));
        return cells;
    }

    bool markdownSeparator(std::string_view line)
    {
        if (line.find('|') == line.npos) return false;
        auto cells = markdownCells(line);
        if (cells.empty()) return false;
        for (auto cell : cells)
        {
            if (!cell.empty() && cell.front() == ':') cell.remove_prefix(1);
            if (!cell.empty() && cell.back() == ':') cell.remove_suffix(1);
            if (cell.size() < 3 || cell.find_first_not_of('-') != cell.npos) return false;
        }
        return true;
    }

    std::string markdownTableRow(std::string_view line, bool heading)
    {
        std::string html = "<tr>";
        for (auto cell : markdownCells(line))
        {
            html += heading ? "<th>" : "<td>";
            html += markdownInline(cell);
            html += heading ? "</th>" : "</td>";
        }
        return html + "</tr>";
    }
}
