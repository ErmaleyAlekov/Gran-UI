#include "gran/input/input_router.hpp"

namespace gran::input
{
    bool activateWizardButton(RouterState& state, ui::Node& button)
    {
        using Part = ui::WizardPart;
        const auto part = button.content.wizardPart;
        if (part != Part::BACK && part != Part::NEXT && part != Part::CANCEL)
            return false;
        if (!button.parent || !button.parent->parent) return false;
        auto& dialog = *button.parent->parent;
        if (dialog.content.wizardPart != Part::DIALOG) return false;
        const auto selected = dialog.content.option;
        ui::refreshWizard(dialog);
        if (part != Part::CANCEL && (!button.enabled || selected != dialog.content.option)) return true;
        auto* page = ui::adjacentWizardPage(dialog, part == Part::NEXT);
        if (part == Part::CANCEL || (part == Part::NEXT && !page))
        {
            closeLayer(state, dialog);
            if (part == Part::NEXT && !dialog.content.onSubmit.empty())
                state.actions->action(dialog.content.onSubmit, dialog);
            return true;
        }
        if (!page || !ui::selectWizardPage(dialog, page->id)) return true;
        ui::Node* target = nextFocusable(*page, nullptr, false);
        if (!target) target = nextFocusable(dialog, nullptr, false);
        clearSelection(state);
        changeFocus(state, target);
        if (target && ui::isTextField(*target)) state.selection = target;
        if (!dialog.content.onChange.empty()) state.actions->action(dialog.content.onChange, dialog);
        return true;
    }
}
