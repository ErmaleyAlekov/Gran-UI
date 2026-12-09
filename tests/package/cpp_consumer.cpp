#include <gran/markup/rich_text.hpp>
#include <gran/ui/node.hpp>

int main()
{
    auto document = gran::markup::importRichTextHtml("<p>Gran UI</p>");
    return document->children.front()->content.text == "Gran UI" ? 0 : 1;
}
