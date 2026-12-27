#include "laserdotdraw.h"

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <atomic>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>


namespace laserdotdraw {

// The dot's draw (laserdotmath.h Constants has the same layout, 352 bytes; ShadeAt does the pixel shader's sums on the CPU for the test).
// The vertex shader: the strip's 4 corners (NDC) by SV_VertexID, a triangle strip, no vertex buffer. The pixel shader: the depth where it is, the pixel's
// place in the draw's space from it, lit if it sits on the line inside the frustum, before the cut; a pixel turned down adds 0 (no discard, so the
// derivatives the surface's slant is taken from are there for every pixel).
const char kHlsl[] = R"(
cbuffer Dot : register(b0)
{
    row_major float4x4 g_invVp;
    float4 g_eye;       // O, the near plane n
    float4 g_forward;   // F, the depth's scale k: z = n / (k - d)
    float4 g_lineE;     // E, tNear
    float4 g_lineD;     // D, tFar
    float4 g_lineX;     // X, tan of the half angle
    float4 g_lineY;     // Y, the floor's half footprint in pixels
    float4 g_colour;    // red x brightness, the texture's shape (1) or the round one (0)
    float4 g_picture;   // 2 / W, 2 / H, a pixel's angle, the nearest world depth
    float4 g_extra;     // the first-person stencil bit, the lit floor, the viewport's left and top
    float4 g_corners[2];
    float4 g_spare[7];
};
Texture2D<float> g_depth : register(t0);
Texture2D<uint2> g_stencil : register(t1);
Texture2D<float4> g_shape : register(t2);
SamplerState g_clamp : register(s0);

float4 VS(uint id : SV_VertexID) : SV_Position
{
    float4 c = g_corners[id >> 1];
    float2 p = (id & 1) ? c.zw : c.xy;
    return float4(p, 0.5, 1.0);
}

float4 PS(float4 position : SV_Position) : SV_Target
{
    int3 at = int3(int2(position.xy), 0);
    float d = g_depth.Load(at);
    uint s = g_stencil.Load(at).g;
    float2 ndc = float2((position.x - g_extra.z) * g_picture.x - 1.0, 1.0 - (position.y - g_extra.w) * g_picture.y);
    float4 h = mul(g_invVp, float4(ndc, 0.5, 1.0));
    float3 ray = normalize(h.xyz / h.w - g_eye.xyz);
    float along = dot(ray, g_forward.xyz);
    float z = g_eye.w / max(g_forward.w - d, 1e-7);
    float3 P = g_eye.xyz + ray * (z / max(along, 1e-4));
    float3 n = cross(ddx(P), ddy(P));
    float nl = length(n);
    float lit = max(nl > 1e-20 ? abs(dot(n / nl, g_lineD.xyz)) : 1.0, g_extra.y);
    float3 toP = P - g_lineE.xyz;
    float t = dot(toP, g_lineD.xyz);
    float3 q = toP - t * g_lineD.xyz;
    float halfMetres = max(max(t * g_lineX.w, g_lineY.w * g_picture.z * length(P - g_eye.xyz)), 1e-9);
    float2 uv = float2(dot(q, g_lineX.xyz), dot(q, g_lineY.xyz)) / halfMetres;
    float shape = g_colour.w > 0.5 ? g_shape.SampleLevel(g_clamp, uv * float2(0.5, -0.5) + 0.5, 0).r : exp(-4.5 * dot(uv, uv));
    float r = t * g_lineX.w / halfMetres;
    uint bit = (uint)g_extra.x;
    bool off = d >= 1.0 || (bit != 0 && (s & bit) != 0) || z < g_picture.w || along <= 1e-4 || t < g_lineE.w || t > g_lineD.w ||
               abs(uv.x) > 1.0 || abs(uv.y) > 1.0;
    float3 rgb = g_colour.rgb * (shape * lit * r * r);
    return off ? float4(0.0, 0.0, 0.0, 0.0) : float4(rgb, 0.0);
}
)";

}  // namespace laserdotdraw

