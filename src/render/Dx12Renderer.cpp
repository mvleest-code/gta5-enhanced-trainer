#include "render/Dx12Renderer.hpp"

#include "core/App.hpp"
#include "core/Logger.hpp"
#include "input/InputManager.hpp"
#include "render/ImGuiLayer.hpp"

#include <MinHook.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <wrl/client.h>

#include <atomic>
#include <format>
#include <mutex>
#include <vector>

using Microsoft::WRL::ComPtr;

namespace trainer::render {
namespace {

// vtable indices (stable COM ABI, see dxgi.h / dxgi1_2.h / dxgi1_4.h / d3d12.h)
constexpr int kPresentIdx = 8;          // IDXGISwapChain::Present
constexpr int kResizeBuffersIdx = 13;   // IDXGISwapChain::ResizeBuffers
constexpr int kPresent1Idx = 22;        // IDXGISwapChain1::Present1
constexpr int kResizeBuffers1Idx = 39;  // IDXGISwapChain3::ResizeBuffers1
constexpr int kExecuteCommandListsIdx = 10; // ID3D12CommandQueue::ExecuteCommandLists
constexpr UINT kSrvHeapSize = 64;
constexpr DWORD kResizeWaitMs = 500;

using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT);
using Present1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, const DXGI_PRESENT_PARAMETERS*);
using ResizeBuffersFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT);
using ResizeBuffers1Fn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain3*, UINT, UINT, UINT, DXGI_FORMAT, UINT, const UINT*, IUnknown* const*);
using ExecuteCommandListsFn = void(STDMETHODCALLTYPE*)(ID3D12CommandQueue*, UINT, ID3D12CommandList* const*);

PresentFn oPresent = nullptr;
Present1Fn oPresent1 = nullptr;
ResizeBuffersFn oResizeBuffers = nullptr;
ResizeBuffers1Fn oResizeBuffers1 = nullptr;
ExecuteCommandListsFn oExecuteCommandLists = nullptr;
void* gTargets[5] = {};

struct FrameContext {
    ComPtr<ID3D12CommandAllocator> allocator;
    ComPtr<ID3D12Resource> backBuffer;
    D3D12_CPU_DESCRIPTOR_HANDLE rtv{};
    UINT64 fenceValue = 0;
};

struct SrvAllocator {
    ID3D12DescriptorHeap* heap = nullptr;
    D3D12_CPU_DESCRIPTOR_HANDLE cpuStart{};
    D3D12_GPU_DESCRIPTOR_HANDLE gpuStart{};
    UINT increment = 0;
    std::vector<UINT> freeList;
};

struct State {
    std::mutex mutex; // serialises Present / Resize on the render thread(s)
    bool installed = false;
    bool failed = false;          // permanent failure: overlay disabled
    bool initialized = false;     // resources for current swap chain exist
    IDXGISwapChain3* swapChain = nullptr; // identity only (not AddRef'd)
    ComPtr<ID3D12Device> device;
    ComPtr<ID3D12CommandQueue> queue;
    ComPtr<ID3D12DescriptorHeap> rtvHeap;
    ComPtr<ID3D12DescriptorHeap> srvHeap;
    ComPtr<ID3D12GraphicsCommandList> commandList;
    ComPtr<ID3D12Fence> fence;
    HANDLE fenceEvent = nullptr;
    UINT64 fenceCounter = 0;
    std::vector<FrameContext> frames;
    DXGI_FORMAT rtvFormat = DXGI_FORMAT_UNKNOWN;
    HWND hwnd = nullptr;
    SrvAllocator srv;
    LARGE_INTEGER lastPresent{};
    LARGE_INTEGER qpcFreq{};
    float fpsAccum = 0;
    int fpsFrames = 0;
};
State& S() {
    static State s;
    return s;
}

// Last DIRECT queue that executed work on the calling thread / globally.
thread_local ID3D12CommandQueue* tlsLastDirectQueue = nullptr;
std::atomic<ID3D12CommandQueue*> gLastDirectQueue{nullptr};
thread_local bool tlsOwnSubmit = false;

