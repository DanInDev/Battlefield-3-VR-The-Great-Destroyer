// The MP7's magazine drawn by the mod on a kit that brings none (src/ownmagdraw.h, src/ownmag.h), on a software graphics card (WARP), without the game:
// the first person's pass as the game draws it (each part's bones in a 4096-byte block, a depth pass, then a colour pass testing its depth EQUAL, stencil
// 32), the mod's magazine after the gun's body in each pass by the very code skin.cpp draws it with. Each check prints PASS or FAIL, or SKIP with the
// command that makes what it reads; the exit code is the number failed.
//   w1  on made-up meshes: the three draws the same pixels, bit for bit, as the game's own way of drawing them (its whole vertex buffer bound, each draw's
//       first vertex its base, the palettes composed apart from ownmag.h); every one of their pixels passes the EQUAL test; the body's own buffers, strides
//       and offsets bound again after; the block's rest the body's, its other bones none
//   w2  only after a body laid out as the magazine: not after vertices of another size, nor another topology
//   w3  on the game's own meshes and bones (build\survey\MP7R_partial.bin and MP7R_empty.bin, the kit that brings the magazine): each frame of the game's own
//       reloads, the gun and Dima's arms, drawn with the magazine the game drew and with the mod's in its place: seated the same pixels; in the hand, the
//       most any frame differs
//   w4  its two top rounds look brass with the gun's own texture on them (build\meshraw\ui\weapons_mp7_mp7_d.mip0.bin, read from the player's own game)
// Usage: ownmagtest [build folder] [--pictures <folder>]   (the recordings' folder: build by default; what else it reads, also beside this program)
//   --pictures writes ownmag_kit.bmp (the gun on a kit that brings none, as the game draws it and with the mod's magazine), ownmag_mag.bmp (the magazine
//   and its rounds close up), ownmag_reload.bmp (the game's own reload: above its own magazine, below the mod's) and ownmag_close.bmp (four moments of it, close
//   up). With the game's texture when it's there.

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

#include "../src/mp7rows.h"
#include "../src/ownmagdraw.h"
#include "ownmagmade.h"
#include "streetrec.h"

namespace {

using namespace streetrec;
using ownmag::kDepth;
using ownmag::kMagazine;
using ownmag::kRounds;
constexpr const ownmag::Part& kPart = mp7rows::kOwnMagPart;
constexpr size_t kBones = 60;
constexpr UINT kBlock = 4096;

std::string OwnBuild() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string path = self;
    const size_t slash = path.find_last_of("\\/");
    path.resize(slash == std::string::npos ? 0 : slash);
    return path;
}
std::vector<uint8_t> Either(const std::string& dir, const std::string& name) {
    for (const std::string& folder : {dir, OwnBuild()})
        if (const std::string s = ReadFile(folder + "\\" + name); !s.empty())
            return {s.begin(), s.end()};
    return {};
}
template <typename T>
void SafeRelease(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

// ---------------------------------------------------------------- the software graphics card

const char kShader[] = R"(
cbuffer Bones : register(b0) { float4 bones[256]; };
cbuffer View : register(b1) { row_major float4x4 vp; float4 tint; float4 light; };  // (tint.w: how much of the texture)
struct VsIn { float4 pos : POSITION; uint4 bone : BLENDINDICES; float4 weight : BLENDWEIGHT; float2 uv : TEXCOORD0; };
struct VsOut { float4 pos : SV_Position; float3 at : TEXCOORD1; float2 uv : TEXCOORD0; };
VsOut Vs(VsIn i) {
    float4 rows[3] = {float4(0, 0, 0, 0), float4(0, 0, 0, 0), float4(0, 0, 0, 0)};
    [unroll] for (int k = 0; k < 4; ++k) {
        rows[0] += i.weight[k] * bones[i.bone[k] * 3 + 0];
        rows[1] += i.weight[k] * bones[i.bone[k] * 3 + 1];
        rows[2] += i.weight[k] * bones[i.bone[k] * 3 + 2];
    }
    const float4 p = float4(i.pos.xyz, 1);
    VsOut o;
    o.at = float3(dot(rows[0], p), dot(rows[1], p), dot(rows[2], p));
    o.pos = mul(vp, float4(o.at, 1));
    o.uv = i.uv;
    return o;
}
Texture2D tex : register(t0);
SamplerState smp : register(s0);
float4 Ps(VsOut i) : SV_Target {
    const float3 n = normalize(cross(ddx(i.at), ddy(i.at)));
    const float lit = 0.30 + 0.70 * abs(dot(n, normalize(light.xyz))) ;
    const float3 colour = lerp(tint.rgb, tex.Sample(smp, i.uv).rgb * 1.7, tint.w);
    return float4(saturate(colour * lit), 1);
}
)";

struct ViewBlock {
    float vp[16];
    float tint[4];
    float light[4];
};

struct Mesh2 {  // a mesh's two buffers, as the game binds them whole
    ID3D11Buffer* vertices = nullptr;
    ID3D11Buffer* indices = nullptr;
};

struct Gpu {
    UINT width = 0, height = 0;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout *colourLayout = nullptr, *depthLayout = nullptr;
    ID3D11Buffer *palette = nullptr, *view = nullptr;
    ID3D11Texture2D *target = nullptr, *depthTex = nullptr, *staging = nullptr, *white = nullptr, *skin = nullptr;
    ID3D11RenderTargetView* rtv = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11ShaderResourceView *whiteView = nullptr, *skinView = nullptr;
    ID3D11SamplerState* sampler = nullptr;
    ID3D11DepthStencilState *depthWrite = nullptr, *depthEqual = nullptr, *depthOff = nullptr;
    ID3D11RasterizerState* raster = nullptr;

