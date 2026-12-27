#include "seenplacesdraw.h"

#include <d3dcompiler.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <string>
#include <thread>

#include "gripicon.h"

namespace {

using seenplaces::kPatch;
using seenplaces::kPatches;

const char kHlsl[] = R"(
cbuffer C : register(b0) {
    float4 right, up, back;      // the head's axes in the world; up's w: how near a world is; back's: how far aside of a place still tells of it
    float4 eye;                  // this eye; w: how many patches
    float4 window;               // the picture's half width and height a metre off; how far its middle is moved
    float4 depths;               // near * k, k, the picture's size
    float4 rule;                 // how near before the plane is drawn, the square's side, the seed, whether there are marks
    struct { float4 at, across, up, normal; } patches[8];  // (the normal's w: how near behind the plane is drawn)
};
Texture2D<float> Depth : register(t0);
Texture2D<uint2> Marks : register(t1);
RWBuffer<uint> Out : register(u0);
float Rand(float3 p) { return frac(sin(dot(p, float3(12.9898, 78.233, 37.719))) * 43758.5453); }
float Far(int3 texel) { return depths.x / max(depths.y - Depth.Load(texel), 1e-7); }
bool Mine(int3 texel) { return rule.w > 0.5 && (Marks.Load(texel).g & 32u); }  // (his own hands and gun)
// A place (from the eye): 0 before what's drawn there, 1 behind it (gap: how far along the line of sight; at: what's drawn, from the eye), 2 not known.
uint Seen(float3 v, out float gap, out float3 at) {
    gap = 0;
    at = v;
    const float z = -dot(v, back.xyz);
    if (z < 0.07)
        return 2;
    const float2 s = float2(dot(v, right.xyz) / window.x, dot(v, up.xyz) / window.y) / z - window.zw;
    if (any(abs(s) >= 1.0))
        return 2;
    const int3 texel = int3(float2(0.5 + 0.5 * s.x, 0.5 - 0.5 * s.y) * depths.zw, 0);
    if (Mine(texel))
        return 2;
    const float share = Far(texel) / z;
    if (share >= 1.0)
        return 0;
    at = v * share;
    gap = length(v - at);
    return 1;
}
// (Eight threads a cell, eight of its 64 places each, put together at the end: one after another they'd keep the card waiting ten times as long.)
groupshared uint g_sums[512], g_lines[512];  // drawn, nothing, hidden; free, met, lost: a byte each
groupshared float2 g_near[512];
[numthreads(8, 8, 8)]
void CS(uint3 g : SV_GroupID, uint3 t : SV_GroupThreadID) {
    const uint cell = t.y * 8 + t.x, mine = cell * 8 + t.z;
    uint a_, sums = 0, lines = 0;
    float2 nearest = 0.8;
    if (g.x == (uint)eye.w) {  // (the last: whether there's a world in this picture at all, 32 by 32 places)
        uint near = 0, some = 0;
        [loop] for (uint i = t.z * 2; i < t.z * 2 + 2; ++i) {
            const int3 texel = int3((float2(t.x * 4 + (i & 3), t.y * 4 + (i >> 2)) + 0.5) / 32.0 * depths.zw, 0);
            near += !Mine(texel) && Far(texel) < up.w;
            some += !Mine(texel) && depths.y - Depth.Load(texel) > 1.1 * (depths.y - 1.0);  // (short of the far plane)
        }
        g_sums[mine] = near | some << 8;
        GroupMemoryBarrierWithGroupSync();
        if (t.z == 0) {
            [unroll] for (a_ = 0; a_ < 8; ++a_)
                sums += g_sums[cell * 8 + a_];
            Out[g.x * 64 + cell] = sums;
        }
        return;
    }
    uint drawn = 0, nothing = 0, hidden = 0;
    uint free = 0, met = 0, lost = 0;  // (the lines straight in behind the plane)
    float surface = 0.8, sight = 0.8;
    const float3 n = patches[g.x].normal.xyz;
    const float3 across = patches[g.x].across.xyz, up2 = patches[g.x].up.xyz;
    const float3 middle = patches[g.x].at.xyz + across * t.x + up2 * t.y;
    const float3 toEye = eye.xyz - middle;
    if (g.x < (uint)eye.w && dot(n, toEye) > 0.15 * length(toEye)) {  // (seen from its front, not along its face)
        const float3 a = normalize(across), b = normalize(up2);
        [loop] for (uint row = 0; row < 8; ++row) {
            const uint i = row * 8 + ((row + t.z) & 7);
            const float3 key = float3(t.x + 8 * t.y, i, rule.z + 17.0 * g.x);
            const float2 o = ((float2(i & 7, i >> 3) + float2(Rand(key), Rand(key.zxy))) / 8.0 - 0.5) * rule.y;
            const float3 p = middle + a * o.x + b * o.y, v = p - eye.xyz;
            const float z = -dot(v, back.xyz);
            if (z < 0.07)
                continue;
            const float2 at = float2(dot(v, right.xyz) / window.x, dot(v, up.xyz) / window.y) / z - window.zw;
            if (any(abs(at) >= 1.0))
                continue;
            const int3 texel = int3(float2(0.5 + 0.5 * at.x, 0.5 - 0.5 * at.y) * depths.zw, 0);
            if (Mine(texel)) {
                ++hidden;
                continue;
            }
            const float off = dot(n, v) * (Far(texel) / z - 1.0);  // (what's drawn there: off the plane, towards the eye)
            if (off <= rule.x && off >= -patches[g.x].normal.w) {
                if (length(v) * abs(Far(texel) / z - 1.0) < back.w)  // (at the plane, but off to the side: the ground at the wall's foot, seen steeply through it: no news)
                    ++drawn;
            } else if (off > 0.0)
                ++hidden;
            else {
                ++nothing;
                if ((row & 3) != (t.z & 3))  // (two lines a thread, all over the square)
                    continue;
                float lo = 0.0, hi = 0.0, gap;
                float3 there;
                uint is = 0;
                [loop] for (uint k = 1; k <= 16 && !is; ++k) {
                    is = Seen(v - n * (0.05 * k), gap, there);
                    if (is)
                        hi = 0.05 * k;
                    else
                        lo = 0.05 * k;
                }
                if (is == 1) {  // (where just: to 6 mm)
                    [loop] for (uint h = 0; h < 3; ++h) {
                        const float half_ = 0.5 * (lo + hi);
                        const uint m = Seen(v - n * half_, gap, there);
                        if (m == 1)
                            hi = half_;
                        else
                            lo = half_;
                    }
                    Seen(v - n * hi, gap, there);
                    const float deep = dot(n, v - there);
                    if (gap < 0.06) {
                        ++met;
                        surface = min(surface, clamp(deep, lo, hi));
                    } else if (deep > 0.0) {
                        ++lost;
                        sight = min(sight, hi);
                    }
                } else if (is == 0)
                    ++free;
            }
        }
    }
    g_sums[mine] = drawn | nothing << 8 | hidden << 16;
    g_lines[mine] = free | met << 8 | lost << 16;
    g_near[mine] = float2(surface, sight);
    GroupMemoryBarrierWithGroupSync();
    if (t.z)
        return;
    [unroll] for (a_ = 0; a_ < 8; ++a_) {
        sums += g_sums[cell * 8 + a_], lines += g_lines[cell * 8 + a_];
        nearest = min(nearest, g_near[cell * 8 + a_]);
    }
    free = lines & 255, met = lines >> 8 & 255, lost = lines >> 16, surface = nearest.x, sight = nearest.y;
    uint behind = 255;
    const uint known = free + met + lost;
    if (known < 3)
        behind = 254;
    else if (met * 2 >= known)
        behind = clamp((uint)(surface * 200.0 + 0.5), 1, 160);
    else if ((met + lost) * 2 >= known)
        behind = 160 + clamp((uint)(sight * 100.0 + 0.5), 1, 80);
    Out[g.x * 64 + cell] = sums | behind << 24;
}
)";

