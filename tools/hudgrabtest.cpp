// A rectangle of the HUD's layout grabbed into a picture of its own, and left out of the eyes' copies (issue #53: src/hudgrab.h, used by overlay.cpp
// GrabHud and DrawOutside for the minimap on the left wrist). Each check prints PASS, FAIL or SKIP (no WARP here); the exit code is the number failed.
//   1  the plan: the whole 4800x2400 window into 1200 px (1200x600, a quarter); the minimap's corner as measured (BottomLeft 0.144 x 0.115 of the
//      height on a 2:1 window: 0 0.885 to 0.072 1) into 512 px is 512x409, as the bench's log said; the viewport moved so the corner's top left
//      is the picture's (0, 0); no area or no width refused
//   2  the corner on other window shapes: 1.8:1 a wider share, 4:1 narrower, never past the whole width; the game's scissor rectangle moved and
//      scaled, one outside the corner cut to nothing
//   3  the hole: what of a clip rectangle lies outside a hole, as at most four bands, against every pixel of 400 random cases worked out one by
//      one (each pixel outside the hole in exactly one band, none inside); a hole that misses gives the clip itself, one that covers it nothing
//   4  on WARP: three HUD-like squares drawn into a 480x240 "window" and, through the plan, into the corner's picture: every picture pixel whose
//      point in the window isn't on a square's edge has the window's colour there (the corner's square in, the one beside it out)
//   5  on WARP: a quad over the whole window drawn once for each band round the hole (additive): the hole untouched, every other pixel drawn
//      exactly once, for the window's own viewport, an eye's copy moved right, and a game scissor rectangle on
//   6  the HUD drawn into one eye's square of the window: planned for the whole window it was laid out for, so a point of the layout lands on the same
//      picture pixel as from the window's own viewport, its scissor rectangle too; a viewport of another shape is left as it is
// Usage: hudgrabtest

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <vector>

#include "../src/hudgrab.h"

namespace {

int g_failed = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    g_failed += !ok;
}
void Skip(const char* what) { printf("  SKIP  %s\n", what); }

bool Near(float a, float b, float tolerance = 1e-3f) { return std::fabs(a - b) <= tolerance; }

void PlanChecks() {
    hudgrab::Plan p;
    bool ok = hudgrab::PlanFor({0, 0, 4800, 2400}, {0, 0, 1, 1}, 1200, p);
    Check(ok && p.width == 1200 && p.height == 600 && Near(p.scale, 0.25f) && Near(p.viewport.x, 0) && Near(p.viewport.y, 0) &&
              Near(p.viewport.w, 1200) && Near(p.viewport.h, 600),
          "1a  the whole 4800x2400 window into 1200 px: %dx%d, scale %.3f, viewport (%.1f, %.1f) %.1fx%.1f", p.width, p.height, p.scale, p.viewport.x,
          p.viewport.y, p.viewport.w, p.viewport.h);
    const hudgrab::Rect corner = hudgrab::BottomLeft(0.144f, 0.115f, 2.0f);
    Check(Near(corner.x0, 0) && Near(corner.x1, 0.072f) && Near(corner.y0, 0.885f) && Near(corner.y1, 1), "1b  the minimap's corner on 2:1: %.3f %.3f to %.3f %.3f",
          corner.x0, corner.y0, corner.x1, corner.y1);
    ok = hudgrab::PlanFor({0, 0, 4800, 2400}, corner, 512, p);
    // The corner's top left (0, 2124) lands on the picture's (0, 0); its bottom right (345.6, 2400) on (512, 409).
    float x0, y0, x1, y1;
    hudgrab::ToPicture(p, 0.0f, 2124.0f, x0, y0);
    hudgrab::ToPicture(p, 345.6f, 2400.0f, x1, y1);
    const float vx0 = p.viewport.x + (0.0f / 4800.0f) * p.viewport.w, vy0 = p.viewport.y + (2124.0f / 2400.0f) * p.viewport.h;
    Check(ok && p.width == 512 && p.height == 409 && Near(x0, 0) && Near(y0, 0, 0.01f) && Near(x1, 512, 0.01f) && Near(y1, 409, 0.6f) && Near(vx0, 0) &&
              Near(vy0, 0, 0.01f),
          "1c  the corner into 512 px: %dx%d (the bench: 512x409); its corners at (%.2f, %.2f) and (%.2f, %.2f); the moved viewport puts the "
          "window's (0, 2124) at (%.2f, %.2f)",
          p.width, p.height, x0, y0, x1, y1, vx0, vy0);
    Check(!hudgrab::PlanFor({0, 0, 4800, 2400}, {0.5f, 0.5f, 0.5f, 0.6f}, 512, p) && !hudgrab::PlanFor({0, 0, 4800, 2400}, corner, 0, p) &&
              !hudgrab::PlanFor({0, 0, 0, 0}, corner, 512, p) && !hudgrab::PlanFor({0, 0, 4800, 2400}, corner, 9000, p),
          "1d  no area, no width, no viewport or a picture past 8192 refused");
}