namespace {

std::mutex g_mutex;  // making, the depth views, the texture's copy
ID3DBlob* g_vsCode = nullptr;
ID3DBlob* g_psCode = nullptr;
std::string g_compileError;
std::atomic<bool> g_compiled{false}, g_compiling{false}, g_made{false}, g_haveTexture{false};
bool g_compileFailed = false, g_makeFailed = false;
ID3D11Device* g_device = nullptr;  // the device they were made on (only compared: not held)
ID3D11VertexShader* g_vs = nullptr;
ID3D11PixelShader* g_ps = nullptr;
ID3D11RasterizerState* g_raster = nullptr;
ID3D11BlendState* g_blend = nullptr;
ID3D11DepthStencilState* g_depthOff = nullptr;
ID3D11SamplerState* g_sampler = nullptr;
ID3D11Buffer* g_constants[2] = {};  // one for each eye (DEFAULT, written whole by UpdateSubresource: safe on deferred contexts)
ID3D11Texture2D* g_texture = nullptr;
ID3D11ShaderResourceView* g_textureView = nullptr;

// The depth's own views, for each depth texture met (4 at most; the oldest replaced). Each view holds its texture.
struct DepthViews {
    ID3D11Resource* texture = nullptr;  // (compared; held by the views)
    UINT width = 0, height = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    ID3D11ShaderResourceView* depth = nullptr;
    ID3D11ShaderResourceView* stencil = nullptr;
    uint32_t used = 0;
};
DepthViews g_views[4];
uint32_t g_useCount = 0;

template <typename T>
void SafeRelease(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

void DropViews() {
    for (DepthViews& v : g_views) {
        SafeRelease(v.depth);
        SafeRelease(v.stencil);
        v = DepthViews{};
    }
}

bool Readable(DXGI_FORMAT f) {
    return f == DXGI_FORMAT_R24G8_TYPELESS || f == DXGI_FORMAT_R32G8X24_TYPELESS;
}

// A view's texture and its description; false (nothing held) if it isn't a 2D texture.
bool TextureOf(ID3D11View* view, ID3D11Texture2D*& texture, D3D11_TEXTURE2D_DESC& desc) {
    texture = nullptr;
    if (!view)
        return false;
    ID3D11Resource* resource = nullptr;
    view->GetResource(&resource);
    if (!resource)
        return false;
    D3D11_RESOURCE_DIMENSION dimension = D3D11_RESOURCE_DIMENSION_UNKNOWN;
    resource->GetType(&dimension);
    if (dimension != D3D11_RESOURCE_DIMENSION_TEXTURE2D) {
        resource->Release();
        return false;
    }
    texture = static_cast<ID3D11Texture2D*>(resource);
    texture->GetDesc(&desc);
    return true;
}

// The depth's two views (depth, stencil) for this texture: made once, under g_mutex. Null on failure.
DepthViews* ViewsFor(ID3D11DeviceContext* ctx, ID3D11Texture2D* texture, const D3D11_TEXTURE2D_DESC& desc) {
    ++g_useCount;
    for (DepthViews& v : g_views)
        if (v.texture == texture && v.width == desc.Width && v.height == desc.Height && v.format == desc.Format && v.depth) {
            v.used = g_useCount;
            return &v;
        }
    DepthViews* slot = &g_views[0];
    for (DepthViews& v : g_views)
        if (v.used < slot->used)
            slot = &v;
    SafeRelease(slot->depth);
    SafeRelease(slot->stencil);
    *slot = DepthViews{};
    ID3D11Device* device = nullptr;
    ctx->GetDevice(&device);
    if (!device)
        return nullptr;
    const bool wide = desc.Format == DXGI_FORMAT_R32G8X24_TYPELESS;
    D3D11_SHADER_RESOURCE_VIEW_DESC d{};
    d.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
    d.Texture2D.MostDetailedMip = 0;
    d.Texture2D.MipLevels = 1;
    d.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
    HRESULT hr = device->CreateShaderResourceView(texture, &d, &slot->depth);
    d.Format = wide ? DXGI_FORMAT_X32_TYPELESS_G8X24_UINT : DXGI_FORMAT_X24_TYPELESS_G8_UINT;
    if (SUCCEEDED(hr))
        hr = device->CreateShaderResourceView(texture, &d, &slot->stencil);
    device->Release();
    if (FAILED(hr) || !slot->depth || !slot->stencil) {
        SafeRelease(slot->depth);
        SafeRelease(slot->stencil);
        return nullptr;
    }
    slot->texture = texture;
    slot->width = desc.Width, slot->height = desc.Height, slot->format = desc.Format;
    slot->used = g_useCount;
    return slot;
}

// A constant buffer slot 0 as bound (a range of a bigger one with D3D11.1), to be put back as it was.
struct BoundBuffer {
    ID3D11Buffer* buffer = nullptr;
    UINT first = 0, num = 0;
    bool part = false;
};
enum Stage { kVertex, kPixel };
BoundBuffer GetBuffer(ID3D11DeviceContext* ctx, ID3D11DeviceContext1* ctx1, Stage stage) {
    BoundBuffer b;
    if (ctx1) {
        if (stage == kVertex)
            ctx1->VSGetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.num);
        else
            ctx1->PSGetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.num);
    } else if (stage == kVertex) {
        ctx->VSGetConstantBuffers(0, 1, &b.buffer);
    } else {
        ctx->PSGetConstantBuffers(0, 1, &b.buffer);
    }
    if (b.buffer && ctx1) {
        D3D11_BUFFER_DESC d;
        b.buffer->GetDesc(&d);
        b.part = b.first != 0 || (b.num != 0 && b.num * 16 < d.ByteWidth);
    }
    return b;
}
void PutBuffer(ID3D11DeviceContext* ctx, ID3D11DeviceContext1* ctx1, Stage stage, BoundBuffer& b) {
    if (b.part && ctx1) {
        if (stage == kVertex)
            ctx1->VSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.num);
        else
            ctx1->PSSetConstantBuffers1(0, 1, &b.buffer, &b.first, &b.num);
    } else if (stage == kVertex) {
        ctx->VSSetConstantBuffers(0, 1, &b.buffer);
    } else {
        ctx->PSSetConstantBuffers(0, 1, &b.buffer);
    }
    SafeRelease(b.buffer);
}

