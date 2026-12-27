// Things lying in the world as they're drawn (src/looserules.h, src/looselook.cpp, src/gunhost.cpp, src/lightblock.h), without the game.
//   s1  weapon.txt's words: on with no line, each read, their lines and no other's taken
//   s2  the depth sums: the game's own projection against DepthOf, the nearer always the smaller in 24 bits, what's told apart at each distance
//   s3  the stencil's rule: marked 32 no surface of the world covers a thing, marked 2 the nearer one does; what else a draw's number is kept for
//   s4  whose each thing is: its number, who draws it now, kept a while after the last is gone
//   s5  a frame as the game draws it on a software graphics card (WARP: the first person's depth and colour first, marked 32, then the world's surfaces,
//       2 GREATER_EQUAL, all by the game's projection, 24-bit depth): a magazine lying 0.5 to 60 m off behind a wall seen whole through it by the old way,
//       none of it by the new; in front of the wall seen whole; half behind it, that half hidden; both eyes; the gun in the hand, nearer and further than
//       the wall, the same pixels either way
//   s6  each its own gun's look: the MP7's and the AK's magazines lying, whichever is in the hand, or neither: the same pixels as its own gun's draw of it;
//       by the old way the one turns into the other
//   s7  the frame the guns change: drawn in every frame of it, in both eyes
//   s8  its light: this frame's, of the draw it's drawn after
//   s9  let go of: nothing of the device's held after another level
//   s10 the room kept for them: ten kinds and the guns' six side by side; the card's memory held under its limit, past it left out, never wrong
//   s11 the walls: a magazine thrown at one from 2 to 11 m/s, the game's ray answering three frames late: it stays on the thrower's side; the ground alone
//       (loosewalls 0): behind it, as before; one flying past a wall's end isn't stopped; the same at 30 to 45 a second and close to it, where it's through
//       by the time it's told; a gun is never asked for; a wall counts for the thing that met it alone
//   s12 weapon.txt "loosetest": the place it's laid at, what's said of its depth and the wall's
// Prints PASS or FAIL per check; the exit code is the failures. WARP not there: s5 to s10 skipped (said).
#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/ground.h"
#include "../src/lightblock.h"
#include "../src/loose.h"
#include "../src/looselook.h"
#include "../src/looserules.h"

namespace {
int g_failures = 0, g_checks = 0;
template <typename... Args>
void Check(bool ok, const char* format, Args... args) {
    char what[800];
    std::snprintf(what, sizeof(what), format, args...);
    ++g_checks;
    g_failures += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}
std::vector<std::string> g_log;
int Said(const char* part) {
    int n = 0;
    for (const std::string& line : g_log)
        n += line.find(part) != std::string::npos;
    return n;
}

// The game's ray against one wall (the plane z = g_wallZ, x within g_wallHalf of g_wallX), answered g_late frames after it's asked.
float g_wallZ = 3.0f, g_wallX = 0.0f, g_wallHalf = 50.0f;
int g_late = 3, g_frameNow = 0;
struct Asked {
    uint32_t serial = 0;
    int at = 0;
    ground::SweepHit hit;
};
std::vector<Asked> g_asked;
int g_sweeps = 0;
int g_layId = 0;
}  // namespace

