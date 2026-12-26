// The M249's pouch off the gun (src/pouchshade.h) without the game: the word's numbers, and the shader on a software graphics card (WARP) beside the
// game's own for that draw (build\ps\1bb0e34f1be87932.dxbc as psdump saved it; SKIP without it), on a made-up sheet: a cloth of the texture's own grey
// with a darker stitch every 8 texels, and the same cloth with the gun's shadow painted over it.
//   p1  the word: 0 off, 1 the cloth's own grey, a grey within bounds
//   p2  the gain: 1 from the cloth's grey up, never over its most
//   p3  the shader compiles, at every grey the word can ask for
//   p4  on the cloth in the clear (its grey, stitches and all, over the one asked for: 40): every target's every number the game's own shader's
//   p5  on the shadowed cloth: its colour brought up to the clear cloth's, the stitch as much darker than its cloth as it was; the normal, shine and
//       light the game's to the last bit
//   p6  skin.cpp puts it round the mod's copies alone, off without a line
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/pouchshade.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
template <class... A> void Check(const char* row, bool ok, const char* format, A... a) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s ", ok ? "ok  " : "FAIL", row);
    std::printf(format, a...);
    std::printf("\n");
}
void Skip(const char* row, const char* why) {
    ++g_skipped;
    std::printf("SKIP %s %s\n", row, why);
}
std::string File(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}

constexpr int kSheet = 512, kOut = 256, kTargets = 4;
constexpr float kShadowed = 14.0f;  // of 255: the lid's top as the game's texture has it

ID3DBlob* Build(const char* text, size_t size, const char* entry, const char* profile, const D3D_SHADER_MACRO* macros) {
    ID3DBlob *code = nullptr, *errors = nullptr;
    if (FAILED(D3DCompile(text, size, "test", macros, nullptr, entry, profile, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)) && errors)
        std::printf("%s\n", static_cast<const char*>(errors->GetBufferPointer()));
    return code;
}
ID3DBlob* Mine(float grey) {
    char cloth[32], most[32];
    std::snprintf(cloth, sizeof(cloth), "%.6f", pouchshade::Linear(grey));
    std::snprintf(most, sizeof(most), "%.1f", pouchshade::kMostGain);
    const D3D_SHADER_MACRO macros[] = {{"SHADE_CLOTH", cloth}, {"SHADE_MOST", most}, {nullptr, nullptr}};
    return Build(pouchshade::kHlsl, sizeof(pouchshade::kHlsl) - 1, "PS", "ps_5_0", macros);
}

// What the game's vertex shader hands on, made up over the target: the UV across the sheet, a normal frame turning slowly, a place in front of the eye.
constexpr char kVs[] = R"(
struct O { float4 at : SV_Position; float4 place : TEXCOORD0; float4 a : TEXCOORD1; float4 b : TEXCOORD2; float4 c : TEXCOORD3; float4 uv : TEXCOORD4; };
O VS(uint id : SV_VertexID) {
    O o;
    float2 t = float2(id == 1 ? 2.0 : 0.0, id == 2 ? 2.0 : 0.0);
    o.at = float4(t.x * 2.0 - 1.0, 1.0 - t.y * 2.0, 0.0, 1.0);
    o.uv = float4(t, 0, 0);
    float w = t.x * 1.3 + t.y * 0.7;
    o.a = float4(cos(w), 0.0, sin(w), 0.0); o.b = float4(0.0, 1.0, 0.0, 0.0); o.c = float4(-sin(w), 0.0, cos(w), 0.0);
    o.place = float4(t.x - 0.5, t.y - 0.5, 0.6, 0.0);
    return o;
}
)";

struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11VertexShader* vs = nullptr;
    ID3D11ShaderResourceView* srv[3] = {};
    ID3D11SamplerState* sampler = nullptr;
    ID3D11Texture2D *target[kTargets] = {}, *staging = nullptr;
    ID3D11RenderTargetView* rtv[kTargets] = {};
    ID3D11Buffer* cb[3] = {};

    bool Sheet(int which, bool srgb, void (*texel)(int x, int y, uint8_t* rgba)) {
        std::vector<std::vector<uint8_t>> mips;
        std::vector<D3D11_SUBRESOURCE_DATA> data;
        std::vector<uint8_t> level(kSheet * kSheet * 4);
        for (int y = 0; y < kSheet; ++y)
            for (int x = 0; x < kSheet; ++x)
                texel(x, y, &level[(y * kSheet + x) * 4]);
        mips.push_back(level);
        for (int w = kSheet / 2; w >= 1; w /= 2) {
            const std::vector<uint8_t>& from = mips.back();
            std::vector<uint8_t> to(w * w * 4);
            for (int y = 0; y < w; ++y)
                for (int x = 0; x < w; ++x)
                    for (int c = 0; c < 4; ++c)
                        to[(y * w + x) * 4 + c] = static_cast<uint8_t>((from[(y * 2 * w * 2 + x * 2) * 4 + c] + from[(y * 2 * w * 2 + x * 2 + 1) * 4 + c] +
                                                                        from[((y * 2 + 1) * w * 2 + x * 2) * 4 + c] + from[((y * 2 + 1) * w * 2 + x * 2 + 1) * 4 + c] + 2) / 4);
            mips.push_back(to);
        }
        int w = kSheet;
        for (const auto& m : mips) {
            data.push_back({m.data(), static_cast<UINT>(w * 4), 0});
            w /= 2;
        }
        D3D11_TEXTURE2D_DESC d{kSheet, kSheet, static_cast<UINT>(mips.size()), 1, srgb ? DXGI_FORMAT_R8G8B8A8_UNORM_SRGB : DXGI_FORMAT_R8G8B8A8_UNORM, {1, 0}, D3D11_USAGE_IMMUTABLE,
                               D3D11_BIND_SHADER_RESOURCE, 0, 0};
        ID3D11Texture2D* t = nullptr;
        const bool ok = SUCCEEDED(device->CreateTexture2D(&d, data.data(), &t)) && SUCCEEDED(device->CreateShaderResourceView(t, nullptr, &srv[which]));
        if (t)
            t->Release();
        return ok;
    }
    bool Open() {
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        ID3DBlob* code = Build(kVs, sizeof(kVs) - 1, "VS", "vs_5_0", nullptr);
        bool ok = code && SUCCEEDED(device->CreateVertexShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &vs));
        ok = ok && Sheet(0, true, [](int x, int y, uint8_t* p) {
            const float cloth = x < kSheet / 2 ? pouchshade::kCloth + 2.0f : kShadowed;
            const uint8_t g = static_cast<uint8_t>(y % 8 == 0 ? cloth * 0.5f : cloth);
            p[0] = p[1] = p[2] = g, p[3] = 255;
        });
        ok = ok && Sheet(1, false, [](int x, int y, uint8_t* p) { p[0] = static_cast<uint8_t>(200 - x % 50), p[1] = static_cast<uint8_t>(40 + x % 64), p[2] = static_cast<uint8_t>(90 + y % 32), p[3] = 130; });
        ok = ok && Sheet(2, false, [](int x, int y, uint8_t* p) { p[0] = 255, p[1] = static_cast<uint8_t>(120 + y % 16), p[2] = 30, p[3] = static_cast<uint8_t>(120 + x % 16); });
        D3D11_SAMPLER_DESC sd{};
        sd.Filter = D3D11_FILTER_MIN_MAG_MIP_LINEAR;
        sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sd.MaxLOD = D3D11_FLOAT32_MAX;
        ok = ok && SUCCEEDED(device->CreateSamplerState(&sd, &sampler));
        for (int i = 0; i <= kTargets && ok; ++i) {
            const D3D11_TEXTURE2D_DESC d{kOut, kOut, 1, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, {1, 0}, i < kTargets ? D3D11_USAGE_DEFAULT : D3D11_USAGE_STAGING,
                                         i < kTargets ? static_cast<UINT>(D3D11_BIND_RENDER_TARGET) : 0u, i < kTargets ? 0u : static_cast<UINT>(D3D11_CPU_ACCESS_READ), 0};
            ok = SUCCEEDED(device->CreateTexture2D(&d, nullptr, i < kTargets ? &target[i] : &staging)) &&
                 (i == kTargets || SUCCEEDED(device->CreateRenderTargetView(target[i], nullptr, &rtv[i])));
        }
        const float probe[16] = {0.4f, 0.3f, 0.1f, 1.1f, 0.3f, 0.4f, 0.1f, 1.0f, 0.2f, 0.5f, 0.2f, 0.9f, 0.1f, 0.2f, 0.1f, 0.6f};
        const float external[20] = {0.9f, 0.9f, 0.9f, 0, 0.02f, 0, 0, 0, 4.0f, 4.0f, 0, 0, 0.3f, 0, 0, 0, 0.7f, 0, 0, 0};
        const float view[84] = {};
        const float* const from[3] = {probe, external, view};
        const UINT sizes[3] = {sizeof(probe), sizeof(external), sizeof(view)};
        for (int i = 0; i < 3 && ok; ++i) {
            const D3D11_BUFFER_DESC d{sizes[i], D3D11_USAGE_IMMUTABLE, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
            const D3D11_SUBRESOURCE_DATA s{from[i], 0, 0};
            ok = SUCCEEDED(device->CreateBuffer(&d, &s, &cb[i]));
        }
        return ok;
    }
    // One full picture with this pixel shader: its four targets, kOut * kOut * 4 numbers each.
    bool Draw(const void* code, size_t size, std::vector<float> out[kTargets]) {
        ID3D11PixelShader* ps = nullptr;
        if (FAILED(device->CreatePixelShader(code, size, nullptr, &ps)))
            return false;
        const D3D11_VIEWPORT vp{0, 0, kOut, kOut, 0, 1};
        ctx->RSSetViewports(1, &vp);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(vs, nullptr, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        ctx->PSSetShaderResources(1, 3, srv);
        ctx->PSSetSamplers(0, 1, &sampler);
        ctx->PSSetConstantBuffers(0, 3, cb);
        ctx->OMSetRenderTargets(kTargets, rtv, nullptr);
        ctx->Draw(3, 0);
        ps->Release();
        for (int i = 0; i < kTargets; ++i) {
            ctx->CopyResource(staging, target[i]);
            D3D11_MAPPED_SUBRESOURCE m;
            if (FAILED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m)))
                return false;
            out[i].resize(kOut * kOut * 4);
            for (int y = 0; y < kOut; ++y)
                std::memcpy(&out[i][y * kOut * 4], static_cast<const uint8_t*>(m.pData) + y * m.RowPitch, kOut * 16);
            ctx->Unmap(staging, 0);
        }
        return true;
    }
};