void ReleaseObjects() {
    SafeRelease(g_vs);
    SafeRelease(g_ps);
    SafeRelease(g_raster);
    SafeRelease(g_blend);
    SafeRelease(g_depthOff);
    SafeRelease(g_sampler);
    SafeRelease(g_constants[0]);
    SafeRelease(g_constants[1]);
    SafeRelease(g_textureView);
    SafeRelease(g_texture);
    g_haveTexture = false;
    g_made = false;
    g_device = nullptr;
}

// RTV0 and what goes with it, as the dot's draw needs them.
struct Om {
    ID3D11RenderTargetView* rtvs[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11UnorderedAccessView* uavs[D3D11_PS_CS_UAV_REGISTER_COUNT] = {};
    void Take(ID3D11DeviceContext* ctx) {
        ctx->OMGetRenderTargetsAndUnorderedAccessViews(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, rtvs, &dsv, 0, D3D11_PS_CS_UAV_REGISTER_COUNT, uavs);
    }
    bool AnyUav() const {
        for (ID3D11UnorderedAccessView* u : uavs)
            if (u)
                return true;
        return false;
    }
    ~Om() {
        for (auto*& r : rtvs)
            SafeRelease(r);
        SafeRelease(dsv);
        for (auto*& u : uavs)
            SafeRelease(u);
    }
};

// RTV0 against the eye's picture: one target, R16G16B16A16_FLOAT, one sample, its viewport the whole of it, the eyes' size (or any, in the test).
int PictureVerdict(ID3D11DeviceContext* ctx, const Om& om, const laserdotdraw::Target& target, laserdotdraw::Seen& s) {
    s.rtvCount = 0;
    for (ID3D11RenderTargetView* r : om.rtvs)
        s.rtvCount += r ? 1u : 0u;
    D3D11_VIEWPORT viewports[D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE] = {};
    UINT count = D3D11_VIEWPORT_AND_SCISSORRECT_OBJECT_COUNT_PER_PIPELINE;
    ctx->RSGetViewports(&count, viewports);
    const D3D11_VIEWPORT& v = viewports[0];
    s.viewport[0] = v.TopLeftX, s.viewport[1] = v.TopLeftY, s.viewport[2] = v.Width, s.viewport[3] = v.Height, s.viewport[4] = v.MinDepth;
    s.viewport[5] = v.MaxDepth;
    if (!om.rtvs[0])
        return laserdotdraw::kNotEyesPicture;
    ID3D11Texture2D* texture = nullptr;
    D3D11_TEXTURE2D_DESC d{};
    if (!TextureOf(om.rtvs[0], texture, d))
        return laserdotdraw::kNotEyesPicture;
    texture->Release();
    s.rtvFormat = d.Format, s.width = d.Width, s.height = d.Height, s.samples = d.SampleDesc.Count;
    const UINT eyeWidth = target.anyPicture ? d.Width : static_cast<UINT>(target.eyeWidth > 0 ? target.eyeWidth : 0);
    const UINT eyeHeight = target.anyPicture ? d.Height : static_cast<UINT>(target.eyeHeight > 0 ? target.eyeHeight : 0);
    const bool sized = eyeWidth && eyeHeight && d.Width == eyeWidth && d.Height == eyeHeight;
    const bool whole = count >= 1 && v.TopLeftX == 0.0f && v.TopLeftY == 0.0f && v.Width == static_cast<float>(d.Width) &&
                       v.Height == static_cast<float>(d.Height);
    if (s.rtvCount != 1 || d.Format != DXGI_FORMAT_R16G16B16A16_FLOAT || !sized || !whole)
        return laserdotdraw::kNotEyesPicture;
    if (d.SampleDesc.Count != 1)
        return laserdotdraw::kSamples;
    return -1;
}

}  // namespace

