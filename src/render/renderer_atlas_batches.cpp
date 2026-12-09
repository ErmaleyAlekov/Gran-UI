#include "gran/render/renderer.hpp"

namespace gran::render
{
    // Разделяем только при смене страницы; подложка остаётся перед первым пакетом.
    // Split only when the page changes; capture the backdrop before the first batch.
    void Renderer::groupAtlasPages()
    {
        _pageSegments.clear();
        for (auto batch : _scene.segments)
        {
            const auto end = batch.first + batch.count;
            for (auto i = batch.first; i < end; ++i)
            {
                const auto& item = _scene.instances[i];
                if (item.kind != KIND_GLYPH) continue;
                const auto slot = _atlasTextures.at(item.paint[0]).slot;
                if (batch.atlasSlot != UINT32_MAX && batch.atlasSlot != slot)
                {
                    batch.count = i - batch.first;
                    _pageSegments.push_back(batch);
                    batch.first = i;
                    batch.backdropBefore = false;
                }
                batch.atlasSlot = slot;
            }
            batch.count = end - batch.first;
            _pageSegments.push_back(batch);
        }
    }
}