struct Constants {
    float right[4], up[4], back[4], eye[4], window[4], depths[4], rule[4];
    struct {
        float at[4], across[4], up[4], normal[4];
    } patches[kPatches];
};
static_assert(kPatches == 8 && kPatch == 8 && seenplaces::kSamples == 64 && seenplaces::kBehindFar == 0.80f && seenplaces::kHalves == 160 && seenplaces::kNotKnown == 254);  // (the shader's own numbers)

template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

std::atomic<int> g_code{0};  // 0 not asked for, 1 being compiled, 2 there, 3 failed
ID3DBlob* g_blob = nullptr;
std::string g_error;

ID3D11Device* g_device = nullptr;  // (whose the rest is; not held)
bool g_ready = false, g_failed = false;
ID3D11ComputeShader* g_shader = nullptr;
ID3D11Buffer *g_constants = nullptr, *g_counts = nullptr;
ID3D11UnorderedAccessView* g_countsView = nullptr;
ID3D11Texture2D* g_depth = nullptr;  // (held by its views)
ID3D11ShaderResourceView *g_depthView = nullptr, *g_marksView = nullptr;
struct Ring {
    static constexpr int kOf = 12;  // (two a picture: six pictures late at the most)
    ID3D11Buffer* buffer[kOf] = {};
    seenplaces::Asked asked[kOf];
    bool filled[kOf] = {};
    int in = 0, out = 0;
} g_ring;
uint32_t g_seed = 0;

