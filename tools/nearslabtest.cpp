// What's nearer than 6 cm of the held gun in its own order (src/nearslab.h, as src/nearslabrun.cpp draws it), without the game:
//   n1  the near half's view: 0 at 2 mm, 1 a hair past the plane, rising all the way, x, y and w the game's own; the game's own near plane read back
//       from a view turned any way; a shadow map's, a 1 cm plane's and a view with a number not finite refused
//   n2  every depth of the near half in front of every depth of the far half more than 0.1 mm past the plane; a tenth of a millimetre told apart from
//       1 to 5 cm in 24 bits
//   n3  when: on under 25 cm, off past 30, settled for a whole frame, off once the gun's not drawn
//   n4  on a software graphics card (WARP), the 24-bit depth: a screw 4 cm off drawn after the plate 3 cm off it's behind: seen through it as the mod
//       draws now, hidden in two halves
//   n5  a floor from 2 to 60 cm: every pixel of it still drawn, none twice but for a line at the plane; past the plane its depth the same bits as the
//       game's own; the world behind left as it was
//   n6  the ACOG's own mesh (build\mesh_9273_12_*, mesh_72_9285_*; SKIP without them), the eye 1 to 6 cm behind the eyepiece, straight and 8 mm off:
//       the picture's area showing another surface than its true one (more than 0.3 mm nearer or further), as the mod draws now and in two halves
// Usage: nearslabtest [the dumps' folder, build] [--pics folder]   (pics: true | now | two halves, for each eye place)
// The exit code is the number of failed checks.
#include <windows.h>

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/nearslab.h"

namespace {
int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char text[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s %-4s %s: %s\n", pass ? "PASS" : "FAIL", id, what, text);
}

constexpr float kA = 1.000003f, kPlane = 0.06f;
constexpr int kSize = 768;
// A view from eye along +z (x and y as the gun's), focal length f, the game's depth or a near plane of its own.
void View(const float* eye, float f, float a, float nearest, float* m) {
    const float rows[16] = {f, 0, 0, -f * eye[0], 0, f, 0, -f * eye[1], 0, 0, a, -a * eye[2] - a * nearest, 0, 0, 1, -eye[2]};
    std::memcpy(m, rows, sizeof(rows));
}

void Sums() {
    int bad = 0;
    float worst = 0.0f;
    for (float yaw : {0.0f, 1.0f, 2.5f, 4.0f}) {
        const float w[4] = {std::sin(yaw) * 0.8f, 0.6f, std::cos(yaw) * 0.8f, 1234.5f};
        float m[16] = {1, 2, 3, 4, 5, 6, 7, 8}, out[16];
        for (int k = 0; k < 4; ++k)
            m[8 + k] = kA * w[k] - (k == 3 ? kPlane : 0.0f), m[12 + k] = w[k];
        bad += !nearslab::NearView(m, out);
        worst = std::max(worst, std::fabs(nearslab::NearOf(m) - kPlane));
        bad += std::memcmp(m, out, 8 * sizeof(float)) != 0 || std::memcmp(m + 12, out + 12, 4 * sizeof(float)) != 0;
    }
    float m[16], out[16];
    const float eye[3] = {0.1f, 0.2f, 0.3f};
    View(eye, 0.8f, kA, kPlane, m);
    bad += !nearslab::NearView(m, out);
    float last = -1.0f;
    for (float w = nearslab::kNearest; w <= kPlane; w += 0.0005f) {
        const float z = (out[10] * (eye[2] + w) + out[11]) / w;
        bad += !(z > last) || z < -1e-3f || z > 1.0f;
        last = z;
    }
    View(eye, 0.8f, kA, 0.01f, m);
    const bool one = nearslab::NearView(m, out);
    View(eye, 0.8f, 0.5f, kPlane, m);
    const bool other = nearslab::NearView(m, out);
    View(eye, 0.8f, kA, kPlane, m);
    m[13] = NAN;
    const bool nan = nearslab::NearView(m, out);
    float ortho[16] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0.01f, 0, 0, 0, 0, 1};
    const bool shadow = nearslab::NearView(ortho, out);
    Report("n1", "the near half's view", !bad && worst < 5e-4f && !one && !other && !nan && !shadow, "%d wrong; the plane read %.4f mm off; others taken: %d%d%d%d", bad, worst * 1000, one, other, nan, shadow);

