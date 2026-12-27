#include "tutorialdraw.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <atomic>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "gripiconart.h"

namespace {

namespace art = tutorialart;

const char kHlsl[] = R"(
cbuffer Sign : register(b0)
{
    float4 g_corners[4];
    float4 g_look;     // alpha, lit, bright, a target in linear light
    float4 g_mask;     // on, 1 / the eye's side in pixels, the eye's left
    float4 g_depthed;  // the mask's own: near, k, nearer than this is the player's
};
Texture2DArray<float4> g_layers : register(t0);
Texture2D<float> g_hands : register(t1);
SamplerState g_smooth : register(s0);

struct Between
{
    float4 position : SV_Position;
    float2 at : TEXCOORD0;
};

Between VS(uint id : SV_VertexID)
{
    Between o;
    o.position = g_corners[id];
    o.at = float2(id & 1, id >> 1);
    return o;
}

float3 Linear(float3 c) { return c <= 0.04045 ? c / 12.92 : pow(abs(c + 0.055) / 1.055, 2.4); }

float4 PS(Between i) : SV_Target
{
    float4 c = g_layers.Sample(g_smooth, float3(i.at, 0)), l = g_layers.Sample(g_smooth, float3(i.at, 1)) * g_look.y;
    c = l + c * (1.0 - l.a);
    c.rgb = lerp(c.rgb, c.a * float3(0.88, 0.96, 1.0), 0.6 * g_look.z * l.a);
    c *= g_look.x;
    if (g_mask.x > 0.5)
        c *= g_hands.SampleLevel(g_smooth, float2(i.position.x - g_mask.z, i.position.y) * g_mask.y, 0);
    if (g_look.w > 0.5)
        c.rgb = c.a > 0.0001 ? Linear(saturate(c.rgb / max(c.a, 0.0001))) * c.a : 0.0;
    return c;
}

// The mask, half the eye's side: 1 where the sign may show, 0 where the player's own hands and gun are nearer.
float PSMask(Between i) : SV_Target
{
    int2 at = int2(i.position.xy) * 2;
    float seen = 0.0;
    for (int n = 0; n < 4; ++n)
        seen += g_depthed.x / max(g_depthed.y - g_hands.Load(int3(at + int2(n & 1, n >> 1), 0)), 0.0000001) < g_depthed.z ? 0.0 : 0.25;
    return seen;
}
)";

struct Constants {
    float corners[4][4];
    float look[4], mask[4], depthed[4];
};
static_assert(sizeof(Constants) % 16 == 0);

template <typename T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// ---- What the thread makes ----
enum : int { kFree, kAsked, kMade, kNone };
struct Picture {
    int state = kFree;
    art::Icon icon;                 // (kNone: a plain word)
    std::string control, deed;
    art::Plate plate;
    ID3D11ShaderResourceView* view = nullptr;
    ULONGLONG used = 0;
};
constexpr int kPictures = 10;
std::mutex g_mutex;                         // the pictures, and the thread's start
std::condition_variable* g_wake = nullptr;  // (made once with the thread, never freed: the game ends with it waiting)
std::atomic<bool> g_compiled{false};
ID3DBlob *g_vsCode = nullptr, *g_psCode = nullptr, *g_maskCode = nullptr;
std::string g_error;
Picture g_pictures[kPictures];

bool Compile() {
    const struct {
        const char* entry;
        const char* target;
        ID3DBlob** code;
    } shaders[] = {{"VS", "vs_4_0", &g_vsCode}, {"PS", "ps_4_0", &g_psCode}, {"PSMask", "ps_4_0", &g_maskCode}};
    for (const auto& s : shaders) {
        ID3DBlob* errors = nullptr;
        const HRESULT hr = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "tutorial", nullptr, nullptr, s.entry, s.target, 0, 0, s.code, &errors);
        if (errors && FAILED(hr))
            g_error.assign(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        Let(errors);
        if (FAILED(hr)) {
            if (g_error.empty())
                g_error = "a shader didn't compile";
            return false;
        }
    }
    return true;
}

