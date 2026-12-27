#include "d3d11_hook.h"
#include "crash.h"

#include <windows.h>
#include <d3d11_1.h>
#include <dxgi.h>
#include <MinHook.h>

#include "config.h"
#include "depth3d.h"
#include "effects.h"
#include "eyetonerun.h"
#include "gputime.h"
#include "itemcache.h"
#include "launchreport.h"
#include "log.h"
#include "overlay.h"
#include "owntable.h"
#include "pad.h"
#include "perfinfo.h"
#include "postpin.h"
#include "resizesafe.h"
#include "shaders.h"
#include "skin.h"
#include "togetherpolicy.h"
#include "window.h"
#include "xr_runtime.h"

#include <atomic>

namespace {

using PresentFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT);
using ResizeBuffersFn = HRESULT(STDMETHODCALLTYPE*)(IDXGISwapChain*, UINT, UINT, UINT, DXGI_FORMAT, UINT);

// IDXGISwapChain vtable slots.
constexpr int kPresentSlot = 8;
constexpr int kResizeBuffersSlot = 13;

PresentFn g_origPresent = nullptr;
ResizeBuffersFn g_origResizeBuffers = nullptr;
void* g_presentFunction = nullptr;  // DXGI's Present itself, as every swap chain's table holds it

// The start's throwaway picture chain (FindSwapChainVtable) is let go of here, on the game's drawing thread, right before a picture goes on through the other programs' hooks. EA's overlay
// (IGO32.dll) takes the end of any picture chain in the program for the end of the one it draws on, until the next picture shown; a change of the picture's size in between finds it holding the
// old picture still, fails, and the game ends with its box "DirectX Error" (2026-12-26, at a start in full screen: the start's own thread had let go of it 0.4 s before, and the game had shown
// no picture since).
std::atomic<IDXGISwapChain*> g_probe{nullptr};

void DropProbe() {
    if (!g_probe.load(std::memory_order_relaxed))
        return;
    if (IDXGISwapChain* probe = g_probe.exchange(nullptr))
        probe->Release();
}

// The mod's work on each frame, then on to next (the rest of the way to the game's own Present).
HRESULT PresentWork(IDXGISwapChain* swap, UINT syncInterval, UINT flags, PresentFn next) {
    // A test Present (the game asking whether its window can be seen, minimised or covered) shows nothing and
    // follows no new picture: the back buffer still holds the last frame as the mod left it, the stream view's
    // (streamview.cpp), which would go to the headset as both eyes and be cropped again. Passed straight on.
    if (flags & DXGI_PRESENT_TEST)
        return next(swap, syncInterval, flags);
    launchreport::GameDrew();  // the launch report's step 2, and its watch on the game's pictures
    skin::InstallTableHooks(swap);  // the second way of the draw hooks, once, when the first couldn't take them (skin.cpp)
    crash::KeepOnTop();
    vr::OnPresent(swap);
    itemcache::OnPresent(swap);
    gputime::FrameEnd();
    // How long the game's own Present takes once ours is done: handing frames to the headset
    // seemed to stall the game (about 18 ms a frame against 8 ms without), so time where.
    static LARGE_INTEGER frequency{};
    static double total = 0.0;
    static int calls = 0;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    DropProbe();
    LARGE_INTEGER t0, t1;
    QueryPerformanceCounter(&t0);
    // The game waits for the monitor's refresh (sync interval 1); a frame a little over one refresh
    // then waits for the next, capping it near 48 fps. The headset paces the game in VR, so the
    // desktop window needn't wait ([window] vsync=0).
    HRESULT hr = next(swap, config::Get().desktopVsync ? syncInterval : 0, flags);
    gputime::FrameStart(swap);
    QueryPerformanceCounter(&t1);
    total += 1000.0 * static_cast<double>(t1.QuadPart - t0.QuadPart) / static_cast<double>(frequency.QuadPart);
    if (++calls == 60) {
        Log("Game's own Present: %.2f ms a frame (sync interval %u)", total / calls, syncInterval);
        total = 0.0;
        calls = 0;
    }
    return hr;
}

