#include "gran/rhi/render_backend.hpp"
#include "gran/rhi/internal/validation.hpp"

#ifdef _WIN32
#include <windows.h>
#else
#include <cstdlib>
#include <cstring>
#endif

namespace gran::rhi
{
    bool requireGpuValidation() noexcept
    {
#ifdef _WIN32
        wchar_t value[2]{};
        return GetEnvironmentVariableW(L"GRAN_REQUIRE_GPU_VALIDATION", value, 2) == 1 && value[0] == L'1';
#else
        const char* value = std::getenv("GRAN_REQUIRE_GPU_VALIDATION");
        return value && std::strcmp(value, "1") == 0;
#endif
    }

    // Бэкенд без сведений о видеокарте (тестовые заглушки) / A backend without video card information (test stubs)
    AdapterInfo RenderBackend::adapterInfo() const
    {
        return AdapterInfo{};
    }

    // Бэкенд, не умеющий назвать причину потери (тестовые заглушки) / A backend unable to name the loss reason (test stubs)
    std::string RenderBackend::lostReason() const
    {
        return std::string();
    }

    // Бэкенд без ожидания показа: кадр считается показанным сразу / A backend without presentation waiting: the frame counts as shown at once
    void RenderBackend::waitPresented()
    {
    }
    VideoMemoryInfo RenderBackend::videoMemoryInfo() const
    {
        return {};
    }
}