void setStatus(const std::string& state, const std::string& detail = {}, bool active = false) {
    App::get().updateRendererStatus([&](RendererStatus& r) {
        r.state = state;
        if (!detail.empty()) r.detail = detail;
        r.active = active;
    });
}

void failOnce(const std::string& why) {
    State& s = S();
    if (!s.failed) log::error("renderer disabled: {}", why);
    s.failed = true;
    App::get().setMenuOpen(false);
    input::releaseCapture();
    App::get().updateRendererStatus([&](RendererStatus& r) {
        r.state = "failed";
        r.lastError = why;
        r.active = false;
    });
}

const char* formatName(DXGI_FORMAT f) {
    switch (f) {
    case DXGI_FORMAT_R8G8B8A8_UNORM: return "R8G8B8A8_UNORM";
    case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: return "R8G8B8A8_UNORM_SRGB";
    case DXGI_FORMAT_B8G8R8A8_UNORM: return "B8G8R8A8_UNORM";
    case DXGI_FORMAT_R10G10B10A2_UNORM: return "R10G10B10A2_UNORM (HDR10?)";
    case DXGI_FORMAT_R16G16B16A16_FLOAT: return "R16G16B16A16_FLOAT (scRGB HDR?)";
    default: return "other";
    }
}

void srvAlloc(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE* cpu, D3D12_GPU_DESCRIPTOR_HANDLE* gpu) {
    SrvAllocator& a = S().srv;
    if (a.freeList.empty()) { // should not happen with 64 slots; ImGui uses a handful
        cpu->ptr = 0;
        gpu->ptr = 0;
        return;
    }
    const UINT idx = a.freeList.back();
    a.freeList.pop_back();
    cpu->ptr = a.cpuStart.ptr + static_cast<SIZE_T>(idx) * a.increment;
    gpu->ptr = a.gpuStart.ptr + static_cast<UINT64>(idx) * a.increment;
}

void srvFree(ImGui_ImplDX12_InitInfo*, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE) {
    SrvAllocator& a = S().srv;
    a.freeList.push_back(static_cast<UINT>((cpu.ptr - a.cpuStart.ptr) / a.increment));
}

// Wait (bounded) until the GPU finished all overlay work.
bool waitForOverlayIdle(DWORD timeoutMs) {
    State& s = S();
    if (!s.fence || s.fenceCounter == 0) return true;
    if (s.fence->GetCompletedValue() >= s.fenceCounter) return true;
    if (FAILED(s.fence->SetEventOnCompletion(s.fenceCounter, s.fenceEvent))) return false;
    return WaitForSingleObject(s.fenceEvent, timeoutMs) == WAIT_OBJECT_0;
}

void releaseBackBuffers() {
    for (auto& f : S().frames) f.backBuffer.Reset();
}

void releaseAll() {
    State& s = S();
    if (s.initialized) {
        if (!waitForOverlayIdle(kResizeWaitMs)) log::warn("overlay GPU work did not finish within {} ms on release", kResizeWaitMs);
        ImGuiLayer::shutdownBackends();
    }
    s.frames.clear();
    s.commandList.Reset();
    s.rtvHeap.Reset();
    s.srvHeap.Reset();
    s.srv = {};
    s.fence.Reset();
    s.device.Reset();
    s.queue.Reset();
    s.initialized = false;
    s.swapChain = nullptr;
}

bool createBackBufferViews() {
    State& s = S();
    const UINT inc = s.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
    D3D12_CPU_DESCRIPTOR_HANDLE h = s.rtvHeap->GetCPUDescriptorHandleForHeapStart();
    for (UINT i = 0; i < s.frames.size(); ++i) {
        FrameContext& f = s.frames[i];
        if (FAILED(s.swapChain->GetBuffer(i, IID_PPV_ARGS(&f.backBuffer)))) return false;
        D3D12_RENDER_TARGET_VIEW_DESC rtvDesc{};
        rtvDesc.Format = s.rtvFormat;
        rtvDesc.ViewDimension = D3D12_RTV_DIMENSION_TEXTURE2D;
        f.rtv.ptr = h.ptr + static_cast<SIZE_T>(i) * inc;
        s.device->CreateRenderTargetView(f.backBuffer.Get(), &rtvDesc, f.rtv);
    }
    return true;
}

