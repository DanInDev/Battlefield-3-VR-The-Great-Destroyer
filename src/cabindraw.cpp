#include "cabindraw.h"

// The tank's cabin drawn (docs/research/tank-cabin.md, "The picture"): one eye after the other into a picture of its own with several samples a pixel, then
// into the game's. The light on the steel is worked out once, as everything is made (cabinlight.h); what changes while playing is its colour.

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <exception>
#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "cabinlight.h"
#include "cabinplaces.h"
#include "cabinshaders.h"

namespace {

using cabin::Q4;
using cabin::V3;
using cabinlight::operator+;
using cabinlight::operator-;
using cabinlight::operator*;
using cabinlight::Cross;
using cabinlight::Dot;
using cabinlight::Long;
using cabinlight::Unit;

// One of the card's objects, let go of by itself.
template <class T>
class Ptr {
public:
    Ptr() = default;
    ~Ptr() { Let(); }
    Ptr(const Ptr&) = delete;
    Ptr& operator=(const Ptr&) = delete;
    T* operator->() const { return p_; }
    T* get() const { return p_; }
    T* const* list() const { return &p_; }
    explicit operator bool() const { return p_ != nullptr; }
    T** out() {
        Let();
        return &p_;
    }
    void Let() {
        if (p_)
            p_->Release();
        p_ = nullptr;
    }

private:
    T* p_ = nullptr;
};

void (*g_log)(const char*) = nullptr;
void Say(const char* format, ...) {
    char line[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    if (g_log)
        g_log(line);
}
double Clock() {   // milliseconds
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return 1000.0 * static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}

// ---- Turns
V3 Turned(const Q4& q, const V3& v) {
    const V3 u{q.x, q.y, q.z}, t = Cross(u, v) * 2.0f;
    return v + t * q.w + Cross(u, t);
}
Q4 Back(const Q4& q) { return {-q.x, -q.y, -q.z, q.w}; }
Q4 Whole(const Q4& q) {   // a unit, whatever came in
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    return std::isfinite(l) && l > 1e-6f ? Q4{q.x / l, q.y / l, q.z / l, q.w / l} : Q4{};
}
// The rows of what turns a way by q, its three columns times `size`.
void Rows(const Q4& q, float (&row)[3][4], const V3& size = {1.0f, 1.0f, 1.0f}) {
    const V3 x = Turned(q, {1, 0, 0}) * size.x, y = Turned(q, {0, 1, 0}) * size.y, z = Turned(q, {0, 0, 1}) * size.z;
    const float r[3][4] = {{x.x, y.x, z.x, 0.0f}, {x.y, y.y, z.y, 0.0f}, {x.z, y.z, z.z, 0.0f}};
    std::memcpy(row, r, sizeof(r));
}
// A place's own axes and origin as the 3x4 rows a bone has.
void Matrix(const Q4& q, const V3& at, float (&m)[12]) {
    float row[3][4];
    Rows(q, row);
    row[0][3] = at.x, row[1][3] = at.y, row[2][3] = at.z;
    std::memcpy(m, row, sizeof(m));
}

uint16_t Half(float f) {
    uint32_t b;
    std::memcpy(&b, &f, 4);
    const uint32_t sign = b >> 16 & 0x8000u;
    const int e = static_cast<int>(b >> 23 & 0xFF) - 112;
    const uint32_t m = b & 0x7FFFFFu;
    if (e <= 0)
        return static_cast<uint16_t>(e < -10 ? sign : sign | ((m | 0x800000u) >> (14 - e)));
    return static_cast<uint16_t>(e >= 31 ? sign | 0x7BFFu : sign | static_cast<uint32_t>(e) << 10 | m >> 13);
}
float Unhalf(uint16_t h) {
    const int e = h >> 10 & 31, m = h & 1023;
    const float f = e ? std::ldexp(1.0f + static_cast<float>(m) / 1024.0f, e - 15) : std::ldexp(static_cast<float>(m), -24);
    return h & 0x8000 ? -f : f;
}
int16_t Snorm(float f) { return static_cast<int16_t>(std::lround(std::clamp(f, -1.0f, 1.0f) * 32767.0f)); }

// ---- What the shaders are told (cabinshaders.h, in its order)
struct EyeNow {
    float clipX[4], clipY[4], clipW[4], eyeAt[4], ray[4];
    float seen[3][4], own[3][4], left[3][4];
    float ownPlace[4], leftPlace[4], ownPart[4], leftPart[4], texels[4];
    float flat[3][4], blend[4];
};
struct LookNow {
    float upper[4], upperSize[4], lower[4], lowerSize[4], dome[4], domeLight[4];
    float monitorLight[4], skyLight[4], alarmLight[4], lowerLight[4], shot[4], fade[4], map[4], airLeast[4], airOver[4], room[4], lamps[4];
};
struct MaterialNow {
    float tint[4], shine[4], detail[4], glow[4], more[4], sort[4];
};
struct BonesNow {
    float m[cabinhands::kMostBones][12];
};
constexpr int kThings = 5, kRods = 24;   // the left arm, the right one, the toy, the two sticks
struct ThingsNow {
    float ball[kThings][4], rods[kThings][4], a[kRods][4], b[kRods][4];
};
constexpr int kMarks = 88;
struct MarksNow {
    float mark[kMarks][4];
};
struct WholeNow {
    float from[4], step[4], region[3][4];
};

// ---- The corners on the card
struct StillRest {   // the steel's, beside its place: its light comes with it
    int16_t normal[4], tangent[4];
    float uv[2], marks[2];
    uint16_t uv2[2], steady[4], one[4];
    int16_t way[4][4];
};
static_assert(sizeof(StillRest) == 84);

// What is drawn, and how.
enum Kind : int { kSteel = 0, kLamp, kLens, kBlock, kEyepiece, kUpperGlass, kLowerGlass, kNothing };
struct Run {               // a run of triangles with one material
    int material = 0;
    uint32_t first = 0, count = 0;
    V3 least{1e9f, 1e9f, 1e9f}, most{-1e9f, -1e9f, -1e9f};
    Kind kind = kSteel;
};
struct Moving {            // a mesh that moves: the file's own corners
    Ptr<ID3D11Buffer> corners, indices;
    std::vector<Run> runs;
    explicit operator bool() const { return corners && indices; }
};
struct Material {
    Ptr<ID3D11Buffer> look, lookAs[2];   // lookAs: as one of the two sticks', on which its own shadow isn't thrown
    int texture[7] = {-1, -1, -1, -1, -1, -1, -1};   // colour, normal, shine, (the mod's own marks), more, mask, paint: cabinshaders.h kSolid
    Kind kind = kSteel;
    bool inside = false;                 // the tank's own steel: drawn with its paint, dirt and painted light
    MaterialNow now{};
};

constexpr int kSmallSide = 512;          // the outside's small copy
constexpr int kHalves = 2;               // ... and two smaller ones after it, a quarter each time

struct Kit {                             // everything on the card
    Ptr<ID3D11Device> device;
    UINT samples = 1;
    // shaders
    Ptr<ID3D11VertexShader> vsStill, vsMoving, vsGlass, vsMark, vsWhole;
    Ptr<ID3D11PixelShader> psInside, psInsideShaded, psOther, psUpper, psLower, psBlock, psEyepiece, psLamp, psLens, psMark, psSmall, psHalf, psMean, psCopy;
    Ptr<ID3D11InputLayout> stillLayout, movingLayout, glassLayout;
    // fixed states
    Ptr<ID3D11RasterizerState> raster, rasterFlat;
    Ptr<ID3D11DepthStencilState> depth, depthRead, depthOff;
    Ptr<ID3D11BlendState> opaque, over, part;
    Ptr<ID3D11SamplerState> often, smooth, air;
    // what changes each frame
    Ptr<ID3D11Buffer> eye, look, bones, things, marks, whole;
    // the cabin
    Ptr<ID3D11Buffer> stillAt, stillRest, stillIndex;
    std::vector<Run> still;
    Moving stick[2], toy, arms;
    std::vector<std::unique_ptr<Material>> materials;
    std::vector<std::unique_ptr<Ptr<ID3D11ShaderResourceView>>> textures;
    Ptr<ID3D11ShaderResourceView> white, flatNormal, dark, fine, airMaps[6];
    // small pictures of outside
    Ptr<ID3D11RenderTargetView> smallTo[1 + kHalves], meansTo;
    Ptr<ID3D11ShaderResourceView> smalls[1 + kHalves], means;
    // one eye's picture, made for the largest eye seen
    int width = 0, height = 0, wait = 0;
    Ptr<ID3D11Texture2D> colour, resolved;
    Ptr<ID3D11RenderTargetView> colourTo;
    Ptr<ID3D11DepthStencilView> depthTo;
    Ptr<ID3D11ShaderResourceView> resolvedFrom;
    // measured from the mesh
    cabinplaces::Glass upper = cabinplaces::kUpper, lower = cabinplaces::kLower;
    V3 airLeast, airMost;
    struct Joint {                       // a rod of the arms: from one bone's place at rest to another's
        int a = -1, b = -1;
        V3 from, to;
        float thick = 0.0f;
    };
    std::vector<Joint> joints[2];
    int housing = -1;                    // the materials of the mod's own lamps: the steel round them, the dome's lens, the red one's
    double was = -1.0;                   // the last frame's clock
    bool meansFresh = true;
};

std::mutex g_mutex;
Kit* g_kit = nullptr;   // (a plain pointer: as the game ends, the card's own library may be gone before this one is unloaded)

// ---- The lamps (cabin space, metres), and how bright each is: 1 is the white of a picture on the monitor.
constexpr V3 kDome{0.05f, 2.286f, 0.70f};            // under the flat roof in the turret's middle, left of the player and a little behind him
constexpr float kDomeRound = 0.055f;
constexpr float kDomeColour[3] = {1.0f, 0.96f, 0.74f};
constexpr float kGiven = 0.20f, kRed = 2.6f;        // how much of the light on it the steel gives back, so that the monitors outshine it; the red of a hit, of the lamps' own light at that
constexpr float kDomeFace = 135.0f;
constexpr V3 kAlarmAt{0.80f, 2.297f, 0.155f};        // the red lamp, over the panel
constexpr float kAlarmRound = 0.016f, kAlarmFace = 400.0f;
constexpr float kUpperFace = 2.4f, kDayFace = 6.0f;  // the upper monitor's, a vision block's
constexpr float kLowerColour[3] = {0.06f, 0.25f, 0.12f};
constexpr float kRoom[3] = {0.34f, 0.35f, 0.30f};    // what glass mirrors of the lit steel all round, and the light the game's artists painted on it
constexpr float kFill[3] = {0.105f, 0.120f, 0.125f};    // light everywhere, so that no corner is a black hole

std::atomic<bool> g_givenUp{false};                  // cabindraw::GiveUp: the one making stops
bool GivenUp() { return g_givenUp.load(std::memory_order_relaxed); }
int g_priority = THREAD_PRIORITY_NORMAL;             // the making thread's own, for those that help it

// ---- Making

struct Shader {              // one to be compiled, and where it goes
    const char *part, *entry, *define, *also;
    Ptr<ID3D11VertexShader>* vs;
    Ptr<ID3D11PixelShader>* ps;
    const D3D11_INPUT_ELEMENT_DESC* element = nullptr;
    size_t elements = 0;
    Ptr<ID3D11InputLayout>* layout = nullptr;
};
bool Compile(const Shader& s, D3D_FEATURE_LEVEL level, ID3DBlob** code) {
    const std::string source = std::string(cabinshaders::kCommon) + s.part;
    const char* model = level >= D3D_FEATURE_LEVEL_11_0 ? "5_0" : level >= D3D_FEATURE_LEVEL_10_1 ? "4_1" : "4_0";
    const std::string profile = std::string(s.vs ? "vs_" : "ps_") + model;
    const D3D_SHADER_MACRO defines[] = {{s.define, s.define ? "1" : nullptr}, {s.also, s.also ? "1" : nullptr}, {nullptr, nullptr}};
    Ptr<ID3DBlob> errors;
    const HRESULT hr = D3DCompile(source.data(), source.size(), "cabin", s.define ? defines : nullptr, nullptr, s.entry, profile.c_str(), D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code, errors.out());
    if (FAILED(hr) || !*code) {
        Say("cabin's picture: shader %s %s: %.380s", s.entry, profile.c_str(), errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no message");
        return false;
    }
    return true;
}

int Threads() {
    const unsigned n = std::thread::hardware_concurrency();
    return n >= 8 ? 3 : n >= 4 ? 2 : 1;
}

bool MakeShaders(Kit& k) {
    ID3D11Device* d = k.device.get();
    constexpr D3D11_INPUT_CLASSIFICATION v = D3D11_INPUT_PER_VERTEX_DATA;
    static const D3D11_INPUT_ELEMENT_DESC still[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, v, 0},    {"NORMAL", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 0, v, 0},
        {"TANGENT", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 8, v, 0},  {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, v, 0},
        {"TEXCOORD", 1, DXGI_FORMAT_R16G16_FLOAT, 1, 32, v, 0},
        {"LIGHTA", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 1, 36, v, 0},  {"LIGHTB", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 1, 44, v, 0},
        {"WAYA", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 52, v, 0},    {"WAYB", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 60, v, 0},
        {"WAYC", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 68, v, 0},    {"WAYD", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 76, v, 0},
    };
    static const D3D11_INPUT_ELEMENT_DESC glass[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, v, 0},
        {"NORMAL", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 0, v, 0},
        {"TANGENT", 0, DXGI_FORMAT_R16G16B16A16_SNORM, 1, 8, v, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 1, 16, v, 0},
    };
    static const D3D11_INPUT_ELEMENT_DESC moving[] = {   // cabinfile::Vertex
        {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, v, 0},    {"NORMAL", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 12, v, 0},
        {"TANGENT", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 24, v, 0}, {"TEXCOORD", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 40, v, 0},
        {"BONE", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 48, v, 0},         {"WEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 52, v, 0},
        {"OPEN", 0, DXGI_FORMAT_R32_FLOAT, 0, 56, v, 0},             {"TEXCOORD", 1, DXGI_FORMAT_R16G16_FLOAT, 0, 60, v, 0},
    };
    using namespace cabinshaders;
    // (The longest first: they are handed out one by one.)
    const Shader all[] = {
        {kSolid, "Ps", "INSIDE", "THINGS", nullptr, &k.psInsideShaded},
        {kSolid, "Ps", "THINGS", nullptr, nullptr, &k.psOther},
        {kSolid, "Ps", "INSIDE", nullptr, nullptr, &k.psInside},
        {kGlass, "PsUpper", nullptr, nullptr, nullptr, &k.psUpper},
        {kMark, "Ps", nullptr, nullptr, nullptr, &k.psMark},
        {kGlass, "PsLower", nullptr, nullptr, nullptr, &k.psLower},
        {kGlass, "PsBlock", nullptr, nullptr, nullptr, &k.psBlock},
        {kSolid, "Vs", "MOVES", nullptr, &k.vsMoving, nullptr, moving, std::size(moving), &k.movingLayout},
        {kSolid, "Vs", "STILL", nullptr, &k.vsStill, nullptr, still, std::size(still), &k.stillLayout},
        {kGlass, "PsEyepiece", nullptr, nullptr, nullptr, &k.psEyepiece},
        {kGlass, "PsLens", nullptr, nullptr, nullptr, &k.psLens},
        {kGlass, "PsLamp", nullptr, nullptr, nullptr, &k.psLamp},
        {kGlass, "Vs", nullptr, nullptr, &k.vsGlass, nullptr, glass, std::size(glass), &k.glassLayout},
        {kMark, "Vs", nullptr, nullptr, &k.vsMark, nullptr},
        {kWhole, "Vs", nullptr, nullptr, &k.vsWhole, nullptr},
        {kWhole, "PsSmall", nullptr, nullptr, nullptr, &k.psSmall},
        {kWhole, "PsHalf", nullptr, nullptr, nullptr, &k.psHalf},
        {kWhole, "PsMean", nullptr, nullptr, nullptr, &k.psMean},
        {kWhole, "PsCopy", nullptr, nullptr, nullptr, &k.psCopy},
    };
    constexpr size_t kAll = std::size(all);
    ID3DBlob* code[kAll] = {};
    const D3D_FEATURE_LEVEL level = d->GetFeatureLevel();
    cabinlight::detail::Spread(kAll, Threads(), [&](size_t i) { Compile(all[i], level, &code[i]); }, 1);
    bool ok = true;
    for (size_t i = 0; i < kAll; ++i) {
        const Shader& s = all[i];
        ok = ok && code[i];
        if (ok) {
            const void* data = code[i]->GetBufferPointer();
            const SIZE_T size = code[i]->GetBufferSize();
            ok = SUCCEEDED(s.vs ? d->CreateVertexShader(data, size, nullptr, s.vs->out()) : d->CreatePixelShader(data, size, nullptr, s.ps->out())) &&
                 (!s.layout || SUCCEEDED(d->CreateInputLayout(s.element, static_cast<UINT>(s.elements), data, size, s.layout->out())));
        }
        if (code[i])
            code[i]->Release();
    }
    return ok;
}

bool MakeStates(Kit& k) {
    ID3D11Device* d = k.device.get();
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_BACK, r.FrontCounterClockwise = TRUE, r.DepthClipEnable = TRUE, r.MultisampleEnable = TRUE;
    bool ok = SUCCEEDED(d->CreateRasterizerState(&r, k.raster.out()));
    r.CullMode = D3D11_CULL_NONE;
    ok = ok && SUCCEEDED(d->CreateRasterizerState(&r, k.rasterFlat.out()));
    // Depth is near / away: the nearer the greater, and as fine far off as near.
    D3D11_DEPTH_STENCIL_DESC z{};
    z.DepthEnable = TRUE, z.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL, z.DepthFunc = D3D11_COMPARISON_GREATER_EQUAL;
    ok = ok && SUCCEEDED(d->CreateDepthStencilState(&z, k.depth.out()));
    z.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    ok = ok && SUCCEEDED(d->CreateDepthStencilState(&z, k.depthRead.out()));
    z.DepthEnable = FALSE;
    ok = ok && SUCCEEDED(d->CreateDepthStencilState(&z, k.depthOff.out()));
    D3D11_BLEND_DESC b{};
    b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ok = ok && SUCCEEDED(d->CreateBlendState(&b, k.opaque.out()));
    b.RenderTarget[0].BlendEnable = TRUE;
    b.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA, b.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA, b.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
    b.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO, b.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE, b.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    ok = ok && SUCCEEDED(d->CreateBlendState(&b, k.over.out()));
    b.RenderTarget[0].SrcBlend = D3D11_BLEND_BLEND_FACTOR, b.RenderTarget[0].DestBlend = D3D11_BLEND_INV_BLEND_FACTOR;
    ok = ok && SUCCEEDED(d->CreateBlendState(&b, k.part.out()));
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_ANISOTROPIC, s.MaxAnisotropy = 8, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP, s.MaxLOD = D3D11_FLOAT32_MAX;
    ok = ok && SUCCEEDED(d->CreateSamplerState(&s, k.often.out()));
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR, s.MaxAnisotropy = 1, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    ok = ok && SUCCEEDED(d->CreateSamplerState(&s, k.smooth.out())) && SUCCEEDED(d->CreateSamplerState(&s, k.air.out()));
    const auto buffer = [&](UINT bytes, Ptr<ID3D11Buffer>& to) {
        const D3D11_BUFFER_DESC c{bytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        return SUCCEEDED(d->CreateBuffer(&c, nullptr, to.out()));
    };
    return ok && buffer(sizeof(EyeNow), k.eye) && buffer(sizeof(LookNow), k.look) && buffer(sizeof(BonesNow), k.bones) && buffer(sizeof(ThingsNow), k.things) &&
           buffer(sizeof(MarksNow), k.marks) && buffer(sizeof(WholeNow), k.whole);
}

// How a format's bytes lie: of four by four texels, or of one.
bool Layout(DXGI_FORMAT format, UINT& block, UINT& texel) {
    block = texel = 0;
    switch (format) {
    case DXGI_FORMAT_BC1_UNORM: case DXGI_FORMAT_BC1_UNORM_SRGB: case DXGI_FORMAT_BC4_UNORM: case DXGI_FORMAT_BC4_SNORM: block = 8; return true;
    case DXGI_FORMAT_BC2_UNORM: case DXGI_FORMAT_BC2_UNORM_SRGB: case DXGI_FORMAT_BC3_UNORM: case DXGI_FORMAT_BC3_UNORM_SRGB:
    case DXGI_FORMAT_BC5_UNORM: case DXGI_FORMAT_BC5_SNORM: case DXGI_FORMAT_BC7_UNORM: case DXGI_FORMAT_BC7_UNORM_SRGB: block = 16; return true;
    case DXGI_FORMAT_R8G8B8A8_UNORM: case DXGI_FORMAT_R8G8B8A8_UNORM_SRGB: case DXGI_FORMAT_B8G8R8A8_UNORM: case DXGI_FORMAT_B8G8R8A8_UNORM_SRGB: texel = 4; return true;
    case DXGI_FORMAT_R8_UNORM: texel = 1; return true;
    default: return false;
    }
}
struct Mip {
    UINT width, height, row, rows;
    uint64_t at;
};
// A texture's smaller pictures one after another, as many as its bytes really hold.
std::vector<Mip> Mips(UINT width, UINT height, UINT mips, DXGI_FORMAT format, uint64_t bytes) {
    std::vector<Mip> out;
    UINT block, texel;
    if (!Layout(format, block, texel) || !width || !height || width > 8192 || height > 8192 || (block && ((width | height) & 3)))
        return out;
    uint64_t at = 0;
    for (UINT m = 0; m < std::min(mips, 14u) && ((width >> m) || (height >> m)); ++m) {
        const UINT w = std::max(1u, width >> m), h = std::max(1u, height >> m);
        const UINT row = block ? (w + 3) / 4 * block : w * texel, rows = block ? (h + 3) / 4 : h;
        if (at + uint64_t(row) * rows > bytes)
            break;
        out.push_back({w, h, row, rows, at});
        at += uint64_t(row) * rows;
    }
    return out;
}
// A texture that never changes.
bool MakeTexture(ID3D11Device* d, UINT width, UINT height, UINT mips, DXGI_FORMAT format, const void* data, UINT bytes, Ptr<ID3D11ShaderResourceView>& to) {
    const std::vector<Mip> have = Mips(width, height, mips, format, bytes);
    if (have.empty())
        return false;
    D3D11_SUBRESOURCE_DATA part[14]{};
    for (size_t i = 0; i < have.size(); ++i)
        part[i] = {static_cast<const uint8_t*>(data) + have[i].at, have[i].row, 0};
    D3D11_TEXTURE2D_DESC t{};
    t.Width = width, t.Height = height, t.MipLevels = static_cast<UINT>(have.size()), t.ArraySize = 1, t.Format = format, t.SampleDesc.Count = 1;
    t.Usage = D3D11_USAGE_IMMUTABLE, t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    Ptr<ID3D11Texture2D> texture;
    return SUCCEEDED(d->CreateTexture2D(&t, part, texture.out())) && SUCCEEDED(d->CreateShaderResourceView(texture.get(), nullptr, to.out()));
}
DXGI_FORMAT AsColour(DXGI_FORMAT f, bool srgb) {
    if (!srgb)
        return f;
    switch (f) {
    case DXGI_FORMAT_BC1_UNORM: return DXGI_FORMAT_BC1_UNORM_SRGB;
    case DXGI_FORMAT_BC2_UNORM: return DXGI_FORMAT_BC2_UNORM_SRGB;
    case DXGI_FORMAT_BC3_UNORM: return DXGI_FORMAT_BC3_UNORM_SRGB;
    case DXGI_FORMAT_BC7_UNORM: return DXGI_FORMAT_BC7_UNORM_SRGB;
    case DXGI_FORMAT_R8G8B8A8_UNORM: return DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    default: return f;
    }
}

// The mod's own fine marks for the steel, from nothing but numbers: the grain of old paint, scratches, wiped-in dirt. It repeats without a seam.
bool MakeFine(ID3D11Device* d, Ptr<ID3D11ShaderResourceView>& to) {
    constexpr int kSide = 512;
    std::vector<float> high(kSide * kSide, 0.0f), rough(kSide * kSide, 0.0f), stain(kSide * kSide, 0.0f);
    uint32_t seed = 0x2F6E2B1u;
    const auto rnd = [&] {
        seed ^= seed << 13, seed ^= seed >> 17, seed ^= seed << 5;
        return static_cast<float>(seed & 0xFFFFFF) / 16777216.0f;
    };
    const auto cloud = [&](std::vector<float>& into, int cells, float strong) {
        std::vector<float> g(static_cast<size_t>(cells) * cells);
        for (float& v : g)
            v = rnd() * 2.0f - 1.0f;
        for (int y = 0; y < kSide; ++y)
            for (int x = 0; x < kSide; ++x) {
                const float fx = static_cast<float>(x) * cells / kSide, fy = static_cast<float>(y) * cells / kSide;
                const int ix = static_cast<int>(fx), iy = static_cast<int>(fy);
                const float ax = fx - ix, ay = fy - iy, sx = ax * ax * (3.0f - 2.0f * ax), sy = ay * ay * (3.0f - 2.0f * ay);
                const auto at = [&](int a, int b) { return g[static_cast<size_t>((b % cells) * cells + a % cells)]; };
                const float top = at(ix, iy) * (1 - sx) + at(ix + 1, iy) * sx, low = at(ix, iy + 1) * (1 - sx) + at(ix + 1, iy + 1) * sx;
                into[y * kSide + x] += strong * (top * (1 - sy) + low * sy);
            }
    };
    cloud(high, 128, 0.30f), cloud(high, 256, 0.22f), cloud(high, 40, 0.35f);
    cloud(rough, 8, 0.45f), cloud(rough, 24, 0.35f), cloud(rough, 96, 0.30f);
    cloud(stain, 6, 0.40f), cloud(stain, 17, 0.32f), cloud(stain, 53, 0.22f), cloud(stain, 200, 0.16f);
    // Scratches: thin, nearly straight lines, most of them short, each a groove smoother and paler than what it runs through.
    for (int i = 0; i < 150; ++i) {
        const float a = rnd() * 6.2832f, l = 12.0f + 130.0f * rnd() * rnd() * rnd(), deep = 0.35f + 0.65f * rnd();
        float x = rnd() * kSide, y = rnd() * kSide;
        const float bend = (rnd() - 0.5f) * 0.004f;
        for (float s = 0.0f; s < l; s += 0.5f) {
            const float t = a + bend * s, fade = std::min(1.0f, std::min(s, l - s) / 8.0f) * deep;
            x += std::cos(t) * 0.5f, y += std::sin(t) * 0.5f;
            const int ix = static_cast<int>(std::floor(x)), iy = static_cast<int>(std::floor(y));
            for (int q = 0; q < 4; ++q) {
                const int px = ix + (q & 1), py = iy + (q >> 1);
                const float w = (1.0f - std::fabs(x - px)) * (1.0f - std::fabs(y - py)) * fade * 0.5f;
                const size_t at = static_cast<size_t>((py & (kSide - 1)) * kSide + (px & (kSide - 1)));
                high[at] -= 1.3f * w, rough[at] -= 0.9f * w, stain[at] += 0.55f * w;
            }
        }
    }
    // The slopes, and the smaller pictures of them.
    std::vector<uint8_t> bytes;
    UINT mips = 0;
    std::vector<float> now(static_cast<size_t>(kSide) * kSide * 4);
    for (int y = 0; y < kSide; ++y)
        for (int x = 0; x < kSide; ++x) {
            const auto h = [&](int a, int b) { return high[static_cast<size_t>((b & (kSide - 1)) * kSide + (a & (kSide - 1)))]; };
            float* p = &now[static_cast<size_t>(y * kSide + x) * 4];
            p[0] = (h(x - 1, y) - h(x + 1, y)) * 1.2f, p[1] = (h(x, y - 1) - h(x, y + 1)) * 1.2f;
            p[2] = rough[y * kSide + x], p[3] = stain[y * kSide + x];
        }
    for (int side = kSide; side >= 1; side /= 2, ++mips) {
        for (int i = 0; i < side * side * 4; ++i)
            bytes.push_back(static_cast<uint8_t>(std::lround(std::clamp(now[i] * 0.5f + 0.5f, 0.0f, 1.0f) * 255.0f)));
        const int half = side / 2;
        std::vector<float> next(static_cast<size_t>(std::max(1, half)) * std::max(1, half) * 4);
        for (int y = 0; y < half; ++y)
            for (int x = 0; x < half; ++x)
                for (int c = 0; c < 4; ++c)
                    next[(y * half + x) * 4 + c] = 0.25f * (now[((2 * y) * side + 2 * x) * 4 + c] + now[((2 * y) * side + 2 * x + 1) * 4 + c] +
                                                            now[((2 * y + 1) * side + 2 * x) * 4 + c] + now[((2 * y + 1) * side + 2 * x + 1) * 4 + c]);
        now.swap(next);
    }
    return MakeTexture(d, kSide, kSide, mips, DXGI_FORMAT_R8G8B8A8_UNORM, bytes.data(), static_cast<UINT>(bytes.size()), to);
}

// A small picture of one of the file's textures in plain numbers, linear: what the steel throws back where.
struct Plain {
    int width = 0, height = 0;
    std::vector<V3> texel;
    V3 at(float u, float v) const {
        if (texel.empty())
            return {0.3f, 0.3f, 0.3f};
        const int x = static_cast<int>((u - std::floor(u)) * width), y = static_cast<int>((v - std::floor(v)) * height);
        return texel[static_cast<size_t>(std::min(y, height - 1)) * width + std::min(x, width - 1)];
    }
};
Plain Unpacked(const cabinfile::View& file, int number, UINT most) {
    Plain out;
    if (number < 0 || number >= static_cast<int>(file.head().textures))
        return out;
    const cabinfile::Texture& t = file.textures()[number];
    const DXGI_FORMAT f = static_cast<DXGI_FORMAT>(t.format);
    const bool bc1 = f == DXGI_FORMAT_BC1_UNORM || f == DXGI_FORMAT_BC1_UNORM_SRGB, bc3 = f == DXGI_FORMAT_BC3_UNORM || f == DXGI_FORMAT_BC3_UNORM_SRGB;
    if (!bc1 && !bc3)
        return out;
    for (const Mip& m : Mips(t.width, t.height, t.mips, f, t.bytes)) {
        if (std::max(m.width, m.height) > most)
            continue;
        out.width = static_cast<int>(m.width), out.height = static_cast<int>(m.height), out.texel.resize(static_cast<size_t>(m.width) * m.height);
        const uint8_t* data = reinterpret_cast<const uint8_t*>(file.base) + t.at + m.at;
        const auto lin = [&](float c) { return t.srgb ? std::pow(c, 2.2f) : c; };
        for (UINT by = 0; by < m.rows; ++by)
            for (UINT bx = 0; bx < (m.width + 3) / 4; ++bx) {
                uint16_t e[2];
                uint32_t bits;
                const uint8_t* b = data + by * m.row + bx * (bc1 ? 8 : 16) + (bc1 ? 0 : 8);
                std::memcpy(e, b, 4), std::memcpy(&bits, b + 4, 4);
                V3 c[4];
                for (int i = 0; i < 2; ++i)
                    c[i] = {(e[i] >> 11) / 31.0f, (e[i] >> 5 & 63) / 63.0f, (e[i] & 31) / 31.0f};
                if (bc3 || e[0] > e[1])
                    c[2] = c[0] * (2.0f / 3.0f) + c[1] * (1.0f / 3.0f), c[3] = c[0] * (1.0f / 3.0f) + c[1] * (2.0f / 3.0f);
                else
                    c[2] = (c[0] + c[1]) * 0.5f, c[3] = {};
                for (int i = 0; i < 16; ++i) {
                    const UINT x = bx * 4 + (i & 3), y = by * 4 + (i >> 2);
                    const V3& v = c[bits >> (2 * i) & 3];
                    if (x < m.width && y < m.height)
                        out.texel[static_cast<size_t>(y) * m.width + x] = {lin(v.x), lin(v.y), lin(v.z)};
                }
            }
        break;
    }
    return out;
}

// How each of the game's materials is drawn (by its own name), over what its textures say.
void Named(const char* name, Material& m) {
    const auto is = [&](const char* n) { return std::strncmp(name, n, 32) == 0; };
    MaterialNow& w = m.now;
    const auto set = [](float (&to)[4], float a, float b, float c, float d) { to[0] = a, to[1] = b, to[2] = c, to[3] = d; };
    set(w.shine, 0.035f, 0.52f, 0.0f, 0.0f), set(w.detail, 14.0f, 0.16f, 0.13f, 0.0f), set(w.glow, 0.0f, 0.0f, 0.0f, -1.0f);
    if (is("Interior_Main"))
        m.inside = true, set(w.shine, 0.030f, 0.54f, 6.0f, 0.045f), set(w.detail, 2.9f, 0.20f, 0.12f, 0.0f), set(w.sort, 0.16f, 0.0f, 0.0f, 0.0f);
    else if (is("Turret_Main") || is("LampHousing"))
        m.inside = true, set(w.shine, 0.032f, 0.56f, 0.0f, 0.045f), set(w.detail, 2.9f, 0.20f, 0.12f, 0.0f);
    else if (is("Plate"))
        m.inside = true, set(w.shine, 0.045f, 0.44f, 0.0f, 0.0f), set(w.detail, 9.0f, 0.10f, 0.14f, 0.0f), set(w.sort, 0.0f, 0.0f, 1.0f, 0.0f);
    else if (is("SreenButtons_Main"))
        m.inside = true, set(w.shine, 0.040f, 0.50f, 0.0f, 0.0f), set(w.detail, 7.0f, 0.06f, 0.08f, 0.0f), set(w.glow, 0.10f, 0.10f, 0.10f, -1.0f);
    else if (is("ToyDino_Mat"))
        set(w.shine, 0.030f, 0.45f, 0.10f, 0.0f), set(w.detail, 3.0f, 0.04f, 0.04f, 0.0f), set(w.sort, 0.0f, 0.0f, 0.0f, 0.7f), w.glow[3] = 2.0f;
    else if (is("ToyDino_Base_Mat"))
        set(w.shine, 0.030f, 0.45f, 0.08f, 0.0f), set(w.detail, 2.0f, 0.05f, 0.08f, 0.0f), set(w.sort, 0.0f, 0.0f, 0.0f, 0.5f), w.glow[3] = 2.0f;
    else if (is("Gloves"))
        set(w.shine, 0.020f, 0.70f, 0.10f, 0.0f), set(w.detail, 24.0f, 0.10f, 0.08f, 0.0f), set(w.sort, 0.0f, 0.0f, 1.0f, 0.8f), w.glow[3] = 0.0f;
    else if (is("Forearms"))
        set(w.shine, 0.025f, 0.55f, 0.06f, 0.0f), set(w.detail, 24.0f, 0.05f, 0.04f, 0.0f), set(w.sort, 0.0f, 0.0f, 0.0f, 0.7f), w.glow[3] = 0.0f;
    else if (is("Sleeves"))
        set(w.shine, 0.018f, 0.90f, 0.05f, 0.0f), set(w.detail, 60.0f, 0.14f, 0.05f, 0.0f), set(w.sort, 0.0f, 0.0f, 2.0f, 0.4f), w.glow[3] = 0.0f;
    else if (is("Glows") || is("Glows2"))
        m.kind = kLamp, set(w.glow, 1.1f, 1.1f, 1.1f, -1.0f), set(w.shine, 0.3f, 0, 0, 0);
    else if (is("BlueLight"))
        m.kind = kLens, set(w.glow, 0.16f, 0.42f, 1.60f, -1.0f), set(w.more, 7.0f, 0.10f, 0.0f, 0.0f);
    else if (is("LampDome"))     // (the mod's own two)
        m.kind = kLens, set(w.glow, 1.25f * kDomeColour[0], 1.25f * kDomeColour[1], 1.25f * kDomeColour[2], -1.0f), set(w.more, 5.0f, 0.05f, 1.0f, 0.0f);
    else if (is("LampAlarm"))
        m.kind = kLens, set(w.glow, 2.6f, 0.10f, 0.04f, -1.0f), set(w.more, 4.0f, 0.05f, 1.0f, 1.0f);
    else if (is("Screen1_main") || is("Screen2_Main"))
        m.kind = kLamp, set(w.glow, 0.5f, 0.5f, 0.5f, -1.0f), set(w.shine, 1.0f, 0, 0, 0);
    else if (is("PeriscopeGlass_Mainq"))
        m.kind = kBlock, set(w.glow, 1.0f, 0, 0, -1.0f);
    else if (is("ViewfinderGlass"))
        m.kind = kEyepiece, set(w.glow, 1.0f, 0, 0, -1.0f);
    else if (is("TopScreen1_Main"))
        m.kind = kUpperGlass;
    else if (is("BottomScreen1_Main"))
        m.kind = kLowerGlass;
    else if (is("TopScreen2_Main") || is("BottomScreen2_Main") || is("Shell"))
        m.kind = kNothing;   // the same glass once more, a millimetre behind; the black box round everything: behind the last slot it is black anyway
}

bool MakeMaterials(Kit& k, const cabinfile::View& file) {
    ID3D11Device* d = k.device.get();
    const uint8_t white[4] = {255, 255, 255, 255}, flat[4] = {128, 128, 255, 255}, dark[4] = {0, 0, 0, 0};
    if (!MakeTexture(d, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, white, 4, k.white) || !MakeTexture(d, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, flat, 4, k.flatNormal) ||
        !MakeTexture(d, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, dark, 4, k.dark) || !MakeFine(d, k.fine))
        return false;
    const cabinfile::Texture* t = file.textures();
    for (uint32_t i = 0; i < file.head().textures; ++i) {
        k.textures.push_back(std::make_unique<Ptr<ID3D11ShaderResourceView>>());
        if (!MakeTexture(d, t[i].width, t[i].height, t[i].mips, AsColour(static_cast<DXGI_FORMAT>(t[i].format), t[i].srgb != 0), file.base + t[i].at, t[i].bytes, *k.textures.back()))
            Say("cabin's picture: texture %.63s (format %u, %ux%u) can't be made: plain instead", t[i].name, t[i].format, t[i].width, t[i].height);
    }
    const auto there = [&](int n) { return n >= 0 && n < static_cast<int>(k.textures.size()) && *k.textures[n] ? n : -1; };
    std::vector<cabinfile::Material> list(file.materials(), file.materials() + file.head().materials);
    k.housing = static_cast<int>(list.size());
    for (const char* name : {"LampHousing", "LampDome", "LampAlarm"}) {   // the mod's own lamps under the roof
        cabinfile::Material own{};
        std::snprintf(own.name, sizeof(own.name), "%s", name);
        own.colour = own.normal = own.gloss = own.light = -1;
        own.tint[0] = own.tint[1] = 0.10f, own.tint[2] = 0.095f, own.tint[3] = 1.0f;
        list.push_back(own);
    }
    const cabinfile::Material* m = list.data();
    const auto beside = [&](const char* name) -> const cabinfile::Material* {   // "X+" of an "X": what more the game's own shader mixes in
        const std::string whole = std::string(name, strnlen(name, 31)) + "+";
        for (size_t i = 0; i < list.size(); ++i)
            if (std::strncmp(m[i].name, whole.c_str(), sizeof(m[i].name)) == 0)
                return m + i;
        return nullptr;
    };
    for (size_t i = 0; i < list.size(); ++i) {
        k.materials.push_back(std::make_unique<Material>());
        Material& to = *k.materials.back();
        Named(m[i].name, to);
        to.texture[0] = there(to.kind == kLamp && m[i].light >= 0 ? m[i].light : m[i].colour), to.texture[1] = there(m[i].normal), to.texture[2] = there(m[i].gloss);
        for (int c = 0; c < 3; ++c)
            to.now.tint[c] = m[i].tint[c];
        const auto is = [&](const char* name) { return std::strncmp(m[i].name, name, 32) == 0; };
        const bool plate = is("Plate"), painted = is("Interior_Main"), other = is("Turret_Main") || is("LampHousing");
        if (to.kind == kSteel) {
            if (const cabinfile::Material* more = beside(plate || other ? "Interior_Main" : m[i].name)) {
                to.texture[4] = there(more->colour), to.texture[5] = there(more->gloss), to.texture[6] = painted || !to.inside ? there(more->light) : -1;
                for (int c = 0; c < 4; ++c)
                    to.now.more[c] = more->tint[c];
            }
            if (painted || other)    // (how often the marks repeat: in the game's second place in the textures, about 0.11 of it a metre; here by the metre)
                to.now.more[0] *= 0.11f, to.now.more[1] *= 0.11f;
            if (plate) {             // the mod's own steel: painted as the steel round it is, the paint off at its edges
                to.texture[0] = to.texture[2] = -1;
                to.now.more[0] = 9.0f, to.now.more[1] = 6.0f, to.now.more[2] = 0.05f, to.now.more[3] = 0.45f;
                to.now.tint[0] = 0.150f, to.now.tint[1] = 0.172f, to.now.tint[2] = 0.135f;
            }
        }
        to.now.tint[3] = to.texture[0] >= 0 ? 1.0f : 0.0f;
        if (to.texture[2] < 0)
            to.now.shine[2] = to.now.sort[3] = 0.0f;
        if (to.kind == kSteel && (to.texture[4] < 0 || to.texture[5] < 0))   // (without its camouflage a sleeve is plain cloth, without its dirt the steel clean)
            to.now.more[2] = to.now.more[3] = 0.0f, to.now.sort[2] = std::min(to.now.sort[2], 1.0f);
        if (to.texture[5] < 0 && to.now.sort[2] == 1.0f)
            to.now.sort[2] = 0.0f;
        if (to.texture[6] < 0)
            to.now.sort[0] = to.now.sort[1] = 0.0f;
        if (!to.inside)
            to.now.shine[3] = to.texture[1] >= 0 ? 1.0f : 0.0f;
        const auto buffer = [&](float whose, Ptr<ID3D11Buffer>& into) {
            MaterialNow now = to.now;
            now.glow[3] = whose;
            const D3D11_BUFFER_DESC c{sizeof(now), D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
            const D3D11_SUBRESOURCE_DATA s{&now, 0, 0};
            return SUCCEEDED(d->CreateBuffer(&c, &s, into.out()));
        };
        if (!buffer(to.now.glow[3], to.look) || !buffer(3.0f, to.lookAs[0]) || !buffer(4.0f, to.lookAs[1]))
            return false;
    }
    return true;
}

template <class T>
bool MakeBuffer(ID3D11Device* d, const std::vector<T>& data, UINT bind, Ptr<ID3D11Buffer>& to) {
    if (data.empty())
        return false;
    const D3D11_BUFFER_DESC b{static_cast<UINT>(data.size() * sizeof(T)), D3D11_USAGE_IMMUTABLE, bind, 0, 0, 0};
    const D3D11_SUBRESOURCE_DATA s{data.data(), 0, 0};
    return SUCCEEDED(d->CreateBuffer(&b, &s, to.out()));
}

// Faces beside each other that look the same way: a glass, a lamp's lens. Its own axes, and half its width and height.
struct Pane {
    V3 normal, middle, right, up;
    float wide = 0.0f, high = 0.0f, area = 0.0f;
    std::vector<uint32_t> triangle;   // where each begins in the file's indices
};
std::vector<Pane> Panes(const cabinfile::View& file, const cabinfile::Mesh& mesh, const cabinfile::Section& s, bool anyWay) {
    const cabinfile::Vertex* v = file.vertices(mesh);
    const uint32_t* x = file.indices(mesh);
    const auto at = [&](uint32_t i) { return V3{v[x[i]].at[0], v[x[i]].at[1], v[x[i]].at[2]}; };
    std::vector<Pane> out;
    for (uint32_t t = s.firstIndex; t + 2 < s.firstIndex + s.indexCount; t += 3) {
        const V3 n = Cross(at(t + 1) - at(t), at(t + 2) - at(t)) * 0.5f, m = (at(t) + at(t + 1) + at(t + 2)) * (1.0f / 3.0f);
        const float area = Long(n);
        Pane* to = nullptr;
        for (Pane& q : out)
            if (Long(q.middle - m) < 0.17f && (anyWay || Dot(Unit(q.normal), Unit(n)) > 0.9f))
                to = &q;
        if (!to)
            out.push_back({}), to = &out.back();
        to->middle = area > 0.0f ? (to->middle * to->area + m * area) * (1.0f / (to->area + area)) : to->middle;
        to->normal = to->normal + n, to->area += area, to->triangle.push_back(t);
    }
    for (Pane& q : out) {
        q.normal = Unit(q.normal);
        q.right = Unit(std::fabs(q.normal.y) > 0.9f ? Cross(V3{0, 0, 1}, q.normal) : Cross(V3{0, 1, 0}, q.normal)), q.up = Cross(q.normal, q.right);
        float lo[2] = {1e9f, 1e9f}, hi[2] = {-1e9f, -1e9f};
        for (uint32_t t : q.triangle)
            for (int c = 0; c < 3; ++c) {
                const float a = Dot(at(t + c) - q.middle, q.right), b = Dot(at(t + c) - q.middle, q.up);
                lo[0] = std::min(lo[0], a), hi[0] = std::max(hi[0], a), lo[1] = std::min(lo[1], b), hi[1] = std::max(hi[1], b);
            }
        q.middle = q.middle + q.right * ((lo[0] + hi[0]) * 0.5f) + q.up * ((lo[1] + hi[1]) * 0.5f);
        q.wide = std::max((hi[0] - lo[0]) * 0.5f, 1e-4f), q.high = std::max((hi[1] - lo[1]) * 0.5f, 1e-4f);
    }
    return out;
}

// The lamps: the mod's own two, the monitors, and by its own triangles each glass of the mesh that lets daylight in and each of its blue lights.
void Lamps(Kit& k, const cabinfile::View& file, const cabinfile::Mesh& tank, std::vector<cabinlight::Lamp>& out) {
    using namespace cabinlight;
    const auto put = [&](const V3& at, const V3& facing, float right, float up, float r, float g, float b, int group, int see, int across, int along, float ball, bool round) {
        Lamp l;
        l.at = at, l.facing = Unit(facing);
        const V3 side = Unit(std::fabs(l.facing.y) > 0.9f ? Cross(V3{0, 0, 1}, l.facing) : Cross(V3{0, 1, 0}, l.facing));
        l.right = side * right, l.up = Cross(l.facing, side) * up;
        l.light[0] = r, l.light[1] = g, l.light[2] = b;
        l.group = group, l.see = see, l.across = across, l.along = along, l.ball = ball, l.round = round;
        out.push_back(l);
    };
    put(kDome, {0, -1, 0}, kDomeRound, kDomeRound, kDomeFace * kDomeColour[0], kDomeFace * kDomeColour[1], kDomeFace * kDomeColour[2], kSteady, kSeeDome, 3, 3, 0.15f, true);
    put(k.upper.middle + V3{0, 0, 0.003f}, {0, 0, 1}, k.upper.right, k.upper.up, kUpperFace, 0, 0, kMonitor, kSeeUpper, 3, 2, 0.0f, false);
    put(k.lower.middle + V3{0, 0, 0.003f}, {0, 0, 1}, k.lower.right, k.lower.up, kLowerColour[0], kLowerColour[1], kLowerColour[2], kSteady, kSeeLower, 2, 2, 0.0f, false);
    put(kAlarmAt, {0.0f, -1.0f, 0.0f}, kAlarmRound, kAlarmRound, kAlarmFace, 0, 0, kAlarm, kSeeNone, 1, 1, 0.8f, true);
    const cabinfile::Section* s = file.sections(tank);
    for (uint32_t i = 0; i < tank.sectionCount; ++i) {
        const Kind kind = s[i].material >= 0 ? k.materials[s[i].material]->kind : kNothing;
        if (kind != kBlock && kind != kLens && kind != kEyepiece)
            continue;
        for (const Pane& q : Panes(file, tank, s[i], kind == kLens)) {
            if (kind == kBlock && q.area > 0.004f)
                put(q.middle + q.normal * 0.006f, q.normal, q.wide, q.high, kDayFace, 0, 0, kSky, kSeeSky, q.wide > 0.08f ? 2 : 1, 1, 0.15f, false);
            else if (kind == kLens)
                put(q.middle + q.normal * 0.016f, q.normal, q.wide, q.high, 0.5f, 1.1f, 2.9f, kSteady, kSeeNone, 2, 1, 0.3f, false);
            else if (kind == kEyepiece && q.area > 0.001f)
                put(q.middle + q.normal * 0.006f, q.normal, q.wide, q.high, kDayFace * 0.4f, 0, 0, kSky, kSeeNone, 1, 1, 0.0f, true);
        }
    }
}

// How a wall's marks lie on one of its triangles: so far along it, from a start that fits its neighbours'. group 0: no wall.
struct Wall {
    V3 along;
    float off = 0.0f;
    uint32_t group = 0;
};
template <class Wanted>
void Paper(const cabinfile::View& file, const cabinfile::Mesh& mesh, const Wanted& wanted, std::vector<Wall>& out) {
    const cabinfile::Vertex* v = file.vertices(mesh);
    const uint32_t* x = file.indices(mesh);
    const cabinfile::Section* s = file.sections(mesh);
    out.assign(mesh.indexCount / 3 + 1, {});
    const auto at = [&](uint32_t i) { return V3{v[x[i]].at[0], v[x[i]].at[1], v[x[i]].at[2]}; };
    // The faces beside each other, by the places of their edges' ends.
    std::vector<V3> normal(out.size());
    std::vector<uint8_t> wall(out.size(), 0);
    std::unordered_map<uint64_t, std::vector<uint32_t>> beside;
    const auto place = [](const V3& p) {
        const auto r = [](float f) { return static_cast<uint64_t>(std::lround((f + 4.0f) * 4000.0f)) & 0x1FFFFF; };
        return r(p.x) << 42 | r(p.y) << 21 | r(p.z);
    };
    const auto edge = [&](uint32_t a, uint32_t b) {
        const uint64_t p = place(at(a)), q = place(at(b));
        return std::min(p, q) * 0x9E3779B97F4A7C15ull ^ std::max(p, q);
    };
    for (uint32_t i = 0; i < mesh.sectionCount; ++i)
        for (uint32_t t = s[i].firstIndex; t + 2 < s[i].firstIndex + s[i].indexCount && wanted(i); t += 3) {
            const V3 n = Cross(at(t + 1) - at(t), at(t + 2) - at(t));
            normal[t / 3] = Unit(n);
            if (Long(n) < 1e-9f || std::fabs(normal[t / 3].y) > 0.72f)
                continue;
            wall[t / 3] = 1;
            for (uint32_t e = 0; e < 3; ++e)
                beside[edge(t + e, t + (e + 1) % 3)].push_back(t / 3);
        }
    uint32_t groups = 0;
    std::vector<uint32_t> next;
    for (uint32_t f = 0; f < out.size(); ++f) {
        if (!wall[f] || out[f].group)
            continue;
        const auto way = [&](uint32_t t) { return Unit(Cross(V3{0, 1, 0}, normal[t])); };
        out[f] = {way(f), 0.0f, ++groups};
        next.assign(1, f);
        for (size_t n = 0; n < next.size(); ++n) {
            const uint32_t a = next[n];
            for (uint32_t e = 0; e < 3; ++e) {
                const V3 mid = (at(3 * a + e) + at(3 * a + (e + 1) % 3)) * 0.5f;
                for (const uint32_t b : beside[edge(3 * a + e, 3 * a + (e + 1) % 3)])
                    if (!out[b].group && Dot(normal[a], normal[b]) > 0.6f) {
                        const V3 along = way(b);
                        out[b] = {along, Dot(mid, out[a].along) + out[a].off - Dot(mid, along), out[a].group};
                        next.push_back(b);
                    }
            }
        }
    }
}

// A round lamp of the mod's own under the roof: its housing (a ring) and its lens, which bulges out.
void Fixture(cabinlight::Mesh& m, const V3& at, const V3& facing, float round, float deep, float bulge, uint8_t ring, uint8_t lens) {
    const V3 x = Unit(std::fabs(facing.y) > 0.9f ? Cross(V3{0, 0, 1}, facing) : Cross(V3{0, 1, 0}, facing)), y = Cross(facing, x);
    constexpr uint32_t kSides = 28;
    constexpr int kRings = 4;
    struct Loop {
        float r, z, nr, nz;   // its radius, how far out; its normal outward and out
    };
    const auto put = [&](const Loop& a, const Loop& b, uint8_t kind) {   // a band between two circles
        const uint32_t first = static_cast<uint32_t>(m.corner.size());
        for (uint32_t i = 0; i <= kSides; ++i) {
            const float w = 6.2831853f * static_cast<float>(i) / kSides;
            const V3 out = x * std::cos(w) + y * std::sin(w);
            for (const Loop* l : {&a, &b}) {
                cabinlight::Corner c;
                c.at = at + out * l->r + facing * l->z, c.normal = Unit(out * l->nr + facing * l->nz);
                const V3 t = kind == ring ? Cross(facing, out) : x;
                c.tangent[0] = t.x, c.tangent[1] = t.y, c.tangent[2] = t.z, c.tangent[3] = 1.0f;
                c.uv[0] = kind == ring ? 0.0f : std::cos(w) * l->r / round, c.uv[1] = kind == ring ? 0.0f : std::sin(w) * l->r / round, c.uv[2] = c.uv[3] = 0.0f;
                c.uv[4] = kind == ring ? w * round : round, c.uv[5] = kind == ring ? l->z + l->r : round;
                m.corner.push_back(c);
            }
        }
        for (uint32_t i = 0; i < kSides; ++i) {
            const uint32_t q = first + 2 * i, both[2][3] = {{q, q + 2, q + 3}, {q, q + 3, q + 1}};
            for (const auto& t : both) {
                const V3 n = Cross(m.corner[t[1]].at - m.corner[t[0]].at, m.corner[t[2]].at - m.corner[t[0]].at);
                if (Long(n) < 1e-10f)
                    continue;
                const bool turned = Dot(n, m.corner[t[0]].normal + m.corner[t[1]].normal + m.corner[t[2]].normal) < 0.0f;
                m.index.push_back(t[0]), m.index.push_back(t[turned ? 2 : 1]), m.index.push_back(t[turned ? 1 : 2]);
                m.kind.push_back(kind), m.seen.push_back(1);
            }
        }
    };
    const float out = round * 1.26f, lip = round * 1.18f;
    put({out, 0.0f, 1.0f, 0.0f}, {out, deep * 0.85f, 1.0f, 0.0f}, ring), put({out, deep * 0.85f, 0.7f, 0.7f}, {lip, deep, 0.7f, 0.7f}, ring);
    put({lip, deep, 0.0f, 1.0f}, {round * 1.02f, deep, 0.0f, 1.0f}, ring), put({round * 1.02f, deep, -0.8f, 0.6f}, {round, deep * 0.80f, -0.8f, 0.6f}, ring);
    for (int i = 0; i < kRings; ++i) {
        const auto loop = [&](int n) {
            const float r = 1.0f - static_cast<float>(n) / kRings;
            return Loop{round * r, deep * 0.80f + bulge * (1.0f - r * r), 2.0f * bulge * r / round, 1.0f};
        };
        put(loop(i), loop(i + 1), lens);
    }
}

// The steel: the light on it worked out (cabinlight.h), its corners made close enough for that, sorted from the seat outwards, onto the card.
bool MakeSteel(Kit& k, const cabinfile::View& file, const cabinfile::Mesh& tank) {
    using namespace cabinlight;
    const cabinfile::Vertex* v = file.vertices(tank);
    const uint32_t* x = file.indices(tank);
    const cabinfile::Section* s = file.sections(tank);
    const uint32_t sections = std::min(tank.sectionCount, 250u);
    const int threads = Threads();
    constexpr uint32_t kNone = 0xFFFFFFFFu;
    const double t0 = Clock();
    int materialOf[256];
    bool lit[256] = {};
    std::fill(std::begin(materialOf), std::end(materialOf), -1);
    for (uint32_t i = 0; i < sections; ++i)
        materialOf[i] = s[i].material;
    const auto kindOf = [&](uint32_t i) { return materialOf[i] >= 0 ? k.materials[materialOf[i]]->kind : kNothing; };
    // Where the two monitors' glasses really are.
    for (uint32_t i = 0; i < sections; ++i) {
        const Kind kind = kindOf(i);
        if (kind != kUpperGlass && kind != kLowerGlass)
            continue;
        V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (uint32_t t = s[i].firstIndex; t < s[i].firstIndex + s[i].indexCount; ++t) {
            const float* p = v[x[t]].at;
            lo = {std::min(lo.x, p[0]), std::min(lo.y, p[1]), std::min(lo.z, p[2])}, hi = {std::max(hi.x, p[0]), std::max(hi.y, p[1]), std::max(hi.z, p[2])};
        }
        if (hi.x - lo.x > 0.05f && hi.y - lo.y > 0.05f && hi.z - lo.z < 0.03f) {
            cabinplaces::Glass& g = kind == kUpperGlass ? k.upper : k.lower;
            g.middle = {(lo.x + hi.x) * 0.5f, (lo.y + hi.y) * 0.5f, hi.z}, g.right = (hi.x - lo.x) * 0.5f, g.up = (hi.y - lo.y) * 0.5f;
        }
    }
    // The corners. The steel's fine marks lie on it by the metre, on walls as wallpaper does, round their bends without a seam, on floors and roofs from above:
    // the game's own second place in the textures is ten times as wide in one corner as in another, and drawn out to stripes in some.
    Mesh m;
    {
        std::vector<Wall> walls;      // of each of the file's triangles, by its first index over three
        Paper(file, tank, [&](uint32_t i) { return kindOf(i) == kSteel && k.materials[materialOf[i]]->inside; }, walls);
        std::unordered_map<uint64_t, uint32_t> have;
        have.reserve(tank.vertexCount * 2);
        for (uint32_t i = 0; i < sections; ++i) {
            const Kind kind = kindOf(i);
            if (kind == kNothing)
                continue;
            const uint8_t number = static_cast<uint8_t>(i);
            lit[i] = kind == kSteel;
            if (kind == kBlock || kind == kLens || kind == kEyepiece) {
                for (const Pane& q : Panes(file, tank, s[i], kind == kLens))
                    for (uint32_t t : q.triangle) {
                        for (int c = 0; c < 3; ++c) {
                            const cabinfile::Vertex& w = v[x[t + c]];
                            const V3 at{w.at[0], w.at[1], w.at[2]}, off = at - q.middle;
                            m.index.push_back(static_cast<uint32_t>(m.corner.size()));
                            m.corner.push_back({at, Unit({w.normal[0], w.normal[1], w.normal[2]}), {q.right.x, q.right.y, q.right.z, 1.0f},
                                                {Dot(off, q.right) / q.wide, Dot(off, q.up) / q.high, 0.0f, 0.0f, q.wide, q.high}});
                        }
                        m.kind.push_back(number), m.seen.push_back(0);
                    }
                continue;
            }
            const Material& w = *k.materials[materialOf[i]];
            const bool wears = w.inside && w.now.sort[2] > 0.0f;   // (the mod's own handles and plate: its edges are cut off, and there the paint is gone)
            for (uint32_t t = s[i].firstIndex; t + 2 < s[i].firstIndex + s[i].indexCount; t += 3) {
                V3 p[3];
                for (int c = 0; c < 3; ++c)
                    p[c] = {v[x[t + c]].at[0], v[x[t + c]].at[1], v[x[t + c]].at[2]};
                const V3 flat = Cross(p[1] - p[0], p[2] - p[0]);
                const float ax = std::fabs(flat.x), ay = std::fabs(flat.y), az = std::fabs(flat.z);
                const Wall& paper = walls[t / 3];
                for (int c = 0; c < 3; ++c) {
                    const cabinfile::Vertex& a = v[x[t + c]];
                    // (Some hundred of the game's faces have a corner's normal looking away from them: turned round.)
                    const bool away = Dot({a.normal[0], a.normal[1], a.normal[2]}, flat) < 0.0f;
                    const uint32_t lies = !w.inside ? 0 : paper.group ? 2 + (paper.group * 256 + static_cast<uint32_t>(std::lround(paper.off * 4.0f) & 255)) : 1;
                    const auto [it, fresh] = have.try_emplace(uint64_t(x[t + c]) << 32 | uint64_t(lies) << 1 | (away ? 1 : 0), static_cast<uint32_t>(m.corner.size()));
                    m.index.push_back(it->second);
                    if (!fresh)
                        continue;
                    Corner o{p[c], Unit({a.normal[0], a.normal[1], a.normal[2]}), {a.tangent[0], a.tangent[1], a.tangent[2], a.tangent[3]},
                             {a.uv[0], a.uv[1], Unhalf(a.uv2[0]), Unhalf(a.uv2[1]), a.uv[0], a.uv[1]}};
                    if (away)
                        o.normal = o.normal * -1.0f;
                    if (lies) {
                        const V3 u = paper.group ? paper.along : V3{1, 0, 0}, w2 = paper.group ? V3{0, 1, 0} : V3{0, 0, 1};
                        const V3 along = Unit(u - o.normal * Dot(u, o.normal));
                        o.uv[4] = Dot(p[c], u) + paper.off, o.uv[5] = Dot(p[c], w2);
                        o.tangent[0] = along.x, o.tangent[1] = along.y, o.tangent[2] = along.z, o.tangent[3] = Dot(Cross(o.normal, along), w2) < 0.0f ? -1.0f : 1.0f;
                    }
                    if (wears)
                        o.uv[2] = std::max({ax, ay, az}) < 0.95f * Long(flat) ? 1.0f : 0.0f, o.uv[3] = 0.0f;
                    m.corner.push_back(o);
                }
                m.kind.push_back(number), m.seen.push_back(0);
            }
        }
    }
    if (m.kind.empty())
        return false;
    const V3 seat = cabinplaces::kSeatEye;
    // The steel for the light's rays, and in pieces for what it throws back, by its own paint.
    Scene scene;
    std::vector<uint32_t> steel;     // the tree's triangles in the mesh
    {
        std::vector<Plain> paint(k.materials.size());
        for (uint32_t i = 0; i < sections; ++i)
            if (lit[i] && paint[materialOf[i]].texel.empty())
                paint[materialOf[i]] = Unpacked(file, k.materials[materialOf[i]]->texture[0], 256);
        std::vector<V3> at(m.corner.size());
        std::vector<uint32_t> index;
        for (size_t i = 0; i < at.size(); ++i)
            at[i] = m.corner[i].at;
        Patches& to = scene.patches;
        for (uint32_t t = 0; t < m.kind.size(); ++t) {
            if (!lit[m.kind[t]])
                continue;
            const uint32_t* q = &m.index[3 * t];
            index.insert(index.end(), q, q + 3), steel.push_back(t);
            const Corner &a = m.corner[q[0]], &b = m.corner[q[1]], &c = m.corner[q[2]];
            const V3 e = b.at - a.at, f = c.at - a.at, flat = Cross(e, f), n = Unit(flat);
            const float longest = std::max({Long(e), Long(f), Long(f - e)});
            const int along = std::clamp(static_cast<int>(std::ceil(std::max(std::sqrt(Long(flat)) / 0.12f, longest / 0.45f))), 1, 24);
            to.first.push_back(static_cast<uint32_t>(to.at.size())), to.along.push_back(static_cast<uint8_t>(along));
            const Material& w = *k.materials[materialOf[m.kind[t]]];
            const Plain& look = paint[materialOf[m.kind[t]]];
            for (int j = 0; j < along; ++j)
                for (int i = 0; i + j < along; ++i)
                    for (int upper = 0; upper < (i + j < along - 1 ? 2 : 1); ++upper) {
                        const float third = upper ? 2.0f / 3.0f : 1.0f / 3.0f, u = (i + third) / along, r = (j + third) / along;
                        to.at.push_back(a.at + e * u + f * r + n * 0.0025f), to.normal.push_back(n);
                        const V3 own = w.now.tint[3] > 0.0f ? look.at(a.uv[0] + (b.uv[0] - a.uv[0]) * u + (c.uv[0] - a.uv[0]) * r, a.uv[1] + (b.uv[1] - a.uv[1]) * u + (c.uv[1] - a.uv[1]) * r)
                                                            : V3{1, 1, 1};
                        for (float g : {own.x * w.now.tint[0], own.y * w.now.tint[1], own.z * w.now.tint[2]})
                            to.albedo.push_back(std::min(g, 0.8f));
                    }
        }
        if (!scene.tree.Make(at, index))
            return false;
    }
    Lamps(k, file, tank, scene.lamps);
    std::copy(std::begin(kFill), std::end(kFill), scene.fill);
    ThrowBack(scene, threads);
    const double t1 = Clock();
    // Which of it can be seen at all, from wherever a head can be round the seat: only that is worth close corners.
    {
        std::vector<V3> eyes;
        const V3* ways = detail::Ways();
        for (float ex : {0.35f, 0.62f, 0.86f, 1.08f})
            for (float ey : {1.72f, 1.98f, 2.20f, 2.42f})
                for (float ez : {0.22f, 0.46f, 0.70f, 0.96f}) {
                    int inside = 0;
                    Hit hit;
                    for (int w = 0; w < detail::kWays; w += 4)
                        inside += scene.tree.Nearest({ex, ey, ez}, ways[w], 6.0f, hit) && hit.behind;
                    if (inside * 4 < detail::kWays * 0.3f)
                        eyes.push_back({ex, ey, ez});
                }
        const Patches& to = scene.patches;
        detail::Spread(steel.size(), threads, [&](size_t i) {
            for (size_t q = to.first[i], end = i + 1 < steel.size() ? to.first[i + 1] : to.at.size(); q < end; ++q)
                for (const V3& eye : eyes) {
                    const V3 d = eye - to.at[q];
                    const float l = Long(d);
                    if (Dot(d, to.normal[q]) > 0.01f * l && !scene.tree.Blocked(to.at[q], d * (1.0f / l), l)) {
                        m.seen[steel[i]] = 1;
                        return;
                    }
                }
        });
    }
    // The mod's own two lamps under the roof.
    if (k.housing >= 0) {
        const uint8_t own = static_cast<uint8_t>(sections);
        materialOf[own] = k.housing, materialOf[own + 1] = k.housing + 1, materialOf[own + 2] = k.housing + 2, lit[own] = true;
        Fixture(m, {kDome.x, kDome.y + 0.022f, kDome.z}, {0, -1, 0}, kDomeRound, 0.026f, 0.012f, own, own + 1);
        Fixture(m, {kAlarmAt.x, kAlarmAt.y + 0.012f, kAlarmAt.z}, {0, -1, 0}, kAlarmRound, 0.010f, 0.012f, own, own + 2);
    }
    // Corners close enough together for the size of the thing, then closer where the light changes between two of them.
    const auto finer = [&](const auto& wanted) {
        Edges edges;
        for (size_t t = 0; t < m.kind.size(); ++t)
            if (lit[m.kind[t]] && m.seen[t])
                for (int e = 0; e < 3; ++e) {
                    const uint32_t a = m.index[3 * t + e], b = m.index[3 * t + (e + 1) % 3];
                    if (wanted(a, b, Long(m.corner[a].at - m.corner[b].at), Long((m.corner[a].at + m.corner[b].at) * 0.5f - seat)))
                        edges.Add(m.corner[a].at, m.corner[b].at);
                }
        if (!edges.Count())
            return false;
        Cut(m, edges);
        return true;
    };
    for (int pass = 0; pass < 8 && m.kind.size() < 150000; ++pass)
        if (!finer([](uint32_t, uint32_t, float l, float away) { return l > std::clamp(0.085f * away, 0.030f, 0.25f); }))
            break;
    const double t2 = Clock();
    // The places to light: corners at the same place that look the same way are one.
    struct Key {
        int32_t p[3], n;
        bool operator==(const Key& o) const { return std::memcmp(this, &o, sizeof(Key)) == 0; }
    };
    struct Hash {
        size_t operator()(const Key& q) const {
            uint32_t h = 2166136261u;
            for (int32_t w : {q.p[0], q.p[1], q.p[2], q.n})
                h = (h ^ static_cast<uint32_t>(w)) * 16777619u, h ^= h >> 15;
            return h;
        }
    };
    std::unordered_map<Key, uint32_t, Hash> known;
    std::vector<uint32_t> placeOf;
    std::vector<V3> at, normal;
    std::vector<Lit> light;
    size_t first = 0;
    for (int round = 0;; ++round) {
        const size_t old = at.size();
        placeOf.resize(m.corner.size(), kNone);
        std::vector<V3> pull, face;
        std::vector<float> many;
        const auto whole = [](float f, float by) { return static_cast<int32_t>(std::lround(f * by)); };
        for (size_t t = 0; t < m.kind.size(); ++t) {
            if (!lit[m.kind[t]])
                continue;
            const uint32_t* q = &m.index[3 * t];
            const V3 mid = (m.corner[q[0]].at + m.corner[q[1]].at + m.corner[q[2]].at) * (1.0f / 3.0f);
            const V3 flat = Cross(m.corner[q[1]].at - m.corner[q[0]].at, m.corner[q[2]].at - m.corner[q[0]].at);
            for (int c = 0; c < 3; ++c) {
                const Corner& w = m.corner[q[c]];
                uint32_t& p = placeOf[q[c]];
                if (p == kNone) {
                    const Key key{{whole(w.at.x, 5000.0f), whole(w.at.y, 5000.0f), whole(w.at.z, 5000.0f)},
                                  whole(w.normal.x, 24.0f) * 10000 + whole(w.normal.y, 24.0f) * 100 + whole(w.normal.z, 24.0f)};
                    const auto [it, fresh] = known.try_emplace(key, static_cast<uint32_t>(at.size()));
                    if (fresh)
                        at.push_back(w.at), normal.push_back(w.normal), pull.push_back({}), face.push_back({}), many.push_back(0.0f);
                    p = it->second;
                }
                if (p >= old)
                    pull[p - old] = pull[p - old] + (mid - w.at), face[p - old] = face[p - old] + flat, many[p - old] += 1.0f;
            }
        }
        // Asked a little inside its own faces and a hair above them, so that a corner where two pieces meet isn't lost in the seam.
        for (size_t i = old; i < at.size(); ++i) {
            const V3 in = pull[i - old] * (0.2f / many[i - old]);
            const float l = Long(in);
            const V3 n = Unit(face[i - old]);
            at[i] = at[i] + in * (l > 0.012f ? 0.012f / l : 1.0f) + (Dot(n, normal[i]) > 0.3f ? n : normal[i]) * 0.0025f;
        }
        light.resize(at.size());
        detail::Spread(at.size() - old, threads, [&](size_t i) { LightAt(scene, at[old + i], normal[old + i], light[old + i]); });
        if (!round)
            first = at.size();
        if (GivenUp() || round == 5 || at.size() > 90000 || m.kind.size() > 220000)
            break;
        if (!finer([&](uint32_t a, uint32_t b, float l, float away) {
                const Lit &p = light[placeOf[a]], &q = light[placeOf[b]];
                const float least = std::clamp(0.007f * away, 0.0035f, 0.05f);
                if (p.buried || q.buried)
                    return p.buried != q.buried && l > 4.0f * least;
                return l > 2.0f * least && std::fabs(Bright(p) - Bright(q)) > (round < 3 ? 0.05f : 0.09f);
            }))
            break;
    }
    if (GivenUp())
        return false;
    {
        std::vector<uint32_t> place;
        for (size_t t = 0; t < m.kind.size(); ++t)
            if (lit[m.kind[t]])
                for (int c = 0; c < 3; ++c)
                    place.push_back(placeOf[m.index[3 * t + c]]);
        Unbury(light, place);
        Soften(light, at, normal, place, 0.03f, 2);
    }
    const double t3 = Clock();
    Air air;
    air.least = {0.05f, 1.25f, -0.25f}, air.nx = 16, air.ny = 14, air.nz = 17, air.step = {0.10f, 0.10f, 0.10f};
    LightAir(scene, air, threads);
    const double t4 = Clock();
    k.airLeast = air.least - air.step * 0.5f;
    k.airMost = {k.airLeast.x + air.step.x * air.nx, k.airLeast.y + air.step.y * air.ny, k.airLeast.z + air.step.z * air.nz};
    for (int n = 0; n < 6; ++n) {
        std::vector<uint16_t> texel(air.probe.size() * 4);
        for (size_t i = 0; i < air.probe.size(); ++i) {
            const Probe& p = air.probe[i];
            const V3& w = p.moment[n == 1 ? kSteady : n == 2 ? kMonitor : n == 3 ? kSky : kAlarm];
            float c[4] = {w.x, w.y, w.z, 0.0f};
            if (n == 0)
                c[0] = p.steady[0], c[1] = p.steady[1], c[2] = p.steady[2], c[3] = p.see[kSeeDome];
            else if (n == 1)
                c[3] = p.see[kSeeLower];
            else if (n < 5)
                c[3] = p.one[n == 2 ? kMonitor : n == 3 ? kSky : kAlarm];
            else
                c[0] = p.see[kSeeUpper], c[1] = p.see[kSeeSky], c[2] = 0.0f;
            for (int q = 0; q < 4; ++q)
                texel[4 * i + q] = Half(c[q]);
        }
        D3D11_TEXTURE3D_DESC t{};
        t.Width = air.nx, t.Height = air.ny, t.Depth = air.nz, t.MipLevels = 1, t.Format = DXGI_FORMAT_R16G16B16A16_FLOAT, t.Usage = D3D11_USAGE_IMMUTABLE;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        const D3D11_SUBRESOURCE_DATA part{texel.data(), static_cast<UINT>(air.nx) * 8, static_cast<UINT>(air.nx) * air.ny * 8};
        Ptr<ID3D11Texture3D> texture;
        if (FAILED(k.device->CreateTexture3D(&t, &part, texture.out())) || FAILED(k.device->CreateShaderResourceView(texture.get(), nullptr, k.airMaps[n].out())))
            return false;
    }
    // In runs: by material, the steel by the way it lies from the seat too, each from near to far.
    struct Tri {
        uint32_t t;
        int cell;
        float away;
    };
    std::vector<Tri> order(m.kind.size());
    for (size_t t = 0; t < order.size(); ++t) {
        const uint32_t* q = &m.index[3 * t];
        const V3 a = m.corner[q[0]].at - seat, b = m.corner[q[1]].at - seat, c = m.corner[q[2]].at - seat;
        int cell = 0;
        if (lit[m.kind[t]]) {
            const V3 w = Unit(a + b + c);
            const int turn = std::clamp(static_cast<int>((std::atan2(w.x, -w.z) / 6.2831853f + 0.5f) * 8.0f), 0, 7);
            cell = std::fabs(w.y) > 0.80f ? (w.y > 0.0f ? 16 : 17) : turn + (w.y > 0.0f ? 8 : 0);
        }
        order[t] = {static_cast<uint32_t>(t), materialOf[m.kind[t]] * 32 + cell, std::min({Long(a), Long(b), Long(c)})};
    }
    std::sort(order.begin(), order.end(), [](const Tri& a, const Tri& b) { return a.cell != b.cell ? a.cell < b.cell : a.away != b.away ? a.away < b.away : a.t < b.t; });
    std::vector<uint32_t> put(m.corner.size(), kNone), index;
    std::vector<V3> places;
    std::vector<StillRest> rest;
    index.reserve(m.index.size()), places.reserve(m.corner.size()), rest.reserve(m.corner.size());
    int last = -1;
    const Lit none{};
    for (const Tri& t : order) {
        if (t.cell != last) {
            Run r;
            r.material = t.cell / 32, r.first = static_cast<uint32_t>(index.size()), r.kind = k.materials[r.material]->kind;
            k.still.push_back(r), last = t.cell;
        }
        Run& r = k.still.back();
        for (int c = 0; c < 3; ++c) {
            const uint32_t q = m.index[3 * t.t + c];
            const Corner& w = m.corner[q];
            if (put[q] == kNone) {
                put[q] = static_cast<uint32_t>(places.size());
                places.push_back(w.at);
                StillRest o{};
                const Lit& l = lit[m.kind[t.t]] ? light[placeOf[q]] : none;
                o.normal[0] = Snorm(w.normal.x), o.normal[1] = Snorm(w.normal.y), o.normal[2] = Snorm(w.normal.z), o.normal[3] = Snorm(w.tangent[3]);
                o.tangent[0] = Snorm(w.tangent[0]), o.tangent[1] = Snorm(w.tangent[1]), o.tangent[2] = Snorm(w.tangent[2]), o.tangent[3] = Snorm(l.open);
                o.uv[0] = w.uv[0], o.uv[1] = w.uv[1], o.uv2[0] = Half(w.uv[2]), o.uv2[1] = Half(w.uv[3]), o.marks[0] = w.uv[4], o.marks[1] = w.uv[5];
                for (int g = 0; g < 3; ++g)
                    o.steady[g] = Half(l.steady[g]), o.one[g] = Half(l.one[g + 1]);
                o.steady[3] = Half(l.see[kSeeDome]), o.one[3] = Half(l.see[kSeeUpper]);
                for (int g = 0; g < kGroups; ++g)
                    o.way[g][0] = Snorm(l.way[g].x), o.way[g][1] = Snorm(l.way[g].y), o.way[g][2] = Snorm(l.way[g].z);
                o.way[0][3] = Snorm(l.see[kSeeLower]), o.way[1][3] = Snorm(l.see[kSeeSky]);
                rest.push_back(o);
            }
            index.push_back(put[q]);
            r.least = {std::min(r.least.x, w.at.x), std::min(r.least.y, w.at.y), std::min(r.least.z, w.at.z)};
            r.most = {std::max(r.most.x, w.at.x), std::max(r.most.y, w.at.y), std::max(r.most.z, w.at.z)};
            ++r.count;
        }
    }
    Say("cabin's picture: the steel's %u triangles made %u for the light, %u places lit (%u at first), %u pieces throw it back; %.0f ms on %d threads (%.0f, %.0f, %.0f, the air %.0f, sorted %.0f)",
        static_cast<uint32_t>(steel.size()), static_cast<uint32_t>(index.size() / 3), static_cast<uint32_t>(at.size()), static_cast<uint32_t>(first),
        static_cast<uint32_t>(scene.patches.at.size()), Clock() - t0, threads, t1 - t0, t2 - t1, t3 - t2, t4 - t3, Clock() - t4);
    return MakeBuffer(k.device.get(), places, D3D11_BIND_VERTEX_BUFFER, k.stillAt) && MakeBuffer(k.device.get(), rest, D3D11_BIND_VERTEX_BUFFER, k.stillRest) &&
           MakeBuffer(k.device.get(), index, D3D11_BIND_INDEX_BUFFER, k.stillIndex);
}

// A mesh that moves: the file's corners with their own folds' shade.
bool MakeMoving(Kit& k, const cabinfile::View& file, const char* name, float reach, Moving& to) {
    const cabinfile::Mesh* mesh = file.mesh(name);
    if (!mesh || !mesh->indexCount || !mesh->vertexCount)
        return false;
    const cabinfile::Vertex* v = file.vertices(*mesh);
    const uint32_t* x = file.indices(*mesh);
    std::vector<cabinfile::Vertex> corner(v, v + mesh->vertexCount);
    std::vector<uint32_t> index(x, x + mesh->indexCount);
    {
        std::vector<V3> at(corner.size()), normal(corner.size());
        for (size_t i = 0; i < corner.size(); ++i)
            at[i] = {v[i].at[0], v[i].at[1], v[i].at[2]}, normal[i] = Unit({v[i].normal[0], v[i].normal[1], v[i].normal[2]});
        cabinlight::Tree tree;
        std::vector<float> open;
        if (tree.Make(at, index))
            cabinlight::OwnOpen(tree, at, normal, reach, open, Threads());
        for (size_t i = 0; i < corner.size(); ++i)
            corner[i].open = i < open.size() ? open[i] : 1.0f;
    }
    const cabinfile::Section* s = file.sections(*mesh);
    for (uint32_t i = 0; i < mesh->sectionCount; ++i) {
        Run r;
        r.material = s[i].material, r.first = s[i].firstIndex, r.count = s[i].indexCount;
        to.runs.push_back(r);
    }
    return MakeBuffer(k.device.get(), corner, D3D11_BIND_VERTEX_BUFFER, to.corners) && MakeBuffer(k.device.get(), index, D3D11_BIND_INDEX_BUFFER, to.indices);
}

// The arms as rods between their bones, for the shadow they throw on what is close.
void MakeJoints(Kit& k, const cabinfile::View& file) {
    const cabinfile::Bone* b = file.bones();
    const int n = static_cast<int>(std::min<uint32_t>(file.head().bones, cabinhands::kMostBones));
    const auto find = [&](const char* side, const char* name) {
        const std::string whole = std::string(side) + name;
        for (int i = 0; i < n; ++i)
            if (std::strncmp(b[i].name, whole.c_str(), sizeof(b[i].name)) == 0)
                return i;
        return -1;
    };
    static const struct {
        const char *from, *to;
        float thick;
    } kParts[] = {{"ForeArm", "Hand", 0.040f}, {"Hand", "HandMiddle1", 0.036f}, {"HandIndex1", "HandIndex3", 0.011f}, {"HandMiddle1", "HandMiddle3", 0.012f},
                  {"HandRing1", "HandRing3", 0.012f}, {"HandPinky1", "HandPinky3", 0.011f}, {"HandThumb1", "HandThumb3", 0.013f}};
    for (int side = 0; side < 2; ++side)
        for (const auto& p : kParts) {
            Kit::Joint j;
            j.a = find(side ? "Right" : "Left", p.from), j.b = find(side ? "Right" : "Left", p.to), j.thick = p.thick;
            if (j.a < 0 || j.b < 0)
                continue;
            j.from = {b[j.a].rest[3], b[j.a].rest[7], b[j.a].rest[11]}, j.to = {b[j.b].rest[3], b[j.b].rest[7], b[j.b].rest[11]};
            k.joints[side].push_back(j);
        }
}

bool MakeSmall(Kit& k) {
    ID3D11Device* d = k.device.get();
    const auto one = [&](UINT w, UINT h, DXGI_FORMAT f, Ptr<ID3D11RenderTargetView>& to, Ptr<ID3D11ShaderResourceView>& from) {
        D3D11_TEXTURE2D_DESC t{};
        t.Width = w, t.Height = h, t.MipLevels = t.ArraySize = 1, t.Format = f, t.SampleDesc.Count = 1, t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        Ptr<ID3D11Texture2D> texture;
        return SUCCEEDED(d->CreateTexture2D(&t, nullptr, texture.out())) && SUCCEEDED(d->CreateRenderTargetView(texture.get(), nullptr, to.out())) &&
               SUCCEEDED(d->CreateShaderResourceView(texture.get(), nullptr, from.out()));
    };
    for (int i = 0; i <= kHalves; ++i)
        if (!one(kSmallSide >> (2 * i), kSmallSide >> (2 * i), DXGI_FORMAT_R11G11B10_FLOAT, k.smallTo[i], k.smalls[i]))
            return false;
    return one(3, 1, DXGI_FORMAT_R16G16B16A16_FLOAT, k.meansTo, k.means);
}

// One eye's own picture, with as many samples as the card and its memory allow. Made as the first frame says how large an eye is, and again if it grows.
bool MakeEye(Kit& k, int width, int height) {
    if (k.colourTo && k.width >= width && k.height >= height)
        return true;
    if (k.wait > 0)   // (it failed a moment ago: not asked again at every frame)
        return --k.wait, false;
    ID3D11Device* d = k.device.get();
    width = std::max(width, k.width), height = std::max(height, k.height);
    const auto let = [&] { k.colour.Let(), k.resolved.Let(), k.colourTo.Let(), k.depthTo.Let(), k.resolvedFrom.Let(), k.width = k.height = 0; };
    let();
    for (UINT samples : {4u, 2u, 1u}) {
        UINT a = 1, b = 1;
        if (samples > 1 && (FAILED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, samples, &a)) ||
                            FAILED(d->CheckMultisampleQualityLevels(DXGI_FORMAT_D32_FLOAT, samples, &b)) || !a || !b))
            continue;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = width, t.Height = height, t.MipLevels = t.ArraySize = 1, t.Format = DXGI_FORMAT_R8G8B8A8_UNORM_SRGB, t.SampleDesc.Count = samples;
        t.BindFlags = D3D11_BIND_RENDER_TARGET | (samples == 1 ? D3D11_BIND_SHADER_RESOURCE : 0);
        D3D11_TEXTURE2D_DESC z = t, r = t;
        z.Format = DXGI_FORMAT_D32_FLOAT, z.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        r.SampleDesc.Count = 1, r.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        Ptr<ID3D11Texture2D> depth;
        if (SUCCEEDED(d->CreateTexture2D(&t, nullptr, k.colour.out())) && SUCCEEDED(d->CreateTexture2D(&z, nullptr, depth.out())) &&
            (samples == 1 || SUCCEEDED(d->CreateTexture2D(&r, nullptr, k.resolved.out()))) &&
            SUCCEEDED(d->CreateRenderTargetView(k.colour.get(), nullptr, k.colourTo.out())) &&
            SUCCEEDED(d->CreateDepthStencilView(depth.get(), nullptr, k.depthTo.out())) &&
            SUCCEEDED(d->CreateShaderResourceView(samples == 1 ? k.colour.get() : k.resolved.get(), nullptr, k.resolvedFrom.out()))) {
            k.width = width, k.height = height, k.samples = samples;
            Say("cabin's picture: %dx%d an eye, %u samples a pixel", width, height, samples);
            return true;
        }
        let();
    }
    Say("cabin's picture: no room for an eye of %dx%d", width, height);
    k.wait = 500;
    return false;
}

// ---- The game's state, whole: all of it that is touched here, and what the card's own rules take away as something is bound elsewhere.
struct Kept {
    static constexpr UINT kViews = D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, kBuffers = 6, kSamplers = 4, kStreams = 2, kInstances = 256;
    static constexpr UINT kPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, kTargets = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
    ID3D11DeviceContext* c;
    Ptr<ID3D11DeviceContext1> c1;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11Buffer *stream[kStreams] = {}, *index = nullptr;
    UINT stride[kStreams] = {}, offset[kStreams] = {}, indexOffset = 0;
    DXGI_FORMAT indexFormat = DXGI_FORMAT_UNKNOWN;
    ID3D11VertexShader* vs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    struct Instances {
        ID3D11ClassInstance* list[kInstances] = {};
        UINT count = kInstances;
    } of[5];
    struct Stage {
        ID3D11Buffer* buffer[kBuffers] = {};
        UINT first[kBuffers] = {}, count[kBuffers] = {};
        ID3D11SamplerState* sampler[kSamplers] = {};
    } stage[2];                                          // the vertex and the pixel shader's
    ID3D11ShaderResourceView* views[6][kViews] = {};     // every shader's: a texture bound to be drawn on is taken out of all of them
    ID3D11RasterizerState* raster = nullptr;
    UINT ports = kPorts, cuts = kPorts;
    D3D11_VIEWPORT port[kPorts] = {};
    D3D11_RECT cut[kPorts] = {};
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0, ref = 0;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RenderTargetView* targets[kTargets] = {};
    ID3D11DepthStencilView* depthView = nullptr;
    ID3D11UnorderedAccessView* open[kTargets] = {};      // (feature level 11: views a pixel shader may write to, after the targets)
    UINT drawn = 0;                                      // how many targets there are; those views begin after them
    bool writable = false;
    ID3D11Predicate* predicate = nullptr;
    BOOL when = FALSE;

    explicit Kept(ID3D11DeviceContext* context) : c(context) {
        if (FAILED(c->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(c1.out()))))
            c1.Let();
        c->IAGetInputLayout(&layout), c->IAGetPrimitiveTopology(&topology);
        c->IAGetVertexBuffers(0, kStreams, stream, stride, offset), c->IAGetIndexBuffer(&index, &indexFormat, &indexOffset);
        c->VSGetShader(&vs, of[0].list, &of[0].count), c->HSGetShader(&hs, of[1].list, &of[1].count), c->DSGetShader(&ds, of[2].list, &of[2].count);
        c->GSGetShader(&gs, of[3].list, &of[3].count), c->PSGetShader(&ps, of[4].list, &of[4].count);
        if (c1) {   // (a part of a buffer bound: put back as that part)
            c1->VSGetConstantBuffers1(0, kBuffers, stage[0].buffer, stage[0].first, stage[0].count);
            c1->PSGetConstantBuffers1(0, kBuffers, stage[1].buffer, stage[1].first, stage[1].count);
        } else {
            c->VSGetConstantBuffers(0, kBuffers, stage[0].buffer), c->PSGetConstantBuffers(0, kBuffers, stage[1].buffer);
        }
        c->VSGetSamplers(0, kSamplers, stage[0].sampler), c->PSGetSamplers(0, kSamplers, stage[1].sampler);
        c->VSGetShaderResources(0, kViews, views[0]), c->PSGetShaderResources(0, kViews, views[1]), c->GSGetShaderResources(0, kViews, views[2]);
        c->HSGetShaderResources(0, kViews, views[3]), c->DSGetShaderResources(0, kViews, views[4]), c->CSGetShaderResources(0, kViews, views[5]);
        c->RSGetState(&raster), c->RSGetViewports(&ports, port), c->RSGetScissorRects(&cuts, cut);
        c->OMGetBlendState(&blend, factor, &mask), c->OMGetDepthStencilState(&depth, &ref);
        c->OMGetRenderTargets(kTargets, targets, &depthView);
        for (UINT i = 0; i < kTargets; ++i)
            if (targets[i])
                drawn = i + 1;
        Ptr<ID3D11Device> device;
        c->GetDevice(device.out());
        if (device->GetFeatureLevel() >= D3D_FEATURE_LEVEL_11_0 && drawn < kTargets) {
            c->OMGetRenderTargetsAndUnorderedAccessViews(0, nullptr, nullptr, drawn, kTargets - drawn, open);
            for (UINT i = 0; i < kTargets; ++i)
                writable = writable || open[i];
        }
        c->GetPredication(&predicate, &when);
        // Nothing of the game's may stand in the way of what is drawn now.
        ID3D11ShaderResourceView* const none[16] = {};
        c->VSSetShaderResources(0, 16, none), c->PSSetShaderResources(0, 16, none);
        c->SetPredication(nullptr, FALSE);
        c->HSSetShader(nullptr, nullptr, 0), c->DSSetShader(nullptr, nullptr, 0), c->GSSetShader(nullptr, nullptr, 0);
    }
    ~Kept() {
        ID3D11ShaderResourceView* const none[16] = {};
        c->VSSetShaderResources(0, 16, none), c->PSSetShaderResources(0, 16, none);
        c->OMSetRenderTargets(0, nullptr, nullptr);
        if (writable) {
            UINT keep[kTargets];
            std::fill(std::begin(keep), std::end(keep), 0xFFFFFFFFu);   // (their counters stay as they are)
            c->OMSetRenderTargetsAndUnorderedAccessViews(drawn, drawn ? targets : nullptr, depthView, drawn, kTargets - drawn, open, keep);
        } else {
            c->OMSetRenderTargets(kTargets, targets, depthView);
        }
        c->IASetInputLayout(layout), c->IASetPrimitiveTopology(topology);
        c->IASetVertexBuffers(0, kStreams, stream, stride, offset), c->IASetIndexBuffer(index, indexFormat, indexOffset);
        c->VSSetShader(vs, of[0].count ? of[0].list : nullptr, of[0].count), c->HSSetShader(hs, of[1].count ? of[1].list : nullptr, of[1].count);
        c->DSSetShader(ds, of[2].count ? of[2].list : nullptr, of[2].count), c->GSSetShader(gs, of[3].count ? of[3].list : nullptr, of[3].count);
        c->PSSetShader(ps, of[4].count ? of[4].list : nullptr, of[4].count);
        for (int s = 0; s < 2; ++s)
            for (UINT i = 0; i < kBuffers; ++i) {
                ID3D11Buffer* b = stage[s].buffer[i];
                bool part = false;
                if (b && c1) {
                    D3D11_BUFFER_DESC d;
                    b->GetDesc(&d);
                    part = stage[s].first[i] != 0 || (stage[s].count[i] != 0 && stage[s].count[i] * 16 < d.ByteWidth);
                }
                if (part)
                    s ? c1->PSSetConstantBuffers1(i, 1, &b, &stage[s].first[i], &stage[s].count[i]) : c1->VSSetConstantBuffers1(i, 1, &b, &stage[s].first[i], &stage[s].count[i]);
                else
                    s ? c->PSSetConstantBuffers(i, 1, &b) : c->VSSetConstantBuffers(i, 1, &b);
            }
        c->VSSetSamplers(0, kSamplers, stage[0].sampler), c->PSSetSamplers(0, kSamplers, stage[1].sampler);
        c->VSSetShaderResources(0, kViews, views[0]), c->PSSetShaderResources(0, kViews, views[1]), c->GSSetShaderResources(0, kViews, views[2]);
        c->HSSetShaderResources(0, kViews, views[3]), c->DSSetShaderResources(0, kViews, views[4]), c->CSSetShaderResources(0, kViews, views[5]);
        c->RSSetState(raster), c->RSSetViewports(ports, ports ? port : nullptr), c->RSSetScissorRects(cuts, cuts ? cut : nullptr);
        c->OMSetBlendState(blend, factor, mask), c->OMSetDepthStencilState(depth, ref);
        c->SetPredication(predicate, when);
        const auto let = [](IUnknown* p) {
            if (p)
                p->Release();
        };
        let(layout), let(index), let(vs), let(hs), let(ds), let(gs), let(ps), let(raster), let(blend), let(depth), let(depthView), let(predicate);
        for (auto* p : stream)
            let(p);
        for (auto& o : of)
            for (UINT i = 0; i < o.count; ++i)
                let(o.list[i]);
        for (auto& s : stage) {
            for (auto* p : s.buffer)
                let(p);
            for (auto* p : s.sampler)
                let(p);
        }
        for (auto& s : views)
            for (auto* p : s)
                let(p);
        for (auto* p : targets)
            let(p);
        for (auto* p : open)
            let(p);
    }
    Kept(const Kept&) = delete;
    Kept& operator=(const Kept&) = delete;
};

// ---- One frame

void Set(float (&to)[4], float a, float b, float c, float d) { to[0] = a, to[1] = b, to[2] = c, to[3] = d; }
void Set(float (&to)[4], const V3& v, float d) { Set(to, v.x, v.y, v.z, d); }
float Finite(float v, float least, float most, float otherwise = 0.0f) { return std::isfinite(v) ? std::clamp(v, least, most) : otherwise; }

bool Usable(const cabin::Outside& o) { return o.view && o.right - o.left > 0.01f && o.up - o.down > 0.01f && o.u1 > o.u0 && o.v1 > o.v0; }
// Tangents to a place in the texture.
void Placing(const cabin::Outside& o, float (&place)[4], float (&part)[4]) {
    const float x = (o.u1 - o.u0) / (o.right - o.left), y = (o.v1 - o.v0) / (o.up - o.down);
    Set(place, x, o.u0 - o.left * x, -y, o.v0 + o.up * y);
    Set(part, o.u0, o.v0, o.u1, o.v1);
}
void SizeOf(ID3D11ShaderResourceView* view, float& width, float& height, bool& linear) {
    width = height = 1.0f, linear = false;
    if (!view)
        return;
    D3D11_SHADER_RESOURCE_VIEW_DESC v;
    view->GetDesc(&v);
    linear = v.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || v.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || v.Format == DXGI_FORMAT_B8G8R8X8_UNORM_SRGB ||
             v.Format == DXGI_FORMAT_R16G16B16A16_FLOAT || v.Format == DXGI_FORMAT_R11G11B10_FLOAT;
    Ptr<ID3D11Resource> r;
    Ptr<ID3D11Texture2D> t;
    view->GetResource(r.out());
    if (r && SUCCEEDED(r->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(t.out())))) {
        D3D11_TEXTURE2D_DESC d;
        t->GetDesc(&d);
        width = static_cast<float>(d.Width), height = static_cast<float>(d.Height);
    }
}

