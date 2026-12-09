#include "framework/test_framework.hpp"
#include "gran/capi/internal/bridge.hpp"

namespace
{
    void setValue(void*, const char*, gran_converted* result)
    {
        gran_converted_set(result, "converted");
    }

    void recordError(void*, const char*, gran_converted* result)
    {
        result->error = std::make_exception_ptr(std::bad_alloc());
        gran_converted_set(result, "ignored");
    }

    void callbackOwners()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran_app first(options), second(options);
        using Scope = gran::capi::CallbackScope;
        {
            Scope outer(&first);
            TEST_ASSERT(Scope::active(&first) && !Scope::active(&second));
            {
                Scope nested(&second);
                Scope again(&first);
                TEST_ASSERT(Scope::active(&first) && Scope::active(&second));
            }
            TEST_ASSERT(Scope::active(&first) && !Scope::active(&second));
        }
        TEST_ASSERT(!Scope::active(&first) && !Scope::active(&second));
    }
}

namespace suites
{
    void registerConverterResultTests(test::TestRunner& runner)
    {
        runner.add("capi: nested callbacks track each owner", callbackOwners);
        runner.add("capi: converter result and deferred error", [] {
            gran::capi::ConvertCallback convert{nullptr, setValue, nullptr};
            TEST_ASSERT_EQ(convert("original"), "converted");
            convert.callback = recordError;
            TEST_ASSERT_THROWS(convert("original"), std::bad_alloc);
        });
    }
}
