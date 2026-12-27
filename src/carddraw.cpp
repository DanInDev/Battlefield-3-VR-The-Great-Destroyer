#include "carddraw.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <atomic>
#include <condition_variable>
#include <cstring>
#include <mutex>
#include <new>
#include <string>
#include <thread>
#include <vector>

#include "cardtext.h"

namespace {

using cardart::kMostSprites;

const char kHlsl[] = R"(
struct Sprite
{
    float4 back;   // the picture's turn undone: x = b0 u + b1 v, y = b2 u + b3 v
    float4 place;  // its pivot, and where the pivot stands
    float4 look;   // layer, alpha, brighter, how far swept (under 0: whole)
};
cbuffer Card : register(b0)
{
    float4 g_corners[4];
    float4 g_canvas;  // left, top, wide, high
    float4 g_look;    // alpha, a target in linear light, how many sprites
    Sprite g_sprites[10];
};
Texture2DArray<float4> g_layers : register(t0);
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
    o.at = g_canvas.xy + g_canvas.zw * float2(id & 1, id >> 1);
    return o;
}

float3 Linear(float3 c) { return c <= 0.04045 ? c / 12.92 : pow(abs(c + 0.055) / 1.055, 2.4); }

float4 PS(Between i) : SV_Target
{
    float2 across = ddx(i.at), down = ddy(i.at);
    float turn = atan2(i.at.x, -i.at.y) / 6.2831853;
    turn += turn < 0.0 ? 1.0 : 0.0;
    float4 c = 0.0;
    int count = (int)g_look.z;
    [loop] for (int n = 0; n < count; ++n)
    {
        Sprite s = g_sprites[n];
        float2x2 back = float2x2(s.back.xy, s.back.zw);
        float2 at = (s.place.xy + mul(back, i.at - s.place.zw) - g_canvas.xy) / g_canvas.zw;
        float4 l = g_layers.SampleGrad(g_smooth, float3(at, s.look.x), mul(back, across) / g_canvas.zw, mul(back, down) / g_canvas.zw);
        float k = all(at == saturate(at)) ? s.look.y : 0.0;
        if (s.look.w >= 0.0)
            k *= saturate((s.look.w - turn) * 180.0 + 0.5);
        l.rgb = lerp(l.rgb, l.a * float3(0.94, 0.98, 1.0), 0.6 * s.look.z);
        c = l * k + c * (1.0 - l.a * k);
    }
    if (g_look.y > 0.5)
        c.rgb = c.a > 0.0001 ? Linear(saturate(c.rgb / max(c.a, 0.0001))) * c.a : 0.0;
    return c * g_look.x;
}
)";

struct Constants {
    float corners[4][4];
    float canvas[4], look[4];
    struct {
        float back[4], place[4], look[4];
    } sprites[kMostSprites];
};
static_assert(sizeof(Constants) % 16 == 0 && kMostSprites == 10);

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
    cardkeys::Family family = cardkeys::Family::kPlain;
    cardshow::Act act = cardshow::Act::kNone;
    std::string words;
    cardkeys::Key key;
    cardart::Spot spot;
    int side = 0, w = 0, h = 0;
    float took = 0.0f;
    std::vector<std::vector<std::vector<uint8_t>>> layer;  // each with its smaller copies; let go of once it's on the card
    size_t up = 0;                                         // so many of them are
    ID3D11Texture2D* texture = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    ULONGLONG used = 0;
};
constexpr int kPictures = 4;
std::mutex g_mutex;                         // the pictures, and the thread's start
std::condition_variable* g_wake = nullptr;  // (made once with the thread, never freed: the game ends with it waiting)
std::atomic<bool> g_compiled{false};
ID3DBlob *g_vsCode = nullptr, *g_psCode = nullptr;
std::string g_error;
Picture g_pictures[kPictures];

