// What glares in the player's eyes, in numbers: src/glowlogrun.cpp itself (taken in whole) on a software graphics card (WARP), the game's draws played here.
//   a  the sums over the cells: how much is covered, white, where, how bright
//   b  a quad of a known light, place and size, drawn as the game's are (1, 1-srcA): told as it is in each eye, by the eye's own exposure; half hidden by the depth: half
//   c  added light (1, 1) and light by its own alpha (srcA, 1-srcA): told by their own blend
//   d  the game's picture, its depth and every state as if nothing had been asked
//   e  not taken: no blend, a picture in bytes, one with no depth beside it (the bloom), the HUD's time, a scope's picture, the world's own lighting; a small one has no line of its own
//   f  one picture at once and one every 2 s while the word is on; off: no draw taken, nothing kept; the word's line taken out of the text
//   g  the sources: the word, the frame, the draws' hooks, the DLL's list (from the project's folder)
// Usage: glowlogtest. The exit code is the number of failed checks.
#include <windows.h>

ULONGLONG g_ticks = 1000;
#define GetTickCount64() g_ticks
#include "../src/glowlogrun.cpp"
#undef GetTickCount64

#include <d3dcompiler.h>

#include <cstdarg>
#include <fstream>
#include <string>

namespace scopeview {
std::atomic<bool> g_drawing{false};
}
int g_pictures = 0;
namespace overlay {
int EyePicturesSoFar() { return g_pictures; }
}  // namespace overlay
float g_exposure[2] = {2.0f, 4.0f};
namespace postpin {
bool EyeExposure(int eye, float& scale) {
    scale = g_exposure[eye];
    return scale > 0.0f;
}
}  // namespace postpin
namespace shaders {
uint64_t ChecksumOf(ID3D11PixelShader*) { return 0x14b9e2a6ee6e989bull; }
uint64_t ChecksumOfVs(ID3D11VertexShader*) { return 0x226ull; }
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

constexpr UINT kSize = 640;
ID3D11Device* g_device = nullptr;
ID3D11DeviceContext* g_ctx = nullptr;
struct Made {
    ID3D11Texture2D* texture = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    ID3D11ShaderResourceView* read = nullptr;
    ID3D11DepthStencilView* depth = nullptr;
};
Made Picture(DXGI_FORMAT format, UINT size = kSize) {
    Made m;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = size, d.MipLevels = d.ArraySize = 1, d.Format = format, d.SampleDesc.Count = 1;
    const bool depth = format == DXGI_FORMAT_D24_UNORM_S8_UINT;
    d.BindFlags = depth ? D3D11_BIND_DEPTH_STENCIL : D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
    g_device->CreateTexture2D(&d, nullptr, &m.texture);
    if (depth) {
        g_device->CreateDepthStencilView(m.texture, nullptr, &m.depth);
    } else {
        g_device->CreateRenderTargetView(m.texture, nullptr, &m.target);
        g_device->CreateShaderResourceView(m.texture, nullptr, &m.read);
    }
    return m;
}
std::vector<uint8_t> Bytes(const Made& m) {
    D3D11_TEXTURE2D_DESC d{};
    m.texture->GetDesc(&d);
    d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    ID3D11Texture2D* t = nullptr;
    g_device->CreateTexture2D(&d, nullptr, &t);
    g_ctx->CopyResource(t, m.texture);
    D3D11_MAPPED_SUBRESOURCE p{};
    g_ctx->Map(t, 0, D3D11_MAP_READ, 0, &p);
    const UINT each = d.Format == DXGI_FORMAT_R16G16B16A16_FLOAT ? 8 : 4;
    std::vector<uint8_t> out;
    for (UINT y = 0; y < d.Height; ++y)
        out.insert(out.end(), static_cast<uint8_t*>(p.pData) + y * p.RowPitch, static_cast<uint8_t*>(p.pData) + y * p.RowPitch + d.Width * each);
    g_ctx->Unmap(t, 0);
    t->Release();
    return out;
}

ID3D11Buffer* g_numbers = nullptr;
ID3D11BlendState *g_over = nullptr, *g_add = nullptr, *g_alpha = nullptr, *g_none = nullptr;
ID3D11DepthStencilState* g_test = nullptr;
Made g_eye, g_depth, g_bytes;
bool MakeAll() {
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &g_device, nullptr, &g_ctx)))
        return false;
    const char* code = "cbuffer n : register(b0) { float4 box; float4 colour; float4 depth; }\n"
                       "float4 vs(uint i : SV_VertexID) : SV_Position { float2 c = float2(i == 1 || i == 2 || i == 4 ? 1 : 0, i == 2 || i == 4 || i == 5 ? 1 : 0);\n"
                       " if (i == 3) c = float2(0, 0); return float4(lerp(box.x, box.z, c.x), lerp(box.y, box.w, c.y), depth.x, 1); }\n"
                       "float4 ps() : SV_Target { return colour; }\n";
    ID3DBlob *v = nullptr, *p = nullptr;
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "vs", "vs_5_0", 0, 0, &v, nullptr);
    D3DCompile(code, std::strlen(code), nullptr, nullptr, nullptr, "ps", "ps_5_0", 0, 0, &p, nullptr);
    if (!v || !p)
        return false;
    ID3D11VertexShader* vs = nullptr;
    ID3D11PixelShader* ps = nullptr;
    g_device->CreateVertexShader(v->GetBufferPointer(), v->GetBufferSize(), nullptr, &vs);
    g_device->CreatePixelShader(p->GetBufferPointer(), p->GetBufferSize(), nullptr, &ps);
    g_ctx->VSSetShader(vs, nullptr, 0), g_ctx->PSSetShader(ps, nullptr, 0);
    D3D11_BUFFER_DESC b{};
    b.ByteWidth = 48, b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
    g_device->CreateBuffer(&b, nullptr, &g_numbers);
    g_ctx->VSSetConstantBuffers(0, 1, &g_numbers), g_ctx->PSSetConstantBuffers(0, 1, &g_numbers);
    D3D11_RASTERIZER_DESC r = CD3D11_RASTERIZER_DESC(CD3D11_DEFAULT());
    r.CullMode = D3D11_CULL_NONE;
    ID3D11RasterizerState* rs = nullptr;
    g_device->CreateRasterizerState(&r, &rs);
    g_ctx->RSSetState(rs);
    const auto blend = [&](bool on, D3D11_BLEND src, D3D11_BLEND dst) {
        D3D11_BLEND_DESC d{};
        d.RenderTarget[0] = {on, src, dst, D3D11_BLEND_OP_ADD, D3D11_BLEND_ZERO, D3D11_BLEND_ONE, D3D11_BLEND_OP_ADD, D3D11_COLOR_WRITE_ENABLE_ALL};
        ID3D11BlendState* s = nullptr;
        g_device->CreateBlendState(&d, &s);
        return s;
    };
    g_over = blend(true, D3D11_BLEND_ONE, D3D11_BLEND_INV_SRC_ALPHA), g_add = blend(true, D3D11_BLEND_ONE, D3D11_BLEND_ONE);
    g_alpha = blend(true, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA), g_none = blend(false, D3D11_BLEND_ONE, D3D11_BLEND_ZERO);
    D3D11_DEPTH_STENCIL_DESC z = CD3D11_DEPTH_STENCIL_DESC(CD3D11_DEFAULT());
    z.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;  // (writes its depth, as some of the glass does; and marks the stencil)
    z.StencilEnable = TRUE;
    z.FrontFace = z.BackFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_INCR, D3D11_COMPARISON_ALWAYS};
    g_device->CreateDepthStencilState(&z, &g_test);
    g_eye = Picture(DXGI_FORMAT_R16G16B16A16_FLOAT), g_depth = Picture(DXGI_FORMAT_D24_UNORM_S8_UINT), g_bytes = Picture(DXGI_FORMAT_R8G8B8A8_UNORM);
    const D3D11_VIEWPORT view{0, 0, kSize, kSize, 0, 1};
    g_ctx->RSSetViewports(1, &view);
    g_ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
    return true;
}

