#ifndef GRAN_MARKUP_RICH_TEXT_HPP
#define GRAN_MARKUP_RICH_TEXT_HPP

#include <string>
#include <memory>
#include <string_view>
#include "gran/ui/node.hpp"

namespace gran::ui { struct Node; }

namespace gran::markup
{
    // Текущие участки после применения стилей / Current runs after style resolution
    std::string richTextHtml(const ui::Node& editor);
    std::string richTextMarkdown(const ui::Node& editor);
    std::string richTextHtml(const ui::Node& editor, const std::string& destinationDirectory);
    std::string richTextMarkdown(const ui::Node& editor, const std::string& destinationDirectory);

    // Готовое дерево для Application::append. Действие запрашивает сетевое изображение только после клика.
    // A detached tree for Application::append. The action requests a remote image only after a click.
    struct RichImportOptions
    {
        std::string baseDirectory;
        std::string requestImageAction;
    };
    std::unique_ptr<ui::Node> importRichTextHtml(std::string_view html, const RichImportOptions& options = {});
    std::unique_ptr<ui::Node> importRichTextMarkdown(std::string_view markdown, const RichImportOptions& options = {});
}

#endif