// A stick's lean: one turn about its foot, to the right and away from the player.
Q4 Leaned(const float (&lean)[2]) {
    const float r = Finite(lean[0], -0.6f, 0.6f), a = Finite(lean[1], -0.6f, 0.6f), all = std::sqrt(r * r + a * a);
    if (all < 1e-6f)
        return {};
    const float s = std::sin(all * 0.5f) / all;
    return {-a * s, 0.0f, -r * s, std::cos(all * 0.5f)};
}

struct Drawing {   // one Draw's own numbers
    using Target = cabindraw::Target;
    ID3D11DeviceContext* c;
    Kit& k;
    const cabin::Frame& f;
    const cabinhands::Bones& given;
    LookNow look{};
    ThingsNow things{};
    BonesNow stick[2]{}, toy{}, arms{};
    int marks = 0;

    template <class T>
    void Fill(const Ptr<ID3D11Buffer>& b, const T& now) { c->UpdateSubresource(b.get(), 0, nullptr, &now, 0, 0); }

    // ---- What throws a shade: round rods
    void Rod(int thing, int& n, const V3& a, const V3& b, float thick) {
        if (n >= kRods)
            return;
        const V3 d = b - a;
        Set(things.a[n], a, thick), Set(things.b[n], d, 1.0f / std::max(Dot(d, d), 1e-8f));
        ++n;
        things.rods[thing][1] = static_cast<float>(n);
    }
    void Ball(int thing, int first, int n, float further) {   // round a thing's rods, as far as their shade goes
        V3 lo{1e9f, 1e9f, 1e9f}, hi{-1e9f, -1e9f, -1e9f};
        for (int i = first; i < n; ++i)
            for (int e = 0; e < 2; ++e) {
                const V3 p = V3{things.a[i][0], things.a[i][1], things.a[i][2]} + V3{things.b[i][0], things.b[i][1], things.b[i][2]} * static_cast<float>(e);
                lo = {std::min(lo.x, p.x), std::min(lo.y, p.y), std::min(lo.z, p.z)}, hi = {std::max(hi.x, p.x), std::max(hi.y, p.y), std::max(hi.z, p.z)};
            }
        if (n <= first)
            return;
        const float reach = Long(hi - lo) * 0.5f + further;
        Set(things.ball[thing], (lo + hi) * 0.5f, reach * reach);
    }
    void Rods(int count, const Q4& toyTurn) {
        int n = 0;
        for (int t = 0; t < kThings; ++t) {
            const int first = n;
            things.rods[t][0] = things.rods[t][1] = static_cast<float>(n);
            if (t < 2) {
                if (!given.shown[t])
                    continue;
                for (const Kit::Joint& j : k.joints[t]) {
                    if (j.a >= count || j.b >= count)
                        continue;
                    const auto at = [&](int b, const V3& p) {
                        const float* m = given.m[b];
                        return V3{m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7], m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]};
                    };
                    Rod(t, n, at(j.a, j.from), at(j.b, j.to), j.thick);
                }
                Ball(t, first, n, 0.22f);
            } else if (t == 2) {
                if (!f.toyShown || !k.toy)
                    continue;
                const auto at = [&](float x, float y, float z) { return f.toy.p + Turned(toyTurn, {x, y, z}); };
                Rod(t, n, at(0, 0.006f, -0.018f), at(0, 0.006f, 0.018f), 0.034f), Rod(t, n, at(0, 0.055f, 0.020f), at(0, 0.080f, -0.035f), 0.020f);
                Ball(t, first, n, 0.12f);
            } else {
                if (!k.stick[t - 3])
                    continue;
                const Q4 lean = Leaned(f.stick[t - 3]);
                const V3 foot = cabinplaces::kStickFoot[t - 3];
                Rod(t, n, foot + Turned(lean, {0, 0.03f, 0}), foot + Turned(lean, {0, 0.13f, 0}), 0.020f);
                Ball(t, first, n, 0.12f);
            }
        }
    }

    // ---- What holds for both eyes
    void Prepare() {
        for (int s = 0; s < 2; ++s) {
            const Q4 q = Leaned(f.stick[s]);
            const V3 foot = cabinplaces::kStickFoot[s];
            Matrix(q, foot - Turned(q, foot), stick[s].m[0]), Matrix({}, {}, stick[s].m[1]);   // (the boot's foot stands still)
        }
        const Q4 q = Whole(f.toy.q);
        Matrix(q, f.toy.p, toy.m[0]);
        const int count = std::clamp(given.count, 0, cabinhands::kMostBones);
        std::memcpy(arms.m, given.m, sizeof(float) * 12 * count);
        Rods(count, q);
        // The light.
        const auto glass = [](const cabinplaces::Glass& g, float (&mid)[4], float (&size)[4]) { Set(mid, g.middle, 0.0f), Set(size, g.right, g.up, 1.0f / g.right, 1.0f / g.up); };
        glass(k.upper, look.upper, look.upperSize), glass(k.lower, look.lower, look.lowerSize);
        const float flash = Finite(f.flash, 0.0f, 1.0f), alarm = Finite(f.alarm, 0.0f, 1.0f), dim = Finite(f.dim, 0.0f, 1.0f), lit = Finite(f.light, 0.0f, 4.0f, 1.0f);
        const double seconds = std::isfinite(f.seconds) ? f.seconds : 0.0;
        const float beat = f.beat >= 0.0f ? std::min(f.beat, 1.0f) : static_cast<float>(0.5 - 0.5 * std::cos(std::fmod(seconds, 60.0) * 6.2831853 * 1.25));
        // (Turned down below kGiven only the lamps go down: what the monitors, the day and a shot throw on the steel stays, and it's they that light him.)
        const float given = std::max(lit, kGiven), white = lit / given * (1.0f - 0.92f * alarm), red = kRed * alarm * (0.30f + 0.70f * beat);
        const float lamps[3] = {white + red, white + 0.045f * red, white + 0.030f * red};
        // (What the dome lamp gives a face looking straight at it from a metre away.)
        const float dome = kDomeFace * kDomeRound * kDomeRound;
        Set(look.dome, kDome, kDomeRound), Set(look.domeLight, dome * kDomeColour[0] * lamps[0], dome * kDomeColour[1] * lamps[1], dome * kDomeColour[2] * lamps[2], 0.0f);
        Set(look.lamps, lamps[0], lamps[1], lamps[2], 0.0f);
        Set(look.monitorLight, 1.0f, 1.0f, 1.0f, 0.0f), Set(look.skyLight, 1.0f, 1.0f, 1.0f, 0.6f);
        Set(look.alarmLight, 1.6f * alarm * (0.15f + 0.85f * beat * beat), alarm * 0.02f * beat, alarm * 0.01f * beat, 0.0f);
        Set(look.lowerLight, kLowerColour[0], kLowerColour[1], kLowerColour[2], 0.0f), Set(look.room, kRoom[0] * given * lamps[0], kRoom[1] * given * lamps[1], kRoom[2] * given * lamps[2], alarm * (0.10f + 0.90f * beat * beat));
        Set(look.shot, flash * 1.6f, flash * 1.15f, flash * 0.7f, flash);
        Set(look.fade, (1.0f - dim) * (1.0f - dim), static_cast<float>(std::fmod(seconds * 337.0, 61.0)), given, static_cast<float>(std::fmod(seconds, 3600.0)));
        const float metres = Finite(f.mapMetres, 10.0f, 100000.0f, 300.0f), hull = Finite(f.hull, -100.0f, 100.0f);
        Set(look.map, std::sin(hull), std::cos(hull), 1.0f / 3.0f, Finite(f.shownRight, 0.02f, 3.0f, 0.5f));
        Set(look.airLeast, k.airLeast, 0.0f);
        const V3 wide = k.airMost - k.airLeast;
        Set(look.airOver, 1.0f / std::max(wide.x, 0.01f), 1.0f / std::max(wide.y, 0.01f), 1.0f / std::max(wide.z, 0.01f), 0.0f);
        Fill(k.look, look), Fill(k.things, things);
        Marks(metres);
    }

    // The map's marks: far things first, the enemies last, over all others.
    void Marks(float metres) {
        MarksNow now{};
        const float side = k.lower.right / k.lower.up;
        const auto put = [&](float x, float y, float turn, int kind) {
            if (marks < kMarks)
                Set(now.mark[marks++], x, y, turn, static_cast<float>(kind));
        };
        const int blips = std::clamp(f.blips, 0, cabin::kMostBlips);
        for (const int kind : {cabin::Blip::kFriend, cabin::Blip::kGoal, cabin::Blip::kSquad, cabin::Blip::kEnemy})
            for (int i = 0; i < blips; ++i) {
                const cabin::Blip& b = f.blip[i];
                if (b.kind != kind || !std::isfinite(b.right) || !std::isfinite(b.ahead) || !std::isfinite(b.heading))
                    continue;
                float x = b.right / metres, y = b.ahead / metres;
                const float over = std::max(std::fabs(x) / (side - 0.075f), std::fabs(y) / 0.925f);
                if (over > 1.0f)
                    x /= over, y /= over;
                put(x, y, b.kind == cabin::Blip::kGoal ? 0.0f : b.heading, b.kind + (b.vehicle ? 4 : 0) + (over > 1.0f ? 8 : 0));
            }
        char text[16];   // how far the outer ring is
        std::snprintf(text, sizeof(text), "%d", static_cast<int>(std::lround(metres)));
        float x = side - 0.33f;
        for (const char* t = text; *t; ++t, x += 0.052f)
            put(x, -0.88f, 0.0f, 16 + (*t - '0'));
        put(x + 0.012f, -0.88f, 0.0f, 26);
        Fill(k.marks, now);
    }

    // ---- The outside made small, and the mean colour of what the monitor shows and of the sky
    void Whole_(const Ptr<ID3D11PixelShader>& ps, ID3D11RenderTargetView* to, float width, float height, ID3D11ShaderResourceView* from) {
        const D3D11_VIEWPORT port{0, 0, width, height, 0, 1};
        ID3D11ShaderResourceView* const none[1] = {};
        c->PSSetShaderResources(0, 1, none);
        c->OMSetRenderTargets(1, &to, nullptr), c->RSSetViewports(1, &port), c->PSSetShader(ps.get(), nullptr, 0), c->PSSetShaderResources(0, 1, &from);
        c->Draw(3, 0);
        c->PSSetShaderResources(0, 1, none);
    }
    void Means() {
        const cabin::Outside& o = f.outside[0];
        if (!Usable(o)) {
            const float black[4] = {0.02f, 0.025f, 0.025f, 1.0f};
            c->ClearRenderTargetView(k.smallTo[0].get(), black), c->ClearRenderTargetView(k.meansTo.get(), black);
            k.meansFresh = true;
            return;
        }
        float w, h;
        bool linear;
        SizeOf(o.view, w, h, linear);
        c->IASetInputLayout(nullptr), c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(k.vsWhole.get(), nullptr, 0), c->OMSetDepthStencilState(k.depthOff.get(), 0), c->RSSetState(k.rasterFlat.get());
        c->OMSetBlendState(k.opaque.get(), nullptr, 0xFFFFFFFFu);
        c->PSSetConstantBuffers(3, 1, k.whole.list());
        WholeNow now{};
        Set(now.from, o.u0, o.v0, o.u1 - o.u0, o.v1 - o.v0);
        Set(now.step, (o.u1 - o.u0) / kSmallSide / 3.0f, (o.v1 - o.v0) / kSmallSide / 3.0f, linear ? 1.0f : 0.0f, 0.0f);
        Fill(k.whole, now);
        Whole_(k.psSmall, k.smallTo[0].get(), kSmallSide, kSmallSide, o.view);
        for (int i = 1; i <= kHalves; ++i) {
            Set(now.step, 2.0f / (kSmallSide >> (2 * i - 2)), 2.0f / (kSmallSide >> (2 * i - 2)), 1.0f, 0.0f);
            Fill(k.whole, now);
            Whole_(k.psHalf, k.smallTo[i].get(), static_cast<float>(kSmallSide >> (2 * i)), static_cast<float>(kSmallSide >> (2 * i)), k.smalls[i - 1].get());
        }
        // The part shown on the monitor (about), the upper third of the picture for the sky, and for the ground what lies a little under the horizon.
        const auto part = [&](float l, float r, float up, float down, float (&to)[4]) {
            const auto x = [&](float t) { return std::clamp((t - o.left) / (o.right - o.left), 0.0f, 1.0f); };
            const auto y = [&](float t) { return std::clamp((o.up - t) / (o.up - o.down), 0.0f, 1.0f); };
            Set(to, x(l), y(up), x(r), y(down));
        };
        const float mx = std::tan(Finite(f.lookRight, -1.0f, 1.0f)), my = std::tan(Finite(f.lookUp, -1.0f, 1.0f));
        const float sx = Finite(f.shownRight, 0.02f, 3.0f, 0.5f), sy = Finite(f.shownUp, 0.02f, 3.0f, 0.375f);
        const V3 level = Turned(Back(Whole(o.turn)), {0, 0, -1});   // (where the horizon is in it)
        const float hx = level.x / std::max(-level.z, 0.2f), hy = level.y / std::max(-level.z, 0.2f);
        part(mx - sx, mx + sx, my + sy, my - sy, now.region[0]), part(hx - 0.8f, hx + 0.8f, hy + 1.0f, hy + 0.12f, now.region[1]);
        part(hx - 0.9f, hx + 0.9f, hy - 0.03f, hy - 0.30f, now.region[2]);
        // It follows within a tenth of a second: a flash is seen at once, a flicker of single bright points isn't.
        const double since = f.seconds - k.was;
        // (Sky and ground far slower: they stand for all round, and mustn't flash as the sun comes into the picture.)
        const bool fresh = k.meansFresh || !(since > 0.0 && since < 1.0);
        Set(now.step, fresh ? 1.0f : static_cast<float>(1.0 - std::exp(-since / 1.2)), 0.0f, 1.0f, fresh ? 1.0f : static_cast<float>(1.0 - std::exp(-since / 0.07)));
        Fill(k.whole, now);
        c->OMSetBlendState(k.over.get(), nullptr, 0xFFFFFFFFu);
        Whole_(k.psMean, k.meansTo.get(), 3.0f, 1.0f, k.smalls[kHalves].get());
        k.meansFresh = false, k.was = f.seconds;
    }

    // ---- One eye
    EyeNow At(int e, const Target::Part& part) const {
        EyeNow now{};
        const cabin::Eye& eye = f.eye[e];
        const Q4 q = Whole(eye.pose.q);
        const V3 at = eye.pose.p - V3{Finite(f.shake[0], -0.2f, 0.2f), Finite(f.shake[1], -0.2f, 0.2f), Finite(f.shake[2], -0.2f, 0.2f)};   // (the cabin is shaken, not the head)
        const V3 x = Turned(q, {1, 0, 0}), y = Turned(q, {0, 1, 0}), z = Turned(q, {0, 0, 1});
        const float w = 1.0f / (eye.right - eye.left), h = 1.0f / (eye.up - eye.down);
        // In the eye's own axes a place is seen at x / -z, y / -z.
        const V3 cx = x * (2.0f * w) + z * ((eye.right + eye.left) * w), cy = y * (2.0f * h) + z * ((eye.up + eye.down) * h), cw = z * -1.0f;
        Set(now.clipX, cx, -Dot(cx, at)), Set(now.clipY, cy, -Dot(cy, at)), Set(now.clipW, cw, -Dot(cw, at));
        Set(now.eyeAt, at, 0.02f);
        Set(now.ray, (eye.right - eye.left) / part.width, eye.left, -(eye.up - eye.down) / part.height, eye.up);
        Rows(q, now.seen);
        // Its own picture of outside, and the left eye's, which both see on the flat screen.
        const cabin::Outside& own = Usable(f.outside[e]) ? f.outside[e] : f.outside[0];
        const cabin::Outside& left = Usable(f.outside[0]) ? f.outside[0] : own;
        const bool any = Usable(own);
        bool linear = false, other = false;
        Rows(Back(Whole(own.turn)), now.own), Rows(Back(Whole(left.turn)), now.left);
        Set(now.texels, 1, 1, 1, 1);
        if (any) {
            Placing(own, now.ownPlace, now.ownPart), Placing(left, now.leftPlace, now.leftPart);
            SizeOf(own.view, now.texels[0], now.texels[1], linear), SizeOf(left.view, now.texels[2], now.texels[3], other);
        } else {
            for (auto* p : {&now.ownPlace, &now.leftPlace})
                Set(*p, 0.5f, 0.5f, -0.5f, 0.5f);
            for (auto* p : {&now.ownPart, &now.leftPart})
                Set(*p, 0, 0, 1, 1);
        }
        // A place on the flat screen into the direction the sight has there: to the side first, then up.
        const float up = Finite(f.lookUp, -1.5f, 1.5f), right = Finite(f.lookRight, -3.2f, 3.2f);
        const Q4 yaw{0.0f, std::sin(-right * 0.5f), 0.0f, std::cos(right * 0.5f)}, pitch{std::sin(up * 0.5f), 0.0f, 0.0f, std::cos(up * 0.5f)};
        const Q4 both{yaw.w * pitch.x, yaw.y * pitch.w, -yaw.y * pitch.x, yaw.w * pitch.w};
        Rows(both, now.flat, {Finite(f.shownRight, 0.02f, 3.0f, 0.5f), Finite(f.shownUp, 0.02f, 3.0f, 0.375f), -1.0f});
        const float flat = Finite(f.flat, 0.0f, 1.0f, 1.0f);
        Set(now.blend, flat, !any || &own == &left ? 0.0f : flat * flat * (3.0f - 2.0f * flat), linear ? 1.0f : 0.0f, 0.0f);
        return now;
    }

    static bool Seen(const Run& r, const EyeNow& eye) {   // not wholly outside one side of what the eye sees
        const V3 mid = (r.least + r.most) * 0.5f, half = (r.most - r.least) * 0.5f;
        const auto outside = [&](const float (&p)[4], float sign) {   // sign * p + clipW is above 0 inside
            const float a = sign * p[0] + eye.clipW[0], b = sign * p[1] + eye.clipW[1], d = sign * p[2] + eye.clipW[2], w = sign * p[3] + eye.clipW[3];
            return a * mid.x + b * mid.y + d * mid.z + w + std::fabs(a) * half.x + std::fabs(b) * half.y + std::fabs(d) * half.z < 0.0f;
        };
        const float zero[4] = {};
        return !outside(eye.clipX, 1.0f) && !outside(eye.clipX, -1.0f) && !outside(eye.clipY, 1.0f) && !outside(eye.clipY, -1.0f) && !outside(zero, 1.0f);
    }
    bool Shaded(const V3& least, const V3& most) const {   // a moving thing's shade may fall on it
        for (const auto& b : things.ball) {
            const float x = b[0] - std::clamp(b[0], least.x, most.x), y = b[1] - std::clamp(b[1], least.y, most.y), z = b[2] - std::clamp(b[2], least.z, most.z);
            if (b[3] > 0.0f && x * x + y * y + z * z < b[3])
                return true;
        }
        return false;
    }
    void Look(const Material& m, int whose = -1) {   // a solid's textures and numbers
        const auto of = [&](int n, const Ptr<ID3D11ShaderResourceView>& other) { return m.texture[n] >= 0 ? k.textures[m.texture[n]]->get() : other.get(); };
        ID3D11ShaderResourceView* const v[7] = {of(0, k.white), of(1, k.flatNormal), of(2, k.dark), k.fine.get(), of(4, k.dark), of(5, k.white), of(6, k.white)};
        c->PSSetShaderResources(0, 7, v);
        c->PSSetConstantBuffers(2, 1, (whose >= 0 ? m.lookAs[whose] : m.look).list());
    }
    void Move(const Moving& m, const BonesNow& b, int whose) {
        if (!m)
            return;
        Fill(k.bones, b);
        const UINT stride = sizeof(cabinfile::Vertex), offset = 0;
        c->IASetVertexBuffers(0, 1, m.corners.list(), &stride, &offset), c->IASetIndexBuffer(m.indices.get(), DXGI_FORMAT_R32_UINT, 0);
        for (const Run& r : m.runs) {
            if (r.material < 0)
                continue;
            const Material& w = *k.materials[r.material];
            Look(w, whose);
            c->PSSetShader((w.inside ? k.psInsideShaded : k.psOther).get(), nullptr, 0);
            c->DrawIndexed(r.count, r.first, 0);
        }
    }

    void One(int e, const Target::Part& part) {
        const D3D11_VIEWPORT port{0, 0, static_cast<float>(part.width), static_cast<float>(part.height), 0, 1};
        const EyeNow now = At(e, part);
        Fill(k.eye, now);
        const float nothing[4] = {0.0024f * look.fade[0], 0.0028f * look.fade[0], 0.0028f * look.fade[0], 1};   // (through a slot past the last plate: dark, no hole)
        c->ClearRenderTargetView(k.colourTo.get(), nothing), c->ClearDepthStencilView(k.depthTo.get(), D3D11_CLEAR_DEPTH, 0.0f, 0);
        c->OMSetRenderTargets(1, k.colourTo.list(), k.depthTo.get()), c->RSSetViewports(1, &port), c->RSSetState(k.raster.get());
        c->OMSetBlendState(k.opaque.get(), nullptr, 0xFFFFFFFFu), c->OMSetDepthStencilState(k.depth.get(), 0);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->PSSetShaderResources(8, 1, k.means.list()), c->VSSetShaderResources(8, 1, k.means.list());

        // What is nearest first: the hands, the sticks, the toy.
        ID3D11ShaderResourceView* airs[6];
        for (int i = 0; i < 6; ++i)
            airs[i] = k.airMaps[i].get();
        c->VSSetShaderResources(0, 6, airs), c->VSSetConstantBuffers(3, 1, k.bones.list());
        c->VSSetShader(k.vsMoving.get(), nullptr, 0), c->IASetInputLayout(k.movingLayout.get());
        if (given.count > 0 && (given.shown[0] || given.shown[1]))
            Move(k.arms, arms, -1);
        for (int s = 0; s < 2; ++s)
            Move(k.stick[s], stick[s], s);
        if (f.toyShown)
            Move(k.toy, toy, -1);

        // The monitors, the lamps, the glasses.
        const cabin::Outside& own = Usable(f.outside[e]) ? f.outside[e] : f.outside[0];
        ID3D11Buffer* const streams[2] = {k.stillAt.get(), k.stillRest.get()};
        const UINT strides[2] = {sizeof(V3), sizeof(StillRest)}, offsets[2] = {};
        c->IASetVertexBuffers(0, 2, streams, strides, offsets), c->IASetIndexBuffer(k.stillIndex.get(), DXGI_FORMAT_R32_UINT, 0);
        c->VSSetShader(k.vsGlass.get(), nullptr, 0), c->IASetInputLayout(k.glassLayout.get());
        for (const Run& r : k.still) {
            if (r.kind == kSteel || r.kind == kNothing || !Seen(r, now))
                continue;
            const Material& w = *k.materials[r.material];
            ID3D11ShaderResourceView* const v[4] = {Usable(own) ? own.view : k.dark.get(), Usable(f.outside[0]) ? f.outside[0].view : Usable(own) ? own.view : k.dark.get(),
                                                    k.smalls[0].get(), w.texture[0] >= 0 ? k.textures[w.texture[0]]->get() : k.white.get()};
            c->PSSetShaderResources(0, 4, v), c->PSSetConstantBuffers(2, 1, w.look.list());
            const Ptr<ID3D11PixelShader>& ps = r.kind == kUpperGlass ? k.psUpper : r.kind == kLowerGlass ? k.psLower : r.kind == kBlock ? k.psBlock
                                               : r.kind == kEyepiece ? k.psEyepiece : r.kind == kLens ? k.psLens : k.psLamp;
            c->PSSetShader(ps.get(), nullptr, 0);
            c->DrawIndexed(r.count, r.first, 0);
        }
        // The steel.
        c->VSSetShader(k.vsStill.get(), nullptr, 0), c->IASetInputLayout(k.stillLayout.get());
        const Material* last = nullptr;
        for (const Run& r : k.still) {
            if (r.kind != kSteel || !Seen(r, now))
                continue;
            const Material& w = *k.materials[r.material];
            if (&w != last)
                Look(w), last = &w;
            c->PSSetShader((!w.inside ? k.psOther : Shaded(r.least, r.most) ? k.psInsideShaded : k.psInside).get(), nullptr, 0);
            c->DrawIndexed(r.count, r.first, 0);
        }
        // The marks on the map, over its glass, under the hands.
        if (marks) {
            c->IASetInputLayout(nullptr), c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP), c->RSSetState(k.rasterFlat.get());
            c->VSSetShader(k.vsMark.get(), nullptr, 0), c->PSSetShader(k.psMark.get(), nullptr, 0), c->VSSetConstantBuffers(3, 1, k.marks.list());
            c->OMSetBlendState(k.over.get(), nullptr, 0xFFFFFFFFu), c->OMSetDepthStencilState(k.depthRead.get(), 0);
            c->DrawInstanced(4, marks, 0, 0);
        }
        ID3D11ShaderResourceView* const none[9] = {};
        c->PSSetShaderResources(0, 9, none);
    }

    // Into the game's picture: as it is, or laid over what stands there.
    void Finish(const Target& target, const Target::Part& part, ID3D11Resource* to, UINT sub, bool copies) {
        if (k.samples > 1)
            c->ResolveSubresource(k.resolved.get(), 0, k.colour.get(), 0, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        c->OMSetRenderTargets(0, nullptr, nullptr);
        const float over = Finite(f.over, 0.0f, 1.0f);
        if (copies && over <= 0.0f) {
            const D3D11_BOX box{0, 0, 0, static_cast<UINT>(part.width), static_cast<UINT>(part.height), 1};
            c->CopySubresourceRegion(to, sub, part.x, part.y, 0, k.samples > 1 ? k.resolved.get() : k.colour.get(), 0, &box);
            return;
        }
        WholeNow now{};
        Set(now.step, static_cast<float>(part.x), static_cast<float>(part.y), target.toLinear ? 1.0f : 0.0f, 0.0f);
        Fill(k.whole, now);
        const D3D11_VIEWPORT port{static_cast<float>(part.x), static_cast<float>(part.y), static_cast<float>(part.width), static_cast<float>(part.height), 0, 1};
        const float share[4] = {1.0f - over, 1.0f - over, 1.0f - over, 1.0f - over};
        ID3D11ShaderResourceView* const none[1] = {};
        c->OMSetRenderTargets(1, &target.view, nullptr), c->RSSetViewports(1, &port), c->RSSetState(k.rasterFlat.get());
        c->OMSetBlendState((over > 0.0f ? k.part : k.opaque).get(), share, 0xFFFFFFFFu), c->OMSetDepthStencilState(k.depthOff.get(), 0);
        c->IASetInputLayout(nullptr), c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        c->VSSetShader(k.vsWhole.get(), nullptr, 0), c->PSSetShader(k.psCopy.get(), nullptr, 0);
        c->PSSetConstantBuffers(3, 1, k.whole.list()), c->PSSetShaderResources(0, 1, k.resolvedFrom.list());
        c->Draw(3, 0);
        c->PSSetShaderResources(0, 1, none), c->OMSetRenderTargets(0, nullptr, nullptr);
    }
};

}  // namespace