namespace laserdotdraw {

const char* RefusalName(int r) {
    static const char* const names[kRefusals] = {
        "the shaders aren't made yet",
        "a geometry, hull or domain shader is bound",
        "unordered access views are bound to the output merger",
        "not into the eye's own picture (one R16G16B16A16_FLOAT target, its viewport the whole of it)",
        "more than one sample",
        "no depth bound (no DSV, none bound to the pixel shader)",
        "the depth isn't readable in place (its texture not typeless 24/8 or 32/8 with BIND_SHADER_RESOURCE, or not the picture's size)",
        "the depth's views couldn't be made",
    };
    return r >= 0 && r < kRefusals ? names[r] : "?";
}

bool Compile(const char** error) {
    {
        std::lock_guard lock(g_mutex);
        if (g_compiled.load(std::memory_order_acquire) || g_compileFailed) {
            if (error)
                *error = g_compileError.c_str();
            return g_compiled.load(std::memory_order_acquire);
        }
    }
    // (The compiler run with no lock held: ReleaseViews, or a second caller, never waits the 20-50 ms it takes.)
    if (g_compiling.exchange(true, std::memory_order_acq_rel)) {
        if (error)
            *error = "";
        return false;  // (another thread is compiling them)
    }
    ID3DBlob* vsCode = nullptr;
    ID3DBlob* psCode = nullptr;
    ID3DBlob* errors = nullptr;
    std::string words;
    const SIZE_T size = sizeof(kHlsl) - 1;
    bool ok = SUCCEEDED(D3DCompile(kHlsl, size, "laserdot", nullptr, nullptr, "VS", "vs_4_0", 0, 0, &vsCode, &errors)) && vsCode;
    if (errors) {
        words.assign(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
        errors->Release();
        errors = nullptr;
    }
    if (ok) {
        ok = SUCCEEDED(D3DCompile(kHlsl, size, "laserdot", nullptr, nullptr, "PS", "ps_4_0", 0, 0, &psCode, &errors)) && psCode;
        if (errors) {
            words.append(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize());
            errors->Release();
        }
    }
    std::lock_guard lock(g_mutex);
    g_compileError = words;
    if (ok) {
        g_vsCode = vsCode;
        g_psCode = psCode;
    } else {
        SafeRelease(vsCode);
        SafeRelease(psCode);
        g_compileFailed = true;
    }
    g_compiled.store(ok, std::memory_order_release);
    g_compiling.store(false, std::memory_order_release);
    if (error)
        *error = g_compileError.c_str();
    return ok;
}

bool CompileFailed(const char** error) {
    std::lock_guard lock(g_mutex);
    if (error)
        *error = g_compileFailed ? g_compileError.c_str() : "";
    return g_compileFailed;
}

bool Compiled() {
    return g_compiled.load(std::memory_order_acquire);
}

bool Make(ID3D11Device* device) {
    if (!device || !Compiled())
        return false;
    std::lock_guard lock(g_mutex);
    if (g_made.load(std::memory_order_acquire) && g_device == device)
        return true;
    if (g_makeFailed && g_device == device)
        return false;
    ReleaseObjects();
    DropViews();
    g_device = device;
    bool ok = SUCCEEDED(device->CreateVertexShader(g_vsCode->GetBufferPointer(), g_vsCode->GetBufferSize(), nullptr, &g_vs)) &&
              SUCCEEDED(device->CreatePixelShader(g_psCode->GetBufferPointer(), g_psCode->GetBufferSize(), nullptr, &g_ps));
    if (ok) {
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID;
        r.CullMode = D3D11_CULL_NONE;
        r.DepthClipEnable = FALSE;
        r.ScissorEnable = FALSE;
        ok = SUCCEEDED(device->CreateRasterizerState(&r, &g_raster));
    }
    if (ok) {
        D3D11_BLEND_DESC b{};
        b.RenderTarget[0].BlendEnable = TRUE;
        b.RenderTarget[0].SrcBlend = D3D11_BLEND_ONE;
        b.RenderTarget[0].DestBlend = D3D11_BLEND_ONE;
        b.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        b.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ZERO;
        b.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ONE;
        b.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        b.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_RED | D3D11_COLOR_WRITE_ENABLE_GREEN | D3D11_COLOR_WRITE_ENABLE_BLUE;
        ok = SUCCEEDED(device->CreateBlendState(&b, &g_blend));
    }
    if (ok) {
        D3D11_DEPTH_STENCIL_DESC d{};
        d.DepthEnable = FALSE;
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        d.DepthFunc = D3D11_COMPARISON_ALWAYS;
        d.StencilEnable = FALSE;
        ok = SUCCEEDED(device->CreateDepthStencilState(&d, &g_depthOff));
    }
    if (ok) {
        D3D11_SAMPLER_DESC s{};
        s.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
        s.MaxAnisotropy = 1;
        s.ComparisonFunc = D3D11_COMPARISON_NEVER;
        s.MaxLOD = D3D11_FLOAT32_MAX;
        ok = SUCCEEDED(device->CreateSamplerState(&s, &g_sampler));
    }
    for (int eye = 0; ok && eye < 2; ++eye) {
        D3D11_BUFFER_DESC b{};
        b.ByteWidth = sizeof(laserdot::Constants);
        b.Usage = D3D11_USAGE_DEFAULT;
        b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        ok = SUCCEEDED(device->CreateBuffer(&b, nullptr, &g_constants[eye])) && g_constants[eye];
    }
    if (!ok) {
        ReleaseObjects();
        g_device = device;
        g_makeFailed = true;
        return false;
    }
    g_makeFailed = false;
    g_made.store(true, std::memory_order_release);
    return true;
}

bool Made() {
    return g_made.load(std::memory_order_acquire);
}

void Release() {
    std::lock_guard lock(g_mutex);
    ReleaseObjects();
    DropViews();
    g_makeFailed = false;
}

void ReleaseViews() {
    std::lock_guard lock(g_mutex);
    DropViews();
}

bool IntoEyesPicture(ID3D11DeviceContext* ctx, const Target& target, Seen* seen) {
    Om om;
    om.Take(ctx);
    Seen local;
    return PictureVerdict(ctx, om, target, seen ? *seen : local) < 0;
}

bool DrawDot(ID3D11DeviceContext* ctx, int eye, const laserdot::Constants& constants, const Target& target, const DrawFn& draw, int* why, Seen* seen) {
    Seen local;
    Seen& s = seen ? *seen : local;
    const auto refuse = [&](int r) {
        if (why)
            *why = r;
        return false;
    };
    if (!ctx || !Made() || eye < 0 || eye > 1)
        return refuse(kNotMade);
    // The picture first: a draw into another (the G-buffer) is parked for the eye's sky by the caller, whatever else is bound there.
    Om om;
    om.Take(ctx);
    if (const int verdict = PictureVerdict(ctx, om, target, s); verdict >= 0)
        return refuse(verdict);
    {
        ID3D11GeometryShader* gs = nullptr;
        ID3D11HullShader* hs = nullptr;
        ID3D11DomainShader* ds = nullptr;
        ctx->GSGetShader(&gs, nullptr, nullptr);
        ctx->HSGetShader(&hs, nullptr, nullptr);
        ctx->DSGetShader(&ds, nullptr, nullptr);
        const bool stages = gs || hs || ds;
        SafeRelease(gs);
        SafeRelease(hs);
        SafeRelease(ds);
        if (stages)
            return refuse(kStages);
    }
    if (om.AnyUav())
        return refuse(kUavs);
    // The depth: the DSV's texture, or (no DSV: the sky's draw reads it) one bound to the pixel shader, the picture's size, as a whole 2D texture.
    ID3D11Texture2D* depthTexture = nullptr;
    D3D11_TEXTURE2D_DESC depthDesc{};
    s.depthFromShader = false;
    if (om.dsv) {
        D3D11_DEPTH_STENCIL_VIEW_DESC d{};
        om.dsv->GetDesc(&d);
        s.dsvFlags = d.Flags;
        if (d.ViewDimension != D3D11_DSV_DIMENSION_TEXTURE2D || d.Texture2D.MipSlice != 0 || !TextureOf(om.dsv, depthTexture, depthDesc))
            return refuse(kDepthNotReadable);
    } else {
        ID3D11ShaderResourceView* bound[D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT] = {};
        ctx->PSGetShaderResources(0, D3D11_COMMONSHADER_INPUT_RESOURCE_SLOT_COUNT, bound);
        for (ID3D11ShaderResourceView*& v : bound) {
            if (!v)
                continue;
            D3D11_SHADER_RESOURCE_VIEW_DESC d{};
            v->GetDesc(&d);
            ID3D11Texture2D* t = nullptr;
            D3D11_TEXTURE2D_DESC td{};
            if (!depthTexture && d.ViewDimension == D3D11_SRV_DIMENSION_TEXTURE2D && TextureOf(v, t, td)) {
                if (Readable(td.Format) && td.Width == s.width && td.Height == s.height)
                    depthTexture = t, depthDesc = td;
                else
                    t->Release();
            }
            SafeRelease(v);
        }
        if (!depthTexture)
            return refuse(kNoDepth);
        s.depthFromShader = true;
    }
    s.depthFormat = depthDesc.Format;
    if (!Readable(depthDesc.Format) || !(depthDesc.BindFlags & D3D11_BIND_SHADER_RESOURCE) || depthDesc.SampleDesc.Count != 1 || depthDesc.ArraySize != 1 ||
        depthDesc.Width != s.width || depthDesc.Height != s.height) {
        depthTexture->Release();
        return refuse(kDepthNotReadable);
    }
    ID3D11ShaderResourceView* ours[3] = {};
    {
        std::lock_guard lock(g_mutex);
        DepthViews* views = ViewsFor(ctx, depthTexture, depthDesc);
        if (views) {
            ours[0] = views->depth, ours[1] = views->stencil;
            ours[0]->AddRef(), ours[1]->AddRef();  // (held through the draw: another thread may replace the cache's)
        }
        if (g_haveTexture.load(std::memory_order_acquire) && g_textureView)
            ours[2] = g_textureView, ours[2]->AddRef();
    }
    depthTexture->Release();
    if (!ours[0] || !ours[1]) {
        SafeRelease(ours[0]);
        SafeRelease(ours[1]);
        SafeRelease(ours[2]);
        return refuse(kNoViews);
    }

    // What this changes, saved.
    ID3D11DeviceContext1* ctx1 = nullptr;
    if (FAILED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))))
        ctx1 = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ctx->IAGetInputLayout(&layout);
    D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ctx->IAGetPrimitiveTopology(&topology);
    ID3D11VertexShader* vs = nullptr;
    ctx->VSGetShader(&vs, nullptr, nullptr);
    BoundBuffer vsBuffer = GetBuffer(ctx, ctx1, kVertex);
    ID3D11PixelShader* ps = nullptr;
    ctx->PSGetShader(&ps, nullptr, nullptr);
    BoundBuffer psBuffer = GetBuffer(ctx, ctx1, kPixel);
    ID3D11ShaderResourceView* srvs[3] = {};
    ctx->PSGetShaderResources(0, 3, srvs);
    ID3D11SamplerState* sampler = nullptr;
    ctx->PSGetSamplers(0, 1, &sampler);
    ID3D11RasterizerState* raster = nullptr;
    ctx->RSGetState(&raster);
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4] = {};
    UINT mask = 0;
    ctx->OMGetBlendState(&blend, factor, &mask);
    ID3D11DepthStencilState* depthState = nullptr;
    UINT ref = 0;
    ctx->OMGetDepthStencilState(&depthState, &ref);

    // The dot's own. The target before the depth is bound to be read: with its DSV still bound, the depth's views would be taken off again.
    ctx->UpdateSubresource(g_constants[eye], 0, nullptr, &constants, 0, 0);
    ctx->IASetInputLayout(nullptr);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    ctx->VSSetShader(g_vs, nullptr, 0);
    ctx->VSSetConstantBuffers(0, 1, &g_constants[eye]);
    ctx->PSSetShader(g_ps, nullptr, 0);
    ctx->PSSetConstantBuffers(0, 1, &g_constants[eye]);
    ctx->RSSetState(g_raster);
    ctx->OMSetRenderTargets(1, &om.rtvs[0], nullptr);
    static const FLOAT kNoFactor[4] = {0.0f, 0.0f, 0.0f, 0.0f};
    ctx->OMSetBlendState(g_blend, kNoFactor, 0xFFFFFFFFu);
    ctx->OMSetDepthStencilState(g_depthOff, 0);
    ctx->PSSetShaderResources(0, 3, ours);
    ctx->PSSetSamplers(0, 1, &g_sampler);
    draw(4, 0);

    // Put back: the pixel shader's views first (the depth no longer read when its DSV returns), then the targets, and the rest.
    ctx->PSSetShaderResources(0, 3, srvs);
    ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, om.rtvs, om.dsv);
    ctx->OMSetBlendState(blend, factor, mask);
    ctx->OMSetDepthStencilState(depthState, ref);
    ctx->RSSetState(raster);
    ctx->PSSetSamplers(0, 1, &sampler);
    PutBuffer(ctx, ctx1, kPixel, psBuffer);
    ctx->PSSetShader(ps, nullptr, 0);
    PutBuffer(ctx, ctx1, kVertex, vsBuffer);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->IASetPrimitiveTopology(topology);
    ctx->IASetInputLayout(layout);

    for (auto*& v : srvs)
        SafeRelease(v);
    for (auto*& v : ours)
        SafeRelease(v);
    SafeRelease(sampler);
    SafeRelease(raster);
    SafeRelease(blend);
    SafeRelease(depthState);
    SafeRelease(ps);
    SafeRelease(vs);
    SafeRelease(layout);
    SafeRelease(ctx1);
    if (why)
        *why = -1;
    return true;
}

