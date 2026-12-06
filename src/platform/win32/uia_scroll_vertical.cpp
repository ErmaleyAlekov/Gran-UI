#include "gran/platform/win32/internal/uia_element.hpp"
#include "gran/a11y/scroll.hpp"

namespace gran::platform::win32
{
    HRESULT STDMETHODCALLTYPE UiaElement::get_VerticalScrollPercent(double* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = -1.0;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, true).percent();
        return status;
    }

    HRESULT STDMETHODCALLTYPE UiaElement::get_VerticalViewSize(double* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = 100.0;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, true).viewPercent();
        return status;
    }

    HRESULT STDMETHODCALLTYPE UiaElement::get_VerticallyScrollable(BOOL* value)
    {
        if (!value) return E_POINTER;
        const HRESULT status = check(a11y::PATTERN_SCROLL);
        *value = FALSE;
        if (SUCCEEDED(status)) *value = a11y::scrollAxis(*_node, true).range > 0.0;
        return status;
    }
}
