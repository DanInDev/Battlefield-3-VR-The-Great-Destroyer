// A white-out in both eyes alike (flasheyes.h; the rule finale.h's FlashLift, the same numbers in the shader).

#include "flasheyes.h"

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>

#include "finale.h"
#include "log.h"

namespace {

constexpr UINT kLines = 16;   // lines of the window copied
constexpr int kLate = 4;      // the means read this many frames later, never waited for

// The lines as they are in the window: Mean draws two texels, each eye's mean brightness; Lift lays white over an eye's half of the window, two triangles an
// eye, all at one point (nothing drawn) for an eye that needs none.
const char kShader[] = R"(
Texture2D<float4> given : register(t0);

void VSMean(uint id : SV_VertexID, out float4 pos : SV_Position) {
    pos = float4(float2((id << 1) & 2, id & 2) * float2(2, -2) + float2(-1, 1), 0, 1);
}
float4 PSMean(float4 pos : SV_Position) : SV_Target {
    uint width, height;
    given.GetDimensions(width, height);
    uint eye = width / 2, from = pos.x < 1.0 ? 0 : eye;
    float sum = 0;
    for (uint y = 0; y < height; ++y)
        for (uint x = 0; x < 64; ++x)
            sum += dot(saturate(given.Load(int3(from + (2 * x + 1) * eye / 128, y, 0)).rgb), float3(0.299, 0.587, 0.114));
    return float4(sum / (64.0 * height), 0, 0, 1);
}

void VSLift(uint id : SV_VertexID, out float4 pos : SV_Position, out nointerpolation float alpha : ALPHA) {
    static const float2 corner[6] = {float2(0, 0), float2(1, 0), float2(0, 1), float2(0, 1), float2(1, 0), float2(1, 1)};
    uint e = id / 6;
    float2 c = corner[id % 6];
    float own = given.Load(int3(e, 0, 0)).r, other = given.Load(int3(1 - e, 0, 0)).r;
    alpha = 0;
    if (other >= BRIGHT && other - own > APART && own < 1.0)
        alpha = min(1.0, (other - own) / (1.0 - own)) * saturate((other - own - APART) / (WHOLE - APART)) * saturate((other - BRIGHT) / (FULL - BRIGHT));
    pos = alpha > 0 ? float4(c.x + e - 1.0, 1.0 - 2.0 * c.y, 0, 1) : float4(0, 0, 0, 1);
}
float4 PSLift(float4 pos : SV_Position, nointerpolation float alpha : ALPHA) : SV_Target {
    return float4(1, 1, 1, alpha);
}
)";

std::atomic<int> g_mode{0};
int g_said = -1;

template <class T>
void SafeRelease(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

struct Resources {
    ID3D11Device* device = nullptr;  // (the one they're made with; not held)
    bool tried = false, ok = false;
    ID3D11VertexShader *meanVs = nullptr, *liftVs = nullptr;
    ID3D11PixelShader *meanPs = nullptr, *liftPs = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    ID3D11BlendState *plain = nullptr, *over = nullptr;
    ID3D11DepthStencilState* noDepth = nullptr;
    ID3D11Texture2D* means = nullptr;
    ID3D11RenderTargetView* meansTarget = nullptr;
    ID3D11ShaderResourceView* meansView = nullptr;
    ID3D11Texture2D* back[kLate] = {};
    bool filled[kLate] = {};
    int at = 0;
    ID3D11Texture2D* lines = nullptr;
    ID3D11ShaderResourceView* linesView = nullptr;
    UINT width = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
} g;
finale::FlashTale g_tale;
finale::AfterFlash g_after;
finale::FadeTale g_fade;

ID3DBlob* Compile(const char* entry, const char* profile) {
    char bright[24], full[24], apart[24], whole[24];
    sprintf_s(bright, "%.4f", finale::kFlashBright);
    sprintf_s(full, "%.4f", finale::kFlashFull);
    sprintf_s(apart, "%.4f", finale::kFlashApart);
    sprintf_s(whole, "%.4f", finale::kFlashWhole);
    const D3D_SHADER_MACRO numbers[] = {{"BRIGHT", bright}, {"FULL", full}, {"APART", apart}, {"WHOLE", whole}, {nullptr, nullptr}};
    ID3DBlob *code = nullptr, *errors = nullptr;
    if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "flasheyes", numbers, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors))) {
        Log("Flash: shader %s failed: %s", entry, errors ? static_cast<const char*>(errors->GetBufferPointer()) : "no message");
        SafeRelease(code);
    }
    SafeRelease(errors);
    return code;
}

void ReleaseLines() {
    SafeRelease(g.linesView);
    SafeRelease(g.lines);
    g.width = 0;
}