bool Compile() {
    const struct {
        const char* entry;
        const char* target;
        ID3DBlob** code;
    } shaders[] = {{"VS", "vs_4_0", &g_vsCode}, {"PS", "ps_4_0", &g_psCode}};
    for (const auto& s : shaders) {
        ID3DBlob* errors = nullptr;
        const HRESULT hr = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "cards", nullptr, nullptr, s.entry, s.target, 0, 0, s.code, &errors);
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

// Everything of one card. False: no such button, no words' font, or no memory for it (a 32-bit game's room is small: never its crash).
bool MakePicture(Picture& p) {
    try {
        static const cardart::Alike s_alike(cardart::kPerUnit);
        p.key = cardkeys::KeyOf(p.family, p.act);
        p.side = cardkeys::SideOf(p.words.c_str());
        cardart::Text text;
        if (p.key.part == cardkeys::Part::kNone || (!cardtext::Make(p.key.name, p.words.c_str(), cardart::kPerUnit, text) && text.lines == 0))
            return false;
        cardart::Art art = cardart::Paint(p.family, p.key, p.side, text, cardart::kPerUnit, s_alike);
        p.spot = art.spot, p.w = art.f.w, p.h = art.f.h;
        for (gripiconart::Picture& l : art.layer)
            p.layer.push_back(gripiconart::Smaller(cardart::Bytes(art.f, l), p.w, p.h, 4));
        return true;
    } catch (const std::bad_alloc&) {
        p.layer.clear();
        return false;
    }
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
        Picture p;
        p.family = g_pictures[next].family, p.act = g_pictures[next].act, p.words = g_pictures[next].words;
        lock.unlock();
        const ULONGLONG from = GetTickCount64();
        const bool made = MakePicture(p);
        p.took = static_cast<float>(GetTickCount64() - from) / 1000.0f;
        lock.lock();
        p.state = made ? kMade : kNone;
        p.used = GetTickCount64();
        g_pictures[next] = std::move(p);  // (one asked for is never given to another: Ask)
    }
}

// ---- What's on the card (the render thread's) ----
ID3D11Device* g_device = nullptr;  // (only compared, and used while the game draws with it: not held)
bool g_ready = false, g_failed = false;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11BlendState* g_blend = nullptr;
ID3D11DepthStencilState* g_depthOff = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11Buffer* g_buffer = nullptr;

void Drop() {
    Let(g_vs), Let(g_ps), Let(g_sampler), Let(g_blend), Let(g_depthOff), Let(g_raster), Let(g_buffer);
    std::lock_guard lock(g_mutex);
    for (Picture& p : g_pictures) {
        Let(p.view), Let(p.texture);
        if (p.up)
            p = Picture{};  // (its pixels went onto the old device: painted again when it's asked for)
    }
    g_ready = g_failed = false;
    g_device = nullptr;
}

bool Make(ID3D11Device* device) {
    if (FAILED(device->CreateVertexShader(g_vsCode->GetBufferPointer(), g_vsCode->GetBufferSize(), nullptr, &g_vs)) ||
        FAILED(device->CreatePixelShader(g_psCode->GetBufferPointer(), g_psCode->GetBufferSize(), nullptr, &g_ps)))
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
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, d.DepthFunc = D3D11_COMPARISON_ALWAYS;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE;
    D3D11_BUFFER_DESC c{};
    c.ByteWidth = sizeof(Constants), c.Usage = D3D11_USAGE_DEFAULT, c.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    return SUCCEEDED(device->CreateSamplerState(&s, &g_sampler)) && SUCCEEDED(device->CreateBlendState(&b, &g_blend)) &&
           SUCCEEDED(device->CreateDepthStencilState(&d, &g_depthOff)) && SUCCEEDED(device->CreateRasterizerState(&r, &g_raster)) &&
           SUCCEEDED(device->CreateBuffer(&c, nullptr, &g_buffer));
}

