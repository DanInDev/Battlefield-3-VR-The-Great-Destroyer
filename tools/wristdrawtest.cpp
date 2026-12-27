// The ammo counter drawn into the eyes (issue #22: src/wristview.h, the painter in src/wristpanel.*): where a panel lands in each eye, and the picture
// drawn there on a software graphics card (WARP), without the game. Each check prints PASS, FAIL or SKIP (no WARP here); the exit code is the number
// failed.
//   1  the projection: room points through wristview::Clip against the same worked out apart here (the head's turn as a matrix, a perspective
//      matrix), 200 points and heads, within 1e-4; behind the eye or nearer than its near plane refused; a near point sits further right in the
//      left eye than in the right (the eyes' offsets)
//   2  the bench's made-up glance (wristview::BenchPose, wristdraw "wristtest"): the real glance (wristglance, the right wrist) shows it after its
//      dwell, and the counter's four corners land inside both eyes' pictures
//   3  the picture on WARP: the counter (27 over 4/30) painted into both halves of a 2:1 target as the game's Present does; every pixel well
//      outside the panel untouched; inside, each pixel against the counter's picture worked out by hand (Composite) at the point its eye's ray
//      meets the panel (not flipped, not mirrored, perspective-correct): where the picture is flat within 4, everywhere 97 percent within 16
//   4  the state the caller had bound (its target, viewport, pixel shader view and sampler, blend) is as it was after a paint
//   5  a panel fading: painted at half its opacity it is half way between what was there and the panel whole; at none, nothing
// Usage: wristdrawtest

#include <d3d11.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <vector>

#include "../src/wristglance.h"
#include "../src/wristpanel.h"
#include "../src/wristview.h"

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

using wristglance::Pose;
using wristglance::Q4;
using wristglance::V3;

// The rotation matrix of a unit quaternion (rows), the textbook formula: worked out apart from wristglance::Rotate.
void Matrix(const Q4& q0, float m[3][3]) {
    const float l = std::sqrt(q0.x * q0.x + q0.y * q0.y + q0.z * q0.z + q0.w * q0.w);
    const float x = q0.x / l, y = q0.y / l, z = q0.z / l, w = q0.w / l;
    m[0][0] = 1 - 2 * (y * y + z * z), m[0][1] = 2 * (x * y - z * w), m[0][2] = 2 * (x * z + y * w);
    m[1][0] = 2 * (x * y + z * w), m[1][1] = 1 - 2 * (x * x + z * z), m[1][2] = 2 * (y * z - x * w);
    m[2][0] = 2 * (x * z - y * w), m[2][1] = 2 * (y * z + x * w), m[2][2] = 1 - 2 * (x * x + y * y);
}

// The clip point by matrices: the eye's view (the head's turn transposed, the eye moved along the head's right), then a right-handed perspective
// matrix looking along -z (x and y scaled by the angle, w the depth).
bool ClipApart(const Pose& head, float offset, float tanY, float aspect, float nearPlane, const V3& p, float out[4]) {
    float m[3][3];
    Matrix(head.orientation, m);
    const float eye[3] = {head.position.x + m[0][0] * offset, head.position.y + m[1][0] * offset, head.position.z + m[2][0] * offset};
    const float d[3] = {p.x - eye[0], p.y - eye[1], p.z - eye[2]};
    float v[3];
    for (int r = 0; r < 3; ++r)
        v[r] = m[0][r] * d[0] + m[1][r] * d[1] + m[2][r] * d[2];  // the transpose: room to head
    const float proj[4][4] = {{1.0f / (tanY * aspect), 0, 0, 0}, {0, 1.0f / tanY, 0, 0}, {0, 0, -0.5f, 0}, {0, 0, -1.0f, 0}};
    const float h[4] = {v[0], v[1], v[2], 1.0f};
    for (int r = 0; r < 4; ++r)
        out[r] = proj[r][0] * h[0] + proj[r][1] * h[1] + proj[r][2] * h[2] + proj[r][3] * h[3];
    return out[3] >= nearPlane;
}

unsigned g_seed = 12345;
float Rand(float lo, float hi) {
    g_seed = g_seed * 1664525u + 1013904223u;
    return lo + (hi - lo) * ((g_seed >> 8) / 16777216.0f);
}

