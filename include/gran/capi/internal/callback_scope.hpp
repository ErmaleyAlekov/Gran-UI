#ifndef GRAN_CAPI_INTERNAL_CALLBACK_SCOPE_HPP
#define GRAN_CAPI_INTERNAL_CALLBACK_SCOPE_HPP

struct gran_app;

namespace gran::capi
{
    // Стек владельцев учитывает вложенные вызовы между приложениями одного потока.
    // The owner stack covers nested callbacks across applications on the same thread.
    class CallbackScope
    {
    public:
        explicit CallbackScope(const gran_app* owner) noexcept;
        ~CallbackScope();
        CallbackScope(const CallbackScope&) = delete;
        CallbackScope& operator=(const CallbackScope&) = delete;

        static bool active(const gran_app* owner) noexcept;

    private:
        const gran_app* _owner;
        const CallbackScope* _outer;
        static thread_local const CallbackScope* _current;
    };
}

#endif