bool initForSwapChain(IDXGISwapChain3* sc) {
    State& s = S();
    ID3D12CommandQueue* queue = tlsLastDirectQueue ? tlsLastDirectQueue : gLastDirectQueue.load();
    if (!queue) return false; // no DIRECT queue observed yet: try again next frame

    if (FAILED(sc->GetDevice(IID_PPV_ARGS(&s.device)))) {
        failOnce("swap chain is not a D3D12 swap chain");
        return false;
    }
    ComPtr<ID3D12Device> queueDevice;
    if (FAILED(queue->GetDevice(IID_PPV_ARGS(&queueDevice))) || queueDevice.Get() != s.device.Get()) {
        s.device.Reset();
        return false; // queue belongs to another device; wait for the right one
    }
    s.queue = queue;

    DXGI_SWAP_CHAIN_DESC desc{};
    if (FAILED(sc->GetDesc(&desc))) return false;
    s.hwnd = desc.OutputWindow;
    s.rtvFormat = desc.BufferDesc.Format;
    s.swapChain = sc;
    s.frames.assign(desc.BufferCount, {});

    D3D12_DESCRIPTOR_HEAP_DESC rtvDesc{D3D12_DESCRIPTOR_HEAP_TYPE_RTV, desc.BufferCount, D3D12_DESCRIPTOR_HEAP_FLAG_NONE, 0};
    D3D12_DESCRIPTOR_HEAP_DESC srvDesc{D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV, kSrvHeapSize, D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE, 0};
    if (FAILED(s.device->CreateDescriptorHeap(&rtvDesc, IID_PPV_ARGS(&s.rtvHeap))) ||
        FAILED(s.device->CreateDescriptorHeap(&srvDesc, IID_PPV_ARGS(&s.srvHeap)))) {
        failOnce("CreateDescriptorHeap failed");
        return false;
    }
    s.srv.heap = s.srvHeap.Get();
    s.srv.cpuStart = s.srvHeap->GetCPUDescriptorHandleForHeapStart();
    s.srv.gpuStart = s.srvHeap->GetGPUDescriptorHandleForHeapStart();
    s.srv.increment = s.device->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
    s.srv.freeList.clear();
    for (UINT i = kSrvHeapSize; i > 0; --i) s.srv.freeList.push_back(i - 1);

    for (auto& f : s.frames)
        if (FAILED(s.device->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&f.allocator)))) {
            failOnce("CreateCommandAllocator failed");
            return false;
        }
    if (FAILED(s.device->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, s.frames[0].allocator.Get(), nullptr,
                                           IID_PPV_ARGS(&s.commandList))) ||
        FAILED(s.commandList->Close())) {
        failOnce("CreateCommandList failed");
        return false;
    }
    if (!s.fence && FAILED(s.device->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&s.fence)))) {
        failOnce("CreateFence failed");
        return false;
    }
    s.fenceCounter = 0;
    if (!s.fenceEvent) s.fenceEvent = CreateEventW(nullptr, FALSE, FALSE, nullptr);
    if (!createBackBufferViews()) {
        failOnce("GetBuffer failed");
        return false;
    }

    ImGui_ImplDX12_InitInfo info;
    info.Device = s.device.Get();
    info.CommandQueue = s.queue.Get();
    info.NumFramesInFlight = static_cast<int>(desc.BufferCount);
    info.RTVFormat = s.rtvFormat;
    info.DSVFormat = DXGI_FORMAT_UNKNOWN;
    info.SrvDescriptorHeap = s.srvHeap.Get();
    info.SrvDescriptorAllocFn = srvAlloc;
    info.SrvDescriptorFreeFn = srvFree;
    if (!ImGuiLayer::initBackends(s.hwnd, info)) {
        failOnce("ImGui backend init failed");
        return false;
    }
    if (!input::install(s.hwnd)) log::warn("input hook could not be installed; menu cannot be opened");

    s.initialized = true;
    const std::string detail = std::format("{}x{}, {} buffers, {}, queue {:p}", desc.BufferDesc.Width, desc.BufferDesc.Height,
                                           desc.BufferCount, formatName(s.rtvFormat), static_cast<void*>(queue));
    log::info("overlay initialised: {}", detail);
    setStatus("active", detail, true);
    return true;
}

