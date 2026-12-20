#include "gran/markup/internal/compiled_dom.hpp"
#include "gran/utils/png_writer.hpp"

namespace gran::markup::internal
{
    namespace
    {
        class Writer
        {
        public:
            std::vector<std::uint8_t> bytes;

            void byte(unsigned value)
            {
                if (bytes.size() >= MAX_COMPILED_BYTES) invalidCompiled();
                bytes.push_back(static_cast<std::uint8_t>(value));
            }

            void word(std::size_t value)
            {
                if (value > UINT32_MAX) invalidCompiled();
                for (unsigned shift = 0; shift < 32; shift += 8) byte(static_cast<unsigned>(value >> shift));
            }

            void string(const std::string& value)
            {
                word(value.size());
                if (value.size() > MAX_COMPILED_BYTES - bytes.size()) invalidCompiled();
                bytes.insert(bytes.end(), value.begin(), value.end());
            }

            void children(const beresta::ContainerNode& parent, unsigned depth)
            {
                word(parent.getChildCount());
                for (std::size_t i = 0; i < parent.getChildCount(); ++i) node(*parent.getChild(i), depth);
            }

        private:
            unsigned nodes = 0;

            void node(const beresta::Node& item, unsigned depth)
            {
                if (++nodes > MAX_COMPILED_NODES) invalidCompiled();
                word(item.getSourceLocation().line);
                word(item.getSourceLocation().column);
                using namespace beresta;
                switch (item.getType())
                {
                    case NodeType::ELEMENT:
                    {
                        if (depth > MAX_COMPILED_DEPTH) invalidCompiled();
                        byte(static_cast<unsigned>(Record::ELEMENT));
                        const auto& el = static_cast<const Element&>(item);
                        string(el.getName());
                        word(el.getAttributes().size());
                        for (const auto& attr : el.getAttributes()) { string(attr.name); string(attr.value); }
                        children(el, depth + 1);
                        return;
                    }
                    case NodeType::TEXT: byte(static_cast<unsigned>(Record::TEXT)); break;
                    case NodeType::CDATA_SECTION: byte(static_cast<unsigned>(Record::CDATA)); break;
                    case NodeType::COMMENT: byte(static_cast<unsigned>(Record::COMMENT)); break;
                    case NodeType::PROCESSING_INSTRUCTION:
                    {
                        byte(static_cast<unsigned>(Record::INSTRUCTION));
                        const auto& pi = static_cast<const ProcessingInstruction&>(item);
                        string(pi.getTarget());
                        string(pi.getData());
                        return;
                    }
                    case NodeType::DOCUMENT_TYPE:
                    {
                        byte(static_cast<unsigned>(Record::DOCTYPE));
                        const auto& type = static_cast<const DocumentType&>(item);
                        string(type.getName()); string(type.getPublicId());
                        string(type.getSystemId()); string(type.getInternalSubset());
                        return;
                    }
                    default: invalidCompiled();
                }
                string(static_cast<const CharacterNode&>(item).getValue());
            }
        };
    }

    std::vector<std::uint8_t> encodeDocument(const beresta::Document& doc)
    {
        Writer out;
        out.bytes.assign(std::begin(COMPILED_MAGIC), std::end(COMPILED_MAGIC));
        out.word(COMPILED_VERSION);
        out.word(compiledSchemaId());
        out.bytes.resize(COMPILED_HEADER);
        const auto& decl = doc.getDeclaration();
        out.byte(decl.has_value());
        if (decl)
        {
            out.string(decl->version);
            out.string(decl->encoding);
            out.byte(decl->standalone ? (*decl->standalone ? 2 : 1) : 0);
        }
        out.children(doc, 1);
        const auto length = static_cast<std::uint32_t>(out.bytes.size() - COMPILED_HEADER);
        const auto checksum = crc32(out.bytes.data() + COMPILED_HEADER, length);
        for (unsigned i = 0; i < 4; ++i)
        {
            out.bytes[16 + i] = static_cast<std::uint8_t>(length >> (8 * i));
            out.bytes[20 + i] = static_cast<std::uint8_t>(checksum >> (8 * i));
        }
        return std::move(out.bytes);
    }
}
