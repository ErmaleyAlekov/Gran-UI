#include "gran/ui/internal/rich_format.hpp"

#include <algorithm>

namespace gran::ui::internal
{
    void insertFormatBoundary(RichFormat& format, std::size_t position)
    {
        auto it = std::lower_bound(format.changes.begin(), format.changes.end(), position,
            [](const auto& entry, auto pos) { return entry.first < pos; });
        if (it == format.changes.end() || it->first != position)
        {
            const auto font = it == format.changes.begin() ? InlineFont{} : std::prev(it)->second;
            format.changes.emplace(it, position, font);
        }
    }
}

namespace gran::ui
{
    static bool enabled(const StyledRun& run, bool bold)
    {
        return bold ? run.weight >= 600 : run.italic != 0;
    }

    static void setFont(InlineFont& font, bool bold, bool on)
    {
        if (bold) font.weight = on ? 700 : 400;
        else font.italic = on ? 1 : 0;
    }

    static void toggleTyping(const Node& editor, RichFormat& next, std::size_t caret, bool bold)
    {
        auto byte = caret ? caret - 1 : 0;
        const bool pending = !editor.content.richTypingMoved && next.typingAt == caret;
        auto font = pending ? next.typing : internal::fontAt(&next, byte);
        bool on = false;
        for (const auto& run : styledRuns(editor))
            if (run.begin <= byte && (byte < run.end || editor.content.text.empty()))
            {
                on = enabled(run, bold);
                break;
            }
        if (bold && font.weight >= 0) on = font.weight >= 600;
        if (!bold && font.italic >= 0) on = font.italic != 0;
        setFont(font, bold, !on);
        next.typingAt = caret;
        next.typing = font;
    }

    std::shared_ptr<const RichFormat> toggleRichFormat(const Node& editor, bool bold)
    {
        auto next = std::make_shared<RichFormat>();
        if (editor.content.richFormat) *next = *editor.content.richFormat;
        const auto from = std::min(editor.content.caret, editor.content.anchor);
        const auto to = std::max(editor.content.caret, editor.content.anchor);
        if (from == to)
        {
            toggleTyping(editor, *next, from, bold);
            return next;
        }
        bool all = true;
        for (const auto& run : styledRuns(editor))
            if (run.begin < to && run.end > from && run.begin < run.end && !enabled(run, bold)) all = false;
        internal::insertFormatBoundary(*next, to);
        internal::insertFormatBoundary(*next, from);
        for (auto& entry : next->changes)
            if (entry.first >= from && entry.first < to) setFont(entry.second, bold, !all);
        next->typingAt = std::string::npos;
        internal::compactFormat(*next);
        return next;
    }
}
