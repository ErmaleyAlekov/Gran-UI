#include "gran/app/internal/app_state.hpp"
#include "gran/input/internal/code_search.hpp"

namespace gran::input
{
    bool InputRouter::codeSearch(ui::Node& editor, const std::string& command, const std::string& argument)
    {
        bool handled = codeSearchCommand(_state, editor, command, argument);
        flushEvents(_state);
        return handled;
    }
}

namespace gran
{
    bool Application::codeSearch(ui::Node& editor, const std::string& command, const std::string& argument)
    {
        auto& win = app::windowOf(*_state, editor);
        if (!editor.content.codeEditor) return false;
        win.changed = true;
        if (win.router) return win.router->codeSearch(editor, command, argument);
        input::RouterState state{};
        state.root = win.document.root.get();
        state.actions = &win;
        state.text = &win;
        state.focus = win.pendingFocus;
        auto handled = input::codeSearchCommand(state, editor, command, argument);
        if (command == "codeShowFind" || command == "codeShowReplace" || command == "codeCloseFind"
            || command == "codeFindNext" || command == "codeFindPrevious")
            win.pendingFocus = state.focus;
        return handled;
    }
}
