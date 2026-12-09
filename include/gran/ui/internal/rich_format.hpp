#ifndef GRAN_UI_INTERNAL_RICH_FORMAT_HPP
#define GRAN_UI_INTERNAL_RICH_FORMAT_HPP

#include "gran/ui/rich_format.hpp"

namespace gran::ui::internal
{
    InlineFont fontAt(const RichFormat* format, std::size_t position);
    void insertFormatBoundary(RichFormat& format, std::size_t position);
    void compactFormat(RichFormat& format);
}

#endif