    const float past = kA * (1.0f - kPlane / (kPlane + 0.0001f));
    const float top = nearslab::NearDepth(kPlane, kPlane);
    int merged = 0;
    for (float w = 0.01f; w < 0.05f; w += 0.0007f)
        merged += std::floor(nearslab::NearDepth(w, kPlane) * 16777215.0f) == std::floor(nearslab::NearDepth(w + 0.0001f, kPlane) * 16777215.0f);
    Report("n2", "the near half in front of the far", top <= nearslab::kRange && past > top && merged == 0, "at the plane %.6f, 0.1 mm past it %.6f; 0.1 mm not told apart at %d of 58 places", top, past, merged);

    nearslab::Gate g;
    bool on[8];
    g.Note(1, 0.24f), on[0] = g.on;                    // (this frame's: not yet)
    g.Note(1, 0.40f), g.Note(2, 0.5f), on[1] = g.on;   // the nearest of the frame before
    g.Note(2, 0.28f), g.Note(3, 0.28f), on[2] = g.on;  // still on up to 30 cm
    g.Note(4, 0.31f), g.Note(5, 0.2f), on[3] = g.on;   // off
    g.Note(6, 0.2f), on[4] = g.on;
    g.Note(20, 0.2f), on[5] = g.on;                    // not drawn meanwhile
    const float pose[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    const float at[3] = {0.0f, 0.06f, -0.2f};
    const bool line = std::fabs(nearslab::EyeFrom(pose, at) - 0.06f) < 1e-5f;
    Report("n3", "when", !on[0] && on[1] && on[2] && !on[3] && on[4] && !on[5] && line, "%d%d%d%d%d%d (011010: not yet, on, on to 30 cm, off, on, off)", on[0], on[1], on[2], on[3], on[4], on[5]);
}

// The game's per-view constants: both view-projections changed, the one from the camera's place (+240) giving the near half's depths.
void Block() {
    float block[88] = {}, was[88];
    for (int i = 0; i < 88; ++i)
        block[i] = 0.01f * i;
    const float eye[3] = {-1138.6f, 158.9f, -322.9f}, none[3] = {};
    View(eye, 1.3f, kA, kPlane, block + 44);
    View(none, 1.3f, kA, kPlane, block + 60);
    std::memcpy(was, block, sizeof(was));
    const bool taken = nearslab::NearBlock(block);
    int others = 0;
    for (int i = 0; i < 88; ++i)
        if (!(i >= 52 && i < 56) && !(i >= 68 && i < 72))  // (the two z rows)
            others += block[i] != was[i];
    float worst = 0.0f;
    for (float w = nearslab::kNearest; w <= kPlane; w += 0.0005f) {
        const float p[4] = {0.01f, -0.02f, w, 1};
        float z = 0, q = 0;
        for (int k = 0; k < 4; ++k)
            z += block[68 + k] * p[k], q += block[72 + k] * p[k];
        if (q > 0)
            worst = std::max(worst, std::fabs(z / q * nearslab::kRange - nearslab::NearDepth(q, kPlane)));
    }
    float wrong[88];
    std::memcpy(wrong, was, sizeof(wrong));
    std::memset(wrong + 60, 0, 64);
    const bool refused = !nearslab::NearBlock(wrong);
    Report("n7", "the per-view constants the guns' shaders read (+240, and +176 with it)", taken && refused && others == 0 && worst < 1e-6f,
           "taken %d, one without its +240 refused %d, %d other numbers changed, its depths %.1e off", taken, refused, others, worst);
}

// ---- The software graphics card ----
struct Vertex {
    float at[3];
    float id;
};
enum How { kTrue, kNow, kHalves, kGame };
const char kShader[] =
    "cbuffer V : register(b0) { row_major float4x4 vp; }\n"
    "struct O { float4 p : SV_Position; float2 t : T; };\n"
    "O vs(float3 p : P, float id : I) { O o; o.p = mul(vp, float4(p, 1)); o.t = float2(o.p.w, id); return o; }\n"
    "struct R { float4 c : SV_Target0; float n : SV_Target1; };\n"
    "R ps(O i) { R r; r.c = float4(i.t, 0, 1); r.n = 1; return r; }\n";
struct Picture {
    std::vector<float> w, id, count;
    std::vector<uint32_t> depth;
};
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Texture2D *colour = nullptr, *colourRead = nullptr, *count = nullptr, *countRead = nullptr, *depth[2] = {}, *depthRead = nullptr;
    ID3D11RenderTargetView* targets[2] = {};
    ID3D11DepthStencilView* dsv[2] = {};
    ID3D11RasterizerState* raster[3][2] = {};  // culled none, back, front; cut or not
    ID3D11DepthStencilState* less = nullptr;
    ID3D11BlendState* add = nullptr;
    ID3D11Buffer* view = nullptr;