bool MakePlate(const art::Icon& icon, const std::string& control, const std::string& deed, art::Plate& out) {
    art::Cover a, b;
    const auto units = [](float u) { return static_cast<int>(std::lround(u * art::kPerUnit)); };
    if (icon.art == art::Art::kNone) {
        if (!tutorialdraw::CoverOf(control.c_str(), units(76.0f), FW_SEMIBOLD, units(5.0f), a))
            return false;
        out = art::Word(a);
        return true;
    }
    if (!tutorialdraw::CoverOf(control.c_str(), units(54.0f), FW_SEMIBOLD, units(3.0f), a) ||
        !tutorialdraw::CoverOf(deed.c_str(), units(50.0f), FW_NORMAL, units(6.0f), b))
        return false;
    out = art::Tip(icon, a, b);
    return true;
}

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    Compile();
    g_compiled.store(true, std::memory_order_release);
    std::unique_lock lock(g_mutex);
    for (;;) {
        int next = -1;
        for (int i = 0; i < kPictures && next < 0; ++i)
            if (g_pictures[i].state == kAsked)
                next = i;
        if (next < 0) {
            g_wake->wait(lock);
            continue;
        }
        const art::Icon icon = g_pictures[next].icon;
        const std::string control = g_pictures[next].control, deed = g_pictures[next].deed;
        lock.unlock();
        art::Plate plate;
        const bool made = MakePlate(icon, control, deed, plate);
        lock.lock();
        g_pictures[next].plate = std::move(plate);  // (one asked for is never given to another: Ask)
        g_pictures[next].state = made ? kMade : kNone;
    }
}

int Ask(const art::Icon& icon, const char* control, const char* deed) {
    std::lock_guard lock(g_mutex);
    int free = -1;
    for (int i = 0; i < kPictures; ++i) {
        Picture& p = g_pictures[i];
        if (p.state != kFree && p.icon.art == icon.art && p.icon.left == icon.left && p.icon.letter == icon.letter && p.icon.hold == icon.hold && p.control == control &&
            p.deed == deed) {
            p.used = GetTickCount64();
            return p.state == kMade ? i : -1;
        }
        if (p.state != kFree && p.icon.art == art::Art::kNone)
            continue;  // (a plain word keeps its place: it is to be there as the gun clicks)
        if (p.state != kAsked && (free < 0 || p.state == kFree || (g_pictures[free].state != kFree && p.used < g_pictures[free].used)))
            free = i;  // (a free one, else the one unused the longest)
    }
    if (free < 0 || !g_wake)
        return -1;
    Picture& p = g_pictures[free];
    Let(p.view);
    p = Picture{};
    p.icon = icon, p.control = control, p.deed = deed, p.state = kAsked, p.used = GetTickCount64();
    g_wake->notify_one();
    return -1;
}

// ---- What's on the card (the render thread's) ----
ID3D11Device* g_device = nullptr;  // (only compared, and used while the game draws with it: not held)
bool g_ready = false, g_failed = false;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader *g_ps = nullptr, *g_maskPs = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11BlendState *g_blend = nullptr, *g_noBlend = nullptr;
ID3D11DepthStencilState* g_depthOff = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11Buffer* g_buffer = nullptr;
struct Masked {  // each eye's, half its side
    ID3D11ShaderResourceView* view = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    UINT side = 0;
    bool made = false;  // since the last Draw
};
Masked g_masks[2];

void Drop() {
    Let(g_vs), Let(g_ps), Let(g_maskPs), Let(g_sampler), Let(g_blend), Let(g_noBlend), Let(g_depthOff), Let(g_raster), Let(g_buffer);
    for (Masked& m : g_masks) {
        Let(m.view), Let(m.target);
        m = Masked{};
    }
    std::lock_guard lock(g_mutex);
    for (Picture& p : g_pictures)
        Let(p.view);  // (its pixels are kept: made again for the next device)
    g_ready = g_failed = false;
    g_device = nullptr;
}