// The picture's texture (held for the caller), null: not all of it on the card.
ID3D11ShaderResourceView* ViewOf(int picture) {
    if (picture < 0 || picture >= kPictures)
        return nullptr;
    std::lock_guard lock(g_mutex);
    Picture& p = g_pictures[picture];
    if (p.state != kMade || p.up < cardart::kLayers || !p.view)
        return nullptr;
    p.used = GetTickCount64();
    p.view->AddRef();
    return p.view;
}

// What the drawing changes of the game's state, taken as it begins and put back as it was at its end (as gripicondraw.cpp's and tutorialdraw.cpp's).
struct Kept {
    static constexpr UINT kViews = 1, kPorts = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE, kTargets = D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT;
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

}  // namespace

namespace carddraw {

void Start() {
    std::lock_guard lock(g_mutex);
    if (g_wake)
        return;
    g_wake = new std::condition_variable;
    std::thread(Work).detach();
}

int Ask(cardkeys::Family family, cardshow::Act act, const char* words) {
    std::lock_guard lock(g_mutex);
    const ULONGLONG now = GetTickCount64();
    int free = -1;
    for (int i = 0; i < kPictures; ++i) {
        Picture& p = g_pictures[i];
        if (p.state != kFree && p.family == family && p.act == act && p.words == words) {
            p.used = now;
            return p.state == kMade ? i : p.state == kNone ? -2 : -1;
        }
        // (A free one, else the one unused the longest; never one being painted, nor one drawn a moment ago: it may be fading out.)
        const auto better = [&](const Picture& a, const Picture& b) { return (a.state == kFree) != (b.state == kFree) ? a.state == kFree : a.used < b.used; };
        if (p.state != kAsked && (p.state == kFree || p.state == kNone || now - p.used > 500) && (free < 0 || better(p, g_pictures[free])))
            free = i;
    }
    if (free < 0 || !g_wake)
        return -1;
    Picture& p = g_pictures[free];
    Let(p.view), Let(p.texture);
    p = Picture{};
    p.family = family, p.act = act, p.words = words, p.state = kAsked, p.used = now;
    g_wake->notify_one();
    return -1;
}

bool Prepare(ID3D11DeviceContext* ctx, int picture) {
    if (picture < 0 || picture >= kPictures || !g_ready || !ctx)
        return false;
    std::lock_guard lock(g_mutex);
    Picture& p = g_pictures[picture];
    if (p.state != kMade)
        return false;
    if (p.up >= cardart::kLayers)
        return true;
    if (!p.texture) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = p.w, d.Height = p.h, d.MipLevels = static_cast<UINT>(p.layer[0].size()), d.ArraySize = cardart::kLayers;
        d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.Usage = D3D11_USAGE_DEFAULT, d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(g_device->CreateTexture2D(&d, nullptr, &p.texture)) || !p.texture || FAILED(g_device->CreateShaderResourceView(p.texture, nullptr, &p.view))) {
            Let(p.texture);
            p.layer.clear();
            p.state = kNone;
            return false;
        }
        return false;
    }
    const auto& l = p.layer[p.up];
    const UINT mips = static_cast<UINT>(l.size());
    for (UINT m = 0; m < mips; ++m)
        ctx->UpdateSubresource(p.texture, D3D11CalcSubresource(m, static_cast<UINT>(p.up), mips), nullptr, l[m].data(), static_cast<UINT>((p.w >> m) * 4), 0);
    std::vector<std::vector<uint8_t>>().swap(p.layer[p.up]);
    ++p.up;
    return p.up >= cardart::kLayers;
}

bool About(int picture, cardkeys::Key& key, cardart::Spot& spot, int& side) {
    if (picture < 0 || picture >= kPictures)
        return false;
    std::lock_guard lock(g_mutex);
    const Picture& p = g_pictures[picture];
    if (p.state != kMade)
        return false;
    key = p.key, spot = p.spot, side = p.side;
    return true;
}

