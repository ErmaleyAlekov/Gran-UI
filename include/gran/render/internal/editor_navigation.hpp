#pragma once

#include "gran/render/text_engine.hpp"
#include "gran/platform/ime_anchor.hpp"

namespace gran::render::internal
{
    std::size_t editorHit(TextEngine& engine, const ui::Node& node, Vec2 local);
    std::size_t editorEdge(TextEngine& engine, const ui::Node& node, std::size_t offset, bool end);
    std::size_t editorMove(TextEngine& engine, const ui::Node& node, std::size_t offset, int distance, float& x);
    float editorCaretTop(TextEngine& engine, const ui::Node& node);
    platform::ImeAnchor editorImeAnchor(TextEngine& engine, const ui::Node& node);
}