void CornerAndScissorChecks() {
    const hudgrab::Rect wide = hudgrab::BottomLeft(0.144f, 0.115f, 1.8f), narrow = hudgrab::BottomLeft(0.144f, 0.115f, 4.0f),
                        huge = hudgrab::BottomLeft(3.0f, 2.0f, 2.0f), none = hudgrab::BottomLeft(0.144f, 0.115f, 0.0f);
    Check(Near(wide.x1, 0.08f) && Near(narrow.x1, 0.036f) && Near(huge.x1, 1.0f) && Near(huge.y0, 0.0f) && Near(none.x1, 0.0f),
          "2a  the corner's share by the window's shape: 1.8:1 %.3f, 4:1 %.3f across; bigger than the window: %.2f across from %.2f down; no shape: %.2f",
          wide.x1, narrow.x1, huge.x1, huge.y0, none.x1);
    hudgrab::Plan p;
    hudgrab::PlanFor({0, 0, 4800, 2400}, hudgrab::BottomLeft(0.144f, 0.115f, 2.0f), 512, p);
    // The game's scissor round the whole window: the whole picture. One over the corner's right half: from the picture's middle. One right of it: none.
    const hudgrab::Pixels all = hudgrab::ScissorFor(p, {0, 0, 4800, 2400}), half = hudgrab::ScissorFor(p, {173, 2300, 4800, 2400}),
                          away = hudgrab::ScissorFor(p, {400, 0, 4800, 2400});
    Check(all.left == 0 && all.top == 0 && all.right == 512 && all.bottom == 409, "2b  the game's whole-window scissor: (%ld, %ld)-(%ld, %ld)", all.left,
          all.top, all.right, all.bottom);
    Check(half.left == 256 && half.top == 260 && half.right == 512 && half.bottom == 409, "2c  a scissor over the corner's right part: (%ld, %ld)-(%ld, %ld)",
          half.left, half.top, half.right, half.bottom);
    Check(!(away.left < away.right && away.top < away.bottom), "2d  a scissor right of the corner: nothing inside (%ld, %ld)-(%ld, %ld)", away.left,
          away.top, away.right, away.bottom);
    const hudgrab::Pixels t = hudgrab::InTarget({240, 0, 480, 240}, hudgrab::BottomLeft(0.144f, 0.115f, 2.0f));
    Check(t.left == 240 && t.top == 212 && t.right == 275 && t.bottom == 240, "2e  the corner in an eye's copy moved right 240: (%ld, %ld)-(%ld, %ld)",
          t.left, t.top, t.right, t.bottom);
}

unsigned g_seed = 4242;
int RandInt(int lo, int hi) {
    g_seed = g_seed * 1664525u + 1013904223u;
    return lo + static_cast<int>((g_seed >> 8) % static_cast<unsigned>(hi - lo + 1));
}

bool Inside(const hudgrab::Pixels& r, long x, long y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; }