// OBS's game capture (graphics-hook32.dll) and overlays hook the same Present function after the mod, so their
// code runs before ours: OBS took each frame before the mod's work on it (the orange markers in the user's
// videos, 2026-10-31), and would record both eyes side by side where the window shows the stream view
// (streamview.cpp). The game calls Present through its swap chain's table of functions, so the game's swap
// chain is given a table of its own at its first Present, a copy with ours for Present: ours runs before any
// hook in the function, and the call goes on through them (OBS records the finished frame) to the real
// Present. Coming back round to the hook in the function, the call passes straight on.
// A copy (owntable.h), and not the table every swap chain of the program shares, since 2026-12-26: Steam's
// overlay reads that shared table whenever another swap chain is made in the program (another program's overlay
// makes one for a moment, to find these functions). It took ours for the real Present, called it as such, and
// the two called each other till the stack was full and the game was gone.
struct TableHook {
    void** shared = nullptr;   // every swap chain's of its kind
    void** own = nullptr;      // the copy the game's looks into
    PresentFn next = nullptr;  // what the table held: the function itself, or another program's hook
};
TableHook g_tables[4];  // a swap chain of another kind would have a table of its own
thread_local bool t_inTable = false;
thread_local int t_rounds = 0;       // how often the picture on its way came back round to TablePresent
std::atomic<bool> g_goesRound{false};  // it did without an end once

// The real Present by its other door (IDXGISwapChain1::Present1, the same work), past the hooks that hand the picture round for ever: their overlays have drawn on it by now.
HRESULT PastTheHooks(IDXGISwapChain* swap, UINT syncInterval, UINT flags) {
    IDXGISwapChain1* one = nullptr;
    if (FAILED(swap->QueryInterface(IID_PPV_ARGS(&one))) || !one)
        return S_OK;  // (before Windows 8 without its platform update: the monitor's picture stays, the headset's goes on)
    const DXGI_PRESENT_PARAMETERS whole{};
    const HRESULT hr = one->Present1(syncInterval, flags, &whole);
    one->Release();
    return hr;
}

HRESULT STDMETHODCALLTYPE TablePresent(IDXGISwapChain* swap, UINT syncInterval, UINT flags) {
    // Back round inside the chain (another program's hook that calls this as its original): the work is done; on
    // through the function's own hooks to the real Present. Round again and again: one of them has taken ours
    // for the real one, and it would never end.
    if (t_inTable) {
        if (g_goesRound.load(std::memory_order_relaxed) || ++t_rounds > 3) {
            if (!g_goesRound.exchange(true))
                Log("Present: another program's overlay hands the picture back to the mod for ever; shown past it from here on");
            return PastTheHooks(swap, syncInterval, flags);
        }
        return reinterpret_cast<PresentFn>(g_presentFunction)(swap, syncInterval, flags);
    }
    void** table = *reinterpret_cast<void***>(swap);
    PresentFn next = reinterpret_cast<PresentFn>(g_presentFunction);  // through the function's hooks (OBS)
    for (const TableHook& t : g_tables)
        if (t.own && t.own == table && t.next)
            next = t.next;
    t_inTable = true;
    t_rounds = 0;
    HRESULT hr = PresentWork(swap, syncInterval, flags, next);
    t_inTable = false;
    return hr;
}

void HookTable(IDXGISwapChain* swap) {
    void** table = *reinterpret_cast<void***>(swap);
    TableHook* slot = nullptr;
    for (TableHook& t : g_tables) {
        if (t.own && t.own == table)
            return;  // done
        if (t.shared == table) {
            if (t.own)  // the game made its swap chain anew: the same copy
                owntable::Give(swap, t.own);
            return;
        }
        if (!t.shared && !slot)
            slot = &t;
    }
    if (!slot)
        return;
    slot->shared = table;
    void* held = nullptr;
    slot->own = owntable::Make(table, kPresentSlot, reinterpret_cast<void*>(&TablePresent), held);
    if (!slot->own) {
        Log("Present: the swap chain couldn't be given a table of its own (%lu): OBS still records each frame before the "
            "mod's work on it", GetLastError());
        return;
    }
    slot->next = reinterpret_cast<PresentFn>(held);
    owntable::Give(swap, slot->own);
    Log("Present: hooked in the swap chain's table too, ahead of other programs' hooks (OBS records the mod's "
        "finished frame)%s",
        held == g_presentFunction ? "" : "; the table held another program's hook, called after ours");
}

HRESULT STDMETHODCALLTYPE HookedPresent(IDXGISwapChain* swap, UINT syncInterval, UINT flags) {
    if (t_inTable)  // through TablePresent, which did the work: on to the real Present
        return g_origPresent(swap, syncInterval, flags);
    HookTable(swap);
    // (the work marked as begun here as well: whoever comes back round to TablePresent finds it done)
    t_inTable = true;
    t_rounds = 0;
    const HRESULT hr = PresentWork(swap, syncInterval, flags, g_origPresent);
    t_inTable = false;
    return hr;
}

