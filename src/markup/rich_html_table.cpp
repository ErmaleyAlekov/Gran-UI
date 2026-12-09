#include "gran/markup/internal/rich_html.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include <algorithm>

namespace gran::markup::internal
{
    static int cellColumn(const std::vector<int>& occupied, int row, int column, int width)
    {
        for (; column <= 1024 - width; ++column)
        {
            const auto last = std::min(static_cast<int>(occupied.size()), column + width);
            int next = column;
            while (next < last && occupied[next] <= row) ++next;
            if (next >= last) return column;
            column = next;
        }
        throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
    }

    static void placeCell(ui::Node& table, std::unique_ptr<ui::Node> cell, int row, int column)
    {
        using P = style::PropertyId;
        auto info = std::make_shared<ui::RichBlock>(*cell->content.richBlock);
        info->row = row;
        auto& style = cell->declared.base;
        style::setDeclaration(style, P::GRID_ROW, row);
        style::setDeclaration(style, P::GRID_COLUMN, column);
        style::setDeclaration(style, P::GRID_COLUMN_SPAN, info->columnSpan);
        style::setDeclaration(style, P::GRID_ROW_SPAN, info->rowSpan);
        cell->content.richBlock = std::move(info);
        ui::appendChild(table, std::move(cell));
    }

    void finishRichTable(ui::Node& table)
    {
        auto rows = std::move(table.children);
        std::vector<int> occupied;
        int row = 0;
        for (auto& line : rows)
        {
            if (!line->content.richBlock || line->content.richBlock->tag != "tr") continue;
            int column = 0;
            for (auto& cell : line->children)
            {
                if (!cell->content.richBlock) continue;
                const auto& meta = *cell->content.richBlock;
                if (meta.tag != "td" && meta.tag != "th") continue;
                column = cellColumn(occupied, row, column, meta.columnSpan);
                auto end = column + meta.columnSpan;
                if (end > static_cast<int>(occupied.size())) occupied.resize(end);
                std::fill(occupied.begin() + column, occupied.begin() + end, row + meta.rowSpan);
                placeCell(table, std::move(cell), row, column);
                column = end;
            }
            ++row;
        }
        if (!occupied.empty())
        {
            auto track = std::get<std::vector<style::GridTrack>>(style::parsePropertyValue(style::propertyInfo(style::PropertyId::COLUMNS), "1fr")).front();
            style::setDeclaration(table.declared.base, style::PropertyId::COLUMNS, std::vector<style::GridTrack>(occupied.size(), track));
        }
        const auto height = occupied.empty() ? row : std::max(row, *std::max_element(occupied.begin(), occupied.end()));
        if (occupied.size() * static_cast<std::size_t>(height) > 200000)
            throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
        if (height > 0)
            style::setDeclaration(table.declared.base, style::PropertyId::ROWS, std::vector<style::GridTrack>(height));
        auto meta = std::make_shared<ui::RichBlock>(*table.content.richBlock);
        meta->rows = row;
        table.content.richBlock = std::move(meta);
    }
}
