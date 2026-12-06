#include "gran/app/internal/app_state.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

#include <algorithm>
#include <limits>

namespace gran::app
{
    namespace
    {
        ui::Node* findToast(AppWindow& win)
        {
            for (const auto& child : win.document.root->children)
                if (child->content.toast) return child.get();
            return nullptr;
        }

        // Слой принадлежит дереву. Ссылки на него не хранятся между кадрами.
        // The tree owns the layer. No reference to it is kept between frames.
        ui::Node& createToast(AppWindow& win)
        {
            auto bar = std::make_unique<ui::Node>();
            bar->kind = ui::ElementKind::INFO_BAR;
            bar->content.toast = true;
            bar->content.popupPassive = true;
            bar->visible = false;
            return ui::appendChild(*win.document.root, std::move(bar));
        }
    }

    bool updateToast(AppWindow& win, double time)
    {
        if (!win.router || (win.pendingToast.empty() && (win.toastDeadline < 0 || time < win.toastDeadline)))
            return false;
        ui::Node* bar = findToast(win);
        if (win.pendingToast.empty())
        {
            win.toastDeadline = -1;
            if (bar) win.router->closePopup(*bar);
            return bar != nullptr;
        }
        if (!bar) bar = &createToast(win);
        if (bar->children.empty())
        {
            auto text = std::make_unique<ui::Node>();
            text->kind = ui::ElementKind::TEXT;
            ui::appendChild(*bar, std::move(text));
        }
        auto& text = *bar->children.front();
        text.content.text.swap(win.pendingToast);
        win.pendingToast.clear();
        bar->content.announced.clear();
        ui::markDirty(text, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
        win.toastDeadline = time + win.toastDurationMs / 1000.0;
        win.router->openPopup(*bar, {}, true);
        return true;
    }

    double toastWait(const AppWindow& win, double time) noexcept
    {
        if (!win.pendingToast.empty()) return 0.0;
        if (win.toastDeadline < 0) return -1.0;
        // Ограничение poll(2) — миллисекунды в знаковом int. / poll(2) accepts a signed millisecond count.
        const double maximum = (std::numeric_limits<int>::max() - 1) / 1000.0;
        return std::clamp(win.toastDeadline - time, 0.0, maximum);
    }
}

namespace gran
{
    void Application::showToast(const ui::Node& owner, std::string message, unsigned durationMs)
    {
        auto* win = app::findWindow(*_state, owner);
        if (!win)
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::APP_OWNER_NOT_WINDOW));
        if (durationMs == 0 || message.empty())
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(i18n::Message::TOAST_ARGUMENT));
        win->pendingToast = std::move(message);
        win->toastDurationMs = durationMs;
        win->changed = true;
    }
}
