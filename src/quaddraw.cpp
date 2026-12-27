#include "quaddraw.h"

#include <windows.h>
#include <d3dcompiler.h>

#include <cstring>

namespace quaddraw {
namespace {

using menulaser::Vec;

const char kHlsl[] = R"(
cbuffer Quad : register(b0) { float4 corner[4]; float4 part; float4 look; };
Texture2D<float4> picture : register(t0);
SamplerState smooth : register(s0);
struct Between { float4 position : SV_Position; float2 at : TEXCOORD0; };
Between VS(uint id : SV_VertexID)
{
    Between o;
    o.position = corner[id];
    o.at = float2((id & 1) ? part.z : part.x, (id & 2) ? part.w : part.y);
    return o;
}
float4 PS(Between i) : SV_Target
{
    float4 c = picture.Sample(smooth, i.at);
    return look.x > 0.5 ? float4(c.rgb, 1.0) : c;
}
)";

struct Constants {
    float corner[4][4];
    float part[4];
    float look[4];
};

ID3D11Device* g_madeOn = nullptr;
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11Buffer* g_cb = nullptr;
ID3D11SamplerState* g_smooth = nullptr;
ID3D11BlendState* g_blend = nullptr;
ID3D11DepthStencilState* g_depth = nullptr;
ID3D11RasterizerState* g_raster = nullptr;

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

ID3DBlob* Compile(const char* entry, const char* profile) {
    ID3DBlob *code = nullptr, *errors = nullptr;
    D3DCompile(kHlsl, sizeof(kHlsl) - 1, "quaddraw", nullptr, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors);
    Drop(errors);
    return code;
}

bool Make(ID3D11Device* d) {
    if (g_madeOn == d)
        return g_raster != nullptr;
    Drop(g_vs), Drop(g_ps), Drop(g_cb), Drop(g_smooth), Drop(g_blend), Drop(g_depth), Drop(g_raster);
    g_madeOn = d;  // (one try a device)
    ID3DBlob *vs = Compile("VS", "vs_4_0"), *ps = Compile("PS", "ps_4_0");
    bool ok = vs && ps && SUCCEEDED(d->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_vs)) &&
              SUCCEEDED(d->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_ps));
    Drop(vs), Drop(ps);
    D3D11_BUFFER_DESC bd{sizeof(Constants), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    ok = ok && SUCCEEDED(d->CreateBuffer(&bd, nullptr, &g_cb));
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    ok = ok && SUCCEEDED(d->CreateSamplerState(&sd, &g_smooth));
    D3D11_BLEND_DESC blend{};
    blend.RenderTarget[0].BlendEnable = TRUE;
    blend.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
    blend.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    blend.RenderTarget[0].BlendOp = blend.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    blend.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    blend.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    blend.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ok = ok && SUCCEEDED(d->CreateBlendState(&blend, &g_blend));
    D3D11_DEPTH_STENCIL_DESC dd{};
    ok = ok && SUCCEEDED(d->CreateDepthStencilState(&dd, &g_depth));
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    ok = ok && SUCCEEDED(d->CreateRasterizerState(&rd, &g_raster));
    if (!ok)
        Drop(g_raster);
    return ok;
}

// What the draws change, put back: this runs inside the game's Present.
struct Saved {
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    D3D11_VIEWPORT ports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT portCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11VertexShader* vs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11ShaderResourceView* srv = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11Buffer* cb = nullptr;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0, stencil = 0;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    ID3D11DeviceContext* c;
    explicit Saved(ID3D11DeviceContext* context) : c(context) {
        c->OMGetRenderTargets(1, &rtv, &dsv);
        c->RSGetViewports(&portCount, ports);
        c->VSGetShader(&vs, nullptr, nullptr);
        c->HSGetShader(&hs, nullptr, nullptr);
        c->DSGetShader(&ds, nullptr, nullptr);
        c->GSGetShader(&gs, nullptr, nullptr);
        c->PSGetShader(&ps, nullptr, nullptr);
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->PSGetShaderResources(0, 1, &srv);
        c->PSGetSamplers(0, 1, &sampler);
        c->VSGetConstantBuffers(0, 1, &cb);
        c->OMGetBlendState(&blend, factor, &mask);
        c->OMGetDepthStencilState(&depth, &stencil);
        c->RSGetState(&raster);
        psb = nullptr;
        c->PSGetConstantBuffers(0, 1, &psb);
    }
    ID3D11Buffer* psb;
    ~Saved() {
        c->OMSetRenderTargets(1, &rtv, dsv);
        c->RSSetViewports(portCount, ports);
        c->VSSetShader(vs, nullptr, 0);
        c->HSSetShader(hs, nullptr, 0);
        c->DSSetShader(ds, nullptr, 0);
        c->GSSetShader(gs, nullptr, 0);
        c->PSSetShader(ps, nullptr, 0);
        c->IASetInputLayout(layout);
        c->IASetPrimitiveTopology(topology);
        c->PSSetShaderResources(0, 1, &srv);
        c->PSSetSamplers(0, 1, &sampler);
        c->VSSetConstantBuffers(0, 1, &cb);
        c->PSSetConstantBuffers(0, 1, &psb);
        c->OMSetBlendState(blend, factor, mask);
        c->OMSetDepthStencilState(depth, stencil);
        c->RSSetState(raster);
        Drop(rtv), Drop(dsv), Drop(vs), Drop(hs), Drop(ds), Drop(gs), Drop(ps), Drop(layout), Drop(srv), Drop(sampler), Drop(cb), Drop(psb), Drop(blend);
        Drop(depth), Drop(raster);
    }
};

