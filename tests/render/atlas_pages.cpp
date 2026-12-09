#include "render_tests.hpp"

namespace render_tests
{
    // Покрытие A/B/A и наложение третьего глифа поверх второго проверяем чтением GPU.
    // Read back A/B/A coverage, including the third glyph overlapping the second.
    bool drawAtlasPages(gran::rhi::RenderBackend& backend)
    {
        gran::rhi::TextureDesc desc{1, 1, gran::rhi::TextureFormat::R8};
        const auto first = backend.createTexture(desc);
        const auto second = backend.createTexture(desc);
        const std::uint8_t coverage[] = {255, 64};
        backend.updateTexture(first, {0, 0, 1, 1}, coverage, 1);
        backend.updateTexture(second, {0, 0, 1, 1}, coverage + 1, 1);
        gran::render::GpuInstance a{};
        a.rect[2] = a.rect[3] = 8;
        a.transform[0] = a.transform[3] = a.opacity = 1;
        a.extra[2] = a.extra[3] = 1;
        a.kind = gran::render::KIND_GLYPH;
        a.fill = 0xffffffffu;
        gran::render::GpuInstance items[] = {a, a, a};
        items[1].rect[0] = 8;
        items[2].rect[0] = 12;
        items[2].fill = 0xff0000ffu;
        gran::render::GpuClip clip{};
        gran::rhi::FrameSegment segments[] = {{0, 1, false, 0, first}, {1, 1, false, 0, second}, {2, 1, false, 0, first}};
        gran::rhi::FrameData frame{items, 3, &clip, 1, segments, 3};
        frame.atlasSlot = first;
        frame.rampSlot = first;
        const auto status = backend.render(frame);
        gran::image::Image result;
        dynamic_cast<gran::rhi::SnapshotSource&>(backend).readPixels(result.pixels, result.width, result.height);
        backend.releaseTexture(first);
        backend.releaseTexture(second);
        return status == gran::rhi::FrameStatus::PRESENTED && result.pixels[4 * 4] == 255
            && result.pixels[10 * 4] == 64 && result.pixels[14 * 4] == 255 && result.pixels[14 * 4 + 1] == 0;
    }

}
