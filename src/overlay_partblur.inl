// A part of an effect of the game's (the suppression blur, #126): the picture kept from before it, and laid back over it by the share that isn't wanted.
// Included in overlay.cpp before Draw. The render thread's.
namespace partblur {

constexpr char kShader[] = R"(
Texture2D<float4> before : register(t0);
void VS(uint id : SV_VertexID, out float4 pos : SV_Position) {
    float2 uv = float2((id << 1) & 2, id & 2);
    pos = float4(uv * float2(2, -2) + float2(-1, 1), 0, 1);
}
float4 PS(float4 pos : SV_Position) : SV_Target { return before.Load(int3(pos.xy, 0)); }
)";

struct Kept {
    ID3D11Texture2D* copy = nullptr;
    ID3D11ShaderResourceView* view = nullptr;
    D3D11_TEXTURE2D_DESC desc{};
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11BlendState* blend = nullptr;
    ID3D11DepthStencilState* depth = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    bool failed = false;
} g_kept;

bool Ensure(ID3D11Device* device, const D3D11_TEXTURE2D_DESC& target) {
    if (g_kept.failed)
        return false;
    if (!g_kept.raster) {
        ID3DBlob* vs = nullptr;
        ID3DBlob* ps = nullptr;
        const auto compile = [](const char* entry, const char* profile, ID3DBlob** out) {
            ID3DBlob* errors = nullptr;
            const bool ok = SUCCEEDED(D3DCompile(kShader, sizeof(kShader) - 1, "partblur", nullptr, nullptr, entry, profile, 0, 0, out, &errors));
            Drop(errors);
            return ok;
        };
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].BlendEnable = TRUE;
        bd.RenderTarget[0].SrcBlend = bd.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_BLEND_FACTOR;
        bd.RenderTarget[0].DestBlend = bd.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_INV_BLEND_FACTOR;
        bd.RenderTarget[0].BlendOp = bd.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        const D3D11_DEPTH_STENCIL_DESC dd{};
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_SOLID;
        rd.CullMode = D3D11_CULL_NONE;
        rd.DepthClipEnable = TRUE;
        const bool ok = compile("VS", "vs_4_0", &vs) && compile("PS", "ps_4_0", &ps) &&
                        SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &g_kept.vs)) &&
                        SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &g_kept.ps)) &&
                        SUCCEEDED(device->CreateBlendState(&bd, &g_kept.blend)) && SUCCEEDED(device->CreateDepthStencilState(&dd, &g_kept.depth)) &&
                        SUCCEEDED(device->CreateRasterizerState(&rd, &g_kept.raster));
        Drop(vs);
        Drop(ps);
        if (!ok) {
            g_kept.failed = true;
            Log("Overlay: the suppression blur can't be drawn in part: the whole of it is");
            return false;
        }
    }
    if (g_kept.copy && g_kept.desc.Width == target.Width && g_kept.desc.Height == target.Height && g_kept.desc.Format == target.Format)
        return true;
    Drop(g_kept.view);
    Drop(g_kept.copy);
    g_kept.desc = target;
    D3D11_TEXTURE2D_DESC d = target;
    d.Usage = D3D11_USAGE_DEFAULT;
    d.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    d.CPUAccessFlags = 0;
    d.MiscFlags = 0;
    if (FAILED(device->CreateTexture2D(&d, nullptr, &g_kept.copy)) || FAILED(device->CreateShaderResourceView(g_kept.copy, nullptr, &g_kept.view))) {
        Drop(g_kept.copy);
        g_kept.failed = true;
        Log("Overlay: the suppression blur can't be drawn in part (format %d): the whole of it is", static_cast<int>(target.Format));
        return false;
    }
    return true;
}

// The target's picture as it is now, kept. False: it can't be (more than one sample, no copy): the effect is drawn whole.
bool Keep(ID3D11DeviceContext* ctx) {
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return false;
    ID3D11Resource* resource = nullptr;
    ID3D11Texture2D* texture = nullptr;
    target->GetResource(&resource);
    bool ok = false;
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&texture)))) {
        D3D11_TEXTURE2D_DESC d;
        texture->GetDesc(&d);
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        ok = device && d.SampleDesc.Count == 1 && d.MipLevels == 1 && d.ArraySize == 1 && Ensure(device, d);
        if (ok)
            ctx->CopyResource(g_kept.copy, texture);
        static std::atomic<bool> s_told{false};
        if (!ok && !g_kept.failed && !s_told.exchange(true))
            Log("Overlay: the suppression blur can't be drawn in part on this picture (%u samples, %u mips, %u slices): the whole of it is", d.SampleDesc.Count,
                d.MipLevels, d.ArraySize);
        Drop(device);
    }
    Drop(texture);
    Drop(resource);
    Drop(target);
    return ok;
}

// The kept picture over the target's by share (0-1); every state it changes put back.
void LayBack(ID3D11DeviceContext* ctx, float share) {
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetViewports(&viewportCount, viewports);
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ctx->VSGetShader(&vs, nullptr, nullptr);
    ctx->PSGetShader(&ps, nullptr, nullptr);
    ctx->GSGetShader(&gs, nullptr, nullptr);
    ID3D11InputLayout* layout = nullptr;
    ctx->IAGetInputLayout(&layout);
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetPrimitiveTopology(&topology);
    ID3D11ShaderResourceView* srv = nullptr;
    ctx->PSGetShaderResources(0, 1, &srv);
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    ID3D11DepthStencilState* depth = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&depth, &ref);
    ID3D11RasterizerState* raster = nullptr;
    ctx->RSGetState(&raster);

    const D3D11_VIEWPORT full{0.0f, 0.0f, static_cast<float>(g_kept.desc.Width), static_cast<float>(g_kept.desc.Height), 0.0f, 1.0f};
    const FLOAT by[4] = {share, share, share, share};
    ctx->RSSetViewports(1, &full);
    ctx->VSSetShader(g_kept.vs, nullptr, 0);
    ctx->PSSetShader(g_kept.ps, nullptr, 0);
    ctx->GSSetShader(nullptr, nullptr, 0);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ctx->PSSetShaderResources(0, 1, &g_kept.view);
    ctx->OMSetBlendState(g_kept.blend, by, 0xFFFFFFFF);
    ctx->OMSetDepthStencilState(g_kept.depth, 0);
    ctx->RSSetState(g_kept.raster);
    t_reissuing = true;  // (its own three points: as they are)
    ctx->Draw(3, 0);
    t_reissuing = false;

    ctx->RSSetViewports(viewportCount, viewports);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->PSSetShader(ps, nullptr, 0);
    ctx->GSSetShader(gs, nullptr, 0);
    ctx->IASetInputLayout(layout);
    ctx->IASetPrimitiveTopology(topology);
    ctx->PSSetShaderResources(0, 1, &srv);
    ctx->OMSetBlendState(blend, factor, mask);
    ctx->OMSetDepthStencilState(depth, ref);
    ctx->RSSetState(raster);
    Drop(vs);
    Drop(ps);
    Drop(gs);
    Drop(layout);
    Drop(srv);
    Drop(blend);
    Drop(depth);
    Drop(raster);
}

}