    bool Make(UINT w, UINT h) {
        width = w, height = h;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        ID3DBlob *v = nullptr, *p = nullptr, *errors = nullptr;
        if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "ownmag", nullptr, nullptr, "Vs", "vs_4_0", 0, 0, &v, &errors)) ||
            FAILED(D3DCompile(kShader, sizeof(kShader) - 1, "ownmag", nullptr, nullptr, "Ps", "ps_4_0", 0, 0, &p, &errors))) {
            if (errors)
                std::printf("shader: %s\n", static_cast<const char*>(errors->GetBufferPointer()));
            return false;
        }
        device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
        device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps);
        // A vertex as the game's: its place in halves at 0, its bones' numbers at 8, their weights at 12; in colour its texture's coordinates at 32. The
        // same shader in both passes (the depth pass's coordinates anything there is), so the colour pass's depth is the depth pass's to the bit.
        for (int depth = 0; depth < 2; ++depth) {
            const D3D11_INPUT_ELEMENT_DESC elements[] = {
                {"POSITION", 0, DXGI_FORMAT_R16G16B16A16_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"BLENDINDICES", 0, DXGI_FORMAT_R8G8B8A8_UINT, 0, 8, D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"BLENDWEIGHT", 0, DXGI_FORMAT_R8G8B8A8_UNORM, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0},
                {"TEXCOORD", 0, DXGI_FORMAT_R16G16_FLOAT, 0, depth ? 0u : 32u, D3D11_INPUT_PER_VERTEX_DATA, 0},
            };
            device->CreateInputLayout(elements, 4, v->GetBufferPointer(), v->GetBufferSize(), depth ? &depthLayout : &colourLayout);
        }
        v->Release(), p->Release();
        D3D11_BUFFER_DESC block{kBlock, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
        device->CreateBuffer(&block, nullptr, &palette);
        block.ByteWidth = sizeof(ViewBlock);
        device->CreateBuffer(&block, nullptr, &view);
        D3D11_TEXTURE2D_DESC t{w, h, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
        device->CreateTexture2D(&t, nullptr, &target);
        if (target)
            device->CreateRenderTargetView(target, nullptr, &rtv);
        t.Format = DXGI_FORMAT_D24_UNORM_S8_UINT, t.BindFlags = D3D11_BIND_DEPTH_STENCIL;
        device->CreateTexture2D(&t, nullptr, &depthTex);
        if (depthTex)
            device->CreateDepthStencilView(depthTex, nullptr, &dsv);
        t.Format = DXGI_FORMAT_R8G8B8A8_UNORM, t.BindFlags = 0, t.Usage = D3D11_USAGE_STAGING, t.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        device->CreateTexture2D(&t, nullptr, &staging);
        const uint32_t one = 0xFFFFFFFFu;
        const D3D11_SUBRESOURCE_DATA whole{&one, 4, 0};
        D3D11_TEXTURE2D_DESC w1{1, 1, 1, 1, DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        device->CreateTexture2D(&w1, &whole, &white);
        if (white)
            device->CreateShaderResourceView(white, nullptr, &whiteView);
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;  // (as the gun's: ownmag::PaintRounds' coordinates one turn on)
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        device->CreateSamplerState(&sd, &sampler);
        D3D11_DEPTH_STENCIL_DESC d{};
        device->CreateDepthStencilState(&d, &depthOff);
        d.DepthEnable = TRUE, d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL, d.DepthFunc = D3D11_COMPARISON_LESS;
        device->CreateDepthStencilState(&d, &depthWrite);
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO, d.DepthFunc = D3D11_COMPARISON_EQUAL;
        device->CreateDepthStencilState(&d, &depthEqual);
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID, r.CullMode = D3D11_CULL_NONE, r.DepthClipEnable = TRUE;
        device->CreateRasterizerState(&r, &raster);
        return vs && ps && colourLayout && depthLayout && palette && view && rtv && dsv && staging && whiteView && sampler && depthWrite && depthEqual && depthOff && raster;
    }
    // The gun's own texture (its first mip, 2048 by 2048, as the game's file has it): BC1. With the mips a card would have: none here, so a little sparkle.
    bool Skin(const std::vector<uint8_t>& mip0) {
        if (mip0.size() != 2048u * 2048u / 2u)
            return false;
        const D3D11_SUBRESOURCE_DATA data{mip0.data(), 2048 * 2, 0};
        D3D11_TEXTURE2D_DESC t{2048, 2048, 1, 1, DXGI_FORMAT_BC1_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE, D3D11_BIND_SHADER_RESOURCE, 0, 0};
        return SUCCEEDED(device->CreateTexture2D(&t, &data, &skin)) && SUCCEEDED(device->CreateShaderResourceView(skin, nullptr, &skinView));
    }
    bool Mesh(const std::vector<uint8_t>& v, const std::vector<uint8_t>& i, Mesh2& out) {
        ID3D11Buffer* made[2] = {};
        const HRESULT hr = v.empty() || i.empty() ? E_FAIL : ownmagdraw::Make(device, v, i, made);
        out.vertices = made[0], out.indices = made[1];
        return SUCCEEDED(hr);
    }
    void Put(ID3D11Buffer* buffer, const void* bytes, size_t size) {
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(buffer, 0, D3D11_MAP_WRITE_DISCARD, 0, &m))) {
            std::memcpy(m.pData, bytes, size);
            ctx->Unmap(buffer, 0);
        }
    }
    void Clear(const float* colour) {
        ctx->ClearRenderTargetView(rtv, colour);
        ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs, nullptr, 0);
        ID3D11Buffer* both[2] = {palette, view};
        ctx->VSSetConstantBuffers(0, 2, both);
        ctx->PSSetConstantBuffers(0, 2, both);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->RSSetState(raster);
    }
    void Viewport(float x, float y, float w, float h) {
        const D3D11_VIEWPORT v{x, y, w, h, 0.0f, 1.0f};
        ctx->RSSetViewports(1, &v);
    }
    void DepthPass() {
        ctx->OMSetRenderTargets(0, nullptr, dsv);
        ctx->PSSetShader(nullptr, nullptr, 0);
        ctx->OMSetDepthStencilState(depthWrite, 32);
        ctx->IASetInputLayout(depthLayout);
    }
    void ColourPass(ID3D11DepthStencilState* state = nullptr) {
        ctx->OMSetRenderTargets(1, &rtv, dsv);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->OMSetDepthStencilState(state ? state : depthEqual, 32);
        ctx->IASetInputLayout(colourLayout);
    }
    void Look(const ViewBlock& base, const float* tint, bool textured) {
        ViewBlock b = base;
        std::memcpy(b.tint, tint, sizeof(b.tint));
        b.tint[3] = textured && skinView ? 1.0f : 0.0f;
        Put(view, &b, sizeof(b));
        ctx->PSSetShaderResources(0, 1, textured && skinView ? &skinView : &whiteView);
    }
    // A part drawn as the game draws it: its mesh's buffers, the draw's first vertex by the vertex buffer's offset, its bones' block.
    void Draw(const Mesh2& mesh, UINT stride, UINT offset, UINT count, UINT start, INT base, const void* block) {
        Put(palette, block, kBlock);
        ctx->IASetVertexBuffers(0, 1, &mesh.vertices, &stride, &offset);
        ctx->IASetIndexBuffer(mesh.indices, DXGI_FORMAT_R16_UINT, 0);
        ctx->DrawIndexed(count, start, base);
    }
    std::vector<uint32_t> Pixels() {
        std::vector<uint32_t> out(static_cast<size_t>(width) * height);
        ctx->CopyResource(staging, target);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < height; ++y)
                std::memcpy(out.data() + static_cast<size_t>(y) * width, static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, width * 4);
            ctx->Unmap(staging, 0);
        }
        return out;
    }
};
// How many pixels differ in a colour by more than give (of 255; 0: at all).
int Differ(const std::vector<uint32_t>& a, const std::vector<uint32_t>& b, int give = 0) {
    int n = 0;
    for (size_t i = 0; i < a.size() && i < b.size(); ++i) {
        bool apart = false;
        for (int shift = 0; shift < 24 && a[i] != b[i]; shift += 8)
            apart = apart || std::abs(static_cast<int>((a[i] >> shift) & 255) - static_cast<int>((b[i] >> shift) & 255)) > give;
        n += apart;
    }
    return n + static_cast<int>(a.size() > b.size() ? a.size() - b.size() : b.size() - a.size());
}

