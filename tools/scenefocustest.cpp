// The picture's focus on the toy in his hands (src/scenefocus.h, scenefocusrun.h, weapon.txt "scenefocus 1", the default), without the game: its shader drawn by Direct3D's
// own software renderer (WARP) over a depth that grows across the picture. Each check prints PASS, FAIL or SKIP; the exit code is the number failed.
//   h1  the word: on with no line and no file, 0 and 1, its line alone taken out
//   s1  the waking up's own numbers (no focus, an amount alone): 0 to 0.75 m, the game's from 1.6 m on, at a fifth of it too; a focus of the game's kept, times the same
//   s2  the draw's scope: the game's shader back after it; nothing changed with the word off, no toy, a bigger draw or another shader
//   a1  the blur's amount round the game's own post-processing: under 1 in the call by the game's own sum, the view's own back after it; nothing with the word off, no toy, an amount
//       of its own under 1 or one forced by the console
//   w1  the wiring (SKIP without src beside)

#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

namespace logx {
std::vector<std::string> g_lines;
void Write(const char* fmt, ...) {
    char text[2048];
    va_list a;
    va_start(a, fmt);
    std::vsnprintf(text, sizeof(text), fmt, a);
    va_end(a);
    g_lines.push_back(text);
}
}  // namespace logx

#include "../src/scenefocusrun.h"