bool Make(ID3D11Device* device) {
    if (device->GetFeatureLevel() < D3D_FEATURE_LEVEL_11_0 || FAILED(device->CreateComputeShader(g_blob->GetBufferPointer(), g_blob->GetBufferSize(), nullptr, &g_shader)))
        return false;
    const UINT bytes = (kPatches + 1) * kPatch * kPatch * 4;
    D3D11_BUFFER_DESC c{sizeof(Constants), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0}, o{bytes, D3D11_USAGE_DEFAULT, D3D11_BIND_UNORDERED_ACCESS, 0, 0, 0},
        s{bytes, D3D11_USAGE_STAGING, 0, D3D11_CPU_ACCESS_READ, 0, 0};
    D3D11_UNORDERED_ACCESS_VIEW_DESC v{};
    v.Format = DXGI_FORMAT_R32_UINT, v.ViewDimension = D3D11_UAV_DIMENSION_BUFFER, v.Buffer.NumElements = bytes / 4;
    if (FAILED(device->CreateBuffer(&c, nullptr, &g_constants)) || FAILED(device->CreateBuffer(&o, nullptr, &g_counts)) || FAILED(device->CreateUnorderedAccessView(g_counts, &v, &g_countsView)))
        return false;
    for (ID3D11Buffer*& b : g_ring.buffer)
        if (FAILED(device->CreateBuffer(&s, nullptr, &b)))
            return false;
    return true;
}

// What the look puts in the compute stage, as it was; and an eye's depth, if it's bound to be drawn on, let go of meanwhile (else it can't be read).
struct Kept {
    ID3D11DeviceContext* ctx;
    ID3D11ComputeShader* cs = nullptr;
    ID3D11Buffer* buffer = nullptr;
    ID3D11ShaderResourceView* views[2] = {};
    ID3D11UnorderedAccessView* out = nullptr;
    ID3D11RenderTargetView* targets[D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    bool unbound = false;
    Kept(ID3D11DeviceContext* c, ID3D11Texture2D* depth) : ctx(c) {
        ctx->CSGetShader(&cs, nullptr, nullptr);
        ctx->CSGetConstantBuffers(0, 1, &buffer);
        ctx->CSGetShaderResources(0, 2, views);
        ctx->CSGetUnorderedAccessViews(0, 1, &out);
        ctx->OMGetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, &dsv);
        if (dsv) {
            ID3D11Resource* of = nullptr;
            dsv->GetResource(&of);
            unbound = of == depth;
            Let(of);
        }
        if (unbound)
            ctx->OMSetRenderTargets(0, nullptr, nullptr);
    }
    ~Kept() {
        ID3D11ShaderResourceView* const none[2] = {};
        ID3D11UnorderedAccessView* const no = nullptr;
        const UINT keep = static_cast<UINT>(-1);
        ctx->CSSetShaderResources(0, 2, none);
        ctx->CSSetUnorderedAccessViews(0, 1, &no, &keep);
        if (unbound)
            ctx->OMSetRenderTargets(D3D11_SIMULTANEOUS_RENDER_TARGET_COUNT, targets, dsv);
        ctx->CSSetShader(cs, nullptr, 0);
        ctx->CSSetConstantBuffers(0, 1, &buffer);
        ctx->CSSetShaderResources(0, 2, views);
        ctx->CSSetUnorderedAccessViews(0, 1, &out, &keep);
        Let(cs), Let(buffer), Let(views[0]), Let(views[1]), Let(out), Let(dsv);
        for (ID3D11RenderTargetView*& t : targets)
            Let(t);
    }
};

}  // namespace