// The magazine's draws of one pass after the body's, as skin.cpp's DrawOwnMag makes them (its DrawWithPalette here the block put in and the draw).
int DrawMods(Gpu& g, ID3D11Buffer* const* made, const std::vector<uint8_t>& body, const ownmag::Place& place, bool depth, const ViewBlock& view, bool textured,
             const float* magTint, const float* roundsTint, std::vector<uint8_t>* kept = nullptr) {
    const ownmagdraw::Stream stream(g.ctx);
    const int first = depth ? kDepth : kMagazine, last = depth ? kDepth : kRounds;
    if (!place.shown || !stream.Takes(kPart.section[first]))
        return 0;
    int draws = 0;
    for (int s = first;; s = last) {
        const ownmag::Section& section = kPart.section[s];
        std::vector<uint8_t> block;
        ownmagdraw::Block(body, kBones, mp7rows::kFrameBone, kPart, s, place, block);
        if (kept)
            kept->insert(kept->end(), block.begin(), block.end());
        stream.Bind(made, section);
        if (!depth)
            g.Look(view, s == kRounds ? roundsTint : magTint, textured);
        g.Put(g.palette, block.data(), kBlock);
        g.ctx->DrawIndexed(section.count, section.start, 0);
        ++draws;
        if (s == last)
            break;
    }
    return draws;
}

// ---------------------------------------------------------------- views

