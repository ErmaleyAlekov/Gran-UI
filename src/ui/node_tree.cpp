#include "gran/ui/data_grid.hpp"
#include "gran/markup/form.hpp"
#include "gran/text/grapheme.hpp"

#include <algorithm>

namespace gran::ui
{
    namespace
    {
        // Рекурсивная копия полей разметки / A recursive copy of the markup fields
        std::unique_ptr<Node> copyTree(const Node& node)
        {
            std::unique_ptr<Node> copy = std::make_unique<Node>();

            copy->kind = node.kind;
            copy->id = node.id;
            copy->rule = node.rule;
            copy->declared = node.declared;
            copy->content = node.content;
            // Шаги истории ссылаются на свой узел: копия начинает свою / The history steps refer to their own node: the copy starts its own
            copy->content.history.reset();
            // Состояние таблицы своё у каждой копии (текущий столбец, ширины) / Each copy has its own table state (the current column, the widths)
            if (node.content.grid)
                copy->content.grid = std::make_shared<GridState>(*node.content.grid);
            copy->visible = node.visible;
            copy->suppressWebFallback = node.suppressWebFallback;
            copy->enabled = node.enabled;
            copy->line = node.line;
            copy->column = node.column;
            if (node.itemTemplate)
                copy->itemTemplate = copyTree(*node.itemTemplate);
            for (const std::unique_ptr<Node>& child : node.children)
                appendChild(*copy, copyTree(*child));
            if (node.content.form && node.content.fieldPath.empty())
            {
                copy->content.form = std::make_shared<markup::FormDocument>(*node.content.form);
                markup::initializeFormFields(*copy, copy->content.form);
            }
            return copy;
        }
    }

    // Поиск в глубину: сначала сам узел, затем дети по порядку / A depth-first search: the node itself first, then the children in order
    Node* findNode(Node& subtree, const std::string& id) noexcept
    {
        if (subtree.id == id)
            return &subtree;
        for (const std::unique_ptr<Node>& child : subtree.children)
        {
            Node* found = findNode(*child, id);
            if (found != nullptr)
                return found;
        }
        return nullptr;
    }

    /*
    ** Новый узел стоит «грязным» целиком (значения полей по умолчанию), поэтому проход
    ** стилей и компоновка обработают копию, как только она окажется в дереве; начальные
    ** состояния (DISABLED, CHECKED) выставляются заново из enabled и checked.
    **
    ** A new node is entirely "dirty" (the default field values), so the style pass
    ** and the layout process the copy as soon as it gets into the tree; the initial
    ** states (DISABLED, CHECKED) are set anew from enabled and checked.
    */
    std::unique_ptr<Node> cloneTree(const Node& node)
    {
        std::unique_ptr<Node> copy = copyTree(node);

        applyInitialStates(*copy);
        return copy;
    }

    // За участками корневого узла могут идти служебные слои / Runtime layers can follow runs of the root node
    bool hasSpans(const Node& node) noexcept
    {
        return (node.kind == ElementKind::TEXT || node.kind == ElementKind::TEXT_AREA) && !node.children.empty()
            && node.children.front()->kind == ElementKind::SPAN;
    }

    // Склейка текстов детей; меняется ширина текста — нужна компоновка / Joining the children texts; the text width changes — layout is needed
    void joinSpans(Node& node)
    {
        std::string joined;

        for (const std::unique_ptr<Node>& child : node.children)
            if (child->kind == ElementKind::SPAN)
                joined += child->content.text;
        if (node.kind == ElementKind::TEXT_AREA)
        {
            const auto boundaries = gran::text::graphemeBoundaries(joined);
            node.content.history.reset();
            node.content.richFormat.reset();
            node.content.caret = *(std::upper_bound(boundaries.begin(), boundaries.end(), node.content.caret) - 1);
            node.content.anchor = *(std::upper_bound(boundaries.begin(), boundaries.end(), node.content.anchor) - 1);
        }
        node.content.text.swap(joined);
        markDirty(node, DIRTY_LAYOUT | DIRTY_PAINT);
    }
}
