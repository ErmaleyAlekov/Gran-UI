#include "gran/text/glyph_atlas.hpp"
#include "gran/text/glyph_rasterizer.hpp"

#include <algorithm>

namespace gran::text
{
    namespace
    {
        // Растр глифа по ключу (пустой контур — false) / The glyph raster by the key (an empty outline — false)
        bool rasterizeKey(const GlyphKey& key, GlyphBitmap& bitmap)
        {
            Outline outline;
            float scale = static_cast<float>(key.quarterSize) / 4.0f / key.face->metrics().unitsPerEm;
            Affine2D toPixels;

            toPixels.a = scale;
            toPixels.d = -scale;
            toPixels.tx = static_cast<float>(key.subpixel) / 4.0f;
            if (!key.face->outline(key.glyph, outline))
                return false;
            return rasterizeOutline(outline, toPixels, bitmap);
        }
    }

    // Пустой атлас; грязная область пуста (left > right) / An empty atlas; the dirty area is empty (left > right)
    GlyphAtlasPage::GlyphAtlasPage(std::uint32_t size)
        : _size(std::clamp(size, 1u, MAX_SIZE)), _dirtyLeft(_size), _dirtyTop(_size)
    {
        _pixels.resize(static_cast<std::size_t>(_size) * _size);
    }

    GlyphAtlas::GlyphAtlas(std::uint32_t size) : GlyphAtlas(size, true) {}

    GlyphAtlas::GlyphAtlas(std::uint32_t size, bool multiplePages)
        : GlyphAtlasPage(size), _multiplePages(multiplePages) {}

    // Найденный глиф — сразу; новый растеризуется и вставляется; пустой запоминается с нулевой шириной
    // A found glyph — at once; a new one is rasterized and inserted; an empty one is remembered with zero width
    const AtlasEntry* GlyphAtlas::glyph(const GlyphKey& key, bool preserveLayout)
    {
        auto found = _entries.find(key);
        GlyphBitmap bitmap;

        if (found != _entries.end())
        {
            if (found->second.width == 0)
                return nullptr;
            page(found->second.page)._lastFrame = _frame;
            return &found->second;
        }
        if (!rasterizeKey(key, bitmap) || bitmap.width <= 0)
        {
            _entries[key] = AtlasEntry{};
            return nullptr;
        }
        return insert(key, bitmap, preserveLayout);
    }

    // Изменённая область и её сброс / The changed area and clearing it
    bool GlyphAtlasPage::takeDirty(std::uint32_t& x, std::uint32_t& y, std::uint32_t& width, std::uint32_t& height)
    {
        if (!dirtyRegion(x, y, width, height))
            return false;
        _dirtyLeft = _size;
        _dirtyTop = _size;
        _dirtyRight = 0;
        _dirtyBottom = 0;
        return true;
    }

    // Сторона атласа / The atlas side
    std::uint32_t GlyphAtlasPage::size() const noexcept
    {
        return _size;
    }
}
