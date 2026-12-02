#include "gran/markup/form.hpp"
#include "gran/core/i18n.hpp"
#include "gran/ui/node.hpp"

namespace gran::markup
{
    // Ближайшая форма владеет своим документом, вложенные формы независимы.
    // The nearest form owns the backing document. Nested forms are independent.
    void initializeFormFields(ui::Node& root, const std::shared_ptr<FormDocument>& form)
    {
        if (!root.content.fieldPath.empty())
        {
            root.content.form = form;
            root.content.text = form->value(root.content.fieldPath);
            validateFormField(root);
        }
        for (const auto& child : root.children)
            if (!child->content.form || !child->content.fieldPath.empty()) initializeFormFields(*child, form);
    }

    // Черновик остаётся в поле; рядом выводится причина отказа схемы.
    // Keep the draft in the field and display a schema rejection beside it.
    void validateFormField(ui::Node& field)
    {
        auto& content = field.content;
        if (!content.form || content.fieldPath.empty() || !field.parent) return;
        std::string error;
        if (content.relevant)
            error = content.required && content.text.empty() ? i18n::format(i18n::Message::FORM_REQUIRED)
                : content.form->update(content.fieldPath, content.text);
        const auto& siblings = field.parent->children;
        for (std::size_t i = 1; i < siblings.size(); ++i)
        {
            if (siblings[i - 1].get() != &field || !siblings[i]->content.fieldMessage) continue;
            if (i == 1 && siblings.size() == 2)
            {
                field.parent->visible = content.relevant;
                ui::markDirty(*field.parent, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            }
            siblings[i]->content.text = error;
            siblings[i]->visible = !error.empty();
            ui::markDirty(*siblings[i], ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            break;
        }
    }
}
