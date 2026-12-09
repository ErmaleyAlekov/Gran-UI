#include "gran/input/internal/code_search.hpp"
#include "gran/input/internal/text_cursor.hpp"
#include "gran/input/internal/text_history.hpp"
#include "gran/text/internal/piece_table.hpp"
#include "gran/utils/utf8.hpp"

#include <algorithm>

namespace gran::input
{
    namespace
    {
        bool current(const ui::NodeContent& field, const std::string& query, std::uint64_t version)
        {
            const auto& hit = field.codeMatch;
            return hit.version == version && hit.end - hit.begin == query.size() && hit.end <= field.text.size()
                && field.text.compare(hit.begin, query.size(), query) == 0;
        }
    }

    bool findCodeMatch(ui::Node& editor, bool previous)
    {
        auto& field = editor.content;
        const auto& query = ui::searchField(editor, ui::SearchPart::QUERY)->content.text;
        const auto version = field.codeDocument.version(field.text);
        const bool active = current(field, query, version);
        const auto start = std::min(field.text.size(), active ? (previous ? field.codeMatch.begin : field.codeMatch.end) : field.caret);
        auto index = std::string::npos;
        if (!query.empty() && previous)
        {
            if (start >= query.size()) index = field.text.rfind(query, start - query.size());
            if (index == std::string::npos) index = field.text.rfind(query);
        }
        else if (!query.empty())
        {
            const auto& document = field.codeDocument.lines(field.text);
            index = document.find(query, start);
            if (index == std::string::npos && start) index = document.find(query);
        }
        field.codeMatch = {};
        auto* status = ui::searchField(editor, ui::SearchPart::STATUS);
        const bool miss = index == std::string::npos && !query.empty() && ui::searchField(editor, ui::SearchPart::QUERY)->visible;
        if (status->visible != miss) { status->visible = miss; ui::markDirty(editor, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT); }
        if (index == std::string::npos) return false;
        ui::revealCodeRange(editor, index, index + query.size());
        field.codeMatch = {index, index + query.size(), version};
        field.anchor = internal::floorBoundary(field.text, index);
        field.caret = internal::ceilBoundary(field.text, index + query.size());
        internal::breakTyping(editor);
        ui::markDirty(editor, ui::DIRTY_PAINT);
        return true;
    }

    bool replaceCodeMatches(RouterState& state, ui::Node& editor, bool all)
    {
        auto& field = editor.content;
        const auto& query = ui::searchField(editor, ui::SearchPart::QUERY)->content.text;
        if (query.empty() || field.readOnly || !field.relevant) return false;
        auto replacement = internal::fieldInput(editor, ui::searchField(editor, ui::SearchPart::REPLACEMENT)->content.text);
        if (!all && !current(field, query, field.codeDocument.version(field.text)) && !findCodeMatch(editor, false)) return false;
        auto first = all ? field.text.find(query) : field.codeMatch.begin;
        if (first == std::string::npos) return false;
        std::size_t end = first + query.size();
        std::string inserted = replacement;
        if (all)
        {
            for (auto next = field.text.find(query, end); next != std::string::npos; next = field.text.find(query, end))
            {
                inserted.append(field.text, end, next - end);
                inserted += replacement;
                end = next + query.size();
            }
        }
        if (field.maxLength && countUtf8(field.text) - countUtf8(std::string_view(field.text).substr(first, end - first))
            + countUtf8(inserted) > field.maxLength) return false;
        return internal::applyEdit(state, editor, {first, end, std::move(inserted), internal::EditKind::OTHER});
    }
}