struct V3 {
    float x, y, z;
};
V3 Minus(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
V3 Unit(V3 a) {
    const float n = std::sqrt(Dot(a, a));
    return {a.x / n, a.y / n, a.z / n};
}
// From a point of the gun's frame to another, the gun's up up: how a world point (the block's bones' space) is seen. Degrees high.
ViewBlock ViewFrom(const float* frame, V3 eye, V3 at, float degrees, float aspect) {
    const V3 back = Unit(Minus(eye, at));  // (right-handed: it looks along -back)
    const V3 right = Unit(Cross({0, 1, 0}, back)), up = Cross(back, right);
    const float look[12] = {right.x, right.y, right.z, -Dot(right, eye), up.x, up.y, up.z, -Dot(up, eye), back.x, back.y, back.z, -Dot(back, eye)};
    float toFrame[12], m[12];
    Invert(frame, toFrame);
    Compose(look, toFrame, m);
    const float f = 1.0f / std::tan(degrees * 0.5f * kDegree), zn = 0.02f, zf = 6.0f;
    ViewBlock v{};
    for (int j = 0; j < 4; ++j) {
        v.vp[j] = m[j] * f / aspect;
        v.vp[4 + j] = m[4 + j] * f;
        v.vp[8 + j] = m[8 + j] * zf / (zn - zf);
        v.vp[12 + j] = -m[8 + j];
    }
    v.vp[11] += zn * zf / (zn - zf);
    // The light over the viewer's shoulder, in the bones' space.
    const V3 l = Unit({eye.x - at.x + 0.25f, eye.y - at.y + 0.45f, eye.z - at.z + 0.1f});
    for (int i = 0; i < 3; ++i)
        v.light[i] = frame[i * 4] * l.x + frame[i * 4 + 1] * l.y + frame[i * 4 + 2] * l.z;
    return v;
}

bool WriteBmp(const std::string& path, const std::vector<uint32_t>& pixels, UINT width, UINT height) {
    BITMAPFILEHEADER file{};
    BITMAPINFOHEADER info{};
    info.biSize = sizeof(info), info.biWidth = static_cast<LONG>(width), info.biHeight = -static_cast<LONG>(height), info.biPlanes = 1, info.biBitCount = 32;
    file.bfType = 0x4D42, file.bfOffBits = sizeof(file) + sizeof(info), file.bfSize = file.bfOffBits + width * height * 4;
    std::vector<uint32_t> bgr(pixels);
    for (uint32_t& c : bgr)
        c = (c & 0xFF00FF00u) | ((c >> 16) & 0xFFu) | ((c & 0xFFu) << 16);
    std::ofstream o(path, std::ios::binary);
    o.write(reinterpret_cast<const char*>(&file), sizeof(file));
    o.write(reinterpret_cast<const char*>(&info), sizeof(info));
    o.write(reinterpret_cast<const char*>(bgr.data()), static_cast<std::streamsize>(bgr.size() * 4));
    return static_cast<bool>(o);
}

const float kGround[4] = {0.62f, 0.66f, 0.70f, 1.0f};
const float kGunTint[4] = {0.45f, 0.45f, 0.47f, 0.0f}, kMagTint[4] = {0.30f, 0.31f, 0.34f, 0.0f}, kRoundsTint[4] = {0.80f, 0.62f, 0.28f, 0.0f};

// ---------------------------------------------------------------- w1, w2: made-up meshes

// The body's: a box on the frame's bone, its colour vertices (48 bytes each) then its depth ones (16).
constexpr UINT kBoxVertices = 8, kBoxIndices = 36, kBoxDepthAt = kBoxVertices * 48;
void MadeUpBody(std::vector<uint8_t>& vertices, std::vector<uint8_t>& indices) {
    vertices.assign(kBoxDepthAt + kBoxVertices * 16, 0);
    for (UINT v = 0; v < kBoxVertices; ++v)
        for (int depth = 0; depth < 2; ++depth) {
            uint8_t* to = vertices.data() + (depth ? kBoxDepthAt + v * 16 : v * 48);
            ownmag::PutHalf((v & 1) ? 0.004f : -0.004f, to), ownmag::PutHalf((v & 2) ? 0.06f : -0.01f, to + 2), ownmag::PutHalf((v & 4) ? 0.4f : 0.02f, to + 4);
            std::memset(to + 8, mp7rows::kFrameBone, 4);
            to[12] = 255;
        }
    const uint16_t faces[kBoxIndices] = {0, 1, 3, 0, 3, 2, 4, 6, 7, 4, 7, 5, 0, 4, 5, 0, 5, 1, 2, 3, 7, 2, 7, 6, 0, 2, 6, 0, 6, 4, 1, 5, 7, 1, 7, 3};
    indices.assign(reinterpret_cast<const uint8_t*>(faces), reinterpret_cast<const uint8_t*>(faces) + sizeof(faces));
}

ownmag::Place Seated() {
    ownmag::Place p;
    std::memcpy(p.mag, mp7rows::kOwnMag.seat, sizeof(p.mag));
    std::memcpy(p.rounds, mp7rows::kOwnMag.rounds, sizeof(p.rounds));
    return p;
}

void Made(Gpu& g) {
    std::vector<uint8_t> v, i, bv, bi;
    ownmagmade::Make(kPart, v, i);
    MadeUpBody(bv, bi);
    std::string why;
    ID3D11Buffer* made[2] = {};
    Mesh2 body, whole;
    if (!ownmag::Check(kPart, v, i, why) || FAILED(ownmagdraw::Make(g.device, v, i, made)) || !g.Mesh(bv, bi, body)) {
        Check(false, "w1", ("the made-up meshes: " + why).c_str());
        return;
    }
    whole.vertices = made[0], whole.indices = made[1];
    // The body's block as the game sends it: its frame bone somewhere in the arms' space, the rest of its bones and its tail this and that.
    std::vector<uint8_t> block(kBlock);
    for (size_t b = 0; b < block.size(); ++b)
        block[b] = static_cast<uint8_t>(b * 37 + 11);
    float frame[12] = {};
    const float turn[3] = {0.4f, -0.7f, 0.2f};
    ownmag::Turn(turn, frame);
    frame[3] = 0.31f, frame[7] = 1.27f, frame[11] = -0.42f;
    std::memcpy(block.data() + mp7rows::kFrameBone * 48, frame, sizeof(frame));
    const ownmag::Place place = Seated();
    const ViewBlock view = ViewFrom(frame, {0.45f, -0.02f, 0.05f}, {0.0f, -0.06f, 0.18f}, 40.0f, static_cast<float>(g.width) / static_cast<float>(g.height));
    // The game's own way: both buffers whole, each draw's first vertex its base; its bones composed here (streetrec's), not by ownmag.h.
    const auto games = [&](int s) {
        std::vector<uint8_t> b(kBlock, 0);
        auto* bones = reinterpret_cast<float*>(b.data());
        Compose(frame, place.mag, bones + kPart.magBone[s] * 12);
        Compose(bones + kPart.magBone[s] * 12, place.rounds, bones + kPart.roundsBone[s] * 12);
        const ownmag::Section& section = kPart.section[s];
        g.Draw(whole, section.stride, 0, section.count, section.start, static_cast<INT>(section.vertexOffset / section.stride), b.data());
    };
    std::vector<uint32_t> pictures[3];
    std::vector<uint8_t> blocks;
    int draws = 0;
    bool back = true;
    // (0: the game's way, 1: the mod's, 2: the body alone.)
    for (int way = 0; way < 3; ++way) {
        g.Clear(kGround), g.Viewport(0, 0, static_cast<float>(g.width), static_cast<float>(g.height));
        for (int pass = 0; pass < 2; ++pass) {
            const bool depth = pass == 0;
            depth ? g.DepthPass() : g.ColourPass();
            g.Look(view, kGunTint, false);
            const UINT stride = depth ? 16 : 48, offset = depth ? kBoxDepthAt : 0;
            g.Draw(body, stride, offset, kBoxIndices, 0, 0, block.data());
            if (way == 0) {
                if (depth) {
                    games(kDepth);
                } else {
                    g.Look(view, kMagTint, false), games(kMagazine);
                    g.Look(view, kRoundsTint, false), games(kRounds);
                }
            } else if (way == 1) {
                draws += DrawMods(g, made, block, place, depth, view, false, kMagTint, kRoundsTint, &blocks);
                ID3D11Buffer *vb = nullptr, *ib = nullptr;
                UINT s = 0, o = 0, at = 1;
                DXGI_FORMAT f = DXGI_FORMAT_UNKNOWN;
                g.ctx->IAGetVertexBuffers(0, 1, &vb, &s, &o);
                g.ctx->IAGetIndexBuffer(&ib, &f, &at);
                back = back && vb == body.vertices && ib == body.indices && s == stride && o == offset && f == DXGI_FORMAT_R16_UINT && at == 0;
                SafeRelease(vb), SafeRelease(ib);
            }
        }
        pictures[way] = g.Pixels();
    }
    // The magazine's pixels with no depth test at all, less those the body hides: none lost to the EQUAL test.
    g.Clear(kGround), g.DepthPass();
    g.Draw(body, 16, kBoxDepthAt, kBoxIndices, 0, 0, block.data());
    games(kDepth);
    g.ColourPass(g.depthOff);
    g.Look(view, kMagTint, false), games(kMagazine), games(kRounds);
    g.ColourPass();
    g.Look(view, kGunTint, false);
    g.Draw(body, 48, 0, kBoxIndices, 0, 0, block.data());
    const std::vector<uint32_t> covered = g.Pixels();
    int lost = 0;
    for (size_t p = 0; p < covered.size(); ++p)
        lost += covered[p] != pictures[2][p] && pictures[1][p] == pictures[2][p];
    const int apart = Differ(pictures[0], pictures[1]), ofMag = Differ(pictures[1], pictures[2]);
    // The blocks: past the bones the body's own bytes; of its bones, the section's two alone.
    bool tail = blocks.size() == 3u * kBlock, bones = tail;
    for (size_t d = 0; tail && d < 3; ++d) {
        const uint8_t* b = blocks.data() + d * kBlock;
        tail = std::memcmp(b + kBones * 48, block.data() + kBones * 48, kBlock - kBones * 48) == 0;
        for (size_t k = 2 * 48; k < kBones * 48; ++k)
            bones = bones && b[k] == 0;
    }
    char what[700];
    std::snprintf(what, sizeof(what), "made-up meshes, its %d draws in the two passes after the body's: %d pixels of the magazine, %d not as the game's own way of drawing them, %d "
                                      "lost to the depth test; the body's buffers, stride and offset bound again %d; the block past its bones the body's %d, its bones the "
                                      "draw's two alone %d",
                  draws, ofMag, apart, lost, back, tail, bones);
    Check(draws == 3 && ofMag > 2000 && apart == 0 && lost == 0 && back && tail && bones, "w1", what);
    // w2: after a body of another layout nothing.
    int wrong = 0;
    g.ColourPass();
    g.Draw(body, 16, kBoxDepthAt, kBoxIndices, 0, 0, block.data());  // (a body's vertices of 16 bytes in the colour pass)
    wrong += DrawMods(g, made, block, place, false, view, false, kMagTint, kRoundsTint);
    g.Draw(body, 48, 0, kBoxIndices, 0, 0, block.data());
    wrong += DrawMods(g, made, block, place, true, view, false, kMagTint, kRoundsTint);  // (48 in the depth pass)
    g.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLESTRIP);
    wrong += DrawMods(g, made, block, place, false, view, false, kMagTint, kRoundsTint);
    g.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    ownmag::Place hidden = place;
    hidden.shown = false;
    wrong += DrawMods(g, made, block, hidden, false, view, false, kMagTint, kRoundsTint);
    std::snprintf(what, sizeof(what), "after a body whose vertices aren't laid out as the magazine's, or not of triangles, or with the magazine nowhere: %d drawn (none wanted)", wrong);
    Check(wrong == 0, "w2", what);
    SafeRelease(made[0]), SafeRelease(made[1]), SafeRelease(body.vertices), SafeRelease(body.indices);
}