struct Quad {
    float box[4];     // left, bottom, right, top, in the picture's own -1 to 1
    float colour[4];
    float depth = 0.5f;
};
// A draw of the game's as effects.cpp's hook hands it on.
void Draw(const Quad& q, ID3D11BlendState* blend, ID3D11RenderTargetView* target = nullptr, bool depth = true, float let = 1.0f) {
    const float n[12] = {q.box[0], q.box[1], q.box[2], q.box[3], q.colour[0], q.colour[1], q.colour[2], q.colour[3], q.depth};
    g_ctx->UpdateSubresource(g_numbers, 0, nullptr, n, 0, 0);
    ID3D11RenderTargetView* const to = target ? target : g_eye.target;
    g_ctx->OMSetRenderTargets(1, &to, depth ? g_depth.depth : nullptr);
    const FLOAT factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    g_ctx->OMSetBlendState(blend, factor, 0xffffffff);
    g_ctx->OMSetDepthStencilState(g_test, 7);
    if (glowlog::Taking())
        glowlog::Take(g_ctx, 'd', 6, 1, let, [&] { g_ctx->Draw(6, 0); });
    g_ctx->Draw(6, 0);
}
void Clear() {
    const FLOAT grey[4] = {0.1f, 0.1f, 0.1f, 0.0f};
    g_ctx->ClearRenderTargetView(g_eye.target, grey), g_ctx->ClearRenderTargetView(g_bytes.target, grey);
    g_ctx->ClearDepthStencilView(g_depth.depth, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
}
// Frames till a picture is told (its draws made by f), or so many.
template <typename F>
void Frames(int n, F&& f, int msEach = 14) {
    for (int i = 0; i < n; ++i) {
        glowlog::OnFrame();
        g_pictures = 0;
        for (int eye = 0; eye < 2; ++eye) {
            Clear();
            f(eye);
            g_pictures = eye + 1;
        }
        g_ctx->Flush();
        g_ticks += msEach;
        Sleep(1);
    }
}
void Word(const char* text) {
    char t[64];
    std::snprintf(t, sizeof(t), "%s", text);
    glowlog::ReadWord(t);
}
std::string Line(const char* with) {
    for (const std::string& l : g_log)
        if (l.find(with) != std::string::npos)
            return l;
    return "";
}
float After(const std::string& line, const char* what) {
    const size_t at = line.find(what);
    return at == std::string::npos ? -1.0f : static_cast<float>(std::atof(line.c_str() + at + std::strlen(what)));
}
void Fresh() {
    Word("glowlog 0");
    glowlog::OnFrame();
    g_log.clear();
    Word("glowlog 1");
}

void Sums() {
    float c[16 * 4] = {};
    c[(1 * 4 + 1) * 4 + 0] = c[(1 * 4 + 1) * 4 + 1] = c[(1 * 4 + 1) * 4 + 2] = 3.0f;
    c[(2 * 4 + 3) * 4 + 3] = 0.5f;
    c[0] = NAN;
    const glowlog::Seen s = glowlog::Sum(c, 4, 4, 0.5f);
    Report("a1", "four by four cells, one with a light of 3 at half exposure, one that takes half away, one no number",
           std::fabs(s.cover - 2 / 16.0f) < 1e-6f && std::fabs(s.white - 1 / 16.0f) < 1e-6f && std::fabs(s.peak - 1.5f) < 1e-4f && s.taken == 0.5f && s.left == 0.25f && s.right == 1.0f &&
               s.top == 0.25f && s.bottom == 0.75f && std::fabs(s.x - 0.375f) < 1e-5f && std::fabs(s.y - 0.375f) < 1e-5f,
           "cover %.3f white %.3f peak %.2f taken %.2f box %.2f %.2f %.2f %.2f middle %.3f %.3f", s.cover, s.white, s.peak, s.taken, s.left, s.top, s.right, s.bottom, s.x, s.y);
}

void Told() {
    // Half the picture wide, a quarter high, its light 0.25 (an exposure of 2 and of 4: 0.5 and 1.0), a quarter of what's behind taken; and one half hidden behind something.
    const Quad glow{{-0.5f, 0.0f, 0.5f, 0.5f}, {0.25f, 0.25f, 0.25f, 0.25f}};
    Fresh();
    Frames(12, [&](int) { Draw(glow, g_over, nullptr, true, 0.35f); });
    const std::string l = Line(" left  1:"), r = Line(" right  1:");
    const auto as = [](const std::string& s, const char* what, float v, float off) { return std::fabs(After(s, what) - v) <= off; };
    const bool left = as(l, "covers ", 12.5f, 0.2f) && as(l, "the picture, ", 25, 0.6f) && as(l, "across and ", 25, 0.6f) && as(l, "light's middle at ", 50, 0.6f) &&
                      as(l, "adds ", 0.5f, 0.01f) && as(l, "brightest, ", 0.0625f, 0.002f) && as(l, "takes up to ", 25, 1) && as(l, "lets ", 35, 0.5f);
    Report("b1", "a quad of known light, size and place, the left eye", left && l.find("PS 14b9e2a6ee6e989b") != std::string::npos && l.find("blend (1, 1-srcA)") != std::string::npos, "%s", l.c_str());
    Report("b2", "... the right by its own exposure, twice as bright: white all over it", as(r, "adds ", 1.0f, 0.01f) && as(r, "white in ", 12.5f, 0.2f), "%s", r.c_str());
    Fresh();
    Frames(12, [&](int) {
        Draw({{-1, -1, 0, 1}, {0, 0, 0, 0}, 0.2f}, g_none);
        Draw(glow, g_over);
    });
    const std::string h = Line(" left  1:");
    Report("b3", "... the half of it behind something nearer isn't told", as(h, "covers ", 6.25f, 0.2f) && as(h, "the picture, ", 50, 0.6f), "%s", h.c_str());
    Fresh();
    Frames(12, [&](int) {
        Draw({{-1, -1, 0, 0}, {0.3f, 0.3f, 0.3f, 0.9f}}, g_add);
        Draw({{0, 0, 1, 1}, {0.3f, 0.3f, 0.3f, 0.5f}}, g_alpha);
    });
    const std::string a = Line(" left  1:"), b = Line(" left  2:");
    Report("c1", "light added (1, 1), and light by its own alpha (srcA, 1-srcA)", as(a, "adds ", 0.6f, 0.01f) && as(a, "takes up to ", 0, 0.1f) && as(b, "adds ", 0.3f, 0.01f) && as(b, "takes up to ", 50, 1),
           "%s | %s", a.c_str(), b.c_str());
}

void Untouched() {
    const auto scene = [&](int) {
        Draw({{-0.8f, -0.8f, 0.8f, 0.8f}, {0.4f, 0.3f, 0.2f, 0.5f}, 0.6f}, g_over);
        Draw({{-1, -1, 0.3f, 0.3f}, {0.2f, 0.3f, 0.4f, 0.5f}, 0.4f}, g_add);
        Draw({{-0.3f, -1, 1, 1}, {0.2f, 0.3f, 0.4f, 0.5f}, 0.5f}, g_alpha);
    };
    Word("glowlog 0");
    Frames(2, scene);
    const std::vector<uint8_t> picture = Bytes(g_eye), depth = Bytes(g_depth);
    Fresh();
    glowlog::OnFrame();
    const bool taking = glowlog::Taking();
    g_pictures = 0;
    Clear();
    scene(0);
    ID3D11BlendState* blend = nullptr;
    FLOAT factor[4];
    UINT mask = 0, ref = 0;
    ID3D11DepthStencilState* z = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    ID3D11DepthStencilView* view = nullptr;
    g_ctx->OMGetBlendState(&blend, factor, &mask), g_ctx->OMGetDepthStencilState(&z, &ref), g_ctx->OMGetRenderTargets(1, &target, &view);
    const bool states = blend == g_alpha && factor[1] == 0.2f && mask == 0xffffffff && z == g_test && ref == 7 && target == g_eye.target && view == g_depth.depth;
    Report("d1", "a picture taken: the game's own picture, depth and stencil bit for bit as without, its states put back", taking && states && Bytes(g_eye) == picture && Bytes(g_depth) == depth,
           "taking %d states %d picture %d depth %d", taking, states, Bytes(g_eye) == picture, Bytes(g_depth) == depth);
}

void NotTaken() {
    const Quad all{{-1, -1, 1, 1}, {1, 1, 1, 0.5f}};
    ID3D11ShaderResourceView* none = nullptr;
    const auto draws = [&](const char* what, auto&& f) {
        Fresh();
        Frames(12, f);
        g_pictures = 0;
        return Line("no see-through draw").empty() ? std::string(what) + " " : std::string();
    };
    std::string wrong;
    wrong += draws("solid", [&](int) { Draw(all, g_none); });
    wrong += draws("bytes", [&](int) { Draw(all, g_over, g_bytes.target); });
    wrong += draws("bloom", [&](int) { Draw(all, g_over, nullptr, false); });
    wrong += draws("hud", [&](int) {
        g_pictures = 2;
        Draw(all, g_over);
    });
    scopeview::g_drawing = true;
    wrong += draws("scope", [&](int) { Draw(all, g_over); });
    scopeview::g_drawing = false;
    wrong += draws("lighting", [&](int) {
        g_ctx->PSSetShaderResources(2, 1, &g_bytes.read);
        Draw(all, g_over);
        g_ctx->PSSetShaderResources(2, 1, &none);
    });
    Report("e1", "not taken: no blend, a picture in bytes, no depth beside it, the HUD's time, a scope's picture, the world's own lighting", wrong.empty(), "taken: %s", wrong.empty() ? "none" : wrong.c_str());
    Fresh();
    for (int i = 0; i < 40 && Line("see-through draws, ").empty(); ++i)  // (a busy machine's card gives it late)
        Frames(12, [&](int) { Draw({{0, 0, 0.1f, 0.1f}, {0.05f, 0.05f, 0.05f, 0}}, g_over); });
    Report("e2", "a small faint one: counted, no line of its own", Line("covers").empty() && !Line("left: 1 see-through draws, 0 with a line, 1 small").empty(), "%s", g_log.empty() ? "" : g_log.back().c_str());
}

std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
int Times(const std::string& s, const char* what) {
    int n = 0;
    for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1))
        ++n;
    return n;
}
void Cadence() {
    const Quad all{{-1, -1, 1, 1}, {1, 1, 1, 0.5f}};
    Fresh();
    int taken = 0;
    Frames(500, [&](int eye) {
        taken += eye == 0 && glowlog::Taking();
        if (glowlog::Taking() || eye)
            Draw(all, g_over);
    }, 14);  // seven seconds
    Word("streamview 0");
    const int before = static_cast<int>(g_log.size());
    int off = 0;
    Frames(300, [&](int) { off += glowlog::Taking(); });
    char text[] = "streamview 0\r\nglowlog 1\r\ntips 0\r\n";
    glowlog::ReadWord(text);
    const bool out = !std::strstr(text, "glowlog") && std::strstr(text, "streamview 0") && std::strstr(text, "tips 0");
    Word("");
    glowlog::ReadWord(nullptr);
    Report("f1", "seven seconds with the word: a picture at once and one every 2 s; off: none taken, nothing kept; its line taken out", taken == 4 && off == 0 && out && before + 2 >= static_cast<int>(g_log.size()) &&
               !glowlog::g_sheets[0].texture && !glowlog::g_back[0],
           "%d pictures, then %d, line out %d", taken, off, out);
}
void Wiring() {
    const std::string skin = Source("src/skin.cpp"), effects = Source("src/effects.cpp"), lists = Source("CMakeLists.txt");
    if (skin.empty() || effects.empty() || lists.empty()) {
        std::printf("SKIP g1: not in the project's folder\n");
        return;
    }
    const bool words = Times(skin, "\n        glowlog::ReadWord(nullptr);") == 1 && Times(skin, "\n    glowlog::ReadWord(text);") == 1;
    const int asked = Times(effects, "if (glowlog::Taking()"), frame = Times(effects, "\n    glowlog::OnFrame();");
    Report("g1", "the word read with a file and without one; the frame; every kind of draw but the indirect ones; the DLL's list",
           words && asked == 7 && frame == 1 && lists.find("\n    src/glowlogrun.cpp\n") != std::string::npos, "words %d draws %d frame %d", words, asked, frame);
}

}  // namespace

int main() {
    Sums();
    if (!MakeAll()) {
        std::printf("SKIP b to f: no software graphics card (WARP) here\n");
    } else {
        Told();
        Untouched();
        NotTaken();
        Cadence();
    }
    Wiring();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
