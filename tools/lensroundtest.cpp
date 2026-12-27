// The dirt and the drops on the glass round: src/lensroundrun.cpp itself (taken in whole) on a software graphics card (WARP), with shaders that look the pattern up as the game's do and a pattern
// whose every texel says where it is.
//   a  the dirt's pattern in an eye's square picture (1600, 2000, 2400 wide): as many degrees of the view to it, across and up, as in the flat game's 1920 x 1080; the game's own way beside it
//   b  the drops the same, the constants' screenSize the whole window's as the game gives it, drawn by an eye's viewport on the window
//   c  past the pattern's end it goes back: no seam anywhere in the picture
//   d  the game's constants, its buffer and its samplers as they were after each draw
//   e  left alone, picture bit for bit: another shader, another count, the word off, the scope's picture, the flat game's own picture, no constants read yet
//   f  the flares' half-size picture (its constants the whole one's); a picture whose angle isn't known: the drops round, the dirt left, said once
//   g  the shaders' list: rising, none twice, the named ones in it; the word with a file and without one; the sources
//   h  pictures each made for its own lens (lensfit.h), straight ahead in neither's middle: the dirt's pattern and the drops in one direction for both eyes, as wide as before, the dirt's middle
//      straight ahead; the shaders changed for it (dirtpatch.h): cut short or with a word changed no fall, and the game's own, where they're at hand
// Usage: lensroundtest [a folder of the game's own shaders, <checksum>.dxbc] (g from the project's folder). The exit code is the number of failed checks.
#include <windows.h>

#include "../src/lensroundrun.cpp"

#include <d3dcompiler.h>

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <string>
#include <vector>

namespace scopeview {
std::atomic<bool> g_drawing{false};
}
uint64_t g_sum = 0;
int g_named = 0;  // changed shaders said to be the game's own
namespace shaders {
uint64_t ChecksumOf(ID3D11PixelShader*) { return g_sum; }
void NoteAs(ID3D11PixelShader*, uint64_t) { ++g_named; }
}  // namespace shaders
int g_pictures = 0;
namespace overlay {
int EyePicturesSoFar() { return g_pictures; }
}  // namespace overlay
bool g_whole = true;
namespace lensfitrun {
bool WholeAhead() { return g_whole; }
}  // namespace lensfitrun
float g_out = 0.0f, g_down = 0.0f;
namespace views {
bool OffCentre(int eye, float& right, float& up) {
    right = eye ? g_out : -g_out, up = -g_down;
    return g_out != 0.0f || g_down != 0.0f;
}
}  // namespace views
ID3D11Buffer* g_latest = nullptr;
float g_bytes[lensround::kViewBytes / 4] = {};
bool g_read = true;
namespace skin {
const uint8_t* LatestViewConstants(ID3D11Resource*& resource) {
    resource = g_latest;
    return g_read ? reinterpret_cast<const uint8_t*>(g_bytes) : nullptr;
}
}  // namespace skin
std::vector<std::string> g_log;
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}

namespace {
using namespace lensround;

int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    ++g_counted, g_failed += !pass;
    char detail[1400];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    std::printf("%s %-3s %s: %s\n", pass ? "PASS" : "FAIL", id, what, detail);
}

constexpr uint64_t kDirt = 0xc201dc354194ebacull, kDrop = 0xe504e3666ebe19b8ull;
constexpr float kEyeScale = 0.755f, kFlatUp = 1.0f / kFlatHalf, kFlatAcross = kFlatUp / kFlatShape;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
ID3D11PixelShader *g_dirt = nullptr, *g_drops = nullptr;
ID3D11Buffer *g_view = nullptr, *g_other = nullptr;
ID3D11SamplerState *g_clamp = nullptr, *g_wrap = nullptr;
std::vector<uint8_t> g_dirtCode, g_dirtFromMiddle;  // the test's own as compiled; one that looks a second pattern up from its middle besides, as two of the game's do

