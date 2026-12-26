#include "scenebagdraw.h"

#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>

#include "scenebag.h"

namespace {

// One triangle over the whole target. PSMask: the dark of a pixel of the eye's picture; of the depths round it the farthest, so that nothing bright stands along the bag's edge. PSLay: black, so much of it.
constexpr char kHlsl[] = R"(
cbuffer Numbers : register(b0) { float4 window; float4 up; float4 depths; float4 edge; };
Texture2D<float> depthed : register(t0);
Texture2D<float> left : register(t1);
Texture2D<float> right : register(t2);
SamplerState smooth : register(s0);
void VS(uint id : SV_VertexID, out float4 pos : SV_Position, out float2 at : AT) {
    at = float2((id << 1) & 2, id & 2);
    pos = float4(at.x * 2 - 1, 1 - at.y * 2, 0, 1);
}
float4 PSMask(float4 pos : SV_Position, float2 at : AT) : SV_Target {
    float3 look = float3((at.x * 2 - 1 + 2 * window.z) * window.x, (1 - at.y * 2 + 2 * window.w) * window.y, -1);
    float len = length(look);
    float away = 1;
    if (depths.x > 0) {
        uint w, h;
        depthed.GetDimensions(w, h);
        int2 middle = int2(at * float2(w, h));
        float most = 0;
        for (int y = -3; y <= 3; y += 3)
            for (int x = -3; x <= 3; x += 3)
                most = max(most, depthed.Load(int3(clamp(middle + int2(x, y), int2(0, 0), int2(w, h) - 1), 0)));
        away = smoothstep(NEAR_BY, FAR_OFF, depths.x / max(depths.y - most, 1e-7) * len);
    }
    float over = degrees(asin(clamp(dot(look, up.xyz) / len, -1.0, 1.0)));
    return away * smoothstep(edge.x, edge.y, over);
}
float4 PSLay(float4 pos : SV_Position, float2 at : AT) : SV_Target {
    float2 half_ = float2(at.x * 2 - (at.x < 0.5 ? 0 : 1), at.y);
    float own = at.x < 0.5 ? left.SampleLevel(smooth, half_, 0) : right.SampleLevel(smooth, half_, 0);
    return float4(0, 0, 0, at.x < 0.5 ? max(own * edge.z, depths.z) : max(own * edge.w, depths.w));
}
)";

struct Numbers {
    float window[4], up[4], depths[4], edge[4];
};

template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

ID3DBlob *g_vsCode = nullptr, *g_maskCode = nullptr, *g_layCode = nullptr;
std::string g_error;
std::atomic<bool> g_made{false};
std::atomic<bool> g_started{false};

void Work() {
    SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_BELOW_NORMAL);
    char nearBy[24], farOff[24];
    std::snprintf(nearBy, sizeof(nearBy), "%.3f", static_cast<double>(scenebag::kNear));
    std::snprintf(farOff, sizeof(farOff), "%.3f", static_cast<double>(scenebag::kFar));
    const D3D_SHADER_MACRO macros[] = {{"NEAR_BY", nearBy}, {"FAR_OFF", farOff}, {nullptr, nullptr}};
    const struct {
        const char* entry;
        const char* target;
        ID3DBlob** code;
    } shaders[] = {{"VS", "vs_4_0", &g_vsCode}, {"PSMask", "ps_4_0", &g_maskCode}, {"PSLay", "ps_4_0", &g_layCode}};
    for (const auto& s : shaders) {
        ID3DBlob* errors = nullptr;
        if (FAILED(D3DCompile(kHlsl, sizeof(kHlsl) - 1, "scenebag", macros, nullptr, s.entry, s.target, 0, 0, s.code, &errors)) && g_error.empty())
            g_error = errors ? std::string(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize()) : std::string("a shader didn't compile");
        Let(errors);
    }
    g_made.store(true, std::memory_order_release);
}

ID3D11Device* g_device = nullptr;  // (the one all of it is made with; not held)
bool g_ready = false, g_failed = false;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader *g_maskPs = nullptr, *g_layPs = nullptr;
ID3D11Buffer* g_buffer = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11BlendState *g_plain = nullptr, *g_over = nullptr;
ID3D11DepthStencilState* g_noDepth = nullptr;
struct Masked {
    ID3D11RenderTargetView* target = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    UINT side = 0;
    bool made = false;
} g_masks[2];
ID3D11Texture2D* g_depth = nullptr;  // (whose view g_depthView is; not held: compared only)
ID3D11ShaderResourceView* g_depthView = nullptr;

