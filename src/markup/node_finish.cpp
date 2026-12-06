#include "gran/markup/internal/build_context.hpp"
#include "gran/ui/picker.hpp"

#include "beresta.hpp"

namespace gran::markup::internal
{
    namespace
    {
        // Пункт меню или строки меню (не ComboBox): только у них «_» в подписи — буква доступа
        // An item of a menu or a menu bar (not a ComboBox): only for them "_" in the label is the access letter
        bool inMenu(const beresta::Element& element) noexcept
        {
            const beresta::ContainerNode* parent = element.getParent();

            if (parent == nullptr || parent->getType() != beresta::NodeType::ELEMENT)
                return false;
            std::string_view name = static_cast<const beresta::Element*>(parent)->getLocalName();
            return name == "Popup" || name == "MenuBar";
        }
    }

    // Узлы, которые движок достраивает сам, получают свои части здесь, когда дети уже построены / The nodes the engine finishes itself get their parts here, when the children are already built
    void finishNode(const beresta::Element& element, ui::Node& node)
    {
        const auto tag = element.getLocalName();
        if (tag == "WizardPage") node.content.wizardPart = ui::WizardPart::PAGE;
        if (tag == "Wizard") ui::buildWizard(node);
        if (tag == "TagBox")
        {
            node.content.tagBox = true;
            style::setDeclaration(node.declared.base, style::PropertyId::ORIENTATION, static_cast<int>(style::Orientation::HORIZONTAL));
            style::setDeclaration(node.declared.base, style::PropertyId::WRAP, true);
            style::setDeclaration(node.declared.base, style::PropertyId::SPACING, 6.0f);
            ui::setTags(node, node.content.text);
        }
        if (tag == "DatePicker") node.content.picker = ui::PickerKind::DATE;
        if (tag == "Calendar") node.content.picker = ui::PickerKind::CALENDAR;
        if (tag == "TimePicker") node.content.picker = ui::PickerKind::TIME;
        if (tag == "ColorPicker") node.content.picker = ui::PickerKind::COLOR;
        if (node.content.picker != ui::PickerKind::NONE) ui::buildPicker(node);
        if (element.getLocalName() == "PasswordBox")
            node.content.password = true;
        node.content.searchField = element.getLocalName() == "SearchBox";
        if (element.getLocalName() == "RangeSlider")
        {
            node.content.rangeSlider = true;
            if (element.getAttribute("upper").value_or("").find('{') == 0) node.content.upperValue = node.content.maximum;
            if (!element.hasAttribute("value")) node.content.value = node.content.minimum;
        }
        if (node.kind == ui::ElementKind::MENU_ITEM && inMenu(element))
            ui::takeMnemonic(node);
        if (node.kind == ui::ElementKind::NUMBER_BOX)
        {
            if (node.content.step == 0.0f)
                node.content.step = 1.0f;
            ui::setNumberBoxValue(node, node.content.value);
        }
        if (node.kind == ui::ElementKind::TABS)
            ui::syncTabs(node);
        if (node.kind == ui::ElementKind::TOOL_BAR)
            ui::buildToolBarMore(node);
        if (node.kind == ui::ElementKind::STATUS_BAR && node.content.sizeGrip)
            ui::buildSizeGrip(node);
        if (node.kind == ui::ElementKind::SPLITTER)
            ui::buildSplitterHandle(node);
        if (node.kind == ui::ElementKind::DOCK_HOST)
            ui::buildDockParts(node);
    }
}
