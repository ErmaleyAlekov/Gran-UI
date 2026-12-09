#include "gran/platform/win32/win32_window.hpp"
#include <imm.h>
#include <algorithm>
#include <cmath>
#include <limits>

namespace gran::platform::win32
{
    static LONG clientPixel(float logical, float scale) noexcept
    {
        double value = std::round(double(logical) * scale);
        if (!std::isfinite(value)) return 0;
        return static_cast<LONG>(std::clamp(value, double((std::numeric_limits<LONG>::min)()), double((std::numeric_limits<LONG>::max)())));
    }

    void Win32Window::setImeAnchor(const ImeAnchor& anchor)
    {
        if (rectIsEmpty(anchor.area))
        {
            if (imePositioned)
            {
                imePositioned = false;
                applyImeAnchor(imeLists | 1u);
            }
            return;
        }
        const auto& r = anchor.area;
        RECT area{clientPixel(r.x, currentScale), clientPixel(r.y, currentScale),
            clientPixel(r.x + r.width, currentScale), clientPixel(r.y + r.height, currentScale)};
        POINT baseline{clientPixel(anchor.baseline.x, currentScale), clientPixel(anchor.baseline.y, currentScale)};
        if (imePositioned && EqualRect(&area, &imeArea) && baseline.x == imeBaseline.x && baseline.y == imeBaseline.y) return;
        imeArea = area;
        imeBaseline = baseline;
        imePositioned = true;
        applyImeAnchor(imeLists | 1u);
    }

    void Win32Window::applyImeAnchor(DWORD lists) noexcept
    {
        if (!window) return;
        HIMC context = ImmGetContext(window);
        if (!context) return;
        COMPOSITIONFORM composition{};
        composition.dwStyle = imePositioned ? CFS_POINT : CFS_DEFAULT;
        composition.ptCurrentPos = {imeArea.left, imeArea.top};
        ImmSetCompositionWindow(context, &composition);
        for (DWORD index = 0; index < 4; ++index)
        {
            if (!(lists & (1u << index))) continue;
            CANDIDATEFORM candidate{};
            candidate.dwIndex = index;
            candidate.dwStyle = imePositioned ? CFS_EXCLUDE : CFS_DEFAULT;
            candidate.ptCurrentPos = imeBaseline;
            candidate.rcArea = imeArea;
            ImmSetCandidateWindow(context, &candidate);
        }
        ImmReleaseContext(window, context);
    }
}