bool MakeFixed(ID3D11Device* device) {
    if (g.tried && g.device == device)
        return g.ok;
    if (g.device && g.device != device) {  // (another device: everything anew)
        ReleaseLines();
        SafeRelease(g.meanVs), SafeRelease(g.liftVs), SafeRelease(g.meanPs), SafeRelease(g.liftPs), SafeRelease(g.raster), SafeRelease(g.plain);
        SafeRelease(g.over), SafeRelease(g.noDepth), SafeRelease(g.meansView), SafeRelease(g.meansTarget), SafeRelease(g.means);
        for (ID3D11Texture2D*& b : g.back)
            SafeRelease(b);
        g = Resources{};
    }
    g.device = device;
    g.tried = true;
    ID3DBlob *a = Compile("VSMean", "vs_5_0"), *b = Compile("PSMean", "ps_5_0"), *c = Compile("VSLift", "vs_5_0"), *d = Compile("PSLift", "ps_5_0");
    bool ok = a && b && c && d && SUCCEEDED(device->CreateVertexShader(a->GetBufferPointer(), a->GetBufferSize(), nullptr, &g.meanVs)) &&
              SUCCEEDED(device->CreatePixelShader(b->GetBufferPointer(), b->GetBufferSize(), nullptr, &g.meanPs)) &&
              SUCCEEDED(device->CreateVertexShader(c->GetBufferPointer(), c->GetBufferSize(), nullptr, &g.liftVs)) &&
              SUCCEEDED(device->CreatePixelShader(d->GetBufferPointer(), d->GetBufferSize(), nullptr, &g.liftPs));
    SafeRelease(a), SafeRelease(b), SafeRelease(c), SafeRelease(d);
    D3D11_RASTERIZER_DESC rd{};
    rd.FillMode = D3D11_FILL_SOLID;
    rd.CullMode = D3D11_CULL_NONE;
    rd.DepthClipEnable = TRUE;
    D3D11_BLEND_DESC pd{}, od{};
    pd.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
    od.RenderTarget[0].BlendEnable = TRUE;
    od.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
    od.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
    od.RenderTarget[0].BlendOp = od.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
    od.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
    od.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
    od.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
    D3D11_DEPTH_STENCIL_DESC dd{};
    dd.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
    D3D11_TEXTURE2D_DESC td{};
    td.Width = 2, td.Height = td.MipLevels = td.ArraySize = 1;
    td.Format = DXGI_FORMAT_R32_FLOAT;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    ok = ok && SUCCEEDED(device->CreateRasterizerState(&rd, &g.raster)) && SUCCEEDED(device->CreateBlendState(&pd, &g.plain)) &&
         SUCCEEDED(device->CreateBlendState(&od, &g.over)) && SUCCEEDED(device->CreateDepthStencilState(&dd, &g.noDepth)) &&
         SUCCEEDED(device->CreateTexture2D(&td, nullptr, &g.means)) && SUCCEEDED(device->CreateRenderTargetView(g.means, nullptr, &g.meansTarget)) &&
         SUCCEEDED(device->CreateShaderResourceView(g.means, nullptr, &g.meansView));
    td.Usage = D3D11_USAGE_STAGING;
    td.BindFlags = 0;
    td.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    for (ID3D11Texture2D*& b2 : g.back)
        ok = ok && SUCCEEDED(device->CreateTexture2D(&td, nullptr, &b2));
    g.ok = ok;
    if (!ok)
        Log("Flash: its pictures or shaders couldn't be made: the eyes as the game draws them");
    return ok;
}

bool MakeLines(ID3D11Device* device, UINT width, DXGI_FORMAT format) {
    if (g.lines && g.width == width && g.format == format)
        return true;
    ReleaseLines();
    D3D11_TEXTURE2D_DESC td{};
    td.Width = width, td.Height = kLines;
    td.MipLevels = td.ArraySize = 1;
    td.Format = format;
    td.SampleDesc.Count = 1;
    td.BindFlags = D3D11_BIND_SHADER_RESOURCE;
    if (FAILED(device->CreateTexture2D(&td, nullptr, &g.lines)) || FAILED(device->CreateShaderResourceView(g.lines, nullptr, &g.linesView))) {
        ReleaseLines();
        static bool s_said = false;
        if (!s_said)
            Log("Flash: no lines of a window in format %d: the eyes as the game draws them", format);
        s_said = true;
        return false;
    }
    g.width = width, g.format = format;
    return true;
}

