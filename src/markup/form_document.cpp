#include "gran/markup/form.hpp"
#include "gran/markup/internal/build_context.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"
#include "gran/res/resources.hpp"
#include "beresta.hpp"

namespace gran::markup
{
    namespace
    {
        std::string readFormFile(const std::string& path)
        {
            std::vector<std::uint8_t> data;
            if (!res::readFile(path, data))
                throw GranException(ErrorCode::IO, i18n::format(i18n::Message::IO_READ_FAILED, {path}));
            return {data.begin(), data.end()};
        }

        // Путь к листу или завершающему @атрибуту должен быть однозначным.
        // A leaf path or a trailing attribute path must resolve uniquely.
        struct Target { beresta::Element* element; std::string attribute; };

        Target resolve(beresta::Document& document, const std::string& path)
        {
            if (!path.empty() && path.front() == '/' && document.getRoot())
            {
                try
                {
                    const auto result = beresta::xpath::XPathExpression(path).evaluate(*document.getRoot());
                    const auto& nodes = result.getNodes();
                    if (nodes.size() == 1)
                    {
                        const auto& target = nodes.front();
                        if (target.attribute && target.owner && !target.isNamespace)
                            return {const_cast<beresta::Element*>(target.owner), target.attribute->name};
                        const auto* element = dynamic_cast<const beresta::Element*>(target.node);
                        if (element && !internal::firstElementChild(*element))
                            return {const_cast<beresta::Element*>(element), {}};
                    }
                }
                catch (const beresta::DomException&)
                {
                    // Ошибочный XPath получает то же сообщение, что и путь без листа.
                    // Invalid XPath gets the same diagnostic as a path without a leaf.
                }
            }
            throw GranException(ErrorCode::MARKUP, i18n::format(i18n::Message::FORM_PATH, {path}));
        }
    }

    struct FormDocument::State
    {
        std::string schemaPath, documentPath;
        std::shared_ptr<const beresta::xsd::Schema> schema;
        beresta::Document document;
    };

    FormDocument::FormDocument(const std::string& schemaPath, const std::string& documentPath)
        : _state(std::make_shared<State>())
    {
        _state->schemaPath = schemaPath;
        _state->documentPath = documentPath;
        _state->schema = beresta::xsd::Schema::fromString(readFormFile(schemaPath));
        _state->document = internal::parseMarkupText(readFormFile(documentPath), _state->schema);
    }

    std::string FormDocument::value(const std::string& path) const
    {
        const auto target = resolve(_state->document, path);
        if (target.attribute.empty()) return target.element->getTextContent();
        auto value = target.element->getAttribute(target.attribute);
        if (value) return *value;
        throw GranException(ErrorCode::MARKUP, i18n::format(i18n::Message::FORM_PATH, {path}));
    }

    FormDocument::FormDocument(const FormDocument& other) : _state(std::make_shared<State>())
    {
        _state->schemaPath = other._state->schemaPath;
        _state->documentPath = other._state->documentPath;
        _state->schema = other._state->schema;
        _state->document = internal::parseMarkupText(other.xml(), _state->schema);
    }

    bool FormDocument::restore(const FormDocument& saved)
    {
        if (_state->schemaPath != saved._state->schemaPath || _state->documentPath != saved._state->documentPath)
            return false;
        auto candidate = internal::parseMarkupText(saved.xml(), nullptr);
        if (!beresta::xsd::SchemaValidator(_state->schema).isValid(candidate))
            return false;
        _state->document = std::move(candidate);
        return true;
    }

    // Проверяем копию целиком: ошибка фасеты или xs:assert сохраняет предыдущий документ.
    // Validate a complete candidate: a failed facet or assertion preserves the previous document.
    std::string FormDocument::update(const std::string& path, const std::string& text)
    {
        try
        {
            if (value(path) == text)
                return {};
        }
        catch (const GranException& error)
        {
            return error.what();
        }
        auto candidate = internal::parseMarkupText(xml(), nullptr);
        auto target = resolve(candidate, path);
        if (target.attribute.empty())
            target.element->setTextContent(text);
        else
            target.element->setAttribute(target.attribute, text);
        auto errors = beresta::xsd::SchemaValidator(_state->schema).validate(candidate);
        if (!errors.empty())
            return i18n::format(i18n::Message::FORM_INVALID, {errors.front().message});
        _state->document = std::move(candidate);
        return {};
    }

    std::string FormDocument::xml() const
    {
        return beresta::XmlSerializer().toString(_state->document);
    }
}
