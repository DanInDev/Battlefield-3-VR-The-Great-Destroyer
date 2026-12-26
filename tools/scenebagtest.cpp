// scenebagtest: dark under the bag at Fear No Evil's end (src/scenebag.h, src/scenebagdraw.cpp compiled in), without the game; the drawing on Windows' software device (WARP).
//   r  the rules: the bag's own draws, its time and way, his head turned away from it, other bags, the level left in the middle, the scene twice
//   d  the drawing: everything but the bag black in each eye, by its own depth, however the head is turned; the light from below as it goes up; no depth; the card's state after it
//   w  hooked in
//   scenebagtest [<the checkout's folder>]

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/scenebag.h"
#include "../src/scenebagdraw.h"

using namespace scenebag;

namespace {

int g_checks = 0, g_failed = 0;
void Report(const char* name, const char* what, bool ok, const char* format, ...) {
    char text[500];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += !ok;
    printf("%-4s %s  %s | %s\n", name, ok ? "PASS" : "FAIL", what, text);
}

constexpr float kEyes[3] = {295.83f, 300.91f, -1812.13f};  // his eyes by the game's log, 2026-12-23 09:21:47
// Where its lower and upper edge stand from there straight ahead, degrees (its mesh and its track, worked out by the second helper that found it).
struct Edge {
    double at;
    float lower, upper;
};
constexpr Edge kEdges[] = {{0.0, -67, 14}, {3.0, -67, 14}, {3.1, -66, 21}, {3.2, -58, 38}, {3.3, -41, 59}, {3.4, -2, 72}, {3.5, 38, 80}, {3.7, 66, 87}, {4.0, 73, 88}};
void At(double t, float* at) {
    const float s = RiseAt(t) / kUp;
    at[0] = kRest[0] + 0.098f * s, at[1] = kRest[1] + kUp * s, at[2] = kRest[2] + 0.118f * s;
}

// ---- A picture on the software device ----
constexpr UINT kEye = 256;
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
} c;
struct Picture {
    ID3D11Texture2D *texture = nullptr, *staging = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    bool Make(UINT w, UINT h) {
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(c.device->CreateTexture2D(&d, nullptr, &texture)) || FAILED(c.device->CreateRenderTargetView(texture, nullptr, &target)))
            return false;
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(c.device->CreateTexture2D(&d, nullptr, &staging));
    }
    std::vector<unsigned char> Get() {
        std::vector<unsigned char> p(2 * kEye * kEye * 4);
        c.ctx->CopyResource(staging, texture);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(c.ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < kEye; ++y)
                memcpy(&p[static_cast<size_t>(y) * 2 * kEye * 4], static_cast<const char*>(m.pData) + y * m.RowPitch, 2 * kEye * 4);
            c.ctx->Unmap(staging, 0);
        }
        return p;
    }
};
constexpr float kNearPlane = 0.06f, kFarPlane = 2000.0f, kK = kFarPlane / (kFarPlane - kNearPlane);
constexpr float kTan = 1.2f;  // half the picture, across and up
// The head turned by yaw, tipped by pitch, leant by roll (degrees): right, up, back.
struct Head {
    float r[9];
};
Head Turned(float yaw, float pitch, float roll) {
    const float a = yaw / kDegrees, b = pitch / kDegrees, g = roll / kDegrees;
    const float back[3] = {std::cos(b) * std::sin(a), -std::sin(b), std::cos(b) * std::cos(a)};
    const float side[3] = {std::cos(a), 0, -std::sin(a)};
    const float up[3] = {back[1] * side[2] - back[2] * side[1], back[2] * side[0] - back[0] * side[2], back[0] * side[1] - back[1] * side[0]};
    Head h;
    for (int i = 0; i < 3; ++i) {
        h.r[i] = side[i] * std::cos(g) + up[i] * std::sin(g);
        h.r[3 + i] = up[i] * std::cos(g) - side[i] * std::sin(g);
        h.r[6 + i] = back[i];
    }
    return h;
}
// How far what's drawn at a pixel is, along its line of sight: the bag (a plate 0.3 m ahead of the first look, between two edges of the level's degrees, 45 to its sides), the room 3 m off.
float Away(const float* look, float lower, float upper) {
    const float len = std::sqrt(look[0] * look[0] + look[1] * look[1] + look[2] * look[2]);
    const float over = std::asin(look[1] / len) * kDegrees, aside = std::atan2(look[0], -look[2]) * kDegrees;
    return over > lower && over < upper && std::fabs(aside) < 45.0f ? 0.3f : 3.0f;
}
void Look(const Head& h, UINT x, UINT y, const float* off, float* world, float* own) {
    own[0] = ((x + 0.5f) / kEye * 2 - 1 + 2 * off[0]) * kTan, own[1] = (1 - (y + 0.5f) / kEye * 2 + 2 * off[1]) * kTan, own[2] = -1;
    for (int i = 0; i < 3; ++i)
        world[i] = h.r[i] * own[0] + h.r[3 + i] * own[1] + h.r[6 + i] * own[2];
}
ID3D11Texture2D* Depth(const Head& h, const float* off, float lower, float upper, DXGI_FORMAT format = DXGI_FORMAT_R32_TYPELESS) {
    std::vector<float> d(kEye * kEye);
    for (UINT y = 0; y < kEye; ++y)
        for (UINT x = 0; x < kEye; ++x) {
            float world[3], own[3];
            Look(h, x, y, off, world, own);
            const float away = Away(world, lower, upper), len = std::sqrt(own[0] * own[0] + own[1] * own[1] + 1);
            d[static_cast<size_t>(y) * kEye + x] = kK - kNearPlane * kK / (away / len);
        }
    D3D11_TEXTURE2D_DESC t{};
    t.Width = t.Height = kEye, t.MipLevels = t.ArraySize = 1, t.Format = format, t.SampleDesc.Count = 1;
    t.BindFlags = D3D11_BIND_SHADER_RESOURCE | (format == DXGI_FORMAT_R32_TYPELESS ? D3D11_BIND_DEPTH_STENCIL : 0);
    const D3D11_SUBRESOURCE_DATA data{d.data(), kEye * 4, 0};
    ID3D11Texture2D* texture = nullptr;
    c.device->CreateTexture2D(&t, &data, &texture);
    return texture;
}

