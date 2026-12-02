#include "gran/ui/picker.hpp"
#include <set>
#include <string_view>

namespace gran::ui
{
    namespace
    {
        std::string trimTag(std::string_view tag)
        {
            const auto begin = tag.find_first_not_of(" \t\r\n");
            if (begin == tag.npos) return {};
            return std::string(tag.substr(begin, tag.find_last_not_of(" \t\r\n") - begin + 1));
        }

        Node& tagPart(Node& owner, std::size_t index, ElementKind kind)
        {
            if (index < owner.children.size() && owner.children[index]->kind == kind) return *owner.children[index];
            auto part = std::make_unique<Node>();
            part->kind = kind;
            return insertChild(owner, index, std::move(part));
        }
    }

    // Повторно используем кнопки: обработчик удаления может выполняться на этой кнопке.
    // Reuse buttons: a removal handler can be running on the button itself.
    void setTags(Node& control, const std::string& values)
    {
        auto& input = tagPart(control, 0, ElementKind::INPUT);
        input.content.placeholder = control.content.placeholder;
        input.content.accessibleName = control.content.accessibleName;
        std::string joined;
        std::set<std::string> unique;
        std::size_t count = 1, start = 0;
        while (start < values.size())
        {
            const auto end = values.find(',', start);
            auto tag = trimTag(std::string_view(values).substr(start, end == values.npos ? end : end - start));
            if (!tag.empty() && unique.insert(tag).second)
            {
                auto& button = tagPart(control, count++, ElementKind::BUTTON);
                button.visible = true;
                button.content.option = tag;
                button.content.text = tag + " ×";
                markDirty(button, DIRTY_LAYOUT | DIRTY_PAINT);
                joined += (joined.empty() ? "" : ",") + tag;
            }
            if (end == values.npos) break;
            start = end + 1;
        }
        for (; count < control.children.size() && control.children[count]->kind == ElementKind::BUTTON; ++count)
            control.children[count]->visible = false;
        control.content.option = joined;
        control.content.text.clear();
        markDirty(control, DIRTY_LAYOUT | DIRTY_PAINT);
    }

    bool editTag(Node& control, Node& part)
    {
        auto before = control.content.option;
        std::string values;
        if (part.kind == ElementKind::INPUT)
        {
            values = before + "," + part.content.text;
            part.content.text.clear();
            part.content.caret = part.content.anchor = 0;
            part.content.history.reset();
            markDirty(part, DIRTY_LAYOUT | DIRTY_PAINT);
        }
        else
            for (const auto& button : control.children)
                if (button.get() != &part && button->visible && button->kind == ElementKind::BUTTON)
                    values += "," + button->content.option;
        setTags(control, values);
        return before != control.content.option;
    }
}
