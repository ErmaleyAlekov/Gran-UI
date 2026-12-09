#include "gran/markup/internal/rich_html.hpp"
#include "gran/utils/file_system.hpp"
#include <algorithm>

namespace gran::markup::internal
{
    static std::string attr(const HtmlNode& image, const char* name)
    {
        auto it = image.attributes.find(name);
        return it == image.attributes.end() ? std::string{} : it->second;
    }

    std::unique_ptr<ui::Node> richImage(const HtmlNode& element, const RichImportOptions& options)
    {
        auto info = std::make_shared<ui::RichBlock>();
        info->tag = "img";
        info->alt = attr(element, "alt");
        info->source = std::string(htmlTrim(attr(element, "src")));
        auto path = htmlLower(info->source);
        std::replace(path.begin(), path.end(), '\\', '/');
        bool remote = path.rfind("https://", 0) == 0 || path.rfind("http://", 0) == 0;
        bool disk = path.size() >= 3 && path[0] >= 'a' && path[0] <= 'z' && path.substr(1, 2) == ":/";
        bool local = !path.empty() && path.rfind("//", 0) != 0 && (path.find(':') == path.npos || disk || path.rfind("res:/", 0) == 0);
        auto node = richNode(local ? ui::ElementKind::IMAGE : remote && !options.requestImageAction.empty()
            ? ui::ElementKind::BUTTON : ui::ElementKind::TEXT, {});
        if (local) node->content.source = fs::joinPath(options.baseDirectory, info->source);
        if (remote) node->content.onClick = options.requestImageAction;
        node->content.text = info->alt.empty() ? info->source : info->alt;
        node->content.tooltip = info->alt;
        node->content.richBlock = std::move(info);
        return node;
    }
}