void HoleChecks() {
    int wrong = 0, cases = 0;
    for (int i = 0; i < 400; ++i) {
        const hudgrab::Pixels clip{RandInt(-5, 20), RandInt(-5, 20), RandInt(10, 40), RandInt(10, 40)};
        const hudgrab::Pixels hole{RandInt(-10, 35), RandInt(-10, 35), RandInt(-5, 45), RandInt(-5, 45)};
        hudgrab::Pixels bands[4];
        const int n = hudgrab::Outside(clip, hole, bands);
        ++cases;
        bool bad = n < 0 || n > 4;
        for (long y = -12; y < 48 && !bad; ++y)
            for (long x = -12; x < 48 && !bad; ++x) {
                int in = 0;
                for (int k = 0; k < n; ++k)
                    in += Inside(bands[k], x, y);
                const bool want = Inside(clip, x, y) && !Inside(hole, x, y);
                bad = in != (want ? 1 : 0);
            }
        wrong += bad;
    }
    Check(wrong == 0, "3a  %d random clip and hole rectangles: every pixel outside the hole in exactly one band, none inside (%d wrong)", cases, wrong);
    hudgrab::Pixels bands[4];
    const hudgrab::Pixels clip{0, 0, 100, 50};
    int n = hudgrab::Outside(clip, {200, 0, 300, 50}, bands);
    Check(n == 1 && bands[0].left == 0 && bands[0].right == 100 && bands[0].top == 0 && bands[0].bottom == 50, "3b  a hole that misses: the clip itself (%d)", n);
    n = hudgrab::Outside(clip, {-10, -10, 110, 60}, bands);
    Check(n == 0, "3c  a hole that covers the clip: nothing (%d)", n);
    n = hudgrab::Outside(clip, {0, 40, 10, 50}, bands);
    Check(n == 2, "3d  the bottom-left corner: two bands, above it and right of it (%d)", n);
    n = hudgrab::Outside({0, 0, 0, 50}, {0, 40, 10, 50}, bands);
    Check(n == 0, "3e  an empty clip: nothing (%d)", n);
}

// ---- WARP ----
struct Gpu {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11RasterizerState* scissor = nullptr;
    ID3D11BlendState* add = nullptr;
    ~Gpu() {
        for (IUnknown* p : {static_cast<IUnknown*>(add), static_cast<IUnknown*>(scissor), static_cast<IUnknown*>(layout), static_cast<IUnknown*>(ps),
                            static_cast<IUnknown*>(vs), static_cast<IUnknown*>(ctx), static_cast<IUnknown*>(device)})
            if (p)
                p->Release();
    }
};

const char kShader[] = R"(
struct V { float2 p : POSITION; float4 c : COLOR; };
struct P { float4 p : SV_Position; float4 c : COLOR; };
P VS(V v) { P o; o.p = float4(v.p, 0.5, 1); o.c = v.c; return o; }
float4 PS(P i) : SV_Target { return i.c; }
)";

bool MakeGpu(Gpu& g) {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g.device, nullptr, &g.ctx)))
        return false;
    ID3DBlob *vsb = nullptr, *psb = nullptr;
    bool ok = SUCCEEDED(D3DCompile(kShader, sizeof(kShader) - 1, "hudgrabtest", nullptr, nullptr, "VS", "vs_4_0", 0, 0, &vsb, nullptr)) &&
              SUCCEEDED(D3DCompile(kShader, sizeof(kShader) - 1, "hudgrabtest", nullptr, nullptr, "PS", "ps_4_0", 0, 0, &psb, nullptr));
    if (ok) {
        const D3D11_INPUT_ELEMENT_DESC el[] = {{"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                               {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        ok = SUCCEEDED(g.device->CreateVertexShader(vsb->GetBufferPointer(), vsb->GetBufferSize(), nullptr, &g.vs)) &&
             SUCCEEDED(g.device->CreatePixelShader(psb->GetBufferPointer(), psb->GetBufferSize(), nullptr, &g.ps)) &&
             SUCCEEDED(g.device->CreateInputLayout(el, 2, vsb->GetBufferPointer(), vsb->GetBufferSize(), &g.layout));
    }
    if (vsb)
        vsb->Release();
    if (psb)
        psb->Release();
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    rd.ScissorEnable = TRUE;
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].BlendEnable = TRUE;
    bd.RenderTarget[0].SrcBlend = bd.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
    bd.RenderTarget[0].SrcBlendAlpha = bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    bd.RenderTarget[0].BlendOp = bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    return ok && SUCCEEDED(g.device->CreateRasterizerState(&rd, &g.scissor)) && SUCCEEDED(g.device->CreateBlendState(&bd, &g.add));
}