void Drop() {
    Let(g_vs), Let(g_maskPs), Let(g_layPs), Let(g_buffer), Let(g_sampler), Let(g_raster), Let(g_plain), Let(g_over), Let(g_noDepth), Let(g_depthView);
    for (Masked& m : g_masks) {
        Let(m.target), Let(m.view);
        m = Masked{};
    }
    g_depth = nullptr, g_device = nullptr, g_ready = g_failed = false;
}

bool Make(ID3D11Device* device) {
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = sizeof(Numbers), b.Usage = D3D11_USAGE_DEFAULT, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    D3D11_SAMPLER_DESC s{};
    s.Filter = D3D11_FILTER_MIN_MAG_LINEAR_MIP_POINT, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP, s.ComparisonFunc = D3D11_COMPARISON_NEVER, s.MaxLOD = D3D11_FLOAT32_MAX;
    D3D11_RASTERIZER_DESC r{};
    r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
    D3D11_BLEND_DESC plain{}, over{};
    plain.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    over.RenderTarget[0].BlendEnable = TRUE;
    over.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA, over.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    over.RenderTarget[0].BlendOp = over.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    over.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO, over.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    over.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    D3D11_DEPTH_STENCIL_DESC d{};
    d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    return SUCCEEDED(device->CreateVertexShader(g_vsCode->GetBufferPointer(), g_vsCode->GetBufferSize(), nullptr, &g_vs)) &&
           SUCCEEDED(device->CreatePixelShader(g_maskCode->GetBufferPointer(), g_maskCode->GetBufferSize(), nullptr, &g_maskPs)) &&
           SUCCEEDED(device->CreatePixelShader(g_layCode->GetBufferPointer(), g_layCode->GetBufferSize(), nullptr, &g_layPs)) && SUCCEEDED(device->CreateBuffer(&b, nullptr, &g_buffer)) &&
           SUCCEEDED(device->CreateSamplerState(&s, &g_sampler)) && SUCCEEDED(device->CreateRasterizerState(&r, &g_raster)) && SUCCEEDED(device->CreateBlendState(&plain, &g_plain)) &&
           SUCCEEDED(device->CreateBlendState(&over, &g_over)) && SUCCEEDED(device->CreateDepthStencilState(&d, &g_noDepth));
}

// What the two draws change, put back when it goes.
class Kept {
public:
    explicit Kept(ID3D11DeviceContext* c) : c_(c) {
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv_, &dsv_);
        c->RSGetViewports(&viewportCount_, viewports_);
        c->RSGetState(&raster_);
        c->VSGetShader(&vs_, nullptr, nullptr), c->HSGetShader(&hs_, nullptr, nullptr), c->DSGetShader(&ds_, nullptr, nullptr), c->GSGetShader(&gs_, nullptr, nullptr), c->PSGetShader(&ps_, nullptr, nullptr);
        c->IAGetInputLayout(&layout_), c->IAGetPrimitiveTopology(&topology_);
        c->PSGetShaderResources(0, kViews, views_), c->PSGetConstantBuffers(0, 1, &buffer_), c->PSGetSamplers(0, 1, &sampler_);
        c->OMGetBlendState(&blend_, factor_, &mask_), c->OMGetDepthStencilState(&depth_, &stencil_);
    }
    ~Kept() {
        c_->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv_, dsv_);
        c_->RSSetViewports(viewportCount_, viewports_);
        c_->RSSetState(raster_);
        c_->VSSetShader(vs_, nullptr, 0), c_->HSSetShader(hs_, nullptr, 0), c_->DSSetShader(ds_, nullptr, 0), c_->GSSetShader(gs_, nullptr, 0), c_->PSSetShader(ps_, nullptr, 0);
        c_->IASetInputLayout(layout_), c_->IASetPrimitiveTopology(topology_);
        c_->PSSetShaderResources(0, kViews, views_), c_->PSSetConstantBuffers(0, 1, &buffer_), c_->PSSetSamplers(0, 1, &sampler_);
        c_->OMSetBlendState(blend_, factor_, mask_), c_->OMSetDepthStencilState(depth_, stencil_);
        for (auto*& r : rtv_)
            Let(r);
        for (auto*& v : views_)
            Let(v);
        Let(dsv_), Let(raster_), Let(vs_), Let(hs_), Let(ds_), Let(gs_), Let(ps_), Let(layout_), Let(buffer_), Let(sampler_), Let(blend_), Let(depth_);
    }
    Kept(const Kept&) = delete;
    Kept& operator=(const Kept&) = delete;
    static constexpr UINT kViews = 3;

