#include "gran/input/document_selection.hpp"
#include "gran/input/input_router.hpp"

#include <algorithm>

namespace gran::input
{
    namespace
    {
        const ui::Node* scopeOf(const ui::Node& node) noexcept
        {
            auto* scope = &node;
            while (scope->parent && !ui::isLayer(*scope) && scope->kind != ui::ElementKind::SCROLL)
                scope = scope->parent;
            return scope;
        }

        void collectText(ui::Node& node, std::vector<const ui::Node*>& texts)
        {
            if (!ui::locallyVisible(node) || !node.enabled || node.content.password
                || node.kind == ui::ElementKind::WEB_VIEW || ui::isTextField(node)) return;
            if (node.kind == ui::ElementKind::TEXT)
            {
                if (selectableDocumentText(node)) texts.push_back(&node);
                return;
            }
            for (const auto& child : node.children)
                if (!ui::isLayer(*child) && child->kind != ui::ElementKind::SCROLL) collectText(*child, texts);
        }
    }

    bool selectableDocumentText(const ui::Node& node) noexcept
    {
        if (node.kind != ui::ElementKind::TEXT || controlOf(const_cast<ui::Node*>(&node))) return false;
        for (const auto* part = &node; part; part = part->parent)
            if (!part->enabled || !ui::locallyVisible(*part) || part->content.password
                || part->kind == ui::ElementKind::WEB_VIEW || ui::isTextField(*part)) return false;
        return true;
    }

    bool extendDocumentSelection(RouterState& state, ui::Node& end, std::size_t endByte)
    {
        auto* start = state.selecting;
        if (!start || start == &end || start->kind != ui::ElementKind::TEXT || end.kind != ui::ElementKind::TEXT) return false;
        auto* scope = scopeOf(*start);
        if (scope != scopeOf(end) || !ui::isShown(*start)) return false;
        DocumentSelection next;
        std::vector<const ui::Node*> texts;
        collectText(const_cast<ui::Node&>(*scope), texts);
        auto a = std::find(texts.begin(), texts.end(), start);
        auto b = std::find(texts.begin(), texts.end(), &end);
        if (a == texts.end() || b == texts.end()) return false;
        std::size_t first = start->content.anchor, last = endByte;
        if (a > b) { std::swap(a, b); std::swap(first, last); }
        for (auto i = a; i <= b; ++i)
        {
            const auto size = (*i)->content.text.size();
            next.slices.emplace(*i, TextSlice{i == a ? std::min(first, size) : 0, i == b ? std::min(last, size) : size});
            next.order.push_back(*i);
        }
        state.documentSelection = std::move(next);
        return true;
    }

    TextSlice currentSlice(const std::string& text, TextSlice range) noexcept
    {
        auto boundary = [&](std::size_t byte)
        {
            byte = std::min(byte, text.size());
            while (byte && byte < text.size() && (static_cast<unsigned char>(text[byte]) & 0xc0) == 0x80) --byte;
            return byte;
        };
        return {boundary(range.from), boundary(range.to)};
    }

    std::string selectedDocumentText(const DocumentSelection& selection)
    {
        std::string text;
        bool first = true;
        for (auto* node : selection.order)
        {
            if (!selectableDocumentText(*node)) continue;
            const auto& value = node->content.text;
            const auto range = currentSlice(value, selection.slices.at(node));
            if (!first) text += '\n';
            first = false;
            text.append(value, std::min(range.from, value.size()), range.to - range.from);
        }
        return text;
    }
}
