#include "gran/render/internal/scene_internal.hpp"
#include "gran/utils/utf8.hpp"
#include "gran/ui/rich_format.hpp"

#include <algorithm>

namespace gran::render::internal
{
    namespace
    {
        // Подложка участка — только сплошной цвет (градиент по кускам строк выглядел бы рваным)
        // A run background is a plain color only (a gradient over line pieces would look torn)
        bool runBackground(const ui::Node& span, Color& color) noexcept
        {
            if (span.computed.background.kind != style::PaintKind::COLOR || span.computed.background.color.a <= 0.0f)
                return false;
            color = span.computed.background.color;
            return true;
        }

        /*
        ** Линия оформления участка: подчёркивание — чуть ниже базовой линии, зачёркивание — на
        ** высоте середины строчных букв; толщина — 1/14 кегля, но не меньше пикселя.
        **
        ** The run decoration line: an underline is slightly below the baseline, a line-through is at
        ** the middle of the lowercase letters; the thickness is 1/14 of the font size, but not less than a pixel.
        */
        void paintDecoration(const TextPlace& place, const ui::Node& span, RangeFill fill, const PaintState& state,
            SceneContext& context)
        {
            float size = span.computed.fontSize;
            float baseline = place.layout.lines.front().baseline;

            if (span.computed.textDecoration == static_cast<int>(style::TextDecoration::UNDERLINE))
                fill.top = baseline + size * 0.12f;
            else
                fill.top = baseline - size * 0.28f;
            fill.height = std::max(1.0f, size / 14.0f);
            fill.color = span.computed.color;
            paintRange(place, fill, state, context);
        }
    }

    // Подложки участков (под выделением и глифами), со скруглением в 3 пикселя / The run backgrounds (under the selection and the glyphs), rounded by 3 pixels
    void paintRunBackgrounds(const TextPlace& place, const PaintState& state, SceneContext& context)
    {
        RangeFill fill;

        fill.radius = 3.0f;
        for (const std::unique_ptr<ui::Node>& span : place.node.children)
        {
            if (span->kind != ui::ElementKind::SPAN)
                continue;
            fill.to = fill.from + span->content.text.size();
            if (runBackground(*span, fill.color))
                paintRange(place, fill, state, context);
            fill.from = fill.to;
        }
    }

    /*
    ** Глифы по участкам: у каждого участка свой цвет и кегль (номер участка записан в глифе),
    ** затем линия оформления (textDecoration) его цветом.
    **
    ** The glyphs by runs: each run has its own color and font size (the run number is stored in the glyph),
    ** then the decoration line (textDecoration) in its color.
    */
    void paintRunGlyphs(const TextPlace& place, const PaintState& state, SceneContext& context)
    {
        RangeFill fill;
        GlyphPaint paint;

        paint.run = 0;
        for (const auto& run : ui::styledRuns(place.node))
        {
            const auto* span = run.span;
            fill.from = run.begin;
            fill.to = run.end;
            paint.color = span->computed.color;
            paint.size = span->computed.fontSize;
            paintGlyphs(place.layout, place.origin, paint, state, context);
            if (span->computed.textDecoration != 0 && !place.layout.lines.empty())
                paintDecoration(place, *span, fill, state, context);
            fill.from = fill.to;
            ++paint.run;
        }
    }

    /*
    ** Буква доступа подчёркивается так же, как участок с textDecoration: underline (тот же отступ и толщина),
    ** но только под одним символом подписи. Смещение за пределами подписи (её сменили кодом) — ничего.
    **
    ** The access letter is underlined the same way as a run with textDecoration: underline (the same offset and thickness),
    ** but only under one label character. An offset beyond the label (the code changed it) — nothing.
    */
    void paintMnemonic(const TextPlace& place, const PaintState& state, SceneContext& context)
    {
        const ui::Node& item = place.node;
        const std::string& label = item.content.text;
        RangeFill fill;
        std::size_t next = item.content.mnemonicAt;

        if (place.layout.lines.empty() || next >= label.size())
            return;
        decodeUtf8(label, next);
        float size = item.computed.fontSize;
        fill.from = item.content.mnemonicAt;
        fill.to = next;
        fill.top = place.layout.lines.front().baseline + size * 0.12f;
        fill.height = std::max(1.0f, size / 14.0f);
        fill.color = item.computed.color;
        paintRange(place, fill, state, context);
    }
}