private:
    ID3D11DeviceContext* c_;
    ID3D11RenderTargetView* rtv_[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv_ = nullptr;
    D3D11_VIEWPORT viewports_[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT viewportCount_ = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11RasterizerState* raster_ = nullptr;
    ID3D11VertexShader* vs_ = nullptr;
    ID3D11HullShader* hs_ = nullptr;
    ID3D11DomainShader* ds_ = nullptr;
    ID3D11GeometryShader* gs_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;
    ID3D11InputLayout* layout_ = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology_ = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11ShaderResourceView* views_[kViews] = {};
    ID3D11Buffer* buffer_ = nullptr;
    ID3D11SamplerState* sampler_ = nullptr;
    ID3D11BlendState* blend_ = nullptr;
    FLOAT factor_[4] = {};
    UINT mask_ = 0;
    ID3D11DepthStencilState* depth_ = nullptr;
    UINT stencil_ = 0;
};

void Triangle(ID3D11DeviceContext* ctx, ID3D11PixelShader* ps, ID3D11BlendState* blend, ID3D11RenderTargetView* target, float width, float height, const Numbers& n) {
    ctx->UpdateSubresource(g_buffer, 0, nullptr, &n, 0, 0);
    ctx->HSSetShader(nullptr, nullptr, 0), ctx->DSSetShader(nullptr, nullptr, 0), ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->VSSetShader(g_vs, nullptr, 0), ctx->PSSetShader(ps, nullptr, 0);
    ctx->IASetInputLayout(nullptr), ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->PSSetConstantBuffers(0, 1, &g_buffer), ctx->PSSetSamplers(0, 1, &g_sampler);
    const FLOAT none[4] = {};
    ctx->OMSetBlendState(blend, none, 0xFFFFFFFF), ctx->OMSetDepthStencilState(g_noDepth, 0), ctx->RSSetState(g_raster);
    const D3D11_VIEWPORT port{0.0f, 0.0f, width, height, 0.0f, 1.0f};
    ctx->RSSetViewports(1, &port);
    ctx->OMSetRenderTargets(1, &target, nullptr);
    ctx->Draw(3, 0);
}

// The depth to be read: its view made once. Null: not one that can be.
ID3D11ShaderResourceView* DepthView(ID3D11Texture2D* depth) {
    D3D11_TEXTURE2D_DESC d;
    depth->GetDesc(&d);
    const bool wide = d.Format == DXGI_FORMAT_R32G8X24_TYPELESS, narrow = d.Format == DXGI_FORMAT_R24G8_TYPELESS, plain = d.Format == DXGI_FORMAT_R32_TYPELESS;
    if ((!wide && !narrow && !plain) || !(d.BindFlags & D3D11_BIND_SHADER_RESOURCE) || d.SampleDesc.Count != 1 || d.ArraySize != 1)
        return nullptr;
    if (g_depth != depth || !g_depthView) {
        Let(g_depthView);
        g_depth = nullptr;
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        v.Texture2D.MipLevels = 1;
        v.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : narrow ? DXGI_FORMAT_R24_UNORM_X8_TYPELESS : DXGI_FORMAT_R32_FLOAT;
        if (FAILED(g_device->CreateShaderResourceView(depth, &v, &g_depthView)))
            g_depthView = nullptr;
        g_depth = depth;
    }
    return g_depthView;
}

}  // namespace

