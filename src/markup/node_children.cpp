#include "gran/markup/internal/components.hpp"

#include "beresta.hpp"

namespace gran::markup::internal
{
    // Поле с сообщением занимает одну ячейку Grid или единственное место ребёнка Scroll.
    // The field and its message occupy a single grid cell or the single child slot of a scroll view.
    std::unique_ptr<ui::Node> buildUiChild(const beresta::Element& element, BuildContext& context)
    {
        auto input = buildNode(element, context);
        if (input->content.fieldPath.empty())
            return input;
        using P = style::PropertyId;
        auto group = std::make_unique<ui::Node>();
        group->kind = ui::ElementKind::STACK;
        auto& properties = input->declared.base;
        for (auto it = properties.begin(); it != properties.end();)
        {
            const auto id = it->first;
            if (id == P::MARGIN || (id >= P::GROW && id <= P::Z_INDEX))
            {
                group->declared.base.push_back(*it);
                it = properties.erase(it);
            }
            else ++it;
        }
        ui::appendChild(*group, std::move(input));
        auto message = std::make_unique<ui::Node>();
        message->kind = ui::ElementKind::TEXT;
        message->content.fieldMessage = true;
        message->visible = false;
        ui::appendChild(*group, std::move(message));
        return group;
    }

    // Перебор видов по их именам (видов немного, поиск только при загрузке) / Walking the kinds by their names (there are few kinds, the lookup happens only at load time)
    bool elementKind(std::string_view name, ui::ElementKind& kind) noexcept
    {
        if (name == "CodeEditor" || name == "RichTextEditor")
        {
            kind = ui::ElementKind::TEXT_AREA;
            return true;
        }
        if (name == "DatePicker" || name == "TimePicker" || name == "ColorPicker" || name == "Calendar")
        {
            kind = name == "Calendar" ? ui::ElementKind::GRID : ui::ElementKind::COMBO_BOX;
            return true;
        }
        if (name == "Wizard" || name == "WizardPage")
        {
            kind = name == "Wizard" ? ui::ElementKind::DIALOG : ui::ElementKind::STACK;
            return true;
        }
        if (name == "RangeSlider")
        {
            kind = ui::ElementKind::SLIDER;
            return true;
        }
        if (name == "Form" || name == "Field" || name == "SearchBox" || name == "PasswordBox" || name == "TagBox")
        {
            kind = name == "Form" || name == "TagBox" ? ui::ElementKind::STACK : ui::ElementKind::INPUT;
            return true;
        }
        for (int index = 0; index <= static_cast<int>(ui::LAST_ELEMENT_KIND); ++index)
        {
            if (index > static_cast<int>(ui::LAST_MARKUP_KIND) && index < static_cast<int>(ui::ElementKind::INFO_BAR))
                continue;
            if (name == ui::elementName(static_cast<ui::ElementKind>(index)))
            {
                kind = static_cast<ui::ElementKind>(index);
                return true;
            }
        }
        return false;
    }

    // Пространство имён без префикса тоже в счёт: xmlns="urn:…" делает элементы экземплярами / A namespace without a prefix counts too: xmlns="urn:…" makes the elements instances
    bool isComponentInstance(const beresta::Element& element)
    {
        std::optional<std::string> namespaceUri = element.getNamespaceURI();

        return namespaceUri.has_value() && !namespaceUri->empty();
    }

    // <Slot> тела компонента, а не экземпляр компонента с именем Slot / A component body <Slot>, not an instance of a component named Slot
    bool isSlotElement(const beresta::Element& element)
    {
        return element.getLocalName() == "Slot" && !isComponentInstance(element);
    }

    // У элемента интерфейса нет пространства имён: <c:Button> — это экземпляр компонента Button, а не кнопка
    // A UI element has no namespace: <c:Button> is an instance of the Button component, not a button
    bool isUiElement(const beresta::Element& element)
    {
        ui::ElementKind kind = ui::ElementKind::BOX;

        if (isComponentInstance(element))
            return true;
        return elementKind(element.getLocalName(), kind);
    }

    /*
    ** <ItemTemplate> содержит ровно один элемент (проверила схема); он строится как обычный
    ** узел, но остаётся вне дерева — образцом, с которого привязка снимает копии на каждую запись.
    ** Состояния (Hover, Pressed...) и прочие дети, не являющиеся элементами, пропускаются.
    **
    ** <ItemTemplate> holds exactly one element (the schema has checked it); it is built as an ordinary
    ** node but stays outside the tree — a sample the binding copies for every record.
    ** States (Hover, Pressed...) and other children that are not elements are skipped.
    ** <Slot> тела компонента не даёт узла: на его место встают дети экземпляра.
    ** A component body <Slot> gives no node: the instance children take its place.
    */
    void buildChildren(const beresta::Element& element, ui::Node& node, BuildContext& context)
    {
        for (const beresta::Element* child = firstElementChild(element); child != nullptr;
             child = nextElementSibling(*child))
        {
            if (isSlotElement(*child))
                buildSlot(*child, node, context);
            else if (isUiElement(*child))
                ui::appendChild(node, buildUiChild(*child, context));
            else if (child->getLocalName() == "ItemTemplate")
                node.itemTemplate = buildNode(*firstElementChild(*child), context);
        }
    }
}
