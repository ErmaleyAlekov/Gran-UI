#pragma once

#include "gran/input/input_router.hpp"

namespace gran::input
{
    bool codeSearchCommand(RouterState& state, ui::Node& editor, const std::string& command, const std::string& argument);
    bool codeSearchKey(RouterState& state, const platform::Event& event);
    bool codeSearchButton(RouterState& state, ui::Node& button);
    bool findCodeMatch(ui::Node& editor, bool previous);
    bool replaceCodeMatches(RouterState& state, ui::Node& editor, bool all);
}
