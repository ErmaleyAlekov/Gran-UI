#include "gran/app/internal/layout_panel.hpp"
#include "gran/core/gran_exception.hpp"

#include <algorithm>
#include <unordered_map>

namespace gran::app::panel
{
    // Инспектор исключает собственный диалог; тестовый драйвер видит всё окно.
    // The inspector excludes its own dialog; the test driver sees the whole window.
    template<class Node, class Visit>
    static std::unique_ptr<Element> snapshot(Node& node, bool includeInspector, const Visit& visit, unsigned depth = 0)
    {
        if (depth >= 512)
            throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(Message::INSPECT_XPATH_TREE_DEPTH));
        auto element = std::make_unique<Element>(ui::elementName(node.kind));
        visit(*element, node);
        if (!node.id.empty()) element->setAttribute("id", node.id);
        if (!node.content.password && !node.content.text.empty())
        {
            element->setAttribute("text", node.content.text);
            element->setTextContent(node.content.text);
        }
        element->setAttribute("visible", node.visible ? "true" : "false");
        element->setAttribute("enabled", node.enabled ? "true" : "false");
        element->setAttribute("checked", node.content.checked ? "true" : "false");
        for (const auto& child : node.children)
            if (includeInspector || !child->layoutInspector)
                element->appendChild(snapshot(*child, includeInspector, visit, depth + 1));
        return element;
    }

    // Элементы представлены типом и id, атрибуты и текст — значением.
    // Show elements by type and ID, attributes and text by value.
    static std::string describe(const beresta::xpath::XPathItem& item)
    {
        if (item.attribute) return "@" + item.attribute->name + " = " + beresta::xpath::stringValue(item);
        if (const auto* element = dynamic_cast<const Element*>(item.node))
        {
            const auto id = element->getAttribute("id");
            return id ? element->getName() + " #" + *id : element->getName();
        }
        if (dynamic_cast<const beresta::Document*>(item.node)) return "/";
        return beresta::xpath::stringValue(item);
    }

    // Полное количество совпадений сохраняется при ограничении длины списка.
    // Preserve the full match count while limiting the number of displayed rows.
    std::string queryWindowTree(const ui::Node& root, const std::string& expression)
    {
        const beresta::xpath::XPathExpression query(expression);
        beresta::Document document;
        document.setRoot(snapshot(root, false, [](const Element&, const ui::Node&) {}));
        const auto result = query.evaluate(*document.getRoot());
        if (result.getType() != beresta::xpath::ValueType::NODE_SET)
        {
            const auto text = result.toString();
            return text.empty() ? i18n::format(Message::INSPECT_XPATH_EMPTY_STRING) : text;
        }
        const auto& nodes = result.getNodes();
        const auto shown = std::min<std::size_t>(nodes.size(), 100);
        auto text = i18n::format(Message::INSPECT_XPATH_COUNT, {std::to_string(nodes.size()), std::to_string(shown)});
        for (std::size_t i = 0; i < shown; ++i)
            text += "\n" + describe(nodes[i]);
        return text;
    }

    // Связи действуют лишь во время запроса. Наружу возвращаются узлы самого окна.
    // The mapping lives for one query. Return nodes owned by the window.
    std::vector<ui::Node*> selectWindowElements(ui::Node& root, const std::string& expression)
    {
        const beresta::xpath::XPathExpression query(expression);
        std::unordered_map<const beresta::Node*, ui::Node*> live;
        beresta::Document document;
        document.setRoot(snapshot(root, true, [&](const Element& element, ui::Node& node) {
            live.emplace(&element, &node);
        }));
        const auto result = query.evaluate(*document.getRoot());
        auto typeError = [&] {
            return GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::APP_DRIVER_XPATH_ELEMENTS, {expression}));
        };
        if (result.getType() != beresta::xpath::ValueType::NODE_SET) throw typeError();
        std::vector<ui::Node*> selected;
        for (const auto& item : result.getNodes())
        {
            const auto found = live.find(item.node);
            if (item.attribute || item.isNamespace || found == live.end()) throw typeError();
            selected.push_back(found->second);
        }
        return selected;
    }
}
