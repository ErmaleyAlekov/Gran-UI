#include "gran/ui/node.hpp"
#include "gran/core/i18n.hpp"

namespace gran::ui
{
    namespace
    {
        bool available(const Node& page) noexcept
        {
            return page.content.wizardPart == WizardPart::PAGE && page.visible && page.enabled && page.content.relevant;
        }

        void updateFooter(Node& dialog, Node& footer)
        {
            Node* previous = adjacentWizardPage(dialog, false);
            Node* next = adjacentWizardPage(dialog, true);
            for (auto& button : footer.children)
            {
                if (button->content.wizardPart == WizardPart::BACK) setEnabled(*button, previous != nullptr);
                if (button->content.wizardPart != WizardPart::NEXT) continue;
                setEnabled(*button, !dialog.content.option.empty());
                const auto label = next ? i18n::Message::WIZARD_NEXT : i18n::Message::WIZARD_FINISH;
                const std::string text = i18n::format(label);
                if (text == button->content.text) continue;
                button->content.text = text;
                markDirty(*button, DIRTY_LAYOUT | DIRTY_PAINT);
            }
        }
    }

    // Переход через доступные страницы в порядке документа.
    // Traverse available pages in document order.
    Node* adjacentWizardPage(Node& dialog, bool forward) noexcept
    {
        Node* previous = nullptr;
        bool passed = false;
        for (auto& page : dialog.children)
        {
            if (!available(*page)) continue;
            if (passed) return page.get();
            if (page->id == dialog.content.option)
            {
                if (!forward) return previous;
                passed = true;
            }
            previous = page.get();
        }
        return nullptr;
    }

    void refreshWizard(Node& dialog)
    {
        Node* first = nullptr;
        Node* footer = nullptr;
        bool found = false;
        for (auto& page : dialog.children)
        {
            if (page->content.wizardPart == WizardPart::FOOTER) footer = page.get();
            if (!available(*page)) continue;
            if (!first) first = page.get();
            if (page->id == dialog.content.option) found = true;
        }
        if (!found && (first || !dialog.content.option.empty()))
        {
            dialog.content.option = first ? first->id : std::string();
            markDirty(dialog, DIRTY_LAYOUT | DIRTY_PAINT);
        }
        if (footer) updateFooter(dialog, *footer);
    }

    bool selectWizardPage(Node& dialog, const std::string& id)
    {
        if (dialog.content.wizardPart != WizardPart::DIALOG || dialog.content.option == id)
            return false;
        for (auto& page : dialog.children)
        {
            if (page->id != id || !available(*page)) continue;
            dialog.content.option = id;
            markDirty(dialog, DIRTY_LAYOUT | DIRTY_PAINT);
            refreshWizard(dialog);
            return true;
        }
        return false;
    }
}
