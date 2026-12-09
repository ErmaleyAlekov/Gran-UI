#include "gran/markup/internal/rich_html.hpp"
#include "gran/utils/utf8.hpp"
#include <charconv>

namespace gran::markup::internal
{
    std::string htmlLower(std::string_view text)
    {
        std::string name(text);
        for (auto& ch : name)
            if (ch >= 'A' && ch <= 'Z') ch = static_cast<char>(ch + ('a' - 'A'));
        return name;
    }

    std::string_view htmlTrim(std::string_view text)
    {
        const auto first = text.find_first_not_of(" \t\n\r\f");
        if (first == text.npos) return {};
        return text.substr(first, text.find_last_not_of(" \t\n\r\f") - first + 1);
    }

    static char32_t entityValue(std::string_view name)
    {
        if (name == "amp") return '&';
        if (name == "lt") return '<';
        if (name == "gt") return '>';
        if (name == "quot") return '"';
        if (name == "apos") return '\'';
        if (name == "nbsp") return 160;
        if (name.size() < 2 || name.front() != '#') return 0;
        name.remove_prefix(1);
        const bool hex = name.front() == 'x' || name.front() == 'X';
        if (hex) name.remove_prefix(1);
        unsigned value = 0;
        auto end = name.data() + name.size();
        auto parsed = std::from_chars(name.data(), end, value, hex ? 16 : 10);
        if (parsed.ec != std::errc{} || parsed.ptr != end) return 0;
        return value && value <= 0x10ffff && !(value >= 0xd800 && value <= 0xdfff) ? value : REPLACEMENT_CHARACTER;
    }

    std::string decodeHtml(std::string_view text)
    {
        std::string out;
        for (std::size_t pos = 0; pos < text.size(); ++pos)
        {
            if (text[pos] == '&')
            {
                auto tail = text.substr(pos + 1, 32);
                auto end = tail.find(';');
                auto value = end == tail.npos ? 0 : entityValue(tail.substr(0, end));
                if (value)
                {
                    appendUtf8(out, value);
                    pos += end + 1;
                    continue;
                }
            }
            out += text[pos];
        }
        return out;
    }
}
