#include "gran/ui/node.hpp"
#include "gran/core/i18n.hpp"
#include "gran/style/property.hpp"

namespace gran::ui
{
    namespace
    {
        void addWizardButton(Node& footer, WizardPart part, i18n::Message label)
        {
            auto button = std::make_unique<Node>();
            button->kind = ElementKind::BUTTON;
            button->content.wizardPart = part;
            button->content.text = i18n::format(label);
            appendChild(footer, std::move(button));
        }
    }

    void buildWizard(Node& dialog)
    {
        dialog.content.wizardPart = WizardPart::DIALOG;
        auto footer = std::make_unique<Node>();
        footer->kind = ElementKind::STACK;
        footer->content.wizardPart = WizardPart::FOOTER;
        style::setDeclaration(footer->declared.base, style::PropertyId::ORIENTATION, static_cast<int>(style::Orientation::HORIZONTAL));
        style::setDeclaration(footer->declared.base, style::PropertyId::SPACING, 8.0f);
        addWizardButton(*footer, WizardPart::BACK, i18n::Message::WIZARD_BACK);
        addWizardButton(*footer, WizardPart::NEXT, i18n::Message::WIZARD_NEXT);
        addWizardButton(*footer, WizardPart::CANCEL, i18n::Message::WIZARD_CANCEL);
        appendChild(dialog, std::move(footer));
        refreshWizard(dialog);
    }
}