bool TakeTexture(ID3D11DeviceContext* ctx, ID3D11ShaderResourceView* game) {
    if (g_haveTexture.load(std::memory_order_acquire))
        return true;
    if (!ctx || !game || !Made())
        return false;
    ID3D11Texture2D* theirs = nullptr;
    D3D11_TEXTURE2D_DESC desc{};
    if (!TextureOf(game, theirs, desc))
        return false;
    std::lock_guard lock(g_mutex);
    bool ok = false;
    if (!g_texture && desc.SampleDesc.Count == 1 && desc.Width && desc.Height && desc.Width <= 2048 && desc.Height <= 2048) {
        D3D11_TEXTURE2D_DESC mine = desc;
        mine.Usage = D3D11_USAGE_DEFAULT;
        mine.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        mine.CPUAccessFlags = 0;
        mine.MiscFlags = 0;
        ID3D11Device* device = nullptr;
        ctx->GetDevice(&device);
        if (device) {
            ok = SUCCEEDED(device->CreateTexture2D(&mine, nullptr, &g_texture)) && g_texture &&
                 SUCCEEDED(device->CreateShaderResourceView(g_texture, nullptr, &g_textureView)) && g_textureView;
            device->Release();
        }
        if (ok) {
            ctx->CopyResource(g_texture, theirs);
            g_haveTexture.store(true, std::memory_order_release);
        } else {
            SafeRelease(g_textureView);
            SafeRelease(g_texture);
        }
    }
    theirs->Release();
    return ok || g_haveTexture.load(std::memory_order_acquire);
}

