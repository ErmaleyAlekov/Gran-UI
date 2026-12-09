#include "gran/render/renderer.hpp"

namespace gran::render
{
    namespace
    {
        // Пересоздание зеркала: старый слот отдаётся бэкенду, новый заполняется целиком
        // Recreating a mirror: the old slot goes back to the backend, the new one is filled entirely
        void recreate(rhi::RenderBackend& backend, MirroredTexture& mirror, const rhi::TextureDesc& desc,
            const std::uint8_t* pixels, std::uint32_t rowPitch)
        {
            if (mirror.slot != NO_TEXTURE)
            {
                backend.releaseTexture(mirror.slot);
                mirror.slot = NO_TEXTURE;
            }
            mirror.slot = backend.createTexture(desc);
            backend.updateTexture(mirror.slot, rhi::TextureRegion{0, 0, desc.width, desc.height}, pixels, rowPitch);
        }
    }

    // Атлас R8: шаг строки — сторона атласа / The R8 atlas: the row pitch is the atlas side
    void Renderer::syncAtlas()
    {
        _atlasTextures.resize(_atlas.pageCount());
        for (std::size_t index = 0; index < _atlasTextures.size(); ++index)
        {
            auto& page = _atlas.page(index);
            auto& mirror = _atlasTextures[index];
            std::uint32_t size = page.size();
            rhi::TextureRegion dirty;

            if (mirror.slot == NO_TEXTURE || mirror.generation != page.generation())
            {
                recreate(_backend, mirror, rhi::TextureDesc{size, size, rhi::TextureFormat::R8, "gran.glyphAtlas"},
                    page.pixels(), size);
                mirror.generation = page.generation();
                page.takeDirty(dirty.x, dirty.y, dirty.width, dirty.height);
                continue;
            }
            if (page.dirtyRegion(dirty.x, dirty.y, dirty.width, dirty.height))
            {
                _backend.updateTexture(mirror.slot, dirty, page.pixels() + static_cast<std::size_t>(dirty.y) * size + dirty.x,
                    size);
                page.takeDirty(dirty.x, dirty.y, dirty.width, dirty.height);
            }
        }
    }

    // Рампы RGBA8: по 256 текселей в строке / The RGBA8 ramps: 256 texels per row
    void Renderer::syncRamps()
    {
        std::uint32_t rows = _ramps.capacity();
        std::uint32_t pitch = RAMP_WIDTH * 4;
        std::uint32_t first = 0;
        std::uint32_t count = 0;

        if (_rampTexture.slot == NO_TEXTURE || _rampTexture.generation != _ramps.generation())
        {
            recreate(_backend, _rampTexture, rhi::TextureDesc{RAMP_WIDTH, rows, rhi::TextureFormat::RGBA8, "gran.gradientRamps"},
                _ramps.pixels(), pitch);
            _rampTexture.generation = _ramps.generation();
            _ramps.takeDirty(first, count);
            return;
        }
        if (_ramps.dirtyRegion(first, count))
        {
            _backend.updateTexture(_rampTexture.slot, rhi::TextureRegion{0, first, RAMP_WIDTH, count},
                _ramps.pixels() + static_cast<std::size_t>(first) * pitch, pitch);
            _ramps.takeDirty(first, count);
        }
    }
    std::uint64_t Renderer::atlasBytes() const noexcept
    {
        std::uint64_t total = 0;
        for (std::size_t i = 0; i < _atlasTextures.size(); ++i)
            if (_atlasTextures[i].slot != NO_TEXTURE)
                total += std::uint64_t(_atlas.page(i).size()) * _atlas.page(i).size();
        return total;
    }
}
