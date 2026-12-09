#include "framework/test_framework.hpp"
#include "gran/capi/internal/bridge.hpp"

namespace
{
    struct Observation
    {
        gran_app& owner;
        std::unique_ptr<gran_app> other;
        bool protectedOwner = false;
        gran_status otherStatus = GRAN_BUSY;
    };

    int32_t observe(void* user, const gran_input_event*)
    {
        auto& observed = *static_cast<Observation*>(user);
        observed.protectedOwner = gran::capi::CallbackScope::active(&observed.owner);
        observed.otherStatus = gran_app_destroy(observed.other.get());
        if (observed.otherStatus == GRAN_OK) observed.other.release();
        return 0;
    }

    void eventOwner()
    {
        gran::AppOptions options;
        options.headless = true;
        options.backend = gran::rhi::BackendKind::NONE;
        gran_app app(options);
        Observation observed{app, std::make_unique<gran_app>(options)};
        TEST_ASSERT(gran_app_load(&app, "<Window><Box id=\"target\"/></Window>", 0) == GRAN_OK);
        uint64_t listener = 0;
        TEST_ASSERT(gran_app_listen(&app, "target", "sample", 0, observe, &observed, &listener) == GRAN_OK);
        TEST_ASSERT(gran_app_dispatch(&app, "target", "sample", "", nullptr) == GRAN_OK);
        TEST_ASSERT(observed.protectedOwner && observed.otherStatus == GRAN_OK);
        TEST_ASSERT(!gran::capi::CallbackScope::active(&app));
    }
}

namespace suites
{
    void registerCallbackOwnerTests(test::TestRunner& runner)
    {
        runner.add("capi: delivered event protects only its owner", eventOwner);
    }
}
