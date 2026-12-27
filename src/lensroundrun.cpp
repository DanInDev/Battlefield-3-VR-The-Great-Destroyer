// The dirt and the drops on the glass round: the draw's side and the word (lensround.h has the why and the sizes).
#include "lensround.h"

#include <windows.h>
#include <d3d11.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <mutex>
#include <vector>

#include "dirtpatch.h"
#include "handleap.h"
#include "lensfitrun.h"
#include "log.h"
#include "overlay.h"
#include "scopeview.h"
#include "shaders.h"
#include "skin.h"
#include "views.h"

namespace lensround {
namespace {

std::atomic<bool> g_on{kOnByDefault};
std::mutex g_mutex;
struct Own {  // under g_mutex: the mod's own things on one graphics device
    ID3D11Device* device = nullptr;
    ID3D11Buffer* view[2] = {};  // for the dirt, and for the drops (a held draw of theirs is made again later: overlay.cpp)
    struct Mirror {
        ID3D11SamplerState *from = nullptr, *to = nullptr;  // (from: held, so its address stays its own)
    } mirrors[16];
};
Own g_own;
bool g_said[2] = {}, g_saidWhy[2] = {};

ID3D11Buffer* View(ID3D11Device* device, Kind kind) {
    if (g_own.device != device) {
        for (ID3D11Buffer*& b : g_own.view)
            if (b)
                b->Release(), b = nullptr;
        for (Own::Mirror& m : g_own.mirrors) {
            if (m.from)
                m.from->Release();
            if (m.to)
                m.to->Release();
            m = {};
        }
        if (g_own.device)
            g_own.device->Release();
        device->AddRef();
        g_own.device = device;
    }
    ID3D11Buffer*& own = g_own.view[kind == Kind::kDrops];
    if (!own) {
        const D3D11_BUFFER_DESC d{kViewBytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        if (FAILED(device->CreateBuffer(&d, nullptr, &own)))
            own = nullptr;
    }
    return own;
}
// The game's sampler, but back and forth past the pattern's end; itself when it can't be made.
ID3D11SamplerState* Mirrored(ID3D11Device* device, ID3D11SamplerState* from) {
    if (!from)
        return nullptr;
    for (Own::Mirror& m : g_own.mirrors) {
        if (m.from == from)
            return m.to ? m.to : from;
        if (m.from)
            continue;
        D3D11_SAMPLER_DESC d{};
        from->GetDesc(&d);
        d.AddressU = d.AddressV = D3D11_TEXTURE_ADDRESS_MIRROR;
        if (FAILED(device->CreateSamplerState(&d, &m.to)))
            m.to = nullptr;
        from->AddRef();
        m.from = from;
        return m.to ? m.to : from;
    }
    return from;
}

void SayWhyNot(Kind kind, const char* why) {
    const bool drops = kind == Kind::kDrops;
    {
        std::lock_guard lock(g_mutex);
        if (g_saidWhy[drops])
            return;
        g_saidWhy[drops] = true;
    }
    Log("Glass: the %s left as the game lays them over the picture: %s (lensround)", drops ? "drops" : "dirt's spots", why);
}

// The dirt's shaders as the game made them, and with their pattern to be moved (dirtpatch.h).
struct Dirt {
    uint64_t sum = 0;
    std::vector<uint8_t> code;
    ID3D11PixelShader* made = nullptr;
    bool never = false;  // not as read, or Direct3D doesn't take it
};
std::mutex g_dirtMutex;
std::vector<Dirt> g_dirt;           // under it, as the device
ID3D11Device* g_dirtDevice = nullptr;

constexpr float kThere = 0.002f;  // a window moved by less than this share of the picture isn't
bool Off(int eye, float& right, float& up) {
    return lensfitrun::WholeAhead() && views::OffCentre(eye, right, up) && (std::fabs(right) > kThere || std::fabs(up) > kThere);
}
// The drops' draw now under way on this thread (Bigger).
struct Drops {
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11Buffer* own = nullptr;
    Screen now;
    float view[kViewBytes / 4];
};
thread_local Drops t_drops;
void Count(float* view, Screen now, float bigger) {
    float* screen = view + kScreenAt / 4;
    now.wide *= bigger, now.high *= bigger;
    screen[0] = now.wide, screen[1] = now.high, screen[2] = 1.0f / now.wide, screen[3] = 1.0f / now.high;
}
void Again(float bigger) {
    if (!t_drops.ctx || !(bigger > 0.0f))
        return;
    Count(t_drops.view, t_drops.now, bigger);
    t_drops.ctx->UpdateSubresource(t_drops.own, 0, nullptr, t_drops.view, 0, 0);
}
// The one that can be moved, for this draw; null: none (yet).
ID3D11PixelShader* MovedShader(uint64_t sum) {
    std::lock_guard lock(g_dirtMutex);
    for (const Dirt& d : g_dirt)
        if (d.sum == sum)
            return d.made;
    return nullptr;
}

}  // namespace

void NoteShader(ID3D11PixelShader* ps, uint64_t checksum, const void* code, size_t size) {
    if (!ps || !code || !size || Of(checksum, kDirtCount) != Kind::kDirt)
        return;
    std::lock_guard lock(g_dirtMutex);
    if (!g_dirtDevice)
        ps->GetDevice(&g_dirtDevice);
    for (const Dirt& d : g_dirt)
        if (d.sum == checksum)
            return;
    Dirt d;
    d.sum = checksum;
    d.code.assign(static_cast<const uint8_t*>(code), static_cast<const uint8_t*>(code) + size);
    g_dirt.push_back(std::move(d));
}

void Step() {
    float right = 0.0f, up = 0.0f;
    if (!g_on.load(std::memory_order_relaxed) || !Off(0, right, up))
        return;
    std::vector<uint8_t> code;
    uint64_t sum = 0;
    ID3D11Device* device = nullptr;
    {
        std::lock_guard lock(g_dirtMutex);
        for (const Dirt& d : g_dirt)
            if (!d.made && !d.never) {
                code = d.code, sum = d.sum, device = g_dirtDevice;
                break;
            }
    }
    if (!sum || !device)
        return;
    std::vector<uint8_t> changed;
    ID3D11PixelShader* made = nullptr;
    const bool ok = dirtpatch::Make(code.data(), code.size(), changed) && SUCCEEDED(device->CreatePixelShader(changed.data(), changed.size(), nullptr, &made)) && made;
    if (ok)
        shaders::NoteAs(made, sum);  // (whoever tells the game's flares by their shaders takes it for the game's own)
    std::lock_guard lock(g_dirtMutex);
    size_t done = 0, never = 0;
    for (Dirt& d : g_dirt) {
        if (d.sum == sum)
            d.made = made, d.never = !ok;
        done += d.made != nullptr, never += d.never;
    }
    if (!ok)
        Log("Glass: the dirt's shader %016llx isn't as read: its pattern stays where the picture's corner has it, another place for each eye (lensround)", static_cast<unsigned long long>(sum));
    static int s_said = 0;
    if (done + never == g_dirt.size() && s_said < 4) {
        ++s_said;
        Log("Glass: %zu of the %zu shaders that show dirt in a light made ready to have its pattern about straight ahead, in one direction for both eyes", done, g_dirt.size());
    }
}

void ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "lensround", kOnByDefault);
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Glass: the dirt and the drops on it %s (weapon.txt lensround)", on ? "round, as wide as in the flat game" : "as the game lays them over the picture (0)");
}