namespace {
std::map<ID3D11PixelShader*, uint64_t> g_sums;
}
namespace shaders {
uint64_t ChecksumOf(ID3D11PixelShader* ps) { return g_sums.count(ps) ? g_sums[ps] : 0; }
void NoteAs(ID3D11PixelShader* ps, uint64_t sum) { g_sums[ps] = sum; }
}  // namespace shaders

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
std::string F(const char* f, ...) {
    char text[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    return text;
}
void Check(const char* id, bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
}
void Skip(const char* id, const char* why) {
    ++g_skipped;
    std::printf("%-4s SKIP  %s\n", id, why);
}

void Word() {
    scenefocusrun::ReadWord(nullptr);
    const bool none = scenefocusrun::g_on;
    std::string zero = "scenehold 1\nscenefocus 0\nscenearms 1\n", one = "scenefocus 1\n", other = "scenearms 1\n";
    scenefocusrun::ReadWord(zero.data());
    const bool off = !scenefocusrun::g_on && zero.find("scenefocus") == std::string::npos && zero.find("scenehold 1\n") == 0 && zero.find("\nscenearms 1\n") != std::string::npos;
    scenefocusrun::ReadWord(other.data());
    const bool line = scenefocusrun::g_on;
    scenefocusrun::ReadWord(one.data());
    Check("h1", none && off && line && scenefocusrun::g_on, F("no file %d, no line %d, 0 and its line alone taken out %d", none, line, off));
}

constexpr int kWide = 64;
constexpr float kFar = 3.2f;  // metres at the picture's right edge
ID3DBlob* Code(const char* text, const char* entry, const char* profile) {
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    if (FAILED(D3DCompile(text, std::strlen(text), "test", nullptr, nullptr, entry, profile, 0, 0, &code, &errors)))
        std::printf("%s\n", errors ? static_cast<const char*>(errors->GetBufferPointer()) : "?");
    return code;
}
void Drawing() {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx))) {
        Skip("s1", "no software renderer here");
        return;
    }
    // The game's corners: place, a full first coordinate, the picture's own in the second.
    ID3DBlob* const v = Code("void main(uint i : SV_VertexID, out float4 p : SV_Position, out float4 a : TEXCOORD0, out float2 uv : TEXCOORD1) {"
                             " uv = float2(i == 1 ? 2 : 0, i == 2 ? 2 : 0); p = float4(uv.x * 2 - 1, 1 - uv.y * 2, 0, 1); a = 9; }", "main", "vs_5_0");
    ID3DBlob* const o = Code("float4 main() : SV_Target { return float4(0, 1, 0, 0.5); }", "main", "ps_5_0");
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader *game = nullptr, *another = nullptr;
    device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
    device->CreatePixelShader(o->GetBufferPointer(), o->GetBufferSize(), nullptr, &game);
    device->CreatePixelShader(o->GetBufferPointer(), o->GetBufferSize(), nullptr, &another);
    shaders::NoteAs(game, eyefx::kDofByDistance);
    std::vector<float> metres(kWide), red(kWide * 4, 0.25f), numbers(3200, 77.0f);
    for (int i = 0; i < kWide; ++i)
        metres[i] = (i + 0.5f) / kWide * kFar;
    const auto texture = [&](DXGI_FORMAT format, UINT bind, D3D11_USAGE usage, UINT cpu, const void* data, UINT pitch) {
        D3D11_TEXTURE2D_DESC d{kWide, 1, 1, 1, format, {1, 0}, usage, bind, cpu, 0};
        D3D11_SUBRESOURCE_DATA s{data, pitch, 0};
        ID3D11Texture2D* t = nullptr;
        device->CreateTexture2D(&d, data ? &s : nullptr, &t);
        return t;
    };
    ID3D11Texture2D* const depth = texture(DXGI_FORMAT_R32_FLOAT, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, metres.data(), kWide * 4);
    ID3D11Texture2D* const soft = texture(DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_SHADER_RESOURCE, D3D11_USAGE_DEFAULT, 0, red.data(), kWide * 16);
    ID3D11Texture2D* const target = texture(DXGI_FORMAT_R32G32B32A32_FLOAT, D3D11_BIND_RENDER_TARGET, D3D11_USAGE_DEFAULT, 0, nullptr, 0);
    ID3D11Texture2D* const read = texture(DXGI_FORMAT_R32G32B32A32_FLOAT, 0, D3D11_USAGE_STAGING, D3D11_CPU_ACCESS_READ, nullptr, 0);
    ID3D11ShaderResourceView* views[2] = {};
    device->CreateShaderResourceView(soft, nullptr, &views[0]);
    device->CreateShaderResourceView(depth, nullptr, &views[1]);
    ID3D11RenderTargetView* rtv = nullptr;
    device->CreateRenderTargetView(target, nullptr, &rtv);
    D3D11_SAMPLER_DESC sd{};
    sd.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
    sd.AddressU = sd.AddressV = sd.AddressW = D3D11_TEXTURE_ADDRESS_CLAMP;
    ID3D11SamplerState* sampler = nullptr;
    device->CreateSamplerState(&sd, &sampler);
    ID3D11SamplerState* const samplers[2] = {sampler, sampler};
    const D3D11_BUFFER_DESC bd{12800, D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    ID3D11Buffer* constants = nullptr;
    device->CreateBuffer(&bd, nullptr, &constants);
    const D3D11_VIEWPORT port{0, 0, kWide, 1, 0, 1};
    ctx->RSSetViewports(1, &port);
    ctx->OMSetRenderTargets(1, &rtv, nullptr);
    ctx->VSSetShader(vs, nullptr, 0);
    ctx->PSSetShaderResources(0, 2, views);
    ctx->PSSetSamplers(0, 2, samplers);
    ctx->PSSetConstantBuffers(0, 1, &constants);
    ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    const auto draw = [&](ID3D11PixelShader* ps, float focus, float nearer, float further, float amount, UINT asked, bool& back) {
        numbers[80] = focus, numbers[81] = nearer, numbers[82] = further, numbers[83] = amount;
        ctx->UpdateSubresource(constants, 0, nullptr, numbers.data(), 0, 0);
        ctx->PSSetShader(ps, nullptr, 0);
        {
            scenefocusrun::Focus scope(ctx, asked);
            ctx->Draw(3, 0);
        }
        ID3D11PixelShader* now = nullptr;
        ctx->PSGetShader(&now, nullptr, nullptr);
        back = now == ps;
        if (now)
            now->Release();
        ctx->CopyResource(read, target);
        D3D11_MAPPED_SUBRESOURCE m{};
        std::vector<float> out(kWide * 4);
        if (SUCCEEDED(ctx->Map(read, 0, D3D11_MAP_READ, 0, &m))) {
            std::memcpy(out.data(), m.pData, kWide * 16);
            ctx->Unmap(read, 0);
        }
        return out;
    };
    const auto wrong = [&](const std::vector<float>& got, float focus, float nearer, float further, float amount) {
        int n = 0;
        for (int i = 0; i < kWide; ++i) {
            const float off = metres[i] - focus;
            const float share = std::min(std::clamp((off > 0 ? further : nearer) * std::fabs(off), 0.0f, 1.0f) + amount, 1.0f);
            const float t = std::clamp((metres[i] - scenefocus::kSharp) / (scenefocus::kSoft - scenefocus::kSharp), 0.0f, 1.0f);
            n += std::fabs(got[i * 4 + 3] - share * t * t * (3.0f - 2.0f * t)) > 1e-4f || std::fabs(got[i * 4] - 0.25f) > 1e-5f;
        }
        return n;
    };
    bool b[8] = {};
    scenefocusrun::NoteToy();
    const std::vector<float> whole = draw(game, 0, 0, 0, 50.0f, 3, b[0]);
    scenefocusrun::NoteToy();  // (before each: a busy machine takes longer than the quarter of a second it's held for)
    const std::vector<float> fifth = draw(game, 0, 0, 0, 0.2f, 3, b[1]);
    scenefocusrun::NoteToy();
    const std::vector<float> focused = draw(game, 1.0f, 0.5f, 0.3f, 0.1f, 6, b[2]);
    const int w0 = wrong(whole, 0, 0, 0, 50.0f), w1 = wrong(fifth, 0, 0, 0, 0.2f), w2 = wrong(focused, 1.0f, 0.5f, 0.3f, 0.1f);
    const int arm = static_cast<int>(0.5f / kFar * kWide), wall = static_cast<int>(2.0f / kFar * kWide);
    Check("s1", !w0 && !w1 && !w2 && whole[arm * 4 + 3] == 0.0f && whole[wall * 4 + 3] == 1.0f,
          F("the share at half a metre %.2f, at two %.2f, faded to a fifth %.2f; of 64 pixels wrong %d, %d, and %d with a focus of the game's", whole[arm * 4 + 3], whole[wall * 4 + 3],
            fifth[wall * 4 + 3], w0, w1, w2));
    const auto games = [](const std::vector<float>& got) { return got[1] == 1.0f && got[3] == 0.5f; };
    const std::vector<float> big = draw(game, 0, 0, 0, 1, 7, b[3]), foreign = draw(another, 0, 0, 0, 1, 3, b[4]);
    scenefocusrun::g_on = false;
    const std::vector<float> off = draw(game, 0, 0, 0, 1, 3, b[5]);
    scenefocusrun::g_on = true;
    scenefocusrun::g_toyAt = GetTickCount64() - 1000;
    const std::vector<float> without = draw(game, 0, 0, 0, 1, 3, b[6]);
    const bool all = b[0] && b[1] && b[2] && b[3] && b[4] && b[5] && b[6];
    Check("s2", all && games(big) && games(foreign) && games(off) && games(without),
          F("the shader back after every draw %d; the game's own with 7 corners %d, for another shader %d, with the word off %d, a second after the toy %d", all, games(big), games(foreign), games(off),
            games(without)));
}

