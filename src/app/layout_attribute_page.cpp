#include "gran/app/internal/layout_panel.hpp"
#include "gran/app/commands.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/markup/customization.hpp"

namespace gran::app::panel
{
    using Right = markup::Customization;

    // Область правки — исходный элемент документа этого окна.
    // Limit edits to authored elements in this window's document.
    void attributePage(Element& tabs, const AppWindow& win, const ui::Node& target)
    {
        const auto* element = target.domElement;
        if (!element || element->getOwnerDocument() != win.document.dom.get()) return;
        if (!markup::permitsCustomization(*element, Right::ATTRIBUTES)
            && !markup::permitsCustomization(*element, Right::STYLE)) return;
        auto& rows = page(tabs, Message::ATTRIBUTE_TAB);
        field(rows, "layout-attribute-name", Message::ATTRIBUTE_NAME, false).setAttribute("value", "width");
        button(rows, "attributeRead", Message::ATTRIBUTE_READ);
        field(rows, "layout-attribute-value", Message::LAYOUT_VALUE, false);
        button(rows, "attributeSet", Message::LAYOUT_APPLY);
        button(rows, "attributeRemove", Message::ATTRIBUTE_REMOVE);
    }

    // Общее разрешение задаёт автор; обычное право style допускает только свойства оформления.
    // The author grants general editing; the style permission covers only style properties.
    static ui::Node& resolveTarget(AppWindow& win, const std::string& name, bool binding, bool writing)
    {
        auto* target = findInspectionNode(*win.document.root, win.inspectedNode);
        const auto* element = target ? target->domElement : nullptr;
        if (element && element->getOwnerDocument() == win.document.dom.get() && !name.empty()
            && !(target->content.password && (name == "value" || name == "text" || (writing && name == "password"))))
        {
            if (markup::permitsCustomization(*element, Right::ATTRIBUTES)) return *target;
            if (!binding && style::findProperty(name) && markup::permitsCustomization(*element, Right::STYLE))
                return *target;
        }
        throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::OVERLAY_DENIED, {name}));
    }

    // Отсутствующий атрибут отличается от явно заданной пустой строки.
    // Distinguish an absent attribute from an explicitly empty string.
    static void showValue(Application& app, ui::Node& dialog, ui::Node& field, const std::optional<std::string>& current)
    {
        writeProperty(app, field, "text", current.value_or(""));
        auto status = Message::ATTRIBUTE_PRESENT;
        if (!current) status = Message::ATTRIBUTE_ABSENT;
        else if (current->empty()) status = Message::ATTRIBUTE_EMPTY;
        writeProperty(app, *ui::findNode(dialog, "feedback"), "text", i18n::format(status));
    }

    // Штатный API валидирует весь документ и восстанавливает атрибуты после ошибки.
    // The live markup API validates the document and rolls back invalid attributes.
    void attributeAction(AppWindow& win, ui::Node& dialog, const std::string& action)
    {
        auto* field = ui::findNode(dialog, "layout-attribute-value");
        if (!field) return;
        const auto name = value(dialog, "layout-attribute-name");
        const auto input = field->content.text;
        const bool binding = action == "attributeSet" && input.find_first_of("{}$") != std::string::npos;
        auto& target = resolveTarget(win, name, binding, action != "attributeRead");
        auto& app = *win.shared.owner;
        if (action == "attributeSet") app.setMarkupAttribute(target, name, input);
        if (action == "attributeRemove") app.removeMarkupAttribute(target, name);
        win.inspectedNode = target.serial;
        if (action != "attributeRead" && (name == "id" || name == "customizable"))
        {
            win.shared.editSelection = target.id;
            return closeLayoutInspector(win);
        }
        showValue(app, dialog, *field, app.markupAttribute(target, name));
    }
}