Guard::Guard(ID3D11DeviceContext* ctx, unsigned count) {
    if (!Counts(count) || !g_on.load(std::memory_order_relaxed) || scopeview::Drawing())
        return;
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    if (!ps)
        return;
    const uint64_t sum = shaders::ChecksumOf(ps);
    ps->Release();
    const Kind kind = Of(sum, count);
    if (kind == Kind::kNone)
        return;
    ID3D11Buffer* bound = nullptr;
    ctx->PSGetConstantBuffers(kViewSlot, 1, &bound);
    D3D11_BUFFER_DESC desc{};
    if (bound)
        bound->GetDesc(&desc);
    ID3D11Resource* latest = nullptr;
    const uint8_t* bytes = skin::LatestViewConstants(latest);
    if (!bytes || desc.ByteWidth != kViewBytes) {
        if (bound)
            bound->Release();
        SayWhyNot(kind, !bytes ? "no view's constants read yet" : "the shader's constants aren't as read");
        return;
    }
    float view[kViewBytes / 4];
    std::memcpy(view, bytes, sizeof(view));
    D3D11_VIEWPORT port{};
    UINT ports = 1;
    ctx->RSGetViewports(&ports, &port);
    float* screen = view + kScreenAt / 4;
    // (Bound is a buffer of its own, not the one read last: the time in it is the same; the angle is taken if it fits this picture, and for the dirt the size is the picture's.)
    const bool other = latest != bound && kind == Kind::kDirt;
    const Screen read{other ? port.Width : screen[0], other ? port.Height : screen[1]};
    Screen now;
    const Why why = Size(kind, read, port.Width, port.Height, view[kProjectionAt / 4], view[kProjectionAt / 4 + 5], now);
    if (why != Why::kDone) {
        bound->Release();
        if (why != Why::kAsFlat)
            SayWhyNot(kind, why == Why::kNoSize ? "no size read for the picture" : "the view read last isn't this picture's");
        return;
    }
    Count(view, now, kind == Kind::kDrops && detail::t_bigger > 0.0f ? detail::t_bigger : 1.0f);
    // The dirt's pattern about straight ahead, in a picture that isn't. (A flare is drawn into the light of the eye's own view, before that picture is put onto the window.)
    float right = 0.0f, up = 0.0f;
    ID3D11PixelShader* moved = nullptr;
    if (kind == Kind::kDirt && Off(overlay::EyePicturesSoFar() <= 0 ? 0 : 1, right, up) && (moved = MovedShader(sum)) != nullptr)
        Moved(read, now, {port.TopLeftX, port.TopLeftY, port.Width, port.Height}, right, up, screen[0], screen[1]);
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    bool said = false;
    {
        std::lock_guard lock(g_mutex);
        ID3D11Buffer* own = View(device, kind);
        if (own) {
            ctx->UpdateSubresource(own, 0, nullptr, view, 0, 0);
            ctx->PSSetConstantBuffers(kViewSlot, 1, &own);
            ctx_ = ctx, view_ = bound, bound = nullptr;
            if (moved) {
                ctx->PSGetShader(&ps_, nullptr, nullptr);
                ctx->PSSetShader(moved, nullptr, 0);
            }
            if (kind == Kind::kDrops) {
                t_drops.ctx = ctx, t_drops.own = own, t_drops.now = now;
                std::memcpy(t_drops.view, view, sizeof(view));
                detail::t_again = &Again;
            }
            if (kind == Kind::kDirt) {
                dirt_ = true;
                ctx->PSGetSamplers(0, 2, samplers_);
                ID3D11SamplerState* mine[2] = {Mirrored(device, samplers_[0]), Mirrored(device, samplers_[1])};
                ctx->PSSetSamplers(0, 2, mine);
            }
            said = g_said[kind == Kind::kDrops];
            g_said[kind == Kind::kDrops] = true;
        }
    }
    device->Release();
    if (bound) {
        bound->Release();
        SayWhyNot(kind, "the card gave no buffer");
        return;
    }
    if (!said)
        Log("Glass: %s round and as wide as in the flat game: laid as over a picture of %.0f x %.0f (the game: %.0f x %.0f, over one of %.0f x %.0f; pixel shader %016llx, lensround 1)",
            kind == Kind::kDrops ? "the drops" : "the dirt's spots", now.wide, now.high, read.wide, read.high, port.Width, port.Height, static_cast<unsigned long long>(sum));
}

Guard::~Guard() {
    if (!ctx_)
        return;
    detail::t_again = nullptr;
    t_drops.ctx = nullptr;
    ctx_->PSSetConstantBuffers(kViewSlot, 1, &view_);
    view_->Release();
    if (ps_) {
        ctx_->PSSetShader(ps_, nullptr, 0);
        ps_->Release();
    }
    if (!dirt_)
        return;
    ctx_->PSSetSamplers(0, 2, samplers_);
    for (ID3D11SamplerState* s : samplers_)
        if (s)
            s->Release();
}

}  // namespace lensround