struct Target {
    ID3D11Texture2D* tex = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    int w = 0, h = 0;
    ~Target() {
        if (rtv)
            rtv->Release();
        if (tex)
            tex->Release();
    }
};

bool MakeTarget(Gpu& g, int w, int h, Target& t) {
    D3D11_TEXTURE2D_DESC d{};
    d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_RENDER_TARGET;
    t.w = w, t.h = h;
    return SUCCEEDED(g.device->CreateTexture2D(&d, nullptr, &t.tex)) && SUCCEEDED(g.device->CreateRenderTargetView(t.tex, nullptr, &t.rtv));
}

std::vector<unsigned> ReadBack(Gpu& g, Target& t) {
    D3D11_TEXTURE2D_DESC d{};
    t.tex->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* s = nullptr;
    std::vector<unsigned> out(static_cast<size_t>(t.w) * t.h, 0u);
    if (FAILED(g.device->CreateTexture2D(&d, nullptr, &s)))
        return out;
    g.ctx->CopyResource(s, t.tex);
    D3D11_MAPPED_SUBRESOURCE m;
    if (SUCCEEDED(g.ctx->Map(s, 0, D3D11_MAP_READ, 0, &m))) {
        for (int y = 0; y < t.h; ++y)
            std::memcpy(&out[static_cast<size_t>(y) * t.w], static_cast<const unsigned char*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, t.w * 4u);
        g.ctx->Unmap(s, 0);
    }
    s->Release();
    return out;
}

struct Square {
    float x0, y0, x1, y1;  // the window's pixels (480x240)
    float c[4];
};
// The minimap's corner of a 480x240 window is (0, 212.4)-(34.56, 240): one square inside it, one just right of it (the squad list), one at the far
// bottom right (the ammo counter).
const Square kSquares[3] = {{4, 216, 30, 236, {1, 0, 0, 1}}, {40, 214, 60, 234, {0, 1, 0, 1}}, {440, 200, 476, 236, {0, 0, 1, 1}}};

// Each square as two triangles in the window viewport's clip space (as the HUD's own vertex shader puts its layout), drawn through viewport vp.
void DrawSquares(Gpu& g, Target& t, const D3D11_VIEWPORT& vp, const D3D11_RECT& cut, const Square* squares, int count, bool additive) {
    std::vector<float> v;
    for (int i = 0; i < count; ++i) {
        const Square& s = squares[i];
        const float l = s.x0 / 240.0f - 1.0f, r = s.x1 / 240.0f - 1.0f, top = 1.0f - s.y0 / 120.0f, bottom = 1.0f - s.y1 / 120.0f;
        const float corners[6][2] = {{l, top}, {r, top}, {l, bottom}, {r, top}, {r, bottom}, {l, bottom}};
        for (const auto& c : corners)
            v.insert(v.end(), {c[0], c[1], s.c[0], s.c[1], s.c[2], s.c[3]});
    }
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = static_cast<UINT>(v.size() * sizeof(float));
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    D3D11_SUBRESOURCE_DATA init{v.data(), 0, 0};
    ID3D11Buffer* vb = nullptr;
    if (FAILED(g.device->CreateBuffer(&bd, &init, &vb)))
        return;
    const UINT stride = 24, offset = 0;
    g.ctx->IASetVertexBuffers(0, 1, &vb, &stride, &offset);
    g.ctx->IASetInputLayout(g.layout);
    g.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g.ctx->VSSetShader(g.vs, nullptr, 0);
    g.ctx->PSSetShader(g.ps, nullptr, 0);
    g.ctx->RSSetState(g.scissor);
    g.ctx->OMSetBlendState(additive ? g.add : nullptr, nullptr, 0xffffffff);
    g.ctx->OMSetRenderTargets(1, &t.rtv, nullptr);
    g.ctx->RSSetViewports(1, &vp);
    g.ctx->RSSetScissorRects(1, &cut);
    g.ctx->Draw(static_cast<UINT>(v.size() / 6), 0);
    vb->Release();
}