// ---------------------------------------------------------------- w3, w4: the game's own

struct PartDraw {
    UINT count, start;
    bool depth;
    UINT stride, offset;
    int mesh;  // 0 the gun's, 1 the arms'
    float tint[4];
};
// The first person as the game draws it with the MP7 in Dima's hands (the recordings' order), but the magazine.
const PartDraw kDrawn[] = {
    {24294, 24294, true, 16, 406992, 0, {}},
    {22194, 31254, true, 16, 357504, 1, {}},
    {9060, 53448, true, 16, 424896, 1, {}},
    {24186, 0, false, 48, 0, 0, {0.45f, 0.45f, 0.47f, 0}},
    {9684, 6759, false, 48, 92544, 1, {0.16f, 0.16f, 0.15f, 0}},
    {4890, 16443, false, 48, 197760, 1, {0.78f, 0.58f, 0.46f, 0}},
    {6039, 21333, false, 48, 247872, 1, {0.33f, 0.37f, 0.28f, 0}},
    {3882, 27372, false, 48, 321600, 1, {0.37f, 0.42f, 0.30f, 0}},
};
enum Whose { kNobodys, kGames, kMods };

struct Scene {
    Mesh2 gun, arms, mag, painted;  // (the magazine's twice: the game's bytes, and with its rounds laid on the gun's own texture, as the mod draws it)
    std::vector<uint8_t> gunV, gunI, magV, magI;
};
// One frame of a recording. Whose magazine: the game's as it recorded its bones, the mod's at a place, none.
void DrawFrame(Gpu& g, const Scene& scene, const Frame& f, const ViewBlock& view, Whose whose, const ownmag::Place& place, bool textured, bool arms) {
    const Record* body = Find(f, mp7rows::kBody, mp7rows::kBodyStart, 4);
    std::vector<uint8_t> block(kBlock, 0), bodyBlock(kBlock, 0);
    std::memcpy(bodyBlock.data(), body->bones.data(), std::min<size_t>(body->bones.size() * 4, kBones * 48));
    g.Look(view, kGunTint, false);  // (this view from the depth pass on)
    for (int pass = 0; pass < 2; ++pass) {
        const bool depth = pass == 0;
        depth ? g.DepthPass() : g.ColourPass();
        for (const PartDraw& d : kDrawn) {
            const Record* r = d.depth == depth && (arms || d.mesh == 0) ? Find(f, d.count, d.start, 2) : nullptr;
            if (!r)
                continue;
            std::memcpy(block.data(), r->bones.data(), std::min<size_t>(r->bones.size() * 4, kBones * 48));
            if (!depth)
                g.Look(view, d.tint, textured && d.mesh == 0);
            g.Draw(d.mesh ? scene.arms : scene.gun, d.stride, d.offset, d.count, d.start, 0, block.data());
            if (d.mesh)
                continue;
            // The magazine, after the gun's body in each pass.
            if (whose == kMods) {
                ID3D11Buffer* const made[2] = {textured ? scene.painted.vertices : scene.mag.vertices, scene.mag.indices};
                DrawMods(g, made, bodyBlock, place, depth, view, textured, kMagTint, kRoundsTint);
            } else if (whose == kGames) {
                for (const int s : {static_cast<int>(kDepth), static_cast<int>(kMagazine), static_cast<int>(kRounds)}) {
                    const ownmag::Section& section = kPart.section[s];
                    const Record* m = (s == kDepth) == depth ? Find(f, section.count, section.start, 2) : nullptr;
                    if (!m)
                        continue;
                    std::memset(block.data(), 0, block.size());
                    std::memcpy(block.data(), m->bones.data(), std::min<size_t>(m->bones.size() * 4, kBones * 48));
                    if (!depth)
                        g.Look(view, s == kRounds ? kRoundsTint : kMagTint, textured && s != kRounds);
                    g.Draw(scene.mag, section.stride, section.vertexOffset, section.count, section.start, 0, block.data());
                }
            }
        }
    }
}

