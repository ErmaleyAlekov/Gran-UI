#include "gran/input/internal/code_search.hpp"
#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/text_history.hpp"

namespace gran::input
{
    namespace
    {
        void setField(ui::Node& input, const std::string& value)
        {
            if (input.content.text == value) return;
            input.content.text = value;
            input.content.caret = input.content.anchor = value.size();
            input.content.history.reset();
            ui::markDirty(input, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        }

        void show(RouterState& state, ui::Node& editor, bool replace)
        {
            auto* query = ui::searchField(editor, ui::SearchPart::QUERY);
            const bool opening = !query->visible;
            if (opening && editor.content.caret != editor.content.anchor)
            {
                const auto& field = editor.content;
                std::size_t low = 0, high = 0;
                if (internal::selectionRange(field, low, high)) setField(*query, field.text.substr(low, high - low));
            }
            ui::showSearchFields(editor, true, replace);
            if (opening && !editor.content.codeMatch.version && !query->content.text.empty())
                findCodeMatch(editor, false);
            changeFocus(state, query);
            query->content.anchor = 0;
            query->content.caret = query->content.text.size();
        }
    }

    bool codeSearchCommand(RouterState& state, ui::Node& editor, const std::string& command, const std::string& argument)
    {
        if (!editor.content.codeEditor) return false;
        ui::ensureSearchFields(editor);
        auto* query = ui::searchField(editor, ui::SearchPart::QUERY);
        auto* replacement = ui::searchField(editor, ui::SearchPart::REPLACEMENT);
        if (command == "codeShowFind" || command == "codeShowReplace") show(state, editor, command == "codeShowReplace");
        else if (command == "codeCloseFind")
        {
            ui::showSearchFields(editor, false, false);
            changeFocus(state, &editor);
        }
        else if (command == "codeSetQuery")
        {
            setField(*query, argument);
            if (editor.content.codeMatch.version)
                editor.content.caret = internal::floorBoundary(editor.content.text, editor.content.codeMatch.begin);
            editor.content.codeMatch = {};
            if (query->visible) findCodeMatch(editor, false);
        }
        else if (command == "codeSetReplacement") setField(*replacement, argument);
        else if (command == "codeFindNext" || command == "codeFindPrevious")
        {
            if (!query->visible) changeFocus(state, &editor);
            else if (state.focus != &editor && (!state.focus || state.focus->parent != &editor)) changeFocus(state, query);
            findCodeMatch(editor, command == "codeFindPrevious");
        }
        else if (command == "codeReplace" || command == "codeReplaceAll")
            replaceCodeMatches(state, editor, command == "codeReplaceAll");
        else return false;
        return true;
    }

    bool codeSearchButton(RouterState& state, ui::Node& button)
    {
        if (!button.parent || !button.parent->content.codeEditor || button.kind != ui::ElementKind::BUTTON) return false;
        switch (button.content.searchPart)
        {
            case ui::SearchPart::PREVIOUS: return codeSearchCommand(state, *button.parent, "codeFindPrevious", {});
            case ui::SearchPart::NEXT: return codeSearchCommand(state, *button.parent, "codeFindNext", {});
            case ui::SearchPart::REPLACE: return codeSearchCommand(state, *button.parent, "codeReplace", {});
            case ui::SearchPart::ALL: return codeSearchCommand(state, *button.parent, "codeReplaceAll", {});
            case ui::SearchPart::CLOSE: return codeSearchCommand(state, *button.parent, "codeCloseFind", {});
            default: return false;
        }
    }

    bool codeSearchKey(RouterState& state, const platform::Event& event)
    {
        auto* focus = state.focus;
        if (!focus) return false;
        auto* editor = focus->content.codeEditor ? focus : focus->parent;
        if (!editor || !editor->content.codeEditor) return false;
        using K = platform::Key;
        if (event.modifiers == platform::MODIFIER_CONTROL && (event.key == K::F || event.key == K::H))
            return codeSearchCommand(state, *editor, event.key == K::F ? "codeShowFind" : "codeShowReplace", {});
        auto* query = ui::searchField(*editor, ui::SearchPart::QUERY);
        if (query && query->visible && event.key == K::ESCAPE) return codeSearchCommand(state, *editor, "codeCloseFind", {});
        if ((event.key == K::F3 || (focus == query && event.key == K::ENTER)) &&
            (event.modifiers == 0 || event.modifiers == platform::MODIFIER_SHIFT))
            return codeSearchCommand(state, *editor, event.modifiers ? "codeFindPrevious" : "codeFindNext", {});
        if (focus->content.searchPart == ui::SearchPart::REPLACEMENT && event.key == K::ENTER)
            return codeSearchCommand(state, *editor, "codeReplace", {});
        return false;
    }
}
