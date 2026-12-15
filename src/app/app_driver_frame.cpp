#include "gran/app/app_driver.hpp"
#include "gran/app/internal/app_state.hpp"
#include "gran/core/gran_exception.hpp"
#include "gran/core/i18n.hpp"

namespace gran
{
    namespace
    {
        // Бэкенд окна по номеру; nullptr — нет окна или графики ещё нет / The window backend by number; nullptr — no window or no graphics yet
        rhi::RenderBackend* backendAt(const Application::State& state, std::size_t index) noexcept
        {
            if (index >= state.windows.size())
                return nullptr;
            return state.windows[index]->backend.get();
        }
    }

    // Читать умеют бэкенды вне экрана (D3D12, D3D11, Vulkan); пустой — нет / The offscreen backends can read (D3D12, D3D11, Vulkan); the empty one cannot
    bool AppDriver::readFrame(std::size_t index, std::vector<std::uint8_t>& rgba, std::uint32_t& width,
        std::uint32_t& height)
    {
        rhi::SnapshotSource* source = dynamic_cast<rhi::SnapshotSource*>(backendAt(state(), index));

        if (source == nullptr)
            return false;
        source->readPixels(rgba, width, height);
        return true;
    }

    render::PixelComparison AppDriver::compareFrame(std::size_t index, const image::Image& reference, unsigned tolerance)
    {
        using Message = i18n::Message;
        const auto& windows = state().windows;
        if (index >= windows.size())
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::APP_DRIVER_NO_WINDOW, {std::to_string(index)}));
        if (tolerance > 255)
            throw GranException(ErrorCode::INVALID_ARGUMENT, i18n::format(Message::APP_DRIVER_FRAME_TOLERANCE, {std::to_string(tolerance)}));
        image::Image actual;
        const auto& win = *windows[index];
        if (win.deviceLost || !win.surfaceHasFrame ||
            !readFrame(index, actual.pixels, actual.width, actual.height) || actual.pixels.empty())
            throw GranException(ErrorCode::GPU, i18n::format(Message::APP_DRIVER_FRAME_UNAVAILABLE, {std::to_string(index)}));
        return render::comparePixels(actual, reference, tolerance);
    }

    const rhi::NullStats* AppDriver::nullStats(std::size_t index) const
    {
        const rhi::NullBackend* backend = dynamic_cast<const rhi::NullBackend*>(backendAt(state(), index));

        if (backend == nullptr)
            return nullptr;
        return &backend->stats();
    }
}
