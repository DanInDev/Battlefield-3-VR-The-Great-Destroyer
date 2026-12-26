#pragma once
// What each eye is given of the game's half-size smoke (weapon.txt "smokelog 1", a test's word: off without its line, and then nothing here is asked for but one flag a draw).
//
// The game draws its smoke, haze, light cones and muzzle puffs into a picture half the eye's size and lays that back over the eye's with one pixel shader of its own (kLaidBack,
// docs/research/eye-effects.md's table). Filmed on 2026-12-22 in Comrades' corridor before the lift (builds 46 and 52): in one picture of nine ONE eye has none of it. This says which of
// three it is: not laid back for that eye, laid back with fewer draws in it than the other's (the game asked for fewer), or the same draws asked for and still nothing seen (left out
// after they were asked for, or empty). docs/research/eye-effects.md, "The smoke that blinks".
#include <windows.h>

#include <d3d11.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>

#include "log.h"
#include "overlay.h"
#include "shaders.h"

namespace smokewatch {

constexpr uint64_t kLaidBack = 0xff4e399fb9af0057ull;
constexpr uint32_t kFew = 60;        // indexes: fewer in the fuller eye say nothing
constexpr int kLinesASecond = 6;     // lines about single pictures

inline std::atomic<bool> g_on{false};

struct Eye {
    uint32_t draws = 0, indexes = 0, indirect = 0;  // asked for into the half-size picture
    uint32_t laid = 0;                              // times it was laid back
    float view[4] = {};                             // where to, the last time: x, y, width, height
    void* blend = nullptr;                          // ... by which blend state
};
struct Sum {
    uint32_t pictures = 0, gaps = 0, unlaid = 0;
    uint64_t draws[2] = {}, indexes[2] = {};
};
inline std::mutex g_mutex;
inline Eye g_eye[2];
inline Sum g_sum;
inline void* g_half[4] = {};  // the half-size pictures laid back lately (their textures, compared alone)
inline int g_halfNext = 0;
inline uint64_t g_since = 0, g_second = 0;
inline int g_lines = 0;

inline bool Taken(const char* line) {
    return !std::strncmp(line, "smokelog", 8) && (line[8] == ' ' || line[8] == '\t' || line[8] == '\r' || line[8] == '\n' || !line[8]);
}

inline void ReadWords(const char* text) {
    bool on = false;
    for (const char* line = text; line && *line;) {
        if (Taken(line))
            on = std::atoi(line + 8) != 0;
        const char* next = std::strchr(line, '\n');
        line = next ? next + 1 : nullptr;
    }
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Smoke watch: %s (weapon.txt smokelog)", on ? "on" : "off");
}

inline bool On() {
    return g_on.load(std::memory_order_relaxed);
}

inline int EyeNow() {
    const int eye = overlay::EyePicturesSoFar();
    return eye == 0 || eye == 1 ? eye : -1;
}

// The texture behind a view, its size with it; compared alone, never kept.
inline void* TextureOf(ID3D11View* view, UINT& width, UINT& height) {
    width = height = 0;
    if (!view)
        return nullptr;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    if (!resource)
        return nullptr;
    D3D11_RESOURCE_DIMENSION kind = D3D11_RESOURCE_DIMENSION_UNKNOWN;
    resource->GetType(&kind);
    if (kind == D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
        D3D11_TEXTURE2D_DESC d{};
        static_cast<ID3D11Texture2D*>(resource)->GetDesc(&d);
        width = d.Width, height = d.Height;
    }
    resource->Release();
    return resource;
}

// A draw of the game's as it's asked for, before any rule of the mod's: into the half-size picture?
inline void Asked(ID3D11DeviceContext* c, uint32_t indexes, bool indirect = false) {
    const int eye = EyeNow();
    if (eye < 0)
        return;
    ID3D11RenderTargetView* target = nullptr;
    c->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return;
    UINT w = 0, h = 0;
    void* texture = TextureOf(target, w, h);
    target->Release();
    std::lock_guard lock(g_mutex);
    for (void* half : g_half)
        if (half && half == texture) {
            ++g_eye[eye].draws;
            g_eye[eye].indexes += indexes;
            g_eye[eye].indirect += indirect;
            return;
        }
}

// A draw as it's asked for: the laying back?
inline void Plain(ID3D11DeviceContext* c, uint32_t count) {
    const int eye = EyeNow();
    if (eye < 0)
        return;
    ID3D11PixelShader* ps = nullptr;
    c->PSGetShader(&ps, nullptr, nullptr);
    if (!ps)
        return;
    const bool laid = shaders::ChecksumOf(ps) == kLaidBack;
    ps->Release();
    if (!laid)
        return;
    ID3D11RenderTargetView* target = nullptr;
    c->OMGetRenderTargets(1, &target, nullptr);
    UINT full[2] = {}, w = 0, h = 0;
    TextureOf(target, full[0], full[1]);
    if (target)
        target->Release();
    ID3D11ShaderResourceView* read[8] = {};
    c->PSGetShaderResources(0, 8, read);
    D3D11_VIEWPORT view{};
    UINT views = 1;
    c->RSGetViewports(&views, &view);
    ID3D11BlendState* blend = nullptr;
    float factor[4];
    UINT mask = 0;
    c->OMGetBlendState(&blend, factor, &mask);
    std::lock_guard lock(g_mutex);
    for (ID3D11ShaderResourceView* one : read) {
        if (!one)
            continue;
        void* texture = TextureOf(one, w, h);
        one->Release();
        if (!texture || !w || w >= full[0] || w * 4 < full[0])
            continue;  // (between a quarter and the whole of the eye's picture: half of it)
        bool known = false;
        for (void* half : g_half)
            known |= half == texture;
        if (!known) {
            g_half[g_halfNext] = texture;
            g_halfNext = (g_halfNext + 1) % 4;
            Log("Smoke watch: a picture of %u x %u is laid back into one of %u x %u, by a draw of %u", w, h, full[0], full[1], count);
        }
    }
    Eye& e = g_eye[eye];
    ++e.laid;
    e.view[0] = view.TopLeftX, e.view[1] = view.TopLeftY, e.view[2] = view.Width, e.view[3] = view.Height;
    e.blend = blend;
    if (blend)
        blend->Release();
}

// Once a picture, after both eyes'.
inline void Picture(uint32_t serial, uint64_t now) {
    if (!On())
        return;
    std::lock_guard lock(g_mutex);
    const Eye l = g_eye[0], r = g_eye[1];
    g_eye[0] = g_eye[1] = Eye{};
    if (!g_since)
        g_since = now;
    if (l.laid || r.laid || l.draws || r.draws) {
        ++g_sum.pictures;
        for (int i = 0; i < 2; ++i)
            g_sum.draws[i] += (i ? r : l).draws, g_sum.indexes[i] += (i ? r : l).indexes;
        const uint32_t most = l.indexes > r.indexes ? l.indexes : r.indexes, least = l.indexes > r.indexes ? r.indexes : l.indexes;
        const bool unlaid = l.laid != r.laid, fewer = most >= kFew && least * 2 < most;
        g_sum.unlaid += unlaid, g_sum.gaps += fewer;
        if (now / 1000 != g_second)
            g_second = now / 1000, g_lines = 0;
        if ((unlaid || fewer) && ++g_lines <= kLinesASecond)
            Log("Smoke watch: picture %u: the left eye %u draws (%u indexes, %u indirect), laid back %u times at (%.0f %.0f) %.0f x %.0f; the right %u (%u, %u), %u times at (%.0f %.0f) %.0f x %.0f; "
                "blend states %s",
                serial, l.draws, l.indexes, l.indirect, l.laid, l.view[0], l.view[1], l.view[2], l.view[3], r.draws, r.indexes, r.indirect, r.laid, r.view[0], r.view[1], r.view[2],
                r.view[3], l.blend == r.blend ? "alike" : "NOT alike");
    }
    if (now - g_since >= 2000) {
        const Sum& s = g_sum;
        if (s.pictures)
            Log("Smoke watch: %u pictures with it in %.1f s: a picture's left %.1f draws, %.0f indexes, its right %.1f, %.0f; one eye with less than half of the other's in %u, laid back in one "
                "eye alone in %u",
                s.pictures, (now - g_since) / 1000.0, double(s.draws[0]) / s.pictures, double(s.indexes[0]) / s.pictures, double(s.draws[1]) / s.pictures,
                double(s.indexes[1]) / s.pictures, s.gaps, s.unlaid);
        g_sum = Sum{};
        g_since = now;
    }
}

}  // namespace smokewatch
