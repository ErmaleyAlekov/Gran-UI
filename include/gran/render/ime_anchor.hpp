#ifndef GRAN_RENDER_IME_ANCHOR_HPP
#define GRAN_RENDER_IME_ANCHOR_HPP

#include "gran/platform/ime_anchor.hpp"
#include "gran/render/text_engine.hpp"

namespace gran::render
{
    platform::ImeAnchor imeAnchor(TextEngine& engine, const ui::Node& field);
}

#endif
