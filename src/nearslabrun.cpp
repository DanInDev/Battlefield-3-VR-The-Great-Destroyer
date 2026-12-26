// The held gun nearer than the world's near plane drawn in order: nearslab.h has the why and the sums.
#include "nearslabrun.h"

#include <algorithm>
#include <atomic>
#include <mutex>
#include <unordered_map>

#include "log.h"
#include "nearslab.h"
#include "skin.h"
#include "viewturn.h"

namespace nearslab {
namespace {

std::atomic<int> g_mode{0};
std::atomic<bool> g_near{false};     // the eye's near the gun, this frame
std::atomic<bool> g_unseen{false};    // a draw's view wasn't known, this frame: held off from the next for a while (Gate)
std::atomic<uint32_t> g_halves{0}, g_unknown{0}, g_other{0};
thread_local int t_uncut = 0;
struct WorldView {
    ID3D11Resource* resource = nullptr;
    uint8_t bytes[viewturn::kWorldViewBytes] = {};
};
thread_local WorldView t_world;
std::mutex g_gateMutex;
Gate g_gate;
int g_saidTimes = 0;
ULONGLONG g_said = 0;

// A rasterizer state cut at the near plane again: one kept for each.
ID3D11RasterizerState* Cut(ID3D11DeviceContext* ctx, ID3D11RasterizerState* state) {
    static std::mutex s_mutex;
    static std::unordered_map<ID3D11RasterizerState*, ID3D11RasterizerState*> s_made;
    if (!state)
        return nullptr;
    std::lock_guard lock(s_mutex);
    if (const auto it = s_made.find(state); it != s_made.end())
        return it->second;
    D3D11_RASTERIZER_DESC desc{};
    state->GetDesc(&desc);
    desc.DepthClipEnable = TRUE;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    ID3D11RasterizerState* made = nullptr;
    if (device) {
        device->CreateRasterizerState(&desc, &made);
        device->Release();
    }
    s_made[state] = made;
    return made;
}

bool Bound(ID3D11Buffer* const* slots, const ID3D11Resource* resource) {
    for (UINT i = 0; resource && i < D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT; ++i)
        if (slots[i] == resource)
            return true;
    return false;
}

}  // namespace

void SetWord(int mode) {
    mode = std::clamp(mode, 0, 2);
    if (g_mode.exchange(mode, std::memory_order_relaxed) == mode)
        return;
    g_unseen.store(false, std::memory_order_relaxed);
    g_near.store(false, std::memory_order_relaxed);
    {
        std::lock_guard lock(g_gateMutex);
        g_gate = Gate{};
        g_saidTimes = 0;
    }
    if (mode)
        Log("Near slab: on (nearslab %d): with the eye near the held gun, what's nearer than 6 cm of it drawn in its own order (the world's near plane as it was)", mode);
    else
        Log("Near slab: off: what's nearer than 6 cm of the held gun drawn over one another, as before");
}

void NoteWorldView(ID3D11Resource* resource, const void* bytes) {
    if (!g_mode.load(std::memory_order_relaxed))
        return;
    t_world.resource = resource;
    std::memcpy(t_world.bytes, bytes, sizeof(t_world.bytes));
}

void NoteGun(const float* eye, const float* rifle, const float* other, uint32_t frame) {
    const int mode = g_mode.load(std::memory_order_relaxed);
    if (!mode)
        return;
    const float distance = std::min(rifle ? EyeFrom(rifle, eye) : 1e9f, other ? EyeFrom(other, eye) : 1e9f);
    std::lock_guard lock(g_gateMutex);
    const float least = g_gate.least;
    const bool unseen = frame != g_gate.frame && g_unseen.exchange(false, std::memory_order_relaxed);
    const bool changed = g_gate.Note(frame, distance, unseen);
    g_near.store(g_gate.on, std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    if (unseen && g_gate.holds <= 5)
        Log("Near slab: a held gun's draw came with no view known: all of it left as before (a gun's depth and its colour must agree) for %u frames, then tried again",
            Gate::HoldOf(g_gate.holds - 1));
    if (changed && !unseen && g_saidTimes < 12) {
        ++g_saidTimes;
        Log(g_gate.on ? "Near slab: the eye %.0f cm from the held gun's line: drawn in two halves from here" : "Near slab: the eye %.0f cm from the held gun's line: drawn as before",
            std::min(least, 9.99f) * 100.0f);
    }
    if (mode == 2 && g_gate.on && now - g_said >= 1000) {
        g_said = now;
        Log("Near slab: in the last second %u draws in two halves, %u with another view (as before), %u with no view known", g_halves.exchange(0, std::memory_order_relaxed),
            g_other.exchange(0, std::memory_order_relaxed), g_unknown.exchange(0, std::memory_order_relaxed));
    }
}

void Uncut(int by) { t_uncut += by; }

bool Near() { return g_near.load(std::memory_order_relaxed); }

bool Draw(int which, ID3D11DeviceContext* ctx, const std::function<void()>& draw) {
    if (!Near() || t_uncut <= 0)
        return false;
    const int mode = g_mode.load(std::memory_order_relaxed);
    if (!mode)
        return false;
    // The draw's view: the per-view constants, or the view-projection alone, whichever of this thread's latest is bound (both when both are).
    ID3D11Resource* perView = nullptr;
    const uint8_t* perViewBytes = skin::LatestViewConstants(perView);
    ID3D11Buffer* slots[D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT] = {};
    ctx->VSGetConstantBuffers(0, D3D11_COMMONSHADER_CONSTANT_BUFFER_API_SLOT_COUNT, slots);
    const bool havePer = perViewBytes && Bound(slots, perView), haveWorld = Bound(slots, t_world.resource);
    for (ID3D11Buffer* b : slots)
        if (b)
            b->Release();
    if (!havePer && !haveWorld) {
        g_unknown.fetch_add(1, std::memory_order_relaxed);
        if (mode == 1)
            g_unseen.store(true, std::memory_order_relaxed);
        return false;
    }
    alignas(16) uint8_t per[viewturn::kPerViewBytes], world[viewturn::kWorldViewBytes];
    bool doPer = false, doWorld = false;
    if (havePer) {
        std::memcpy(per, perViewBytes, sizeof(per));
        doPer = NearBlock(reinterpret_cast<float*>(per));
    }
    if (haveWorld) {
        std::memcpy(world, t_world.bytes, sizeof(world));
        float* m = reinterpret_cast<float*>(world);
        doWorld = NearView(m, m);
    }
    if (!doPer && !doWorld) {
        g_other.fetch_add(1, std::memory_order_relaxed);
        return false;
    }
    D3D11_VIEWPORT kept[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT count = static_cast<UINT>(std::size(kept));
    ctx->RSGetViewports(&count, kept);
    ID3D11RasterizerState* state = nullptr;
    ctx->RSGetState(&state);
    ID3D11RasterizerState* const cut = Cut(ctx, state);
    bool done = false;
    if (cut && count) {
        ctx->RSSetState(cut);
        // The near half.
        D3D11_VIEWPORT close[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
        for (UINT i = 0; i < count; ++i) {
            close[i] = kept[i];
            close[i].MaxDepth = kept[i].MinDepth + kRange * (kept[i].MaxDepth - kept[i].MinDepth);
        }
        ctx->RSSetViewports(count, close);
        const auto withWorld = [&] {
            if (doWorld)
                done = skin::DrawWithCopy(which, ctx, t_world.resource, world, sizeof(world), draw);
            else
                draw(), done = true;
        };
        if (!doPer)
            withWorld();
        else if (!skin::DrawWithCopy(which, ctx, perView, per, sizeof(per), withWorld))
            done = false;
        ctx->RSSetViewports(count, kept);
        if (done) {
            draw();  // the far half: the game's own numbers, cut at its plane
            g_halves.fetch_add(1, std::memory_order_relaxed);
        }
        ctx->RSSetState(state);
    }
    if (state)
        state->Release();
    return done;
}

}  // namespace nearslab