// ---------------------------------------------------------------- what looselook.cpp calls of the rest of the mod
namespace logx {
void Write(const char* format, ...) {
    char text[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    g_log.push_back(text);
}
}  // namespace logx
namespace ground {
uint32_t Sweep(const float* from, const float* to, uint32_t) {
    Asked a;
    a.serial = static_cast<uint32_t>(++g_sweeps);
    a.at = g_frameNow;
    const float dz = to[2] - from[2];
    const float t = std::fabs(dz) > 1e-6f ? (g_wallZ - from[2]) / dz : -1.0f;
    const float x = from[0] + (to[0] - from[0]) * t, y = from[1] + (to[1] - from[1]) * t;
    if (t >= 0.0f && t <= 1.0f && std::fabs(x - g_wallX) <= g_wallHalf && y >= 0.0f && y <= 50.0f) {
        a.hit.hit = true;
        a.hit.along = t;
        a.hit.point[0] = x, a.hit.point[1] = y, a.hit.point[2] = g_wallZ;
        a.hit.normal[2] = dz > 0.0f ? -1.0f : 1.0f;
    }
    g_asked.push_back(a);
    return a.serial;
}
int SweepBack(uint32_t serial, SweepHit& out) {
    for (const Asked& a : g_asked)
        if (a.serial == serial) {
            if (g_frameNow - a.at < g_late)
                return 0;
            out = a.hit;
            return 1;
        }
    return -1;
}
}  // namespace ground
namespace skin {
int LayTestMagazine(const float*) {
    return g_layId;
}
}  // namespace skin

namespace {
namespace rules = looserules;

// ---------------------------------------------------------------- s1 to s4, the rules alone
void Rules() {
    {
        const rules::Words none = rules::ReadWords(""), empty = rules::ReadWords(nullptr);
        Check(none.own && none.depth && none.walls && none.ref == 2 && !none.test && none.survey == 0 && none == empty,
              "s1 with no line: their own look, hidden by walls (2), running into walls; no test, no survey");
        const rules::Words w = rules::ReadWords("hands 1\nlooseown 0\r\n  loosedepth 0\nloosewalls 0\nloosetest 4 -1.5 1.2\nloosesurvey 30\nlooselie 40\n");
        Check(!w.own && !w.depth && !w.walls && w.test && w.at[0] == 4.0f && w.at[1] == -1.5f && w.at[2] == 1.2f && w.survey == 30,
              "s1 each word read: looseown 0, loosedepth 0, loosewalls 0, loosetest 4 -1.5 1.2, loosesurvey 30");
        const rules::Words again = rules::ReadWords("# looseown 0\n; loosedepth 0\n// loosewalls 0\nloosedepth 1 7\nloosetest 4 nan 1\nloosetest 400 0 1\nxlooseown 0\n");
        Check(again.own && again.depth && again.ref == 7 && again.walls && !again.test,
              "s1 notes, broken numbers and other words' lines leave them as they are; loosedepth 1 7: number 7");
        int taken = 0, others = 0;
        for (const char* line : {"looseown 0", "loosedepth 1 2", "loosewalls 0", "loosetest 1 2 3", "loosesurvey 5"})
            taken += looselook::Taken(line);
        for (const char* line : {"loose 0", "looselie 30", "loosepush 2", "hands 1\nlooseown 0", "", "looseowner 0"})
            others += looselook::Taken(line);
        Check(taken == 5 && others == 0, "s1 the reader passes over their five lines and no other's (loose, looselie, loosepush read as before): %d, %d", taken, others);
    }
    {
        // The game's own projection (docs/research/loose-look.md: z = 1.000003 w - 0.06), as the card divides and keeps it (24 bits).
        double worst = 0.0;
        uint32_t before = 0;
        int order = 0, close = 0;
        for (float w = 0.061f; w < 400.0f; w *= 1.003f) {
            const float z = 1.000003f * w - 0.06f;
            const float depth = z / w;
            worst = std::max(worst, std::fabs(depth - rules::DepthOf(w)));
            const uint32_t bits = static_cast<uint32_t>(std::floor(static_cast<double>(depth) * 16777215.0 + 0.5));
            order += bits < before;
            before = bits;
            // One further by three times what's told apart (the sums' own last place in it) comes out further.
            const float w2 = w + static_cast<float>(rules::Resolves(w)) * 3.0f + w * 4e-7f;
            const uint32_t bits2 = static_cast<uint32_t>(std::floor(static_cast<double>((1.000003f * w2 - 0.06f) / w2) * 16777215.0 + 0.5));
            close += bits2 <= bits;
        }
        Check(worst < 1e-6 && order == 0 && close == 0,
              "s2 the depth from 6 cm to 400 m: the sums within %.1e of the projection's, further always deeper in 24 bits (%d not; %d not told apart at three "
              "steps)", worst, order, close);
        Check(std::fabs(rules::MetresOf(rules::DepthOf(7.5)) - 7.5) < 1e-6 && rules::Resolves(2.0) < 0.00001 && rules::Resolves(20.0) < 0.0005 && rules::Resolves(100.0) < 0.011,
              "s2 told apart: %.4f mm at 2 m, %.2f mm at 20 m, %.1f mm at 100 m: a wall's a wall at any distance a magazine is seen from", rules::Resolves(2.0) * 1000.0,
              rules::Resolves(20.0) * 1000.0, rules::Resolves(100.0) * 1000.0);
    }
    {
        const float wall = static_cast<float>(rules::DepthOf(2.0)), mag = static_cast<float>(rules::DepthOf(4.0));
        Check(!rules::WorldCovers(2, wall, 32, mag) && rules::WorldCovers(2, wall, 2, mag) && !rules::WorldCovers(2, mag, 2, wall) && rules::WorldCovers(2, wall, 0, mag),
              "s3 a wall 2 m off, a magazine 4 m off behind it: marked 32 the wall isn't drawn over it (seen through); marked 2 it is; the nearer magazine stays "
              "before a further wall");
        rules::Stencil marks, tests, off;
        marks.on = true;
        tests.on = true, tests.func = 6;
        Check(rules::OnlyMarks(marks) && !rules::OnlyMarks(tests) && !rules::OnlyMarks(off) && rules::RefFor(true, 32, 2) == 2 && rules::RefFor(false, 2, 2) == 32 &&
                  rules::RefFor(true, 0, 2) == 0 && rules::RefFor(true, 5, 2) == 5,
              "s3 only a draw that marks is given the world's number, and back; any other number or state is left as the game has it");
    }
    {
        const uint32_t mp7 = rules::OwnKey(rules::kHeldMag, 23571, false, 3), mp7x = rules::OwnKey(rules::kHeldMag, 23571, true, 3),
                       mp7empty = rules::OwnKey(rules::kHeldMag, 23571, false, 1), ak = rules::OwnKey(rules::kHeldMag, 18645, false, 3),
                       m416 = rules::OwnKey(rules::kRifleMag, 0, false, 15), shell = rules::OwnKey(rules::kShell, 23571, false, 15);
        const uint32_t all[] = {mp7, mp7x, mp7empty, ak, m416, shell};
        bool apart = true;
        for (int i = 0; i < 6; ++i)
            for (int k = i + 1; k < 6; ++k)
                apart = apart && all[i] != all[k];
        Check(apart && hostrules::IsLoose(mp7) && !hostrules::IsLoose(23571) && !hostrules::IsLoose(0x80000000u | 7065u) && rules::GunOf(mp7x) == 23571 &&
                  rules::ExtendedOf(mp7x) && !rules::ExtendedOf(mp7) && rules::FamilyOf(shell) == rules::kShell,
              "s4 each gun's, its extended one's, an empty one's, a shell's: numbers apart, none a gun's nor the grenade's");
        Check(rules::SameGun(mp7, rules::kHeldMag, 23571, false) && rules::SameGun(mp7empty, rules::kHeldMag, 23571, false) &&
                  !rules::SameGun(mp7, rules::kHeldMag, 18645, false) && !rules::SameGun(mp7, rules::kHeldMag, 23571, true) && !rules::SameGun(mp7, rules::kShell, 23571, false),
              "s4 the MP7's magazine is drawn by the MP7 alone: not by the AK, nor by the MP7 with the extended one on");
        Check(rules::HostedNow(0, 5, true) && !rules::HostedNow(5, 5, true) && !rules::HostedNow(5, 5, false) && !rules::HostedNow(4, 5, false) && rules::HostedNow(4, 5, true) &&
                  rules::HostedNow(3, 5, false),
              "s4 left to its own gun's draw while that comes; the first frame it doesn't, the colour pass draws it itself");
        const uint32_t fall = rules::OwnKey(rules::kHeldMag, 23571, false, 0), rifleFall = rules::OwnKey(rules::kRifleMag, 0, false, 0);
        Check(rules::FallDrawnBy(true, fall, rules::kHeldMag, 23571, false) && !rules::FallDrawnBy(true, fall, rules::kHeldMag, 18645, false) &&
                  !rules::FallDrawnBy(true, fall, rules::kRifleMag, 0, false) && !rules::FallDrawnBy(true, fall, rules::kHeldMag, 23571, true) &&
                  rules::FallDrawnBy(true, rifleFall, rules::kRifleMag, 0, false) && !rules::FallDrawnBy(true, rifleFall, rules::kHeldMag, 23571, false) &&
                  rules::FallDrawnBy(false, fall, rules::kHeldMag, 18645, false) && rules::FallDrawnBy(true, 0, rules::kHeldMag, 18645, false),
              "s4 the old straight fall's magazine alike: its own gun's draws alone, never another's; looseown 0: whichever gun's, as before");
        rules::Owners o;
        uint32_t gone[rules::Owners::kMost];
        o.Start(1, mp7, 1000), o.Start(2, mp7, 1000), o.Start(3, ak, 1000);
        const bool first = !o.Start(1, ak, 1000) && o.KeyOf(1) == mp7;  // (its number stays, whatever's in the hand since)
        const int both[] = {1, 3}, one[] = {3};
        const int a = o.Prune(both, 2, 2000, gone), b = o.Prune(one, 1, 11000, gone), c = o.Prune(one, 1, 12500, gone);
        const uint32_t went = gone[0];
        Check(first && a == 0 && b == 0 && c == 1 && went == mp7 && !o.KeyOf(1) && o.KeyOf(3) == ak && o.ClearAll(gone) == 1 && gone[0] == ak && !o.KeyOf(3),
              "s4 a thing's number never changes; a gun's things all gone, it's let go of 10 s later; another level: all at once");
    }
}

// ---------------------------------------------------------------- the frame, on WARP
template <typename T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
constexpr char kShader[] = R"(
cbuffer View : register(b0) { float4 viewPad[11]; row_major float4x4 vp; float4 viewPad2[7]; };
cbuffer Bones : register(b1) { float4 bones[256]; };
struct VsIn { float3 pos : POSITION; float2 uv : TEXCOORD0; uint bone : BLENDINDICES0; };
struct VsOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
VsOut Vs(VsIn i) {
    VsOut o;
    float4 p = float4(i.pos, 1);
    float3 w = float3(dot(bones[i.bone * 3 + 0], p), dot(bones[i.bone * 3 + 1], p), dot(bones[i.bone * 3 + 2], p));
    o.pos = mul(vp, float4(w, 1));
    o.uv = i.uv;
    return o;
}
)";
constexpr char kPixels[] = R"(
uniform float4 lightProbeShR;
uniform float4 lightProbeShG;
uniform float4 lightProbeShB;
uniform float4 lightProbeShO;
Texture2D tex : register(t0);
SamplerState smp : register(s0);
struct VsOut { float4 pos : SV_Position; float2 uv : TEXCOORD0; };
struct PsOut { float4 a : SV_Target0; float4 b : SV_Target1; float4 c : SV_Target2; };
PsOut Lit(VsOut i) {
    PsOut o;
    o.a = tex.Sample(smp, i.uv);
    o.b = float4(lightProbeShR.x, lightProbeShG.x, lightProbeShB.x, lightProbeShO.x);
    o.c = float4(i.uv, 0.5, 1);
    return o;
}
PsOut Arms(VsOut i) {
    PsOut o;
    o.a = tex.Sample(smp, i.uv.yx) * 0.5;
    o.b = float4(lightProbeShR.x, lightProbeShG.x, lightProbeShB.x, lightProbeShO.x);
    o.c = float4(i.uv, 0.25, 1);
    return o;
}
PsOut Plain(VsOut i) {
    PsOut o;
    o.a = tex.Sample(smp, i.uv);
    o.b = float4(0, 0, 0, 1);
    o.c = float4(i.uv, 0.5, 1);
    return o;
}
)";
struct Vertex {
    float pos[3];
    float uv[2];
    uint32_t bone;
};
void Box(std::vector<Vertex>& v, std::vector<uint16_t>& ix, const float* c, const float* h, uint32_t bone) {
    const uint16_t first = static_cast<uint16_t>(v.size());
    for (int k = 0; k < 8; ++k)
        v.push_back({{c[0] + ((k & 1) ? h[0] : -h[0]), c[1] + ((k & 2) ? h[1] : -h[1]), c[2] + ((k & 4) ? h[2] : -h[2])}, {(k & 1) ? 1.0f : 0.0f, (k & 2) ? 1.0f : 0.0f}, bone});
    const uint16_t faces[36] = {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3};
    for (uint16_t f : faces)
        ix.push_back(static_cast<uint16_t>(first + f));
}
void STDMETHODCALLTYPE CallDraw(ID3D11DeviceContext* c, UINT n, UINT s, INT b) {
    c->DrawIndexed(n, s, b);
}
HRESULT STDMETHODCALLTYPE CallMap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub, D3D11_MAP t, UINT f, D3D11_MAPPED_SUBRESOURCE* m) {
    return c->Map(r, sub, t, f, m);
}
void STDMETHODCALLTYPE CallUnmap(ID3D11DeviceContext* c, ID3D11Resource* r, UINT sub) {
    c->Unmap(r, sub);
}
gunhost::Fns Fns() {
    gunhost::Fns f;
    f.draw = &CallDraw, f.map = &CallMap, f.unmap = &CallUnmap;
    f.stencilRef = looselook::StencilFor(false);
    f.light = &lightblock::Same;
    return f;
}

