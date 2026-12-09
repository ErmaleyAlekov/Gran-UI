#include "gran/text/glyph_atlas.hpp"
#include "gran/text/glyph_rasterizer.hpp"
#include "gran/core/i18n.hpp"
#include "gran/log/log.hpp"

#include <algorithm>

namespace gran::text
{
    // Область для загрузки; сброс после успешной передачи / Upload region, cleared after successful transfer
    bool GlyphAtlasPage::dirtyRegion(std::uint32_t& x, std::uint32_t& y, std::uint32_t& width, std::uint32_t& height) const noexcept
    {
        if (_dirtyRight <= _dirtyLeft || _dirtyBottom <= _dirtyTop)
            return false;
        x = _dirtyLeft;
        y = _dirtyTop;
        width = _dirtyRight - _dirtyLeft;
        height = _dirtyBottom - _dirtyTop;
        return true;
    }

    // Проверяем размеры до упаковки и копирования строк.
    // Validate dimensions before packing and copying rows.
    const AtlasEntry* GlyphAtlas::insert(const GlyphKey& key, const GlyphBitmap& bitmap, bool preserveLayout)
    {
        std::uint32_t width = static_cast<std::uint32_t>(bitmap.width);
        std::uint32_t height = static_cast<std::uint32_t>(bitmap.height);
        std::uint32_t x = 0;
        std::uint32_t y = 0;

        if (bitmap.width <= 0 || width >= MAX_SIZE || bitmap.height <= 0 || height > MAX_SIZE
            || bitmap.left < INT16_MIN || bitmap.left > INT16_MAX || bitmap.top < INT16_MIN || bitmap.top > INT16_MAX
            || bitmap.coverage.size() < static_cast<std::size_t>(width) * height)
            return nullptr;
        std::size_t index = 0;
        while (index < pageCount() && !page(index).pack(width, height, x, y))
            ++index;
        if (index == pageCount())
        {
            if (preserveLayout) return nullptr;
            // Малый первый атлас растёт до стандартной страницы / Grow a small first atlas to the default page size.
            const auto limit = _multiplePages ? 1024u : MAX_SIZE;
            while (_size < limit && grow())
                if (pack(width, height, x, y)) { index = 0; break; }
            if (index == pageCount())
            {
                if (_multiplePages)
                    index = allocatePage(width, height);
                else
                {
                    _entries.clear();
                    reset();
                    index = 0;
                }
                if (index == pageCount() || !page(index).pack(width, height, x, y)) return nullptr;
            }
        }
        auto& target = page(index);
        target._lastFrame = _frame;
        for (std::uint32_t row = 0; row < height; ++row)
            std::copy_n(bitmap.coverage.begin() + static_cast<std::ptrdiff_t>(row) * width, width,
                target._pixels.begin() + static_cast<std::ptrdiff_t>(y + row) * target._size + x);
        target._dirtyLeft = std::min(target._dirtyLeft, x);
        target._dirtyTop = std::min(target._dirtyTop, y);
        target._dirtyRight = std::max(target._dirtyRight, x + width);
        target._dirtyBottom = std::max(target._dirtyBottom, y + height);
        AtlasEntry& entry = _entries[key];
        entry = AtlasEntry{static_cast<std::int16_t>(bitmap.left), static_cast<std::int16_t>(bitmap.top),
            static_cast<std::uint16_t>(x), static_cast<std::uint16_t>(y), static_cast<std::uint16_t>(width),
            static_cast<std::uint16_t>(height), static_cast<std::uint16_t>(index)};
        return &entry;
    }

    // Вытесняем самую давнюю страницу, кроме уже использованных в этом кадре.
    // Evict the least recently used page except those referenced by this frame.
    std::size_t GlyphAtlas::allocatePage(std::uint32_t width, std::uint32_t height)
    {
        std::uint32_t side = 1024;
        while (side < width + 1 || side < height) side *= 2;
        constexpr std::size_t maxPages = 16;
        if (pageCount() < maxPages)
        {
            _extra.emplace_back(side);
            return _extra.size();
        }
        auto victim = pageCount();
        for (std::size_t i = 0; i < pageCount(); ++i)
            if (page(i)._lastFrame < _frame && (victim == pageCount() || page(i)._lastFrame < page(victim)._lastFrame))
                victim = i;
        if (victim == pageCount())
        {
            if (!_reportedCapacity)
            {
                log::write(log::Level::WARNING, "text", i18n::format(i18n::Message::GLYPH_ATLAS_FULL));
                _reportedCapacity = true;
            }
            return victim;
        }
        auto& target = page(victim);
        while (target._size < side) target.grow();
        for (auto it = _entries.begin(); it != _entries.end();)
            if (it->second.page == victim) it = _entries.erase(it);
            else ++it;
        target.reset();
        return victim;
    }

    // Как glyph(), но растр даёт источник; пустой растр тоже запоминается / As glyph(), but the source gives the raster; an empty raster is remembered too
    const AtlasEntry* GlyphAtlas::raster(const GlyphKey& key, RasterSource& source, bool preserveLayout)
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
        if (!source.rasterize(bitmap) || bitmap.width <= 0)
        {
            _entries[key] = AtlasEntry{};
            return nullptr;
        }
        return insert(key, bitmap, preserveLayout);
    }
}
