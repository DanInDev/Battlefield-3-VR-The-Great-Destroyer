// A hand on what's drawn (src/palmgap.h), and the depth picture read round it (src/palmgaprun.cpp) on Windows' software device: made-up walls drawn behind or
// before the game's own shape, tilted, bumpy, narrow, a hand and an arm over them, two eyes at 0.3 to 0.9 m; how far the hand goes, how fast, and what it
// leaves alone; the context's state as it was. And the wiring, read from src\.

#include <windows.h>
#include <d3d11.h>

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <random>
#include <string>
#include <vector>

#include "../src/palmgap.h"
#include "../src/palmgaprun.h"

namespace {

int g_checks = 0, g_failed = 0;
void Check(const char* name, bool ok, const std::string& what) {
    ++g_checks, g_failed += !ok;
    std::printf("%s  %s   %s\n", ok ? "pass" : "FAIL", name, what.c_str());
}
std::string F(const char* f, double a = 0, double b = 0, double c = 0, double d = 0) {
    char t[300];
    std::snprintf(t, sizeof(t), f, a, b, c, d);
    return t;
}

using palmgap::Camera;
using palmgap::Look;
constexpr int kW = 1024, kH = 1024;

void Unit(float* v) {
    const float l = std::sqrt(palmgap::Dot(v, v));
    for (int i = 0; i < 3; ++i)
        v[i] /= l;
}
Camera At(const double* eye, const double* to, float along) {
    Camera c;
    float* const r = c.rows;
    for (int i = 0; i < 3; ++i)
        r[6 + i] = static_cast<float>(eye[i] - to[i]);
    Unit(r + 6);
    const float up[3] = {0.02f, 1.0f, 0.01f};
    r[0] = up[1] * r[8] - up[2] * r[7], r[1] = up[2] * r[6] - up[0] * r[8], r[2] = up[0] * r[7] - up[1] * r[6];
    Unit(r);
    r[3] = r[7] * r[2] - r[8] * r[1], r[4] = r[8] * r[0] - r[6] * r[2], r[5] = r[6] * r[1] - r[7] * r[0];
    for (int i = 0; i < 3; ++i)
        c.eye[i] = eye[i] + r[i] * along;
    c.high = c.wide = std::tan(0.5f * 1.75f);
    c.off[0] = along < 0 ? -0.03f : 0.03f, c.off[1] = 0.01f;
    c.nearPlane = 0.06f, c.farPlane = 2000.0f;
    return c;
}

// A drawn world: how far along a ray from the eye it's met, or 0; and whether that's the player's own.
struct Hit { double t; bool mine; };
using World = std::function<Hit(const double* eye, const double* way)>;
Hit Pixel(const Camera& c, const World& w, int x, int y, float& depth) {
    const float nx = 2.0f * (x + 0.5f) / kW - 1.0f, ny = 1.0f - 2.0f * (y + 0.5f) / kH;
    double way[3];
    for (int i = 0; i < 3; ++i)
        way[i] = c.rows[i] * (nx + 2.0 * c.off[0]) * c.wide + c.rows[3 + i] * (ny + 2.0 * c.off[1]) * c.high - c.rows[6 + i];
    const Hit h = w(c.eye, way);  // (t: along the look, way's share of it being 1)
    const double k = c.farPlane / (c.farPlane - c.nearPlane);
    depth = h.t > 0.0 ? static_cast<float>(k - c.nearPlane * k / h.t) : 1.0f;
    return h;
}

constexpr double kAt[3] = {1266.31, 66.72, -838.13};  // a face's place, as far from the world's middle as the levels are
// The drawn face: `off` before the shape's, tilted, bumpy, so wide; the hand over it and its arm.
struct Scene {
    Look look;
    double off = 0.0, tilt = 0.0, bumps = 0.0, wide = 10.0;
    bool hand = true, marked = true;
    Hit operator()(const double* eye, const double* way) const {
        double n[3], best = 0.0;
        for (int i = 0; i < 3; ++i)
            n[i] = look.n[i] + tilt * look.along[i];
        const auto plane = [&](double lift) {
            double a = 0.0, b = 0.0;
            for (int i = 0; i < 3; ++i)
                a += (look.p[i] + look.n[i] * lift - eye[i]) * n[i], b += way[i] * n[i];
            return b < -1e-6 ? a / b : 0.0;
        };
        const auto on = [&](double t, double& u, double& v) {
            u = v = 0.0;
            for (int i = 0; i < 3; ++i) {
                const double d = eye[i] + way[i] * t - look.p[i];
                u += d * look.along[i], v += d * look.across[i];
            }
        };
        double u, v, t = plane(off);
        if (t > 0.0) {
            on(t, u, v);
            if (bumps > 0.0)
                t = plane(off + bumps * std::sin(u * 90.0) * std::cos(v * 70.0));
            if (std::fabs(v) < wide)
                best = t;
        }
        bool mine = false;
        if (hand) {  // the back of the hand and the arm, 2.5 cm over the face
            t = plane(0.025);
            on(t, u, v);
            if (t > 0.0 && std::fabs(v) < 0.055 && u < 0.14 && u > -0.5 && (best <= 0.0 || t < best))
                best = t, mine = marked;
        }
        return {best, mine};
    }
};
Look LookAt(float nx, float ny, float nz, float fx, float fy, float fz) {
    float n[3] = {nx, ny, nz};
    const float f[3] = {fx, fy, fz}, at[3] = {0.31f, 0.72f, -0.13f};
    Unit(n);
    const int origin[3] = {1266, 66, -838};
    const double palm[3] = {kAt[0] + n[0] * 0.02, kAt[1] + n[1] * 0.02, kAt[2] + n[2] * 0.02};  // (2 cm off it: its place on the face is asked for)
    Look l;
    palmgap::Make(l, palm, n, at, origin, f);
    return l;
}
// Both eyes' reading of it, without a card.
bool Reads(const Scene& s, const Camera (&c)[2], float& off, palmgap::Seen (&seen)[2]) {
    bool sure = true;
    for (int e = 0; e < 2; ++e) {
        palmgap::Read r[palmgap::kPoints];
        const bool sees = palmgap::Sees(c[e], s.look);
        for (int k = 0; k < palmgap::kPoints; ++k) {
            float a, b;
            palmgap::PlaceOf(k, a, b);
            double p[3];
            for (int i = 0; i < 3; ++i)
                p[i] = s.look.p[i] + static_cast<double>(s.look.along[i] * a + s.look.across[i] * b);
            r[k].have = sees && palmgap::Pixel(c[e], p, kW, kH, r[k].pixel);
            if (r[k].have)
                r[k].have = !Pixel(c[e], s, r[k].pixel[0], r[k].pixel[1], r[k].depth).mine;
        }
        sure = palmgap::Judge(c[e], s.look, r, kW, kH, seen[e]) && sure;
    }
    off = 0.5f * (seen[0].off + seen[1].off);
    return sure && std::fabs(seen[0].off - seen[1].off) < palmgap::kAgree;
}
void Eyes(const Look& l, double away, double side, double up, Camera (&c)[2]) {
    double eye[3], to[3];
    for (int i = 0; i < 3; ++i) {
        eye[i] = l.p[i] + away * l.n[i] + side * l.across[i] + up * l.along[i];
        to[i] = l.p[i] + 0.1 * l.along[i];
    }
    for (int e = 0; e < 2; ++e)
        c[e] = At(eye, to, e ? 0.032f : -0.032f);
}

void Places() {
    const Look faces[] = {LookAt(1, 0, 0, 0, 1, 0.3f), LookAt(-0.6f, 0.1f, 0.79f, 0.2f, 1, 0), LookAt(0, 1, 0.02f, 0.4f, 0, -1), LookAt(0.7f, 0.7f, 0, 0, 0.2f, 1)};
    const double heads[][3] = {{0.35, 0.0, -0.1}, {0.5, 0.2, -0.15}, {0.6, -0.35, 0.1}, {0.85, 0.1, -0.3}};
    double worst = 0.0;
    int sure = 0, all = 0;
    for (const Look& l : faces)
        for (const auto& h : heads)
            for (const double off : {-0.030, -0.018, -0.007, -0.003, 0.0, 0.004, 0.010}) {
                Scene s;
                s.look = l, s.off = off;
                Camera c[2];
                Eyes(l, h[0], h[1], h[2], c);
                float got = 0.0f;
                palmgap::Seen seen[2];
                ++all;
                if (Reads(s, c, got, seen))
                    ++sure, worst = std::fmax(worst, std::fabs(got - off));
                else
                    std::printf("---- not sure: off %.3f, eye at %.2f %.2f %.2f: %d asked %d met %d flat, %.4f; %d %d %d, %.4f\n", off, h[0], h[1], h[2], seen[0].asked, seen[0].met,
                                seen[0].flat, static_cast<double>(seen[0].off), seen[1].asked, seen[1].met, seen[1].flat, static_cast<double>(seen[1].off));
            }
    Check("A1", sure == all && worst < 0.0005, F("walls drawn 3 cm behind to 1 cm before the shape, a hand and its arm over them: %.0f of %.0f read, %.2f mm out at the most", sure, all, worst * 1000));

    int wrong = 0, taken = 0;
    all = 0;
    for (const Look& l : faces)
        for (const auto& h : heads) {
            for (int kind = 0; kind < 6; ++kind) {
                Scene s;
                s.look = l, s.off = -0.015;
                if (kind == 0) s.off = -0.06;                      // far behind: a hole, a railing
                if (kind == 1) s.off = 0.025;                      // before the shape by a hand's own height
                if (kind == 2) s.tilt = 0.35;                      // another way round
                if (kind == 3) s.bumps = 0.012;                    // sandbags, rubble
                if (kind == 4) s.wide = 0.05;                      // nothing drawn beside the hand
                if (kind == 5) s.off = 0.0, s.marked = false;      // the hand with no marks on it: never taken for the wall
                Camera c[2];
                Eyes(l, h[0], h[1], h[2], c);
                float got = 0.0f;
                palmgap::Seen seen[2];
                ++all;
                if (Reads(s, c, got, seen)) {
                    ++taken;
                    if (kind != 5 || std::fabs(got) > 0.002f)
                        ++wrong, std::printf("---- taken: kind %d, %.4f\n", kind, static_cast<double>(got));
                }
            }
        }
    Check("A2", wrong == 0, F("holes, bumps, another plane, nothing drawn beside it, a hand without marks: left alone (%.0f looks, %.0f taken wrongly)", all, wrong));
}

// One picture of a hand at that face, the drawn palm so far out before the real one: how far along its way out it's moved.
float Step(palmgap::State& s, const Look& l, float behind, bool held, float dt) {
    const float to = palmgap::To(s, l, held);
    palmgap::Move(s, l.n, l.want, to < 0.0f ? std::fmax(to, -behind) : to, -behind, dt);
    return palmgap::Dot(s.by, l.n);
}
void Steps() {
    const Look l = LookAt(1, 0, 0, 0, 1, 0);
    std::mt19937 dice(7);
    std::normal_distribution<float> noise(0.0f, 0.0004f);
    // A wall drawn 1.2 cm behind the shape: the hand comes to it, is pushed 10 cm in, leaves.
    palmgap::State s;
    float worstStep = 0.0f, was = 0.0f, deepest = 0.0f, resting = 0.0f, past = 0.0f;
    for (int f = 0; f < 400; ++f) {
        palmgap::Met(s, l, true, -0.012f + noise(dice));
        const float real = f < 100 ? 0.05f - 0.0015f * f : f < 250 ? -0.10f : -0.10f + 0.0015f * (f - 250);  // the real palm's height over the shape
        const float behind = std::fmax(0.0f, -real);
        const float by = Step(s, l, behind, behind > 0.0f, 1.0f / 72.0f);
        const float drawn = std::fmax(real, 0.0f) + by;
        if (f)
            worstStep = std::fmax(worstStep, std::fabs(drawn - was));
        was = drawn, deepest = std::fmin(deepest, drawn), past = std::fmax(past, real - drawn);
        if (f == 249)
            resting = drawn;
    }
    Check("B1", std::fabs(resting + 0.012f) < 0.001f && deepest > -0.0131f && past < 1e-5f && worstStep < 0.0016f,
          F("drawn 1.2 cm behind: the hand rests %.1f mm off it, never further in than the real one, %.2f mm a picture at the most (the hand's own: 1.5)", (resting + 0.012) * 1000, worstStep * 1000));

    // Trembling answers: the hand on it doesn't.
    float least = 1.0f, most = -1.0f;
    for (int f = 0; f < 600; ++f) {
        palmgap::Met(s, l, true, -0.012f + 1.5f * noise(dice));
        const float by = Step(s, l, 0.05f, true, 1.0f / 72.0f);
        if (f > 60)
            least = std::fmin(least, by), most = std::fmax(most, by);
    }
    Check("B2", most - least < 0.0025f, F("0.6 mm of tremble in what's read: the hand moves %.2f mm in 8 s", (most - least) * 1000));

    // Drawn before the shape: out, while it's held there alone.
    palmgap::State o;
    for (int f = 0; f < 60; ++f)
        palmgap::Met(o, l, true, 0.008f), Step(o, l, 0.02f, true, 1.0f / 72.0f);
    const float held = Step(o, l, 0.02f, true, 1.0f / 72.0f);
    for (int f = 0; f < 60; ++f)
        Step(o, l, 0.0f, false, 1.0f / 72.0f);
    Check("B3", std::fabs(held - 0.008f) < 0.0005f && Step(o, l, 0.0f, false, 1.0f / 72.0f) == 0.0f, F("drawn 8 mm before the shape: put out %.1f mm, and off it not at all", held * 1000));

    // One odd answer, unsure ones, another face: nothing.
    palmgap::State q;
    palmgap::Met(q, l, true, -0.02f), palmgap::Met(q, l, true, -0.004f), palmgap::Met(q, l, false, 0.0f), palmgap::Met(q, l, true, -0.02f), palmgap::Met(q, l, true, -0.02f);
    const bool none = !q.have;
    for (int f = 0; f < 10; ++f)
        palmgap::Met(q, l, true, -0.02f);
    Look round = LookAt(0, 0, 1, 0, 1, 0), aside = l;
    for (int i = 0; i < 3; ++i)
        aside.p[i] += 0.5 * l.across[i];
    float moved = 0.0f;
    for (int f = 0; f < 30; ++f)
        moved = std::fmax(moved, std::fmax(std::fabs(Step(q, round, 0.1f, true, 0.014f)), std::fabs(Step(q, aside, 0.1f, true, 0.014f))));
    Check("B4", none && moved == 0.0f, "one odd answer, unsure ones, a face round the corner, a place half a metre on: the hand stays on the shape");
}

void Words() {
    using palmgap::ReadWord;
    Check("C1", ReadWord("") && ReadWord("palmflat 1\r\nhandslide 1\r\n") && !ReadWord("palmflat 1\r\n palmgap 0\r\n") && ReadWord("palmgap 0\npalmgap 1\n") && ReadWord("palmgaps 0\n") &&
              palmgap::Taken("palmgap 1") && !palmgap::Taken("palmflat 1"),
          "\"palmgap 0/1\": on without its line, the last one counts");
}

std::string Text(const char* name) {
    std::ifstream f(std::string(__FILE__).substr(0, std::string(__FILE__).find_last_of("\\/") + 1) + "../src/" + name, std::ios::binary);
    return {std::istreambuf_iterator<char>(f), {}};
}
void Wiring() {
    const std::string icon = Text("gripicon_run.cpp"), run = Text("palmflatrun.cpp");
    const auto has = [](const std::string& t, const char* w) { return t.find(w) != std::string::npos; };
    Check("C2", has(icon, "palmgaprun::EyePicture(ctx, picture, b.camera, depth, b.nearPlane, b.farPlane);") && has(icon, "    palmgaprun::Present(swap);") &&
              has(icon, "g_known = g_matched >= 0;") && has(icon, "if (g_known)\r\n        palmgaprun::EyePicture(") && has(Text("gripicon_run.h"), "|| palmgaprun::Wanted();") && has(run, "palmgaprun::Want(looks);") && has(run, "OntoDrawn(s, h, p, looks[s]);") && has(run, "palmonto::Look(h, p, look);") && has(run, "palmonto::Put(g, h, p, look, g_out[s]);") && has(run, "palmgaprun::Want(nullptr);") &&
              has(run, "palmgap::Taken(line)"),
          "the eyes' cameras and depth kept while a hand is at a face, its faces asked for each frame, the hand put on what they say");
}

// ---- On Windows' software device ----
void Card() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &ctx))) {
        std::printf("SKIP  D   no software device here\n");
        return;
    }
    const bool made = palmgaprun::Make(device);
    Check("D1", made, std::string("the shader and its buffers are made ") + (palmgaprun::Trouble() ? palmgaprun::Trouble() : ""));
    if (!made)
        return;
    Look looks[2] = {LookAt(1, 0, 0, 0, 1, 0.3f), LookAt(1, 0, 0, 0, 1, -0.3f)};
    for (int i = 0; i < 3; ++i)
        looks[1].p[i] += 0.35 * looks[0].across[i];
    Scene s;
    s.look = looks[0], s.off = -0.014;
    Camera c[2];
    Eyes(looks[0], 0.55, 0.15, -0.1, c);
    ID3D11Texture2D* depth[2] = {};
    for (int narrow = 0; narrow < 2; ++narrow) {
        for (int e = 0; e < 2; ++e) {
            struct Texel { float d; uint32_t s; };
            std::vector<Texel> wide(kW * kH);
            std::vector<uint32_t> thin(kW * kH);
            for (int y = 0; y < kH; ++y)
                for (int x = 0; x < kW; ++x) {
                    Texel& t = wide[y * kW + x];
                    t.s = Pixel(c[e], s, x, y, t.d).mine ? 34u : 2u;
                    thin[y * kW + x] = static_cast<uint32_t>(static_cast<double>(t.d) * 16777215.0 + 0.5) | t.s << 24;
                }
            D3D11_TEXTURE2D_DESC d{};
            d.Width = kW, d.Height = kH, d.MipLevels = d.ArraySize = 1, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
            d.Format = narrow ? DXGI_FORMAT_R24G8_TYPELESS : DXGI_FORMAT_R32G8X24_TYPELESS;
            const D3D11_SUBRESOURCE_DATA data{narrow ? static_cast<const void*>(thin.data()) : wide.data(), static_cast<UINT>(kW * (narrow ? 4 : 8)), 0};
            if (FAILED(device->CreateTexture2D(&d, &data, &depth[e])))
                std::printf("---- no depth picture\n");
        }
        bool got[2] = {};
        palmgaprun::Answer a[2];
        for (int f = 0; f < 60 && !(got[0] && got[1]); ++f) {
            for (int e = 0; e < 2; ++e)
                palmgaprun::Read(ctx, e, looks, c[e], depth[e]);
            ctx->Flush();
            Sleep(5);
            palmgaprun::Fetch(ctx);
            for (int h = 0; h < 2; ++h)
                got[h] = palmgaprun::Take(h, a[h]) || got[h];
        }
        Check(narrow ? "D3" : "D2", got[0] && a[0].sure && std::fabs(a[0].off + 0.014f) < 0.0006f && got[1] && a[1].sure && std::fabs(a[1].off + 0.014f) < 0.0006f,
              F(narrow ? "... and a picture of 24 bits: %.2f mm, %.2f mm" : "both hands' places read back from the depth of both eyes: what's drawn is %.2f mm off, %.2f mm (14 behind)", a[0].off * 1000.0, a[1].off * 1000.0));
        for (auto*& t : depth)
            t->Release(), t = nullptr;
    }
    // The context's state, with the depth picture itself still bound to be drawn into.
    {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = kW, d.Height = kH, d.MipLevels = d.ArraySize = 1, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_DEPTH_STENCIL, d.Format = DXGI_FORMAT_R32G8X24_TYPELESS;
        ID3D11Texture2D *bound = nullptr, *colour = nullptr;
        device->CreateTexture2D(&d, nullptr, &bound);
        D3D11_DEPTH_STENCIL_VIEW_DESC v{};
        v.Format = DXGI_FORMAT_D32_FLOAT_S8X24_UINT, v.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        ID3D11DepthStencilView* dsv = nullptr;
        device->CreateDepthStencilView(bound, &v, &dsv);
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        device->CreateTexture2D(&d, nullptr, &colour);
        ID3D11RenderTargetView* rtv = nullptr;
        ID3D11ShaderResourceView* srv = nullptr;
        device->CreateRenderTargetView(colour, nullptr, &rtv);
        D3D11_BUFFER_DESC b{64, D3D11_USAGE_DEFAULT, D3D11_BIND_SHADER_RESOURCE, 0, 0, 0};
        ID3D11Buffer* some = nullptr;
        device->CreateBuffer(&b, nullptr, &some);
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = DXGI_FORMAT_R32_FLOAT, sv.ViewDimension = D3D11_SRV_DIMENSION_BUFFER, sv.Buffer.NumElements = 16;
        device->CreateShaderResourceView(some, &sv, &srv);
        const float z = 0.94f;
        ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, z, 2);
        ctx->OMSetRenderTargets(1, &rtv, dsv);
        ctx->CSSetShaderResources(1, 1, &srv);
        const auto held = [](IUnknown* p) { p->AddRef(); return p->Release(); };
        const ULONG before[3] = {held(dsv), held(rtv), held(srv)};
        bool read = true;
        for (int f = 0; f < 3; ++f)
            for (int e = 0; e < 2; ++e)
                read = palmgaprun::Read(ctx, e, looks, c[e], bound) && read;
        ID3D11RenderTargetView* r = nullptr;
        ID3D11DepthStencilView* ds = nullptr;
        ID3D11ShaderResourceView* sr[3] = {};
        ID3D11ComputeShader* cs = nullptr;
        ID3D11UnorderedAccessView* ua = nullptr;
        ctx->OMGetRenderTargets(1, &r, &ds), ctx->CSGetShaderResources(0, 3, sr), ctx->CSGetShader(&cs, nullptr, nullptr), ctx->CSGetUnorderedAccessViews(0, 1, &ua);
        const bool same = r == rtv && ds == dsv && !sr[0] && sr[1] == srv && !sr[2] && !cs && !ua;
        for (IUnknown* p : {static_cast<IUnknown*>(r), static_cast<IUnknown*>(ds), static_cast<IUnknown*>(sr[1])})
            if (p)
                p->Release();
        const bool refs = held(dsv) == before[0] && held(rtv) == before[1] && held(srv) == before[2];
        Check("D4", read && same && refs, "read with the depth picture still bound to be drawn into; targets, shader, views as they were, nothing kept hold of");
        ctx->ClearState();
        for (IUnknown* p : {static_cast<IUnknown*>(srv), static_cast<IUnknown*>(some), static_cast<IUnknown*>(rtv), static_cast<IUnknown*>(colour), static_cast<IUnknown*>(dsv), static_cast<IUnknown*>(bound)})
            p->Release();
    }
    LARGE_INTEGER from, to, every;
    QueryPerformanceFrequency(&every);
    palmgap::Read r[palmgap::kPoints];
    for (int k = 0; k < palmgap::kPoints; ++k) {
        float a, b;
        palmgap::PlaceOf(k, a, b);
        double p[3];
        for (int i = 0; i < 3; ++i)
            p[i] = looks[0].p[i] + static_cast<double>(looks[0].along[i] * a + looks[0].across[i] * b);
        r[k].have = palmgap::Pixel(c[0], p, kW, kH, r[k].pixel);
        Pixel(c[0], s, r[k].pixel[0], r[k].pixel[1], r[k].depth);
    }
    palmgap::Seen seen;
    int sure = 0;
    QueryPerformanceCounter(&from);
    for (int n = 0; n < 2000; ++n)
        sure += palmgap::Judge(c[0], looks[0], r, kW, kH, seen);
    QueryPerformanceCounter(&to);
    const double us = static_cast<double>(to.QuadPart - from.QuadPart) * 1e6 / static_cast<double>(every.QuadPart) / 2000;
    Check("D5", us < 40.0, F("what an eye's places say is worked out in %.1f us", us + 0.0 * sure));
    palmgaprun::Release();
    ctx->Release();
    Check("D6", device->Release() == 0, "all of it let go of");
}

}  // namespace

int main() {
    Places();
    Steps();
    Words();
    Wiring();
    Card();
    std::printf("palmgaptest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
