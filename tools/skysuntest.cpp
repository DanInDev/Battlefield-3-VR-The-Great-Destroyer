// The sun the sky draws itself (weapon.txt "skysun"): src/skysun.h and src/skysunrun.cpp themselves (taken in whole), the sky shader's own sum (78425db3e8d75475, as its code reads) beside them
// and in a shader drawn on a software graphics card (WARP).
//   a  every level's sun (their sizes and light from the game's files): 10 degrees beside it never more than the word's, its middle as bright as before, darker the further off, never brighter
//      than the game's anywhere; one that adds less left as it is, to the bit; in Thunder Run's desert there's none
//   b  the numbers behind it: the shader's sum the same as the header's; what's added at 10 degrees only grows with the size
//   c  drawn: the picture of the sky's draw is the smaller sun's, the game's constants bound again after it and not a bit of them changed; left alone, bit for bit: another shader, another count, the word
//      off, a scope's picture, a sky without a sun, constants not seen (said once) or written over since; what can be a sky's and what can't
//   d  the word with a file and without one, in small and glued on; the line said once a sun; the sources: the word, the upload, the draws, the DLL's list
// Usage: skysuntest (d3 from the project's folder). The exit code is the number of failed checks.
#include <windows.h>

ULONGLONG g_ticks = 100000;
#define GetTickCount64() g_ticks
#include "../src/skysunrun.cpp"
#undef GetTickCount64

#include <d3dcompiler.h>

#include <algorithm>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <vector>

namespace scopeview {
std::atomic<bool> g_drawing{false};
}
bool g_isSky = true;
namespace shaders {
bool IsSky(ID3D11PixelShader*) { return g_isSky; }
}  // namespace shaders
std::vector<std::string> g_log;
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}

namespace {
using namespace skysun;

int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    ++g_counted, g_failed += !pass;
    char detail[1400];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    std::printf("%s %-3s %s: %s\n", pass ? "PASS" : "FAIL", id, what, detail);
}

// The shader's lines, one by one: r0.w the cosine, cb1[0].w the size.
double Shader(double size, double cosine) {
    const double x = -size + 1.0, z0 = -x * x + 1.0, z = z0 * z0, w = x * x + 1.0;
    double r = cosine * x + cosine * x;
    r = std::pow(-r + w, 1.5) * 12.566371;
    return std::min(z / r, 1.0);
}
double Cos(double degrees) { return std::cos(degrees / 57.29577951); }

struct Level {
    const char* name;
    float size, white;  // (white: the sun's colour's strongest times its scale)
    bool wide;          // more than 0.2 at 10 degrees
};
const Level kLevels[] = {{"Thunder Run, before the city", 0.005f, 800, true}, {"... its streets", 0.018f, 100, true}, {"... its square", 0.018f, 59.2f, true},
                         {"Operation Swordbreaker", 0.016f, 278.85f, true},   {"Fear No Evil's end", 0.002f, 4900, true},
                         {"Going Hunting, high", 0.025f, 7, true},            {"... its way home", 0.025f, 2.822f, false},
                         {"Rock and a Hard Place", 0.014f, 6.88f, false},     {"Comrades", 0.007f, 10, false},
                         {"Kaffarov, the jump", 0.012f, 7, false},            {"... its morning", 0.004f, 4, false}};

// The constants of a sky: Thunder Run's highway's, but for its sun.
std::vector<float> Sky(float size, float white) {
    std::vector<float> c(kBytes / 4, 0.0f);
    c[0] = white, c[1] = white * 0.884f, c[2] = white * 0.745f, c[3] = size;
    c[4] = -0.0111f, c[5] = 0.3420f, c[6] = -0.9396f, c[7] = 2.0f;
    c[8] = 0.757f, c[12] = 0, c[13] = 1, c[14] = 1, c[15] = 0.469f, c[16] = 1;
    c[20] = 3.145f, c[21] = c[22] = 1.067f, c[24] = 1, c[25] = 2, c[26] = 3, c[27] = 2, c[36] = 100000, c[37] = 50000, c[38] = 0.733f, c[39] = 0.693f;
    c[92] = 50, c[93] = 2, c[94] = -300, c[96] = c[97] = 1.0f / 2400, c[98] = 1;
    return c;
}
unsigned Bytes(const std::vector<float>& c) { return static_cast<unsigned>(c.size() * 4); }