namespace cabindraw {

bool Make(ID3D11Device* device, const cabinfile::View& file, void (*log)(const char*)) {
    g_log = log;
    if (!device || !file.base)
        return false;
    try {
        const double from = Clock();
        g_givenUp = false;
        g_priority = GetThreadPriority(GetCurrentThread());
        cabinlight::g_threadBegins = [] { SetThreadPriority(GetCurrentThread(), g_priority); };
        cabinlight::g_givenUp = &GivenUp;
        auto k = std::make_unique<Kit>();
        device->AddRef();
        *k->device.out() = device;
        const cabinfile::Mesh* tank = file.mesh("tank");
        if (!tank || !tank->indexCount) {
            Say("cabin's picture: no tank in the file");
            return false;
        }
        double shaders = 0.0;
        if (!MakeShaders(*k) || (shaders = Clock(), !MakeStates(*k)) || !MakeMaterials(*k, file) || !MakeSmall(*k) || !MakeSteel(*k, file, *tank)) {
            Say("cabin's picture: not made");
            return false;
        }
        // What moves may be missing: then it isn't drawn.
        const double steel = Clock();
        const bool left = MakeMoving(*k, file, "stickL", 0.03f, k->stick[0]), right = MakeMoving(*k, file, "stickR", 0.03f, k->stick[1]);
        const bool toy = MakeMoving(*k, file, "toy", 0.03f, k->toy), arms = MakeMoving(*k, file, "arms", 0.05f, k->arms);
        MakeJoints(*k, file);
        if (GivenUp()) {
            Say("cabin's picture: given up");
            return false;
        }
        Say("cabin's picture: made in %.0f ms (its shaders %.0f, what moves %.0f); sticks %d %d, toy %d, arms %d", Clock() - from, shaders - from, Clock() - steel, left, right, toy, arms);
        Kit* old = nullptr;
        {
            std::lock_guard lock(g_mutex);
            old = g_kit, g_kit = k.release();
        }
        delete old;
        return true;
    } catch (const std::exception& e) {
        Say("cabin's picture: not made, %s", e.what());
    } catch (...) {
        Say("cabin's picture: not made");
    }
    return false;
}

bool Ready() {
    std::lock_guard lock(g_mutex);
    return g_kit != nullptr;
}

bool Draw(ID3D11DeviceContext* context, const cabin::Frame& frame, const cabinhands::Bones& bones, const Target& target) {
    std::lock_guard lock(g_mutex);
    if (!g_kit || !context || !target.view)
        return false;
    try {
        Kit& k = *g_kit;
        Ptr<ID3D11Device> device;
        context->GetDevice(device.out());
        if (device.get() != k.device.get())
            return false;
        // The target: a plain picture, both parts inside it.
        D3D11_RENDER_TARGET_VIEW_DESC view;
        target.view->GetDesc(&view);
        Ptr<ID3D11Resource> resource;
        Ptr<ID3D11Texture2D> texture;
        target.view->GetResource(resource.out());
        if (!resource || FAILED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(texture.out()))))
            return false;
        D3D11_TEXTURE2D_DESC d;
        texture->GetDesc(&d);
        UINT mip = 0, slice = 0;
        if (view.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2D)
            mip = view.Texture2D.MipSlice;
        else if (view.ViewDimension == D3D11_RTV_DIMENSION_TEXTURE2DARRAY)
            mip = view.Texture2DArray.MipSlice, slice = view.Texture2DArray.FirstArraySlice;
        else
            return false;
        const int width = static_cast<int>(std::max(1u, d.Width >> mip)), height = static_cast<int>(std::max(1u, d.Height >> mip));
        int most[2] = {};
        for (int e = 0; e < 2; ++e) {
            const Target::Part& p = target.eye[e];
            const cabin::Eye& eye = frame.eye[e];
            if (p.width < 8 || p.height < 8 || p.x < 0 || p.y < 0 || p.width > width || p.height > height || p.x > width - p.width || p.y > height - p.height)
                return false;
            if (!(eye.right - eye.left > 0.01f) || !(eye.up - eye.down > 0.01f) || !(eye.right - eye.left < 100.0f) || !(eye.up - eye.down < 100.0f) ||
                !std::isfinite(eye.pose.p.x + eye.pose.p.y + eye.pose.p.z))
                return false;
            most[0] = std::max(most[0], p.width), most[1] = std::max(most[1], p.height);
        }
        if (frame.over >= 1.0f)   // the full view alone: it stands there already
            return true;
        if (!MakeEye(k, most[0], most[1]))
            return false;
        const bool copies = d.Format == DXGI_FORMAT_R8G8B8A8_UNORM || d.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS;
        const Kept kept(context);
        Drawing now{context, k, frame, bones};
        ID3D11Buffer* const vsBuffers[4] = {k.eye.get(), k.look.get(), nullptr, k.bones.get()};
        ID3D11Buffer* const psBuffers[5] = {k.eye.get(), k.look.get(), nullptr, nullptr, k.things.get()};
        ID3D11SamplerState* const samplers[3] = {k.often.get(), k.smooth.get(), k.air.get()};
        context->VSSetConstantBuffers(0, 4, vsBuffers), context->PSSetConstantBuffers(0, 5, psBuffers);
        context->VSSetSamplers(0, 3, samplers), context->PSSetSamplers(0, 3, samplers);
        now.Prepare();
        now.Means();
        for (int e = 0; e < 2; ++e) {
            now.One(e, target.eye[e]);
            now.Finish(target, target.eye[e], texture.get(), D3D11CalcSubresource(mip, slice, d.MipLevels), copies);
        }
        return true;
    } catch (...) {
        return false;
    }
}

void GiveUp() { g_givenUp = true; }

void Drop() {
    Kit* old = nullptr;
    {
        std::lock_guard lock(g_mutex);
        std::swap(old, g_kit);
    }
    delete old;
}

}  // namespace cabindraw
