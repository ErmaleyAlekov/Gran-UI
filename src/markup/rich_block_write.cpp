#include "gran/markup/internal/rich_text_write.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/ui/rich_block.hpp"
#include <filesystem>

namespace gran::markup::internal
{
    static std::string tableHtml(const ui::Node& table, const std::string& destination)
    {
        std::string out = "<table>";
        int row = -1;
        for (const auto& cell : table.children)
        {
            if (!cell->content.richBlock) continue;
            int next = cell->content.richBlock->row;
            while (next > row)
            {
                if (row >= 0) out += "</tr>";
                out += "<tr>";
                ++row;
            }
            out += richTextHtml(*cell, destination);
        }
        if (row >= 0) out += "</tr>";
        for (++row; row < table.content.richBlock->rows; ++row) out += "<tr></tr>";
        return out + "</table>";
    }

    static std::string imageSource(const ui::Node& node, const std::string& destination)
    {
        namespace fs = std::filesystem;
        if (destination.empty() || node.kind != ui::ElementKind::IMAGE || node.content.source.rfind("res:/", 0) == 0)
            return node.content.richBlock->source;
        auto path = fs::absolute(fs::u8path(node.content.source)).lexically_normal();
        auto relative = path.lexically_relative(fs::absolute(fs::u8path(destination)).lexically_normal());
        return (relative.empty() ? path : relative).generic_u8string();
    }

    std::string richBlockHtml(const ui::Node& node, const std::string& destination)
    {
        const auto& block = *node.content.richBlock;
        if (block.tag == "table") return tableHtml(node, destination);
        if (block.tag == "img")
            return "<img src=\"" + htmlEscape(imageSource(node, destination)) + "\" alt=\"" + htmlEscape(block.alt) + "\">";
        auto tag = block.tag == "document" ? "div" : block.tag;
        std::string out = "<" + tag;
        if (tag == "ol" && block.start != 1) out += " start=\"" + std::to_string(block.start) + "\"";
        if (block.columnSpan > 1) out += " colspan=\"" + std::to_string(block.columnSpan) + "\"";
        if (block.rowSpan > 1) out += " rowspan=\"" + std::to_string(block.rowSpan) + "\"";
        out += '>';
        for (const auto& child : node.children)
            if (child->content.richBlock) out += richTextHtml(*child, destination);
        return out + "</" + tag + ">";
    }

    std::string richBlockMarkdown(const ui::Node& node, const std::string& destination)
    {
        const auto& block = *node.content.richBlock;
        if (block.tag != "document" && block.tag != "li" && block.tag != "ol" && block.tag != "ul")
            return richBlockHtml(node, destination);
        bool list = block.tag == "ol" || block.tag == "ul";
        std::string out;
        int number = block.start;
        for (const auto& child : node.children)
        {
            if (!child->content.richBlock) continue;
            auto part = richTextMarkdown(*child, destination);
            if (list && (part.find('\n') != part.npos || part.substr(0, 1) == "<")) return richBlockHtml(node, destination);
            if (!out.empty()) out += list ? "\n" : "\n\n";
            if (list) out += block.tag == "ul" ? "- " : std::to_string(number++) + ". ";
            out += part;
        }
        return out;
    }
}
