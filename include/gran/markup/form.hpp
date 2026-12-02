#ifndef GRAN_MARKUP_FORM_HPP
#define GRAN_MARKUP_FORM_HPP

#include <memory>
#include <string>

namespace gran::ui { struct Node; }

namespace gran::markup
{
    // Документ формы в памяти. Сериализация возвращает последние принятые значения.
    // In-memory form document. Serialization returns the last accepted values.
    class FormDocument
    {
    public:
        FormDocument(const std::string& schemaPath, const std::string& documentPath);
        FormDocument(const FormDocument& other);
        FormDocument& operator=(const FormDocument&) = delete;
        bool restore(const FormDocument& saved);
        std::string value(const std::string& path) const;
        std::string update(const std::string& path, const std::string& text);
        std::string xml() const;
    private:
        struct State;
        std::shared_ptr<State> _state;
    };

    void validateFormField(ui::Node& field);
    void initializeFormFields(ui::Node& root, const std::shared_ptr<FormDocument>& form);
}

#endif