void Levels() {
    bool right = true;
    std::string per;
    for (const Level& l : kLevels) {
        std::vector<float> c = Sky(l.size, l.white);
        const std::vector<float> was = c;
        Seen seen;
        const bool changed = Change(c.data(), kBeside, seen);
        const double before = l.white * Shader(l.size, Cos(10)), after = l.white * Shader(c[3], Cos(10));
        bool ok = changed == l.wide && (changed ? after <= kBeside * 1.002 && after > kBeside * 0.97 : c == was);
        ok &= Shader(c[3], 1.0) == 1.0 && Shader(c[3], Cos(0.2)) * l.white >= std::min(l.white, 7.0f) * 0.99;  // (the disc's middle)
        double last = 1e9;
        for (double a = 0; a <= 60; a += 0.25) {
            const double now = l.white * Shader(c[3], Cos(a));
            ok &= now <= last && now <= l.white * Shader(l.size, Cos(a)) * 1.0001;
            last = now;
        }
        right &= ok;
        char one[160];
        std::snprintf(one, sizeof(one), "%s%s%s %.2f to %.2f (at 5 degrees %.1f to %.1f)", per.empty() ? "" : "; ", ok ? "" : "WRONG ", l.name, before, after, l.white * Shader(l.size, Cos(5)),
                      l.white * Shader(c[3], Cos(5)));
        per += one;
    }
    Report("a1", "every level's sun: at 10 degrees no more than the word's, its middle as bright, falling, nowhere brighter than the game's; a narrow one left", right, "%s", per.c_str());
    std::vector<float> desert = Sky(0.0f, 900);
    const std::vector<float> was = desert;
    Seen seen;
    Report("a2", "Thunder Run's desert, whose sky has no sun: left", !Change(desert.data(), kBeside, seen) && desert == was, "size %.3f", desert[3]);
    float least = 1e9f;
    for (float word : {0.05f, 0.1f, 0.35f, 0.7f}) {
        std::vector<float> c = Sky(0.005f, 800);
        Change(c.data(), word, seen);
        const float got = static_cast<float>(800 * Shader(c[3], Cos(10)));
        least = std::min(least, 1.0f - std::fabs(got / word - 1.0f));
    }
    Report("a3", "other words: what's added at 10 degrees is the word", least > 0.97f, "%.3f at the least", least);
}
void Sums() {
    double worst = 0;
    bool grows = true;
    for (float size = 2e-4f; size < 0.2f; size *= 1.07f) {
        for (double a : {0.5, 2.0, 5.0, 10.0, 20.0, 90.0})
            worst = std::max(worst, std::fabs(Share(size, static_cast<float>(Cos(a))) / Shader(size, Cos(a)) - 1.0));
        grows &= Shader(size * 1.07, Cos(10)) >= Shader(size, Cos(10));
    }
    Report("b1", "the header's sum is the shader's, and at 10 degrees grows with the size", worst < 0.02 && grows, "%.4f off at the most, %s", worst, grows ? "grows" : "DOESN'T");
}
// ---- c ----
ID3D11Device* g_card = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
ID3D11PixelShader* g_sky = nullptr;
ID3D11Buffer *g_game = nullptr, *g_other = nullptr;  // (12800 bytes, as the game's is)
constexpr int kWide = 240;                           // a quarter of a degree a pixel, from the sun on
constexpr UINT kGameBytes = 12800;

