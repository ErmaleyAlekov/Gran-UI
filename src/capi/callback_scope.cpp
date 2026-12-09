#include "gran/capi/internal/callback_scope.hpp"

namespace gran::capi
{
    thread_local const CallbackScope* CallbackScope::_current = nullptr;

    CallbackScope::CallbackScope(const gran_app* owner) noexcept
        : _owner(owner), _outer(_current)
    {
        _current = this;
    }

    CallbackScope::~CallbackScope()
    {
        _current = _outer;
    }

    bool CallbackScope::active(const gran_app* owner) noexcept
    {
        for (auto* scope = _current; scope; scope = scope->_outer)
            if (scope->_owner == owner) return true;
        return false;
    }
}
