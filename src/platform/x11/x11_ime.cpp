#include "gran/platform/x11/x11_window.hpp"
#include <algorithm>
#include <clocale>
#include <cmath>
#include <limits>

namespace gran::platform::x11
{
    static XIC createInput(Native& native, XIMStyle style)
    {
        if (!(style & XIMPreeditPosition))
            return XCreateIC(native.method, XNInputStyle, style, XNClientWindow, native.window, XNFocusWindow, native.window, nullptr);
        if (!native.imeFont)
        {
            char** missing = nullptr;
            char* fallback = nullptr;
            int count = 0;
            native.imeFont = XCreateFontSet(native.display, "fixed", &missing, &count, &fallback);
            if (missing) XFreeStringList(missing);
            if (!native.imeFont) return nullptr;
        }
        auto attrs = XVaCreateNestedList(0, XNSpotLocation, &native.imeSpot, XNFontSet, native.imeFont, nullptr);
        if (!attrs) return nullptr;
        auto input = XCreateIC(native.method, XNInputStyle, style, XNClientWindow, native.window,
            XNFocusWindow, native.window, XNPreeditAttributes, attrs, nullptr);
        XFree(attrs);
        return input;
    }

    static void subscribeInput(Native& native)
    {
        long mask = 0;
        XWindowAttributes attr{};
        if (native.input && XGetICValues(native.input, XNFilterEvents, &mask, nullptr) == nullptr &&
            XGetWindowAttributes(native.display, native.window, &attr))
            XSelectInput(native.display, native.window, attr.your_event_mask | mask);
    }

    void X11Window::inputMethod()
    {
        std::setlocale(LC_CTYPE, "");
        XSetLocaleModifiers("");
        _native.method = XOpenIM(_native.display, nullptr, nullptr, nullptr);
        if (!_native.method) return;
        XIMStyles* styles = nullptr;
        if (XGetIMValues(_native.method, XNQueryInputStyle, &styles, nullptr) == nullptr && styles)
        {
            for (auto preedit : {XIMPreeditPosition, XIMPreeditNothing, XIMPreeditNone})
                for (auto status : {XIMStatusNothing, XIMStatusNone})
                {
                    XIMStyle style = preedit | status;
                    auto end = styles->supported_styles + styles->count_styles;
                    if (!_native.input && std::find(styles->supported_styles, end, style) != end)
                    {
                        _native.input = createInput(_native, style);
                        _native.positionedInput = _native.input && preedit == XIMPreeditPosition;
                    }
                }
        }
        if (styles) XFree(styles);
        if (!_native.input) _native.input = createInput(_native, XIMPreeditNothing | XIMStatusNothing);
        subscribeInput(_native);
    }

    void X11Window::setImeAnchor(const ImeAnchor& anchor)
    {
        if (!_native.positionedInput) return;
        bool active = !rectIsEmpty(anchor.area);
        if (_native.textFocused != active && _native.windowFocused)
        {
            if (active) XSetICFocus(_native.input);
            else XUnsetICFocus(_native.input);
        }
        _native.textFocused = active;
        if (!active) return;
        auto pixel = [dpi = scale()](float value)
        {
            double scaled = std::round(double(value) * dpi);
            return static_cast<short>(std::isfinite(scaled) ? std::clamp(scaled,
                double(std::numeric_limits<short>::min()), double(std::numeric_limits<short>::max())) : 0);
        };
        XPoint spot{pixel(anchor.baseline.x), pixel(anchor.baseline.y)};
        if (spot.x == _native.imeSpot.x && spot.y == _native.imeSpot.y) return;
        auto attrs = XVaCreateNestedList(0, XNSpotLocation, &spot, nullptr);
        if (!attrs) return;
        if (!XSetICValues(_native.input, XNPreeditAttributes, attrs, nullptr)) _native.imeSpot = spot;
        XFree(attrs);
    }
}
