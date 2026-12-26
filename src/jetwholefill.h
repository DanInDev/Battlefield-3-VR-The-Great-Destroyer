#pragma once
// The points of the lids of the pilot's open rings, on the graphics card alone: which of her suit's and her sleeves' vertices they are is all the mod knows (jetwholelids.h). At her own draw
// the card copies those out of the buffer the game has bound for it into one of the mod's own, and the lid's light and its place on the texture over them (as dimacuffrun.h does his cuffs).
// Nothing of the game's is read by the processor or written. Done once for each buffer of the game's (a level begun again may bring another).
// For jetwholedraw.h alone.

#include <d3d11.h>

#include <cstdint>
#include <cstdio>
#include <mutex>

#include "jetwhole.h"
#include "log.h"

namespace jetwhole::lidfill {

constexpr uint32_t kColourAfter = 2;  // pictures after its points were taken a lid's colour is drawn (taken in one list of the card's, it may be drawn in one run before it) ...
constexpr uint32_t kDepthAfter = 3;   // ... and its depth: never the depth first
constexpr uint32_t kAgain = 36;       // pictures between two takings (two of her meshes in turn: no lid at all, not a copy at every draw)

struct Bound {
    ID3D11Buffer* index = nullptr;   // null: no lid at this draw
    ID3D11Buffer* points = nullptr;  // the colour's
};

struct Copy {                      // the points of one of her draws
    int section = 0;               // its draw and which of kLidPoint
    int from = 0, count = 0;
    ID3D11Buffer* game = nullptr;  // the buffer they came from (held, so its address is never another's), and where in it
    UINT stride = 0, offset = 0;
    ID3D11Buffer* own = nullptr;
    uint32_t madeAt = 0;
    bool seen = false;
    char why[128] = {};            // not empty: refused

    bool Ready(uint32_t frame, uint32_t after) const { return own && frame - madeAt >= after; }