void ProjectionChecks() {
    int worst = 0, refusedRight = 0, cases = 0;
    double worstError = 0.0;
    for (int i = 0; i < 200; ++i) {
        Pose head;
        head.position = {Rand(-2, 2), Rand(1, 2), Rand(-2, 2)};
        head.orientation = {Rand(-1, 1), Rand(-1, 1), Rand(-1, 1), Rand(-1, 1)};
        const V3 p{head.position.x + Rand(-1, 1), head.position.y + Rand(-1, 1), head.position.z + Rand(-1, 1)};
        wristview::Eye e;
        e.offset = Rand(-0.04f, 0.04f);
        e.tanHalfFovY = Rand(0.5f, 1.5f);
        e.aspect = Rand(0.8f, 1.2f);
        e.nearPlane = 0.06f;
        float apart[4];
        const bool inFront = ClipApart(head, e.offset, e.tanHalfFovY, e.aspect, e.nearPlane, p, apart);
        wristview::Clip4 c;
        const bool got = wristview::Clip(head, e, p, c);
        if (got != inFront) {
            ++worst;
            continue;
        }
        if (!got) {
            ++refusedRight;
            continue;
        }
        ++cases;
        const double err = std::fmax(std::fmax(std::fabs(c.x - apart[0]), std::fabs(c.y - apart[1])),
                                     std::fmax(std::fabs(c.z - apart[2]), std::fabs(c.w - apart[3])));
        worstError = std::fmax(worstError, err);
    }
    Check(worst == 0 && worstError < 1e-4 && cases > 50,
          "1a  200 room points and heads: Clip against the matrices worked out apart, %d agree within %.1e (worst %.1e), %d refused by both "
          "(behind or too near), %d disagree on refusing",
          cases, 1e-4, worstError, refusedRight, worst);

    Pose head;  // at the origin, looking along -z
    wristview::Eye e;
    e.tanHalfFovY = 1.0f;
    e.aspect = 1.0f;
    wristview::Clip4 c;
    Check(!wristview::Clip(head, e, {0.0f, 0.0f, 0.5f}, c) && !wristview::Clip(head, e, {0.0f, 0.0f, -0.03f}, c) &&
              wristview::Clip(head, e, {0.0f, 0.0f, -0.07f}, c),
          "1b  a point behind the eye and one 3 cm ahead (inside the 6 cm near plane) refused; 7 cm ahead taken");
    wristview::Eye left = e, right = e;
    left.offset = -0.032f, right.offset = 0.032f;
    wristview::Clip4 cl, cr;
    const V3 ahead{0.0f, 0.0f, -0.4f};
    {
        // A window moved 0.12 of its width left and 0.11 of its height down (a Pimax's left eye): straight ahead 120 px right and 110 px up of the middle, at any depth.
        wristview::Eye moved = e;
        moved.right = -0.12f, moved.up = -0.11f;
        bool there = true;
        for (const float z : {-0.4f, -5.0f}) {
            wristview::Clip4 cm;
            float mx = 0, my = 0;
            there = there && wristview::Clip(head, moved, {0.0f, 0.0f, z}, cm);
            wristview::ToPixel(cm, 1000.0f, 1000.0f, mx, my);
            there = there && std::fabs(mx - 620.0f) < 0.5f && std::fabs(my - 390.0f) < 0.5f;
        }
        Check(there, "1d  an eye's picture drawn off-centre: straight ahead that share off its middle, near and far");
    }
    const bool ok = wristview::Clip(head, left, ahead, cl) && wristview::Clip(head, right, ahead, cr);
    float lx = 0, ly = 0, rx = 0, ry = 0;
    if (ok) {
        wristview::ToPixel(cl, 1000.0f, 1000.0f, lx, ly);
        wristview::ToPixel(cr, 1000.0f, 1000.0f, rx, ry);
    }
    // The left eye sits to the left: a point straight ahead of the head is to its right. 0.032 / 0.4 of the half-width: 40 px of 500 each way.
    Check(ok && std::fabs(lx - 540.0f) < 0.5f && std::fabs(rx - 460.0f) < 0.5f && std::fabs(ly - 500.0f) < 0.5f && std::fabs(ry - 500.0f) < 0.5f,
          "1c  a point 40 cm straight ahead: at x %.1f in the left eye's 1000 px picture (540 expected), %.1f in the right's (460), both at y %.1f", lx,
          rx, ly);
}