// What Step changes, put back after.
struct Saved {
    ID3D11RenderTargetView* rtv[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT viewportCount = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ID3D11VertexShader* vs = nullptr;
    ID3D11HullShader* hs = nullptr;
    ID3D11DomainShader* ds = nullptr;
    ID3D11GeometryShader* gs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11ShaderResourceView *vsView = nullptr, *psView = nullptr;
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ID3D11DepthStencilState* depth = nullptr;
    UINT stencil = 0;
    ID3D11RasterizerState* raster = nullptr;

    explicit Saved(ID3D11DeviceContext* c) {
        c->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, &dsv);
        c->RSGetViewports(&viewportCount, viewports);
        c->VSGetShader(&vs, nullptr, nullptr);
        c->HSGetShader(&hs, nullptr, nullptr);
        c->DSGetShader(&ds, nullptr, nullptr);
        c->GSGetShader(&gs, nullptr, nullptr);
        c->PSGetShader(&ps, nullptr, nullptr);
        c->IAGetInputLayout(&layout);
        c->IAGetPrimitiveTopology(&topology);
        c->VSGetShaderResources(0, 1, &vsView);
        c->PSGetShaderResources(0, 1, &psView);
        c->OMGetBlendState(&blend, factor, &mask);
        c->OMGetDepthStencilState(&depth, &stencil);
        c->RSGetState(&raster);
    }
    void PutBack(ID3D11DeviceContext* c) {
        c->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtv, dsv);
        c->RSSetViewports(viewportCount, viewports);
        c->VSSetShader(vs, nullptr, 0);
        c->HSSetShader(hs, nullptr, 0);
        c->DSSetShader(ds, nullptr, 0);
        c->GSSetShader(gs, nullptr, 0);
        c->PSSetShader(ps, nullptr, 0);
        c->IASetInputLayout(layout);
        c->IASetPrimitiveTopology(topology);
        c->VSSetShaderResources(0, 1, &vsView);
        c->PSSetShaderResources(0, 1, &psView);
        c->OMSetBlendState(blend, factor, mask);
        c->OMSetDepthStencilState(depth, stencil);
        c->RSSetState(raster);
        for (ID3D11RenderTargetView*& r : rtv)
            SafeRelease(r);
        SafeRelease(dsv), SafeRelease(vs), SafeRelease(hs), SafeRelease(ds), SafeRelease(gs), SafeRelease(ps), SafeRelease(layout);
        SafeRelease(vsView), SafeRelease(psView), SafeRelease(blend), SafeRelease(depth), SafeRelease(raster);
    }
};

// The means of kLate frames ago, if the card has them ready; a flash said as it ends.
void ReadBack(ID3D11DeviceContext* ctx, int mode) {
    ID3D11Texture2D* const oldest = g.back[g.at];
    if (g.filled[g.at]) {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(oldest, 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m))) {
            const float left = static_cast<const float*>(m.pData)[0], right = static_cast<const float*>(m.pData)[1];
            ctx->Unmap(oldest, 0);
            finale::FlashTale over;
            const bool began = !g_tale.on;
            const bool ended = finale::StepFlash(g_tale, left, right, over);
            static int s_lines = 0;
            if (began && g_tale.on && s_lines < 200 && ++s_lines)
                Log("Flash: a white-out: the left eye's own picture %.0f%% bright, the right's %.0f%%", left * 100.0f, right * 100.0f);
            if (ended && s_lines < 200 && ++s_lines) {
                if (over.apart)
                    Log("Flash: over after %d pictures: at most %.0f%% in the left eye's own picture and %.0f%% in the right's; the eyes APART in %d of them, by "
                        "%.0f%% at most (%.0f%% and %.0f%%): %s",
                        over.pictures, over.most[0] * 100.0f, over.most[1] * 100.0f, over.apart, over.gap * 100.0f, over.gapOwn * 100.0f,
                        over.gapOther * 100.0f, mode == 1 ? "white laid over the darker one (flasheyes 1)" : "only measured (flasheyes 2)");
                else
                    Log("Flash: over after %d pictures: at most %.0f%% in the left eye's own picture and %.0f%% in the right's, never more than %.0f%% apart: both "
                        "eyes the same white",
                        over.pictures, over.most[0] * 100.0f, over.most[1] * 100.0f, over.gap * 100.0f);
            }
            float mean[2];
            if (finale::StepAfter(g_after, ended, g_tale.on, left, right, mean) && s_lines < 200 && ++s_lines)
                Log("Flash: the view after it, its third second: the left eye's own picture %.1f%% bright, the right's %.1f%%: %s", mean[0] * 100.0f, mean[1] * 100.0f,
                    finale::AfterApart(mean) ? "the two APART (each eye's exposure comes back by itself: weapon.txt eyeexposure 1 gives both one)" : "both eyes alike");
            finale::FadeTale fade;
            static int s_fades = 0;
            if (finale::StepFade(g_fade, left, right, fade) && s_fades < 100 && ++s_fades) {
                if (fade.apart)
                    Log("Flash: a fade to black over after %d pictures: the %s eye's black ALONE in %d of them, the other's up to %.0f%% brighter: only measured",
                        fade.pictures, fade.eye ? "right" : "left", fade.apart, fade.gap * 100.0f);
                else
                    Log("Flash: a fade to black over after %d pictures: both eyes black together, never more than %.1f%% apart", fade.pictures, fade.gap * 100.0f);
            }
        }
    }
    ctx->CopyResource(oldest, g.means);
    g.filled[g.at] = true;
    g.at = (g.at + 1) % kLate;
}

}  // namespace