// The parts of the game's post-processing that are read: its settings behind +4h; the view's depth of field behind +44h and another blur behind +50h of what it's called with.
void Amounts() {
    static_assert(sizeof(void*) == 4, "the game's own structures: 32 bit");
    alignas(4) uint8_t self[8] = {}, arg[0x60] = {}, settings[0x100] = {}, own[0x30] = {}, other[0x68] = {};
    const auto put = [](uint8_t* to, size_t by, auto value) { std::memcpy(to + by, &value, sizeof(value)); };
    const auto get = [](const uint8_t* from, size_t by) {
        float f;
        std::memcpy(&f, from + by, sizeof(f));
        return f;
    };
    put(self, 0x4, &settings[0]), put(arg, 0x44, &own[0]);
    put(settings, 0xDC, -1.0f);
    // As the game adds the two (0x0068F61C to 0x0068F6BB): in doubles, held to 0..1.
    const auto sum = [&](bool with) { return static_cast<float>(std::clamp(static_cast<double>(get(own, 0x18)) + (with ? get(other, 0x60) : 0.0), 0.0, 1.0)); };
    struct Row {
        float own, other;  // (other < 0: none)
        bool less;
    };
    constexpr Row kRows[] = {{50.0f, -1, true}, {10.0f, -1, true}, {1.0f, -1, true}, {0.9989f, -1, false}, {0.5f, -1, false}, {0.0f, -1, false}, {0.6f, 0.6f, true}, {0.2f, 3.0f, true}, {0.2f, 0.3f, false}};
    int wrong = 0;
    float most = 0.0f;
    for (const Row& r : kRows) {
        const bool with = r.other >= 0.0f;
        put(arg, 0x50, with ? &other[0] : nullptr);
        put(own, 0x18, r.own), put(other, 0x60, with ? r.other : 0.0f);
        const float before = sum(with);
        scenefocusrun::NoteToy();
        {
            const scenefocusrun::Amount scope(self, arg);
            const float in = sum(with);
            wrong += !(in < 1.0f) || (r.less ? std::fabs(in - scenefocus::kMost) > 1e-5f : in != before);
            most = std::max(most, in);
        }
        wrong += std::memcmp(own + 0x18, &r.own, 4) != 0 || (with && get(other, 0x60) != r.other);
    }
    int moved = 0;
    const auto left = [&](bool toy) {
        put(arg, 0x50, nullptr), put(own, 0x18, 50.0f);
        if (toy)
            scenefocusrun::NoteToy();
        const scenefocusrun::Amount scope(self, arg);
        moved += get(own, 0x18) != 50.0f;
    };
    scenefocusrun::g_on = false;
    left(true);
    scenefocusrun::g_on = true;
    scenefocusrun::g_toyAt = GetTickCount64() - 1000;
    left(false);
    put(settings, 0xDC, 1.0f);
    left(true);
    Check("a1", !wrong && !moved && most < 1.0f, F("of 9 pairs of amounts wrong %d, the most the game is told %.4f; changed with the word off, no toy or one forced %d", wrong, most, moved));
}

