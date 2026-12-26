// tools/cufftest.cpp's stage: the game's own meshes and recordings read, and the game's side of the open handcuff's draw as far as that meets it, on a software
// graphics card (WARP): a skinned draw whose vertices carry a normal, a tangent and the texture's coordinates (the arms' and the ring's layout; a gun's has them
// 4 bytes sooner), its shader giving the pixel's the same six things, a pixel shader of its own writing the game's four pictures. Reads only.
#pragma once

#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/cuffdraw.h"
#include "../src/cuffpart.h"
#include "../src/cuffswing.h"
#include "streetrec.h"

namespace cuffstage {

using cuffswing::V;

struct Mesh {  // one of the game's own meshes as its dump has it: vertices of 48 bytes, the draw's indices
    std::vector<uint8_t> vertices;
    std::vector<uint16_t> indices;
    bool ok = false;
};
inline Mesh LoadMesh(const std::string& stem, uint32_t start, uint32_t count) {
    Mesh m;
    unsigned at = 0;
    const std::string dump = streetrec::ReadText(stem + "dump.txt"), all = streetrec::ReadFile(stem + "vb0.bin"), ib = streetrec::ReadFile(stem + "ib.bin");
    const size_t vb = dump.find("vb 0 stride 48 offset ");
    if (vb == std::string::npos || sscanf_s(dump.c_str() + vb, "vb 0 stride 48 offset %u", &at) != 1 || all.size() <= at || ib.size() < (static_cast<size_t>(start) + count) * 2)
        return m;
    m.indices.resize(count);
    std::memcpy(m.indices.data(), ib.data() + static_cast<size_t>(start) * 2, static_cast<size_t>(count) * 2);
    const size_t most = static_cast<size_t>(*std::max_element(m.indices.begin(), m.indices.end())) + 1;
    if (all.size() < at + most * 48)
        return m;
    m.vertices.assign(all.begin() + at, all.begin() + at + static_cast<ptrdiff_t>(most * 48));
    m.ok = true;
    return m;
}
inline V HalfV(const uint8_t* p) { return {cuffpart::Half(p), cuffpart::Half(p + 2), cuffpart::Half(p + 4)}; }
inline V Placed(const float* m, V p) {
    const float a[3] = {p.x, p.y, p.z};
    float b[3];
    cuffpart::Apply(m, a, b);
    return {b[0], b[1], b[2]};
}
// A vertex carried by its bones: its place, or a direction of it (way).
inline V Skinned(const uint8_t* v, const float* bones, V at, bool way) {
    V out;
    for (int k = 0; k < 4; ++k)
        if (v[12 + k]) {
            const float* m = bones + v[8 + k] * 12;
            const V p = way ? V{m[0] * at.x + m[1] * at.y + m[2] * at.z, m[4] * at.x + m[5] * at.y + m[6] * at.z, m[8] * at.x + m[9] * at.y + m[10] * at.z} : Placed(m, at);
            out = out + p * (static_cast<float>(v[12 + k]) / 255.0f);
        }
    return out;
}
// The game's own arms, the ring round the wrist and the gun in one recorded picture (the train; tools/allrec.ps1's records).
struct Picture {
    float t = 0.0f;
    std::vector<float> arms, ring, gun;
};
inline std::vector<Picture> Recorded(const std::string& file, int32_t gunCount, int32_t gunStart) {
    std::vector<Picture> out;
    FILE* f = nullptr;
    if (fopen_s(&f, file.c_str(), "rb") || !f)
        return out;
    dimagloves::Record r;
    int32_t frame = -1;
    const auto whole = [&] { return out.empty() || (!out.back().arms.empty() && !out.back().ring.empty()); };
    while (dimagloves::Read(f, r)) {
        if (r.head[1] != frame) {
            if (!whole())
                out.pop_back();
            frame = r.head[1];
            out.push_back({static_cast<float>(r.head[6]) * 0.001f, {}, {}, {}});
        }
        Picture& p = out.back();  // (each draw's first record of the picture)
        if (r.head[0] == 18108 && r.head[3] == 16053 && p.arms.empty() && r.head[7] >= 52)
            p.arms = r.bones;
        if (r.head[0] == 2682 && r.head[3] == 13371 && p.ring.empty())
            p.ring = r.bones;
        if (r.head[0] == gunCount && r.head[3] == gunStart && p.gun.empty())
            p.gun = r.bones;
    }
    std::fclose(f);
    if (!whole())
        out.pop_back();
    return out;
}

inline constexpr char kGame[] = R"(
cbuffer View : register(b0) { row_major float4x4 toScreen; };
cbuffer Bones : register(b1) { float4 rows[256]; };
struct VIn { float4 at : POSITION; uint4 bone : BLENDINDICES; float4 weight : BLENDWEIGHT; float4 n : NORMAL; float4 t : TANGENT; float2 uv : TEXCOORD0; };
struct VOut { float4 at : SV_Position; float4 place : TEXCOORD0; float4 nx : TEXCOORD1; float4 ny : TEXCOORD2; float4 nz : TEXCOORD3; float4 uv : TEXCOORD4; };
VOut Vs(VIn i) {
    VOut o;
    float3x4 m = 0;
    [unroll] for (int k = 0; k < 4; ++k)
        m += float3x4(rows[i.bone[k] * 3], rows[i.bone[k] * 3 + 1], rows[i.bone[k] * 3 + 2]) * i.weight[k];
    float3 p = mul(m, float4(i.at.xyz, 1)), n = normalize(mul((float3x3)m, i.n.xyz)), t = normalize(mul((float3x3)m, i.t.xyz)), b = cross(n, t) * i.t.w;
    o.at = mul(toScreen, float4(p, 1));
    o.place = float4(p, 1);
    o.nx = float4(t.x, b.x, n.x, 0), o.ny = float4(t.y, b.y, n.y, 0), o.nz = float4(t.z, b.z, n.z, 0);
    o.uv = i.uv.xyxy;
    return o;
}
cbuffer Look : register(b3) { float4 tint; float4 how; };
SamplerState smooth : register(s0);
Texture2D<float4> colour : register(t1);
struct Out { float4 normal : SV_Target0; float4 colour : SV_Target1; float4 more : SV_Target2; float4 light : SV_Target3; };
Out Ps(VOut i) {
    Out o;
    float3 n = normalize(float3(i.nx.z, i.ny.z, i.nz.z));
    o.normal = float4(n * 0.5 + 0.5, how.x);
    float3 c = lerp(tint.rgb, colour.Sample(smooth, i.uv.xy).rgb, tint.a);
    o.colour = float4(sqrt(c), sqrt(how.y));
    o.more = float4(0, 0, how.z, 0);
    o.light = 0;
    return o;
}
)";
inline constexpr UINT kBlock = 4096;

struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout *armsLayout = nullptr, *gunLayout = nullptr;
    ID3D11Buffer *bones = nullptr, *view = nullptr, *look = nullptr, *probe = nullptr, *camera = nullptr;
    ID3D11Texture2D *target[4] = {}, *staging = nullptr, *depth = nullptr;
    ID3D11RenderTargetView* rtv[4] = {};
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11RasterizerState* raster = nullptr;
    ID3D11DepthStencilState* depthOn = nullptr;
    ID3D11ShaderResourceView* white = nullptr;
    UINT width = 0, height = 0;

    ID3D11Buffer* Block(UINT bytes) {
        ID3D11Buffer* b = nullptr;
        const D3D11_BUFFER_DESC d{bytes, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        device->CreateBuffer(&d, nullptr, &b);
        return b;
    }
    bool Make(UINT w, UINT h) {
        width = w, height = h;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        ID3DBlob *v = nullptr, *p = nullptr, *errors = nullptr;
        if (FAILED(D3DCompile(kGame, sizeof(kGame) - 1, "game", nullptr, nullptr, "Vs", "vs_5_0", 0, 0, &v, &errors)) ||
            FAILED(D3DCompile(kGame, sizeof(kGame) - 1, "game", nullptr, nullptr, "Ps", "ps_5_0", 0, 0, &p, &errors))) {
            if (errors)
                std::printf("shader: %s\n", static_cast<const char*>(errors->GetBufferPointer()));
            return false;
        }
        device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
        device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps);
        for (UINT gun = 0; gun < 2; ++gun) {
            const UINT at = gun ? 16u : 20u;
            const D3D11_INPUT_ELEMENT_DESC e[] = {{"POSITION", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                                  {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                                  {"BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                                  {"NORMAL", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, at, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                                  {"TANGENT", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, at + 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
                                                  {"TEXCOORD", 0, DXGI_FORMAT_R16G16_FLOAT, 0, at + 16, D3D11_INPUT_PER_VERTEX_DATA, 0}};
            device->CreateInputLayout(e, 6, v->GetBufferPointer(), v->GetBufferSize(), gun ? &gunLayout : &armsLayout);
        }
        v->Release(), p->Release();
        bones = Block(kBlock), view = Block(64), look = Block(32), probe = Block(64), camera = Block(512);
        D3D11_TEXTURE2D_DESC t{w, h, 1, 1, DXGI_FORMAT_R16G16B16A16_FLOAT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
        for (int i = 0; i < 4; ++i) {
            device->CreateTexture2D(&t, nullptr, &target[i]);
            if (target[i])
                device->CreateRenderTargetView(target[i], nullptr, &rtv[i]);
        }
        t.BindFlags = 0, t.Usage = D3D11_USAGE_STAGING, t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&t, nullptr, &staging);
        const D3D11_TEXTURE2D_DESC z{w, h, 1, 1, DXGI_FORMAT_D32_FLOAT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_DEPTH_STENCIL, 0, 0};
        device->CreateTexture2D(&z, nullptr, &depth);
        if (depth)
            device->CreateDepthStencilView(depth, nullptr, &dsv);
        D3D11_SAMPLER_DESC s{};
        s.Filter = D3D11_FILTER_ANISOTROPIC, s.MaxAnisotropy = 8, s.AddressU = s.AddressV = s.AddressW = D3D11_TEXTURE_ADDRESS_WRAP, s.MaxLOD = D3D11_FLOAT32_MAX;
        device->CreateSamplerState(&s, &sampler);
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
        device->CreateRasterizerState(&r, &raster);
        D3D11_DEPTH_STENCIL_DESC d{};
        d.DepthEnable = TRUE, d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL, d.DepthFunc = D3D11_COMPARISON_LESS;
        device->CreateDepthStencilState(&d, &depthOn);
        const uint32_t one = 0xFFFFFFFFu;
        const D3D11_SUBRESOURCE_DATA data{&one, 4, 0};
        const D3D11_TEXTURE2D_DESC w1{1, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        ID3D11Texture2D* whole = nullptr;
        device->CreateTexture2D(&w1, &data, &whole);
        if (whole)
            device->CreateShaderResourceView(whole, nullptr, &white), whole->Release();
        return vs && ps && armsLayout && gunLayout && bones && view && look && probe && camera && rtv[0] && rtv[3] && staging && dsv && sampler && raster && depthOn && white;
    }
    // A texture of the game's by its largest size alone (BC1), for the arm's skin.
    ID3D11ShaderResourceView* Skin(const std::string& bytes, UINT size) {
        ID3D11Texture2D* t = nullptr;
        ID3D11ShaderResourceView* v = nullptr;
        if (bytes.size() != static_cast<size_t>(size) * size / 2)
            return nullptr;
        const D3D11_SUBRESOURCE_DATA data{bytes.data(), size * 2, 0};
        const D3D11_TEXTURE2D_DESC d{size, size, 1, 1, DXGI_FORMAT_BC1_UNORM_SRGB, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        if (SUCCEEDED(device->CreateTexture2D(&d, &data, &t)))
            device->CreateShaderResourceView(t, nullptr, &v), t->Release();
        return v;
    }
    void Begin(const float* toScreen, const float* eye) {
        const float none[4] = {};
        for (ID3D11RenderTargetView* r : rtv)
            ctx->ClearRenderTargetView(r, none);
        ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, 1.0f, 0);
        ctx->OMSetRenderTargets(4, rtv, dsv);
        ctx->OMSetDepthStencilState(depthOn, 32);
        const D3D11_VIEWPORT vp{0, 0, static_cast<float>(width), static_cast<float>(height), 0, 1};
        ctx->RSSetViewports(1, &vp);
        ctx->RSSetState(raster);
        ctx->UpdateSubresource(view, 0, nullptr, toScreen, 0, 0);
        float cam[128] = {};
        std::memcpy(cam + 80, eye, 12);
        ctx->UpdateSubresource(camera, 0, nullptr, cam, 0, 0);
        const float sh[16] = {0, 0.06f, 0, 0.10f, 0, 0.07f, 0, 0.11f, 0, 0.09f, 0, 0.13f, 0, 0, 0, 0.8f};
        ctx->UpdateSubresource(probe, 0, nullptr, sh, 0, 0);
        ctx->VSSetConstantBuffers(0, 1, &view);
        ctx->VSSetConstantBuffers(1, 1, &bones);
        ID3D11Buffer* const pixel[4] = {probe, nullptr, camera, look};
        ctx->PSSetConstantBuffers(0, 4, pixel);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    }
    // A draw of the game's: its vertices and indices bound and left bound, its bones, its look (tint, how much of the skin; smoothness, shine, its kind).
    void Game(const Mesh& mesh, bool gun, const std::vector<uint8_t>& block, ID3D11ShaderResourceView* skin, const float (&tint)[8], ID3D11ShaderResourceView* const* views = nullptr) {
        ID3D11Buffer* made[2] = {};
        std::vector<uint8_t> indices(mesh.indices.size() * 2);
        std::memcpy(indices.data(), mesh.indices.data(), indices.size());
        ownmagdraw::Make(device, mesh.vertices, indices, made);
        const UINT stride = 48, zero = 0;
        ctx->IASetInputLayout(gun ? gunLayout : armsLayout);
        ctx->IASetVertexBuffers(0, 1, &made[0], &stride, &zero);
        ctx->IASetIndexBuffer(made[1], DXGI_FORMAT_R16_UINT, 0);
        ID3D11ShaderResourceView* const three[3] = {skin ? skin : white, white, white};
        ctx->PSSetShaderResources(1, 3, views ? views : three);
        ctx->UpdateSubresource(look, 0, nullptr, tint, 0, 0);
        ctx->UpdateSubresource(bones, 0, nullptr, block.data(), 0, 0);
        ctx->DrawIndexed(static_cast<UINT>(mesh.indices.size()), 0, 0);
        for (ID3D11Buffer* b : made)
            if (b)
                b->Release();
    }
    // skin.cpp's DrawWithPalette, as far as this needs: the block in the bones' place, the draw, the game's block back.
    auto Drawer(const std::vector<uint8_t>& block) {
        return [this, &block](uint32_t count, const uint8_t* own) {
            ctx->UpdateSubresource(bones, 0, nullptr, own, 0, 0);
            ctx->DrawIndexed(count, 0, 0);
            ctx->UpdateSubresource(bones, 0, nullptr, block.data(), 0, 0);
            return true;
        };
    }
    std::vector<float> Read(int i) {
        std::vector<float> out(static_cast<size_t>(width) * height * 4);
        ctx->CopyResource(staging, target[i]);
        D3D11_MAPPED_SUBRESOURCE m;
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < height; ++y)
                for (UINT x = 0; x < width * 4; ++x)
                    out[static_cast<size_t>(y) * width * 4 + x] = cuffpart::Half(static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch + x * 2);
            ctx->Unmap(staging, 0);
        }
        return out;
    }
};

struct Camera {
    V eye, x, y, z;  // z back
    float half = 0.4f;
    float toScreen[16] = {};
    Camera(V from, V to, float fov) : eye(from) {
        z = cuffswing::Unit(from - to), x = cuffswing::Unit(Cross(V{0, 1, 0}, z)), y = Cross(z, x);
        half = std::tan(fov * 0.5f / 57.29578f);
        const float n = 0.02f, f = 10.0f, a = 1.0f / half, c = f / (n - f), d = n * f / (n - f);
        const V r[2] = {x * a, y * a};
        for (int i = 0; i < 2; ++i) {
            const float row[4] = {r[i].x, r[i].y, r[i].z, -Dot(r[i], eye)};
            std::memcpy(toScreen + i * 4, row, 16);
        }
        const float deep[4] = {z.x * c, z.y * c, z.z * c, -Dot(z, eye) * c + d}, w[4] = {-z.x, -z.y, -z.z, Dot(z, eye)};
        std::memcpy(toScreen + 8, deep, 16), std::memcpy(toScreen + 12, w, 16);
    }
};

inline std::vector<uint8_t> BlockOf(const float* bones, size_t count) {
    std::vector<uint8_t> b(kBlock, 0x5A);  // (what comes after the bones: the game's own, left as it is)
    std::memset(b.data(), 0, 60 * 48);
    std::memcpy(b.data(), bones, count * 48);
    return b;
}

struct Bound {  // everything the piece's draw touches, to be the same after
    ID3D11Buffer *vb = nullptr, *ib = nullptr;
    UINT stride = 0, at = 0, iat = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    ID3D11PixelShader* ps = nullptr;
    ID3D11ShaderResourceView* t[8] = {};
    explicit Bound(ID3D11DeviceContext* c) {
        c->IAGetVertexBuffers(0, 1, &vb, &stride, &at), c->IAGetIndexBuffer(&ib, &format, &iat), c->PSGetShader(&ps, nullptr, nullptr), c->PSGetShaderResources(0, 8, t);
        for (IUnknown* u : {static_cast<IUnknown*>(vb), static_cast<IUnknown*>(ib), static_cast<IUnknown*>(ps)})
            if (u)
                u->Release();
        for (ID3D11ShaderResourceView* v : t)
            if (v)
                v->Release();
    }
    bool operator==(const Bound& o) const {
        return vb == o.vb && ib == o.ib && stride == o.stride && at == o.at && iat == o.iat && format == o.format && ps == o.ps && !std::memcmp(t, o.t, sizeof(t));
    }
};

inline void WriteBmp(const std::string& path, const std::vector<uint8_t>& bgr, int w, int h) {
    std::ofstream o(path, std::ios::binary);
    const uint32_t size = 54 + static_cast<uint32_t>(w) * 4 * static_cast<uint32_t>(h);
    uint8_t head[54] = {'B', 'M'};
    const int32_t v[] = {static_cast<int32_t>(size), 0, 54, 40, w, -h, 1 | 32 << 16};
    std::memcpy(head + 2, v, sizeof(v));
    o.write(reinterpret_cast<const char*>(head), 54);
    o.write(reinterpret_cast<const char*>(bgr.data()), static_cast<std::streamsize>(bgr.size()));
    std::printf("picture %s\n", path.c_str());
}

// The game's four pictures lit by a sun and a sky of this stage's own, nine samples a pixel, and written.
inline void Develop(Card& card, const Camera& cam, const std::string& file) {
    using cuffswing::Unit;
    const std::vector<float> n = card.Read(0), c = card.Read(1), m = card.Read(2);
    const int w = static_cast<int>(card.width), h = static_cast<int>(card.height), k = 3;
    std::vector<uint8_t> out(static_cast<size_t>(w / k) * (h / k) * 4, 255);
    const V sun = Unit(cam.x * -0.45f + V{0, 0.75f, 0} + cam.z * 0.65f);
    for (int y = 0; y < h / k; ++y)
        for (int x = 0; x < w / k; ++x) {
            V sum;
            for (int s = 0; s < k * k; ++s) {
                const int px = x * k + s % k, py = y * k + s / k;
                const size_t i = (static_cast<size_t>(py) * w + px) * 4;
                if (m[i + 2] < 0.001f) {
                    sum = sum + V{0.30f, 0.33f, 0.37f} * (1.05f - 0.5f * static_cast<float>(py) / static_cast<float>(h));
                    continue;
                }
                const V nn = Unit(V{n[i] * 2 - 1, n[i + 1] * 2 - 1, n[i + 2] * 2 - 1});
                const float u = (static_cast<float>(px) + 0.5f) / static_cast<float>(w) * 2 - 1, v = 1 - (static_cast<float>(py) + 0.5f) / static_cast<float>(h) * 2;
                const V to = Unit(cam.z - cam.x * (u * cam.half) - cam.y * (v * cam.half)), half = Unit(to + sun);
                const V colour{c[i] * c[i], c[i + 1] * c[i + 1], c[i + 2] * c[i + 2]};
                const float spec = c[i + 3] * c[i + 3], power = std::exp2(n[i + 3] * 11.0f), lit = std::max(Dot(nn, sun), 0.0f);
                const float shine = spec * (power + 2) * 0.125f * std::pow(std::max(Dot(nn, half), 0.0f), power) * lit * 1.6f;
                const V back = nn * (2 * Dot(nn, to)) - to;
                const float sky = 0.55f + 0.45f * nn.y, seen = spec * (0.35f + 0.65f * std::clamp(back.y * 1.5f + 0.4f, 0.0f, 1.0f)) * 0.9f;
                sum = sum + colour * (lit * 1.9f + sky * 0.75f) + V{1, 0.97f, 0.92f} * shine + V{0.8f, 0.9f, 1.0f} * seen;
            }
            const V v = sum * (1.0f / static_cast<float>(k * k));
            const float rgb[3] = {v.z, v.y, v.x};
            for (int j = 0; j < 3; ++j)
                out[(static_cast<size_t>(y) * (w / k) + x) * 4 + j] = static_cast<uint8_t>(std::clamp(std::pow(std::max(rgb[j], 0.0f), 1 / 2.2f), 0.0f, 1.0f) * 255.0f + 0.5f);
        }
    WriteBmp(file, out, w / k, h / k);
}

}  // namespace cuffstage