    bool Make() {
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        ID3DBlob *v = nullptr, *p = nullptr, *e = nullptr;
        if (FAILED(D3DCompile(kShader, sizeof(kShader) - 1, nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &v, &e)) || FAILED(D3DCompile(kShader, sizeof(kShader) - 1, nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &p, &e)))
            return false;
        device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
        device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps);
        const D3D11_INPUT_ELEMENT_DESC in[] = {{"P", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0}, {"I", 0, DXGI_FORMAT_R32_FLOAT, 0, 12, D3D11_INPUT_PER_VERTEX_DATA, 0}};
        device->CreateInputLayout(in, 2, v->GetBufferPointer(), v->GetBufferSize(), &layout);
        auto texture = [&](DXGI_FORMAT f, UINT bind, bool read) {
            D3D11_TEXTURE2D_DESC d{kSize, kSize, 1, 1, f, {1, 0}, read ? D3D11_USAGE_STAGING : D3D11_USAGE_DEFAULT, read ? 0u : bind, read ? static_cast<UINT>(D3D11_CPU_ACCESS_READ) : 0u, 0};
            ID3D11Texture2D* t = nullptr;
            device->CreateTexture2D(&d, nullptr, &t);
            return t;
        };
        colour = texture(DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_RENDER_TARGET, false), colourRead = texture(DXGI_FORMAT_R32G32B32A32_FLOAT, 0, true);
        count = texture(DXGI_FORMAT_R32_FLOAT, D3D11_BIND_RENDER_TARGET, false), countRead = texture(DXGI_FORMAT_R32_FLOAT, 0, true);
        depth[0] = texture(DXGI_FORMAT_D24_UNORM_S8_UINT, D3D11_BIND_DEPTH_STENCIL, false), depthRead = texture(DXGI_FORMAT_D24_UNORM_S8_UINT, 0, true);
        depth[1] = texture(DXGI_FORMAT_D32_FLOAT, D3D11_BIND_DEPTH_STENCIL, false);
        if (!colour || !count || !depth[0] || !depth[1] || !depthRead)
            return false;
        device->CreateRenderTargetView(colour, nullptr, &targets[0]);
        device->CreateRenderTargetView(count, nullptr, &targets[1]);
        for (int i = 0; i < 2; ++i)
            device->CreateDepthStencilView(depth[i], nullptr, &dsv[i]);
        for (int c = 0; c < 3; ++c)
            for (int cut = 0; cut < 2; ++cut) {
                D3D11_RASTERIZER_DESC r{};
                r.FillMode = D3D11_FILL_SOLID, r.CullMode = c == 0 ? D3D11_CULL_NONE : c == 1 ? D3D11_CULL_BACK : D3D11_CULL_FRONT, r.DepthClipEnable = cut;
                device->CreateRasterizerState(&r, &raster[c][cut]);
            }
        D3D11_DEPTH_STENCIL_DESC s{};
        s.DepthEnable = TRUE, s.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL, s.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        device->CreateDepthStencilState(&s, &less);
        D3D11_BLEND_DESC b{};
        b.IndependentBlendEnable = TRUE;
        b.RenderTarget[0].RenderTargetWriteMask = 15;
        b.RenderTarget[1] = {TRUE, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, 15};
        device->CreateBlendState(&b, &add);
        const D3D11_BUFFER_DESC c{64, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
        device->CreateBuffer(&c, nullptr, &view);
        return view && add && less && targets[0] && targets[1] && dsv[0] && dsv[1];
    }
    // Each list of triangles one draw, the first the world's (cut, the game's own depth) when world.
    Picture Draw(const std::vector<std::vector<Vertex>>& draws, bool world, const float* eye, float f, How how, int cull, bool lens = false) {
        const int d = how == kTrue ? 1 : 0;
        const float nothing[4] = {-1, -1, -1, -1}, none[4] = {};
        ctx->ClearRenderTargetView(targets[0], nothing);
        ctx->ClearRenderTargetView(targets[1], none);
        ctx->ClearDepthStencilView(dsv[d], D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
        ctx->OMSetRenderTargets(2, targets, dsv[d]);
        ctx->OMSetDepthStencilState(less, 0);
        ctx->OMSetBlendState(add, none, 0xFFFFFFFFu);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->IASetInputLayout(layout);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetConstantBuffers(0, 1, &view);
        const D3D11_VIEWPORT whole{0, 0, kSize, kSize, 0, 1}, close{0, 0, kSize, kSize, 0, nearslab::kRange};
        float game[16], own[16];
        View(eye, f, how == kTrue ? 1.0f : kA, how == kTrue ? nearslab::kNearest : kPlane, game);
        nearslab::NearView(game, own);
        for (size_t i = 0; i < draws.size(); ++i) {
            const D3D11_BUFFER_DESC bd{static_cast<UINT>(draws[i].size() * sizeof(Vertex)), D3D11_USAGE_IMMUTABLE, D3D11_BIND_VERTEX_BUFFER, 0, 0, 0};
            const D3D11_SUBRESOURCE_DATA data{draws[i].data(), 0, 0};
            ID3D11Buffer* vb = nullptr;
            device->CreateBuffer(&bd, &data, &vb);
            const UINT stride = sizeof(Vertex), zero = 0;
            ctx->IASetVertexBuffers(0, 1, &vb, &stride, &zero);
            const bool worlds = world && i == 0;
            const int side = worlds || (lens && i == 1) ? 0 : cull;  // (the lens seen from both sides)
            if (how == kHalves && !worlds) {
                ctx->RSSetState(raster[side][1]);
                ctx->RSSetViewports(1, &close);
                ctx->UpdateSubresource(view, 0, nullptr, own, 0, 0);
                ctx->Draw(static_cast<UINT>(draws[i].size()), 0);
            }
            ctx->RSSetState(raster[side][how != kNow || worlds]);
            ctx->RSSetViewports(1, &whole);
            ctx->UpdateSubresource(view, 0, nullptr, game, 0, 0);
            ctx->Draw(static_cast<UINT>(draws[i].size()), 0);
            vb->Release();
        }
        Picture p;
        const size_t n = static_cast<size_t>(kSize) * kSize;
        p.w.resize(n), p.id.resize(n), p.count.resize(n);
        D3D11_MAPPED_SUBRESOURCE m;
        ctx->CopyResource(colourRead, colour);
        ctx->Map(colourRead, 0, D3D11_MAP_READ, 0, &m);
        for (int y = 0; y < kSize; ++y)
            for (int x = 0; x < kSize; ++x) {
                const float* c = reinterpret_cast<const float*>(static_cast<const uint8_t*>(m.pData) + y * m.RowPitch) + x * 4;
                p.w[y * kSize + x] = c[0], p.id[y * kSize + x] = std::round(c[1]);  // (interpolated: a hair off)
            }
        ctx->Unmap(colourRead, 0);
        ctx->CopyResource(countRead, count);
        ctx->Map(countRead, 0, D3D11_MAP_READ, 0, &m);
        for (int y = 0; y < kSize; ++y)
            std::memcpy(&p.count[y * kSize], static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
        ctx->Unmap(countRead, 0);
        if (d == 0) {
            p.depth.resize(n);
            ctx->CopyResource(depthRead, depth[0]);
            ctx->Map(depthRead, 0, D3D11_MAP_READ, 0, &m);
            for (int y = 0; y < kSize; ++y)
                std::memcpy(&p.depth[y * kSize], static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kSize * 4);
            ctx->Unmap(depthRead, 0);
        }
        return p;
    }
};

void Quad(std::vector<Vertex>& out, float x, float y, float half, float z, float id) {
    const Vertex v[4] = {{{x - half, y - half, z}, id}, {{x + half, y - half, z}, id}, {{x - half, y + half, z}, id}, {{x + half, y + half, z}, id}};
    for (int i : {0, 1, 2, 2, 1, 3})
        out.push_back(v[i]);
}

void Plates(Card& card) {
    const float eye[3] = {};
    std::vector<std::vector<Vertex>> draws(3);
    Quad(draws[0], 0, 0, 5.0f, 1.0f, 1);      // the world's wall
    Quad(draws[1], 0, 0, 0.02f, 0.03f, 2);    // the plate
    Quad(draws[2], 0, 0, 0.004f, 0.04f, 3);   // the screw behind it, drawn after it
    const size_t middle = static_cast<size_t>(kSize / 2) * kSize + kSize / 2;
    const Picture now = card.Draw(draws, true, eye, 0.8f, kNow, 0), two = card.Draw(draws, true, eye, 0.8f, kHalves, 0);
    Report("n4", "a screw behind a plate", now.id[middle] == 3.0f && two.id[middle] == 2.0f, "shown: %s as now, %s in two halves (the plate wanted)", now.id[middle] == 3.0f ? "the screw" : "the plate",
           two.id[middle] == 2.0f ? "the plate" : "the screw");

    std::vector<std::vector<Vertex>> floor(2);
    Quad(floor[0], 0, 0, 5.0f, 1.0f, 1);
    const Vertex f[4] = {{{-0.3f, -0.015f, 0.01f}, 4}, {{0.3f, -0.015f, 0.01f}, 4}, {{-0.3f, -0.05f, 0.6f}, 4}, {{0.3f, -0.05f, 0.6f}, 4}};
    for (int i : {0, 1, 2, 2, 1, 3})
        floor[1].push_back(f[i]);
    const Picture a = card.Draw(floor, true, eye, 0.8f, kNow, 0), b = card.Draw(floor, true, eye, 0.8f, kHalves, 0), game = card.Draw(floor, true, eye, 0.8f, kGame, 0);
    int all = 0, missing = 0, twice = 0, worldMoved = 0, farMoved = 0, close = 0;
    for (size_t i = 0; i < a.id.size(); ++i) {
        if (a.id[i] == 4.0f) {
            ++all;
            missing += b.id[i] != 4.0f;
            twice += b.count[i] > a.count[i] + 0.5f;
            close += b.w[i] < kPlane;
            if (b.w[i] > kPlane * nearslab::kOver)
                farMoved += game.depth[i] != b.depth[i];
        } else {
            worldMoved += a.depth[i] != b.depth[i] || b.id[i] != a.id[i];
        }
    }
    Report("n5", "a floor through the plane", all > 1000 && close > 1000 && !missing && twice <= kSize && !worldMoved && !farMoved,
           "%d pixels (%d nearer than 6 cm): %d missing, %d drawn twice, %d of the far half's depths changed, %d of the world's pixels", all, close, missing, twice, farMoved, worldMoved);
}

float Half(uint16_t h) {
    const int e = (h >> 10) & 31, m = h & 1023;
    const float v = e == 0 ? std::ldexp(m / 1024.0f, -14) : std::ldexp(1.0f + m / 1024.0f, e - 15);
    return h & 0x8000 ? -v : v;
}
bool Mesh(const std::string& prefix, unsigned count, unsigned start, size_t offset, std::vector<Vertex>& out) {
    auto read = [](const std::string& path) {
        std::ifstream f(path, std::ios::binary);
        return std::vector<char>(std::istreambuf_iterator<char>(f), {});
    };
    const std::vector<char> ib = read(prefix + "ib.bin"), vb = read(prefix + "vb0.bin");
    if (ib.size() < (start + count) * 2ull || vb.empty())
        return false;
    for (unsigned i = 0; i < count; ++i) {
        uint16_t n, h[3];
        std::memcpy(&n, &ib[(start + i) * 2], 2);
        const size_t at = offset + n * 32ull;
        if (at + 6 > vb.size())
            return false;
        std::memcpy(h, &vb[at], 6);
        out.push_back({{Half(h[0]), Half(h[1]), Half(h[2])}, static_cast<float>(i / 3)});
    }
    return true;
}
// Its parts by the mesh's own runs (docs/research/scope-nails.md section 1): the screws and nuts red, the housing grey, the lens blue.
void Colour(float id, bool lens, uint8_t* c) {
    const int t = static_cast<int>(id);
    const uint8_t kNail[3] = {40, 40, 230}, kBody[3] = {120, 120, 120}, kRing[3] = {70, 70, 70}, kLens[3] = {220, 170, 90}, kNone[3] = {255, 255, 255};
    const bool nail = (t >= 655 && t <= 990) || (t >= 2172 && t <= 2547) || (t >= 2879 && t <= 3058);
    std::memcpy(c, t < 0 ? kNone : lens ? kLens : nail ? kNail : t >= 2687 && t <= 2878 ? kRing : kBody, 3);
}
void Acog(Card& card, const std::string& folder, const std::string& pics) {
    std::vector<std::vector<Vertex>> draws(2);
    if (!Mesh(folder + "/mesh_9273_12_", 9273, 12, 192, draws[0]) || !Mesh(folder + "/mesh_72_9285_", 72, 9285, 101984, draws[1])) {
        ++g_skipped;
        std::printf("SKIP n6 the ACOG's mesh: no dumps in %s\n", folder.c_str());
        return;
    }
    for (Vertex& v : draws[1])
        v.id += 10000.0f;
    // Culled as the game culls it: the way round that leaves the eyepiece's rear face.
    const float f = 0.75f;  // (about 106 degrees)
    float before = 0.0f, after = 0.0f, most = 0.0f;
    int places = 0;
    for (float back : {1.0f, 1.5f, 2.0f, 3.0f, 4.0f, 5.0f, 6.0f})
        for (float aside : {0.0f, 0.008f}) {
            const float eye[3] = {aside, 0.0317f, -0.0673f - back * 0.01f};
            float wrong[2] = {};
            Picture p[3];
            for (int cull : {1, 2}) {
                Picture t = card.Draw(draws, false, eye, f, kTrue, cull, true), n = card.Draw(draws, false, eye, f, kNow, cull, true), h = card.Draw(draws, false, eye, f, kHalves, cull, true);
                for (int y = 0; y < kSize; ++y)
                    for (int x = 0; x < kSize; ++x) {
                        const size_t i = static_cast<size_t>(y) * kSize + x;
                        const float u = (x + 0.5f) / kSize * 2 - 1, v = (y + 0.5f) / kSize * 2 - 1, r2 = 1 + (u * u + v * v) / (f * f);
                        const float area = std::pow(2.0f / kSize / f * 57.29578f, 2.0f) / (r2 * std::sqrt(r2));  // this pixel's square degrees
                        wrong[0] += std::fabs(t.w[i] - n.w[i]) > 0.0003f ? area : 0.0f;
                        wrong[1] += std::fabs(t.w[i] - h.w[i]) > 0.0003f ? area : 0.0f;
                    }
                if (cull == 2)
                    p[0] = t, p[1] = n, p[2] = h;
            }
            before += wrong[0], after += wrong[1], most = std::max(most, wrong[1]);
            ++places;
            std::printf("     n6 the eye %.1f cm behind, %.0f mm aside: %.1f square degrees wrong as now, %.2f in two halves (both ways round)\n", back, aside * 1000, wrong[0], wrong[1]);
            if (!pics.empty() && aside == 0.0f) {
                const int w = kSize * 3 + 16;
                std::vector<uint8_t> rgb(static_cast<size_t>(w) * 3 * kSize, 0);
                for (int k = 0; k < 3; ++k)
                    for (int y = 0; y < kSize; ++y)
                        for (int x = 0; x < kSize; ++x) {
                            const float id = p[k].id[static_cast<size_t>(y) * kSize + x];
                            Colour(id >= 10000.0f ? 0.0f : id, id >= 10000.0f, &rgb[(static_cast<size_t>(kSize - 1 - y) * w + x + k * (kSize + 8)) * 3]);
                        }
                const int row = (w * 3 + 3) & ~3;
                BITMAPFILEHEADER fh{0x4D42, static_cast<DWORD>(54 + row * kSize), 0, 0, 54};
                BITMAPINFOHEADER ih{40, w, kSize, 1, 24, BI_RGB, 0, 0, 0, 0, 0};
                char name[64];
                std::snprintf(name, sizeof(name), "/acog_eye_%.1fcm.bmp", back);
                std::ofstream o(pics + name, std::ios::binary);
                o.write(reinterpret_cast<char*>(&fh), 14), o.write(reinterpret_cast<char*>(&ih), 40);
                std::vector<uint8_t> line(row);
                for (int y = 0; y < kSize; ++y) {
                    std::memcpy(line.data(), &rgb[static_cast<size_t>(y) * w * 3], w * 3);
                    o.write(reinterpret_cast<char*>(line.data()), row);
                }
            }
        }
    Report("n6", "the ACOG's own mesh, the eye at it", before / places > 20.0f && after < before * 0.02f && most < 8.0f, "%d eye places: %.1f square degrees wrong on average as now, %.2f in two halves (%.2f at most)", places, before / places,
           after / places, most);
}
// n8: a draw whose view wasn't known: off from the next frame, for 5 s, then tried again; longer each time, 80 s at most; the frame it came in as it was.
void Held() {
    nearslab::Gate g;
    uint32_t f = 100;
    auto frame = [&](bool unknown) {
        g.Note(++f, 0.10f, unknown);
        return g.on;
    };
    frame(false), frame(false);
    const bool before = frame(false);
    const bool next = !frame(true);
    bool off = true;
    int waited = 1;
    while (waited < 100000 && !frame(false))
        ++waited;
    const int first = waited;
    off = !frame(true);
    for (waited = 1; waited < 100000 && !frame(false);)
        ++waited;
    const int second = waited;
    for (int i = 0; i < 40; ++i) {
        frame(true);
        for (waited = 1; waited < 100000 && !frame(false);)
            ++waited;
    }
    Report("n8", "a draw with no view known", before && next && off && first == 360 && second == 720 && waited == 5760, "on before %d, off from the next frame %d, back after %d frames, then %d, at most %d",
           before, next, first, second, waited);
}
}  // namespace

int main(int argc, char** argv) {
    std::string folder = "build", pics;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "--pics") == 0 && i + 1 < argc)
            pics = argv[++i];
        else
            folder = argv[i];
    Sums();
    Block();
    Held();
    Card card;
    if (card.Make()) {
        Plates(card);
        Acog(card, folder, pics);
    } else {
        Report("n4", "the software graphics card", false, "couldn't be made");
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