// A test Present, that shows nothing, through every program's hooks as each picture goes: their overlays know the game's swap chain again (resizesafe.h).
bool Knock(IDXGISwapChain* swap) {
    const bool inside = t_inTable;
    t_inTable = true;
    if (!inside)
        t_rounds = 0;
    const HRESULT hr = reinterpret_cast<PresentFn>(g_presentFunction)(swap, 0, DXGI_PRESENT_TEST);
    t_inTable = inside;
    return SUCCEEDED(hr);
}

HRESULT STDMETHODCALLTYPE HookedResizeBuffers(IDXGISwapChain* swap, UINT count, UINT width, UINT height,
                                              DXGI_FORMAT format, UINT flags) {
    vr::OnResize();
    overlay::BeforeResize();
    // The window fitted to the monitor (window.cpp): the game's picture stays the size it's told its window is (the
    // headset's), whatever it asks for: none, to take the window's own, or a size it found some other way.
    DXGI_SWAP_CHAIN_DESC sd{};
    int toldWidth = 0, toldHeight = 0;
    if (SUCCEEDED(swap->GetDesc(&sd)) && window::GameSize(sd.OutputWindow, toldWidth, toldHeight) &&
        (width != static_cast<UINT>(toldWidth) || height != static_cast<UINT>(toldHeight))) {
        static int s_logged = 0;
        if (s_logged < 8) {
            ++s_logged;
            Log("Window: the game asked for a %ux%u picture; kept at %dx%d, the size it's told its window is (the "
                "window fitted to the monitor)",
                width, height, toldWidth, toldHeight);
        }
        width = static_cast<UINT>(toldWidth);
        height = static_cast<UINT>(toldHeight);
    }
    resizesafe::Did did;
    const HRESULT hr = resizesafe::Do(
        swap, [&] { return g_origResizeBuffers(swap, count, width, height, format, flags); }, [&] { return Knock(swap); }, did);
    static int s_said = 0;
    if (did != resizesafe::Did::kAtOnce && s_said < 8) {
        ++s_said;
        Log("Window: the game's picture couldn't be given its new size (%ux%u) at once, something still held the old one: %s", width, height,
            did == resizesafe::Did::kAgain          ? "taken off the pipeline, and then it could"
            : did == resizesafe::Did::kAfterKnock ? "another program's overlay; told of the game's swap chain again it let go, and then it could"
                                                    : "nor with it taken off the pipeline and the overlays told again: CHECK");
    }
    return hr;
}

// ID3D11DeviceContext vtable slots.
constexpr int kDrawIndexedSlot = 12;
constexpr int kDrawSlot = 13;
constexpr int kMapSlot = 14;
constexpr int kUnmapSlot = 15;
constexpr int kDrawIndexedInstancedSlot = 20;
constexpr int kDrawInstancedSlot = 21;
constexpr int kDrawIndexedInstancedIndirectSlot = 39;
constexpr int kDrawInstancedIndirectSlot = 40;
constexpr int kCopySubresourceRegionSlot = 46;
constexpr int kCopyResourceSlot = 47;
constexpr int kUpdateSubresourceSlot = 48;
constexpr int kCopyStructureCountSlot = 49;
constexpr int kClearDepthStencilViewSlot = 53;
constexpr int kExecuteCommandListSlot = 58;
constexpr int kFinishCommandListSlot = 114;
// ID3D11DeviceContext1, after the 115 of ID3D11DeviceContext.
constexpr int kCopySubresourceRegion1Slot = 115;
constexpr int kUpdateSubresource1Slot = 116;
constexpr int kDiscardResourceSlot = 117;

// Functions of the immediate context and of deferred contexts (which BF3 records draws on from
// several threads); they may be different functions.
struct ContextFunctions {
    void* map[2];
    void* unmap[2];
    void* drawIndexed[2];
    void* clearDepth[2];
    effects::DrawFunctions draws;
    postpin::Targets writes;  // the other ways a constant buffer is written, and the command lists (postpin.cpp)
    void* createPixelShader;  // the device's (shaders.cpp)
    void* createVertexShader;
    void* createTexture2D;
    void* createInputLayout;  // (m67kit.h: the layouts' elements kept while the M67's kit is learnt)
};

// ID3D11Device vtable slots.
constexpr int kCreatePixelShaderSlot = 15, kCreateVertexShaderSlot = 12, kCreateTexture2DSlot = 5, kCreateInputLayoutSlot = 11;