constexpr float kTan = 1.0f, kOffset = 0.032f;
constexpr int kHalf = 512, kHeight = 512;

wristpanel::Quad BenchQuad(Pose& head, Pose& grip) {
    wristview::BenchPose(head, grip);
    return wristpanel::CounterOn(grip, grip, head.position, static_cast<float>(wristpanel::kPanelHeight) / wristpanel::kPanelWidth, false);
}

void GlanceChecks() {
    Pose head, grip;
    const wristpanel::Quad q = BenchQuad(head, grip);
    wristglance::Glance g(wristglance::RightWrist());
    const bool before = g.Update(head, grip, true, 0.2f);
    const bool after = g.Update(head, grip, true, 0.1f);
    Check(wristglance::InView(head, grip, wristglance::RightWrist()) && !before && after,
          "2a  the bench's made-up pose: the right wrist's glance holds; not shown at 0.2 s, shown at 0.3 s (the 0.25 s dwell)");
    bool inside = true;
    for (int eye = 0; eye < 2; ++eye) {
        wristview::Eye e;
        e.offset = eye == 0 ? -kOffset : kOffset;
        e.tanHalfFovY = kTan;
        float corners[4][4];
        if (!wristview::Corners(head, e, q.corners, corners)) {
            inside = false;
            continue;
        }
        for (auto& c : corners)
            inside = inside && std::fabs(c[0] / c[3]) < 1.0f && std::fabs(c[1] / c[3]) < 1.0f;
    }
    Check(inside, "2b  the counter's four corners inside both eyes' pictures (90 degrees, square)");
}

// The counter's picture worked out by hand, sampled bilinearly at (u, v) in [0, 1] (texel centres at half pixels, clamped), premultiplied.
void Sample(const std::vector<unsigned char>& rgba, float u, float v, float out[4]) {
    const float x = u * wristpanel::kPanelWidth - 0.5f, y = v * wristpanel::kPanelHeight - 0.5f;
    const int x0 = static_cast<int>(std::floor(x)), y0 = static_cast<int>(std::floor(y));
    const float fx = x - x0, fy = y - y0;
    for (int k = 0; k < 4; ++k)
        out[k] = 0.0f;
    for (int j = 0; j < 2; ++j)
        for (int i = 0; i < 2; ++i) {
            const int xi = std::min(std::max(x0 + i, 0), wristpanel::kPanelWidth - 1), yi = std::min(std::max(y0 + j, 0), wristpanel::kPanelHeight - 1);
            const float wgt = (i ? fx : 1 - fx) * (j ? fy : 1 - fy);
            for (int k = 0; k < 4; ++k)
                out[k] += wgt * rgba[(static_cast<size_t>(yi) * wristpanel::kPanelWidth + xi) * 4 + k];
        }
}
bool Flat(const std::vector<unsigned char>& rgba, float u, float v) {
    const int x0 = static_cast<int>(std::floor(u * wristpanel::kPanelWidth - 0.5f)), y0 = static_cast<int>(std::floor(v * wristpanel::kPanelHeight - 0.5f));
    for (int j = -1; j <= 2; ++j)
        for (int i = -1; i <= 2; ++i)
            for (int k = 0; k < 4; ++k) {
                const int xi = std::min(std::max(x0 + i, 0), wristpanel::kPanelWidth - 1), yi = std::min(std::max(y0 + j, 0), wristpanel::kPanelHeight - 1);
                const int xr = std::min(std::max(x0, 0), wristpanel::kPanelWidth - 1), yr = std::min(std::max(y0, 0), wristpanel::kPanelHeight - 1);
                if (rgba[(static_cast<size_t>(yi) * wristpanel::kPanelWidth + xi) * 4 + k] != rgba[(static_cast<size_t>(yr) * wristpanel::kPanelWidth + xr) * 4 + k])
                    return false;
            }
    return true;
}

struct Dev {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ~Dev() {
        if (ctx)
            ctx->Release();
        if (device)
            device->Release();
    }
};

