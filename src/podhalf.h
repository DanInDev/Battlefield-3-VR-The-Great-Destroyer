#pragma once
// The targeting pod's one view drawn at half the window's width and height (weapon.txt "podscale 2", a test; 1, the default, the whole window). One view of
// the whole window is as many pixels as both eyes, on a screen 49 degrees wide that a headset has about half of them for (measured 2026-12-21: 12.7 to
// 14.3 ms a frame). The window, the game's resolution and the headset's stay as they are.
//
// The game draws a view into pictures of the view's own size (each eye's into pictures an eye wide: overlay.cpp) and puts the finished one onto the window
// where the view lies, its HUD over that at the window's own size. So the view is built at the window's top left with half its sides (Smaller, on the view
// builder's thread), and what comes onto the window from it goes out twice as large (Draw): the finished picture, drawn with the window's viewport, and any
// effect drawn with the view's own. Told by the sizes alone, frame by frame, so a frame built before the word is drawn as ever.

#include <d3d11.h>

#include <atomic>
#include <cstdint>

namespace podhalf {

inline std::atomic<bool> g_wanted{false};   // "podscale 2" while the one view is asked for
inline std::atomic<uint64_t> g_view{0};     // the smaller view's sides as last built (width << 32 | height); 0 none

inline void Want(bool on) {
    g_wanted.store(on, std::memory_order_relaxed);
    if (!on)
        g_view.store(0, std::memory_order_relaxed);
}

// The one view just built, its viewport (x, y, width, height): made half as wide and high, when that is asked for and it is the whole window's.
inline void Smaller(int32_t* viewport) {
    if (!g_wanted.load(std::memory_order_relaxed) || viewport[0] != 0 || viewport[1] != 0 || viewport[2] < 1024 || viewport[3] < 512 || viewport[2] > 16384 ||
        viewport[3] > 16384 || viewport[2] % 4 || viewport[3] % 4)
        return;
    if (g_view.load(std::memory_order_relaxed) == (static_cast<uint64_t>(viewport[2]) << 32 | static_cast<uint32_t>(viewport[3])))
        return;  // (already so: a build that kept the last one's)
    viewport[2] /= 2, viewport[3] /= 2;
    g_view.store(static_cast<uint64_t>(viewport[2]) << 32 | static_cast<uint32_t>(viewport[3]), std::memory_order_relaxed);
}

inline bool On() { return g_view.load(std::memory_order_relaxed) != 0; }

inline bool SizeOf(ID3D11View* view, UINT& width, UINT& height) {
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    ID3D11Texture2D* texture = nullptr;
    const bool ok = resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)));
    if (ok) {
        D3D11_TEXTURE2D_DESC desc;
        texture->GetDesc(&desc);
        width = desc.Width, height = desc.Height;
        texture->Release();
    }
    if (resource)
        resource->Release();
    return ok;
}

// A draw while On: with true it has been drawn here, twice as large; with false it is the game's to draw as it is (all but what is said above).
template <class DrawIt>
bool Draw(ID3D11DeviceContext* ctx, UINT count, const DrawIt& draw) {
    const uint64_t view = g_view.load(std::memory_order_relaxed);
    const UINT w = static_cast<UINT>(view >> 32), h = static_cast<UINT>(view);
    if (!w || count > 64)
        return false;
    D3D11_VIEWPORT at;
    UINT viewports = 1;
    ctx->RSGetViewports(&viewports, &at);
    if (viewports != 1 || at.TopLeftX != 0.0f || at.TopLeftY != 0.0f)
        return false;
    const bool own = at.Width == static_cast<float>(w) && at.Height == static_cast<float>(h);
    const bool whole = at.Width == static_cast<float>(2 * w) && at.Height == static_cast<float>(2 * h);
    if (!own && !whole)
        return false;
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return false;
    UINT tw = 0, th = 0;
    const bool window = SizeOf(target, tw, th) && tw == 2 * w && th == 2 * h;
    target->Release();
    if (!window)
        return false;
    if (whole) {
        // The view's finished picture: unblended, read from a picture of the view's size (or half of it, blurred, behind the pause menu). The HUD is neither.
        ID3D11BlendState* blend = nullptr;
        FLOAT factor[4];
        UINT mask = 0;
        ctx->OMGetBlendState(&blend, factor, &mask);
        bool blended = false;
        if (blend) {
            D3D11_BLEND_DESC desc;
            blend->GetDesc(&desc);
            blended = desc.RenderTarget[0].BlendEnable != FALSE;
            blend->Release();
        }
        if (blended)
            return false;
        ID3D11ShaderResourceView* reads[8] = {};
        ctx->PSGetShaderResources(0, 8, reads);
        bool picture = false;
        for (ID3D11ShaderResourceView* r : reads) {
            if (!r)
                continue;
            UINT rw = 0, rh = 0;
            picture = (SizeOf(r, rw, rh) && ((rw == w && rh == h) || (rw == w / 2 && rh == h / 2))) || picture;
            r->Release();
        }
        if (!picture)
            return false;
    }
    D3D11_VIEWPORT twice = at;
    twice.Width *= 2.0f, twice.Height *= 2.0f;
    D3D11_RECT rects[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE], larger[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT many = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetScissorRects(&many, rects);
    for (UINT i = 0; i < many; ++i)
        larger[i] = {rects[i].left * 2, rects[i].top * 2, rects[i].right * 2, rects[i].bottom * 2};
    ctx->RSSetViewports(1, &twice);
    if (many)
        ctx->RSSetScissorRects(many, larger);
    draw();
    ctx->RSSetViewports(1, &at);
    if (many)
        ctx->RSSetScissorRects(many, rects);
    return true;
}

}  // namespace podhalf
