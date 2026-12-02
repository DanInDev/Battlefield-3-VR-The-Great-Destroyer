// The counter on the graphics card (wristpanel.h, issue #59): the atlas a texture, each glyph a quad whose pixels load the atlas texel for texel
// (no sampler, no filtering: the picture is the atlas's exactly), blended premultiplied over the card. Everything Draw binds is put back.

#include "wristpanel.h"

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cstring>

namespace wristpanel {
namespace {

const char kShader[] = R"(
struct V { float2 pos : POSITION; int2 off : OFFSET; float4 ink : COLOR; };
struct P { float4 pos : SV_Position; nointerpolation int2 off : OFFSET; nointerpolation float4 ink : COLOR; };
P VS(V v) { P p; p.pos = float4(v.pos, 0.0, 1.0); p.off = v.off; p.ink = v.ink; return p; }
Texture2D<float> atlas : register(t0);
float4 PS(P p) : SV_Target {
    float c = atlas.Load(int3(int2(p.pos.xy) + p.off, 0));
    return float4(p.ink.rgb * c, c);
}
)";

struct Vertex {
    float x, y;
    int ox, oy;  // the atlas texel minus the panel pixel
    float r, g, b, a;
};

constexpr int kMostVertices = 12 * 6;

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

ID3DBlob* Compile(const char* entry, const char* target) {
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    const HRESULT hr = D3DCompile(kShader, sizeof(kShader) - 1, "wristpanel", nullptr, nullptr, entry, target, 0, 0, &code, &errors);
    if (errors)
        errors->Release();
    return SUCCEEDED(hr) ? code : nullptr;
}

}  // namespace

bool Counter::Init(ID3D11Device* device) {
    Release();
    if (!device)
        return false;
    D3D11_TEXTURE2D_DESC td{};
    td.Width = kPanelWidth;
    td.Height = kPanelHeight;
    td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    bool ok = SUCCEEDED(device->CreateTexture2D(&td, nullptr, &tex_)) && SUCCEEDED(device->CreateRenderTargetView(tex_, nullptr, &rtv_)) &&
              SUCCEEDED(device->CreateShaderResourceView(tex_, nullptr, &srv_));

    std::vector<unsigned char> atlas;
    MakeAtlas(atlas);
    D3D11_TEXTURE2D_DESC ad{};
    ad.Width = kAtlasWidth;
    ad.Height = kAtlasHeight;
    ad.MipLevels = ad.ArraySize = 1;
    ad.Format = DXGI_FORMAT_R8_UNORM;
    ad.SampleDesc.Count = 1;
    ad.Usage = D3D11_USAGE_IMMUTABLE;
    ad.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    const D3D11_SUBRESOURCE_DATA data{atlas.data(), static_cast<UINT>(kAtlasWidth), 0};
    ok = ok && SUCCEEDED(device->CreateTexture2D(&ad, &data, &atlas_)) && SUCCEEDED(device->CreateShaderResourceView(atlas_, nullptr, &atlasSrv_));

    ID3DBlob* vs = ok ? Compile("VS", "vs_4_0") : nullptr;
    ID3DBlob* ps = ok ? Compile("PS", "ps_4_0") : nullptr;
    ok = ok && vs && ps && SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &vs_)) &&
         SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &ps_));
    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"OFFSET", 0, DXGI_FORMAT_R32G32_SINT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"COLOR", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    ok = ok && SUCCEEDED(device->CreateInputLayout(elements, 3, vs->GetBufferPointer(), vs->GetBufferSize(), &layout_));
    if (vs)
        vs->Release();
    if (ps)
        ps->Release();

    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(Vertex) * kMostVertices;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ok = ok && SUCCEEDED(device->CreateBuffer(&bd, nullptr, &vb_));

    D3D11_BLEND_DESC blend{};
    D3D11_RENDER_TARGET_BLEND_DESC& b = blend.RenderTarget[0];
    b.BlendEnable = TRUE;
    b.SrcBlend = b.SrcBlendAlpha = D3D11_BLEND_ONE;
    b.DestBlend = b.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    b.BlendOp = b.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    ok = ok && SUCCEEDED(device->CreateBlendState(&blend, &blend_));
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    ok = ok && SUCCEEDED(device->CreateRasterizerState(&rd, &rs_));
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = FALSE;
    dd.StencilEnable = FALSE;
    ok = ok && SUCCEEDED(device->CreateDepthStencilState(&dd, &ds_));
    if (!ok)
        Release();
    return ok;
}

void Counter::Release() {
    Drop(ds_);
    Drop(rs_);
    Drop(blend_);
    Drop(vb_);
    Drop(layout_);
    Drop(ps_);
    Drop(vs_);
    Drop(atlasSrv_);
    Drop(atlas_);
    Drop(srv_);
    Drop(rtv_);
    Drop(tex_);
}

