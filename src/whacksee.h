#pragma once
// The game's own standing claymore's draws told to whackrun (skin.cpp's DrawIndexed and effects.cpp's two instanced ones, a line each): which eye's, how
// many. Nothing while no copy of the mod's waits for one; never another's draw by its numbers alone (its buffers' sizes are its mesh's).

#include <d3d11.h>

#include "eyeorder.h"
#include "handviewrun.h"
#include "whackrun.h"

namespace whackrun {

inline void SawDraw(ID3D11DeviceContext* ctx, UINT count, UINT start, UINT instances) {
    if (!g_watch.load(std::memory_order_relaxed))
        return;
    const int its = whackdown::MineDrawOf(count, start);
    if (its < 0)
        return;
    ID3D11Buffer* index = nullptr;
    ID3D11Buffer* vertex = nullptr;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    UINT stride = 0, offset = 0;
    D3D11_BUFFER_DESC ib{}, vb{};
    ctx->IAGetIndexBuffer(&index, &format, &offset);
    ctx->IAGetVertexBuffers(0, 1, &vertex, &stride, &offset);
    if (index)
        index->GetDesc(&ib), index->Release();
    if (vertex)
        vertex->GetDesc(&vb), vertex->Release();
    if (ib.ByteWidth != whackdown::kMineDraws[its].ib || vb.ByteWidth != whackdown::kMineDraws[its].vb)
        return;
    const int pictures = handviewrun::Pictures(), eye = pictures < 0 ? -1 : eyeorder::Eye(pictures, 0, 0);
    if (pictures >= 0 && eye < 0)
        return;  // (after both pictures: no eye's)
    for (int e = 0; e < 2; ++e)
        if (eye < 0 || eye == e)
            g_drawn[e].fetch_add(static_cast<int>(instances), std::memory_order_relaxed);
}

}  // namespace whackrun