void TakeDraws(void** table, int which, effects::DrawFunctions& d) {
    d.draw[which] = table[kDrawSlot];
    d.drawInstanced[which] = table[kDrawInstancedSlot];
    d.drawIndexedInstanced[which] = table[kDrawIndexedInstancedSlot];
    d.drawIndexedIndirect[which] = table[kDrawIndexedInstancedIndirectSlot];
    d.drawIndirect[which] = table[kDrawInstancedIndirectSlot];
}

// A context's ways of writing a resource besides Map, and its command lists (postpin.cpp); the 11.1 ones only from a context that has them.
void TakeWrites(ID3D11DeviceContext* context, int which, postpin::Targets& w) {
    void** table = *reinterpret_cast<void***>(context);
    w.updateSubresource[which] = table[kUpdateSubresourceSlot];
    w.copyResource[which] = table[kCopyResourceSlot];
    w.copySubresourceRegion[which] = table[kCopySubresourceRegionSlot];
    w.copyStructureCount[which] = table[kCopyStructureCountSlot];
    w.executeCommandList[which] = table[kExecuteCommandListSlot];
    w.finishCommandList[which] = table[kFinishCommandListSlot];
    // Not left as another context's when this one has none (postpin then follows nothing rather than guess).
    w.updateSubresource1[which] = w.copySubresourceRegion1[which] = w.discardResource[which] = nullptr;
    ID3D11DeviceContext1* context1 = nullptr;
    if (SUCCEEDED(context->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&context1))) && context1) {
        void** table1 = *reinterpret_cast<void***>(context1);
        w.updateSubresource1[which] = table1[kUpdateSubresource1Slot];
        w.copySubresourceRegion1[which] = table1[kCopySubresourceRegion1Slot];
        w.discardResource[which] = table1[kDiscardResourceSlot];
        context1->Release();
    }
}

// Swap chain and device context methods are shared by every object of their kind from
// d3d11.dll and dxgi.dll, so a throwaway device on a hidden window is enough to find them.
bool FindSwapChainVtable(void**& vtable, ContextFunctions& contexts) {
    WNDCLASSEXW wc{sizeof(wc)};
    wc.lpfnWndProc = DefWindowProcW;
    wc.hInstance = GetModuleHandleW(nullptr);
    wc.lpszClassName = L"bf3vr_dummy";
    RegisterClassExW(&wc);
    HWND hwnd = CreateWindowExW(0, wc.lpszClassName, L"", WS_OVERLAPPEDWINDOW, 0, 0, 64, 64,
                                nullptr, nullptr, wc.hInstance, nullptr);

    DXGI_SWAP_CHAIN_DESC sd{};
    sd.BufferCount = 1;
    sd.BufferDesc.Width = 64;
    sd.BufferDesc.Height = 64;
    sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
    sd.OutputWindow = hwnd;
    sd.SampleDesc.Count = 1;
    sd.Windowed = TRUE;
    sd.SwapEffect = DXGI_SWAP_EFFECT_DISCARD;

    IDXGISwapChain* swap = nullptr;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, nullptr, 0,
                                               D3D11_SDK_VERSION, &sd, &swap, &device, nullptr, &context);
    bool ok = SUCCEEDED(hr);
    if (ok) {
        vtable = *reinterpret_cast<void***>(swap);
        void** immediate = *reinterpret_cast<void***>(context);
        contexts.map[0] = contexts.map[1] = immediate[kMapSlot];
        contexts.unmap[0] = contexts.unmap[1] = immediate[kUnmapSlot];
        contexts.drawIndexed[0] = contexts.drawIndexed[1] = immediate[kDrawIndexedSlot];
        contexts.clearDepth[0] = contexts.clearDepth[1] = immediate[kClearDepthStencilViewSlot];
        TakeDraws(immediate, 0, contexts.draws);
        TakeDraws(immediate, 1, contexts.draws);
        TakeWrites(context, 0, contexts.writes);
        TakeWrites(context, 1, contexts.writes);
        contexts.createPixelShader = (*reinterpret_cast<void***>(device))[kCreatePixelShaderSlot];
        contexts.createVertexShader = (*reinterpret_cast<void***>(device))[kCreateVertexShaderSlot];
        contexts.createTexture2D = (*reinterpret_cast<void***>(device))[kCreateTexture2DSlot];
        contexts.createInputLayout = (*reinterpret_cast<void***>(device))[kCreateInputLayoutSlot];
        ID3D11DeviceContext* deferred = nullptr;
        if (SUCCEEDED(device->CreateDeferredContext(0, &deferred))) {
            void** table = *reinterpret_cast<void***>(deferred);
            contexts.map[1] = table[kMapSlot];
            contexts.unmap[1] = table[kUnmapSlot];
            contexts.drawIndexed[1] = table[kDrawIndexedSlot];
            contexts.clearDepth[1] = table[kClearDepthStencilViewSlot];
            TakeDraws(table, 1, contexts.draws);
            TakeWrites(deferred, 1, contexts.writes);
            deferred->Release();
        }
        g_probe = swap;  // (let go of by the game's drawing thread: DropProbe)
        context->Release();
        device->Release();
    } else {
        Log("Dummy D3D11 device creation failed: 0x%08X", static_cast<unsigned>(hr));
    }

    DestroyWindow(hwnd);
    UnregisterClassW(wc.lpszClassName, wc.hInstance);
    return ok;
}

}

