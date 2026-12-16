#include "gran/layout/layout.hpp"
#include "gran/markup/theme.hpp"
#include "gran/platform/window.hpp"
#include "gran/render/renderer.hpp"
#include "gran/rhi/backend_factory.hpp"

#include <windows.h>
#include <psapi.h>
#include <algorithm>
#include <charconv>
#include <chrono>
#include <cmath>
#include <iostream>
#include <stdexcept>
#include <string_view>
#include <thread>

namespace
{
    using Clock = std::chrono::steady_clock;
    using namespace gran;

    unsigned number(std::string_view value, unsigned low, unsigned high)
    {
        unsigned result = 0;
        const auto end = value.data() + value.size();
        const auto parsed = std::from_chars(value.data(), end, result);
        if (parsed.ec != std::errc{} || parsed.ptr != end || result < low || result > high)
            throw std::invalid_argument("Invalid numeric argument");
        return result;
    }

    struct Memory { std::uint64_t process, gpu; };

    Memory sample(rhi::RenderBackend& backend, render::Renderer& renderer, double elapsed, unsigned frames)
    {
        PROCESS_MEMORY_COUNTERS_EX counters{};
        if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&counters), sizeof(counters)))
            throw std::runtime_error("GetProcessMemoryInfo failed");
        const auto info = backend.videoMemoryInfo();
        if (!info.budgetAvailable) throw std::runtime_error("DXGI video memory accounting unavailable");
        std::cout << elapsed << ',' << frames << ',' << counters.PrivateUsage << ',' << info.usageBytes
                  << ',' << info.budgetBytes << ',' << info.textureBytes << ',' << info.bufferBytes
                  << ',' << renderer.atlasBytes() << std::endl;
        return {counters.PrivateUsage, info.usageBytes};
    }

    // Прогрев загружает оба файла через кэш рендера и исключает пустую картинку из нагрузки.
    // Warm up both files through the renderer cache and reject missing images.
    constexpr const char* pictures[] = {"../../samples/assets/orb.png", "../../samples/assets/photo.jpg"};

    void verifyImages(render::Renderer& renderer, ui::Node& picture)
    {
        for (const auto* source : pictures)
        {
            picture.content.source = source;
            const auto size = renderer.measurer().imageSize(picture);
            if (size.width <= 0 || size.height <= 0) throw std::runtime_error("Cannot load " + std::string(source));
        }
    }

    void run(rhi::BackendKind api, unsigned seconds, std::uint64_t growth)
    {
        auto doc = markup::loadMarkupFile("tests/soak/scene.xml", {});
        auto& theme = markup::defaultTheme();
        auto style = markup::windowStyle(theme, doc.window);
        platform::WindowDesc desc;
        desc.title = "Gran UI memory test";
        desc.width = doc.window.width;
        desc.height = doc.window.height;
        desc.resizable = false;
        auto window = platform::createWindow(desc);
        const auto pixels = window->pixelSize();
        rhi::BackendOptions options;
        options.nativeWindow = window->nativeHandle();
        options.width = static_cast<unsigned>(pixels.width);
        options.height = static_cast<unsigned>(pixels.height);
        options.backend = api;
        auto backend = rhi::createPlatformBackend(options);
        const auto adapter = backend->adapterInfo();
        if (adapter.software) throw std::runtime_error("A hardware adapter is required");
        std::cerr << adapter.api << " / " << adapter.name << " / " << adapter.driver << '\n';
        text::FontLibrary fonts;
        render::Renderer renderer(*backend, fonts, doc.baseDirectory);
        ui::resolveStyles(*doc.root, style, theme.kinds);
        auto* picture = ui::findNode(*doc.root, "picture");
        auto* viewport = ui::findNode(*doc.root, "viewport");
        if (!picture || !viewport) throw std::runtime_error("Incomplete soak scene");
        verifyImages(renderer, *picture);
        std::cout << "seconds,frames,privateBytes,usageBytes,budgetBytes,textureBytes,bufferBytes,atlasBytes" << std::endl;
        const unsigned interval = (std::min)(60u, seconds / 4);
        const auto start = Clock::now();
        unsigned frames = 0, nextSample = interval;
        Memory baseline{};
        unsigned samples = 0;
        double baselineTime = 0;
        for (;;)
        {
            const auto frameStart = Clock::now();
            const double elapsed = std::chrono::duration<double>(frameStart - start).count();
            platform::Event event{};
            for (unsigned i = 0; i < 64 && window->pollEvent(event); ++i)
                if (event.kind == platform::EventKind::CLOSE) throw std::runtime_error("Window closed early");
            picture->computed.opacity = static_cast<float>(0.65 + 0.35 * std::cos(elapsed * 2));
            picture->content.source = pictures[(static_cast<unsigned>(elapsed) / 2) % 2];
            viewport->layout.scrollOffset.y = static_cast<float>(80 * (1 - std::cos(elapsed)));
            ui::markDirty(*viewport, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            ui::markDirty(*picture, ui::DIRTY_LAYOUT | ui::DIRTY_PAINT);
            layout::layoutTree(*doc.root, {desc.width, desc.height}, renderer.measurer());
            if (viewport->layout.contentSize.height <= viewport->layout.frame.height)
                throw std::runtime_error("Soak viewport has no scroll range");
            if (renderer.render(*doc.root, style, window->scale()) != rhi::FrameStatus::PRESENTED)
                throw std::runtime_error("Frame was not presented");
            if (++frames == 1)
            {
                window->show();
                if (!IsWindowVisible(static_cast<HWND>(window->nativeHandle())))
                    throw std::runtime_error("Soak window was not shown");
            }
            const double presented = std::chrono::duration<double>(Clock::now() - start).count();
            if (presented >= nextSample || presented >= seconds)
            {
                const auto current = sample(*backend, renderer, presented, frames);
                if (++samples == 1) { baseline = current; baselineTime = presented; }
                if (current.process > baseline.process + growth || current.gpu > baseline.gpu + growth)
                    throw std::runtime_error("Memory growth exceeded the configured limit");
                nextSample = (static_cast<unsigned>(presented) / interval + 1) * interval;
            }
            if (presented >= seconds)
            {
                if (samples < 2 || presented - baselineTime < interval)
                    throw std::runtime_error("Insufficient measurement time after warm-up");
                break;
            }
            std::this_thread::sleep_until(frameStart + std::chrono::milliseconds(66));
        }
    }
}

int main(int argc, char** argv)
{
    try
    {
        if (argc != 4) throw std::invalid_argument("gran_soak d3d11|d3d12 seconds growthLimitMiB");
        const std::string_view name(argv[1]);
        if (name != "d3d11" && name != "d3d12") throw std::invalid_argument("Unknown backend");
        run(name == "d3d11" ? gran::rhi::BackendKind::D3D11 : gran::rhi::BackendKind::D3D12,
            number(argv[2], 16, 86400), std::uint64_t(number(argv[3], 1, 65536)) * 1024 * 1024);
        return 0;
    }
    catch (const std::exception& error) { std::cerr << error.what() << '\n'; return 1; }
}
