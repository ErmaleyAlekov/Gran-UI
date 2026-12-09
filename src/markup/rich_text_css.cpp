#include "gran/markup/internal/rich_text_write.hpp"
#include "gran/text/internal/family_list.hpp"

#include <algorithm>
#include <cmath>
#include <iomanip>
#include <locale>
#include <sstream>

namespace gran::markup::internal
{
    static std::string colorHex(Color color)
    {
        std::ostringstream css;
        css.imbue(std::locale::classic());
        css << '#' << std::hex << std::setfill('0');
        for (float channel : {color.r, color.g, color.b, color.a})
            css << std::setw(2) << std::lround(std::clamp(channel, 0.0f, 1.0f) * 255);
        return css.str();
    }

    // Кавычки, обратная косая и управляющие символы экранируются внутри строки CSS.
    // Escape quotes, backslashes and controls inside the CSS string.
    static std::string cssFamily(const std::string& family)
    {
        std::ostringstream css;
        css.imbue(std::locale::classic());
        css << '\'';
        for (unsigned char ch : family)
            if (ch == '\'' || ch == '\\' || ch < 32 || ch == 127)
                css << '\\' << std::hex << static_cast<unsigned>(ch) << ' ';
            else
                css << static_cast<char>(ch);
        css << '\'';
        return css.str();
    }

    std::string runCss(const style::ComputedStyle& s, const style::ComputedStyle& base)
    {
        std::ostringstream css;
        css.imbue(std::locale::classic());
        auto foreground = colorHex(s.color);
        if (foreground != colorHex(base.color)) css << "color:" << foreground << ';';
        if (s.background.kind == style::PaintKind::COLOR && s.background.color.a > 0)
            css << "background-color:" << colorHex(s.background.color) << ';';
        if (s.fontFamily != base.fontFamily)
        {
            css << "font-family:";
            bool first = true;
            for (const auto& name : text::internal::splitFamilies(s.fontFamily))
            {
                if (!first) css << ',';
                first = false;
                const bool generic = name == "serif" || name == "sans-serif" || name == "monospace"
                    || name == "system-ui" || name == "cursive" || name == "fantasy";
                css << (generic ? name : cssFamily(name));
            }
            css << ';';
        }
        if (s.fontSize != base.fontSize) css << "font-size:" << s.fontSize << "px;";
        if (s.fontWeight != base.fontWeight) css << "font-weight:" << s.fontWeight << ';';
        if (s.fontStyle != base.fontStyle) css << "font-style:" << (s.fontStyle ? "italic;" : "normal;");
        if (s.letterSpacing != base.letterSpacing) css << "letter-spacing:" << s.letterSpacing << "px;";
        if (s.lineHeight != base.lineHeight) css << "line-height:" << s.lineHeight << ';';
        if (s.textDecoration != base.textDecoration)
            css << "text-decoration:" << (s.textDecoration == 0 ? "none;" :
                s.textDecoration == static_cast<int>(style::TextDecoration::UNDERLINE) ? "underline;" : "line-through;");
        return css.str();
    }
}
