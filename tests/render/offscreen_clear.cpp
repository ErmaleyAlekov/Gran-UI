#include "render_tests.hpp"

#include <algorithm>
#include <array>

namespace render_tests
{
    // Даже пустая сцена полностью заменяет RGBA предыдущего кадра.
    // Even an empty scene replaces the previous frame's RGBA throughout the target.
    bool checkOffscreenClear(gran::rhi::RenderBackend& backend)
    {
        using Pixel = std::array<std::uint8_t, 4>;
        const Pixel backgrounds[] = {{0, 0, 0, 255}, {64, 0, 96, 128}, {0, 192, 16, 255}, {0, 0, 0, 0}, {0, 0, 0, 255}};
        const auto slot = backend.createTexture({1, 1});
        gran::render::GpuClip clip{};
        gran::rhi::FrameData frame;
        frame.clips = &clip;
        frame.clipCount = 1;
        frame.rampSlot = frame.atlasSlot = slot;
        bool passed = true;
        for (const auto& color : backgrounds)
        {
            for (unsigned i = 0; i < color.size(); ++i)
                frame.clearColor[i] = color[i] / 255.0f;
            if (backend.render(frame) != gran::rhi::FrameStatus::PRESENTED) { passed = false; break; }
            gran::image::Image result;
            dynamic_cast<gran::rhi::SnapshotSource&>(backend).readPixels(result.pixels, result.width, result.height);
            if (result.pixels.empty() || result.pixels.size() % 4) { passed = false; break; }
            for (std::size_t i = 0; i < result.pixels.size(); i += 4)
                if (!std::equal(color.begin(), color.end(), result.pixels.data() + i)) { passed = false; break; }
            if (!passed) break;
        }
        backend.releaseTexture(slot);
        return passed;
    }
}
