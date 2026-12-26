#pragma once
// The lids of the pilot's open rings (jetwhole.h's LidOf) ready to be drawn, for skin.cpp's DrawPilotArms: right after one of her draws, with the same bones, shaders and state (as
// dimasleeve.h's are). While a LidBound stands its triangles are bound (and for the colour the mod's own buffer of their points in place of the mesh's: jetwholefill.h); it puts back what was
// bound. The game's own buffers are never written. A lid is drawn in its colour and in its depth or in neither (a depth without its colour is a hole): jetwholefill.h's Take says so.

#include <d3d11.h>

#include "jetwhole.h"
#include "jetwholefill.h"

namespace jetwhole {

class LidBound {
public:
    // frame: the picture's number. throat: her throat alone, all its points at this place of the texture (the game's own scenes: walkhelmet.h), null: all of the lids.
    LidBound(ID3D11DeviceContext* ctx, int section, uint32_t frame, const uint32_t* throat = nullptr) : ctx_(ctx) {
        const Lid lid = LidOf(section);
        if (!lid.count)
            return;
        ctx->IAGetVertexBuffers(0, 1, &vertices_, &stride_, &first_);
        const lidfill::Bound bound = lidfill::Take(ctx, section, vertices_, stride_, first_, frame, throat);
        if (!bound.index) {
            if (vertices_)
                vertices_->Release();
            return;
        }
        if (lid.own) {
            const UINT size = kPointStride, zero = 0;
            ctx->IASetVertexBuffers(0, 1, &bound.points, &size, &zero);
        }
        own = lid.own;
        ctx->IAGetIndexBuffer(&indices_, &format_, &offset_);
        ctx->IASetIndexBuffer(bound.index, DXGI_FORMAT_R16_UINT, 0);
        count = static_cast<UINT>(lid.count);
    }
    ~LidBound() {
        if (!count)
            return;
        ctx_->IASetIndexBuffer(indices_, format_, offset_);
        if (indices_)
            indices_->Release();
        if (own)
            ctx_->IASetVertexBuffers(0, 1, &vertices_, &stride_, &first_);
        if (vertices_)
            vertices_->Release();
    }
    LidBound(const LidBound&) = delete;
    LidBound& operator=(const LidBound&) = delete;

    UINT count = 0;    // indices to draw from 0 (0: none)
    bool own = false;  // of the mod's points: base 0, not the draw's

private:
    ID3D11DeviceContext* ctx_;
    ID3D11Buffer *indices_ = nullptr, *vertices_ = nullptr;
    DXGI_FORMAT format_ = DXGI_FORMAT_UNKNOWN;
    UINT offset_ = 0, stride_ = 0, first_ = 0;
};

}  // namespace jetwhole
