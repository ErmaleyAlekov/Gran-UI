#include "gran/markup/internal/rich_html.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

namespace gran::markup::internal
{
    struct Flow
    {
        ui::Node& parent;
        const RichImportOptions& options;
        ui::Node* paragraph = nullptr;
        bool space = false;
        bool lineStart = true;
        std::string paragraphTag{"p"};
    };

    static ui::Node& createParagraph(Flow& flow)
    {
        auto paragraph = richNode(ui::ElementKind::TEXT_AREA, "p");
        auto meta = std::make_shared<ui::RichBlock>(*paragraph->content.richBlock);
        meta->paragraphTag = flow.paragraphTag;
        paragraph->content.richBlock = std::move(meta);
        paragraph->content.rows = 1;
        return ui::appendChild(flow.parent, std::move(paragraph));
    }

    static void addText(Flow& flow, std::string_view text, const style::PropertySet& font, HtmlWhitespace whitespace)
    {
        std::string part;
        for (std::size_t i = 0; i < text.size(); ++i)
        {
            char ch = text[i];
            if (whitespace == HtmlWhitespace::PreLine && (ch == '\r' || ch == '\n'))
            {
                if (ch == '\r' && i + 1 < text.size() && text[i + 1] == '\n') ++i;
                part += '\n';
                flow.space = false;
                flow.lineStart = true;
                continue;
            }
            if (whitespace != HtmlWhitespace::Preserve && std::string_view(" \r\n\t\f").find(ch) != text.npos)
            {
                flow.space = !flow.lineStart;
                continue;
            }
            if (flow.space) { part += ' '; flow.space = false; }
            part += ch;
            flow.lineStart = ch == '\n' || ch == '\r';
        }
        if (part.empty()) return;
        if (!flow.paragraph)
            flow.paragraph = &createParagraph(flow);
        if (flow.paragraph->children.size() >= UINT16_MAX)
            throw GranException(ErrorCode::LIMIT_EXCEEDED, i18n::format(i18n::Message::TEXT_LAYOUT_LIMIT));
        auto span = richNode(ui::ElementKind::SPAN, {});
        span->declared.base = font;
        span->content.text = std::move(part);
        ui::appendChild(*flow.paragraph, std::move(span));
    }

    static void finishParagraph(Flow& flow)
    {
        if (flow.paragraph) ui::joinSpans(*flow.paragraph);
        flow.paragraph = nullptr;
        flow.lineStart = true;
        flow.space = false;
    }

    static bool containerTag(const std::string& tag)
    {
        return tag == "ul" || tag == "ol" || tag == "li" || tag == "table" || tag == "tr" ||
            tag == "td" || tag == "th";
    }

    static void importNode(const HtmlNode& element, Flow& flow, style::PropertySet font, HtmlWhitespace whitespace)
    {
        const auto& tag = element.tag;
        if (tag.empty()) { addText(flow, element.text, font, whitespace); return; }
        if (tag == "head" || tag == "style" || tag == "script" || tag == "title" || tag == "template") return;
        if (tag == "br") { flow.space = false; addText(flow, "\n", font, HtmlWhitespace::Preserve); return; }
        if (tag == "img") { finishParagraph(flow); ui::appendChild(flow.parent, richImage(element, flow.options)); return; }
        if (tag == "pre") whitespace = HtmlWhitespace::Preserve;
        applyHtmlStyle(element, font, whitespace);
        bool container = containerTag(tag);
        bool block = container || tag == "p" || tag == "div" || tag == "pre" || tag == "blockquote" ||
            (tag.size() == 2 && tag[0] == 'h' && tag[1] >= '1' && tag[1] <= '6');
        if (!block)
        {
            for (const auto& child : element.children) importNode(child, flow, font, whitespace);
            return;
        }
        finishParagraph(flow);
        auto* parent = &flow.parent;
        if (container)
        {
            auto node = richNode(tag == "table" ? ui::ElementKind::GRID : ui::ElementKind::STACK, tag);
            auto info = std::make_shared<ui::RichBlock>(*node->content.richBlock);
            info->start = htmlInteger(element, "start", 1, 1000000);
            info->columnSpan = htmlInteger(element, "colspan", 1, 1024);
            info->rowSpan = htmlInteger(element, "rowspan", 1, 1024);
            node->content.richBlock = std::move(info);
            parent = &ui::appendChild(*parent, std::move(node));
        }
        Flow nested{*parent, flow.options};
        if (!container && tag != "div") nested.paragraphTag = tag;
        auto before = parent->children.size();
        for (const auto& child : element.children) importNode(child, nested, font, whitespace);
        finishParagraph(nested);
        if (before == parent->children.size() && (tag == "p" || tag == "pre" || tag == "td" || tag == "th" || tag == "li"))
        {
            auto& empty = createParagraph(nested);
            ui::appendChild(empty, richNode(ui::ElementKind::SPAN, {}));
        }
        if (container) finishRichBlocks(*parent);
    }
}

namespace gran::markup
{
    std::unique_ptr<ui::Node> importRichTextHtml(std::string_view html, const RichImportOptions& options)
    {
        auto document = internal::parseRichHtml(html);
        auto root = internal::richNode(ui::ElementKind::STACK, "document");
        internal::Flow flow{*root, options};
        for (const auto& item : document.children) internal::importNode(item, flow, {}, internal::HtmlWhitespace::Collapse);
        internal::finishParagraph(flow);
        if (root->children.empty())
        {
            auto& empty = internal::createParagraph(flow);
            ui::appendChild(empty, internal::richNode(ui::ElementKind::SPAN, {}));
        }
        return root;
    }
}