// The places the mod's magazine is at, frame by frame of a recording, its reloads asked for 0.6 s before the game's own leaves its seat (mp7test O4).
std::vector<ownmag::Place> Places(const std::vector<Frame>& frames) {
    constexpr double kFrameMs = 1000.0 / 72.0;
    std::vector<double> asked;
    bool off = false;
    const auto onGun = [](const Frame& f, unsigned count, unsigned start, int entry, float* out) {
        const Record* body = Find(f, mp7rows::kBody, mp7rows::kBodyStart, 4);
        const Record* r = Find(f, count, start, entry + 1);
        if (body && r)
            Relative(Entry(*body, mp7rows::kFrameBone), Entry(*r, entry), out);
        return body && r;
    };
    for (const Frame& f : frames) {
        float mag[12];
        if (!onGun(f, mp7rows::kMagCount, mp7rows::kMagStart, mp7rows::kMagBone, mag))
            continue;
        const float apart = PlaceApart(mag, mp7rows::kOwnMag.seat);
        if (!off && apart > 0.003f)
            off = true, asked.push_back((f.serial - frames.front().serial) * kFrameMs - 600.0);
        else if (off && apart < 0.001f)
            off = false;
    }
    std::vector<ownmag::Place> out;
    ownmag::Follower follower;
    ownmag::Place place = Seated();
    for (const Frame& f : frames) {
        ownmag::Follower::In in;
        in.ms = (f.serial - frames.front().serial) * kFrameMs;
        for (double key : asked)
            if (in.ms >= key)
                in.keyMs = in.ms - key;
        const Record* body = Find(f, mp7rows::kBody, mp7rows::kBodyStart, 4);
        float palm[12];
        in.rounds = body ? body->head[4] : -1;
        in.palm = onGun(f, kDima.count, kDima.start, kDima.left, palm) ? palm : nullptr;
        follower.Run(mp7rows::kOwnMag, in, place);
        out.push_back(place);
    }
    return out;
}

bool Load(Gpu& g, const std::string& dir, Scene& s) {
    std::vector<uint8_t> armsV = Either(dir, "gamemesh\\arms1p_rus_mesh\\mesh_9684_6759_vb0.bin"), armsI = Either(dir, "gamemesh\\arms1p_rus_mesh\\mesh_9684_6759_ib.bin");
    s.gunV = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_24186_0_vb0.bin"), s.gunI = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_24186_0_ib.bin");
    std::string why;
    if (!ownmag::Unpack(kPart, Either(dir, "parts\\mp7_mag.bin"), s.magV, s.magI, why)) {
        s.magV = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_vb0.bin"), s.magI = Either(dir, "gamemesh\\mp7_1p_mesh\\mesh_576_468_ib.bin");
        if (!ownmag::Check(kPart, s.magV, s.magI, why)) {
            Skip("w3", "no MP7's magazine's mesh in " + dir + " or " + OwnBuild() + " (build\\gamesounds.exe --parts)");
            return false;
        }
    }
    std::vector<uint8_t> painted = s.magV;
    ownmag::PaintRounds(kPart, painted);
    if (!g.Mesh(s.gunV, s.gunI, s.gun) || !g.Mesh(armsV, armsI, s.arms)) {
        Skip("w3", "no MP7's or Dima's arms' mesh in " + dir + " or " + OwnBuild() + "\\gamemesh (build\\gamesounds.exe --mesh weapons/mp7/mp7_1p_mesh --out "
                   "build\\gamemesh\\mp7_1p_mesh, and Dima's arms1p_rus_mesh the same)");
        return false;
    }
    return g.Mesh(s.magV, s.magI, s.mag) && g.Mesh(painted, s.magI, s.painted);
}

const float* FrameOf(const Frame& f) {
    const Record* body = Find(f, mp7rows::kBody, mp7rows::kBodyStart, 4);
    return body ? Entry(*body, mp7rows::kFrameBone) : nullptr;
}

constexpr int kSame = 8;  // (of 255: a pixel's the same)

void Games(Gpu& g, const std::string& dir, const Scene& scene) {
    for (const char* name : {"MP7R_partial", "MP7R_empty"}) {
        const std::string path = dir + "\\survey\\" + name + ".bin";
        std::vector<Frame> frames;
        if (!Load(path, frames)) {
            Skip("w3", "no " + path + " (the main session's recordings of 2026-12-12: docs/research/street-guns.md 4.10)");
            continue;
        }
        const std::vector<ownmag::Place> places = Places(frames);
        // Where its base is on the gun with it in, and an eye under it.
        const float bottom[3] = {(kPart.boxMin[0] + kPart.boxMax[0]) * 0.5f, kPart.boxMin[1], (kPart.boxMin[2] + kPart.boxMax[2]) * 0.5f};
        float base[3];
        ownmag::Apply(mp7rows::kOwnMag.seat, bottom, base);
        int still = 0, stillApart = 0, moving = 0, movingApart = 0, hidden = 0, behind = 0, least = 1 << 30;
        std::vector<float> share;
        for (size_t k = 0; k < frames.size(); ++k) {
            const bool seated = std::memcmp(places[k].mag, mp7rows::kOwnMag.seat, sizeof(places[k].mag)) == 0 && places[k].shown;
            if (!FrameOf(frames[k]) || !Find(frames[k], mp7rows::kMagCount, mp7rows::kMagStart, 2) || (seated ? k % 40 : k % 2))
                continue;
            if (!places[k].shown) {
                ++hidden;
                continue;
            }
            // In the gun: its base in the grip's mouth from below, the hands left out (they cover it). On its way: from the left and a little below, the
            // grip, the hands and all its way in the picture.
            const float aspect = static_cast<float>(g.width) / static_cast<float>(g.height);
            const ViewBlock view = seated ? ViewFrom(FrameOf(frames[k]), {base[0] + 0.10f, base[1] - 0.16f, base[2] - 0.05f}, {base[0], base[1], base[2]}, 30.0f, aspect)
                                          : ViewFrom(FrameOf(frames[k]), {0.95f, -0.25f, 0.45f}, {0.12f, -0.22f, 0.20f}, 55.0f, aspect);
            std::vector<uint32_t> pictures[3];
            for (int w = 0; w < 3; ++w) {
                g.Clear(kGround), g.Viewport(0, 0, static_cast<float>(g.width), static_cast<float>(g.height));
                DrawFrame(g, scene, frames[k], view, static_cast<Whose>(w), places[k], false, !seated);
                pictures[w] = g.Pixels();
            }
            const int ofMag = Differ(pictures[kGames], pictures[kNobodys], kSame), apart = Differ(pictures[kGames], pictures[kMods], kSame);
            if (seated)
                ++still, stillApart = std::max(stillApart, apart), least = std::min(least, ofMag);
            else if (ofMag < 100)
                ++behind;  // (behind the arm, at the pouch)
            else
                ++moving, movingApart = std::max(movingApart, apart), share.push_back(static_cast<float>(apart) / static_cast<float>(ofMag));
        }
        char what[800];
        std::snprintf(what, sizeof(what), "%s, the first person drawn as the game drew it with its own magazine and with the mod's instead (a pixel's the same within %d of 255): in "
                                          "%d frames with it in the gun %d pixels apart at most (of %d or more its base shows in); in %d on its way, half of them under %.0f%% of "
                                          "its pixels apart (%d at most), in %d more behind the arm; %d with none of the mod's, the game's swinging up from below into the hand",
                      name, kSame, still, stillApart, least, moving, Median(share) * 100.0f, movingApart, behind, hidden);
        Check(still >= 10 && least > 5000 && stillApart <= least / 100 && moving >= 20 && Median(share) < 0.2f, "w3", what);
    }
}

