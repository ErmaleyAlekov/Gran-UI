#include "gran/markup/internal/compiled_dom.hpp"
#include "gran/markup/internal/build_context.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/utils/png_writer.hpp"

#include <algorithm>

namespace gran::markup::internal
{
    namespace
    {
        class Reader
        {
        public:
            explicit Reader(const std::vector<std::uint8_t>& input) : bytes(input) {}

            unsigned byte()
            {
                if (!remaining()) invalidCompiled();
                return bytes[offset++];
            }

            std::uint32_t word()
            {
                std::uint32_t value = 0;
                for (unsigned shift = 0; shift < 32; shift += 8)
                    value |= static_cast<std::uint32_t>(byte()) << shift;
                return value;
            }

            std::string string()
            {
                const auto length = word();
                if (length > remaining()) invalidCompiled();
                const auto* begin = reinterpret_cast<const char*>(bytes.data() + offset);
                offset += length;
                return std::string(begin, length);
            }

            void children(beresta::ContainerNode& parent, unsigned depth)
            {
                const auto count = word();
                if (count > MAX_COMPILED_NODES - nodes || count > remaining() / 13) invalidCompiled();
                for (std::uint32_t i = 0; i < count; ++i)
                {
                    if (++nodes > MAX_COMPILED_NODES) invalidCompiled();
                    const beresta::SourceLocation location{word(), word()};
                    auto child = node(depth);
                    child->setSourceLocation(location);
                    parent.appendChild(std::move(child));
                }
            }

            std::size_t remaining() const { return bytes.size() - offset; }

        private:
            const std::vector<std::uint8_t>& bytes;
            std::size_t offset = sizeof(COMPILED_MAGIC);
            unsigned nodes = 0;

            std::unique_ptr<beresta::Node> node(unsigned depth)
            {
                using namespace beresta;
                switch (static_cast<Record>(byte()))
                {
                    case Record::ELEMENT:
                    {
                        if (depth > MAX_COMPILED_DEPTH) invalidCompiled();
                        auto el = std::make_unique<Element>(string());
                        const auto count = word();
                        if (count > remaining() / 8) invalidCompiled();
                        for (std::uint32_t i = 0; i < count; ++i)
                        {
                            const auto name = string();
                            el->setAttribute(name, string());
                        }
                        children(*el, depth + 1);
                        return el;
                    }
                    case Record::TEXT: return std::make_unique<Text>(string());
                    case Record::COMMENT: return std::make_unique<Comment>(string());
                    case Record::CDATA: return std::make_unique<CDataSection>(string());
                    case Record::INSTRUCTION:
                    {
                        auto target = string();
                        return std::make_unique<ProcessingInstruction>(std::move(target), string());
                    }
                    case Record::DOCTYPE:
                    {
                        auto name = string();
                        auto publicId = string();
                        auto systemId = string();
                        return std::make_unique<DocumentType>(std::move(name), std::move(publicId), std::move(systemId), string());
                    }
                }
                invalidCompiled();
            }
        };
    }

    beresta::Document decodeDocument(const std::vector<std::uint8_t>& bytes)
    {
        if (bytes.size() < COMPILED_HEADER || !std::equal(std::begin(COMPILED_MAGIC), std::end(COMPILED_MAGIC), bytes.begin()))
            invalidCompiled();
        Reader in(bytes);
        if (in.word() != COMPILED_VERSION || in.word() != compiledSchemaId())
            throw GranException(ErrorCode::MARKUP, i18n::format(i18n::Message::COMPILED_VERSION_MISMATCH));
        const auto length = in.word();
        const auto checksum = in.word();
        if (length != in.remaining() || checksum != crc32(bytes.data() + COMPILED_HEADER, length)) invalidCompiled();
        beresta::Document doc;
        const auto declaration = in.byte();
        if (declaration > 1) invalidCompiled();
        if (declaration)
        {
            beresta::XmlDeclaration decl;
            decl.version = in.string();
            decl.encoding = in.string();
            const auto flag = in.byte();
            if (flag > 2) invalidCompiled();
            if (flag) decl.standalone = flag == 2;
            doc.setDeclaration(std::move(decl));
        }
        in.children(doc, 1);
        const auto* root = doc.getRoot();
        if (in.remaining() || !root || root->getLocalName() != "Window") invalidCompiled();
        const auto* content = firstElementChild(*root);
        if (content && content->getLocalName() == "Resources") content = nextElementSibling(*content);
        if (!content || nextElementSibling(*content)) invalidCompiled();
        return doc;
    }
}
