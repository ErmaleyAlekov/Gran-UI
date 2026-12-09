#include "gallery_actions.hpp"
#include "gran/core/i18n.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/markup/rich_text.hpp"
#include "gran/utils/file_system.hpp"

namespace gallery
{
    static std::string readDocument(const std::string& path)
    {
        constexpr std::size_t limit = 16 * 1024 * 1024;
        gran::res::ResourceView resource;
        if (gran::res::find(path, resource) && resource.size > limit)
            throw gran::GranException(gran::ErrorCode::LIMIT_EXCEEDED, gran::i18n::format(gran::i18n::Message::TEXT_LAYOUT_LIMIT));
        auto stream = gran::res::openStream(path);
        std::string source;
        char chunk[8192];
        while (stream && *stream)
        {
            stream->read(chunk, sizeof(chunk));
            auto size = static_cast<std::size_t>(stream->gcount());
            if (size > limit - source.size())
                throw gran::GranException(gran::ErrorCode::LIMIT_EXCEEDED, gran::i18n::format(gran::i18n::Message::TEXT_LAYOUT_LIMIT));
            source.append(chunk, size);
        }
        if (!stream || !stream->eof() || stream->bad())
            throw gran::GranException(gran::ErrorCode::IO, gran::i18n::format(gran::i18n::Message::IO_READ_FAILED, {path}));
        return source;
    }

    bool openRichDocument(gran::Application& application, const std::string& path)
    {
        auto dot = path.find_last_of('.');
        if (dot == path.npos) return false;
        std::string ext = path.substr(dot);
        for (auto& ch : ext) if (ch >= 'A' && ch <= 'Z') ch += 'a' - 'A';
        bool markdown = ext == ".md" || ext == ".markdown";
        if (!markdown && ext != ".html" && ext != ".htm") return false;
        auto bytes = readDocument(path);
        std::string_view source(bytes);
        if (source.substr(0, 3) == "\xEF\xBB\xBF") source.remove_prefix(3);
        gran::markup::RichImportOptions options{gran::fs::parentPath(path), {}};
        auto doc = markdown ? gran::markup::importRichTextMarkdown(source, options) : gran::markup::importRichTextHtml(source, options);
        application.loadString(R"(<Window title="Gran — редактор"><Grid rows="auto, 1fr" padding="12">
<Stack orientation="horizontal" spacing="8"><Button onClick="saveMd">Сохранить Markdown…</Button><Button onClick="saveHtml">Сохранить HTML…</Button><Text id="richStatus"/></Stack>
<Scroll gridRow="1"><Stack id="richHost"/></Scroll></Grid></Window>)");
        doc->id = "richDocument";
        application.append(*application.find("richHost"), std::move(doc));
        application.onAction("saveMd", [&application](auto& node) { saveRichDocument(application, node, true); });
        application.onAction("saveHtml", [&application](auto& node) { saveRichDocument(application, node, false); });
        return true;
    }
}