namespace seenplacesdraw {

void Start() {
    int no = 0;
    if (!g_code.compare_exchange_strong(no, 1))
        return;
    std::thread([] {
        ID3DBlob* errors = nullptr;
        const HRESULT hr = D3DCompile(kHlsl, sizeof(kHlsl) - 1, "seenplaces", nullptr, nullptr, "CS", "cs_5_0", 0, 0, &g_blob, &errors);
        if (FAILED(hr))
            g_error = errors ? std::string(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize()) : "its shader didn't compile";
        Let(errors);
        g_code.store(SUCCEEDED(hr) ? 2 : 3, std::memory_order_release);
    }).detach();
}

bool Ready(ID3D11Device* device, const char** why) {
    if (why)
        *why = nullptr;
    const int code = g_code.load(std::memory_order_acquire);
    if (!device || code < 2)
        return false;
    if (g_device != device) {
        Release();
        g_device = device;
    }
    if (!g_ready && !g_failed) {
        g_failed = code == 3 || !Make(device);
        g_ready = !g_failed;
        if (g_failed && g_error.empty())
            g_error = "its shader or a buffer couldn't be made on this card";
    }
    if (why && g_failed)
        *why = g_error.c_str();
    return g_ready;
}

bool Look(ID3D11DeviceContext* ctx, int eye, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane, const seenplaces::Asked& asked, const char** why) {
    const auto no = [&](const char* w) {
        if (why)
            *why = w;
        return false;
    };
    if (!g_ready || !ctx || eye < 0 || eye > 1 || asked.n <= 0)
        return no("nothing to look at");
    if (!depth)
        return no("the eye's depth isn't known");
    if (!(nearPlane > 0.0f && farPlane > nearPlane) || !(camera.fov > 0.1f))
        return no("the camera's numbers aren't sane");
    D3D11_TEXTURE2D_DESC d;
    depth->GetDesc(&d);
    const bool wide = d.Format == DXGI_FORMAT_R32G8X24_TYPELESS, narrow = d.Format == DXGI_FORMAT_R24G8_TYPELESS, plain = d.Format == DXGI_FORMAT_R32_TYPELESS;
    if ((!wide && !narrow && !plain) || !(d.BindFlags & D3D11_BIND_SHADER_RESOURCE) || d.SampleDesc.Count != 1 || d.ArraySize != 1 || d.Width < 64)
        return no("the eye's depth can't be read");
    if (g_depth != depth) {
        Let(g_depthView), Let(g_marksView);
        g_depth = nullptr;
        D3D11_SHADER_RESOURCE_VIEW_DESC v{};
        v.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D, v.Texture2D.MipLevels = 1;
        v.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : narrow ? DXGI_FORMAT_R24_UNORM_X8_TYPELESS : DXGI_FORMAT_R32_FLOAT;
        if (FAILED(g_device->CreateShaderResourceView(depth, &v, &g_depthView)))
            return no("the eye's depth can't be read");
        v.Format = wide ? DXGI_FORMAT_X32_TYPELESS_G8X24_UINT : DXGI_FORMAT_X24_TYPELESS_G8_UINT;
        if (!plain && FAILED(g_device->CreateShaderResourceView(depth, &v, &g_marksView)))
            g_marksView = nullptr;
        g_depth = depth;
    }
    if (g_ring.filled[g_ring.in])
        return no("the looks before aren't back yet");
    Constants c{};
    const float k = farPlane / (farPlane - nearPlane), h = std::tan(0.5f * camera.fov);
    for (int i = 0; i < 3; ++i) {
        c.right[i] = camera.rows[i], c.up[i] = camera.rows[3 + i], c.back[i] = camera.rows[6 + i];
        c.eye[i] = camera.eye[i] + camera.rows[i] * camera.along[eye];
    }
    c.eye[3] = static_cast<float>(asked.n), c.up[3] = seenplaces::kWorldFar, c.back[3] = seenplaces::kAside;
    c.window[0] = h * camera.aspect, c.window[1] = h, c.window[2] = 2.0f * camera.off[eye][0], c.window[3] = 2.0f * camera.off[eye][1];
    c.depths[0] = nearPlane * k, c.depths[1] = k, c.depths[2] = static_cast<float>(d.Width), c.depths[3] = static_cast<float>(d.Height);
    g_seed = (g_seed + 1) % 509;
    c.rule[0] = seenplaces::kNear, c.rule[1] = seenplaces::kSpan, c.rule[2] = static_cast<float>(g_seed), c.rule[3] = g_marksView ? 1.0f : 0.0f;
    for (int p = 0; p < asked.n && p < kPatches; ++p)
        c.patches[p].normal[3] = asked.patch[p].least;
    for (int p = 0; p < asked.n && p < kPatches; ++p)
        for (int i = 0; i < 3; ++i) {
            c.patches[p].at[i] = asked.patch[p].at[i], c.patches[p].across[i] = asked.patch[p].across[i];
            c.patches[p].up[i] = asked.patch[p].up[i], c.patches[p].normal[i] = asked.patch[p].normal[i];
        }
    {
        const Kept kept(ctx, depth);
        ctx->UpdateSubresource(g_constants, 0, nullptr, &c, 0, 0);
        ID3D11ShaderResourceView* const views[2] = {g_depthView, g_marksView};
        const UINT keep = static_cast<UINT>(-1);
        ctx->CSSetShader(g_shader, nullptr, 0);
        ctx->CSSetConstantBuffers(0, 1, &g_constants);
        ctx->CSSetUnorderedAccessViews(0, 1, &g_countsView, &keep);
        ctx->CSSetShaderResources(0, 2, views);
        ctx->Dispatch(static_cast<UINT>(asked.n) + 1, 1, 1);
    }
    ctx->CopyResource(g_ring.buffer[g_ring.in], g_counts);
    g_ring.asked[g_ring.in] = asked, g_ring.filled[g_ring.in] = true;
    g_ring.in = (g_ring.in + 1) % Ring::kOf;
    return true;
}

bool Back(ID3D11DeviceContext* ctx, seenplaces::Looked& out, int* looksAgo) {
    if (!g_ready || !ctx || !g_ring.filled[g_ring.out])
        return false;
    D3D11_MAPPED_SUBRESOURCE m{};
    if (FAILED(ctx->Map(g_ring.buffer[g_ring.out], 0, D3D11_MAP_READ, D3D11_MAP_FLAG_DO_NOT_WAIT, &m)))
        return false;
    static_assert(sizeof(seenplaces::Count) == 4);
    out.asked = g_ring.asked[g_ring.out];
    std::memcpy(out.count, m.pData, sizeof(out.count));
    out.world = out.any = 0;
    for (int i = 0; i < kPatch * kPatch; ++i) {
        const uint32_t v = static_cast<const uint32_t*>(m.pData)[out.asked.n * kPatch * kPatch + i];
        out.world += static_cast<int>(v & 0xFF), out.any += static_cast<int>(v >> 8 & 0xFF);
    }
    ctx->Unmap(g_ring.buffer[g_ring.out], 0);
    if (looksAgo)
        *looksAgo = (g_ring.in - g_ring.out + Ring::kOf - 1) % Ring::kOf;
    g_ring.filled[g_ring.out] = false;
    g_ring.out = (g_ring.out + 1) % Ring::kOf;
    return true;
}

void Release() {
    Let(g_shader), Let(g_constants), Let(g_counts), Let(g_countsView), Let(g_depthView), Let(g_marksView);
    g_depth = nullptr;
    for (ID3D11Buffer*& b : g_ring.buffer)
        Let(b);
    g_ring = Ring{};
    g_ready = g_failed = false;
    if (g_code.load(std::memory_order_acquire) == 2)
        g_error.clear();
}

}  // namespace seenplacesdraw
