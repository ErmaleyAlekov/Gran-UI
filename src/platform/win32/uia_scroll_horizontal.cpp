#include "gran/platform/win32/internal/uia_element.hpp"
#include "gran/a11y/scroll.hpp"

namespace gran::platform::win32
{
    HRESULT STDMETHODCALLTYPE UiaElement::get_HorizontalScrollPercent(double* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = -1.0;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, false).percent();
        return status;
    }

    HRESULT STDMETHODCALLTYPE UiaElement::get_HorizontalViewSize(double* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = 100.0;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, false).viewPercent();
        return status;
    }

    HRESULT STDMETHODCALLTYPE UiaElement::get_HorizontallyScrollable(BOOL* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = FALSE;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, false).range > 0.0;
        return status;
    }
}
