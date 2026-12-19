#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <d3d12.h>
#include <dxgi1_6.h>
#include <psapi.h>
#include <wrl/client.h>
#include <cstdio>
#include <stdexcept>

using Microsoft::WRL::ComPtr;

static void check(HRESULT result) {
    if (FAILED(result)) throw std::runtime_error("D3D12 or DXGI call failed");
}

static void mark(const char* stage) {
    PROCESS_MEMORY_COUNTERS_EX memory{};
    if (!GetProcessMemoryInfo(GetCurrentProcess(), reinterpret_cast<PROCESS_MEMORY_COUNTERS*>(&memory),
                              sizeof(memory))) throw std::runtime_error("GetProcessMemoryInfo failed");
    std::printf("%s,%llu\n", stage, static_cast<unsigned long long>(memory.PrivateUsage));
    std::fflush(stdout);
}

struct Graphics {
    ComPtr<IDXGIFactory6> factory;
    ComPtr<IDXGIAdapter1> adapter;
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<IDXGISwapChain3> swap;
    ComPtr<ID3D12DescriptorHeap> descriptors;
    ComPtr<ID3D12Resource> buffers[3];
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12GraphicsCommandList> commands;
    ComPtr<ID3D12Fence> fence;
};

static void openDevice(Graphics& g) {
    check(CreateDXGIFactory2(0, IID_PPV_ARGS(&g.factory)));
    check(g.factory->EnumAdapterByGpuPreference(0, DXGI_GPU_PREFERENCE_HIGH_PERFORMANCE,
                                              IID_PPV_ARGS(&g.adapter)));
    DXGI_ADAPTER_DESC1 desc{};
    check(g.adapter->GetDesc1(&desc));
    if (desc.VendorId != 0x1002 || (desc.Flags & DXGI_ADAPTER_FLAG_SOFTWARE))
        throw std::runtime_error("Expected the hardware AMD adapter");
    std::fprintf(stderr, "adapter=%ls, luid=%08lx:%08lx\n", desc.Description,
                 static_cast<unsigned long>(desc.AdapterLuid.HighPart), desc.AdapterLuid.LowPart);
    mark("factory_adapter");
    check(D3D12CreateDevice(g.adapter.Get(), D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&g.device)));
    mark("device");
    D3D12_COMMAND_QUEUE_DESC queue{};
    check(g.device->CreateCommandQueue(&queue, IID_PPV_ARGS(&g.queue)));
    mark("direct_queue");
}

static void openSwap(Graphics& g, HWND window) {
    BOOL tearing = FALSE;
    check(g.factory->CheckFeatureSupport(DXGI_FEATURE_PRESENT_ALLOW_TEARING, &tearing, sizeof(tearing)));
    DXGI_SWAP_CHAIN_DESC1 desc{};
    desc.Width = 960; desc.Height = 620; desc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    desc.SampleDesc.Count = 1; desc.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    desc.BufferCount = 3; desc.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
    desc.Flags = tearing ? DXGI_SWAP_CHAIN_FLAG_ALLOW_TEARING : 0;
    ComPtr<IDXGISwapChain1> basic;
    check(g.factory->CreateSwapChainForHwnd(g.queue.Get(), window, &desc, nullptr, nullptr, &basic));
    check(basic.As(&g.swap));
    mark("swap_chain");
    D3D12_DESCRIPTOR_HEAP_DESC rtv{};
    rtv.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; rtv.NumDescriptors = 3;
    check(g.device->CreateDescriptorHeap(&rtv, IID_PPV_ARGS(&g.descriptors)));
    auto cpu = g.descriptors->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < 3; ++i) {
        check(g.swap->GetBuffer(i, IID_PPV_ARGS(&g.buffers[i])));
        g.device->CreateRenderTargetView(g.buffers[i].Get(), nullptr, cpu);
        cpu.ptr += g.device->GetDescriptorHandleIncrementSize(rtv.Type);
    }
    mark("render_target_views");
}

static void clearAndPresent(Graphics& g) {
    check(g.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&g.allocator)));
    mark("command_allocator");
    check(g.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, g.allocator.Get(), nullptr,
                                     IID_PPV_ARGS(&g.commands)));
    mark("command_list");
    UINT index = g.swap->GetCurrentBackBufferIndex();
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition = {g.buffers[index].Get(), D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES,
                          D3D12_RESOURCE_STATE_PRESENT, D3D12_RESOURCE_STATE_RENDER_TARGET};
    g.commands->ResourceBarrier(1, &barrier);
    auto target = g.descriptors->GetCPUDescriptorHandleForHeapStart();
    target.ptr += index * g.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    const float color[] = {0.125f, 0.157f, 0.188f, 1};
    g.commands->ClearRenderTargetView(target, color, 0, nullptr);
    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    g.commands->ResourceBarrier(1, &barrier);
    check(g.commands->Close());
    mark("record_clear_barriers_close");
    ID3D12CommandList* lists[] = {g.commands.Get()};
    g.queue->ExecuteCommandLists(1, lists);
    mark("execute_command_lists");
    check(g.swap->Present(1, 0));
    mark("first_present");
    check(g.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&g.fence)));
    check(g.queue->Signal(g.fence.Get(), 1));
    check(g.fence->SetEventOnCompletion(1, nullptr));
    mark("clear_present_fence");
}

static LRESULT CALLBACK windowProc(HWND hwnd, UINT msg, WPARAM w, LPARAM l) {
    if (msg == WM_DESTROY) { PostQuitMessage(0); return 0; }
    return DefWindowProcW(hwnd, msg, w, l);
}

int main() {
    try {
        SetProcessDPIAware();
        mark("process_entry");
        WNDCLASSW cls{};
        cls.lpfnWndProc = windowProc; cls.hInstance = GetModuleHandleW(nullptr);
        cls.lpszClassName = L"GranBenchNativeD3D12";
        if (!RegisterClassW(&cls)) return 1;
        RECT size{0, 0, 960, 620};
        AdjustWindowRect(&size, WS_OVERLAPPEDWINDOW, FALSE);
        HWND hwnd = CreateWindowW(cls.lpszClassName, L"D3D12 memory benchmark", WS_OVERLAPPEDWINDOW,
            20, 20, size.right - size.left, size.bottom - size.top, nullptr, nullptr, cls.hInstance, nullptr);
        if (!hwnd) return 1;
        mark("win32_window");
        Graphics graphics;
        openDevice(graphics);
        openSwap(graphics, hwnd);
        ShowWindow(hwnd, SW_SHOWNORMAL);
        mark("window_shown");
        clearAndPresent(graphics);
        MSG message{};
        while (GetMessageW(&message, nullptr, 0, 0) > 0) DispatchMessageW(&message);
    } catch (const std::exception& error) { std::fprintf(stderr, "%s\n", error.what()); return 1; }
    return 0;
}