bool Make(ID3D11Device* device) {
    if (FAILED(device->CreateVertexShader(g_vsCode->GetBufferPointer(), g_vsCode->GetBufferSize(), nullptr, &g_vs)) ||
        FAILED(device->CreatePixelShader(g_psCode->GetBufferPointer(), g_psCode->GetBufferSize(), nullptr, &g_ps)) ||
        FAILED(device->CreatePixelShader(g_maskCode->GetBufferPointer(), g_maskCode->GetBufferSize(), nullptr, &g_maskPs)))
        return false;
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    s.MaxAnisotropy = 1, s.ComparisonFunc = D3D11_COMPARISON_NEVER, s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_BLEND_DESC b{};
    auto& t = b.RenderTarget[0];
    t.BlendEnable = TRUE;
    t.SrcBlend = D3D11_BLEND_ONE, t.DestBlend = D3D11_BLEND_INV_SRC_ALPHA, t.SrcBlendAlpha = D3D11_BLEND_ZERO, t.DestBlendAlpha = D3D11_BLEND_ONE;
    t.BlendOp = t.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    t.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    D3D11_BLEND_DESC n{};
    auto& u = n.RenderTarget[0];
    u.SrcBlend = u.SrcBlendAlpha = D3D11_BLEND_ONE, u.DestBlend = u.DestBlendAlpha = D3D11_BLEND_ZERO, u.BlendOp = u.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    u.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, d.DepthFunc = D3D11_COMPARISON_ALWAYS;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE;
    D3D11_BUFFER_DESC c{};
    c.ByteWidth = sizeof(Constants), c.Usage = D3D11_USAGE_DEFAULT, c.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(device->CreateSamplerState(&s, &g_sampler)) && SUCCEEDED(device->CreateBlendState(&b, &g_blend)) &&
           SUCCEEDED(device->CreateBlendState(&n, &g_noBlend)) && SUCCEEDED(device->CreateDepthStencilState(&d, &g_depthOff)) &&
           SUCCEEDED(device->CreateRasterizerState(&r, &g_raster)) && SUCCEEDED(device->CreateBuffer(&c, nullptr, &g_buffer));
}

// The picture's texture (held for the caller), put on the card the first time it's drawn; null: not made.
ID3D11ShaderResourceView* ViewOf(int picture) {
    if (picture < 0 || picture >= kPictures)
        return nullptr;
    std::lock_guard lock(g_mutex);
    Picture& p = g_pictures[picture];
    if (p.state != kMade)
        return nullptr;
    p.used = GetTickCount64();
    if (!p.view) {
        const auto a = gripiconart::Smaller(p.plate.layer[0], p.plate.w, p.plate.h, 4), b = gripiconart::Smaller(p.plate.layer[1], p.plate.w, p.plate.h, 4);
        D3D11_TEXTURE2D_DESC d{};
        d.Width = p.plate.w, d.Height = p.plate.h, d.MipLevels = static_cast<UINT>(a.size()), d.ArraySize = 2;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.Usage = D3D11_USAGE_IMMUTABLE, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        std::vector<D3D11_SUBRESOURCE_DATA> data;
        for (const auto* layer : {&a, &b})
            for (UINT m = 0; m < d.MipLevels; ++m)
                data.push_back({(*layer)[m].data(), static_cast<UINT>((p.plate.w >> m) * 4), 0});
        ID3D11Texture2D* texture = nullptr;
        if (SUCCEEDED(g_device->CreateTexture2D(&d, data.data(), &texture)) && texture)
            g_device->CreateShaderResourceView(texture, nullptr, &p.view);
        Let(texture);
        if (!p.view) {
            p.state = kNone;
            return nullptr;
        }
    }
    p.view->AddRef();
    return p.view;
}