bool Counter::Draw(ID3D11DeviceContext* ctx, const Counts& c) {
    if (!ctx || !rtv_)
        return false;
    const Layout l = LayoutFor(c);
    if (l.count == 0) {
        const float none[4] = {0.0f, 0.0f, 0.0f, 0.0f};
        ctx->ClearRenderTargetView(rtv_, none);
        return true;
    }
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx->Map(vb_, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return false;
    Vertex* v = static_cast<Vertex*>(m.pData);
    int n = 0;
    for (int i = 0; i < l.count && n + 6 <= kMostVertices; ++i) {
        const Glyph& g = l.glyph[i];
        const int w = g.big ? kBigWidth : kSmallWidth, h = g.big ? kBigHeight : kSmallHeight, top = g.big ? 0 : kBigHeight;
        const float left = g.x * 2.0f / kPanelWidth - 1.0f, right = (g.x + w) * 2.0f / kPanelWidth - 1.0f;
        const float upper = 1.0f - g.y * 2.0f / kPanelHeight, lower = 1.0f - (g.y + h) * 2.0f / kPanelHeight;
        const int ox = g.glyph * w - g.x, oy = top - g.y;
        const float r = g.ink[0] / 255.0f, gg = g.ink[1] / 255.0f, bb = g.ink[2] / 255.0f;
        const Vertex corner[4] = {{left, upper, ox, oy, r, gg, bb, 1.0f},
                                  {right, upper, ox, oy, r, gg, bb, 1.0f},
                                  {right, lower, ox, oy, r, gg, bb, 1.0f},
                                  {left, lower, ox, oy, r, gg, bb, 1.0f}};
        const int order[6] = {0, 1, 2, 0, 2, 3};
        for (int k : order)
            v[n++] = corner[k];
    }
    ctx->Unmap(vb_, 0);

    // What's bound now, to put back.
    ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, &dsv);
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE];
    UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetViewports(&viewportCount, viewports);
    ID3D11RasterizerState* rs = nullptr;
    ctx->RSGetState(&rs);
    ID3D11BlendState* blend = nullptr;
    float factor[4] = {};
    UINT sampleMask = 0;
    ctx->OMGetBlendState(&blend, factor, &sampleMask);
    ID3D11DepthStencilState* ds = nullptr;
    UINT stencilRef = 0;
    ctx->OMGetDepthStencilState(&ds, &stencilRef);
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* dsh = nullptr;
    ctx->VSGetShader(&vs, nullptr, nullptr);
    ctx->PSGetShader(&ps, nullptr, nullptr);
    ctx->GSGetShader(&gs, nullptr, nullptr);
    ctx->HSGetShader(&hs, nullptr, nullptr);
    ctx->DSGetShader(&dsh, nullptr, nullptr);
    ID3D11InputLayout* layout = nullptr;
    ctx->IAGetInputLayout(&layout);
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetPrimitiveTopology(&topology);
    ID3D11Buffer* vb = nullptr;
    UINT vbStride = 0, vbOffset = 0;
    ctx->IAGetVertexBuffers(0, 1, &vb, &vbStride, &vbOffset);
    ID3D11ShaderResourceView* psSrv = nullptr;
    ctx->PSGetShaderResources(0, 1, &psSrv);

    ID3D11RenderTargetView* none[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    none[0] = rtv_;
    ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, none, nullptr);
    const float card[4] = {kCard[0] / 255.0f, kCard[1] / 255.0f, kCard[2] / 255.0f, kCard[3] / 255.0f};
    ctx->ClearRenderTargetView(rtv_, card);
    const D3D11_VIEWPORT vp{0.0f, 0.0f, static_cast<float>(kPanelWidth), static_cast<float>(kPanelHeight), 0.0f, 1.0f};
    ctx->RSSetViewports(1, &vp);
    ctx->RSSetState(rs_);
    const float zero[4] = {};
    ctx->OMSetBlendState(blend_, zero, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(ds_, 0);
    ctx->VSSetShader(vs_, nullptr, 0);
    ctx->PSSetShader(ps_, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->HSSetShader(nullptr, nullptr, 0);
    ctx->DSSetShader(nullptr, nullptr, 0);
    ctx->IASetInputLayout(layout_);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const UINT stride = sizeof(Vertex), offset = 0;
    ctx->IASetVertexBuffers(0, 1, &vb_, &stride, &offset);
    ctx->PSSetShaderResources(0, 1, &atlasSrv_);
    ctx->Draw(static_cast<UINT>(n), 0);

    // Put back, the targets first: D3D11 refuses to bind a view of a texture bound as a target, so the caller's pixel shader holding this
    // counter's own picture (#22, drawing it into the eyes) would be left empty while rtv_ is still bound (the verifier of f0871c8, measured on WARP).
    ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, dsv);
    ctx->PSSetShaderResources(0, 1, &psSrv);
    ctx->IASetVertexBuffers(0, 1, &vb, &vbStride, &vbOffset);
    ctx->IASetPrimitiveTopology(topology);
    ctx->IASetInputLayout(layout);
    ctx->DSSetShader(dsh, nullptr, 0);
    ctx->HSSetShader(hs, nullptr, 0);
    ctx->GSSetShader(gs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->OMSetDepthStencilState(ds, stencilRef);
    ctx->OMSetBlendState(blend, factor, sampleMask);
    ctx->RSSetState(rs);
    ctx->RSSetViewports(viewportCount, viewports);
    for (ID3D11RenderTargetView*& r : rtvs)
        Drop(r);
    Drop(dsv);
    Drop(rs);
    Drop(blend);
    Drop(ds);
    Drop(vs);
    Drop(ps);
    Drop(gs);
    Drop(hs);
    Drop(dsh);
    Drop(layout);
    Drop(vb);
    Drop(psSrv);
    return true;
}

}  // namespace wristpanel