bool MakeAll() {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_card, nullptr, &g_ctx)))
        return false;
    const char* code = "cbuffer G : register(b0) { float4 sun; float4 dir; float4 rest[22]; float4 last; }\n"
                       "float4 vs(uint n : SV_VertexID) : SV_Position { uint i = n % 6; return float4(i == 1 || i == 2 || i == 4 ? 1 : -1, i == 2 || i == 4 || i == 5 ? -1 : 1, 0.5, 1); }\n"
                       "float4 ps(float4 p : SV_Position) : SV_Target { float a = (p.x - 0.5) * 0.25 / 57.29578, x = 1 - sun.w, z = 1 - x * x; z *= z;\n"
                       " float s = min(z / (pow(saturate(1 + x * x - 2 * x * cos(a)), 1.5) * 12.566371), 1); return float4(sun.xyz * s, dir.w * last.z); }\n";
    ID3DBlob *v = nullptr, *p = nullptr;
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &v, nullptr);
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &p, nullptr);
    if (!v || !p)
        return false;
    ID3D11VertexShader* vs = nullptr;
    g_card->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
    g_card->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &g_sky);
    g_ctx->VSSetShader(vs, nullptr, 0), g_ctx->PSSetShader(g_sky, nullptr, 0);
    const D3D11_BUFFER_DESC d{kGameBytes, D3D11_USAGE_DYNAMIC, D3D11_BIND_CONSTANT_BUFFER, D3D11_CPU_ACCESS_WRITE, 0, 0};
    g_card->CreateBuffer(&d, nullptr, &g_game), g_card->CreateBuffer(&d, nullptr, &g_other);
    D3D11_RASTERIZER_DESC r = CD3D11_RASTERIZER_DESC(CD3D11_DEFAULT());
    r.CullMode = D3D11_CULL_NONE;
    ID3D11RasterizerState* rs = nullptr;
    g_card->CreateRasterizerState(&r, &rs);
    g_ctx->RSSetState(rs);
    g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    return g_game && g_other && g_sky;
}
// The game's writing of a buffer, the mod's look at it on the way (skin.cpp HandleUpload).
void Write(ID3D11Buffer* b, const std::vector<float>& c, bool seen = true) {
    D3D11_MAPPED_SUBRESOURCE m{};
    g_ctx->Map(b, 0, D3D11_MAP_WRITE_DISCARD, 0, &m);
    std::vector<uint8_t> all(kGameBytes, 0xCD);
    std::memcpy(all.data(), c.data(), Bytes(c));
    if (seen)
        NoteUpload(b, all.data(), kGameBytes);
    std::memcpy(m.pData, all.data(), kGameBytes);
    g_ctx->Unmap(b, 0);
}
bool g_back = true;  // every draw had the game's constants bound again after it
std::vector<float> Draw(bool guarded, unsigned count = 6, ID3D11Buffer* from = nullptr) {
    from = from ? from : g_game;
    D3D11_TEXTURE2D_DESC d{kWide, 1, 1, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0};
    ID3D11Texture2D *target = nullptr, *read = nullptr;
    ID3D11RenderTargetView* view = nullptr;
    g_card->CreateTexture2D(&d, nullptr, &target);
    g_card->CreateRenderTargetView(target, nullptr, &view);
    d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    g_card->CreateTexture2D(&d, nullptr, &read);
    const D3D11_VIEWPORT port{0, 0, kWide, 1, 0, 1};
    g_ctx->OMSetRenderTargets(1, &view, nullptr);
    g_ctx->RSSetViewports(1, &port);
    g_ctx->PSSetConstantBuffers(0, 1, &from);
    if (guarded) {
        const Guard guard(g_ctx, count);
        g_ctx->Draw(count, 0);
    } else {
        g_ctx->Draw(count, 0);
    }
    ID3D11Buffer* after = nullptr;
    g_ctx->PSGetConstantBuffers(0, 1, &after);
    g_back &= after == from;
    if (after)
        after->Release();
    g_ctx->CopyResource(read, target);
    D3D11_MAPPED_SUBRESOURCE m{};
    g_ctx->Map(read, 0, D3D11_MAP_READ, 0, &m);
    std::vector<float> out(kWide * 4);
    std::memcpy(out.data(), m.pData, out.size() * 4);
    g_ctx->Unmap(read, 0);
    ID3D11RenderTargetView* none = nullptr;
    g_ctx->OMSetRenderTargets(1, &none, nullptr);
    view->Release(), target->Release(), read->Release();
    return out;
}
void Drawn() {
    if (!MakeAll()) {
        std::printf("SKIP c1 to c3: no software graphics card\n");
        return;
    }
    char on[] = "skysun 0.2";
    ReadWord(on);
    Write(g_game, Sky(0.016f, 279));
    const std::vector<float> was = Draw(false), now = Draw(true), again = Draw(false);
    double worst = 0;
    Seen seen;
    std::vector<float> c = Sky(0.016f, 279);
    Change(c.data(), kBeside, seen);
    for (int x = 8; x < kWide; ++x)  // (the card's own cosine is coarse within two degrees)
        worst = std::max(worst, std::fabs(now[x * 4] / (279 * Shader(c[3], Cos(x * 0.25))) - 1.0));
    const float before = was[40 * 4], after = now[40 * 4];
    Report("c1", "the sky drawn: 10 degrees beside the sun the word's light, the middle as bright, the rest of the constants as they were, the game's own bound again and not changed",
           worst < 0.05 && before > 4.0f && std::fabs(after - 0.2f) < 0.01f && now[0] == was[0] && now[3] == was[3] && now[(kWide - 1) * 4 + 3] == was[(kWide - 1) * 4 + 3] && again == was && g_back,
           "%.2f and %.2f at 10 degrees, %.0f and %.0f in the middle, %.3f off the shader's sum at the most", before, after, was[0], now[0], worst);
    const auto same = [&](bool ok, std::string& said, const char* what) {
        if (!ok)
            said += std::string(" ") + what;
        return ok;
    };
    std::string wrong;
    bool all = true;
    g_isSky = false;
    all &= same(Draw(true) == was, wrong, "another shader");
    g_isSky = true;
    all &= same(Draw(true, 24) == was, wrong, "another count");
    scopeview::g_drawing = true;
    all &= same(Draw(true) == was, wrong, "the scope's");
    scopeview::g_drawing = false;
    char off[] = "skysun 1";
    ReadWord(off);
    all &= same(Draw(true) == was, wrong, "the word off");
    ReadWord(nullptr);
    Write(g_game, Sky(0.0f, 900));
    all &= same(Draw(true) == Draw(false), wrong, "no sun in it");
    Write(g_game, Sky(0.007f, 10));
    all &= same(Draw(true) == Draw(false), wrong, "a narrow one");
    g_log.clear();
    Write(g_other, Sky(0.016f, 279), false);
    all &= same(Draw(true, 6, g_other) == was && Draw(true, 6, g_other) == was, wrong, "not seen");
    const size_t said = g_log.size();
    Write(g_game, Sky(0.016f, 279));
    Write(g_game, std::vector<float>(100, 7.0f));
    Write(g_game, Sky(0.016f, 279), false);
    all &= same(Draw(true) == was, wrong, "written over");
    Write(g_game, Sky(0.016f, 279));
    all &= same(Draw(true) == now, wrong, "(and changed again when it's seen)");
    Report("c2", "left alone, bit for bit: another shader or count, a scope's picture, the word off, a sky without a sun or with a narrow one, constants not seen (said once) or written over since",
           all && said == 1 && g_back, "%s; %zu lines", wrong.empty() ? "all" : wrong.c_str(), said);
    std::vector<float> matrix(100, 0.0f), light = Sky(0.016f, 279), brief = Sky(0.016f, 279);
    matrix[0] = matrix[5] = matrix[10] = matrix[15] = 1;
    light[4] = 3;
    std::vector<float> odd = Sky(0.016f, 279);
    odd[3] = std::nanf("");
    Report("c3", "what can be a sky's: its size, a direction, a bright sky; a matrix, a place, no number, one too short: not", CanBe(brief.data(), kBytes) && CanBe(Sky(0, 900).data(), kGameBytes) &&
               !CanBe(matrix.data(), kBytes) && !CanBe(light.data(), kBytes) && !CanBe(odd.data(), kBytes) && !CanBe(brief.data(), kBytes - 4) && !CanBe(nullptr, kBytes), "%s", "asked of seven");
}
std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void WordsRead() {
    const auto word = [] { return g_word.load(); };
    char some[] = "tips 0\r\nskysun 0.35\r\nwhiteglare 0.1", alone[] = "skysun\n", glued[] = "skysuns 0.5\nmyskysun 0.5\n", over[] = "skysun 5\n";
    ReadWord(some);
    const bool read = std::fabs(word() - 0.35f) < 1e-6f && !std::strstr(some, "skysun") && std::strstr(some, "whiteglare 0.1") && std::strstr(some, "tips 0");
    ReadWord(alone);
    const bool one = word() == 1.0f;
    ReadWord(glued);
    const bool without = word() == kBeside;
    ReadWord(over);
    const bool most = word() == 1.0f;
    ReadWord(nullptr);
    Report("d1", "the word read and taken out, alone, glued on, over one, without a line and without a file", read && one && without && most && word() == kBeside, "%d %d %d %d", read, one, without, most);
    if (g_card) {
        const auto send = [](float size, float white) {
            Write(g_game, Sky(size, white));
            Draw(true);
            g_ticks += 14;
        };
        char off[] = "skysun 1";
        ReadWord(off), ReadWord(nullptr);
        g_log.clear();
        for (int i = 0; i < 100; ++i)
            send(0.005f, 800);
        const size_t once = g_log.size();
        const std::string line = once ? g_log[0] : "";
        g_ticks += 6000;
        for (int i = 0; i < 100; ++i)
            send(0.018f, 100);
        Report("d2", "said once a sun", once == 1 && g_log.size() == 2, "%zu and %zu lines; %s", once, g_log.size(), line.c_str());
    }
    const std::string skin = Source("src/skin.cpp"), effects = Source("src/effects.cpp"), lists = Source("CMakeLists.txt");
    if (skin.empty()) {
        std::printf("SKIP d3: not in the project's folder\n");
        return;
    }
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    const size_t at = skin.find("void HandleUpload(const PendingMap& p) {"), fresh = skin.find("if (p.fresh) {", at), note = skin.find("skysun::NoteUpload(p.resource, data, p.size);", at), end = skin.find("void Unmap(int which,", at);
    const bool upload = at != std::string::npos && fresh < note && note < end;
    int draws = 0;
    for (size_t k = effects.find("    const skysun::Guard sun(c, count);"); k != std::string::npos; k = effects.find("    const skysun::Guard sun(c, count);", k + 1))
        ++draws;
    const bool words = has(skin, "\n        skysun::ReadWord(nullptr);") && has(skin, "\n    skysun::ReadWord(text);");
    Report("d3", "the sources: the word's two places, the whole uploads, both contexts' draws, the DLL's list", upload && words && draws == 2 && has(lists, "\n    src/skysunrun.cpp\n"), "%d %d %d", upload, words, draws);
}

}  // namespace

int main() {
    Levels();
    Sums();
    Drawn();
    WordsRead();
    for (const std::string& l : g_log)
        std::printf("  log: %s\n", l.c_str());
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