// What the drawing changes of the game's state, taken as it begins and put back as it was at its end (as gripicondraw.cpp's).
struct Kept {
    static constexpr UINT kViews = 2, kPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, kTargets = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
    ID3D11DeviceContext* ctx;
    ID3D11DeviceContext1* ctx1 = nullptr;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    struct Bound {
        ID3D11Buffer* buffer = nullptr;
        UINT first = 0, count = 0;
    } bound[2];
    ID3D11ShaderResourceView* views[kViews] = {};
    ID3D11SamplerState* sampler = nullptr;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT sampleMask = 0, ref = 0, ports = kPorts, cuts = kPorts;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    D3D11_VIEWPORT port[kPorts] = {};
    D3D11_RECT cut[kPorts] = {};
    ID3D11RenderTargetView* targets[kTargets] = {};
    ID3D11DepthStencilView* dsv = nullptr;

    explicit Kept(ID3D11DeviceContext* c) : ctx(c) {
        if (FAILED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))))
            ctx1 = nullptr;
        ctx->IAGetInputLayout(&layout);
        ctx->IAGetPrimitiveTopology(&topology);
        ctx->VSGetShader(&vs, nullptr, nullptr);
        ctx->PSGetShader(&ps, nullptr, nullptr);
        ctx->GSGetShader(&gs, nullptr, nullptr);
        ctx->HSGetShader(&hs, nullptr, nullptr);
        ctx->DSGetShader(&ds, nullptr, nullptr);
        if (ctx1) {  // (a part of a buffer bound: put back as that part)
            ctx1->VSGetConstantBuffers1(0, 1, &bound[0].buffer, &bound[0].first, &bound[0].count);
            ctx1->PSGetConstantBuffers1(0, 1, &bound[1].buffer, &bound[1].first, &bound[1].count);
        } else {
            ctx->VSGetConstantBuffers(0, 1, &bound[0].buffer);
            ctx->PSGetConstantBuffers(0, 1, &bound[1].buffer);
        }
        ctx->PSGetShaderResources(0, kViews, views);
        ctx->PSGetSamplers(0, 1, &sampler);
        ctx->OMGetBlendState(&blend, factor, &sampleMask);
        ctx->OMGetDepthStencilState(&depth, &ref);
        ctx->RSGetState(&raster);
        ctx->RSGetViewports(&ports, port);
        ctx->RSGetScissorRects(&cuts, cut);
        ctx->OMGetRenderTargets(kTargets, targets, &dsv);
    }
    ~Kept() {
        ID3D11ShaderResourceView* const none[kViews] = {};
        ctx->PSSetShaderResources(0, kViews, none);
        ctx->OMSetRenderTargets(kTargets, targets, dsv);
        ctx->IASetInputLayout(layout);
        ctx->IASetPrimitiveTopology(topology);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->GSSetShader(gs, nullptr, 0);
        ctx->HSSetShader(hs, nullptr, 0);
        ctx->DSSetShader(ds, nullptr, 0);
        for (int i = 0; i < 2; ++i) {
            Bound& b = bound[i];
            bool part = false;
            if (b.buffer && ctx1) {
                D3D11_BUFFER_DESC d;
                b.buffer->GetDesc(&d);
                part = b.first != 0 || (b.count != 0 && b.count * 16 < d.ByteWidth);
            }
            if (part)
                i ? ctx1->PSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.count) : ctx1->VSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.count);
            else
                i ? ctx->PSSetConstantBuffers(0, 1, &b.buffer) : ctx->VSSetConstantBuffers(0, 1, &b.buffer);
            Let(b.buffer);
        }
        ctx->PSSetShaderResources(0, kViews, views);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->OMSetBlendState(blend, factor, sampleMask);
        ctx->OMSetDepthStencilState(depth, ref);
        ctx->RSSetState(raster);
        ctx->RSSetViewports(ports, ports ? port : nullptr);
        ctx->RSSetScissorRects(cuts, cuts ? cut : nullptr);
        Let(ctx1), Let(layout), Let(vs), Let(ps), Let(gs), Let(hs), Let(ds), Let(sampler), Let(blend), Let(depth), Let(raster), Let(dsv);
        for (auto& v : views)
            Let(v);
        for (auto& t : targets)
            Let(t);
    }
    Kept(const Kept&) = delete;
    Kept& operator=(const Kept&) = delete;
};

