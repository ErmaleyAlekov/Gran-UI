#include "gran/app/internal/layout_panel.hpp"
#include "gran/app/commands.hpp"

#include <charconv>
#include <string_view>

namespace gran::app::panel
{
    // Идентификатор строки содержит порядковый номер узла окна.
    // A tree row ID carries the serial of its window node.
    static std::uint64_t rowSerial(std::string_view id)
    {
        constexpr std::string_view prefix = "layout-tree-node-";
        if (id.substr(0, prefix.size()) != prefix) return 0;
        id.remove_prefix(prefix.size());
        std::uint64_t serial = 0;
        const auto begin = id.data();
        const auto end = begin + id.size();
        const auto read = std::from_chars(begin, end, serial);
        return read.ec == std::errc{} && read.ptr == end ? serial : 0;
    }

    // Обработчик кнопки завершён; старый диалог теперь можно заменить.
    // The button dispatch has finished, so its dialog can now be replaced.
    static void switchTarget(Application::State& state, std::uint64_t dialogSerial, std::uint64_t serial)
    {
        if (!state.editMode) return;
        for (const auto& win : state.windows)
        {
            if (!win->document.root) continue;
            const auto* dialog = layoutInspector(*win);
            if (!dialog || !dialog->visible || dialog->serial != dialogSerial) continue;
            auto* node = findInspectionNode(*win->document.root, serial);
            std::string message;
            try
            {
                openLayoutInspector(*win, node ? node : win->document.root.get(), true);
                if (!node) message = i18n::format(Message::INSPECT_TREE_GONE);
            }
            catch (const std::exception& error)
            {
                message = error.what();
            }
            auto* current = layoutInspector(*win);
            if (!message.empty() && current)
            {
                if (auto* feedback = ui::findNode(*current, "feedback"))
                    writeProperty(*state.owner, *feedback, "text", message);
            }
            return;
        }
    }

    // Очередь хранит только номера: окно, диалог или узел могут исчезнуть до вызова.
    // Only keep serials in the queue: the window, dialog or node might disappear first.
    void selectTreeNode(AppWindow& win, const ui::Node& source, const ui::Node& dialog, bool refresh)
    {
        const auto serial = refresh ? win.inspectedNode : rowSerial(source.id);
        if (!serial) return;
        win.shared.owner->post([&state = win.shared, panel = dialog.serial, serial] {
            switchTarget(state, panel, serial);
        });
    }
}