void Wiring() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path);
    self.resize(self.find_last_of("\\/") + 1);
    const auto read = [&](const char* name) {
        std::ifstream f(self + "..\\src\\" + name, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    };
    const std::string skin = read("skin.cpp"), effects = read("effects.cpp"), made = read("shaders.cpp"), post = read("scopeview.cpp");
    if (skin.empty() || effects.empty() || made.empty() || post.empty()) {
        Skip("w1", "no src here");
        return;
    }
    int scopes = 0;
    for (size_t at = 0; (at = effects.find("    scenefocusrun::Focus focus(c, count);", at)) != std::string::npos; ++at)
        ++scopes;
    const bool indexed = skin.find("    scenefocusrun::Focus focus(ctx, count);") != std::string::npos;
    const bool word = skin.find("    scenefocusrun::ReadWord(text);") != std::string::npos && skin.find("        scenefocusrun::ReadWord(nullptr);") != std::string::npos;
    const bool toy = skin.find("        scenefocusrun::NoteToy();") != std::string::npos, as = made.find("void NoteAs(ID3D11PixelShader* ps, uint64_t checksum)") != std::string::npos;
    const size_t amount = post.find("    const scenefocusrun::Amount amount(self, arg);");
    const bool under = amount != std::string::npos && post.find("    g_post(self, nullptr, arg);", amount) - amount < 200;
    Check("w1", scopes == 2 && indexed && word && toy && as && under,
          F("round both plain draws %d, the indexed one %d, both readers %d, the toy told %d, known as the game's %d, the amount round the game's own call %d", scopes, indexed, word, toy, as, under));
}

}  // namespace

int main() {
    Word();
    Drawing();
    Amounts();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
