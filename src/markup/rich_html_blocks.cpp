#include "gran/markup/internal/rich_html.hpp"
#include <charconv>

namespace gran::markup::internal
{
    int htmlInteger(const HtmlNode& element, const char* name, int fallback, int maximum)
    {
        auto it = element.attributes.find(name);
        if (it == element.attributes.end()) return fallback;
        auto value = htmlTrim(it->second);
        if (value.empty()) return fallback;
        int result = 0;
        auto parsed = std::from_chars(value.data(), value.data() + value.size(), result);
        return parsed.ec == std::errc{} && parsed.ptr == value.data() + value.size() && result > 0
            ? std::min(result, maximum) : fallback;
    }

    std::unique_ptr<ui::Node> richNode(ui::ElementKind kind, const std::string& tag)
    {
        auto node = std::make_unique<ui::Node>();
        node->kind = kind;
        if (!tag.empty())
        {
            auto block = std::make_shared<ui::RichBlock>();
            block->tag = tag;
            node->content.richBlock = std::move(block);
        }
        return node;
    }

    static void numberList(ui::Node& list)
    {
        auto number = list.content.richBlock->start;
        for (auto& item : list.children)
        {
            if (!item->content.richBlock || item->content.richBlock->tag != "li") continue;
            auto marker = richNode(ui::ElementKind::TEXT, {});
            marker->content.text = list.content.richBlock->tag == "ul" ? u8"•" : std::to_string(number++) + ".";
            item->kind = ui::ElementKind::GRID;
            using P = style::PropertyId;
            style::setDeclaration(item->declared.base, P::COLUMNS, style::parsePropertyValue(style::propertyInfo(P::COLUMNS), "auto, 1fr"));
            style::setDeclaration(item->declared.base, P::ROWS, std::vector<style::GridTrack>(std::max<std::size_t>(1, item->children.size())));
            style::setDeclaration(item->declared.base, P::COLUMN_SPACING, 6.f);
            int row = 0;
            for (const auto& content : item->children)
            {
                style::setDeclaration(content->declared.base, P::GRID_COLUMN, 1);
                style::setDeclaration(content->declared.base, P::GRID_ROW, row++);
            }
            ui::insertChild(*item, 0, std::move(marker));
        }
    }

    void finishRichTable(ui::Node& table);

    void finishRichBlocks(ui::Node& node)
    {
        const auto& tag = node.content.richBlock->tag;
        if (tag == "ol" || tag == "ul") numberList(node);
        if (tag == "table") finishRichTable(node);
    }
}
