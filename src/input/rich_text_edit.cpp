#include "gran/input/internal/text_history.hpp"

#include <algorithm>
#include <stdexcept>

namespace gran::input::internal
{
    void syncEditorRuns(ui::Node& field)
    {
        if (!ui::hasSpans(field))
            return;
        std::string_view rest(field.content.text);
        bool matches = true;
        for (const auto& child : field.children)
        {
            if (child->kind != ui::ElementKind::SPAN)
                continue;
            const auto& part = child->content.text;
            if (rest.substr(0, part.size()) != part) { matches = false; break; }
            rest.remove_prefix(part.size());
        }
        if (matches && rest.empty())
            return;
        field.children.front()->content.text = field.content.text;
        for (std::size_t i = 1; i < field.children.size(); ++i)
            if (field.children[i]->kind == ui::ElementKind::SPAN)
                field.children[i]->content.text.clear();
        field.content.history.reset();
        field.content.richFormat.reset();
    }

    std::vector<std::size_t> runLengths(const ui::Node& field)
    {
        std::vector<std::size_t> lengths;
        if (ui::hasSpans(field))
            for (const auto& child : field.children)
                if (child->kind == ui::ElementKind::SPAN)
                    lengths.push_back(child->content.text.size());
        return lengths;
    }

    std::vector<std::size_t> editedRunLengths(const ui::Node& field, const TextEdit& edit)
    {
        auto lengths = runLengths(field);
        std::size_t begin = 0;
        bool inserted = false;
        for (auto& length : lengths)
        {
            const auto end = begin + length;
            const auto first = std::max(begin, edit.from);
            const auto last = std::min(end, edit.to);
            if (first < last)
                length -= last - first;
            if (!inserted && (edit.from < end || (edit.from == end && edit.from == edit.to && length != 0)))
            {
                length += edit.inserted.size();
                inserted = true;
            }
            begin = end;
        }
        if (!inserted && !lengths.empty())
            lengths.front() += edit.inserted.size();
        return lengths;
    }

    std::vector<std::string> splitRunText(std::string_view text, const std::vector<std::size_t>& lengths)
    {
        std::vector<std::string> parts;
        std::size_t offset = 0;
        for (auto length : lengths)
        {
            if (length > text.size() - offset)
                throw std::logic_error("Rich text run exceeds document length");
            parts.emplace_back(text.substr(offset, length));
            offset += length;
        }
        if (!lengths.empty() && offset != text.size())
            throw std::logic_error("Rich text runs do not cover the document");
        return parts;
    }

    void commitRuns(ui::Node& field, std::vector<std::string>& parts) noexcept
    {
        if (parts.empty())
            return;
        std::size_t i = 0;
        for (auto& child : field.children)
            if (child->kind == ui::ElementKind::SPAN)
                child->content.text.swap(parts[i++]);
    }
}