constexpr UINT kSize = 192;
constexpr UINT kBody = 36, kMag = 36;  // indices: a gun's body, then its magazine
struct Gun {
    uint32_t number = 0;
    ID3D11Buffer* vb = nullptr;
    ID3D11Buffer* ib = nullptr;
    ID3D11Texture2D* tex = nullptr;
    ID3D11ShaderResourceView* srv = nullptr;
    void Let() { Drop(vb), Drop(ib), Drop(srv), Drop(tex); }
};
using Image = std::vector<uint32_t>;
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader *ps = nullptr, *arms = nullptr, *plain = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer *view = nullptr, *palette = nullptr, *mod = nullptr, *light = nullptr;
    ID3D11Texture2D *rt[3] = {}, *depthTex = nullptr, *staging = nullptr;
    ID3D11RenderTargetView* rtv[3] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11Texture2D* lastTex = nullptr;  // (the world's depth copied, as the game does before its last pass of the first person's)
    ID3D11DepthStencilView* lastDsv = nullptr;
    ID3D11BlendState* noColour = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11DepthStencilState *marks = nullptr, *world = nullptr, *tests = nullptr;
    ID3D11RasterizerState* rs = nullptr;

    ID3D11Buffer* Buffer(UINT size, UINT bind, bool dynamic, const void* data) {
        D3D11_BUFFER_DESC d{size, dynamic ? D3D11_USAGE_DYNAMIC : D3D11_USAGE_DEFAULT, bind, dynamic ? D3D11_CPU_ACCESS_WRITE : 0u, 0, 0};
        D3D11_SUBRESOURCE_DATA init{data, 0, 0};
        ID3D11Buffer* b = nullptr;
        device->CreateBuffer(&d, data ? &init : nullptr, &b);
        return b;
    }
    void Write(ID3D11Buffer* b, const void* data, UINT size) {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            std::memcpy(m.pData, data, size);
            ctx->Unmap(b, 0);
        }
    }
    // A gun: its body on bone 0 (a box), its magazine on bone 1 (its own size), its own colours. padding: bytes more in its mesh's buffer.
    Gun Make(uint32_t number, const float* half, uint32_t colour, UINT padding = 0) {
        Gun g;
        g.number = number;
        std::vector<Vertex> v;
        std::vector<uint16_t> ix;
        const float c[3] = {}, body[3] = {0.03f, 0.02f, 0.03f};
        Box(v, ix, c, body, 0);
        Box(v, ix, c, half, 1);
        std::vector<uint8_t> bytes(v.size() * sizeof(Vertex) + padding, 0);
        std::memcpy(bytes.data(), v.data(), v.size() * sizeof(Vertex));
        g.vb = Buffer(static_cast<UINT>(bytes.size()), D3D11_BIND_VERTEX_BUFFER, false, bytes.data());
        g.ib = Buffer(static_cast<UINT>(ix.size() * 2), D3D11_BIND_INDEX_BUFFER, false, ix.data());
        uint32_t texels[16];
        for (uint32_t i = 0; i < 16; ++i)
            texels[i] = colour + i;  // (its red alone goes up: 16 shades)
        D3D11_TEXTURE2D_DESC t{4, 4, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        D3D11_SUBRESOURCE_DATA init{texels, 16, 0};
        device->CreateTexture2D(&t, &init, &g.tex);
        device->CreateShaderResourceView(g.tex, nullptr, &g.srv);
        return g;
    }
    bool Compile(const char* source, size_t size, const char* entry, const char* model, ID3DBlob** out) {
        ID3DBlob* err = nullptr;
        const HRESULT hr = D3DCompile(source, size, "seen", nullptr, nullptr, entry, model, 0, 0, out, &err);
        if (FAILED(hr))
            std::printf("shader %s: %s\n", entry, err ? static_cast<const char*>(err->GetBufferPointer()) : "?");
        Drop(err);
        return SUCCEEDED(hr);
    }
    bool Open() {
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        ID3DBlob* code = nullptr;
        if (!Compile(kShader, sizeof(kShader) - 1, "Vs", "vs_4_0", &code))
            return false;
        device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &vs);
        const D3D11_INPUT_ELEMENT_DESC in[] = {{"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                               {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                               {"BLENDINDICES", 0, DXGI_FORMAT_R32_UINT, 0, 20, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(in, 3, code->GetBufferPointer(), code->GetBufferSize(), &layout);
        Drop(code);
        // (The arms' and the guns' shaders read one block, the light where they stand; the world's plain one doesn't. Each noted as shaders.cpp does.)
        ID3D11PixelShader** const made[3] = {&ps, &arms, &plain};
        const char* const entry[3] = {"Lit", "Arms", "Plain"};
        for (int i = 0; i < 3; ++i) {
            if (!Compile(kPixels, sizeof(kPixels) - 1, entry[i], "ps_4_0", &code))
                return false;
            device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, made[i]);
            lightblock::NoteShader(*made[i], code->GetBufferPointer(), code->GetBufferSize());
            Drop(code);
        }
        view = Buffer(352, D3D11_BIND_CONSTANT_BUFFER, true, nullptr);
        palette = Buffer(4096, D3D11_BIND_CONSTANT_BUFFER, true, nullptr);
        mod = Buffer(4096, D3D11_BIND_CONSTANT_BUFFER, true, nullptr);
        light = Buffer(64, D3D11_BIND_CONSTANT_BUFFER, true, nullptr);
        for (int i = 0; i < 3; ++i) {
            D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
            device->CreateTexture2D(&t, nullptr, &rt[i]);
            device->CreateRenderTargetView(rt[i], nullptr, &rtv[i]);
        }
        D3D11_TEXTURE2D_DESC t{kSize, kSize, 1, 1, DXGI_FORMAT_D24_UNORM_S8_UINT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0};
        device->CreateTexture2D(&t, nullptr, &depthTex);
        device->CreateDepthStencilView(depthTex, nullptr, &dsv);
        device->CreateTexture2D(&t, nullptr, &lastTex);
        device->CreateDepthStencilView(lastTex, nullptr, &lastDsv);
        const D3D11_BLEND_DESC nothing{};  // (no target's written)
        device->CreateBlendState(&nothing, &noColour);
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM, t.Usage = D3D11_USAGE_STAGING, t.BindFlags = 0, t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&t, nullptr, &staging);
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        device->CreateSamplerState(&sd, &sampler);
        // The game's own states (the logs of 2026-11 and 12): the first person's 32 ALWAYS REPLACE, the world's 2 GREATER_EQUAL REPLACE, both LESS_EQUAL.
        D3D11_DEPTH_STENCIL_DESC d{};
        d.DepthEnable = TRUE;
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        d.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        d.StencilEnable = TRUE;
        d.StencilReadMask = d.StencilWriteMask = 0xFF;
        d.FrontFace = d.BackFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS};
        device->CreateDepthStencilState(&d, &marks);
        d.FrontFace.StencilFunc = d.BackFace.StencilFunc = D3D11_COMPARISON_GREATER_EQUAL;
        device->CreateDepthStencilState(&d, &world);
        d.FrontFace.StencilFunc = d.BackFace.StencilFunc = D3D11_COMPARISON_NOT_EQUAL;
        device->CreateDepthStencilState(&d, &tests);
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
        device->CreateRasterizerState(&r, &rs);
        return vs && ps && arms && plain && layout && view && palette && mod && light && rtv[2] && dsv && lastDsv && noColour && staging && sampler && marks && world && tests && rs;
    }
    void Close() {
        ctx->ClearState();
        Drop(vs), Drop(ps), Drop(arms), Drop(plain), Drop(layout), Drop(view), Drop(palette), Drop(mod), Drop(light);
        for (int i = 0; i < 3; ++i)
            Drop(rtv[i]), Drop(rt[i]);
        Drop(lastDsv), Drop(lastTex), Drop(noColour), Drop(dsv), Drop(depthTex), Drop(staging), Drop(sampler), Drop(marks), Drop(world), Drop(tests), Drop(rs);
        Drop(ctx), Drop(device);
    }
    void Read(Image (&out)[3]) {
        for (int i = 0; i < 3; ++i) {
            ctx->CopyResource(staging, rt[i]);
            out[i].assign(kSize * kSize, 0);
            D3D11_MAPPED_SUBRESOURCE m{};
            if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
                for (UINT y = 0; y < kSize; ++y)
                    std::memcpy(out[i].data() + y * kSize, static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
                ctx->Unmap(staging, 0);
            }
        }
    }
};

