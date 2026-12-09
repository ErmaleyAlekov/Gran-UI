#ifndef GRAN_UI_RICH_BLOCK_HPP
#define GRAN_UI_RICH_BLOCK_HPP

#include <string>

namespace gran::ui
{
    struct RichBlock
    {
        std::string tag;
        std::string source;
        std::string alt;
        std::string paragraphTag;
        int start = 1;
        int row = 0;
        int rows = 0;
        int columnSpan = 1;
        int rowSpan = 1;
    };
}

#endif