bool HaveTexture() {
    return g_haveTexture.load(std::memory_order_acquire);
}

void Describe(ID3D11DeviceContext* ctx, char* out, size_t size) {
    if (!out || !size)
        return;
    out[0] = 0;
    if (!ctx)
        return;
    Om om;
    om.Take(ctx);
    Seen s;
    Target any;
    any.anyPicture = true;
    PictureVerdict(ctx, om, any, s);
    unsigned dsvFormat = 0, dsvFlags = 0, depthTexFormat = 0;
    if (om.dsv) {
        D3D11_DEPTH_STENCIL_VIEW_DESC d{};
        om.dsv->GetDesc(&d);
        dsvFormat = d.Format, dsvFlags = d.Flags;
        ID3D11Texture2D* t = nullptr;
        D3D11_TEXTURE2D_DESC td{};
        if (TextureOf(om.dsv, t, td)) {
            depthTexFormat = td.Format;
            t->Release();
        }
    }
    unsigned depthOn = 0, depthWrite = 0, depthFunc = 0, stencilOn = 0, readMask = 0, writeMask = 0, ref = 0;
    {
        ID3D11DepthStencilState* state = nullptr;
        ctx->OMGetDepthStencilState(&state, &ref);
        if (state) {
            D3D11_DEPTH_STENCIL_DESC d;
            state->GetDesc(&d);
            depthOn = d.DepthEnable, depthWrite = d.DepthWriteMask, depthFunc = d.DepthFunc, stencilOn = d.StencilEnable;
            readMask = d.StencilReadMask, writeMask = d.StencilWriteMask;
            state->Release();
        } else {
            depthOn = 1, depthWrite = 1, depthFunc = D3D11_COMPARISON_LESS;  // (none bound: D3D11's default)
        }
    }
    unsigned blendOn = 0, src = 0, dest = 0, op = 0, colourMask = 15;
    {
        ID3D11BlendState* state = nullptr;
        FLOAT factor[4];
        UINT mask = 0;
        ctx->OMGetBlendState(&state, factor, &mask);
        if (state) {
            D3D11_BLEND_DESC d;
            state->GetDesc(&d);
            blendOn = d.RenderTarget[0].BlendEnable, src = d.RenderTarget[0].SrcBlend, dest = d.RenderTarget[0].DestBlend;
            op = d.RenderTarget[0].BlendOp, colourMask = d.RenderTarget[0].RenderTargetWriteMask;
            state->Release();
        }
    }
    std::snprintf(out, size,
                  "targets %u (the first format %u, %u x %u, %u samples), depth view format %u on texture format %u (read-only flags %u)%s; viewport "
                  "%.0f %.0f %.0f x %.0f, depth %.2f-%.2f; depth %s, write %u, func %u; stencil %s, ref %u, masks %02X/%02X; blend %s (src %u, dest %u, "
                  "op %u, mask %X)",
                  s.rtvCount, s.rtvFormat, s.width, s.height, s.samples, dsvFormat, depthTexFormat, dsvFlags, om.dsv ? "" : " (no DSV)", s.viewport[0],
                  s.viewport[1], s.viewport[2], s.viewport[3], s.viewport[4], s.viewport[5], depthOn ? "on" : "off", depthWrite, depthFunc,
                  stencilOn ? "on" : "off", ref, readMask, writeMask, blendOn ? "on" : "off", src, dest, op, colourMask);
}

}  // namespace laserdotdraw