namespace hooks {

bool Install() {
    void** vtable = nullptr;
    ContextFunctions contexts{};
    if (!FindSwapChainVtable(vtable, contexts))
        return false;

    if (MH_Initialize() != MH_OK) {
        Log("MH_Initialize failed");
        return false;
    }
    g_presentFunction = vtable[kPresentSlot];
    if (MH_CreateHook(vtable[kPresentSlot], &HookedPresent, reinterpret_cast<void**>(&g_origPresent)) != MH_OK ||
        MH_CreateHook(vtable[kResizeBuffersSlot], &HookedResizeBuffers,
                      reinterpret_cast<void**>(&g_origResizeBuffers)) != MH_OK) {
        Log("MH_CreateHook failed");
        return false;
    }
    // Constant buffer uploads, for the skinning research (skin.cpp). Not fatal if it fails.
    bool skinHooked = skin::InstallHooks(contexts.map, contexts.unmap, contexts.drawIndexed);
    // Depth clears, to find the depth buffer for depth-based 3D (depth3d.cpp).
    bool depthHooked = depth3d::InstallHooks(contexts.clearDepth);
    // The game's memory statistics, from a copy (perfinfo.cpp).
    bool statsHooked = perfinfo::Install();
    // The other draw calls, for the gun's effects (effects.cpp). Not fatal if it fails.
    effects::InstallHooks(contexts.draws);
    itemcache::Install();  // (before the first shader: it keeps their bytecode)
    // The game's pixel shaders by their bytecode, to know the lens flare's from run to run (shaders.cpp).
    shaders::InstallHook(contexts.createPixelShader);
    shaders::InstallVertexHook(contexts.createVertexShader);
    shaders::InstallTextureHook(contexts.createTexture2D);
    // The input layouts' elements: the campaign's M67 kit keeps them while it's learnt (m67kit.h), together mode's saved items ([together] saved items, #129).
    // Not fatal: no kit learnt (said).
    if (togetherpolicy::Current() == togetherpolicy::Mode::kCampaign || config::Get().togetherSavedItems)
        shaders::InstallLayoutHook(contexts.createInputLayout);
    // UpdateSubresource, the copies and the command lists, so the vignette's pin knows every write of its buffers (postpin.cpp). Not fatal if it fails.
    // Only where the pin can be in use at all ([stereo] pin_effects: by default a picture drawn wider than 100 degrees): at the picture's base width none of these is hooked.
    if (config::Get().pinEffects || eyetonerun::On()) {
        postpin::InstallHooks(contexts.writes, skinHooked);
    } else {
        Log("Post pin: not in use at this picture width ([stereo] pin_effects off): the writes of constant buffers are not followed, nothing of theirs is hooked");
        postpin::KeepTargets(contexts.writes, skinHooked);  // (hooked if weapon.txt's "eyefx" and its two are switched on later)
    }
    if (MH_EnableHook(MH_ALL_HOOKS) != MH_OK) {
        Log("MH_EnableHook failed");
        return false;
    }
    // The shaders the game had made by now, on a quick PC with the mod in after them (shaders.cpp).
    shaders::LearnMadeBefore();
    // The walking stick's controller, there before the game looks for its controllers (pad.cpp).
    pad::Install();
    Log("Present/ResizeBuffers hooked%s%s%s", skinHooked ? ", Map/Unmap/DrawIndexed hooked" : "",
        depthHooked ? ", ClearDepthStencilView hooked" : "", statsHooked ? ", GetPerformanceInfo hooked" : "");
    return true;
}

}