void Clip(const Eye& e, const Vec& p, float out[4]) {
    const menulaser::Turn back{-e.turn.x, -e.turn.y, -e.turn.z, e.turn.w};
    const Vec v = menulaser::Rotate(back, p - e.at);
    const float w = -v.z;
    out[0] = (2.0f * v.x - (e.right + e.left) * w) / (e.right - e.left);
    out[1] = (2.0f * v.y - (e.up + e.down) * w) / (e.up - e.down);
    out[2] = w - 0.02f;  // (nothing nearer than 2 cm)
    out[3] = w;
}

struct Pass {
    ID3D11DeviceContext* c = nullptr;
    ID3D11RenderTargetView* to = nullptr;
    bool Begin(ID3D11Device* device, ID3D11Texture2D* target) {
        if (!device || !target || !Make(device) || FAILED(device->CreateRenderTargetView(target, nullptr, &to)))
            return false;
        device->GetImmediateContext(&c);
        return true;
    }
    void Set() {
        c->OMSetRenderTargets(1, &to, nullptr);
        c->VSSetShader(g_vs, nullptr, 0);
        c->HSSetShader(nullptr, nullptr, 0);
        c->DSSetShader(nullptr, nullptr, 0);
        c->GSSetShader(nullptr, nullptr, 0);
        c->PSSetShader(g_ps, nullptr, 0);
        c->IASetInputLayout(nullptr);
        c->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
        c->PSSetSamplers(0, 1, &g_smooth);
        c->VSSetConstantBuffers(0, 1, &g_cb);
        c->PSSetConstantBuffers(0, 1, &g_cb);
        const float none[4] = {};
        c->OMSetBlendState(g_blend, none, 0xFFFFFFFFu);
        c->OMSetDepthStencilState(g_depth, 0);
        c->RSSetState(g_raster);
    }
    void One(ID3D11ShaderResourceView* picture, const Constants& k) {
        c->PSSetShaderResources(0, 1, &picture);
        c->UpdateSubresource(g_cb, 0, nullptr, &k, 0, 0);
        c->DrawInstanced(4, 1, 0, 0);  // (not Draw: the mod's own hook on the game's draws looks at those)
    }
    ~Pass() {
        Drop(to);
        Drop(c);
    }
};

}  // namespace

bool Draw(ID3D11Device* device, ID3D11Texture2D* target, const Eye* eyes, int eyeCount, const Quad* quads, int quadCount) {
    Pass pass;
    if (!pass.Begin(device, target))
        return false;
    const Saved saved(pass.c);
    pass.Set();
    for (int e = 0; e < eyeCount; ++e) {
        pass.c->RSSetViewports(1, &eyes[e].port);
        for (int q = 0; q < quadCount; ++q) {
            if (!quads[q].picture)
                continue;
            Constants k{};
            for (int i = 0; i < 4; ++i)
                Clip(eyes[e], quads[q].sheet.Point(static_cast<float>(i & 1), static_cast<float>(i >> 1)), k.corner[i]);
            k.part[0] = quads[q].u0, k.part[1] = quads[q].v0, k.part[2] = quads[q].u1, k.part[3] = quads[q].v1;
            k.look[0] = quads[q].opaque ? 1.0f : 0.0f;
            pass.One(quads[q].picture, k);
        }
    }
    return true;
}

bool Flat(ID3D11Device* device, ID3D11Texture2D* target, ID3D11ShaderResourceView* picture, float u0, float v0, float u1, float v1) {
    Pass pass;
    if (!picture || !pass.Begin(device, target))
        return false;
    const Saved saved(pass.c);
    pass.Set();
    D3D11_TEXTURE2D_DESC d;
    target->GetDesc(&d);
    const D3D11_VIEWPORT port{0.0f, 0.0f, static_cast<float>(d.Width), static_cast<float>(d.Height), 0.0f, 1.0f};
    pass.c->RSSetViewports(1, &port);
    const Constants k{{{-1, 1, 0.5f, 1}, {1, 1, 0.5f, 1}, {-1, -1, 0.5f, 1}, {1, -1, 0.5f, 1}}, {u0, v0, u1, v1}, {1.0f}};
    pass.One(picture, k);
    return true;
}

bool Project(const Eye& eye, const Vec& p, float& x, float& y) {
    float c[4];
    Clip(eye, p, c);
    if (c[3] <= 0.02f)
        return false;
    x = eye.port.TopLeftX + (c[0] / c[3] * 0.5f + 0.5f) * eye.port.Width;
    y = eye.port.TopLeftY + (0.5f - c[1] / c[3] * 0.5f) * eye.port.Height;
    return true;
}

}  // namespace quaddraw