// The most two pictures differ in columns [from, to), one channel range.
float Differ(const std::vector<float>& a, const std::vector<float>& b, int from, int to) {
    float most = 0.0f;
    for (int y = 0; y < kOut; ++y)
        for (int x = from * 4; x < to * 4; ++x)
            most = std::fmax(most, std::fabs(a[y * kOut * 4 + x] - b[y * kOut * 4 + x]));
    return most;
}
// The mean colour (as painted, 0-255) over columns [from, to).
float Grey(const std::vector<float>& colour, int from, int to) {
    double sum = 0;
    for (int y = 0; y < kOut; ++y)
        for (int x = from; x < to; ++x) {
            const float linear = colour[(y * kOut + x) * 4] * colour[(y * kOut + x) * 4] / 0.9f;
            sum += 255.0 * (linear <= 0.0031308f ? linear * 12.92f : 1.055f * std::pow(linear, 1.0f / 2.4f) - 0.055f);
        }
    return static_cast<float>(sum / (kOut * (to - from)));
}
}  // namespace

int main() {
    using namespace pouchshade;
    Check("p1", GreyOf(0) == 0 && GreyOf(-1) == 0 && GreyOf(NAN) == 0 && GreyOf(1) == kCloth && GreyOf(5) == kLeast && GreyOf(70) == 70 && GreyOf(999) == kMostGrey,
          "the word: off, the cloth's own grey (%.0f), a grey within %.0f to %.0f", kCloth, kLeast, kMostGrey);
    const float cloth = Linear(kCloth);
    Check("p2", Gain(cloth, cloth) == 1.0f && Gain(1.0f, cloth) == 1.0f && Gain(0.0f, cloth) == kMostGain && Gain(cloth / 3, cloth) > 2.99f && Gain(cloth / 3, cloth) < 3.01f,
          "the gain: 1 from the cloth's grey up, %.0f at most", kMostGain);
    ID3DBlob* mine = Mine(kCloth);
    bool all = mine != nullptr;
    for (float grey : {kLeast, 70.0f, kMostGrey}) {
        ID3DBlob* b = Mine(grey);
        all = all && b;
        if (b)
            b->Release();
    }
    Check("p3", all, "the shader compiles (at 20, 48, 70 and 160)");
    Card card;
    const std::string game = File("build\\ps\\1bb0e34f1be87932.dxbc");
    if (!mine || !card.Open()) {
        Skip("p4", "no software graphics card (WARP) here");
    } else {
        std::vector<float> ours[kTargets], theirs[kTargets];
        const bool drawn = card.Draw(mine->GetBufferPointer(), mine->GetBufferSize(), ours);
        const int half = kOut / 2, edge = 40;  // (the edge between the two cloths, and the sheet's own wrap: the "round a point" picture mixes them)
        const float clear = Grey(ours[1], edge, half - edge), lifted = Grey(ours[1], half + edge, kOut - edge);
        if (game.empty()) {
            Skip("p4", "the game's own shader isn't in build\\ps: not compared with it");
            Check("p5", drawn && std::fabs(clear - lifted) < 4.0f, "the shadowed cloth brought up to the clear one's: %.1f and %.1f", lifted, clear);
        } else {
            const bool both = drawn && card.Draw(game.data(), game.size(), theirs);
            float d[kTargets] = {};
            std::vector<float> under[kTargets];  // (at 48 the sheet's stitches bring its own mean a little under: a lift of 4 of a hundred there, rightly)
            ID3DBlob* forty = Mine(40.0f);
            const bool drawn40 = both && forty && card.Draw(forty->GetBufferPointer(), forty->GetBufferSize(), under);
            for (int i = 0; i < kTargets && drawn40; ++i)
                d[i] = Differ(under[i], theirs[i], edge, half - edge);
            Check("p4", drawn40 && d[0] < 2e-5f && d[1] < 2e-5f && d[2] < 2e-5f && d[3] < 2e-4f,
                  "the clear cloth: every target as the game's own shader has it (at most %.7f %.7f %.7f %.7f off)", d[0], d[1], d[2], d[3]);
            const float dark = both ? Grey(theirs[1], half + edge, kOut - edge) : 0.0f;
            Check("p5", both && std::fabs(clear - lifted) < 4.0f && dark < 16.0f, "the shadowed cloth: %.1f of 255 in the game's shader, %.1f in ours, the clear cloth's %.1f", dark,
                  lifted, clear);
            // The stitch: every fourth row of the target (the sheet at half size), its share of the cloth beside it, the same in both.
            float share[2] = {}, others = 0.0f;
            if (both) {
                const int x = (half + kOut) / 2;
                for (int k = 0; k < 2; ++k) {
                    const std::vector<float>& c = k ? ours[1] : theirs[1];
                    share[k] = c[(128 * kOut + x) * 4] / c[(130 * kOut + x) * 4];
                }
                for (int i : {0, 2, 3})
                    others = std::fmax(others, Differ(ours[i], theirs[i], half, kOut));
                for (int y = 0; y < kOut; ++y)
                    others = std::fmax(others, std::fabs(ours[1][(y * kOut + x) * 4 + 3] - theirs[1][(y * kOut + x) * 4 + 3]));
            }
            Check("p5", both && share[0] < 0.95f && std::fabs(share[0] - share[1]) < 0.02f, "its stitch as much darker than its cloth as it was (%.3f, %.3f)", share[0], share[1]);
            Check("p5", both && others < 2e-4f, "its normal, shine and light the game's (at most %.6f off)", others);
        }
    }
    const std::string skin = File("src\\skin.cpp"), words = File("src\\oldfaults.h");
    if (skin.empty())
        Skip("p6", "the sources aren't here (run it from the project's folder)");
    else
        Check("p6", skin.find("const pouchshade::Copies pouch(ctx, count, start);") != std::string::npos && words.find("\"pouchshade\"") != std::string::npos,
              "skin.cpp puts it round the mod's copies; weapon.txt's word");
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
