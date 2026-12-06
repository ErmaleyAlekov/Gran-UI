#include "gran/platform/win32/internal/uia_element.hpp"
#include "gran/a11y/scroll.hpp"
#include "gran/input/input_router.hpp"

#include <cmath>

namespace gran::platform::win32
{
    namespace
    {
        int scrollStep(ScrollAmount amount) noexcept
        {
            switch (amount)
            {
                case ScrollAmount_NoAmount: return 0;
                case ScrollAmount_SmallIncrement: return 1;
                case ScrollAmount_SmallDecrement: return -1;
                case ScrollAmount_LargeIncrement: return 2;
                case ScrollAmount_LargeDecrement: return -2;
                default: return 3;
            }
        }

        bool percentValid(double value) noexcept
        {
            return value == -1.0 || (std::isfinite(value) && value >= 0.0 && value <= 100.0);
        }
    }

    HRESULT STDMETHODCALLTYPE UiaElement::Scroll(ScrollAmount horizontal, ScrollAmount vertical)
    {
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        if (FAILED(status)) return status;
        if (input::disabled(_node)) return static_cast<HRESULT>(UIA_E_ELEMENTNOTENABLED);
        const int x = scrollStep(horizontal), y = scrollStep(vertical);
        if (x == 3 || y == 3) return E_INVALIDARG;
        if ((x && !a11y::scrollAxis(*_node, false).range) || (y && !a11y::scrollAxis(*_node, true).range))
            return static_cast<HRESULT>(UIA_E_INVALIDOPERATION);
        if (!x && !y) return S_OK;
        a11y::AccessRequest request;
        request.kind = a11y::Request::SCROLL_BY;
        request.node = _node;
        request.horizontal = x;
        request.vertical = y;
        return post(request);
    }

    HRESULT STDMETHODCALLTYPE UiaElement::SetScrollPercent(double horizontal, double vertical)
    {
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        if (FAILED(status)) return status;
        if (input::disabled(_node)) return static_cast<HRESULT>(UIA_E_ELEMENTNOTENABLED);
        if (!percentValid(horizontal) || !percentValid(vertical)) return E_INVALIDARG;
        if ((horizontal != -1.0 && !a11y::scrollAxis(*_node, false).range)
            || (vertical != -1.0 && !a11y::scrollAxis(*_node, true).range))
            return static_cast<HRESULT>(UIA_E_INVALIDOPERATION);
        if (horizontal == -1.0 && vertical == -1.0) return S_OK;
        a11y::AccessRequest request;
        request.kind = a11y::Request::SET_SCROLL_PERCENT;
        request.node = _node;
        request.horizontal = horizontal;
        request.vertical = vertical;
        return post(request);
    }
}