void GrabOnGpu(Gpu& g) {
    Target window;
    hudgrab::Plan p;
    const hudgrab::Rect corner = hudgrab::BottomLeft(0.144f, 0.115f, 2.0f);
    if (!MakeTarget(g, 480, 240, window) || !hudgrab::PlanFor({0, 0, 480, 240}, corner, 128, p)) {
        Check(false, "4   the window and the corner's plan on WARP");
        return;
    }
    Target grab;
    MakeTarget(g, p.width, p.height, grab);
    const float clear[4] = {0, 0, 0, 0};
    g.ctx->ClearRenderTargetView(window.rtv, clear);
    g.ctx->ClearRenderTargetView(grab.rtv, clear);
    DrawSquares(g, window, {0, 0, 480, 240, 0, 1}, {0, 0, 480, 240}, kSquares, 3, false);
    const hudgrab::Pixels s = hudgrab::ScissorFor(p, {0, 0, 480, 240});
    DrawSquares(g, grab, {p.viewport.x, p.viewport.y, p.viewport.w, p.viewport.h, 0, 1}, {s.left, s.top, s.right, s.bottom}, kSquares, 3, false);
    const std::vector<unsigned> w = ReadBack(g, window), c = ReadBack(g, grab);
    int compared = 0, wrong = 0, red = 0, green = 0, blue = 0;
    for (int y = 0; y < grab.h; ++y)
        for (int x = 0; x < grab.w; ++x) {
            // The picture pixel's middle back in the window (ToPicture's inverse).
            const float wx = p.originX + (x + 0.5f) / p.scale, wy = p.originY + (y + 0.5f) / p.scale;
            bool edge = false;
            for (const Square& q : kSquares)
                edge |= (std::fabs(wx - q.x0) < 1.0f || std::fabs(wx - q.x1) < 1.0f) && wy > q.y0 - 1 && wy < q.y1 + 1;
            for (const Square& q : kSquares)
                edge |= (std::fabs(wy - q.y0) < 1.0f || std::fabs(wy - q.y1) < 1.0f) && wx > q.x0 - 1 && wx < q.x1 + 1;
            const unsigned px = c[static_cast<size_t>(y) * grab.w + x];
            red += px == 0xff0000ffu, green += px == 0xff00ff00u, blue += px == 0xffff0000u;
            if (edge || wx >= 480 || wy >= 240)
                continue;
            ++compared;
            wrong += px != w[static_cast<size_t>(static_cast<int>(wy)) * 480 + static_cast<int>(wx)];
        }
    Check(compared > grab.w * grab.h / 2 && wrong == 0, "4a  the corner's picture (%dx%d) against the window where it was drawn: %d pixels compared, %d differ",
          grab.w, grab.h, compared, wrong);
    Check(red > 1000 && green == 0 && blue == 0, "4b  in the picture: the corner's square (%d pixels), the one beside it (%d) and the far one (%d) not", red,
          green, blue);
}

