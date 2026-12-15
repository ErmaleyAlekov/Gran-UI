#include "gran/app/internal/layout_panel.hpp"

#include <algorithm>
#include <unordered_set>

namespace gran::app::panel
{
    // Повторно разрешаем выбор после событий окна, в том числе для узлов без id.
    // Resolve the selection again after window events, including nodes without IDs.
    ui::Node* findInspectionNode(ui::Node& windowRoot, std::uint64_t serial)
    {
        std::vector<ui::Node*> pending{&windowRoot};
        while (!pending.empty())
        {
            auto* node = pending.back();
            pending.pop_back();
            if (node->layoutInspector) continue;
            if (node->serial == serial) return node;
            for (const auto& child : node->children) pending.push_back(child.get());
        }
        return nullptr;
    }

    // Номер различает безымянных соседей одного типа.
    // The serial distinguishes anonymous siblings of the same type.
    std::string inspectionLabel(const ui::Node& node)
    {
        return std::string(ui::elementName(node.kind)) + " #"
            + (node.id.empty() ? std::to_string(node.serial) : node.id);
    }

    // Открываем ветку выбранного узла; соседние ветки раскрываются по нажатию.
    // Expand the selected path; clicking a sibling opens its branch.
    static Element& rowButton(Element& rows, const ui::Node& node, std::size_t depth, const std::string& prefix)
    {
        auto& row = child(rows, "Button");
        row.setAttribute("id", "layout-tree-node-" + std::to_string(node.serial));
        row.setAttribute("onClick", "gran:layout:inspectNode");
        row.setAttribute("margin", "0 0 0 " + std::to_string(std::min<std::size_t>(depth, 12) * 10));
        row.setAttribute("textAlign", "start");
        row.setTextContent(prefix + inspectionLabel(node));
        return row;
    }

    static void addRow(Element& rows, const ui::Node& node, const ui::Node& selected,
        const std::unordered_set<const ui::Node*>& path, std::size_t depth)
    {
        constexpr std::size_t pageSize = 32;
        const bool open = path.count(&node) != 0;
        std::vector<const ui::Node*> children;
        std::size_t first = 0;
        for (const auto& entry : node.children)
            if (!entry->layoutInspector)
            {
                if (path.count(entry.get())) first = children.size() / pageSize * pageSize;
                children.push_back(entry.get());
                if (!open) break;
            }
        auto& row = rowButton(rows, node, depth, children.empty() ? "" : (open ? "▾ " : "▸ "));
        if (&node == &selected) row.setAttribute("fontWeight", "700");
        if (!open) return;
        if (first) rowButton(rows, *children[first - 1], depth + 1, "↑ … ");
        const auto end = std::min(first + pageSize, children.size());
        for (auto i = first; i < end; ++i) addRow(rows, *children[i], selected, path, depth + 1);
        if (end < children.size()) rowButton(rows, *children[end], depth + 1, "↓ … ");
    }

    // Кнопки адресуют узлы окна по номеру, включая скрытые и созданные движком.
    // Buttons address window nodes by serial, including hidden and generated nodes.
    void treePage(Element& tabs, const ui::Node& root, const ui::Node& selected)
    {
        auto& rows = page(tabs, Message::INSPECT_TREE);
        rows.setAttribute("id", "layout-tree-rows");
        button(rows, "refreshTree", Message::INSPECT_TREE_REFRESH);
        std::unordered_set<const ui::Node*> path;
        auto* top = &selected;
        path.insert(top);
        while (top->parent && path.size() < 12)
        {
            top = top->parent;
            path.insert(top);
        }
        if (top->parent) rowButton(rows, *top->parent, 0, "↑ … ");
        addRow(rows, top->parent ? *top : root, selected, path, 0);
    }
}