void renderOverlay(IDXGISwapChain3* sc) {
    State& s = S();
    if (s.failed) return;
    if (s.initialized && sc != s.swapChain) {
        log::info("swap chain changed; re-initialising overlay");
        input::uninstall();
        releaseAll();
    }
    if (!s.initialized && !initForSwapChain(sc)) return;
    if (s.frames.empty() || !s.frames[0].backBuffer) {
        if (!createBackBufferViews()) return; // after resize
    }

    // FPS / frame time from real present intervals
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    if (s.lastPresent.QuadPart) {
        const float dt = static_cast<float>(now.QuadPart - s.lastPresent.QuadPart) / static_cast<float>(s.qpcFreq.QuadPart);
        s.fpsAccum += dt;
        if (++s.fpsFrames >= 30) {
            const float avg = s.fpsAccum / s.fpsFrames;
            App::get().frameTimeMs() = avg * 1000.0f;
            App::get().fps() = avg > 0 ? 1.0f / avg : 0.0f;
            s.fpsAccum = 0;
            s.fpsFrames = 0;
        }
    }
    s.lastPresent = now;

    if (!ImGuiLayer::wantsToDraw()) return; // menu closed and HUD off: no draws at all

    const UINT idx = sc->GetCurrentBackBufferIndex();
    if (idx >= s.frames.size()) return;
    FrameContext& f = s.frames[idx];
    if (s.fence->GetCompletedValue() < f.fenceValue) { // allocator still in use: skip, never block
        App::get().updateRendererStatus([](RendererStatus& r) { ++r.framesSkipped; });
        return;
    }

    DXGI_SWAP_CHAIN_DESC desc{};
    sc->GetDesc(&desc);
    if (!ImGuiLayer::buildFrame(static_cast<float>(desc.BufferDesc.Width), static_cast<float>(desc.BufferDesc.Height))) return;

    f.allocator->Reset();
    s.commandList->Reset(f.allocator.Get(), nullptr);
    D3D12_RESOURCE_BARRIER barrier{};
    barrier.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
    barrier.Transition.pResource = f.backBuffer.Get();
    barrier.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
    barrier.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
    barrier.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
    s.commandList->ResourceBarrier(1, &barrier);
    s.commandList->OMSetRenderTargets(1, &f.rtv, FALSE, nullptr);
    ID3D12DescriptorHeap* heaps[] = {s.srvHeap.Get()};
    s.commandList->SetDescriptorHeaps(1, heaps);
    ImGuiLayer::renderDrawData(s.commandList.Get());
    std::swap(barrier.Transition.StateBefore, barrier.Transition.StateAfter);
    s.commandList->ResourceBarrier(1, &barrier);
    s.commandList->Close();

    ID3D12CommandList* lists[] = {s.commandList.Get()};
    tlsOwnSubmit = true;
    s.queue->ExecuteCommandLists(1, lists);
    tlsOwnSubmit = false;
    s.queue->Signal(s.fence.Get(), ++s.fenceCounter);
    f.fenceValue = s.fenceCounter;
    App::get().updateRendererStatus([](RendererStatus& r) { ++r.framesRendered; });
}

