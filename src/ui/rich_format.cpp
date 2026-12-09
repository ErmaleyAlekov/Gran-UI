#include "gran/ui/internal/rich_format.hpp"
#include <algorithm>

namespace gran::ui::internal
{
    InlineFont fontAt(const RichFormat* format, std::size_t position)
    {
        if (!format) return {};
        auto it = std::upper_bound(format->changes.begin(), format->changes.end(), position,
            [](auto pos, const auto& stop) { return pos < stop.first; });
        return it == format->changes.begin() ? InlineFont{} : std::prev(it)->second;
    }

    void compactFormat(RichFormat& format)
    {
        InlineFont previous;
        const auto end = std::remove_if(format.changes.begin(), format.changes.end(), [&](const auto& entry)
        {
            if (previous.weight == entry.second.weight && previous.italic == entry.second.italic) return true;
            previous = entry.second;
            return false;
        });
        format.changes.erase(end, format.changes.end());
    }
}

namespace gran::ui
{
    bool fitsRichLayout(const std::vector<std::size_t>& lengths, const RichFormat* format)
    {
        std::size_t count = lengths.size();
        std::size_t begin = 0;
        if (format)
        {
            auto it = format->changes.begin();
            for (auto length : lengths)
            {
                const auto end = begin + length;
                while (it != format->changes.end() && it->first < end)
                {
                    if (it->first > begin) ++count;
                    ++it;
                }
                begin = end;
            }
        }
        return count <= UINT16_MAX;
    }

    std::vector<StyledRun> styledRuns(const Node& editor)
    {
        std::vector<StyledRun> runs;
        const auto* format = editor.content.richFormat.get();
        std::size_t begin = 0;
        for (const auto& span : editor.children)
        {
            if (span->kind != ElementKind::SPAN) continue;
            const auto end = begin + span->content.text.size();
            do
            {
                auto stop = end;
                if (format)
                {
                    auto next = std::upper_bound(format->changes.begin(), format->changes.end(), begin,
                        [](auto pos, const auto& entry) { return pos < entry.first; });
                    if (next != format->changes.end()) stop = std::min(end, next->first);
                }
                const auto font = internal::fontAt(format, begin);
                runs.push_back({span.get(), begin, stop, font.weight < 0 ? span->computed.fontWeight : font.weight,
                    font.italic < 0 ? span->computed.fontStyle : font.italic});
                begin = stop;
            } while (begin < end);
        }
        return runs;
    }

    std::shared_ptr<const RichFormat> replaceRichFormat(const Node& editor, std::size_t from,
        std::size_t to, std::size_t inserted)
    {
        const auto& old = editor.content.richFormat;
        if (!old) return {};
        if (old->typingAt == std::string::npos && (old->changes.empty() || old->changes.rbegin()->first < from))
            return old;
        auto next = std::make_shared<RichFormat>();
        auto font = internal::fontAt(old.get(), from == to && from ? from - 1 : from);
        bool pending = !editor.content.richTypingMoved && old->typingAt == from && from == to;
        if (pending) font = old->typing;
        next->changes.reserve(old->changes.size() + 2);
        for (const auto& entry : old->changes)
            if (entry.first < from) next->changes.push_back(entry); else break;
        if (inserted) next->changes.emplace_back(from, font);
        next->changes.emplace_back(from + inserted, internal::fontAt(old.get(), to));
        for (const auto& entry : old->changes)
            if (entry.first > to) next->changes.emplace_back(entry.first - to + from + inserted, entry.second);
        if (pending)
        {
            next->typingAt = from + inserted;
            next->typing = font;
        }
        internal::compactFormat(*next);
        return next;
    }
}