namespace flasheyes {

void SetMode(int mode) {
    g_mode.store(mode, std::memory_order_relaxed);
    if (g_said == mode || (g_said < 0 && !mode))
        return;
    g_said = mode;
    Log("Flash: %s", mode == 1   ? "a white-out in one eye's picture alone is put into the other as well (weapon.txt flasheyes 1)"
                     : mode == 2 ? "each eye's brightness in a white-out is measured and said, nothing changed (weapon.txt flasheyes 2)"
                                 : "the eyes as the game draws them (weapon.txt flasheyes 0, or no line)");
}

void Step(ID3D11DeviceContext* ctx) {
    const int mode = g_mode.load(std::memory_order_relaxed);
    if (!mode || !ctx || ctx->GetType() != D3D11_DEVICE_CONTEXT_IMMEDIATE)
        return;
    ID3D11RenderTargetView* target = nullptr;
    ctx->OMGetRenderTargets(1, &target, nullptr);
    if (!target)
        return;
    ID3D11Resource* resource = nullptr;
    ID3D11Texture2D* window = nullptr;
    ID3D11Device* device = nullptr;
    target->GetResource(&resource);
    D3D11_RENDER_TARGET_VIEW_DESC vd{};
    target->GetDesc(&vd);
    D3D11_TEXTURE2D_DESC desc{};
    if (resource && SUCCEEDED(resource->QueryInterface(__uuidof(ID3D11Texture2D), reinterpret_cast<void**>(&window))))
        window->GetDesc(&desc);
    ctx->GetDevice(&device);
    if (window && device && desc.SampleDesc.Count == 1 && desc.Height >= kLines && desc.Width == 2 * desc.Height && MakeFixed(device) &&
        MakeLines(device, desc.Width, vd.Format)) {
        for (UINT i = 0; i < kLines; ++i) {
            const UINT y = (2 * i + 1) * desc.Height / (2 * kLines);
            const D3D11_BOX line{0, y, 0, desc.Width, y + 1, 1};
            ctx->CopySubresourceRegion(g.lines, 0, 0, i, 0, window, 0, &line);
        }
        Saved saved(ctx);
        const FLOAT none[4] = {};
        ID3D11ShaderResourceView* nothing = nullptr;
        ctx->HSSetShader(nullptr, nullptr, 0);
        ctx->DSSetShader(nullptr, nullptr, 0);
        ctx->GSSetShader(nullptr, nullptr, 0);
        ctx->IASetInputLayout(nullptr);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->OMSetDepthStencilState(g.noDepth, 0);
        ctx->RSSetState(g.raster);
        ctx->OMSetRenderTargets(1, &g.meansTarget, nullptr);
        ctx->OMSetBlendState(g.plain, none, 0xFFFFFFFF);
        const D3D11_VIEWPORT two{0.0f, 0.0f, 2.0f, 1.0f, 0.0f, 1.0f};
        ctx->RSSetViewports(1, &two);
        ctx->VSSetShader(g.meanVs, nullptr, 0);
        ctx->PSSetShader(g.meanPs, nullptr, 0);
        ctx->PSSetShaderResources(0, 1, &g.linesView);
        ctx->Draw(3, 0);
        if (mode == 1) {
            ctx->OMSetRenderTargets(1, &target, nullptr);
            ctx->OMSetBlendState(g.over, none, 0xFFFFFFFF);
            ctx->VSSetShader(g.liftVs, nullptr, 0);
            ctx->PSSetShader(g.liftPs, nullptr, 0);
            ctx->VSSetShaderResources(0, 1, &g.meansView);
            const D3D11_VIEWPORT both{0.0f, 0.0f, static_cast<float>(desc.Width), static_cast<float>(desc.Height), 0.0f, 1.0f};
            ctx->RSSetViewports(1, &both);
            ctx->Draw(12, 0);
            ctx->VSSetShaderResources(0, 1, &nothing);
        }
        ctx->PSSetShaderResources(0, 1, &nothing);
        saved.PutBack(ctx);
        ReadBack(ctx, mode);
    }
    if (device)
        device->Release();
    if (window)
        window->Release();
    if (resource)
        resource->Release();
    target->Release();
}

}  // namespace flasheyes