    void Fill(ID3D11DeviceContext* ctx, const uint32_t* cloth) {
        D3D11_BUFFER_DESC has{};
        game->GetDesc(&has);
        uint32_t most = 0;
        LidOver over[kLidPoints];
        for (int i = 0; i < count; ++i) {
            const uint32_t end = (kLidPoint[from + i].at + 1u) * kPointStride;
            most = end > most ? end : most;
            over[i] = OverOf(from + i, cloth);
        }
        if (stride != kPointStride) {
            std::snprintf(why, sizeof(why), "her cloth's points are %u bytes each here, not %u", stride, kPointStride);
            return;
        }
        if (offset > has.ByteWidth || has.ByteWidth - offset < most) {
            std::snprintf(why, sizeof(why), "her cloth's points end too soon here (%u bytes from %u, %u needed)", has.ByteWidth, offset, most);
            return;
        }
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        ID3D11Buffer* mine = nullptr;
        const D3D11_BUFFER_DESC ownDesc{count * kPointStride, D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
        const D3D11_BUFFER_DESC overDesc{static_cast<UINT>(count * sizeof(LidOver)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
        const D3D11_SUBRESOURCE_DATA data{over, 0, 0};
        const bool made = device && SUCCEEDED(device->CreateBuffer(&overDesc, &data, &mine)) && SUCCEEDED(device->CreateBuffer(&ownDesc, nullptr, &own));
        if (device)
            device->Release();
        if (made)
            for (int i = 0; i < count; ++i) {
                const UINT at = offset + kLidPoint[from + i].at * kPointStride, to = i * kPointStride, its = static_cast<UINT>(i * sizeof(LidOver));
                const D3D11_BOX whole{at, 0, 0, at + kPointStride, 1, 1}, laid{its, 0, 0, static_cast<UINT>(its + sizeof(LidOver)), 1, 1};
                ctx->CopySubresourceRegion(own, 0, to, 0, 0, game, 0, &whole);
                ctx->CopySubresourceRegion(own, 0, to + kOverAt, 0, 0, mine, 0, &laid);
            }
        else
            std::snprintf(why, sizeof(why), "the card gave no buffer for it");
        if (mine)
            mine->Release();
    }

    // The buffer bound for its draw now. Another one than the last: its points taken out of it.
    void See(ID3D11DeviceContext* ctx, ID3D11Buffer* now, UINT nowStride, UINT nowOffset, uint32_t frame, const uint32_t* cloth) {
        if (seen && now == game && nowStride == stride && nowOffset == offset && (own || why[0]))
            return;
        if (own)
            own->Release();
        own = nullptr;
        if (seen && frame - madeAt < kAgain)
            return;
        if (game)
            game->Release();
        game = now, stride = nowStride, offset = nowOffset, madeAt = frame, seen = true, why[0] = 0;
        if (!game) {
            std::snprintf(why, sizeof(why), "no points of her cloth's were bound at its draw");
            return;
        }
        game->AddRef();
        Fill(ctx, cloth);
    }
};

struct Lids {  // what of her is closed together
    const char* what;
    const char* closed;
    Copy copy[2];
    int copies;
    ID3D11Buffer* depth = nullptr;  // what her body's depth draw had bound (held), and since when: another one, and so may her cloth's be
    uint32_t depthAt = 0;
    bool said = false;
    char saidWhy[128] = {};

    bool Ready(uint32_t frame, uint32_t after) const {
        for (int i = 0; i < copies; ++i)
            if (!copy[i].Ready(frame, after))
                return false;
        return !depth || frame - depthAt >= after;
    }
    void Say() {
        for (int i = 0; i < copies; ++i)
            if (copy[i].why[0] && std::strcmp(copy[i].why, saidWhy) != 0) {
                std::snprintf(saidWhy, sizeof(saidWhy), "%s", copy[i].why);
                Log("%s not closed: %s", what, saidWhy);
            }
    }
};

inline std::mutex g_mutex;  // all below
inline constexpr int kSuitPoints = kLidRing[0].count + kLidRing[1].count + kLidRing[2].count;
inline Lids g_seat{"Jet body: her throat, armholes and sleeves' tops", "closed with cloth of her own (71 triangles, their points out of your own game)", {{0, 0, kSuitPoints}, {1, kSuitPoints, kLidPoints - kSuitPoints}}, 2};
inline Lids g_throat{"Her collar: her throat", "closed with a piece of her own suit (its points out of your own game)", {{0, 0, kLidRing[0].count}}, 1};
inline ID3D11Buffer* g_index[pilotarms::kDrawCount] = {};
// Every lid's triangles on the card, or none of them.
inline bool Triangles(ID3D11DeviceContext* ctx) {
    static bool s_tried = false, s_have = false;
    if (s_tried)
        return s_have;
    s_tried = true;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    s_have = device != nullptr;
    for (int s = 0; s < pilotarms::kDrawCount; ++s)
        if (const Lid lid = LidOf(s); lid.count && s_have) {
            const D3D11_BUFFER_DESC desc{static_cast<UINT>(lid.count * sizeof(uint16_t)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_INDEX_BUFFER, 0, 0, 0};
            const D3D11_SUBRESOURCE_DATA with{lid.index, 0, 0};
            s_have = SUCCEEDED(device->CreateBuffer(&desc, &with, &g_index[s]));
        }
    if (device)
        device->Release();
    if (!s_have)
        Log("Jet body: her open rings not closed: the card gave no buffer for their triangles");
    return s_have;
}

// At one of her draws that has a lid: what to bind for it, nothing while its points aren't there yet.
inline Bound Take(ID3D11DeviceContext* ctx, int section, ID3D11Buffer* now, UINT stride, UINT offset, uint32_t frame, const uint32_t* throat) {
    const Lid lid = LidOf(section);
    std::lock_guard lock(g_mutex);
    Lids& l = throat ? g_throat : g_seat;
    ID3D11Buffer* points = nullptr;
    if (lid.own) {
        for (int i = 0; i < l.copies; ++i)
            if (l.copy[i].section == section) {
                l.copy[i].See(ctx, now, stride, offset, frame, throat);
                points = l.copy[i].own;
            }
        l.Say();
    } else if (now != l.depth) {
        if (l.depth)
            l.depth->Release();
        l.depth = now, l.depthAt = frame;
        if (now)
            now->AddRef();
    }
    if (!l.Ready(frame, lid.own ? kColourAfter : kDepthAfter) || (lid.own && !points) || !Triangles(ctx))
        return {};
    if (!l.said)
        l.said = true, Log("%s %s", l.what, l.closed);
    return {g_index[section], points};
}

}  // namespace jetwhole::lidfill