float PaintedIn(int picture) {
    if (picture < 0 || picture >= kPictures)
        return 0.0f;
    std::lock_guard lock(g_mutex);
    return g_pictures[picture].took;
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

bool Draw(ID3D11DeviceContext* ctx, ID3D11Texture2D* window, const Item* items, int count) {
    if (!g_ready || !ctx || !window || count <= 0)
        return false;
    D3D11_TEXTURE2D_DESC d;
    window->GetDesc(&d);
    ID3D11RenderTargetView* target = nullptr;
    if (d.Width != 2 * d.Height || d.SampleDesc.Count != 1 || !(d.BindFlags & D3D11_BIND_RENDER_TARGET) ||
        FAILED(g_device->CreateRenderTargetView(window, nullptr, &target)) || !target)
        return false;
    bool drawn = false;
    const bool linear = d.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB || d.Format == DXGI_FORMAT_R16G16B16A16_FLOAT;
    {
        const Kept kept(ctx);
        ID3D11ShaderResourceView* const none[Kept::kViews] = {};
        ctx->PSSetShaderResources(0, Kept::kViews, none);
        ctx->OMSetRenderTargets(1, &target, nullptr);
        ctx->IASetInputLayout(nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        ctx->VSSetShader(g_vs, nullptr, 0);
        ctx->PSSetShader(g_ps, nullptr, 0);
        ctx->GSSetShader(nullptr, nullptr, 0);
        ctx->HSSetShader(nullptr, nullptr, 0);
        ctx->DSSetShader(nullptr, nullptr, 0);
        ctx->VSSetConstantBuffers(0, 1, &g_buffer);
        ctx->PSSetConstantBuffers(0, 1, &g_buffer);
        ctx->PSSetSamplers(0, 1, &g_sampler);
        ctx->OMSetBlendState(g_blend, nullptr, 0xFFFFFFFF);
        ctx->OMSetDepthStencilState(g_depthOff, 0);
        ctx->RSSetState(g_raster);
        const float side = static_cast<float>(d.Height);
        for (int i = 0; i < count; ++i) {
            const Item& item = items[i];
            ID3D11ShaderResourceView* picture = item.alpha > 0.0f ? ViewOf(item.picture) : nullptr;
            if (!picture)
                continue;
            Constants c{};
            float box[4];
            cardart::Box(box);
            c.canvas[0] = box[0], c.canvas[1] = box[1], c.canvas[2] = box[2] - box[0], c.canvas[3] = box[3] - box[1];
            c.look[0] = item.alpha, c.look[1] = linear ? 1.0f : 0.0f, c.look[2] = static_cast<float>(item.sprites.count);
            for (int n = 0; n < item.sprites.count; ++n) {
                const cardart::Sprite& s = item.sprites.s[n];
                const float det = s.m[0] * s.m[3] - s.m[1] * s.m[2];
                auto& to = c.sprites[n];
                if (!(std::fabs(det) > 1e-6f))
                    continue;
                to.back[0] = s.m[3] / det, to.back[1] = -s.m[1] / det, to.back[2] = -s.m[2] / det, to.back[3] = s.m[0] / det;
                to.place[0] = s.pivot[0], to.place[1] = s.pivot[1], to.place[2] = s.at[0], to.place[3] = s.at[1];
                to.look[0] = static_cast<float>(s.layer), to.look[1] = s.alpha, to.look[2] = s.white, to.look[3] = s.sweep;
            }
            ctx->PSSetShaderResources(0, 1, &picture);
            for (int eye = 0; eye < 2; ++eye) {
                if (!item.in[eye])
                    continue;
                std::memcpy(c.corners, item.corners[eye], sizeof(c.corners));
                ctx->UpdateSubresource(g_buffer, 0, nullptr, &c, 0, 0);
                const D3D11_VIEWPORT port{eye * side, 0, side, side, 0, 1};
                ctx->RSSetViewports(1, &port);
                ctx->Draw(4, 0);
                drawn = true;
            }
            Let(picture);
        }
    }
    Let(target);
    return drawn;
}

void Release() { Drop(); }

}  // namespace carddraw
