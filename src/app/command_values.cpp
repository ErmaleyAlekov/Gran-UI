#include "gran/app/commands.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/style/value_parsers.hpp"
#include "gran/markup/form.hpp"
#include "gran/ui/picker.hpp"
#include <algorithm>

namespace gran::app
{
    // Только явные логические значения; опечатки не превращаются в false.
    // Only explicit boolean values; typos do not silently become false.
    static bool booleanValue(const std::string& value)
    {
        if (value == "true" || value == "1")
            return true;
        if (value == "false" || value == "0")
            return false;
        throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CAPI_ARGUMENT));
    }

    // Узел ищется заново: удаление и reload не оставляют внешних висячих указателей.
    // Resolve the node again: removal and reload leave no external dangling pointers.
    ui::Node& requireNode(Application& app, const std::string& id)
    {
        ui::Node* node = app.find(id);
        if (id.empty() || node == nullptr)
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CAPI_NODE, {id}));
        return *node;
    }

    // Текст полей сохраняет границы каретки и выделения в новом содержимом; значение из кода сбрасывает историю правок поля.
    // Field text keeps caret and selection bounds inside the new content; a value from code resets the field edit history.
    static void writeText(ui::Node& node, const std::string& value)
    {
        if (node.content.codeEditor && node.content.text != value) node.content.codeDocument = {};
        std::string replacement = value;
        if (node.kind == ui::ElementKind::TEXT_AREA && ui::hasSpans(node) && replacement != node.content.text)
        {
            node.children.front()->content.text = replacement;
            node.content.richFormat.reset();
            for (std::size_t i = 1; i < node.children.size(); ++i)
                if (node.children[i]->kind == ui::ElementKind::SPAN)
                    node.children[i]->content.text.clear();
        }
        node.content.text.swap(replacement);
        if (node.kind == ui::ElementKind::SPAN && node.parent && ui::hasSpans(*node.parent))
        {
            try { ui::joinSpans(*node.parent); }
            catch (...) { node.content.text.swap(replacement); throw; }
        }
        node.content.history.reset();
        node.content.caret = node.content.text.size();
        node.content.anchor = node.content.caret;
        if (node.content.editableCombo) ui::syncComboText(node);
        if (node.content.form) markup::validateFormField(node);
        ui::markDirty(node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
    }

    // Типизированные операции используют существующие правила виджетов и групп.
    // Typed operations reuse existing widget and group rules.
    void writeProperty(Application& app, ui::Node& node, const std::string& property, const std::string& value)
    {
        if (property == "text")
            writeText(node, value);
        else if (property == "upper" && node.content.rangeSlider)
        {
            node.content.upperValue = std::clamp(style::parseNumber(value), node.content.value, node.content.maximum);
            ui::markDirty(node, ui::DIRTY_PAINT);
        }
        else if (property == "option" && node.content.tagBox)
            ui::setTags(node, value);
        else if (property == "option" && node.content.picker == ui::PickerKind::CALENDAR)
        {
            node.content.text = node.content.option = value;
            node.content.pickerMonth = 0;
            ui::refreshCalendar(node);
        }
        else if (property == "style")
            app.setStyle(node, value);
        else if (property == "checked")
            app.setChecked(node, booleanValue(value));
        else if (property == "value")
            app.setValue(node, style::parseNumber(value));
        else if (property == "enabled")
            ui::setEnabled(node, booleanValue(value));
        else if (property == "visible")
        {
            node.visible = booleanValue(value);
            ui::markDirty(node, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        }
        else if (property == "option" && node.kind == ui::ElementKind::TABS)
            app.selectTab(node, value);
        else if (property == "option")
            app.selectOption(node, value);
        else
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CAPI_PROPERTY, {property}));
    }
}
