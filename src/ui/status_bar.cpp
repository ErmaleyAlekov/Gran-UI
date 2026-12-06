#include "gran/ui/node.hpp"
#include "gran/a11y/access_tree.hpp"

namespace gran::ui
{
    namespace
    {
        // Тексты видимых потомков по порядку через пробел / The visible descendant texts in order by spaces
        void appendStatus(const Node& node, std::string& out)
        {
            std::vector<const Node*> pending;
            for (auto it = node.children.rbegin(); it != node.children.rend(); ++it)
                pending.push_back(it->get());
            while (!pending.empty())
            {
                const Node* child = pending.back();
                pending.pop_back();
                if (!locallyVisible(*child) || isLayer(*child) || child->kind == ElementKind::INFO_BAR || child->kind == ElementKind::SIGNAL_INDICATOR)
                    continue;
                const bool label = !isTextField(*child) && !child->content.password
                    && child->kind != ElementKind::COMBO_BOX && child->kind != ElementKind::WEB_VIEW;
                if (label && !child->content.text.empty() && !out.empty())
                    out += ' ';
                if (label)
                    out += child->content.text;
                for (auto it = child->children.rbegin(); it != child->children.rend(); ++it)
                    pending.push_back(it->get());
            }
        }

        // Скрытие сбрасывает объявление InfoBar, чтобы повторный показ был озвучен.
        // Hiding an InfoBar resets its announcement so showing it again is announced.
        void visitStatus(Node& root, std::vector<Node*>& changed)
        {
            struct Entry { Node* node; bool visible; bool sectionAllowed; };
            std::vector<Entry> pending{{&root, true, true}};
            while (!pending.empty())
            {
                const Entry entry = pending.back();
                pending.pop_back();
                Node& node = *entry.node;
                const bool visible = entry.visible && locallyVisible(node);
                const bool notice = node.kind == ElementKind::INFO_BAR || node.kind == ElementKind::SIGNAL_INDICATOR;
                const bool section = node.kind == ElementKind::STATUS_SECTION;
                if (notice && !visible)
                    node.content.announced.clear();
                if (visible && (notice || (section && entry.sectionAllowed)))
                {
                    std::string text = notice ? a11y::accessibleName(node) : statusText(node);
                    if ((notice || node.content.announcedReady) && text != node.content.announced)
                        changed.push_back(&node);
                    node.content.announced = std::move(text);
                    node.content.announcedReady = true;
                }
                for (auto it = node.children.rbegin(); it != node.children.rend(); ++it)
                    pending.push_back({it->get(), visible, entry.sectionAllowed && !isLayer(node) && !section});
            }
        }
    }

    // Ручка строится движком: роль окна «resize», стиль темы SizeGrip, рисует её сцена / The grip is built by the engine: the window role "resize", the theme style SizeGrip, the scene draws it
    void buildSizeGrip(Node& bar)
    {
        std::unique_ptr<Node> grip = std::make_unique<Node>();

        grip->kind = ElementKind::SIZE_GRIP;
        grip->line = bar.line;
        grip->column = bar.column;
        grip->content.windowRole = platform::WindowRole::RESIZE;
        appendChild(bar, std::move(grip));
    }

    // Подписи потомков секции, как их видит пользователь / The section descendant labels as the user sees them
    std::string statusText(const Node& section)
    {
        std::string text = section.content.text;

        appendStatus(section, text);
        return text;
    }

    // Порядок секций — порядок дерева / The section order is the tree order
    void collectStatusChanges(Node& root, std::vector<Node*>& changed)
    {
        visitStatus(root, changed);
    }
}
