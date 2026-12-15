#include "gran/app/internal/layout_panel.hpp"
#include "gran/app/commands.hpp"
#include "gran/rhi/null/null_backend.hpp"

#include <array>

namespace gran::app::panel
{
    struct GpuSample
    {
        rhi::VideoMemoryInfo memory;
        std::uint64_t atlasBytes = 0;
        bool hasGpu = false;
    };

    struct CounterRow
    {
        const char* id;
        Message label;
        std::string text;
    };

    // Считываем счётчики одного окна в потоке рендера по запросу инспектора.
    // Read one window's counters on the render thread when the inspector requests them.
    static GpuSample sampleWindow(const AppWindow& win)
    {
        if (win.deviceLost || !win.renderer || !win.backend || dynamic_cast<const rhi::NullBackend*>(win.backend.get()))
            return {};
        return {win.backend->videoMemoryInfo(), win.renderer->atlasBytes(), true};
    }

    // Счётчики ресурсов окна и данные драйвера имеют независимые признаки доступности.
    // Window resource counters and driver data have independent availability flags.
    static std::array<CounterRow, 5> counterRows(const GpuSample& sample)
    {
        const auto bytes = [](bool available, std::uint64_t value) {
            return available ? i18n::format(Message::GPU_BYTES, {std::to_string(value)}) : i18n::format(Message::GPU_UNAVAILABLE);
        };
        const auto& memory = sample.memory;
        const bool resources = sample.hasGpu && memory.resourceBytesAvailable;
        const bool budget = sample.hasGpu && memory.budgetAvailable;
        return {{
            {"layout-gpu-atlas", Message::GPU_ATLAS, bytes(sample.hasGpu, sample.atlasBytes)},
            {"layout-gpu-textures", Message::GPU_TEXTURES, bytes(resources, memory.textureBytes)},
            {"layout-gpu-buffers", Message::GPU_BUFFERS, bytes(resources, memory.bufferBytes)},
            {"layout-gpu-budget", Message::GPU_BUDGET, bytes(budget, memory.budgetBytes)},
            {"layout-gpu-usage", Message::GPU_USAGE, bytes(budget, memory.usageBytes)}
        }};
    }

    // Каждое значение имеет отдельную подпись с областью измерения.
    // Each counter has a separate label identifying its scope.
    void gpuCountersPage(Element& tabs, const rhi::VideoMemoryInfo& memory, std::uint64_t atlasBytes, bool hasGpu)
    {
        auto& rows = page(tabs, Message::GPU_COUNTERS);
        rows.setAttribute("id", "layout-gpu-counters");
        button(rows, "refreshGpu", Message::GPU_REFRESH);
        for (const auto& counter : counterRows({memory, atlasBytes, hasGpu}))
        {
            child(rows, "Text").setTextContent(i18n::format(counter.label));
            auto& value = child(rows, "Text");
            value.setAttribute("id", counter.id);
            value.setTextContent(counter.text);
        }
    }

    void gpuCountersPage(Element& tabs, const AppWindow& win)
    {
        const auto sample = sampleWindow(win);
        gpuCountersPage(tabs, sample.memory, sample.atlasBytes, sample.hasGpu);
    }

    // Обновляем на месте, сохраняя вкладку, фокус и выбранный элемент.
    // Update in place to preserve the tab, focus and selected element.
    void refreshGpuCounters(AppWindow& win, ui::Node& dialog)
    {
        for (const auto& counter : counterRows(sampleWindow(win)))
            if (auto* value = ui::findNode(dialog, counter.id))
                writeProperty(*win.shared.owner, *value, "text", counter.text);
    }
}