// The magazine alone, its top towards the viewer.
void Alone(Gpu& g, const Scene& scene, V3 eye, V3 at, float degrees, float aspect, bool textured, Whose whose = kMods) {
    const float identity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    Frame f;
    Record body;
    body.head[0] = static_cast<int32_t>(mp7rows::kBody), body.head[7] = static_cast<int32_t>(kBones);
    body.bones.assign(kBones * 12, 0.0f);
    std::memcpy(body.bones.data() + mp7rows::kFrameBone * 12, identity, sizeof(identity));
    f.records.push_back(body);
    const ViewBlock view = ViewFrom(identity, eye, at, degrees, aspect);
    // (The body's draw with none of its bones but the frame's... is the whole gun: left out, its buffers bound all the same.)
    std::vector<uint8_t> block(kBlock, 0);
    std::memcpy(block.data(), body.bones.data(), kBones * 48);
    ID3D11Buffer* const made[2] = {textured ? scene.painted.vertices : scene.mag.vertices, scene.mag.indices};
    g.Look(view, kGunTint, false);
    for (int pass = 0; pass < 2; ++pass) {
        const bool depth = pass == 0;
        depth ? g.DepthPass() : g.ColourPass();
        g.Draw(scene.gun, depth ? 16 : 48, depth ? 406992 : 0, 0, 0, 0, block.data());
        if (whose == kMods)
            DrawMods(g, made, block, Seated(), depth, view, textured, kMagTint, kRoundsTint);
    }
}

void Brass(Gpu& g, const Scene& scene) {
    if (!g.skinView) {
        Skip("w4", "no build\\meshraw\\ui\\weapons_mp7_mp7_d.mip0.bin (the gun's own texture, from the player's own game: never shipped)");
        return;
    }
    // From above and behind, close: its two top rounds.
    float middle[3];
    ownmag::Apply(mp7rows::kOwnMag.seat, mp7rows::kOwnMag.middle, middle);
    const V3 at{0.0f, middle[1] + 0.040f, middle[2] + 0.008f}, eye{0.055f, at.y + 0.05f, at.z - 0.02f};
    const float aspect = static_cast<float>(g.width) / static_cast<float>(g.height);
    g.Clear(kGround), g.Viewport(0, 0, static_cast<float>(g.width), static_cast<float>(g.height));
    Alone(g, scene, eye, at, 46.0f, aspect, true);
    const std::vector<uint32_t> painted = g.Pixels();
    g.Clear(kGround);
    Alone(g, scene, eye, at, 46.0f, aspect, false);
    const std::vector<uint32_t> plain = g.Pixels();  // (its rounds in their yellow tint, the magazine in its bluish one: whose pixel it is)
    double sum[3] = {};
    int n = 0, brassy = 0;
    for (size_t p = 0; p < plain.size(); ++p) {
        const int r = static_cast<int>(plain[p] & 255), b = static_cast<int>((plain[p] >> 16) & 255);
        if (r < b * 2)
            continue;
        const int pr = static_cast<int>(painted[p] & 255), pg = static_cast<int>((painted[p] >> 8) & 255), pb = static_cast<int>((painted[p] >> 16) & 255);
        sum[0] += pr, sum[1] += pg, sum[2] += pb, ++n;
        brassy += pr * 10 > pg * 11 && pg * 10 > pb * 11;  // (in the light or not: by a tenth each)
    }
    char what[400];
    std::snprintf(what, sizeof(what), "its rounds with the gun's own texture on them: %d pixels, %.0f %.0f %.0f of 255 on average, %.0f%% of them brass (red over green over blue)", n,
                  n ? sum[0] / n : 0.0, n ? sum[1] / n : 0.0, n ? sum[2] / n : 0.0, n ? 100.0 * brassy / n : 0.0);
    Check(n > 3000 && brassy > n * 85 / 100, "w4", what);
}

// ---------------------------------------------------------------- the pictures

// A cell of a picture, its own viewport (the depth buffer's shared: each cell its own part of it).
void Cell(Gpu& g, UINT columns, UINT rows, UINT column, UINT row) {
    const float w = static_cast<float>(g.width) / static_cast<float>(columns), h = static_cast<float>(g.height) / static_cast<float>(rows);
    g.Viewport(static_cast<float>(column) * w, static_cast<float>(row) * h, w, h);
}