bool MakeAll() {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_device, nullptr, &g_ctx)))
        return false;
    const char* code = "cbuffer viewConstants : register(b2) { float time; float4 screenSize; }\n"
                       "Texture2D pattern : register(t1); SamplerState s0 : register(s0); SamplerState s1 : register(s1);\n"
                       "struct V { float4 p : SV_Position; float3 uv : TEXCOORD0; };\n"
                       "V vs(uint n : SV_VertexID) { uint i = n % 6; float2 c = float2(i == 1 || i == 2 || i == 4 ? 1 : 0, i == 2 || i == 4 || i == 5 ? 1 : 0);\n"
                       " V o; o.p = float4(c.x * 2 - 1, 1 - c.y * 2, 0.5, 1); o.uv = float3(c, 1); return o; }\n"
                       "float4 dirt(V i) : SV_Target { return float4(pattern.SampleLevel(s1, i.p.xy * screenSize.zw, 0).xy, time, 1); }\n"
                       "float4 drops(V i) : SV_Target { return float4(pattern.SampleLevel(s0, i.uv.xy * screenSize.xy * 0.000645, 0).xy, time, 1); }\n"
                       "float4 middle(V i) : SV_Target { float2 p = i.p.xy * screenSize.zw, q = i.p.xy * screenSize.zw - 0.5;\n"
                       " return float4(pattern.SampleLevel(s1, p, 0).xy, pattern.SampleLevel(s1, float2(dot(q, float2(0.6, 0.8)), dot(q, float2(-0.8, 0.6))) + 0.5, 0).x, 1); }\n";
    ID3DBlob *v = nullptr, *a = nullptr, *b = nullptr, *m = nullptr;
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &v, nullptr);
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "dirt", "ps_5_0", 0, 0, &a, nullptr);
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "drops", "ps_5_0", 0, 0, &b, nullptr);
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "middle", "ps_4_1", 0, 0, &m, nullptr);
    if (!v || !a || !b || !m)
        return false;
    g_dirtCode.assign(static_cast<const uint8_t*>(a->GetBufferPointer()), static_cast<const uint8_t*>(a->GetBufferPointer()) + a->GetBufferSize());
    g_dirtFromMiddle.assign(static_cast<const uint8_t*>(m->GetBufferPointer()), static_cast<const uint8_t*>(m->GetBufferPointer()) + m->GetBufferSize());
    ID3D11VertexShader* vs = nullptr;
    g_device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
    g_device->CreatePixelShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &g_dirt);
    g_device->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &g_drops);
    g_ctx->VSSetShader(vs, nullptr, 0);
    const D3D11_BUFFER_DESC d{kViewBytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    g_device->CreateBuffer(&d, nullptr, &g_view), g_device->CreateBuffer(&d, nullptr, &g_other);
    // (Bilinear between texels that say where they are: exact between the first and the last one's middles.)
    constexpr int kWide = 256, kHigh = 128;
    std::vector<float> texels(kWide * kHigh * 2);
    for (int y = 0; y < kHigh; ++y)
        for (int x = 0; x < kWide; ++x)
            texels[(y * kWide + x) * 2] = (x + 0.5f) / kWide, texels[(y * kWide + x) * 2 + 1] = (y + 0.5f) / kHigh;
    D3D11_TEXTURE2D_DESC t{kWide, kHigh, 1, 1, DXGI_FORMAT_R32G32_FLOAT, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
    const D3D11_SUBRESOURCE_DATA init{texels.data(), kWide * 8, 0};
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* read = nullptr;
    g_device->CreateTexture2D(&t, &init, &texture);
    g_device->CreateShaderResourceView(texture, nullptr, &read);
    g_ctx->PSSetShaderResources(1, 1, &read);
    D3D11_SAMPLER_DESC s = CD3D11_SAMPLER_DESC(CD3D11_DEFAULT());
    g_device->CreateSamplerState(&s, &g_clamp);
    s.AddressU = s.AddressV = D3D11_TEXTURE_ADDRESS_WRAP;
    g_device->CreateSamplerState(&s, &g_wrap);
    D3D11_RASTERIZER_DESC r = CD3D11_RASTERIZER_DESC(CD3D11_DEFAULT());
    r.CullMode = D3D11_CULL_NONE;
    ID3D11RasterizerState* rs = nullptr;
    g_device->CreateRasterizerState(&r, &rs);
    g_ctx->RSSetState(rs);
    g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    return true;
}

struct Picture {
    int wide = 0, high = 0;
    std::vector<float> texels;  // four each
    float At(int x, int y, int k) const { return texels[(static_cast<size_t>(y) * wide + x) * 4 + k]; }
};
struct Ask {
    uint64_t sum = kDirt;
    unsigned count = 6;
    int wide = 0, high = 0;                // the target's
    D3D11_VIEWPORT port{};                 // none: all of it
    float screenWide = 0, screenHigh = 0;  // as the constants say
    float across = kEyeScale, up = kEyeScale;
    bool guarded = true;
    float bigger = 1.0f;       // laid so many times as big ...
    D3D11_VIEWPORT placed{};   // ... here
    bool told = false;         // ... before the draw's hook sees it (a held one drawn again), not after
};
bool g_back = true;  // every draw put the game's things back
bool g_plainMove = false;  // screenSize's first two numbers nothing (what the changed shaders move the pattern by), the rest as asked
Picture Draw(const Ask& a) {
    D3D11_TEXTURE2D_DESC d{static_cast<UINT>(a.wide), static_cast<UINT>(a.high), 1, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
    ID3D11Texture2D *target = nullptr, *read = nullptr;
    ID3D11RenderTargetView* view = nullptr;
    g_device->CreateTexture2D(&d, nullptr, &target);
    g_device->CreateRenderTargetView(target, nullptr, &view);
    g_ctx->OMSetRenderTargets(1, &view, nullptr);
    const D3D11_VIEWPORT port = a.port.Width > 0 ? a.port : D3D11_VIEWPORT{0, 0, static_cast<float>(a.wide), static_cast<float>(a.high), 0, 1};
    g_ctx->RSSetViewports(1, &port);
    std::memset(g_bytes, 0, sizeof(g_bytes));
    g_bytes[0] = 3.25f, g_bytes[4] = a.screenWide, g_bytes[5] = a.screenHigh, g_bytes[6] = 1.0f / a.screenWide, g_bytes[7] = 1.0f / a.screenHigh;
    if (g_plainMove)
        g_bytes[4] = g_bytes[5] = 0.0f;
    g_bytes[28] = a.across, g_bytes[33] = a.up;
    g_ctx->UpdateSubresource(g_view, 0, nullptr, g_bytes, 0, 0);
    g_ctx->PSSetConstantBuffers(2, 1, &g_view);
    ID3D11SamplerState* const samplers[2] = {g_wrap, g_clamp};
    g_ctx->PSSetSamplers(0, 2, samplers);
    g_ctx->PSSetShader(a.count == 24 ? g_drops : g_dirt, nullptr, 0);
    g_sum = a.sum;
    if (a.bigger != 1.0f && a.told) {
        const Bigger finer(a.bigger);
        g_ctx->RSSetViewports(1, &a.placed);
        const Guard round(g_ctx, a.count);
        g_ctx->Draw(a.count, 0);
    } else if (a.bigger != 1.0f) {
        const Guard round(g_ctx, a.count);
        const Bigger finer(a.bigger);
        g_ctx->RSSetViewports(1, &a.placed);
        g_ctx->Draw(a.count, 0);
    } else if (a.guarded) {
        const Guard round(g_ctx, a.count);
        g_ctx->Draw(a.count, 0);
    } else {
        g_ctx->Draw(a.count, 0);
    }
    ID3D11Buffer* cb = nullptr;
    ID3D11SamplerState* s[2] = {};
    g_ctx->PSGetConstantBuffers(2, 1, &cb), g_ctx->PSGetSamplers(0, 2, s);
    ID3D11PixelShader* bound = nullptr;
    g_ctx->PSGetShader(&bound, nullptr, nullptr);
    g_back &= cb == g_view && s[0] == g_wrap && s[1] == g_clamp && bound == (a.count == 24 ? g_drops : g_dirt) && !detail::t_again && detail::t_bigger == 1.0f;
    cb->Release(), s[0]->Release(), s[1]->Release(), bound->Release();
    d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    g_device->CreateTexture2D(&d, nullptr, &read);
    g_ctx->CopyResource(read, target);
    D3D11_MAPPED_SUBRESOURCE m{};
    g_ctx->Map(read, 0, D3D11_MAP_READ, 0, &m);
    Picture p{a.wide, a.high};
    p.texels.reserve(static_cast<size_t>(a.wide) * a.high * 4);
    for (int y = 0; y < a.high; ++y)
        p.texels.insert(p.texels.end(), reinterpret_cast<float*>(static_cast<uint8_t*>(m.pData) + y * m.RowPitch), reinterpret_cast<float*>(static_cast<uint8_t*>(m.pData) + y * m.RowPitch) + a.wide * 4);
    g_ctx->Unmap(read, 0);
    read->Release(), view->Release(), target->Release();
    return p;
}
// How much of the pattern goes by for a tangent of one, across and up, about the middle of a viewport; the few steps over a pattern's end not counted.
float Along(std::vector<float> steps) {
    std::vector<float> sorted = steps;
    std::nth_element(sorted.begin(), sorted.begin() + sorted.size() / 2, sorted.end());
    double sum = 0;
    int n = 0;
    for (float s : steps)
        if (std::fabs(s) < 3 * std::fabs(sorted[sorted.size() / 2]) && s * sorted[sorted.size() / 2] > 0)
            sum += s, ++n;
    return static_cast<float>(std::fabs(sum) / n);
}
void Rate(const Picture& p, float across, float up, float& u, float& v, int x0 = 0, int wide = 0) {
    if (!wide)
        wide = p.wide;
    std::vector<float> a, b;
    for (int i = wide * 2 / 5; i < wide * 3 / 5; ++i)
        a.push_back(p.At(x0 + i + 1, p.high / 2, 0) - p.At(x0 + i, p.high / 2, 0));
    for (int i = p.high * 2 / 5; i < p.high * 3 / 5; ++i)
        b.push_back(p.At(x0 + wide / 2, i + 1, 1) - p.At(x0 + wide / 2, i, 1));
    u = Along(a) * wide / 2 * across, v = Along(b) * p.high / 2 * up;
}

Ask FlatAsk(bool drops) {
    Ask a;
    a.wide = 1920, a.high = 1080, a.screenWide = 1920, a.screenHigh = 1080, a.across = kFlatAcross, a.up = kFlatUp;
    if (drops)
        a.sum = kDrop, a.count = 24;
    return a;
}
void Sizes() {
    for (int drops = 0; drops < 2; ++drops) {
        Ask f = FlatAsk(drops != 0);
        f.guarded = false;
        float fu, fv;
        Rate(Draw(f), f.across, f.up, fu, fv);
        float worst = 0, oldWide = 0, oldHigh = 0;
        bool time = true;
        for (int whole : {1600, 2000, 2400}) {
            const int size = drops ? whole / 2 : whole;  // (the window has two eyes' room: half of each, for a small process's memory)
            Ask e;
            e.wide = drops ? size * 2 : size, e.high = size;
            e.screenWide = static_cast<float>(e.wide), e.screenHigh = static_cast<float>(size);
            if (drops)
                e.sum = kDrop, e.count = 24, e.port = {static_cast<float>(size == 1000 ? size : 0), 0, static_cast<float>(size), static_cast<float>(size), 0, 1};
            const int x0 = static_cast<int>(e.port.TopLeftX);
            float u, v, ou, ov;
            const Picture p = Draw(e);
            Rate(p, e.across, e.up, u, v, x0, size);
            time &= p.At(x0 + 5, 5, 2) == 3.25f;
            e.guarded = false;
            Rate(Draw(e), e.across, e.up, ou, ov, x0, size);
            worst = std::max({worst, std::fabs(u / fu - 1), std::fabs(v / fv - 1)}), oldWide = fu / ou, oldHigh = fv / ov;
        }
        Report(drops ? "b1" : "a1", drops ? "the drops over an eye's half of the window, 800 to 1200 wide: as wide and as high as over the flat game's picture, their time the game's"
                                          : "the dirt's pattern over an eye's picture, 1600 to 2400 wide: as wide and as high as over the flat game's",
               worst < 0.01f && time && oldHigh / oldWide > (drops ? 1.95f : 1.7f), "%.4f off at the most; the game's own way %.2f times as wide and %.2f times as high: %.2f times as high as wide", worst, oldWide, oldHigh,
               oldHigh / oldWide);
    }
}
void Seam() {
    Ask e;
    e.wide = e.high = 1600, e.screenWide = e.screenHigh = 1600;
    const Picture p = Draw(e);
    float jump = 0, most = 0;
    for (int y = 0; y < p.high; y += 7)
        for (int x = 0; x + 1 < p.wide; ++x)
            jump = std::max(jump, std::fabs(p.At(x + 1, y, 0) - p.At(x, y, 0))), most = std::max(most, p.At(x, y, 0));
    for (int x = 0; x < p.wide; x += 7)
        for (int y = 0; y + 1 < p.high; ++y)
            jump = std::max(jump, std::fabs(p.At(x, y + 1, 1) - p.At(x, y, 1)));
    Report("c1", "past the pattern's end it goes back the way it came: no seam", jump < 0.004f && most > 0.99f, "%.4f of the pattern between two pixels at the most, %.3f reached", jump, most);
}
void Alone() {
    std::string wrong;
    const auto same = [&](const char* what, Ask a, auto&& before, auto&& after) {
        Ask plain = a;
        plain.guarded = false;
        const Picture want = Draw(plain);
        before();
        const Picture got = Draw(a);
        after();
        if (want.texels != got.texels)
            wrong += std::string(what) + " ";
    };
    const auto none = [] {};
    Ask e;
    e.wide = e.high = 1000, e.screenWide = e.screenHigh = 1000;
    Ask other = e, count = e, drop = e;
    other.sum = 0x5e46959b00000000ull, count.sum = kDrop, drop.sum = kDirt, drop.count = 24;
    same("shader", other, none, none), same("count", count, none, none), same("count24", drop, none, none);
    same("off", e, [] { g_on = false; }, [] { g_on = true; });
    same("scope", e, [] { scopeview::g_drawing = true; }, [] { scopeview::g_drawing = false; });
    same("flat", FlatAsk(false), none, none), same("flatdrops", FlatAsk(true), none, none);
    Ask quarter = FlatAsk(true);
    quarter.wide = 2560, quarter.high = 1440, quarter.screenWide = 2560, quarter.screenHigh = 1440;
    same("flat1440", quarter, none, none);
    same("unread", e, [] { g_read = false; }, [] { g_read = true; });
    Ask bad = e;
    bad.up = 1.5f;
    g_saidWhy[0] = false, g_log.clear();
    same("angle", bad, none, none), same("angle", bad, none, none);
    const bool once = g_log.size() == 1 && g_log[0].find("isn't this picture's") != std::string::npos;
    Report("e1", "left alone, picture bit for bit: another shader, another count, the word off, the scope's picture, the flat game's own (1080 and 1440 high), no constants read, an angle not the "
                 "picture's (said once)",
           wrong.empty() && once, "%s; %d lines", wrong.empty() ? "all" : ("changed: " + wrong).c_str(), static_cast<int>(g_log.size()));
}
void Others() {
    // The flares of the half-size picture: the pattern as big as with the constants of the whole one, its shape and angle put right.
    Ask f = FlatAsk(false);
    f.wide = 960, f.high = 540, f.guarded = false;
    float fu, fv, u, v;
    Rate(Draw(f), f.across, f.up, fu, fv);
    Ask e;
    e.wide = e.high = 1000, e.screenWide = e.screenHigh = 2000;
    Rate(Draw(e), e.across, e.up, u, v);
    Report("f1", "the flares' half-size picture, its constants the whole one's: as the flat game's half-size one", std::fabs(u / fu - 1) < 0.01f && std::fabs(v / fv - 1) < 0.01f, "%.3f and %.3f", u / fu, v / fv);
    Ask d;
    d.wide = 2000, d.high = 1000, d.port = {0, 0, 1000, 1000, 0, 1}, d.screenWide = 2000, d.screenHigh = 1000, d.sum = kDrop, d.count = 24, d.up = 1.6f;
    Rate(Draw(d), 1, 1, u, v, 0, 1000);
    Report("f2", "the drops with an angle that isn't this picture's: round at the least", std::fabs(u / v - 1) < 0.01f, "%.3f times as high as wide", u / v);
    g_latest = g_other;
    g_read = true;
    d.up = kEyeScale;
    Rate(Draw(d), d.across, d.up, u, v, 0, 1000);
    g_latest = g_view;
    Ask o = e;
    o.wide = o.high = 1000, o.screenWide = o.screenHigh = 1000;
    float ou, ov;
    Rate(Draw(o), o.across, o.up, ou, ov);
    g_latest = g_other;
    Rate(Draw(o), o.across, o.up, fu, fv);
    g_latest = g_view;
    Report("f4", "the dirt with a buffer of its own likewise: as with the one read", ou == fu && ov == fv, "%.4f and %.4f", ou / fu, ov / fv);
    Report("f3", "the drops with a buffer of their own, the last view's constants beside it: round all the same", std::fabs(u / v - 1) < 0.01f, "%.3f", u / v);
}
// ---- h ----
// How far apart the pattern is in the two eyes' pictures, direction by direction, a tangent of 0.7 about straight ahead; and what stands straight ahead.
float Apart(const Picture (&p)[2], int eye, int inward, int down, float& u, float& v, int step = 1) {
    float worst = 0;
    const int middle = eye / 2, x[2] = {middle + inward, (step == 2 ? eye : 0) + middle - inward}, y = middle + down;
    const int far0 = eye * 21 / 100;
    for (int dy = -far0; dy <= far0; dy += 7)
        for (int dx = -far0; dx <= far0; dx += 7)
            for (int c = 0; c < 2; ++c)
                worst = std::max(worst, std::fabs(p[0].At(x[0] + dx, y + dy, c) - p[1].At(x[1] + dx, y + dy, c)));
    u = 0.5f * (p[0].At(x[0] - 1, y, 0) + p[0].At(x[0], y, 0)), v = 0.5f * (p[0].At(x[0], y - 1, 1) + p[0].At(x[0], y, 1));
    return worst;
}
void OwnLens(const char* folder) {
    // Straight ahead 80 px inward of a picture 1000 px wide, and 100 px up.
    Ask f = FlatAsk(false);
    f.guarded = false;
    float fu, fv, u, v, mu, mv;
    Rate(Draw(f), f.across, f.up, fu, fv);
    Ask e;
    e.wide = e.high = 1000, e.screenWide = e.screenHigh = 1000, e.across = e.up = 0.658f;
    const auto both = [&](const Ask& ask, Picture (&p)[2]) {
        for (g_pictures = 0; g_pictures < 2; ++g_pictures)
            p[g_pictures] = Draw(ask);
        g_pictures = 0;
    };
    Picture p[2];
    g_out = 0.08f, g_down = 0.1f;
    both(e, p);
    const float was = Apart(p, 1000, 80, -100, mu, mv);
    NoteShader(g_drops, kDrop, g_dirtCode.data(), g_dirtCode.size());  // (not a dirt's: not kept)
    NoteShader(g_dirt, kDirt, g_dirtCode.data(), g_dirtCode.size());
    NoteShader(g_dirt, kDirt, g_dirtCode.data(), g_dirtCode.size());
    const size_t kept = lensround::g_dirt.size();
    g_out = g_down = 0.0f;
    Step();
    const bool waits = g_named == 0;  // (none made while the pictures are centred)
    g_out = 0.08f, g_down = 0.1f;
    Step(), Step();
    both(e, p);
    const float now = Apart(p, 1000, 80, -100, mu, mv);
    Rate(p[0], e.across, e.up, u, v);
    Report("h1", "the dirt's pattern: in one direction for both eyes, its middle straight ahead, as wide and as high as in the flat game", kept == 1 && waits && g_named == 1 && now < 0.0005f && was > 0.05f && std::fabs(mu - 0.5f) < 0.002f &&
               std::fabs(mv - 0.5f) < 0.002f && std::fabs(u / fu - 1) < 0.01f && std::fabs(v / fv - 1) < 0.01f,
           "%.5f of the pattern apart at the most (%.3f without it); straight ahead at %.4f %.4f; %.4f and %.4f of the flat game's size", now, was, mu, mv, u / fu, v / fv);
    // The flares of the half-size picture, the constants the whole one's: the pattern's first quarter, as in the flat game.
    Ask h = e;
    h.wide = h.high = 500;
    both(h, p);
    const float half = Apart(p, 500, 40, -50, mu, mv);
    Report("h2", "... in the half-size picture, whose constants are the whole one's", half < 0.0005f && std::fabs(mu - 0.25f) < 0.002f && std::fabs(mv - 0.25f) < 0.002f, "%.5f apart; straight ahead at %.4f %.4f", half, mu, mv);
    // The word off, and a centred picture: not the changed shader.
    g_whole = false;
    both(e, p);
    const float off = Apart(p, 1000, 80, -100, mu, mv);
    g_whole = true, g_out = g_down = 0.0f;
    const Picture centred = Draw(e);
    const float corner = centred.At(0, 0, 0);
    Report("h3", "the word off, or a centred picture: from the picture's corner, as before", std::fabs(off - was) < 1e-6f && corner < 0.003f, "%.3f apart; %.4f in the corner", off, corner);
    // The drops, laid about straight ahead and bigger (overlay.cpp): their size kept.
    Ask d;
    d.wide = 2000, d.high = 1000, d.screenWide = 2000, d.screenHigh = 1000, d.across = d.up = 0.658f, d.sum = kDrop, d.count = 24, d.port = {0, 0, 1000, 1000, 0, 1};
    Ask fd = FlatAsk(true);
    fd.guarded = false;
    Rate(Draw(fd), fd.across, fd.up, fu, fv);
    float drops[2] = {}, sizes[2][2] = {};
    for (int told = 0; told < 2; ++told) {
        d.bigger = 1.202f, d.told = told != 0;
        d.placed = {500 - 601.0f + 80, 500 - 601.0f - 100, 1202, 1202, 0, 1};
        p[0] = Draw(d);
        d.placed.TopLeftX = 1500 - 601.0f - 80;
        p[1] = Draw(d);
        drops[told] = Apart(p, 1000, 80, -100, mu, mv, 2);
        Rate(p[0], d.across, d.up, u, v, 0, 1000);
        sizes[told][0] = u / fu, sizes[told][1] = v / fv;
    }
    Report("h4", "the drops laid 1.202 times as big about straight ahead: in one direction for both eyes and as wide as in the flat game, told before the draw's hook or after",
           drops[0] < 0.0005f && drops[1] < 0.0005f && std::fabs(sizes[0][0] - 1) < 0.01f && std::fabs(sizes[0][1] - 1) < 0.01f && std::fabs(sizes[1][0] - 1) < 0.01f && std::fabs(sizes[1][1] - 1) < 0.01f,
           "%.5f and %.5f apart; %.4f %.4f, %.4f %.4f of its size", drops[0], drops[1], sizes[0][0], sizes[0][1], sizes[1][0], sizes[1][1]);
    // The change itself: what's added after stays added; cut short, or a word of it another: refused or made, no fall.
    std::vector<uint8_t> made;
    const bool two = dirtpatch::Make(g_dirtFromMiddle.data(), g_dirtFromMiddle.size(), made);
    ID3D11PixelShader* ps = nullptr;
    const bool taken = two && SUCCEEDED(g_device->CreatePixelShader(made.data(), made.size(), nullptr, &ps)) && ps;
    bool likewise = false;
    if (taken) {
        ID3D11PixelShader* const mine = g_dirt;
        g_device->CreatePixelShader(g_dirtFromMiddle.data(), g_dirtFromMiddle.size(), nullptr, &g_dirt);
        Ask plain = e;
        plain.guarded = false, plain.wide = plain.high = 400, plain.screenWide = plain.screenHigh = 400;
        const Picture before = Draw(plain);
        g_dirt = ps;
        g_plainMove = true;
        const Picture after = Draw(plain);
        g_plainMove = false;
        float differ = 0;
        for (size_t i = 0; i < before.texels.size(); ++i)
            differ = std::max(differ, std::fabs(before.texels[i] - after.texels[i]));
        likewise = differ < 1e-5f;
        g_dirt = mine;
    }
    int cut = 0, fell = 0;
    for (size_t n = 0; n < g_dirtCode.size(); n += 3)
        cut += dirtpatch::Make(g_dirtCode.data(), n, made);
    uint32_t seed = 7;
    for (int i = 0; i < 20000; ++i) {
        std::vector<uint8_t> other = i & 1 ? g_dirtCode : g_dirtFromMiddle;
        for (int k = 0; k <= i % 3; ++k) {
            seed = seed * 1664525u + 1013904223u;
            const size_t at = 28 + (seed >> 8) % ((other.size() - 28) / 4) * 4;
            seed = seed * 1664525u + 1013904223u;
            uint32_t word = seed;
            if (i & 2)
                std::memcpy(&word, other.data() + at, 4), word ^= 1u << (seed >> 27);
            std::memcpy(other.data() + at, &word, 4);
        }
        rimpatch::Checksum(other.data(), other.size(), other.data() + 4);
        fell += dirtpatch::Make(other.data(), other.size(), made) && made.size() <= other.size();
    }
    Report("h5", "the changed shader: with nothing to move by it draws what the game's does, one that adds something after too; cut short refused; a word of it another: no fall", taken && likewise && !cut && !fell,
           "%d %d, %d, %d", taken, likewise, cut, fell);
    if (!folder) {
        std::printf("SKIP h6: no folder of the game's own shaders said\n");
        return;
    }
    int whole = 0, here = 0;
    for (uint64_t sum : kDirtPs) {
        char path[MAX_PATH];
        std::snprintf(path, sizeof(path), "%s\\%016llx.dxbc", folder, static_cast<unsigned long long>(sum));
        std::ifstream file(path, std::ios::binary);
        const std::vector<char> code((std::istreambuf_iterator<char>(file)), {});
        if (code.empty())
            continue;
        ++here;
        ID3D11PixelShader* one = nullptr;
        if (dirtpatch::Make(reinterpret_cast<const uint8_t*>(code.data()), code.size(), made) && SUCCEEDED(g_device->CreatePixelShader(made.data(), made.size(), nullptr, &one)) && one)
            ++whole, one->Release();
        else
            std::printf("  not made: %016llx\n", static_cast<unsigned long long>(sum));
    }
    Report("h6", "the game's own, each changed and taken by Direct3D", here && whole == here, "%d of %d of the 80 at hand", whole, here);
}

std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void Words() {
    bool rising = std::size(kDirtPs) == 80;
    for (size_t i = 1; i < std::size(kDirtPs); ++i)
        rising &= kDirtPs[i - 1] < kDirtPs[i];
    for (uint64_t s : {0xc201dc354194ebacull, 0xe024f714a6d40807ull, 0x27b4d65b2147629full, 0xa4a0a347b98ee53cull, 0x7adfd55823c31c6cull})
        rising &= Of(s, 6) == Kind::kDirt && Of(s, 24) == Kind::kNone;
    // (Going Hunting's red lamps on the deck; Night Shift's street lamps: they take the flare's fading from elsewhere, not from the third of its coordinates as the others.)
    for (uint64_t s : {0x0d657539bcf0cba4ull, 0x7e0a0bb5fb989510ull, 0x1aa718ce3c53221aull, 0xfe9c81311557120cull, 0x7f5cf92e353bab68ull, 0xbe1dd4c58c78058bull, 0xae9cfe1cb590527full, 0xed86e41044a4af35ull})
        rising &= Of(s, 6) == Kind::kDirt && Of(s, 24) == Kind::kNone;
    // (3ac5: another of the game's own screen effects; it doesn't read the picture's size.)
    rising &= Of(0x14b9e2a6ee6e989bull, 6) == Kind::kNone && Of(0x3ac568ba454a34f8ull, 24) == Kind::kNone && Of(0x436acde64ea3a16full, 24) == Kind::kDrops && Of(kDrop, 6) == Kind::kNone;
    for (uint64_t s : {0xc5e1435d61066610ull, 0x8a5f76fe1c407a4aull, 0xcba40108e962b536ull, 0xed73290a86e52fb3ull})
        rising &= Of(s, 24) == Kind::kDrops && Of(s, 6) == Kind::kNone;
    char off[] = "tips 0\r\nlensround 0\r\n", none[] = "tips 0";
    ReadWord(off);
    const bool offRead = !g_on && !std::strstr(off, "lensround") && std::strstr(off, "tips 0");
    ReadWord(none);
    const bool without = g_on && kOnByDefault;
    g_on = false;
    ReadWord(nullptr);
    Report("g1", "the shaders' list; the word off, without a line, without a file", rising && offRead && without && g_on, "%d %d %d %d", rising, offRead, without, g_on.load());
    const std::string skin = Source("src/skin.cpp"), effects = Source("src/effects.cpp"), lists = Source("CMakeLists.txt");
    if (skin.empty() || effects.empty()) {
        std::printf("SKIP g2: not in the project's folder\n");
        return;
    }
    const auto times = [](const std::string& s, const char* what) {
        int n = 0;
        for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1))
            ++n;
        return n;
    };
    const int guards = times(effects, "    const lensround::Guard round(c, count);"), words = times(skin, "lensround::ReadWord("), list = times(lists, "\n    src/lensroundrun.cpp\n");
    Report("g2", "the sources: both of the game's plain draws, the word's two places, the DLL's list", guards == 2 && words == 2 && list == 1, "%d %d %d", guards, words, list);
    const int notes = times(Source("src/shaders.cpp"), "\n    lensround::NoteShader(ps, c, code, size);"), steps = times(Source("src/xr_runtime.cpp"), "\n    lensround::Step();"),
              laid = times(Source("src/overlay.cpp"), "const lensround::Bigger finer(");
    Report("g3", "... every shader the game makes shown, the step once a frame, the overlay's three ways of laying a thing bigger", notes == 1 && steps == 1 && laid == 3, "%d %d %d", notes, steps, laid);
}

}  // namespace

int main(int argc, char** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    if (!MakeAll()) {
        std::printf("SKIP: no software graphics card\n");
        return 0;
    }
    g_latest = g_view;
    Sizes();
    for (const std::string& l : g_log)
        std::printf("  log: %s\n", l.c_str());
    Seam();
    Alone();
    Others();
    OwnLens(argc > 1 ? argv[1] : nullptr);
    Report("d1", "after every draw the game's constants and samplers bound as they were", g_back, "%s", g_back ? "all" : "NOT");
    Words();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