struct Told {
    int wrong = 0;       // pixels more than 4 % from the rule, away from the bag's edge
    int bright = 0;      // the room's pixels along the bag's edge that should be black and aren't
    int bag = 0, room = 0;  // pixels of each
    float worst = 0.0f;
    char where[160] = "";  // the worst one
    bool alpha = true;
};
// Both eyes' pictures of one moment through the drawing: every pixel against the rule's DarkOf.
Told Draw(Picture& w, const Head& h, float lower, float upper, float cut) {
    const float off[2][2] = {{0.03f, -0.02f}, {-0.03f, -0.02f}};
    const float grey[4] = {200 / 255.0f, 200 / 255.0f, 200 / 255.0f, 77 / 255.0f};
    c.ctx->ClearRenderTargetView(w.target, grey);
    c.ctx->OMSetRenderTargets(1, &w.target, nullptr);
    for (int e = 0; e < 2; ++e) {
        scenebagdraw::Eye eye;
        eye.window[0] = eye.window[1] = kTan, eye.off[0] = off[e][0], eye.off[1] = off[e][1];
        for (int i = 0; i < 3; ++i)
            eye.up[i] = h.r[3 * i + 1];
        eye.near_ = kNearPlane * kK, eye.k = kK, eye.cut = cut;
        ID3D11Texture2D* depth = Depth(h, off[e], lower, upper);
        scenebagdraw::Mask(c.ctx, e, eye, depth);
        c.ctx->Flush();
        if (depth)
            depth->Release();
        scenebagdraw::ForgetDepth();
    }
    scenebagdraw::Lay(c.ctx);
    const std::vector<unsigned char> p = w.Get();
    Told t;
    std::vector<unsigned char> bag(kEye * kEye);
    for (int e = 0; e < 2; ++e) {
        for (UINT y = 0; y < kEye; ++y)
            for (UINT x = 0; x < kEye; ++x) {
                float world[3], own[3];
                Look(h, x, y, off[e], world, own);
                bag[static_cast<size_t>(y) * kEye + x] = Away(world, lower, upper) < 1.0f;
            }
        for (UINT y = 0; y < kEye; ++y)
            for (UINT x = 0; x < kEye; ++x) {
                float world[3], own[3];
                Look(h, x, y, off[e], world, own);
                const float away = Away(world, lower, upper), len = std::sqrt(world[0] * world[0] + world[1] * world[1] + world[2] * world[2]);
                const unsigned char* q = &p[(static_cast<size_t>(y) * 2 * kEye + e * kEye + x) * 4];
                const float is = q[0] / 200.0f, want = 1.0f - DarkOf(away, std::asin(world[1] / len) * kDegrees, cut);
                t.alpha = t.alpha && q[3] == 77;
                (away < 1.0f ? t.bag : t.room)++;
                bool edge = false;  // within 6 pixels of the bag's edge
                for (int dy = -6; dy <= 6 && !edge; dy += 2)
                    for (int dx = -6; dx <= 6 && !edge; dx += 2) {
                        const int tx = std::clamp(static_cast<int>(x) + dx, 0, static_cast<int>(kEye) - 1), ty = std::clamp(static_cast<int>(y) + dy, 0, static_cast<int>(kEye) - 1);
                        edge = bag[static_cast<size_t>(ty) * kEye + tx] != (away < 1.0f);
                    }
                if (edge) {
                    t.bright += away > 1.0f && is > want + 0.03f;
                } else {
                    if (std::fabs(is - want) > t.worst)
                        std::snprintf(t.where, sizeof(t.where), "eye %d at %u %u, %.1f m off, %.1f degrees up: %.3f for %.3f", e, x, y, static_cast<double>(away), static_cast<double>(std::asin(world[1] / len) * kDegrees),
                                      static_cast<double>(is), static_cast<double>(want));
                    t.worst = (std::max)(t.worst, std::fabs(is - want));
                    t.wrong += std::fabs(is - want) > 0.04f;  // (half as fine as the picture, 256 steps)
                }
            }
    }
    return t;
}

}  // namespace

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";

    // r: the rules.
    Report("r1", "the bag's four draws by their numbers and buffers, nothing else",
           Is(420, 0, 1680, 3872) && Is(420, 420, 1680, 3872) && Is(144, 0, 576, 1440) && Is(144, 144, 576, 1440) && !Is(420, 0, 1680, 3904) && !Is(420, 420, 2520, 3872) && !Is(144, 0, 1680, 3872) &&
               !Is(420, 144, 1680, 3872) && !Is(423, 0, 1680, 3872),
           "420 from 0 and 420, 144 from 0 and 144");
    {
        State s;
        float at[3], cut = 0.0f, off = 0.0f;
        int dark = 0, open = 0;
        double gone = 0.0;
        for (int i = 0; i < 72 * 5; ++i) {
            const double t = i / 72.0;
            At(t, at);
            if (t < 4.0)
                Note(s, at, kEyes, 100.0 + t);
            const bool on = Dark(s, kEyes, 100.0 + t, cut);
            if (!on && !gone)
                gone = t;
            if (t < 3.0)
                on && DarkOf(1.0f, -90.0f, cut) >= 1.0f && DarkOf(1.0f, 90.0f, cut) >= 1.0f ? ++dark : ++open;
        }
        for (const Edge& e : kEdges)
            if (e.at > 3.15 && e.at < 3.6)
                off = (std::max)(off, std::fabs(CutAt(RiseAt(e.at)) - e.lower));
        Report("r2", "dark all round for its three still seconds; then as high as its lower edge, and gone before the bag is", dark == 216 && !open && off < 5.0f && gone > 3.5 && gone < 3.8,
               "%d of 216 pictures dark all round; the dark's edge within %.0f degrees of the bag's on its way up; gone at %.2f s", dark, static_cast<double>(off), gone);
    }
    {
        // His head turned away from the first half second on: the bag isn't drawn any more.
        State s;
        float at[3], cut = 0.0f, worst = 0.0f;
        double gone = 0.0;
        for (int i = 0; i < 72 * 5; ++i) {
            const double t = i / 72.0;
            At(t, at);
            if (t < 0.5)
                Note(s, at, kEyes, t);
            const bool on = Dark(s, kEyes, t, cut);
            if (!on && !gone)
                gone = t;
            if (on)
                worst = (std::max)(worst, std::fabs(cut - CutAt(RiseAt(t))));
        }
        Report("r3", "his head turned away from it: the dark goes on by the scene's own time", gone > 3.5 && gone < 3.8 && worst < 1.0f, "gone at %.2f s, its edge never more than %.1f degrees from where it belongs", gone,
               static_cast<double>(worst));
    }
    {
        // Another of these bags, by his head or not; the bag's place with him elsewhere; the mission loaded anew after a second; the scene a second time.
        State s;
        float cut = 0.0f, at[3];
        const float other[3] = {290.0f, 299.8f, -1810.0f}, by[3] = {290.1f, 300.1f, -1810.2f}, away[3] = {250.0f, 300.0f, -1700.0f};
        const bool none = !Note(s, other, by, 1.0) && !Note(s, other, kEyes, 1.1) && !Note(s, kRest, away, 1.2) && !Dark(s, kEyes, 1.3, cut);
        const bool first = Note(s, kRest, kEyes, 2.0) && Dark(s, kEyes, 2.1, cut);
        const bool left = !Dark(s, away, 3.0, cut) && !Dark(s, kEyes, 3.1, cut);
        const bool again = Note(s, kRest, kEyes, 9.0) && Dark(s, kEyes, 9.1, cut) && cut < -90.0f;
        At(3.45, at);
        Note(s, at, kEyes, 12.45);
        const bool way = Dark(s, kEyes, 12.45, cut) && cut > 0.0f && cut < 40.0f;
        const bool long_ = !Dark(s, kEyes, 9.0 + kLongest + 0.1, cut);
        Report("r4", "no other bag, not with him elsewhere; over at once when the level is left; the scene a second time as the first", none && first && left && again && way && long_, "%d %d %d %d %d %d", none, first, left, again,
               way, long_);
    }
    {
        // A pause of half a minute with the bag before his eyes: it's read as it's drawn, so the time that goes by without the scene's says nothing... but the most a scene lasts.
        State s;
        float cut = 0.0f;
        Note(s, kRest, kEyes, 1.0);
        bool held = true;
        for (double t = 1.0; t < 6.5; t += 1 / 72.0) {
            Note(s, kRest, kEyes, t);
            held = held && Dark(s, kEyes, t, cut) && cut < -90.0f;
        }
        Report("r5", "a halt of the game with the bag still drawn: dark till it's pulled off, not by the clock", held, "5.5 s at rest");
    }

    // d: the drawing.
    Picture w;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &c.device, nullptr, &c.ctx)) || !w.Make(2 * kEye, kEye)) {
        printf("d    SKIP  no software graphics card here\n");
    } else {
        scenebagdraw::Start();
        const char* why = nullptr;
        for (int i = 0; i < 1000 && !scenebagdraw::Ready(c.device, &why) && !why; ++i)
            Sleep(10);
        Report("d1", "its shaders and states made", !why && scenebagdraw::Ready(c.device), "%s", why ? why : "by code alone");
        const float still = CutAt(0.0f);
        const Told t = Draw(w, Turned(0, 0, 0), -67, 14, still);
        Report("d2", "the bag still, his look straight ahead: the bag as it was, all the rest black, nothing bright along its edge, the window's alpha as it was", !t.wrong && !t.bright && t.alpha && t.bag > 5000 && t.room > 5000,
               "%d pixels of bag, %d of room; %d off the rule (%.3f at the most), %d bright at the edge", t.bag, t.room, t.wrong, static_cast<double>(t.worst), t.bright);
        int wrong = 0, bright = 0;
        float worst = 0.0f;
        for (const float yaw : {-120.0f, -40.0f, 0.0f, 70.0f})
            for (const float pitch : {-75.0f, -20.0f, 45.0f})
                for (const float roll : {0.0f, 25.0f})
                    for (const Edge& e : kEdges) {
                        const Told one = Draw(w, Turned(yaw, pitch, roll), e.lower, e.upper, CutAt(RiseAt(e.at)));
                        if (one.wrong && getenv("BAG_ALL"))
                            printf("     yaw %.0f pitch %.0f roll %.0f at %.1f s: %d off: %s\n", static_cast<double>(yaw), static_cast<double>(pitch), static_cast<double>(roll), e.at, one.wrong, one.where);
                        wrong += one.wrong, bright += one.bright, worst = (std::max)(worst, one.worst);
                    }
        Report("d3", "24 ways to hold the head at nine moments: every pixel by the rule, the light coming in from below", !wrong && !bright, "%d of %d pixels off it (%.3f at the most), %d bright at the bag's edge", wrong,
               24 * 9 * 2 * static_cast<int>(kEye * kEye), static_cast<double>(worst), bright);
        {
            // No depth to be read: dark, the bag too; an eye with no mask: as it is, or black when all of it is to be.
            const float grey[4] = {200 / 255.0f, 200 / 255.0f, 200 / 255.0f, 77 / 255.0f};
            scenebagdraw::Eye e;
            e.window[0] = e.window[1] = kTan, e.cut = still;
            const auto mean = [&](int eye) {
                const std::vector<unsigned char> p = w.Get();
                double sum = 0;
                for (UINT y = 0; y < kEye; ++y)
                    for (UINT x = 0; x < kEye; ++x)
                        sum += p[(static_cast<size_t>(y) * 2 * kEye + eye * kEye + x) * 4];
                return sum / (kEye * kEye);
            };
            c.ctx->ClearRenderTargetView(w.target, grey);
            c.ctx->OMSetRenderTargets(1, &w.target, nullptr);
            ID3D11Texture2D* const odd = Depth(Turned(0, 0, 0), e.off, -67, 14, DXGI_FORMAT_R32_FLOAT);
            const bool made = scenebagdraw::Mask(c.ctx, 0, e, nullptr), laid = scenebagdraw::Lay(c.ctx);
            const double a = mean(0), b = mean(1);
            const bool whole = scenebagdraw::Mask(c.ctx, 1, e, odd) && scenebagdraw::Lay(c.ctx, true);
            const double d = mean(0), f = mean(1);
            c.ctx->ClearRenderTargetView(w.target, grey);
            const bool nothing = !scenebagdraw::Lay(c.ctx) && mean(0) == 200.0;
            Report("d4", "no depth that can be read: dark whole; an eye without a mask: as it was, or black in the first picture; with none made nothing's drawn", made && laid && a < 1 && b == 200.0 && whole && d < 1 && f < 1 && nothing,
                   "%.0f and %.0f, then %.0f and %.0f of 200", a, b, d, f);
            if (odd)
                odd->Release();
        }
        {
            // The card as it was.
            D3D11_RASTERIZER_DESC rd{};
            rd.FillMode = D3D11_FILL_WIREFRAME, rd.CullMode = D3D11_CULL_FRONT;
            ID3D11RasterizerState* raster = nullptr;
            c.device->CreateRasterizerState(&rd, &raster);
            D3D11_BLEND_DESC bd{};
            bd.RenderTarget[0].RenderTargetWriteMask = 3;
            ID3D11BlendState* blend = nullptr;
            c.device->CreateBlendState(&bd, &blend);
            D3D11_BUFFER_DESC cd{};
            cd.ByteWidth = 64, cd.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
            ID3D11Buffer* buffer = nullptr;
            c.device->CreateBuffer(&cd, nullptr, &buffer);
            const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
            const D3D11_VIEWPORT view{3.0f, 4.0f, 50.0f, 60.0f, 0.1f, 0.9f};
            c.ctx->OMSetRenderTargets(1, &w.target, nullptr);
            c.ctx->RSSetState(raster), c.ctx->RSSetViewports(1, &view), c.ctx->OMSetBlendState(blend, factor, 0x55), c.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
            c.ctx->PSSetConstantBuffers(0, 1, &buffer);
            scenebagdraw::Eye e;
            e.cut = still;
            scenebagdraw::Mask(c.ctx, 0, e, nullptr), scenebagdraw::Mask(c.ctx, 1, e, nullptr), scenebagdraw::Lay(c.ctx);
            ID3D11RenderTargetView* target = nullptr;
            ID3D11RasterizerState* raster2 = nullptr;
            ID3D11BlendState* blend2 = nullptr;
            ID3D11PixelShader* ps = nullptr;
            ID3D11ShaderResourceView* seen[3] = {};
            ID3D11Buffer* buffer2 = nullptr;
            ID3D11SamplerState* sampler = nullptr;
            float factor2[4] = {};
            UINT mask = 0, count = 1;
            D3D11_VIEWPORT view2{};
            D3D11_PRIMITIVE_TOPOLOGY topology{};
            c.ctx->OMGetRenderTargets(1, &target, nullptr), c.ctx->RSGetState(&raster2), c.ctx->RSGetViewports(&count, &view2), c.ctx->OMGetBlendState(&blend2, factor2, &mask);
            c.ctx->IAGetPrimitiveTopology(&topology), c.ctx->PSGetShader(&ps, nullptr, nullptr), c.ctx->PSGetShaderResources(0, 3, seen), c.ctx->PSGetConstantBuffers(0, 1, &buffer2), c.ctx->PSGetSamplers(0, 1, &sampler);
            Report("d5", "the card's state after it as before it",
                   target == w.target && raster2 == raster && !memcmp(&view, &view2, sizeof(view)) && blend2 == blend && mask == 0x55 && factor2[2] == 0.3f && topology == D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP && !ps && !seen[0] &&
                       !seen[1] && !seen[2] && buffer2 == buffer && !sampler,
                   "target, viewport, blending, shader, its pictures, numbers and sampler");
        }
    }

    // w: hooked in.
    const auto source = [&](const char* name) {
        std::ifstream in(root + "\\" + name, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), {});
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        return text;
    };
    const auto count = [](const std::string& text, const char* what) {
        int n = 0;
        for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
            ++n;
        return n;
    };
    const std::string skin = source("src\\skin.cpp"), overlay = source("src\\overlay.cpp"), icon = source("src\\gripicon_run.cpp"), run = source("src\\scenebagrun.cpp");
    if (skin.empty())
        printf("w1   SKIP  no source here\n");
    else {
        const bool draws = count(skin, "NoteBag(ctx, count, start, 0, false);") == 1 && count(skin, "NoteBag(ctx, count, start, first, true);") == 1;
        const bool words = count(skin, "scenebagrun::ReadWord(nullptr);") == 1 && count(skin, "scenebagrun::ReadWord(text);") == 1;
        const size_t both = overlay.find("const bool done = IntoRightHalf(ctx, draw);"), lay = overlay.find("scenebagrun::Lay(ctx, toCome ? 1 : 3);");
        const bool laid = both != std::string::npos && lay != std::string::npos && lay > both && lay - both < 1700 && count(overlay, "scenebagrun::Lay(ctx, 2);") == 1 &&
                          count(overlay, "        LayBagRest(ctx, true);\n        gputime::Stamp(gputime::kHudStart, ctx);") == 1 && count(overlay, "    if (viewPass)\n        LayBagRest(ctx, false);") == 1;
        const bool eyes = count(icon, "for (const auto& one : g_alsoEyes)") == 1 && count(run, "gripicon::AlsoEyes(EyePicture, Wanted, 1);") == 1;
        Report("w1", "hooked in: both kinds of draws, the word, each eye's picture, laid over both once the second is there", draws && words && laid && eyes, "%d %d %d %d", draws, words, laid, eyes);
    }
    printf("scenebagtest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