// SEH wrapper (no C++ objects with destructors allowed in this frame).
bool renderOverlaySeh(IDXGISwapChain3* sc) {
    __try {
        renderOverlay(sc);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

void onPresent(IDXGISwapChain3* sc, UINT flags) {
    if (flags & DXGI_PRESENT_TEST) return;
    std::lock_guard lock(S().mutex);
    if (!renderOverlaySeh(sc)) failOnce("exception in overlay rendering"); // never take the game down
}

HRESULT STDMETHODCALLTYPE hkPresent(IDXGISwapChain3* sc, UINT sync, UINT flags) {
    onPresent(sc, flags);
    const HRESULT hr = oPresent(sc, sync, flags);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) failOnce("device removed/reset");
    return hr;
}

HRESULT STDMETHODCALLTYPE hkPresent1(IDXGISwapChain3* sc, UINT sync, UINT flags, const DXGI_PRESENT_PARAMETERS* p) {
    onPresent(sc, flags);
    const HRESULT hr = oPresent1(sc, sync, flags, p);
    if (hr == DXGI_ERROR_DEVICE_REMOVED || hr == DXGI_ERROR_DEVICE_RESET) failOnce("device removed/reset");
    return hr;
}

void beforeResize(IDXGISwapChain3* sc) {
    std::lock_guard lock(S().mutex);
    State& s = S();
    if (!s.initialized || sc != s.swapChain) return;
    if (!waitForOverlayIdle(kResizeWaitMs)) log::warn("overlay GPU work not idle before resize");
    releaseBackBuffers(); // the game's ResizeBuffers fails while we hold references
}

void afterResize(IDXGISwapChain3* sc, HRESULT hr) {
    std::lock_guard lock(S().mutex);
    State& s = S();
    if (!s.initialized || sc != s.swapChain) return;
    DXGI_SWAP_CHAIN_DESC desc{};
    if (FAILED(hr) || FAILED(sc->GetDesc(&desc)) || desc.BufferCount != s.frames.size() ||
        desc.BufferDesc.Format != s.rtvFormat) {
        // Buffer count / format changed: rebuild everything on next present.
        input::uninstall();
        releaseAll();
        return;
    }
    App::get().updateRendererStatus([&](RendererStatus& r) {
        r.detail = std::format("{}x{}, {} buffers, {}", desc.BufferDesc.Width, desc.BufferDesc.Height, desc.BufferCount,
                               formatName(desc.BufferDesc.Format));
    });
}

HRESULT STDMETHODCALLTYPE hkResizeBuffers(IDXGISwapChain3* sc, UINT n, UINT w, UINT h, DXGI_FORMAT fmt, UINT flags) {
    beforeResize(sc);
    const HRESULT hr = oResizeBuffers(sc, n, w, h, fmt, flags);
    afterResize(sc, hr);
    return hr;
}

HRESULT STDMETHODCALLTYPE hkResizeBuffers1(IDXGISwapChain3* sc, UINT n, UINT w, UINT h, DXGI_FORMAT fmt, UINT flags,
                                           const UINT* nodeMask, IUnknown* const* queues) {
    beforeResize(sc);
    const HRESULT hr = oResizeBuffers1(sc, n, w, h, fmt, flags, nodeMask, queues);
    afterResize(sc, hr);
    return hr;
}

void STDMETHODCALLTYPE hkExecuteCommandLists(ID3D12CommandQueue* q, UINT n, ID3D12CommandList* const* lists) {
    if (!tlsOwnSubmit) {
        const D3D12_COMMAND_QUEUE_DESC d = q->GetDesc();
        if (d.Type == D3D12_COMMAND_LIST_TYPE_DIRECT) {
            tlsLastDirectQueue = q;
            gLastDirectQueue.store(q);
        }
    }
    oExecuteCommandLists(q, n, lists);
}

// Reads vtables from a temporary, hidden D3D12 device/queue/swap chain.
// Nothing is presented and everything is released immediately.
bool findVtables(void** present, void** present1, void** resize, void** resize1, void** ecl) {
    WNDCLASSEXW wc{sizeof(wc), CS_HREDRAW | CS_VREDRAW, DefWindowProcW, 0, 0, GetModuleHandleW(nullptr),
                   nullptr, nullptr, nullptr, nullptr, L"CustomTrainerDummy", nullptr};
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPED, 0, 0, 64, 64, nullptr, nullptr, wc.hInstance, nullptr);
    bool ok = false;
    if (hwnd) {
        ComPtr<IDXGIFactory4> factory;
        ComPtr<ID3D12Device> device;
        ComPtr<ID3D12CommandQueue> queue;
        ComPtr<IDXGISwapChain1> sc1;
        ComPtr<IDXGISwapChain3> sc3;
        D3D12_COMMAND_QUEUE_DESC qd{D3D12_COMMAND_LIST_TYPE_DIRECT, 0, D3D12_COMMAND_QUEUE_FLAG_NONE, 0};
        DXGI_SWAP_CHAIN_DESC1 sd{};
        sd.Width = 64;
        sd.Height = 64;
        sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        sd.SampleDesc.Count = 1;
        sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
        sd.BufferCount = 2;
        sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
        if (SUCCEEDED(CreateDXGIFactory2(0, IID_PPV_ARGS(&factory))) &&
            SUCCEEDED(D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&device))) &&
            SUCCEEDED(device->CreateCommandQueue(&qd, IID_PPV_ARGS(&queue))) &&
            SUCCEEDED(factory->CreateSwapChainForHwnd(queue.Get(), hwnd, &sd, nullptr, nullptr, &sc1)) &&
            SUCCEEDED(sc1.As(&sc3))) {
            void** scVt = *reinterpret_cast<void***>(sc3.Get());
            void** qVt = *reinterpret_cast<void***>(queue.Get());
            *present = scVt[kPresentIdx];
            *resize = scVt[kResizeBuffersIdx];
            *present1 = scVt[kPresent1Idx];
            *resize1 = scVt[kResizeBuffers1Idx];
            *ecl = qVt[kExecuteCommandListsIdx];
            ok = true;
        }
    }
    if (hwnd) DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return ok;
}

} // namespace

