#include "gran/markup/internal/compiled_dom.hpp"
#include "gran/markup/internal/build_context.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/res/resources.hpp"
#include "gran/utils/file_system.hpp"
#include "gran/utils/png_writer.hpp"

namespace gran::markup
{
    bool isCompiledMarkupPath(const std::string& path)
    {
        auto extension = fs::fileExtension(path);
        for (char& c : extension)
            if (c >= 'A' && c <= 'Z') c = static_cast<char>(c + ('a' - 'A'));
        return extension == ".granc";
    }

    std::vector<std::uint8_t> compileMarkupFile(const std::string& path)
    {
        auto dom = std::make_shared<beresta::Document>(internal::parseMarkupFile(path));
        // Снимок исходного DOM до развёртывания экземпляров и привязки ресурсов.
        // Capture the original DOM before expanding instances and binding resources.
        auto bytes = internal::encodeDocument(*dom);
        LoadOptions options;
        options.baseDirectory = fs::parentPath(path);
        internal::buildDocument(std::move(dom), options);
        return bytes;
    }
}

namespace gran::markup::internal
{
    std::uint32_t compiledSchemaId()
    {
        static const auto id = crc32(generated::GRAN_UI_SCHEMA, generated::GRAN_UI_SCHEMA_SIZE);
        return id;
    }

    void invalidCompiled()
    {
        throw GranException(ErrorCode::MARKUP, i18n::format(i18n::Message::COMPILED_INVALID));
    }

    beresta::Document readCompiledFile(const std::string& path)
    {
        auto input = res::openStream(path);
        if (!*input)
            throw GranException(ErrorCode::IO, i18n::format(i18n::Message::IO_READ_FAILED, {path}));
        input->seekg(0, std::ios::end);
        const std::streamoff length = input->tellg();
        if (length < static_cast<std::streamoff>(COMPILED_HEADER) ||
            length > static_cast<std::streamoff>(MAX_COMPILED_BYTES)) invalidCompiled();
        input->seekg(0);
        std::vector<std::uint8_t> bytes(static_cast<std::size_t>(length));
        if (!input->read(reinterpret_cast<char*>(bytes.data()), length)) invalidCompiled();
        if (input->peek() != std::char_traits<char>::eof() || input->bad()) invalidCompiled();
        try
        {
            return decodeDocument(bytes);
        }
        catch (const beresta::DomException&)
        {
            invalidCompiled();
        }
    }
}
