// The counter on the graphics card (wristpanel.h, issue #59): the atlas a texture, each glyph a quad whose pixels load the atlas texel for texel
// (no sampler, no filtering: the picture is the atlas's exactly), blended premultiplied over the card. Everything Draw binds is put back.
// The painter (#22): a picture drawn as a quad at four clip-space corners into a target's viewport, perspective-correct, blended premultiplied.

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

// The painter's: the corners in clip space as given (w kept, so the picture is perspective-correct), the picture sampled linearly, clamped.
const char kPaintShader[] = R"(
struct V { float4 pos : POSITION; float3 uv : TEXCOORD; };
struct P { float4 pos : SV_Position; float2 uv : TEXCOORD; nointerpolation float opacity : OPACITY; };
P VS(V v) { P p; p.pos = v.pos; p.uv = v.uv.xy; p.opacity = v.uv.z; return p; }
Texture2D picture : register(t0);
SamplerState linearClamp : register(s0);
float4 PS(P p) : SV_Target { return picture.Sample(linearClamp, p.uv) * p.opacity; }
float4 PSOpaque(P p) : SV_Target { return float4(picture.Sample(linearClamp, p.uv).rgb, 1.0) * p.opacity; }
)";

struct Vertex {
    float x, y;
    int ox, oy;  // the atlas texel minus the panel pixel
    float r, g, b, a;
};

struct PaintVertex {
    float x, y, z, w;
    float u, v, opacity;
};

constexpr int kMostVertices = 16 * 6;  // (wristpanel Layout's most glyphs)

template <class T>
void Drop(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

ID3DBlob* Compile(const char* source, size_t size, const char* entry, const char* target) {
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    const HRESULT hr = D3DCompile(source, size, "wristpanel", nullptr, nullptr, entry, target, 0, 0, &code, &errors);
    if (errors)
        errors->Release();
    return SUCCEEDED(hr) ? code : nullptr;
}

// What a draw of this file's binds, taken before and put back after (every state either draw touches: the review of f0871c8 had all 13 checked).
struct Saved {
    ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11RasterizerState* rs = nullptr;
    ID3D11BlendState* blend = nullptr;
    float factor[4] = {};
    UINT sampleMask = 0;
    ID3D11DepthStencilState* ds = nullptr;
    UINT stencilRef = 0;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* dsh = nullptr;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11Buffer* vb = nullptr;
    UINT vbStride = 0, vbOffset = 0;
    ID3D11ShaderResourceView* psSrv = nullptr;
    ID3D11SamplerState* psSampler = nullptr;

    void Take(ID3D11DeviceContext* ctx) {
        ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, &dsv);
        ctx->RSGetViewports(&viewportCount, viewports);
        ctx->RSGetState(&rs);
        ctx->OMGetBlendState(&blend, factor, &sampleMask);
        ctx->OMGetDepthStencilState(&ds, &stencilRef);
        ctx->VSGetShader(&vs, nullptr, nullptr);
        ctx->PSGetShader(&ps, nullptr, nullptr);
        ctx->GSGetShader(&gs, nullptr, nullptr);
        ctx->HSGetShader(&hs, nullptr, nullptr);
        ctx->DSGetShader(&dsh, nullptr, nullptr);
        ctx->IAGetInputLayout(&layout);
        ctx->IAGetPrimitiveTopology(&topology);
        ctx->IAGetVertexBuffers(0, 1, &vb, &vbStride, &vbOffset);
        ctx->PSGetShaderResources(0, 1, &psSrv);
        ctx->PSGetSamplers(0, 1, &psSampler);
    }
    // Put back, the targets first: D3D11 refuses to bind a view of a texture bound as a target, so the caller's pixel shader holding the counter's
    // own picture (#22, the painter drawing it into the eyes) would be left empty while the counter is still bound (the verifier of f0871c8,
    // measured on WARP).
    void Put(ID3D11DeviceContext* ctx) {
        ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, dsv);
        ctx->PSSetShaderResources(0, 1, &psSrv);
        ctx->PSSetSamplers(0, 1, &psSampler);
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
        Drop(psSampler);
    }
};

// The blend (premultiplied over), the rasterizer (both faces, depth clipped) and no depth test: the counter's and the painter's alike.
bool MakeStates(ID3D11Device* device, ID3D11BlendState** blendOut, ID3D11RasterizerState** rsOut, ID3D11DepthStencilState** dsOut) {
    D3D11_BLEND_DESC blend{};
    D3D11_RENDER_TARGET_BLEND_DESC& b = blend.RenderTarget[0];
    b.BlendEnable = TRUE;
    b.SrcBlend = b.SrcBlendAlpha = D3D11_BLEND_ONE;
    b.DestBlend = b.DestBlendAlpha = D3D11_BLEND_INV_SRC_ALPHA;
    b.BlendOp = b.BlendOpAlpha = D3D11_BLEND_OP_ADD;
    b.RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthEnable = FALSE;
    dd.StencilEnable = FALSE;
    return SUCCEEDED(device->CreateBlendState(&blend, blendOut)) && SUCCEEDED(device->CreateRasterizerState(&rd, rsOut)) &&
           SUCCEEDED(device->CreateDepthStencilState(&dd, dsOut));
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

    ID3DBlob* vs = ok ? Compile(kShader, sizeof(kShader) - 1, "VS", "vs_4_0") : nullptr;
    ID3DBlob* ps = ok ? Compile(kShader, sizeof(kShader) - 1, "PS", "ps_4_0") : nullptr;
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
    ok = ok && MakeStates(device, &blend_, &rs_, &ds_);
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

    Saved saved;
    saved.Take(ctx);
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
    saved.Put(ctx);
    return true;
}

