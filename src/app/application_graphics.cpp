#include "gran/app/internal/app_state.hpp"
#include "gran/rhi/backend_factory.hpp"
#include "gran/platform/internal/pixel_size.hpp"
#include "gran/rhi/null/null_backend.hpp"
#include "gran/platform/headless/headless_window.hpp"
#include "gran/core/i18n.hpp"
#include "gran/log/log.hpp"

namespace gran::app
{
    namespace
    {
        // Тёмный ли фон окна (для тёмного заголовка Windows) / Whether the window background is dark (for the Windows dark title bar)
        bool darkBackground(const style::ComputedStyle& window) noexcept
        {
            const Color& color = window.background.color;

            if (window.background.kind != style::PaintKind::COLOR)
                return false;
            return 0.2126f * color.r + 0.7152f * color.g + 0.0722f * color.b < 0.5f;
        }

        // Бэкенд под текущий размер окна в пикселях / The backend for the current window size in pixels
        void createBackend(AppWindow& win)
        {
            win.surfaceHasFrame = false;
            Size pixels = win.window->pixelSize();
            rhi::BackendOptions options;

            options.nativeWindow = win.window->nativeHandle();
            options.nativeDisplay = win.window->nativeDisplay();
            options.width = platform::pixelExtent(pixels.width);
            options.height = platform::pixelExtent(pixels.height);
            options.vsync = win.shared.options.vsync;
            options.debugLayer = win.shared.options.debugLayer;
            options.backend = win.shared.options.backend;
            options.forceWarp = win.shared.options.forceWarp;
            if (options.backend == rhi::BackendKind::NONE)
                win.backend = std::make_unique<rhi::NullBackend>();
            else
                win.backend = rhi::createPlatformBackend(options);
            win.window->enableFrameRequests(win.backend->canConfirmPresentation());
            win.nextMemoryLog = 0;
            win.presentationRetry = -1;
            win.renderer = std::make_unique<render::Renderer>(*win.backend, win.shared.fonts,
                win.document.baseDirectory);
        }
    }

    // Окно ОС по <Window> (с перерисовкой при изменении размера), бэкенд, рендерер, маршрутизатор ввода
    // The OS window by <Window> (with repainting while resizing), the backend, the renderer, the input router
    void createGraphics(AppWindow& win)
    {
        const markup::WindowSpec& spec = win.document.window;
        platform::WindowDesc desc;

        desc.title = spec.title;
        desc.width = spec.width;
        desc.height = spec.height;
        desc.minWidth = spec.minWidth;
        desc.minHeight = spec.minHeight;
        desc.resizable = spec.resizable;
        desc.titleBar = spec.titleBar;
        desc.darkTitleBar = darkBackground(win.windowStyle);
        if (win.windowStyle.background.kind == style::PaintKind::COLOR)
            desc.background = win.windowStyle.background.color;
        ownWindow(win, desc);
        if (win.shared.options.headless)
            win.window = std::make_unique<platform::HeadlessWindow>(desc);
        else
            win.window = platform::createWindow(desc);
        restorePlacement(win);
        win.window->setLiveResize(liveResizeCallback(win));
        win.access.root = win.document.root.get();
        win.access.items = &win.shared.accessItems;
        win.window->setAccessTree(&win.access);
        createBackend(win);
        win.router = std::make_unique<input::InputRouter>(*win.document.root, win, win.window.get(), win);
        win.access.router = win.router.get();
        connectWindowFrame(win);
        createTooltip(win);
        if (win.pendingFocus != nullptr)
            win.router->focus(win.pendingFocus);
    }

    /*
    ** Причина спрашивается у старого бэкенда, пока он жив (найдено в ручной проверке Т-5: без причины потерю
    ** у пользователя не разобрать). Старый рендерер отдаёт текстуры старому бэкенду до его разрушения.
    **
    ** The reason is asked from the old backend while it is alive (found in the manual check T-5: without the
    ** reason a loss at a user's machine cannot be analysed). The old renderer returns the textures to the old
    ** backend before it is destroyed.
    */
    void recreateGraphics(AppWindow& win)
    {
        std::string reason;

        if (win.backend)
            reason = win.backend->lostReason();
        log::write(log::Level::WARNING, "gpu", i18n::format(i18n::Message::GPU_DEVICE_RECREATED, {reason}));
        win.renderer.reset();
        win.backend.reset();
        createBackend(win);
        logAdapter(win);
        ui::markDirty(*win.document.root, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
    }
}
