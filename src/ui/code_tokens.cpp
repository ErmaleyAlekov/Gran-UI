#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/ui/node.hpp"

#include <algorithm>

namespace gran::text::internal
{
    void CodeDocument::publish(std::vector<ui::CodeToken> tokens)
    {
        _tokens = tokens.empty() ? nullptr : std::make_shared<const std::vector<ui::CodeToken>>(std::move(tokens));
    }
}

namespace gran::ui
{
    namespace
    {
        void require(bool valid)
        {
            if (!valid) throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::CODE_TOKEN_ARGUMENT));
        }

        bool boundary(const std::string& text, std::size_t byte)
        {
            return byte == text.size() || (byte < text.size() && (static_cast<unsigned char>(text[byte]) & 0xc0) != 0x80);
        }
    }

    CodeSnapshot codeSnapshot(const Node& node)
    {
        require(node.content.codeEditor);
        return {node.content.text, node.content.codeDocument.version(node.content.text)};
    }

    bool setCodeTokens(Node& node, std::uint64_t version, std::vector<CodeToken> tokens)
    {
        require(node.content.codeEditor);
        auto& document = node.content.codeDocument;
        const auto& text = node.content.text;
        if (version != document.version(text)) return false;
        std::sort(tokens.begin(), tokens.end(), [](const auto& a, const auto& b) { return a.begin < b.begin; });
        std::size_t previous = 0;
        for (const auto& token : tokens)
        {
            require(previous <= token.begin && token.begin < token.end && boundary(text, token.begin) && boundary(text, token.end));
            for (float c : {token.color.r, token.color.g, token.color.b, token.color.a}) require(c >= 0 && c <= 1);
            previous = token.end;
        }
        document.publish(std::move(tokens));
        requestPaint(node);
        return true;
    }
}