void Common(ID3D11DeviceContext* ctx, ID3D11PixelShader* ps, ID3D11BlendState* blend, ID3D11RenderTargetView* target) {
    ID3D11ShaderResourceView* const none[Kept::kViews] = {};
    ctx->PSSetShaderResources(0, Kept::kViews, none);
    ctx->OMSetRenderTargets(1, &target, nullptr);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->VSSetShader(g_vs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->HSSetShader(nullptr, nullptr, 0);
    ctx->DSSetShader(nullptr, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g_buffer);
    ctx->PSSetConstantBuffers(0, 1, &g_buffer);
    ctx->PSSetSamplers(0, 1, &g_sampler);
    ctx->OMSetBlendState(blend, nullptr, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(g_depthOff, 0);
    ctx->RSSetState(g_raster);
}

}  // namespace

namespace tutorialdraw {

bool CoverOf(const char* text, int high, int weight, int extra, tutorialart::Cover& cover) {
    HDC dc = CreateCompatibleDC(nullptr);
    if (!dc)
        return false;
    const wchar_t* const names[] = {weight >= FW_SEMIBOLD ? L"Bahnschrift SemiBold" : L"Bahnschrift", weight >= FW_SEMIBOLD ? L"Segoe UI Semibold" : L"Segoe UI", L"Arial"};
    HFONT font = nullptr;
    HGDIOBJ before = nullptr;
    for (int i = 0; i < 3; ++i) {
        LOGFONTW f{};
        f.lfHeight = -high, f.lfWeight = weight, f.lfQuality = ANTIALIASED_QUALITY, f.lfCharSet = DEFAULT_CHARSET;
        wcscpy_s(f.lfFaceName, names[i]);
        font = CreateFontIndirectW(&f);
        before = font ? SelectObject(dc, font) : nullptr;
        wchar_t is[LF_FACESIZE] = L"";
        GetTextFaceW(dc, LF_FACESIZE, is);
        if (i == 2 || _wcsicmp(is, names[i]) == 0)
            break;
        if (before)
            SelectObject(dc, before);
        if (font)
            DeleteObject(font);
    }
    SetTextCharacterExtra(dc, extra);
    const int length = static_cast<int>(std::strlen(text));
    SIZE size{};
    GetTextExtentPoint32A(dc, text, length, &size);
    TEXTMETRICW metrics{};
    GetTextMetricsW(dc, &metrics);
    GLYPHMETRICS capital{};
    const MAT2 same{{0, 1}, {0, 0}, {0, 0}, {0, 1}};
    const bool measured = GetGlyphOutlineW(dc, L'H', GGO_METRICS, &capital, 0, nullptr, &same) != GDI_ERROR;
    const int tall = measured ? static_cast<int>(capital.gmBlackBoxY) : high * 7 / 10;
    const int w = static_cast<int>(size.cx) + 4, h = 2 * high;
    BITMAPINFO info{};
    info.bmiHeader.biSize = sizeof(info.bmiHeader);
    info.bmiHeader.biWidth = w, info.bmiHeader.biHeight = -h, info.bmiHeader.biPlanes = 1, info.bmiHeader.biBitCount = 32;
    void* bits = nullptr;
    HBITMAP bitmap = size.cx > 0 ? CreateDIBSection(dc, &info, DIB_RGB_COLORS, &bits, nullptr, 0) : nullptr;
    if (bitmap && bits) {
        HGDIOBJ was = SelectObject(dc, bitmap);
        std::memset(bits, 0, static_cast<size_t>(w) * h * 4);
        SetBkMode(dc, TRANSPARENT);
        SetTextColor(dc, RGB(255, 255, 255));
        TextOutA(dc, 0, h / 2 + tall / 2 - metrics.tmAscent, text, length);
        GdiFlush();
        cover.w = (std::max)(1, w - extra), cover.h = h;
        cover.at.resize(static_cast<size_t>(cover.w) * h);
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < cover.w; ++x)
                cover.at[static_cast<size_t>(y) * cover.w + x] = static_cast<const uint8_t*>(bits)[(static_cast<size_t>(y) * w + x) * 4 + 1] / 255.0f;
        SelectObject(dc, was);
    }
    if (bitmap)
        DeleteObject(bitmap);
    if (before)
        SelectObject(dc, before);
    DeleteDC(dc);
    if (font)
        DeleteObject(font);
    return !cover.at.empty();
}

void Start() {
    std::lock_guard lock(g_mutex);
    if (g_wake)
        return;
    g_wake = new std::condition_variable;
    std::thread(Work).detach();
}

int Tip(const tutorialart::Icon& icon, const char* control, const char* deed) { return Ask(icon, control, deed); }
int Word(const char* text) { return Ask({}, text, ""); }

bool Box(int picture, float (&box)[4]) {
    if (picture < 0 || picture >= kPictures)
        return false;
    std::lock_guard lock(g_mutex);
    const Picture& p = g_pictures[picture];
    if (p.state != kMade)
        return false;
    const float middle = 0.5f * (p.plate.box[0] + p.plate.box[2]);
    box[0] = p.plate.box[0] - middle, box[1] = p.plate.box[1], box[2] = p.plate.box[2] - middle, box[3] = p.plate.box[3];
    return true;
}

bool Ready(ID3D11Device* device, const char** why) {
    if (why)
        *why = nullptr;
    if (!device || !g_compiled.load(std::memory_order_acquire))
        return false;
    if (g_device != device) {
        Drop();
        g_device = device;
    }
    if (!g_ready && !g_failed) {
        g_failed = !g_error.empty() || !Make(device);
        g_ready = !g_failed;
        if (g_failed && g_error.empty())
            g_error = "a shader or state of it couldn't be made";
    }
    if (why && g_failed)
        *why = g_error.c_str();
    return g_ready;
}

bool Mask(ID3D11DeviceContext* ctx, int eye, const Item* items, int count, ID3D11Texture2D* depth, float nearPlane, float k) {
    if (!g_ready || !ctx || !depth || eye < 0 || eye > 1)
        return false;
    D3D11_TEXTURE2D_DESC d;
    depth->GetDesc(&d);
    const bool wide = d.Format == DXGI_FORMAT_R32G8X24_TYPELESS, narrow = d.Format == DXGI_FORMAT_R24G8_TYPELESS, plain = d.Format == DXGI_FORMAT_R32_TYPELESS;
    if ((!wide && !narrow && !plain) || !(d.BindFlags & D3D11_BIND_SHADER_RESOURCE) || d.SampleDesc.Count != 1 || d.ArraySize != 1 || d.Width < 64)
        return false;
    Masked& m = g_masks[eye];
    const UINT side = d.Width / 2;
    if (m.side != side) {
        Let(m.view), Let(m.target);
        m.side = side;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = side, t.MipLevels = t.ArraySize = 1, t.Format = DXGI_FORMAT_R8_UNORM, t.SampleDesc.Count = 1;
        t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* texture = nullptr;
        if (SUCCEEDED(g_device->CreateTexture2D(&t, nullptr, &texture)) && texture) {
            g_device->CreateShaderResourceView(texture, nullptr, &m.view);
            g_device->CreateRenderTargetView(texture, nullptr, &m.target);
        }
        Let(texture);
    }
    if (!m.view || !m.target)
        return false;
    D3D11_SHADER_RESOURCE_VIEW_DESC v{};  // (made each time: a sign is up for seconds in a whole game, and nothing of the game's stays held)
    v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    v.Texture2D.MipLevels = 1;
    v.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : narrow ? DXGI_FORMAT_R24_UNORM_X8_TYPELESS : DXGI_FORMAT_R32_FLOAT;
    ID3D11ShaderResourceView* seen = nullptr;
    if (FAILED(g_device->CreateShaderResourceView(depth, &v, &seen)) || !seen)
        return false;
    {
        const Kept kept(ctx);
        Common(ctx, g_maskPs, g_noBlend, m.target);
        const D3D11_VIEWPORT port{0, 0, static_cast<float>(side), static_cast<float>(side), 0, 1};
        ctx->RSSetViewports(1, &port);
        ID3D11ShaderResourceView* const views[Kept::kViews] = {nullptr, seen};
        ctx->PSSetShaderResources(0, Kept::kViews, views);
        for (int i = 0; i < count; ++i) {
            if (!items[i].in[eye] || !(items[i].alpha > 0.0f))
                continue;
            Constants c{};
            std::memcpy(c.corners, items[i].corners[eye], sizeof(c.corners));
            c.depthed[0] = nearPlane, c.depthed[1] = k, c.depthed[2] = items[i].hands;
            ctx->UpdateSubresource(g_buffer, 0, nullptr, &c, 0, 0);
            ctx->Draw(4, 0);
        }
        m.made = true;
    }
    Let(seen);
    return true;
}

int Masks() { return (g_masks[0].made ? 1 : 0) + (g_masks[1].made ? 1 : 0); }

void Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count) {
    const bool masked[2] = {g_masks[0].made, g_masks[1].made};
    g_masks[0].made = g_masks[1].made = false;
    if (!g_ready || !ctx || !window || count <= 0)
        return;
    D3D11_TEXTURE2D_DESC d;
    window->GetDesc(&d);
    ID3D11RenderTargetView* target = nullptr;
    if (d.Width != 2 * d.Height || d.SampleDesc.Count != 1 || !(d.BindFlags & D3D11_BIND_RENDER_TARGET) ||
        FAILED(g_device->CreateRenderTargetView(window, nullptr, &target)) || !target)
        return;
    const bool linear = d.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    {
        const Kept kept(ctx);
        Common(ctx, g_ps, g_blend, target);
        const float side = static_cast<float>(d.Height);
        for (int i = 0; i < count; ++i) {
            const Item& item = items[i];
            ID3D11ShaderResourceView* picture = item.alpha > 0.0f ? ViewOf(item.picture) : nullptr;
            if (!picture)
                continue;
            for (int eye = 0; eye < 2; ++eye) {
                if (!item.in[eye])
                    continue;
                Constants c = {{}, {item.alpha, item.lit, item.bright, linear ? 1.0f : 0.0f}, {masked[eye] ? 1.0f : 0.0f, 1.0f / side, eye * side, 0.0f}, {}};
                std::memcpy(c.corners, item.corners[eye], sizeof(c.corners));
                ctx->UpdateSubresource(g_buffer, 0, nullptr, &c, 0, 0);
                const D3D11_VIEWPORT port{eye * side, 0, side, side, 0, 1};
                ctx->RSSetViewports(1, &port);
                ID3D11ShaderResourceView* const views[Kept::kViews] = {picture, masked[eye] ? g_masks[eye].view : nullptr};
                ctx->PSSetShaderResources(0, Kept::kViews, views);
                ctx->Draw(4, 0);
            }
            Let(picture);
        }
    }
    Let(target);
}

void Release() { Drop(); }

}  // namespace tutorialdraw
