#include "gran/text/internal/code_folds.hpp"

#include <algorithm>

namespace gran::text::internal
{
    namespace
    {
        struct Bracket { char close; std::size_t line; };
        struct Indent { std::size_t width, line; };
        struct Scanner
        {
            std::vector<Bracket> brackets;
            std::vector<Indent> indent;
            std::vector<ui::CodeFold> blocks;
            char quote = 0;
            bool comment = false;
            void braces(std::string_view text, std::size_t line);
            void indentation(std::size_t width, std::size_t previous, std::size_t last);
        };

        void Scanner::braces(std::string_view text, std::size_t line)
        {
            const auto initial = blocks.size();
            for (std::size_t i = 0; i < text.size(); ++i)
            {
                char c = text[i], next = i + 1 < text.size() ? text[i + 1] : 0;
                if (comment) { if (c == '*' && next == '/') { comment = false; ++i; } continue; }
                if (quote)
                {
                    if (c == '\\' && next) ++i;
                    else if (c == quote) quote = 0;
                    continue;
                }
                if (c == '#' || (c == '/' && next == '/')) break;
                if (c == '/' && next == '*') { comment = true; ++i; continue; }
                if (c == '"' || c == '\'' || c == '`') { quote = c; continue; }
                if (c == '{' || c == '(' || c == '[')
                {
                    for (auto block = initial; block < blocks.size(); ++block)
                        if (blocks[block].lastLine == line) --blocks[block].lastLine;
                    brackets.push_back({c == '{' ? '}' : (c == '(' ? ')' : ']'), line});
                }
                else if (!brackets.empty() && c == brackets.back().close)
                {
                    if (brackets.back().line < line) blocks.push_back({brackets.back().line, line});
                    brackets.pop_back();
                }
            }
            if (quote != '`') quote = 0;
        }

        void Scanner::indentation(std::size_t width, std::size_t previous, std::size_t last)
        {
            while (!indent.empty() && width <= indent.back().width)
            {
                if (indent.back().line < last) blocks.push_back({indent.back().line, last});
                indent.pop_back();
            }
            if (width > previous) indent.push_back({previous, last});
        }
    }

    std::vector<ui::CodeFold> automaticCodeFolds(std::string_view text)
    {
        Scanner scan;
        std::size_t previous = 0, last = 0;
        bool haveLine = false;
        for (std::size_t line = 0; !text.empty(); ++line)
        {
            auto end = text.find('\n');
            auto part = text.substr(0, end);
            auto first = part.find_first_not_of(" \t\r");
            if (first != std::string_view::npos)
            {
                std::size_t width = 0;
                for (char c : part.substr(0, first)) width += c == '\t' ? 4 - width % 4 : 1;
                if (haveLine) scan.indentation(width, previous, last);
                previous = width; last = line; haveLine = true;
                scan.braces(part.substr(first), line);
            }
            if (end == std::string_view::npos) break;
            text.remove_prefix(end + 1);
        }
        scan.indentation(0, previous, last);
        std::sort(scan.blocks.begin(), scan.blocks.end(), [](auto a, auto b) {
            return a.firstLine != b.firstLine ? a.firstLine < b.firstLine : a.lastLine > b.lastLine;
        });
        std::vector<ui::CodeFold> disjoint;
        std::vector<std::size_t> ends;
        for (auto block : scan.blocks)
        {
            if (block.firstLine >= block.lastLine) continue;
            if (!disjoint.empty() && disjoint.back().firstLine == block.firstLine) continue;
            while (!ends.empty() && ends.back() < block.firstLine) ends.pop_back();
            if (!ends.empty() && block.lastLine > ends.back()) continue;
            disjoint.push_back(block);
            ends.push_back(block.lastLine);
        }
        return disjoint;
    }
}