int Pictures(const std::string& dir, const std::string& out) {
    int failed = 0;
    const auto scene = [&](Gpu& g, Scene& s) {
        if (!Load(g, dir, s))
            return false;
        g.Skin(Either(dir, "meshraw\\ui\\weapons_mp7_mp7_d.mip0.bin"));
        return true;
    };
    const auto write = [&](Gpu& g, const char* name) {
        const bool ok = WriteBmp(out + "\\" + name, g.Pixels(), g.width, g.height);
        std::printf("%s %s\\%s\n", ok ? "written" : "NOT written", out.c_str(), name);
        failed += !ok;
    };
    // The gun on a kit that brings no magazine (the recording of 2026-12-09, a swap's); and the same frame with the mod's. From its left, and from below as
    // it's held.
    {
        Gpu g;
        Scene s;
        std::vector<Frame> frames;
        if (g.Make(1600, 1200) && scene(g, s) && Load(dir + "\\survey\\MP7_partial.bin", frames)) {
            const Frame& f = frames[frames.size() / 12];
            g.Clear(kGround);
            for (UINT row = 0; row < 2; ++row)
                for (UINT column = 0; column < 2; ++column) {
                    const ViewBlock view = row == 0 ? ViewFrom(FrameOf(f), {0.72f, -0.10f, 0.265f}, {0.02f, -0.050f, 0.265f}, 33.0f, 4.0f / 3.0f)
                                                    : ViewFrom(FrameOf(f), {0.16f, -0.34f, 0.08f}, {0.0f, -0.07f, 0.20f}, 36.0f, 4.0f / 3.0f);
                    Cell(g, 2, 2, column, row);
                    DrawFrame(g, s, f, view, column ? kMods : kNobodys, Seated(), true, row == 1);
                }
            write(g, "ownmag_kit.bmp");
        } else {
            ++failed;
        }
    }
    // The magazine close up, from both sides, from above, and its rounds.
    {
        Gpu g;
        Scene s;
        if (g.Make(1600, 1200) && scene(g, s)) {
            float at[3];
            ownmag::Apply(mp7rows::kOwnMag.seat, mp7rows::kOwnMag.middle, at);
            const V3 m{at[0], at[1], at[2]}, top{0.0f, at[1] + 0.040f, at[2] + 0.008f};
            const V3 eyes[4] = {{0.30f, m.y + 0.02f, m.z - 0.05f}, {-0.26f, m.y + 0.06f, m.z + 0.14f}, {0.05f, top.y + 0.13f, top.z - 0.10f}, {0.055f, top.y + 0.05f, top.z - 0.02f}};
            const V3 ats[4] = {m, m, top, top};
            const float degrees[4] = {24.0f, 24.0f, 30.0f, 46.0f};
            g.Clear(kGround);
            for (UINT c = 0; c < 4; ++c) {
                Cell(g, 2, 2, c % 2, c / 2);
                Alone(g, s, eyes[c], ats[c], degrees[c], 4.0f / 3.0f, true);
            }
            write(g, "ownmag_mag.bmp");
        } else {
            ++failed;
        }
    }
    // The game's own reload with rounds left (2026-12-12, the kit that brings the magazine): above the game's magazine, below the mod's at the same moments.
    {
        Gpu g;
        Scene s;
        std::vector<Frame> frames;
        if (g.Make(2400, 900) && scene(g, s) && Load(dir + "\\survey\\MP7R_partial.bin", frames)) {
            const std::vector<ownmag::Place> places = Places(frames);
            // ms by the recording's time: in the gun; let go of; falling; in the hand at the pouch; coming up; at the grip's mouth.
            const double moments[6] = {3600.0, 4125.0, 4262.0, 4700.0, 5150.0, 5292.0};
            g.Clear(kGround);
            for (UINT column = 0; column < 6; ++column) {
                size_t k = 0;
                while (k + 1 < frames.size() && (frames[k].serial - frames.front().serial) * 1000.0 / 72.0 < moments[column])
                    ++k;
                const ViewBlock view = ViewFrom(FrameOf(frames[k]), {1.02f, -0.16f, 0.36f}, {0.14f, -0.21f, 0.18f}, 52.0f, 400.0f / 450.0f);
                for (UINT row = 0; row < 2; ++row) {
                    Cell(g, 6, 2, column, row);
                    DrawFrame(g, s, frames[k], view, row ? kMods : kGames, places[k], true, true);
                }
            }
            write(g, "ownmag_reload.bmp");
        } else {
            ++failed;
        }
    }
    // ... close up, the view on the game's own magazine each time: falling, coming up in the hand, at the grip's mouth, going home.
    {
        Gpu g;
        Scene s;
        std::vector<Frame> frames;
        if (g.Make(2400, 1200) && scene(g, s) && Load(dir + "\\survey\\MP7R_partial.bin", frames)) {
            const std::vector<ownmag::Place> places = Places(frames);
            const double moments[4] = {4262.0, 5150.0, 5292.0, 5334.0};
            g.Clear(kGround);
            for (UINT column = 0; column < 4; ++column) {
                size_t k = 0;
                while (k + 1 < frames.size() && (frames[k].serial - frames.front().serial) * 1000.0 / 72.0 < moments[column])
                    ++k;
                const Record* mag = Find(frames[k], mp7rows::kMagCount, mp7rows::kMagStart, 2);
                float onGun[12], at[3] = {0.0f, -0.10f, 0.18f};
                if (mag) {
                    Relative(FrameOf(frames[k]), Entry(*mag, mp7rows::kMagBone), onGun);
                    ownmag::Apply(onGun, mp7rows::kOwnMag.middle, at);
                }
                const ViewBlock view = ViewFrom(FrameOf(frames[k]), {at[0] + 0.50f, at[1] + 0.06f, at[2] + 0.16f}, {at[0], at[1], at[2]}, 26.0f, 1.0f);
                for (UINT row = 0; row < 2; ++row) {
                    Cell(g, 4, 2, column, row);
                    DrawFrame(g, s, frames[k], view, row ? kMods : kGames, places[k], true, true);
                }
            }
            write(g, "ownmag_close.bmp");
        } else {
            ++failed;
        }
    }
    return failed;
}

}  // namespace

int main(int argc, char** argv) {
    std::string dir = "build", pictures;
    for (int a = 1; a < argc; ++a) {
        if (std::strcmp(argv[a], "--pictures") == 0 && a + 1 < argc)
            pictures = argv[++a];
        else
            dir = argv[a];
    }
    if (!pictures.empty())
        return Pictures(dir, pictures);
    std::printf("The MP7's magazine drawn by the mod, on a software graphics card: the recordings in %s\n", dir.c_str());
    Gpu g;
    if (!g.Make(640, 480)) {
        Skip("w1", "no software graphics card (WARP) or its shader compiler here");
        return Totals("ownmagtest");
    }
    Made(g);
    Scene scene;
    if (Load(g, dir, scene)) {
        g.Skin(Either(dir, "meshraw\\ui\\weapons_mp7_mp7_d.mip0.bin"));
        Games(g, dir, scene);
        Brass(g, scene);
    }
    return Totals("ownmagtest");
}