void GpuChecks() {
    Dev dev;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &dev.device, nullptr, &dev.ctx))) {
        Skip("3, 4  no software graphics card (WARP) here");
        return;
    }
    wristpanel::Counter counter;
    wristpanel::Painter painter;
    if (!counter.Init(dev.device) || !painter.Init(dev.device)) {
        Check(false, "3   the counter and the painter made on WARP");
        return;
    }
    const wristpanel::Counts counts{true, 27, 120, 30};
    counter.Draw(dev.ctx, counts);
    std::vector<unsigned char> picture;
    wristpanel::Composite(counts, picture);

    D3D11_TEXTURE2D_DESC td{};
    td.Width = kHalf * 2;
    td.Height = kHeight;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET;
    ID3D11Texture2D* target = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    dev.device->CreateTexture2D(&td, nullptr, &target);
    dev.device->CreateRenderTargetView(target, nullptr, &rtv);
    const float clear[4] = {0.0f, 0.0f, 1.0f, 1.0f};
    dev.ctx->ClearRenderTargetView(rtv, clear);

    // 4's: what a caller has bound (another target, a viewport, a view and a sampler in the pixel shader's slot 0, a blend).
    ID3D11Texture2D* otherTex = nullptr;
    ID3D11RenderTargetView* otherRtv = nullptr;
    D3D11_TEXTURE2D_DESC od = td;
    od.Width = od.Height = 16;
    od.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    dev.device->CreateTexture2D(&od, nullptr, &otherTex);
    dev.device->CreateRenderTargetView(otherTex, nullptr, &otherRtv);
    ID3D11Texture2D* viewTex = nullptr;
    ID3D11ShaderResourceView* callerSrv = nullptr;
    od.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    dev.device->CreateTexture2D(&od, nullptr, &viewTex);
    dev.device->CreateShaderResourceView(viewTex, nullptr, &callerSrv);
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    ID3D11SamplerState* callerSampler = nullptr;
    dev.device->CreateSamplerState(&sd, &callerSampler);
    D3D11_BLEND_DESC bdsc{};
    bdsc.RenderTarget[0].RenderTargetWriteMask = 0x5;
    ID3D11BlendState* callerBlend = nullptr;
    dev.device->CreateBlendState(&bdsc, &callerBlend);
    dev.ctx->OMSetRenderTargets(1, &otherRtv, nullptr);
    const D3D11_VIEWPORT callerVp{1.0f, 2.0f, 13.0f, 11.0f, 0.25f, 0.75f};
    dev.ctx->RSSetViewports(1, &callerVp);
    dev.ctx->PSSetShaderResources(0, 1, &callerSrv);
    dev.ctx->PSSetSamplers(0, 1, &callerSampler);
    const float callerFactor[4] = {0.5f, 0.25f, 0.125f, 1.0f};
    dev.ctx->OMSetBlendState(callerBlend, callerFactor, 0x0F0F0F0F);

    Pose head, grip;
    const wristpanel::Quad q = BenchQuad(head, grip);
    bool painted[2] = {};
    for (int eye = 0; eye < 2; ++eye) {
        wristview::Eye e;
        e.offset = eye == 0 ? -kOffset : kOffset;
        e.tanHalfFovY = kTan;
        float corners[4][4];
        const D3D11_VIEWPORT vp{static_cast<float>(eye * kHalf), 0.0f, static_cast<float>(kHalf), static_cast<float>(kHeight), 0.0f, 1.0f};
        painted[eye] = wristview::Corners(head, e, q.corners, corners) && painter.Draw(dev.ctx, rtv, vp, corners, counter.View());
    }

    // 4: as the caller had it.
    ID3D11RenderTargetView* nowRtv = nullptr;
    dev.ctx->OMGetRenderTargets(1, &nowRtv, nullptr);
    D3D11_VIEWPORT nowVp{};
    UINT nvp = 1;
    dev.ctx->RSGetViewports(&nvp, &nowVp);
    ID3D11ShaderResourceView* nowSrv = nullptr;
    dev.ctx->PSGetShaderResources(0, 1, &nowSrv);
    ID3D11SamplerState* nowSampler = nullptr;
    dev.ctx->PSGetSamplers(0, 1, &nowSampler);
    ID3D11BlendState* nowBlend = nullptr;
    float nowFactor[4] = {};
    UINT nowMask = 0;
    dev.ctx->OMGetBlendState(&nowBlend, nowFactor, &nowMask);
    Check(nowRtv == otherRtv && nvp == 1 && nowVp.TopLeftX == 1.0f && nowVp.Width == 13.0f && nowVp.MinDepth == 0.25f && nowSrv == callerSrv &&
              nowSampler == callerSampler && nowBlend == callerBlend && nowFactor[1] == 0.25f && nowMask == 0x0F0F0F0F,
          "4   after both paints: the caller's target, viewport, pixel shader view and sampler (slot 0), blend, its factor and mask as bound");
    for (IUnknown* u : {static_cast<IUnknown*>(nowRtv), static_cast<IUnknown*>(nowSrv), static_cast<IUnknown*>(nowSampler), static_cast<IUnknown*>(nowBlend)})
        if (u)
            u->Release();

    // Read back.
    D3D11_TEXTURE2D_DESC rd = td;
    rd.Usage = D3D11_USAGE_STAGING;
    rd.BindFlags = 0;
    rd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* staging = nullptr;
    dev.device->CreateTexture2D(&rd, nullptr, &staging);
    dev.ctx->CopyResource(staging, target);
    D3D11_MAPPED_SUBRESOURCE m{};
    dev.ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m);
    const auto px = [&](int x, int y, int k) { return static_cast<const unsigned char*>(m.pData)[y * m.RowPitch + x * 4 + k]; };

    float rm[3][3];
    Matrix(head.orientation, rm);
    const V3 n{q.right.y * q.up.z - q.right.z * q.up.y, q.right.z * q.up.x - q.right.x * q.up.z, q.right.x * q.up.y - q.right.y * q.up.x};
    for (int eye = 0; eye < 2; ++eye) {
        const float off = eye == 0 ? -kOffset : kOffset;
        const V3 o{head.position.x + rm[0][0] * off, head.position.y + rm[1][0] * off, head.position.z + rm[2][0] * off};
        int outside = 0, outsideTouched = 0, inside = 0, near16 = 0, flat = 0, flatOff = 0, worstFlat = 0;
        for (int y = 0; y < kHeight; ++y) {
            for (int x = 0; x < kHalf; ++x) {
                // The pixel's ray from this eye (the head's frame, then the room's) to the panel's plane.
                const float nx = (x + 0.5f) / kHalf * 2.0f - 1.0f, ny = 1.0f - (y + 0.5f) / kHeight * 2.0f;
                const float dh[3] = {nx * kTan, ny * kTan, -1.0f};
                const V3 d{rm[0][0] * dh[0] + rm[0][1] * dh[1] + rm[0][2] * dh[2], rm[1][0] * dh[0] + rm[1][1] * dh[1] + rm[1][2] * dh[2],
                           rm[2][0] * dh[0] + rm[2][1] * dh[1] + rm[2][2] * dh[2]};
                const float denom = d.x * n.x + d.y * n.y + d.z * n.z;
                const V3 tl = q.corners[0];
                const float t = std::fabs(denom) > 1e-9f ? ((tl.x - o.x) * n.x + (tl.y - o.y) * n.y + (tl.z - o.z) * n.z) / denom : -1.0f;
                const V3 hit{o.x + d.x * t, o.y + d.y * t, o.z + d.z * t};
                const float u = ((hit.x - tl.x) * q.right.x + (hit.y - tl.y) * q.right.y + (hit.z - tl.z) * q.right.z) / q.width;
                const float v = ((tl.x - hit.x) * q.up.x + (tl.y - hit.y) * q.up.y + (tl.z - hit.z) * q.up.z) / q.height;
                const int gx = eye * kHalf + x;
                const float margin = 0.03f;
                if (t <= 0.0f || u < -margin || u > 1 + margin || v < -margin || v > 1 + margin) {
                    ++outside;
                    if (px(gx, y, 0) != 0 || px(gx, y, 1) != 0 || px(gx, y, 2) != 255)
                        ++outsideTouched;
                    continue;
                }
                if (u < margin || u > 1 - margin || v < margin || v > 1 - margin)
                    continue;  // the edge's pixels: half covered
                ++inside;
                float s[4];
                Sample(picture, u, v, s);
                // Premultiplied over the clear (0, 0, 255).
                const float expect[3] = {s[0], s[1], s[2] + 255.0f * (1.0f - s[3] / 255.0f)};
                int worst = 0;
                for (int k = 0; k < 3; ++k)
                    worst = std::max(worst, static_cast<int>(std::lround(std::fabs(px(gx, y, k) - expect[k]))));
                near16 += worst <= 16;
                if (Flat(picture, u, v)) {
                    ++flat;
                    flatOff += worst > 4;
                    worstFlat = std::max(worstFlat, worst);
                }
            }
        }
        Check(painted[eye] && outside > 0 && outsideTouched == 0,
              "3%c  %s eye: painted; %d pixels well outside the panel, %d touched", eye == 0 ? 'a' : 'b', eye == 0 ? "left" : "right", outside,
              outsideTouched);
        Check(inside > 2000 && flat > 500 && flatOff == 0 && near16 * 100 >= inside * 97,
              "3%c  %s eye: %d pixels inside against the counter's picture at its ray's point: %d where flat, %d of them off by more than 4 (worst %d); "
              "%d within 16 (97 percent wanted)",
              eye == 0 ? 'c' : 'd', eye == 0 ? "left" : "right", inside, flat, flatOff, worstFlat, near16);
    }
    dev.ctx->Unmap(staging, 0);

    // 5: a panel fading: the left eye's again at each opacity over the clear colour, its middle between the clear's and the whole panel's.
    wristview::Eye e;
    e.offset = -kOffset;
    e.tanHalfFovY = kTan;
    float corners[4][4];
    const D3D11_VIEWPORT vp{0.0f, 0.0f, static_cast<float>(kHalf), static_cast<float>(kHeight), 0.0f, 1.0f};
    wristview::Corners(head, e, q.corners, corners);
    for (const bool opaque : {false, true}) {
        const float levels[3] = {1.0f, 0.5f, 0.0f};
        std::vector<unsigned char> seen[3];
        for (int i = 0; i < 3; ++i) {
            dev.ctx->ClearRenderTargetView(rtv, clear);
            painter.Draw(dev.ctx, rtv, vp, corners, counter.View(), opaque, nullptr, levels[i]);
            dev.ctx->CopyResource(staging, target);
            dev.ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m);
            for (int y = 0; y < kHeight; ++y)
                for (int x = 0; x < kHalf; ++x)
                    for (int k = 0; k < 3; ++k)
                        seen[i].push_back(static_cast<unsigned char>(px(x, y, k)));
            dev.ctx->Unmap(staging, 0);
        }
        int touched = 0, changed = 0, off = 0;
        for (size_t i = 0; i < seen[0].size(); ++i) {
            const int bare = i % 3 == 2 ? 255 : 0;
            touched += seen[2][i] != bare;
            changed += seen[0][i] != bare;
            off += std::abs(2 * seen[1][i] - seen[0][i] - bare) > 4;
        }
        Check(changed > 2000 && touched == 0 && off == 0, "5   %s at 1, 0.5 and 0: %d values drawn, %d not half way at 0.5, %d touched at 0",
              opaque ? "the game's HUD (opaque)" : "the counter", changed, off, touched);
    }
    for (IUnknown* u : {static_cast<IUnknown*>(staging), static_cast<IUnknown*>(rtv), static_cast<IUnknown*>(target), static_cast<IUnknown*>(otherRtv),
                        static_cast<IUnknown*>(otherTex), static_cast<IUnknown*>(callerSrv), static_cast<IUnknown*>(viewTex),
                        static_cast<IUnknown*>(callerSampler), static_cast<IUnknown*>(callerBlend)})
        if (u)
            u->Release();
}

}  // namespace

int main() {
    printf("wristdrawtest: the ammo counter drawn into the eyes (#22)\n");
    ProjectionChecks();
    GlanceChecks();
    GpuChecks();
    printf("%s (%d failed)\n", g_failed ? "FAIL" : "PASS", g_failed);
    return g_failed;
}
