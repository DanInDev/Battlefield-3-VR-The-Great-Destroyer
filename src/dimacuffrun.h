// Dima's cuffs' own vertices on the graphics card (dimacuff.h, weapon.txt "cuffclose 1"): for each of his three draws with the cuffs, a buffer of the
// mod's own with the game's vertices copied by the card and the cuff's weights copied over them, once; bound in place of the game's for that draw alone.
// Nothing of the game's is read or written by the processor. While it isn't ready (its first frames; a mesh with another stride): the game's own.
// Included by skin.cpp alone.
#pragma once

#include <d3d11.h>

#include <cstdint>
#include <mutex>

#include "dimacuff.h"
#include "log.h"

namespace dimacuff {

struct Own {
    ID3D11Buffer* game = nullptr;  // the buffer its vertices came from (held, so its address is never another's), and where in it
    UINT offset = 0;
    ID3D11Buffer* own = nullptr;
    uint32_t madeAt = 0;  // the frame it was filled in: drawn from the second after (filled in another context's list, it may be drawn before that one runs)
    bool refused = false;
};
inline std::mutex g_ownMutex;
inline Own g_own[dimaarms::kDrawCount];

inline bool Fill(ID3D11DeviceContext* ctx, const Patch& p, ID3D11Buffer* game, UINT offset, Own& o) {
    D3D11_BUFFER_DESC has{};
    game->GetDesc(&has);
    const UINT size = p.vertices * p.stride;
    if (offset > has.ByteWidth || has.ByteWidth - offset < size)
        return false;
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    if (!device)
        return false;
    ID3D11Buffer* weights = nullptr;
    const D3D11_BUFFER_DESC ownDesc{size, D3D11_USAGE_DEFAULT, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
    const D3D11_BUFFER_DESC weightsDesc{static_cast<UINT>(p.count * sizeof(Vertex)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
    const D3D11_SUBRESOURCE_DATA data{p.v, 0, 0};
    const bool made = SUCCEEDED(device->CreateBuffer(&ownDesc, nullptr, &o.own)) && SUCCEEDED(device->CreateBuffer(&weightsDesc, &data, &weights));
    device->Release();
    if (made) {
        const D3D11_BOX all{offset, 0, 0, offset + size, 1, 1};
        ctx->CopySubresourceRegion(o.own, 0, 0, 0, 0, game, 0, &all);
        for (int i = 0; i < p.count; ++i) {
            const UINT from = static_cast<UINT>(i * sizeof(Vertex) + offsetof(Vertex, bone));
            const D3D11_BOX eight{from, 0, 0, from + 8, 1, 1};
            ctx->CopySubresourceRegion(o.own, 0, p.v[i].at * p.stride + kBonesAt, 0, 0, weights, 0, &eight);
        }
    } else if (o.own) {
        o.own->Release();
        o.own = nullptr;
    }
    if (weights)
        weights->Release();
    return made;
}

// The cuffs' own vertices bound while it lives; the game's back after.
class Worn {
public:
    Worn(bool on, ID3D11DeviceContext* ctx, int draw, INT base, uint32_t frame) : ctx_(ctx) {
        const Patch p = For(draw);
        if (!on || !p.count || base != 0)
            return;
        ctx->IAGetVertexBuffers(0, 1, &game_, &stride_, &offset_);
        ID3D11Buffer* own = nullptr;
        if (game_) {
            std::lock_guard lock(g_ownMutex);
            Own& o = g_own[draw];
            if (o.game != game_ || o.offset != offset_) {
                if (o.game)
                    o.game->Release();
                if (o.own)
                    o.own->Release();
                o = Own{};
                o.game = game_;
                o.game->AddRef();
                o.offset = offset_;
                o.madeAt = frame;
                o.refused = stride_ != p.stride || !Fill(ctx, p, game_, offset_, o);
                Log("Dima's arms: the cuffs of draw %d %s (stride %u, %d of %u vertices, cuffclose 1)", draw,
                    o.refused ? "as the game has them: not the vertices the mod knows, or no buffer" : "closed on the forearms", stride_, p.count, p.vertices);
            }
            if (!o.refused && frame - o.madeAt >= 2)
                own = o.own;
        }
        if (own) {
            const UINT zero = 0;
            ctx->IASetVertexBuffers(0, 1, &own, &stride_, &zero);
            worn_ = true;
        }
    }
    ~Worn() {
        if (worn_)
            ctx_->IASetVertexBuffers(0, 1, &game_, &stride_, &offset_);
        if (game_)
            game_->Release();
    }
    Worn(const Worn&) = delete;
    Worn& operator=(const Worn&) = delete;

private:
    ID3D11DeviceContext* ctx_;
    ID3D11Buffer* game_ = nullptr;
    UINT stride_ = 0, offset_ = 0;
    bool worn_ = false;
};

}  // namespace dimacuff