bool install() {
    State& s = S();
    if (s.installed) return true;
    QueryPerformanceFrequency(&s.qpcFreq);
    setStatus("installing");
    void *present = nullptr, *present1 = nullptr, *resize = nullptr, *resize1 = nullptr, *ecl = nullptr;
    if (!findVtables(&present, &present1, &resize, &resize1, &ecl)) {
        failOnce("could not create temporary D3D12 objects to locate vtables");
        return false;
    }
    const MH_STATUS init = MH_Initialize();
    if (init != MH_OK && init != MH_ERROR_ALREADY_INITIALIZED) {
        failOnce(std::string("MH_Initialize: ") + MH_StatusToString(init));
        return false;
    }
    struct H { void* target; void* detour; void** original; const char* name; };
    const H hooks[] = {
        {ecl, reinterpret_cast<void*>(&hkExecuteCommandLists), reinterpret_cast<void**>(&oExecuteCommandLists), "ExecuteCommandLists"},
        {resize, reinterpret_cast<void*>(&hkResizeBuffers), reinterpret_cast<void**>(&oResizeBuffers), "ResizeBuffers"},
        {resize1, reinterpret_cast<void*>(&hkResizeBuffers1), reinterpret_cast<void**>(&oResizeBuffers1), "ResizeBuffers1"},
        {present1, reinterpret_cast<void*>(&hkPresent1), reinterpret_cast<void**>(&oPresent1), "Present1"},
        {present, reinterpret_cast<void*>(&hkPresent), reinterpret_cast<void**>(&oPresent), "Present"},
    };
    int i = 0;
    for (const H& h : hooks) {
        const MH_STATUS st = MH_CreateHook(h.target, h.detour, h.original);
        if (st != MH_OK) {
            failOnce(std::format("MH_CreateHook({}): {}", h.name, MH_StatusToString(st)));
            for (int j = 0; j < i; ++j) MH_RemoveHook(gTargets[j]);
            return false;
        }
        gTargets[i++] = h.target;
    }
    for (int j = 0; j < i; ++j) {
        const MH_STATUS st = MH_EnableHook(gTargets[j]);
        if (st != MH_OK) {
            failOnce(std::format("MH_EnableHook: {}", MH_StatusToString(st)));
            for (int k = 0; k < i; ++k) MH_DisableHook(gTargets[k]), MH_RemoveHook(gTargets[k]);
            return false;
        }
    }
    s.installed = true;
    log::info("render hooks installed (Present, Present1, ResizeBuffers, ResizeBuffers1, ExecuteCommandLists)");
    setStatus("waiting for first frame");
    return true;
}

void uninstall() {
    State& s = S();
    if (!s.installed) return;
    for (void* t : gTargets)
        if (t) MH_DisableHook(t);
    {
        std::lock_guard lock(s.mutex);
        input::uninstall();
        releaseAll();
    }
    for (void*& t : gTargets)
        if (t) MH_RemoveHook(t), t = nullptr;
    MH_Uninitialize();
    if (s.fenceEvent) CloseHandle(s.fenceEvent), s.fenceEvent = nullptr;
    s.installed = false;
    setStatus("uninstalled");
}

} // namespace trainer::render