bool Painter::Init(ID3D11Device* device) {
    Release();
    if (!device)
        return false;
    ID3DBlob* vs = Compile(kPaintShader, sizeof(kPaintShader) - 1, "VS", "vs_4_0");
    ID3DBlob* ps = Compile(kPaintShader, sizeof(kPaintShader) - 1, "PS", "ps_4_0");
    ID3DBlob* po = Compile(kPaintShader, sizeof(kPaintShader) - 1, "PSOpaque", "ps_4_0");
    bool ok = vs && ps && SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &vs_)) &&
              SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &ps_)) && po &&
              SUCCEEDED(device->CreatePixelShader(po->GetBufferPointer(), po->GetBufferSize(), nullptr, &opaquePs_));
    if (po)
        po->Release();
    const D3D11_INPUT_ELEMENT_DESC elements[] = {
        {"POSITION", 0, DXGI_FORMAT_R32G32B32A32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
        {"TEXCOORD", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 16, D3D11_INPUT_PER_VERTEX_DATA, 0},
    };
    ok = ok && SUCCEEDED(device->CreateInputLayout(elements, 2, vs->GetBufferPointer(), vs->GetBufferSize(), &layout_));
    if (vs)
        vs->Release();
    if (ps)
        ps->Release();
    D3D11_BUFFER_DESC bd{};
    bd.ByteWidth = sizeof(PaintVertex) * 6;
    bd.Usage = D3D11_USAGE_DYNAMIC;
    bd.BindFlags = D3D11_BIND_VERTEX_BUFFER;
    bd.CPUAccessFlags = D3D11_CPU_ACCESS_WRITE;
    ok = ok && SUCCEEDED(device->CreateBuffer(&bd, nullptr, &vb_));
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    sd.MaxLOD = D3D11_FLOAT32_MAX;
    sd.ComparisonFunc = D3D11_COMPARISON_NEVER;
    ok = ok && SUCCEEDED(device->CreateSamplerState(&sd, &sampler_));
    ok = ok && MakeStates(device, &blend_, &rs_, &ds_);
    if (!ok)
        Release();
    return ok;
}

void Painter::Release() {
    Drop(ds_);
    Drop(rs_);
    Drop(blend_);
    Drop(sampler_);
    Drop(vb_);
    Drop(layout_);
    Drop(opaquePs_);
    Drop(ps_);
    Drop(vs_);
}

bool Painter::Draw(ID3D11DeviceContext* ctx, ID3D11RenderTargetView* target, const D3D11_VIEWPORT& viewport, const float (&corners)[4][4],
                   ID3D11ShaderResourceView* picture, bool opaque, const float* part, float opacity) {
    if (!ctx || !target || !picture || !vb_)
        return false;
    D3D11_MAPPED_SUBRESOURCE m;
    if (FAILED(ctx->Map(vb_, 0, D3D11_MAP_WRITE_DISCARD, 0, &m)))
        return false;
    // Top left, top right, bottom right, bottom left (Quad's order) with the picture's corners.
    const float u0 = part ? part[0] : 0.0f, v0 = part ? part[1] : 0.0f, u1 = part ? part[2] : 1.0f, v1 = part ? part[3] : 1.0f;
    const float uv[4][2] = {{u0, v0}, {u1, v0}, {u1, v1}, {u0, v1}};
    const int order[6] = {0, 1, 2, 0, 2, 3};
    PaintVertex* v = static_cast<PaintVertex*>(m.pData);
    for (int i = 0; i < 6; ++i) {
        const int k = order[i];
        v[i] = {corners[k][0], corners[k][1], corners[k][2], corners[k][3], uv[k][0], uv[k][1], opacity};
    }
    ctx->Unmap(vb_, 0);

    Saved saved;
    saved.Take(ctx);
    ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    targets[0] = target;
    ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, nullptr);
    ctx->RSSetViewports(1, &viewport);
    ctx->RSSetState(rs_);
    const float zero[4] = {};
    ctx->OMSetBlendState(blend_, zero, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(ds_, 0);
    ctx->VSSetShader(vs_, nullptr, 0);
    ctx->PSSetShader(opaque ? opaquePs_ : ps_, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->HSSetShader(nullptr, nullptr, 0);
    ctx->DSSetShader(nullptr, nullptr, 0);
    ctx->IASetInputLayout(layout_);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const UINT stride = sizeof(PaintVertex), offset = 0;
    ctx->IASetVertexBuffers(0, 1, &vb_, &stride, &offset);
    ctx->PSSetShaderResources(0, 1, &picture);
    ctx->PSSetSamplers(0, 1, &sampler_);
    ctx->Draw(6, 0);
    saved.Put(ctx);
    return true;
}

}  // namespace wristpanel