void Place(float x, float y, float z, float* bone) {
    const float turn = 0.4f, c = std::cos(turn), s = std::sin(turn);
    const float m[12] = {c, 0, s, x, 0, 1, 0, y, -s, 0, c, z};
    std::memcpy(bone, m, sizeof(m));
}

// The scene: the gun in the hand (kept to the picture's left half), the magazines lying (its right half; loose's results), a wall. The eye at (+-3.2 cm,
// 0, 0) looking along +z, zoomed.
struct Scene {
    const Gun* hand = nullptr;  // the gun the game draws (null: none, a knife: the arms alone)
    float handAt[3] = {0.0f, 0.0f, 0.4f};
    loose::Result r;
    float zoom = 1.0f;
    float wallAt = 0.0f;       // m ahead; 0: none
    float wallFrom = -100.0f;  // its left end (m): half behind it
    float light = 0.5f;        // this frame's
    float eyeUp = 0.0f;        // the eye's height (m)
    bool last = false;         // the game's last pass of the first person's too: its depth against the whole world's
};
struct Eyes {
    Image eye[2][3];
};

// The state of the first person's draws of a pass, and this eye's view.
void FirstPerson(Card& g, const Scene& s, int eye, bool colour, ID3D11PixelShader* ps) {
    uint8_t bytes[352] = {};
    const float x = eye ? 0.032f : -0.032f, f = s.zoom;
    const float vp[16] = {f, 0, 0, -f * x, 0, f, 0, -f * s.eyeUp, 0, 0, 1.000003f, -0.06f, 0, 0, 1, 0};
    std::memcpy(bytes + 176, vp, sizeof(vp));
    g.Write(g.view, bytes, sizeof(bytes));
    const float light[16] = {s.light, 0, 0, 0, s.light * 0.5f, 0, 0, 0, s.light * 0.25f, 0, 0, 0, 1, 0, 0, 0};
    g.Write(g.light, light, sizeof(light));
    g.ctx->IASetInputLayout(g.layout);
    g.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    g.ctx->VSSetShader(g.vs, nullptr, 0);
    ID3D11Buffer* cbs[2] = {g.view, g.palette};
    g.ctx->VSSetConstantBuffers(0, 2, cbs);
    g.ctx->PSSetConstantBuffers(0, 1, &g.light);
    g.ctx->PSSetSamplers(0, 1, &g.sampler);
    g.ctx->RSSetState(g.rs);
    const D3D11_VIEWPORT port{0, 0, static_cast<float>(kSize), static_cast<float>(kSize), 0, 1};
    g.ctx->RSSetViewports(1, &port);
    g.ctx->OMSetRenderTargets(colour ? 3 : 0, colour ? g.rtv : nullptr, g.dsv);
    g.ctx->PSSetShader(colour ? ps : nullptr, nullptr, 0);
    g.ctx->OMSetDepthStencilState(g.marks, 32);
}
void Mesh(Card& g, const Gun& gun) {
    const UINT stride = sizeof(Vertex), offset = 0;
    g.ctx->IASetVertexBuffers(0, 1, &gun.vb, &stride, &offset);
    g.ctx->IASetIndexBuffer(gun.ib, DXGI_FORMAT_R16_UINT, 0);
    g.ctx->PSSetShaderResources(0, 1, &gun.srv);
}
// One draw with a palette of the mod's in the game's one's place (skin.cpp's DrawWithPalette).
void WithPalette(Card& g, const float* bones) {
    uint8_t bytes[4096] = {};
    std::memcpy(bytes, bones, 2 * 48);
    g.Write(g.mod, bytes, sizeof(bytes));
    g.ctx->VSSetConstantBuffers(1, 1, &g.mod);
    if (gunhost::Noting())
        gunhost::Note(g.ctx, kBody + kMag, 0, 0, bytes, sizeof(bytes));
    g.ctx->DrawIndexed(kBody + kMag, 0, 0);
    g.ctx->VSSetConstantBuffers(1, 1, &g.palette);
}
// The gun's draw and what rides it, as skin.cpp's DrawHeldPart has it: itself, then each magazine lying it's to draw, by its own magazine's mesh.
void GunDraw(Card& g, const Scene& s, const Gun& gun, uint32_t frame) {
    Mesh(g, gun);
    const float x = s.handAt[0], y = s.handAt[1], z = s.handAt[2];
    const float bones[24] = {1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z, 1, 0, 0, x, 0, 1, 0, y - 0.05f, 0, 0, 1, z};
    uint8_t game[4096] = {};
    std::memcpy(game, bones, sizeof(bones));
    g.Write(g.palette, game, sizeof(game));
    WithPalette(g, bones);
    looselook::Live live(g.ctx, Fns(), rules::kHeldMag, gun.number, false, kBody + kMag, 0, 0, g.palette, frame);
    for (int i = 0; i < s.r.poses; ++i) {
        if (!live.Take(s.r.pose[i].id))
            continue;
        float copy[24] = {};
        std::memcpy(copy + 12, s.r.pose[i].bone, 48);
        WithPalette(g, copy);
        live.Drawn(s.r.pose[i].bone);
    }
}
hostrules::Once g_once;
void HostLoose(Card& g, int eye, uint32_t frame) {  // (skin.cpp's HostLoose: its once-a-pass key and its fns)
    hostrules::Pass pass;
    const uint32_t inPass = gunhost::PassNow(g.ctx, &pass);
    if (!looselook::Wanted(frame, true) || !inPass || !looselook::Wanted(frame, pass.colour))
        return;
    const gunhost::Fns fns = Fns();
    const hostrules::PassKey key{frame, gunhost::ViewNow(g.ctx, fns) ^ static_cast<uintptr_t>(eye + 2), inPass};
    if (!key.pass || !g_once.First(key))
        return;
    const float same[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, origin[3] = {};
    looselook::Host(g.ctx, fns, same, origin, eye, frame);
}
// A frame as the game draws it: each eye the first person's depth, its colour (the arms, then the gun), then the world's surfaces.
Eyes Draw(Card& g, const Scene& s, uint32_t frame, const Gun& wall) {
    Eyes out;
    static const int kOrigin[3] = {};
    looselook::Step(s.r, kOrigin, s.hand ? s.hand->number : 0);
    for (int eye = 0; eye < 2; ++eye) {
        const float none[4] = {};
        for (ID3D11RenderTargetView* v : g.rtv)
            g.ctx->ClearRenderTargetView(v, none);
        g.ctx->ClearDepthStencilView(g.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
        for (int colour = 0; colour < 2; ++colour) {
            FirstPerson(g, s, eye, colour != 0, g.arms);
            HostLoose(g, eye, frame);
            if (s.hand) {
                FirstPerson(g, s, eye, colour != 0, g.ps);
                GunDraw(g, s, *s.hand, frame);
                HostLoose(g, eye, frame);
            }
        }
        if (s.wallAt > 0.0f) {
            FirstPerson(g, s, eye, true, g.plain);
            Mesh(g, wall);
            uint8_t bones[4096] = {};
            // (The wall: its magazine's box, 20 cm, made a slab 200 m wide and 4 cm thick, its left end at wallFrom, its front at wallAt.)
            const float slab[12] = {1000, 0, 0, s.wallFrom + 100.0f, 0, 1000, 0, 0, 0, 0, 0.2f, s.wallAt + 0.02f};
            std::memcpy(bones + 48, slab, sizeof(slab));
            g.Write(g.palette, bones, sizeof(bones));
            g.ctx->OMSetDepthStencilState(g.world, 2);
            g.ctx->DrawIndexed(kMag, kBody, 0);
        }
        if (s.last) {
            g.ctx->OMSetRenderTargets(0, nullptr, nullptr);
            g.ctx->CopyResource(g.lastTex, g.depthTex);
            g.ctx->ClearDepthStencilView(g.lastDsv, D3D11_CLEAR_STENCIL, 1.0f, 0);
            for (int gun = 0; gun < (s.hand ? 2 : 1); ++gun) {
                FirstPerson(g, s, eye, false, nullptr);
                g.ctx->OMSetRenderTargets(1, g.rtv, g.lastDsv);
                g.ctx->OMSetBlendState(g.noColour, nullptr, 0xFFFFFFFFu);
                if (gun)
                    GunDraw(g, s, *s.hand, frame);
                HostLoose(g, eye, frame);
            }
            g.ctx->OMSetBlendState(nullptr, nullptr, 0xFFFFFFFFu);
        }
        g.Read(out.eye[eye]);
    }
    return out;
}
// Pixels of a gun's own colours (Make: 16 shades), between two columns.
int Of(const Image& a, uint32_t colour, int from = kSize / 2, int to = kSize) {
    int n = 0;
    for (UINT y = 0; y < kSize; ++y)
        for (int x = from; x < to; ++x)
            n += a[y * kSize + x] - colour < 16u;
    return n;
}
int Differ(const Eyes& a, const Eyes& b, int from, int to) {
    int n = 0;
    for (int e = 0; e < 2; ++e)
        for (int t = 0; t < 3; ++t)
            for (UINT y = 0; y < kSize; ++y)
                for (int x = from; x < to; ++x)
                    n += a.eye[e][t][y * kSize + x] != b.eye[e][t][y * kSize + x];
    return n;
}
void Lay(Scene& s, int i, int id, const Gun& gun, float x, float y, float z) {
    s.r.poses = std::max(s.r.poses, i + 1);
    s.r.pose[i].id = id, s.r.pose[i].kind = rules::kHeldMag, s.r.pose[i].resting = true;
    Place(x, y, z, s.r.pose[i].bone);
    const bool parts[4] = {true, true, false, false};
    looselook::Started(id, rules::kHeldMag, gun.number, false, parts);
}
constexpr uint32_t kRed = 0xFF1020C0u, kGreen = 0xFF20B020u, kGrey = 0xFF808080u;

void Pictures() {
    Card g;
    if (!g.Open()) {
        std::printf("SKIP s5 to s10: no software graphics card (WARP) here\n");
        return;
    }
    const float mp7Half[3] = {0.02f, 0.09f, 0.03f}, akHalf[3] = {0.035f, 0.05f, 0.06f}, wallHalf[3] = {0.1f, 0.1f, 0.1f};
    Gun mp7 = g.Make(23571, mp7Half, kRed), ak = g.Make(18645, akHalf, kGreen), wall = g.Make(1, wallHalf, kGrey);
    uint32_t frame = 100;
    int id = 1;
    constexpr int half = kSize / 2;
    // ---- s5: behind walls
    {
        int oldWhole = 0, newSeen = 0, newFront = 0, newFrontAll = 0, handApart = 0, handPixels = 0, pictures = 0, halfWrong = 0;
        for (float dist : {0.5f, 1.0f, 2.0f, 5.0f, 12.0f, 25.0f, 60.0f})
            for (float before : {0.08f, 0.5f}) {
                Scene s;
                s.hand = &mp7;
                s.zoom = 3.0f * dist;  // (the magazine about a quarter of the picture high at any distance)
                s.handAt[2] = 0.45f * dist;
                s.handAt[0] = -0.5f * s.handAt[2] / s.zoom;
                Lay(s, 0, id++, mp7, 0.5f * dist / s.zoom, 0.0f, dist);
                looselook::ReadWords("loosedepth 0\n");
                const Eyes open = Draw(g, s, ++frame, wall);
                s.wallAt = dist - 0.06f - before * std::min(dist, 1.0f) * 0.7f;
                const Eyes old = Draw(g, s, ++frame, wall);
                looselook::ReadWords("");
                const Eyes now = Draw(g, s, ++frame, wall);
                s.wallAt = dist + 0.2f;
                const Eyes front = Draw(g, s, ++frame, wall);
                for (int e = 0; e < 2; ++e) {
                    const int whole = Of(open.eye[e][0], kRed);
                    ++pictures;
                    oldWhole += whole > 100 && Of(old.eye[e][0], kRed) == whole;
                    newSeen += Of(now.eye[e][0], kRed);
                    newFront += Of(front.eye[e][0], kRed), newFrontAll += whole;
                    handPixels += Of(now.eye[e][0], kRed, 0, half);
                }
                handApart += Differ(old, now, 0, half);
            }
        Check(oldWhole == pictures,
              "s5 loosedepth 0, as before: a magazine 0.5 to 60 m off, a few cm to 40 cm behind a wall, seen whole through it in %d of %d pictures (each distance, both "
              "eyes)", oldWhole, pictures);
        Check(newSeen == 0, "s5 loosedepth 1: not one pixel of it through the wall (%d), from 0.5 to 60 m, both eyes", newSeen);
        Check(newFront == newFrontAll && newFrontAll > 0, "s5 ... and before a wall 20 cm behind it, seen whole (%d of %d pixels)", newFront, newFrontAll);
        Check(handApart == 0 && handPixels > 1000, "s5 the gun in the hand the same pixels either way in every one of those pictures (%d apart of %d of it)", handApart, handPixels);
        // Half behind a wall's end.
        {
            Scene s;
            s.hand = &mp7;
            s.zoom = 6.0f;
            s.handAt[0] = -0.08f, s.handAt[2] = 0.8f;
            Lay(s, 0, id++, mp7, 0.17f, 0.0f, 2.0f);
            const Eyes open = Draw(g, s, ++frame, wall);
            s.wallAt = 1.5f, s.wallFrom = 0.17f * 0.75f;
            const Eyes cut = Draw(g, s, ++frame, wall);
            for (int e = 0; e < 2; ++e) {
                const int whole = Of(open.eye[e][0], kRed), seen = Of(cut.eye[e][0], kRed);
                halfWrong += !(seen > whole / 10 && seen < whole * 9 / 10);
            }
        }
        Check(halfWrong == 0, "s5 part behind a wall's end: that part hidden, the rest seen, in both eyes");
        // The gun in the hand further than the wall (pushed into it): drawn over it still.
        Scene in;
        in.hand = &mp7;
        in.zoom = 1.0f;
        in.wallAt = 0.25f;
        const Eyes pushed = Draw(g, in, ++frame, wall);
        in.wallAt = 0.0f;
        const Eyes openHand = Draw(g, in, ++frame, wall);
        const int a = Of(pushed.eye[0][0], kRed, 0, kSize), b = Of(openHand.eye[0][0], kRed, 0, kSize);
        Check(a == b && a > 0, "s5 the gun in the hand pushed through a wall 25 cm off still drawn before it, whole (%d of %d pixels): as before", a, b);
    }
    // ---- s6: each its own gun's look
    auto scene = [&](const Gun* hand) {
        Scene s;
        s.hand = hand;
        s.zoom = 5.0f;
        s.handAt[0] = -0.08f, s.handAt[2] = 0.8f;  // (on the picture's left half, in both eyes)
        return s;
    };
    {
        looselook::LetGo();
        const int first = id;
        id += 2;
        auto with = [&](const Gun* hand) {
            Scene s = scene(hand);
            Lay(s, 0, first, mp7, 0.12f, 0.1f, 2.0f);
            Lay(s, 1, first + 1, ak, 0.25f, -0.15f, 2.2f);
            return s;
        };
        g_log.clear();
        Scene fell = scene(&mp7);  // (as it goes: the MP7's falls while it's drawn, then the AK's while that is)
        Lay(fell, 0, first, mp7, 0.12f, 0.1f, 2.0f);
        Draw(g, fell, ++frame, wall);
        Draw(g, with(&ak), ++frame, wall);
        const Eyes byMp7 = Draw(g, with(&mp7), ++frame, wall);
        const Eyes byMp7Again = Draw(g, with(&mp7), ++frame, wall);
        const Eyes byAk = Draw(g, with(&ak), ++frame, wall);
        const Eyes byAkAgain = Draw(g, with(&ak), ++frame, wall);
        const Eyes byNone = Draw(g, with(nullptr), ++frame, wall);
        const Eyes byNoneAgain = Draw(g, with(nullptr), ++frame, wall);
        const int red = Of(byMp7.eye[0][0], kRed), green = Of(byMp7.eye[0][0], kGreen);
        Check(red > 100 && green > 100, "s6 the MP7 in the hand, its magazine and an AK's lying: each its own colours (%d and %d pixels)", red, green);
        const int apart[] = {Differ(byMp7, byMp7Again, half, kSize), Differ(byMp7, byAk, half, kSize), Differ(byMp7, byAkAgain, half, kSize), Differ(byMp7, byNone, half, kSize),
                             Differ(byMp7, byNoneAgain, half, kSize)};
        Check(apart[0] == 0 && apart[1] == 0 && apart[2] == 0,
              "s6 the AK taken up instead: both magazines the same pixels as before, colour, light and all, in both eyes, from its first frame on (%d, %d, %d apart)", apart[0],
              apart[1], apart[2]);
        Check(apart[3] == 0 && apart[4] == 0, "s6 no gun at all (a knife, the gun put away): the same pixels still (%d, %d apart)", apart[3], apart[4]);
        std::string line;
        for (const std::string& l : g_log)
            if (l.find("23571") != std::string::npos)
                line = l;
        Check(Said("a magazine of gun 23571 on the ground") >= 1 && Said("a magazine of gun 23571 on the ground") <= 2 && Said("drawn by the mod from that gun's own draws as kept") == 2,
              "s6 said once for each: \"%s\"", line.c_str());
        looselook::ReadWords("looseown 0\n");
        const Eyes old = Draw(g, with(&ak), ++frame, wall);
        Check(Of(old.eye[0][0], kRed) == 0 && Of(old.eye[0][0], kGreen) > green,
              "s6 looseown 0, as before: the MP7's magazine turned into an AK's (%d pixels of the MP7's left, %d of the AK's)", Of(old.eye[0][0], kRed), Of(old.eye[0][0], kGreen));
        const Eyes oldNone = Draw(g, with(nullptr), ++frame, wall);
        Check(Of(oldNone.eye[0][0], kRed) + Of(oldNone.eye[0][0], kGreen) == 0, "s6 ... and gone altogether with no gun in the hand");
        looselook::ReadWords("");
        // Behind a wall with another gun, and with none: hidden too.
        Draw(g, with(&mp7), ++frame, wall), Draw(g, with(&ak), ++frame, wall);
        Scene hidden = with(&ak), hiddenNone = with(nullptr);
        hidden.wallAt = hiddenNone.wallAt = 1.5f;
        const Eyes behind = Draw(g, hidden, ++frame, wall);
        const Eyes behindNone = Draw(g, hiddenNone, ++frame, wall);
        int through = 0;
        for (int e = 0; e < 2; ++e)
            for (const Eyes* p : {&behind, &behindNone})
                through += Of(p->eye[e][0], kRed) + Of(p->eye[e][0], kGreen);
        Check(through == 0, "s6 drawn by the mod they're hidden by a wall as well (%d pixels through)", through);
        // ---- s7: every frame of a switch, back and forth.
        int wrong = 0;
        const Gun* order[] = {&mp7, &ak, nullptr, &mp7, nullptr, &ak, &mp7, &mp7, &ak};
        for (const Gun* hand : order)
            wrong += Differ(byMp7, Draw(g, with(hand), ++frame, wall), half, kSize) != 0;
        Check(wrong == 0, "s7 the gun changed nine frames running (the MP7, the AK, none): both magazines drawn right in every one, both eyes (%d not)", wrong);
        // ---- s8: the light now.
        Scene dark = with(nullptr), darkOwn = with(&mp7);
        dark.light = darkOwn.light = 0.125f;
        const Eyes shaded = Draw(g, dark, ++frame, wall);
        const Eyes shadedOwn = Draw(g, darkOwn, ++frame, wall);
        Check(Differ(shaded, shadedOwn, half, kSize) == 0 && Differ(shaded, byMp7, half, kSize) > 0,
              "s8 the light four times darker: they're drawn by it as the gun in the hand would have them (%d apart), not by the one they were kept with",
              Differ(shaded, shadedOwn, half, kSize));
        // ... and one kept as the game drew it, drawn at bones given (HostBones: the pilot's helmet on her walk): by the light of the draw it's drawn after, where their shaders read it alike.
        {
            constexpr uint32_t kThing = 0x57480000u;
            float bones[24] = {};
            Place(0.0f, 0.0f, 0.4f, bones), Place(0.0f, 0.0f, 0.4f, bones + 12);
            uint8_t block[4096] = {};
            std::memcpy(block, bones, sizeof(bones));
            Scene bright, dim;
            dim.light = 0.125f;
            const auto clear = [&] {
                const float none[4] = {};
                for (ID3D11RenderTargetView* v : g.rtv)
                    g.ctx->ClearRenderTargetView(v, none);
                g.ctx->ClearDepthStencilView(g.dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
            };
            const auto own = [&](const Scene& s) {  // the game's own draw of it in that light
                clear();
                FirstPerson(g, s, 0, true, g.ps);
                Mesh(g, mp7);
                g.Write(g.palette, block, sizeof(block));
                g.ctx->DrawIndexed(kBody + kMag, 0, 0);
            };
            Image lit[3], shade[3], got[3], other[3];
            gunhost::HostOut out, plain;
            own(dim);
            g.Read(shade);
            own(bright);
            g.Read(lit);
            gunhost::KeepAsDrawn(g.ctx, Fns(), kThing, kBody + kMag, 0, 0, g.palette, block, sizeof(block), 1000);
            const auto host = [&](ID3D11PixelShader* after, gunhost::HostOut& o, Image (&into)[3]) {
                clear();
                FirstPerson(g, dim, 0, true, after);
                Mesh(g, mp7);
                o = gunhost::HostBones(g.ctx, Fns(), kThing, bones, 2, false, 1010, -1, ++frame);
                g.Read(into);
            };
            host(g.arms, out, got), host(g.plain, plain, other);
            int dimmed = 0, wrongDim = 0, wrongKept = 0;
            for (size_t i = 0; i < shade[1].size(); ++i)
                dimmed += shade[1][i] != lit[1][i], wrongDim += got[1][i] != shade[1][i], wrongKept += other[1][i] != lit[1][i];
            Check(out.draws == 1 && out.ownLight && plain.draws == 1 && !plain.ownLight && dimmed > 100 && !wrongDim && !wrongKept,
                  "s8 ... drawn at bones given (HostBones) too: this light after a draw that reads it alike (%d of %d wrong), else the one it was kept in (%d wrong)", wrongDim, dimmed, wrongKept);
            gunhost::Forget(kThing);
        }
        // ---- a state of the game's that tests: left alone; the state put back.
        g.ctx->OMSetDepthStencilState(g.tests, 32);
        {
            const looselook::InWorld in(g.ctx, true);
            ID3D11DepthStencilState* st = nullptr;
            UINT ref = 0;
            g.ctx->OMGetDepthStencilState(&st, &ref);
            Check(st == g.tests && ref == 32, "s6 a draw that tests the stencil itself: left as the game has it");
            Drop(st);
        }
        g.ctx->OMSetDepthStencilState(g.marks, 32);
        auto refNow = [&] {
            ID3D11DepthStencilState* st = nullptr;
            UINT ref = 0;
            g.ctx->OMGetDepthStencilState(&st, &ref);
            const bool same = st == g.marks;
            Drop(st);
            return same ? ref : 999u;
        };
        UINT during = 0, inHand = 0, again = 0;
        {
            const looselook::InWorld in(g.ctx, true);
            during = refNow();
            {
                const looselook::InWorld hand(g.ctx, false);
                inHand = refNow();
            }
            again = refNow();
        }
        const UINT after = refNow();
        Check(during == 2 && inHand == 32 && again == 2 && after == 32, "s6 the state's number 2 for what lies, 32 for one in a hand among it, 2 again, 32 after (%u, %u, %u, %u)",
              during, inHand, again, after);
    }
    // ---- s9: let go of
    {
        auto refs = [](IUnknown* p) {
            p->AddRef();
            return p->Release();
        };
        looselook::LetGo();
        gunhost::Clear();
        g.ctx->ClearState();
        const ULONG vb = refs(mp7.vb), ib = refs(mp7.ib), tex = refs(mp7.srv), ps = refs(g.ps);
        Scene s = scene(&mp7);
        Lay(s, 0, id++, mp7, 0.12f, 0.1f, 2.0f);
        Draw(g, s, ++frame, wall), Draw(g, s, ++frame, wall);
        s.hand = nullptr;
        Draw(g, s, ++frame, wall);
        g.ctx->ClearState();
        const ULONG held = refs(mp7.vb) - vb;
        gunhost::KindInfo info;
        const uint32_t key = rules::OwnKey(rules::kHeldMag, mp7.number, false, 3);
        const bool there = gunhost::Info(key, info);
        looselook::LetGo();
        g.ctx->ClearState();
        Check(there && held > 0 && !gunhost::Info(key, info) && refs(mp7.vb) == vb && refs(mp7.ib) == ib && refs(mp7.srv) == tex && refs(g.ps) == ps,
              "s9 another level: every buffer, texture and shader of the game's let go of (its mesh held %lu times more before, %lu now)", held, refs(mp7.vb) - vb);
    }
    // ---- s10: the room
    {
        looselook::LetGo();
        auto colourOf = [](int i) { return 0xFF100010u + (static_cast<uint32_t>(i + 1) * 0x140000u) + (static_cast<uint32_t>(i) * 0x1500u); };
        auto lay = [&](Scene& s, int i, const Gun& gun) { Lay(s, i, id++, gun, 0.06f + 0.07f * static_cast<float>(i % 5), i < 5 ? 0.13f : -0.13f, 2.0f); };
        std::vector<Gun> guns;
        for (int i = 0; i < loose::kMost; ++i)
            guns.push_back(g.Make(20000 + i * 111, mp7Half, colourOf(i)));
        Scene s = scene(nullptr);
        for (int i = 0; i < loose::kMost; ++i)
            lay(s, i, guns[i]);
        const float pose[24] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 2};
        for (const Gun& gun : guns) {  // (each drawn a frame, and let go of itself: kept by its own number)
            s.hand = &gun;
            Draw(g, s, ++frame, wall);
            FirstPerson(g, s, 0, true, g.ps);
            Mesh(g, gun);
            gunhost::Begin();
            WithPalette(g, pose);
            gunhost::End(g.ctx, Fns(), gun.number, kBody + kMag, 0, 0, pose, g.palette, GetTickCount64());
        }
        s.hand = nullptr;
        const Eyes all = Draw(g, s, ++frame, wall);
        int drawn = 0, keptGuns = 0;
        for (int i = 0; i < loose::kMost; ++i) {
            drawn += Of(all.eye[0][0], colourOf(i)) > 20;
            keptGuns += gunhost::Ready(guns[i].number, GetTickCount64());
        }
        Check(drawn == loose::kMost && keptGuns == 6, "s10 ten guns' magazines lying, no gun in the hand: all ten drawn, each its own (%d); the last six guns let go of kept beside "
              "them (%d)", drawn, keptGuns);
        looselook::LetGo();
        gunhost::Clear();
        for (Gun& gun : guns)
            gun.Let();
        // Meshes of 7 MB each: six and their indices fit under 48 MB; the rest aren't kept, and not drawn as something else.
        guns.clear();
        for (int i = 0; i < 8; ++i)
            guns.push_back(g.Make(20000 + i * 111, mp7Half, colourOf(i), 7u << 20));
        Scene big = scene(nullptr);
        for (int i = 0; i < 8; ++i)
            lay(big, i, guns[i]);
        for (const Gun& gun : guns) {
            big.hand = &gun;
            Draw(g, big, ++frame, wall);
        }
        big.hand = nullptr;
        g_log.clear();
        const Eyes some = Draw(g, big, ++frame, wall);
        int shown = 0;
        for (int i = 0; i < 8; ++i)
            shown += Of(some.eye[0][0], colourOf(i)) > 20;
        looselook::AfterStep(loose::Result{}, loose::Frame{});
        const int refused = Said("on the ground couldn't be kept in the second");
        looselook::AfterStep(loose::Result{}, loose::Frame{});
        Check(refused == 1 && Said("on the ground couldn't be kept in the second") == 1, "s10 ... and why is said, once (%d)", refused);
        Check(shown == 6, "s10 eight of 7 MB each: six kept under the 48 MB, the two past it not drawn, never as another gun's (%d drawn)", shown);
        looselook::LetGo();
        gunhost::Clear();
        for (Gun& gun : guns)
            gun.Let();
    }
    mp7.Let(), ak.Let(), wall.Let();
    g.Close();
}

// ---------------------------------------------------------------- s11: walls
int Floor(void*, const float* at, loose::Plane* planes, int most) {
    planes[0] = loose::Plane{};
    planes[0].point[0] = at[0], planes[0].point[1] = 0.0f, planes[0].point[2] = at[2];
    planes[0].normal[0] = 0.0f, planes[0].normal[1] = 1.0f, planes[0].normal[2] = 0.0f;
    planes[0].surface = loose::kDirt, planes[0].firm = true;
    const float origin[3] = {};
    return looselook::WithWalls(at, origin, planes, 1, most);
}
loose::Frame FrameAt(float dt) {
    loose::Frame f;
    f.dt = dt;
    f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
    f.eye[1] = 1.6f;
    f.look[2] = 1.0f;
    f.floor = &Floor;
    return f;
}
// A magazine thrown from 1.2 m up toward +z: where along z it comes to lie, and the furthest its middle got.
struct Thrown {
    float end = 0.0f, furthest = -1e9f;
    bool rested = false;
};
Thrown Throw(float speed, float up, float across, float hz, int kind = rules::kHeldMag) {
    loose::Clear();
    g_asked.clear();
    const loose::Frame f = FrameAt(1.0f / hz);
    const loose::Spec* spec = loose::SpecFor("mp7");
    const float bone[12] = {1, 0, 0, 0, 0, 1, 0, 1.2f, 0, 0, 1, 0}, velocity[3] = {across, up, speed}, axis[3] = {1, 0, 0};
    const int id = loose::Flick(*spec, kind, bone, 0, velocity, axis, 6.0f, f);
    Thrown out;
    for (int i = 0; i < static_cast<int>(6.0f * hz) && id; ++i) {
        ++g_frameNow;
        const loose::Result& r = loose::Step(f);
        looselook::AfterStep(r, f);
        float middle[3], v[3], reach = 0.0f;
        if (loose::Middle(id, f, middle, v, reach)) {
            out.end = middle[2];
            out.furthest = std::max(out.furthest, middle[2]);
        }
        for (int k = 0; k < r.poses; ++k)
            out.rested |= r.pose[k].resting;
    }
    return out;
}
void WallChecks() {
    looselook::ReadWords("");
    int through = 0, unrested = 0, count = 0;
    float worst = -1e9f;
    for (float hz : {72.0f, 90.0f, 60.0f, 45.0f, 36.0f, 30.0f})
        for (float speed : {2.0f, 3.5f, 5.0f, 8.0f, 11.0f})
            for (float dist : {0.2f, 0.4f, 0.6f, 1.5f, 3.0f})
                for (float up : {0.0f, 1.5f}) {
                    g_wallZ = dist;
                    const Thrown t = Throw(speed, up, 0.4f, hz);
                    ++count;
                    if (t.end > dist || !t.rested)
                        std::printf("     %.0f a second, %.1f m/s, the wall %.1f m off, up %.1f: ends at %.2f, %s\n", hz, speed, dist, up, t.end, t.rested ? "at rest" : "not at rest");
                    through += t.end > dist;
                    unrested += !t.rested;
                    worst = std::max(worst, t.furthest - dist);
                }
    Check(through == 0 && unrested == 0,
          "s11 a magazine thrown at a wall 0.2 to 3 m off at 2 to 11 m/s, at 30 to 90 a second, the ray's answer 3 frames late: %d of %d behind it, %d not at rest (its "
          "middle %.1f cm past it at the worst, for a moment)", through, count, unrested, worst * 100.0f);
    looselook::ReadWords("loosewalls 0\n");
    g_wallZ = 1.5f;
    const Thrown before = Throw(5.0f, 0.0f, 0.4f, 72.0f);
    looselook::ReadWords("");
    Check(before.end > 1.5f, "s11 loosewalls 0, as before: the ground alone, it comes to lie %.2f m behind the wall", before.end - 1.5f);
    // A wall that ends 35 cm to the left of where it flies: not stopped by it.
    g_wallZ = 1.5f, g_wallX = -10.35f, g_wallHalf = 10.0f;
    const Thrown past = Throw(5.0f, 0.0f, 0.0f, 72.0f);
    g_wallX = 0.0f, g_wallHalf = 50.0f;
    Check(past.end > 1.6f, "s11 past a wall's end: it flies on (%.2f m past)", past.end - 1.5f);
    // A gun let go of (its barrel may be through the wall as the hand opens): never asked for, never thrown back: the ground alone, as before.
    int asked = g_sweeps;
    const Thrown gun = Throw(5.0f, 0.0f, 0.4f, 72.0f, rules::kGun);
    Check(g_sweeps == asked && gun.end > 1.5f, "s11 a gun let go of isn't asked for (%d rays), and flies on as before", g_sweeps - asked);
    const loose::Frame f = FrameAt(1.0f / 72.0f);
    // One falling close behind the wall another's just met: not the one's the wall counts for, so not pulled through it.
    {
        loose::Clear();
        g_asked.clear();
        g_wallZ = 1.5f;
        const loose::Spec* spec = loose::SpecFor("mp7");
        const float from[12] = {1, 0, 0, 0, 0, 1, 0, 1.2f, 0, 0, 1, 0}, above[12] = {1, 0, 0, 0, 0, 1, 0, 2.4f, 0, 0, 1, 1.62f};
        const float at[3] = {0, 0, 5}, still[3] = {}, axis[3] = {1, 0, 0};
        const int thrown = loose::Flick(*spec, rules::kHeldMag, from, 0, at, axis, 6.0f, f), falling = loose::Flick(*spec, rules::kHeldMag, above, 0, still, axis, 0.0f, f);
        float nearest = 1e9f, end = 0.0f, start = 0.0f;
        for (int i = 0; i < 300; ++i) {
            ++g_frameNow;
            looselook::AfterStep(loose::Step(f), f);
            float middle[3], v[3], reach = 0.0f;
            if (loose::Middle(falling, f, middle, v, reach))
                nearest = std::min(nearest, middle[2]), start = i ? start : middle[2];
            if (loose::Middle(thrown, f, middle, v, reach))
                end = middle[2];
        }
        Check(end < 1.5f && nearest > start - 0.06f, "s11 a wall counts for the one that met it alone: that one stays before it (%.2f), one falling behind it isn't touched (from %.2f, never nearer than %.2f)",
              end, start, nearest);
        loose::Clear();
    }
    // What it costs: none asked for with nothing in the air.
    asked = g_sweeps;
    for (int i = 0; i < 200; ++i) {
        ++g_frameNow;
        looselook::AfterStep(loose::Step(f), f);
    }
    Check(g_sweeps == asked, "s11 nothing in the air: no ray asked for (%d)", g_sweeps - asked);
    loose::Clear();
}

// ---------------------------------------------------------------- s12: the test word
void TestWord() {
    loose::Clear();
    const loose::Frame f = FrameAt(1.0f / 72.0f);
    const loose::Spec* spec = loose::SpecFor("mp7");
    float bone[12];
    const float eye[3] = {0, 1.6f, 0}, look[3] = {0, 0, 1}, at[3] = {4.0f, 0.5f, 1.4f};
    const bool placed = rules::TestPlace(eye, look, at, bone);
    Check(placed && std::fabs(bone[11] - 4.0f) < 1e-5f && std::fabs(std::fabs(bone[3]) - 0.5f) < 1e-5f && std::fabs(bone[7] - 0.2f) < 1e-5f,
          "s12 laid 4 m ahead, 0.5 m aside, 1.4 m under the eye: (%.2f %.2f %.2f)", bone[3], bone[7], bone[11]);
    const float ahead[3] = {0, 0, -1}, right[3] = {4.0f, 1.0f, 0.0f};
    float onRight[12] = {};
    const bool aside = rules::TestPlace(eye, ahead, right, onRight);
    Check(aside && std::fabs(onRight[3] - 1.0f) < 1e-5f && std::fabs(onRight[11] + 4.0f) < 1e-5f,
          "s12 looking along -z, a metre to the right is +x (%.2f %.2f)", onRight[3], onRight[11]);
    const float down[3] = {0, -1, 0};
    Check(!rules::TestPlace(eye, down, at, bone), "s12 looking straight down: no way ahead, not laid");
    const float from[12] = {1, 0, 0, 0, 0, 1, 0, 0.2f, 0, 0, 1, 4.0f};
    // Its line once a second, by what the draws themselves put in the picture: the frames drawn on the card (none here: not drawn at all).
    Card g;
    const bool card = g.Open();
    const float half[3] = {0.02f, 0.09f, 0.03f}, akHalf[3] = {0.035f, 0.05f, 0.06f}, wallHalf[3] = {0.1f, 0.1f, 0.1f};
    Gun mp7, ak, wall;
    if (card)
        mp7 = g.Make(23571, half, kRed), ak = g.Make(18645, akHalf, kGreen), wall = g.Make(1, wallHalf, kGrey);
    uint32_t frame = 90000;
    g_layId = loose::Place(*spec, rules::kHeldMag, from, 0, f);
    const bool parts[4] = {true, true, false, false};
    looselook::Started(g_layId, rules::kHeldMag, 23571, false, parts);
    g_late = 1;  // (three frames of the software card can take longer than the 400 ms the line waits for the ray)
    auto line = [&](const char* words, float wallAt, const Gun* hand, bool last) {
        g_wallZ = wallAt > 0.0f ? wallAt : 50.0f;
        g_log.clear();
        looselook::ReadWords(words);
        looselook::BeforeStep(f);
        looselook::BeforeStep(f);
        std::string said;
        for (int i = 0; i < 400; ++i) {  // (the line begun before this scene, then a whole one of it)
            ++g_frameNow;
            Sleep(10);
            const loose::Result& r = loose::Step(f);
            looselook::AfterStep(r, f);
            if (card) {
                Scene s;
                s.hand = hand, s.r = r, s.wallAt = wallAt, s.last = last, s.eyeUp = 1.6f, s.zoom = 1.5f;
                s.handAt[0] = -0.1f, s.handAt[1] = 1.5f, s.handAt[2] = 0.4f;
                Draw(g, s, ++frame, wall);
            }
            if (Said("ahead of the eye, its depth") >= 2)
                break;
        }
        for (const std::string& l : g_log)
            if (l.find("ahead of the eye, its depth") != std::string::npos)
                said = l;
        std::printf("     \"%s\"\n", said.c_str());
        return said;
    };
    auto has = [](const std::string& l, const char* part) { return l.find(part) != std::string::npos; };
    const std::string behind = line("loosetest 4 0 1.4\n", 2.0f, card ? &mp7 : nullptr, true);
    Check(Said("put down 4.00 m ahead") == 1, "s12 laid once");
    if (!card) {
        Check(has(behind, "stands 2.00 m ahead") && has(behind, "not drawn") && has(behind, "no draw of it in the frame"), "s12 nothing drawn: said so");
        std::printf("SKIP s12's pictures: no software graphics card (WARP) here\n");
    } else {
        Check(has(behind, "stands 2.00 m ahead") && has(behind, "hidden behind it") && has(behind, "number 2 in the stencil") && has(behind, " 0 pixels left"),
              "s12 behind a wall: the wall's depth, and that no pixel of it's left in the picture");
        const std::string old = line("loosedepth 0\nloosetest 4 0 1.4\n", 2.0f, &mp7, true);
        Check(has(old, "seen through it") && has(old, "number 32 in the stencil") && !has(old, " 0 pixels left"), "s12 loosedepth 0: the pixels it has over the wall counted, said seen through it");
        const std::string open = line("loosetest 4 0 1.4\n", 0.0f, &mp7, true);
        Check(has(open, "nothing of the world's stands before its middle: seen") && has(open, "number 2 in the stencil") && !has(open, " 0 pixels left"), "s12 no wall: seen");
        const std::string ground = line("loosetest 4 0 1.4\n", 3.5f, &mp7, true);
        g_wallZ = 50.0f;
        Check(has(ground, "hidden behind it"), "s12 the wall half a metre before it: hidden");
        const std::string hosted = line("loosetest 4 0 1.4\n", 0.0f, &ak, true), hostedBehind = line("loosetest 4 0 1.4\n", 2.0f, &ak, true);
        Check(has(hosted, "middle: seen") && !has(hosted, " 0 pixels left") && has(hostedBehind, "hidden behind it") && has(hostedBehind, "number 2 in the stencil"),
              "s12 another gun out, drawn by the mod: counted alike, before a wall and behind it");
        const std::string noLast = line("loosetest 4 0 1.4\n", 2.0f, &mp7, false);
        Check(has(noLast, "hidden behind it") && has(noLast, "no last pass to tell"), "s12 no last pass of the first person's: said by its number, and that it's not counted");
        looselook::LetGo();
        const std::string none = line("looseown 0\nloosetest 4 0 1.4\n", 0.0f, nullptr, true);
        Check(has(none, "middle: not drawn") && has(none, "no draw of it in the frame"), "s12 not drawn at all (looseown 0, no gun out): said so, never \"seen\"");
        looselook::ReadWords("");
        looselook::LetGo();
        gunhost::Clear();
        mp7.Let(), ak.Let(), wall.Let();
        g.Close();
    }
    looselook::ReadWords("");
    loose::Clear();
    g_late = 3;
}
}  // namespace

int main() {
    Rules();
    Pictures();
    WallChecks();
    TestWord();
    std::printf("%d checks, %d failed\n", g_checks, g_failures);
    return g_failures;
}
