#ifndef GRAN_TEXT_GLYPH_ATLAS_HPP
#define GRAN_TEXT_GLYPH_ATLAS_HPP

#include "gran/text/glyph_rasterizer.hpp"

#include <cstddef>
#include <cstdint>
#include <unordered_map>
#include <vector>

namespace gran::text
{
    // Глиф в атласе: место в текстуре и смещение от точки пера / A glyph in the atlas: the texture place and the offset from the pen point
    struct AtlasEntry
    {
        std::int16_t left = 0;
        std::int16_t top = 0;
        std::uint16_t x = 0;
        std::uint16_t y = 0;
        std::uint16_t width = 0;
        std::uint16_t height = 0;
        std::uint16_t page = 0;
    };

    /*
    ** Ключ растра: начертание, глиф, размер в ¼ px, подпиксельный сдвиг 0..3. Растр не из шрифта
    ** (иконка): face = nullptr, shape — номер фигуры, quarterSize и glyph — ширина и высота в ¼ px.
    **
    ** A raster key: the face, the glyph, the size in ¼ px, the subpixel shift 0..3. A raster not from a font
    ** (an icon): face = nullptr, shape is the shape number, quarterSize and glyph are the width and height in ¼ px.
    */
    struct GlyphKey
    {
        const FontFace* face = nullptr;
        std::uint16_t glyph = 0;
        std::uint16_t quarterSize = 0;
        std::uint8_t subpixel = 0;
        std::uint32_t shape = 0;

        // ---- atlas_key.cpp ----
        bool operator==(const GlyphKey& other) const noexcept;
    };

    // Хеш ключа (FNV-1a по полям) / The key hash (FNV-1a over the fields)
    struct GlyphKeyHash
    {
        std::size_t operator()(const GlyphKey& key) const noexcept;
    };

    // Источник растра не из шрифта (иконка): растеризует по требованию атласа / A raster source not from a font (an icon): rasterizes on the atlas demand
    class RasterSource
    {
    public:
        virtual ~RasterSource() = default;

        // Растр; false — пусто / The raster; false — empty
        virtual bool rasterize(GlyphBitmap& bitmap) = 0;
    };

    // Полки и R8-пиксели одной страницы / Shelves and R8 pixels of one page
    class GlyphAtlasPage
    {
    public:
        explicit GlyphAtlasPage(std::uint32_t size);
        // dirtyRegion читает изменённую область, takeDirty также сбрасывает её.
        // dirtyRegion reads the changed area, takeDirty also clears it.
        bool dirtyRegion(std::uint32_t& x, std::uint32_t& y, std::uint32_t& width, std::uint32_t& height) const noexcept;
        bool takeDirty(std::uint32_t& x, std::uint32_t& y, std::uint32_t& width, std::uint32_t& height);

        // Сторона квадрата атласа и пиксели / The atlas square side and the pixels
        std::uint32_t size() const noexcept;
        const std::uint8_t* pixels() const noexcept;

        // ---- atlas_packing.cpp ----

        // Номер поколения: меняется при росте и сбросе / The generation number: changes on growing and resetting
        std::uint32_t generation() const noexcept;

    private:
        friend class GlyphAtlas;
        // ---- atlas_packing.cpp ----
        // Место под растр на полке; false — места нет / A place for a raster on a shelf; false — no room
        bool pack(std::uint32_t width, std::uint32_t height, std::uint32_t& x, std::uint32_t& y);

        // Рост вдвое с переносом строк пикселей / Doubling with moving the pixel rows
        bool grow();

        // Полный сброс: записи, полки, пиксели / A full reset: the entries, the shelves, the pixels
        void reset();

        // Полка: верх, высота, занятая ширина / A shelf: the top, the height, the used width
        struct Shelf
        {
            std::uint32_t y;
            std::uint32_t height;
            std::uint32_t used;
        };

        std::vector<Shelf> _shelves;
        std::vector<std::uint8_t> _pixels;
        std::uint32_t _size;
        static constexpr std::uint32_t MAX_SIZE = 4096;
        std::uint32_t _generation = 1;
        std::uint32_t _dirtyLeft;
        std::uint32_t _dirtyTop;
        std::uint32_t _dirtyRight = 0;
        std::uint32_t _dirtyBottom = 0;
        std::uint64_t _lastFrame = 0;
    };

    class GlyphAtlas : public GlyphAtlasPage
    {
    public:
        explicit GlyphAtlas(std::uint32_t size = 1024);
        GlyphAtlas(std::uint32_t size, bool multiplePages);
        const AtlasEntry* glyph(const GlyphKey& key, bool preserveLayout = false);
        const AtlasEntry* raster(const GlyphKey& key, RasterSource& source, bool preserveLayout = false);
        std::size_t pageCount() const noexcept { return 1 + _extra.size(); }
        const GlyphAtlasPage& page(std::size_t index) const { return index ? _extra.at(index - 1) : static_cast<const GlyphAtlasPage&>(*this); }
        GlyphAtlasPage& page(std::size_t index) { return index ? _extra.at(index - 1) : static_cast<GlyphAtlasPage&>(*this); }
        void beginFrame() noexcept { ++_frame; }

    private:
        const AtlasEntry* insert(const GlyphKey& key, const GlyphBitmap& bitmap, bool preserveLayout);
        std::size_t allocatePage(std::uint32_t width, std::uint32_t height);
        std::unordered_map<GlyphKey, AtlasEntry, GlyphKeyHash> _entries;
        std::vector<GlyphAtlasPage> _extra;
        std::uint64_t _frame = 1;
        bool _multiplePages;
        bool _reportedCapacity = false;
    };
}

#endif
