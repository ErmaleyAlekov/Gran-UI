#include "gran/markup/rich_text.hpp"

namespace gran::markup
{
    std::string richTextHtml(const ui::Node& editor)
    {
        return richTextHtml(editor, {});
    }

    std::string richTextMarkdown(const ui::Node& editor)
    {
        return richTextMarkdown(editor, {});
    }
}
