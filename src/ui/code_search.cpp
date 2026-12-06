#include "gran/ui/node.hpp"
#include "gran/core/i18n.hpp"

#include <algorithm>

namespace gran::ui
{
    Node* searchField(const Node& editor, SearchPart part) noexcept
    {
        for (const auto& child : editor.children)
            if (child->content.searchPart == part) return child.get();
        return nullptr;
    }

    void ensureSearchFields(Node& editor)
    {
        using M = i18n::Message;
        struct Field { SearchPart part; M label; const char* glyph; };
        const Field fields[] = {{SearchPart::QUERY, M::CODE_SEARCH_FIND, nullptr},
            {SearchPart::PREVIOUS, M::CODE_SEARCH_PREVIOUS, u8"↑"}, {SearchPart::NEXT, M::CODE_SEARCH_NEXT, u8"↓"},
            {SearchPart::CLOSE, M::CODE_SEARCH_CLOSE, u8"×"}, {SearchPart::REPLACEMENT, M::CODE_SEARCH_REPLACEMENT, nullptr},
            {SearchPart::REPLACE, M::CODE_SEARCH_REPLACE, u8"↵"}, {SearchPart::ALL, M::CODE_SEARCH_ALL, u8"⇉"},
            {SearchPart::STATUS, M::CODE_SEARCH_NO_MATCH, nullptr}};
        for (const auto& field : fields)
        {
            if (searchField(editor, field.part)) continue;
            auto node = std::make_unique<Node>();
            node->kind = field.glyph ? ElementKind::BUTTON : ElementKind::INPUT;
            node->content.searchPart = field.part;
            node->content.accessibleName = node->content.tooltip = i18n::format(field.label);
            if (field.glyph) node->content.text = field.glyph;
            else node->content.placeholder = node->content.accessibleName;
            if (field.part == SearchPart::STATUS)
            {
                node->kind = ElementKind::TEXT;
                node->content.text = node->content.accessibleName;
            }
            node->visible = false;
            appendChild(editor, std::move(node));
        }
    }

    void showSearchFields(Node& editor, bool visible, bool replace)
    {
        ensureSearchFields(editor);
        for (auto& child : editor.children)
        {
            auto part = child->content.searchPart;
            if (part != SearchPart::NONE) child->visible = visible && part != SearchPart::STATUS && (part < SearchPart::REPLACEMENT || replace);
        }
        markDirty(editor, DIRTY_STYLE | DIRTY_LAYOUT | DIRTY_PAINT);
    }

    float searchHeight(const Node& editor, float available) noexcept
    {
        const auto* query = searchField(editor, SearchPart::QUERY);
        if (!query || !query->visible) return 0;
        const auto* replacement = searchField(editor, SearchPart::REPLACEMENT);
        const auto* status = searchField(editor, SearchPart::STATUS);
        const float rows = 1.0f + (replacement && replacement->visible) + (status && status->visible);
        const float step = editor.computed.fontSize * editor.computed.lineHeight;
        return std::min(std::max(0.0f, available - std::min(step, available * 0.4f)), rows * (step + 8));
    }
}
