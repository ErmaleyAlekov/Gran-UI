#include "gran/markup/rich_text.hpp"
#include "gran/markup/internal/rich_text_write.hpp"
#include "gran/ui/rich_format.hpp"
#include "gran/ui/rich_block.hpp"
#include "gran/utils/utf8.hpp"

namespace gran::markup::internal
{
    std::string htmlEscape(std::string_view text)
    {
        std::string out;
        for (char ch : text)
        {
            if (ch == '&') out += "&amp;";
            else if (ch == '<') out += "&lt;";
            else if (ch == '>') out += "&gt;";
            else if (ch == '"') out += "&quot;";
            else if (ch == '\n') out += "&#10;";
            else if (ch == '\r') out += "&#13;";
            else out += ch;
        }
        return out;
    }
}

namespace gran::markup
{
    static bool wordEdge(std::string_view text, std::size_t position) noexcept
    {
        while (position && (static_cast<unsigned char>(text[position]) & 0xc0) == 0x80)
            --position;
        const auto ch = decodeUtf8(text, position);
        return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')
            || (ch >= 0x0400 && ch <= 0x0481) || (ch >= 0x048a && ch <= 0x052f);
    }

    static std::string cssFor(const ui::StyledRun& run, const style::ComputedStyle& base)
    {
        auto style = run.span->computed;
        style.fontWeight = run.weight;
        style.fontStyle = run.italic;
        return internal::runCss(style, base);
    }

    std::string richTextHtml(const ui::Node& editor, const std::string& destination)
    {
        if (editor.content.richBlock && editor.content.richBlock->tag != "p")
            return internal::richBlockHtml(editor, destination);
        const auto& block = editor.content.richBlock;
        const auto tag = block && !block->paragraphTag.empty() ? block->paragraphTag : std::string("div");
        std::string out = "<" + tag + " style=\"white-space:pre-wrap\">";
        const auto& base = editor.computed;
        for (const auto& run : ui::styledRuns(editor))
        {
            if (run.begin == run.end) continue;
            auto css = cssFor(run, base);
            if (!css.empty()) out += "<span style=\"" + internal::htmlEscape(css) + "\">";
            out += internal::htmlEscape(std::string_view(editor.content.text).substr(run.begin, run.end - run.begin));
            if (!css.empty()) out += "</span>";
        }
        return out + "</" + tag + ">";
    }

    std::string richTextMarkdown(const ui::Node& editor, const std::string& destination)
    {
        if (editor.content.richBlock && editor.content.richBlock->tag != "p")
            return internal::richBlockMarkdown(editor, destination);
        std::string out;
        const auto& base = editor.computed;
        bool endsWithMarker = false;
        for (const auto& run : ui::styledRuns(editor))
        {
            if (run.begin == run.end) continue;
            auto part = std::string_view(editor.content.text).substr(run.begin, run.end - run.begin);
            auto css = cssFor(run, base);
            std::string marker;
            if (css == "font-weight:700;") marker = "**";
            else if (css == "font-style:italic;") marker = "*";
            else if (css == "font-weight:700;font-style:italic;") marker = "***";
            else if (!css.empty()) return richTextHtml(editor);
            if (!marker.empty() && (endsWithMarker || !wordEdge(part, 0) || !wordEdge(part, part.size() - 1)))
                return richTextHtml(editor);
            out += marker;
            for (unsigned char ch : part)
            {
                if ((ch >= '!' && ch <= '/') || (ch >= ':' && ch <= '@')
                    || (ch >= '[' && ch <= '`') || (ch >= '{' && ch <= '~'))
                    out += '\\';
                out += static_cast<char>(ch);
            }
            out += marker;
            endsWithMarker = !marker.empty();
        }
        if (!out.empty() && (out.front() == ' ' || out.back() == ' ' || out.find("  ") != std::string::npos
            || out.find_first_of("\r\n\t") != std::string::npos))
            return richTextHtml(editor);
        const auto& block = editor.content.richBlock;
        if (out.empty() && block && block->tag == "p") return richTextHtml(editor);
        if (block && block->paragraphTag.size() == 2 && block->paragraphTag.front() == 'h')
            return std::string(block->paragraphTag.back() - '0', '#') + " " + out;
        if (block && block->paragraphTag == "blockquote") return "> " + out;
        if (block && block->paragraphTag == "pre") return richTextHtml(editor);
        return out;
    }
}