namespace scenebagdraw {

void Start() {
    if (!g_started.exchange(true))
        std::thread(Work).detach();
}

bool Ready(ID3D11Device* device, const char** why) {
    if (why)
        *why = nullptr;
    if (!device || !g_made.load(std::memory_order_acquire))
        return false;
    if (g_device != device) {
        Drop();
        g_device = device;
    }
    if (!g_ready && !g_failed) {
        g_failed = !g_error.empty() || !Make(device);
        g_ready = !g_failed;
        if (g_failed && g_error.empty())
            g_error = "a shader or a state of it couldn't be made";
    }
    if (why && g_failed)
        *why = g_error.c_str();
    return g_ready;
}

bool Mask(ID3D11DeviceContext* ctx, int eye, const Eye& e, ID3D11Texture2D* depth) {
    if (!g_ready || !ctx || eye < 0 || eye > 1)
        return false;
    ID3D11ShaderResourceView* const read = depth && e.near_ > 0.0f ? DepthView(depth) : nullptr;
    UINT side = 1024;
    if (read) {
        D3D11_TEXTURE2D_DESC d;
        depth->GetDesc(&d);
        side = (std::max)(d.Width / 2, 64u);
    }
    Masked& m = g_masks[eye];
    if (m.side != side) {
        Let(m.view), Let(m.target);
        m = Masked{};
        m.side = side;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = side, t.MipLevels = t.ArraySize = 1, t.Format = DXGI_FORMAT_R8_UNORM, t.SampleDesc.Count = 1, t.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
        ID3D11Texture2D* texture = nullptr;
        if (SUCCEEDED(g_device->CreateTexture2D(&t, nullptr, &texture)) && texture) {
            g_device->CreateShaderResourceView(texture, nullptr, &m.view);
            g_device->CreateRenderTargetView(texture, nullptr, &m.target);
        }
        Let(texture);
    }
    if (!m.view || !m.target)
        return false;
    const Kept kept(ctx);
    Numbers n{};
    n.window[0] = e.window[0], n.window[1] = e.window[1], n.window[2] = e.off[0], n.window[3] = e.off[1];
    n.up[0] = e.up[0], n.up[1] = e.up[1], n.up[2] = e.up[2];
    n.depths[0] = read ? e.near_ : 0.0f, n.depths[1] = e.k;
    n.edge[0] = e.cut - scenebag::kSoft, n.edge[1] = e.cut + scenebag::kSoft;
    ID3D11ShaderResourceView* const views[Kept::kViews] = {read, nullptr, nullptr};
    ID3D11RenderTargetView* const nothing = nullptr;
    ctx->OMSetRenderTargets(1, &nothing, nullptr);  // (the depth may still be bound as the target's)
    ctx->PSSetShaderResources(0, Kept::kViews, views);
    Triangle(ctx, g_maskPs, g_plain, m.target, static_cast<float>(side), static_cast<float>(side), n);
    ID3D11ShaderResourceView* const none[Kept::kViews] = {};
    ctx->PSSetShaderResources(0, Kept::kViews, none);
    m.made = true;
    return true;
}

bool Lay(ID3D11DeviceContext* ctx, bool whole, int halves) {
    const bool now[2] = {(halves & 1) != 0, (halves & 2) != 0};
    if (!g_ready || !ctx || !(whole || (now[0] && g_masks[0].made) || (now[1] && g_masks[1].made)))
        return false;
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return false;
    ID3D11Resource* resource = nullptr;
    ID3D11Texture2D* window = nullptr;
    target->GetResource(&resource);
    D3D11_TEXTURE2D_DESC d{};
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&window))) && window)
        window->GetDesc(&d);
    const bool two = d.Height > 0 && d.Width == 2 * d.Height && d.SampleDesc.Count == 1;
    if (two) {
        const Kept kept(ctx);
        Numbers n{};
        for (int e = 0; e < 2; ++e)
            n.edge[2 + e] = now[e] && g_masks[e].made ? 1.0f : 0.0f, n.depths[2 + e] = now[e] && whole && !g_masks[e].made ? 1.0f : 0.0f;
        ID3D11ShaderResourceView* const views[Kept::kViews] = {nullptr, g_masks[0].view, g_masks[1].view};
        ctx->PSSetShaderResources(0, Kept::kViews, views);
        Triangle(ctx, g_layPs, g_over, target, static_cast<float>(d.Width), static_cast<float>(d.Height), n);
        ID3D11ShaderResourceView* const none[Kept::kViews] = {};
        ctx->PSSetShaderResources(0, Kept::kViews, none);
    }
    for (int e = 0; e < 2; ++e)
        g_masks[e].made = g_masks[e].made && !now[e];
    Let(window), Let(resource), Let(target);
    return two;
}

void ForgetDepth() {
    Let(g_depthView);
    g_depth = nullptr;
}

void Release() { Drop(); }

}  // namespace scenebagdraw
