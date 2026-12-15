#include "gran/app/internal/attribute_children.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/markup/live_document.hpp"
#include "gran/ui/internal/preorder.hpp"

#include <algorithm>
#include <unordered_map>

namespace gran::app
{
    using Hosts = std::unordered_map<const beresta::Element*, ui::Node*>;

    // У вложенного программного узла должен остаться однозначный родитель.
    // Each nested programmatic child must retain an unambiguous host.
    static void collectChildren(ui::Node& parent, const Hosts& hosts, std::vector<AttributeChild>& plan)
    {
        for (const auto& child : parent.children)
        {
            if (markup::isRuntimeChild(parent, *child) && child->appendedByApplication)
            {
                const auto host = hosts.find(parent.domElement);
                if (host == hosts.end() || !host->second || host->second->kind != parent.kind)
                    throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::OVERLAY_DENIED,
                        {parent.id.empty() ? ui::elementName(parent.kind) : parent.id}));
                plan.push_back({child.get(), host->second, {}});
            }
            else collectChildren(*child, hosts, plan);
        }
    }

    // Тот же живой DOM позволяет сопоставить и контейнеры без id.
    // The shared live DOM also identifies anonymous authored containers.
    std::vector<AttributeChild> planAttributeChildren(ui::Node& current, ui::Node& replacement)
    {
        Hosts hosts;
        ui::internal::Preorder traversal(replacement);
        while (auto* node = traversal.next())
            if (node->domElement && !hosts.emplace(node->domElement, node).second)
                hosts[node->domElement] = nullptr;
        std::vector<AttributeChild> plan;
        if (current.parent && current.parent->kind == ui::ElementKind::TABS && !current.parent->children.empty() &&
            current.parent->children.front()->kind == ui::ElementKind::TAB_BAR)
            collectChildren(*current.parent->children.front(), Hosts{}, plan);
        for (const auto& child : current.children)
            if (!markup::isRuntimeChild(current, *child))
                collectChildren(*child, hosts, plan);
        return plan;
    }

    // Снимаем узлы до очистки связей старой ветви.
    // Detach before the old branch releases its bindings.
    void detachAttributeChildren(std::vector<AttributeChild>& plan)
    {
        for (auto& entry : plan)
        {
            auto& siblings = entry.child->parent->children;
            const auto it = std::find_if(siblings.begin(), siblings.end(),
                [&](const auto& child) { return child.get() == entry.child; });
            entry.owned = std::move(*it);
            entry.owned->parent = nullptr;
            siblings.erase(it);
        }
    }

    // Ранее привязанные узлы возвращаются после подготовки новой ветви.
    // Reattach already-bound nodes after preparing the replacement.
    void restoreAttributeChildren(std::vector<AttributeChild>& plan)
    {
        for (auto& entry : plan)
            ui::appendChild(*entry.destination, std::move(entry.owned));
    }
}