void HoleOnGpu(Gpu& g) {
    struct Case {
        const char* what;
        D3D11_VIEWPORT vp;
        hudgrab::Pixels clip;  // the scissor rectangle the draw already had (the eye copy's or the game's)
    };
    const Case cases[3] = {{"the window's own viewport", {0, 0, 480, 240, 0, 1}, {0, 0, 480, 240}},
                           {"an eye's copy moved right 240", {240, 0, 480, 240, 0, 1}, {240, 0, 480, 240}},
                           {"a game scissor rectangle on", {0, 0, 480, 240, 0, 1}, {10, 100, 300, 240}}};
    const Square all{0, 0, 480, 240, {0.25f, 0.25f, 0.25f, 0.25f}};
    for (int i = 0; i < 3; ++i) {
        const Case& k = cases[i];
        Target t;
        if (!MakeTarget(g, 480, 240, t)) {
            Check(false, "5   a target on WARP");
            return;
        }
        const float clear[4] = {0, 0, 0, 0};
        g.ctx->ClearRenderTargetView(t.rtv, clear);
        const hudgrab::Pixels hole = hudgrab::InTarget({k.vp.TopLeftX, k.vp.TopLeftY, k.vp.Width, k.vp.Height}, hudgrab::BottomLeft(0.144f, 0.115f, 2.0f));
        hudgrab::Pixels bands[4];
        const int n = hudgrab::Outside(k.clip, hole, bands);
        for (int b = 0; b < n; ++b)
            DrawSquares(g, t, k.vp, {bands[b].left, bands[b].top, bands[b].right, bands[b].bottom}, &all, 1, true);
        const std::vector<unsigned> px = ReadBack(g, t);
        int holeTouched = 0, once = 0, twice = 0, missed = 0, holePixels = 0;
        for (int y = 0; y < 240; ++y)
            for (int x = 0; x < 480; ++x) {
                const unsigned r = px[static_cast<size_t>(y) * 480 + x] & 0xffu;
                const bool inClip = Inside(k.clip, x, y), inHole = Inside(hole, x, y);
                // (The square covers the viewport only: the moved copy's viewport ends at the window's right edge.)
                const bool inView = x >= k.vp.TopLeftX && x < k.vp.TopLeftX + k.vp.Width;
                if (inHole && inClip) {
                    ++holePixels;
                    holeTouched += r != 0;
                } else if (inClip && inView) {
                    once += r >= 60 && r <= 68;
                    twice += r > 100;
                    missed += r == 0;
                }
            }
        Check(n > 0 && holePixels > 0 && holeTouched == 0 && twice == 0 && missed == 0 && once > 0,
              "5%c  %s: the hole (%ld, %ld)-(%ld, %ld) in %d bands: %d hole pixels touched; %d drawn once, %d twice, %d missed", 'a' + i, k.what, hole.left,
              hole.top, hole.right, hole.bottom, n, holeTouched, once, twice, missed);
    }
}

}  // namespace

void SqueezedChecks() {
    using namespace hudgrab;
    const Rect band{0.03f, 0.82f, 0.97f, 0.965f};
    const View window{0, 0, 5800, 2900}, eye{0, 0, 2900, 2900};
    Plan w, e;
    const bool ok = PlanFor(LaidOut(window), band, 4096, w) && PlanFor(LaidOut(eye), band, 4096, e);
    Check(ok && w.width == e.width && w.height == e.height && w.height == 316 && std::fabs(w.viewport.x - e.viewport.x) < 0.01f &&
              std::fabs(w.viewport.w - e.viewport.w) < 0.01f && std::fabs(w.viewport.y - e.viewport.y) < 0.01f,
          "6  an eye's square planned as the window: %dx%d, the viewport the same", e.width, e.height);
    const Pixels a = ScissorFor(w, LaidOut(window, {400, 2500, 800, 2800})), b = ScissorFor(e, LaidOut(eye, {200, 2500, 400, 2800}));
    Check(a.left == b.left && a.right == b.right && a.top == b.top && a.bottom == b.bottom && a.left < a.right, "6  its scissor rectangle the same: %ld-%ld, %ld-%ld",
          b.left, b.right, b.top, b.bottom);
    const View wide = LaidOut(View{0, 0, 2900, 1630});
    Check(wide.w == 2900 && wide.h == 1630 && !Squeezed({0, 0, 0, 0}), "6  a 16:9 viewport left as it is");
}

int main() {
    printf("hudgrabtest: the HUD grab and its hole (src/hudgrab.h, #53)\n");
    PlanChecks();
    CornerAndScissorChecks();
    HoleChecks();
    SqueezedChecks();
    Gpu g;
    if (!MakeGpu(g)) {
        Skip("4, 5  no software graphics card (WARP) here");
    } else {
        GrabOnGpu(g);
        HoleOnGpu(g);
    }
    printf("hudgrabtest: %d failed\n", g_failed);
    return g_failed;
}
