// A white-out in both eyes alike (src/flasheyes.cpp, compiled in) on a software graphics card (WARP):
//   1  "flasheyes 0": nothing drawn
//   2  a scene the same in both eyes, one a little apart, a dark one far apart: with "flasheyes 1" every pixel as it was
//   3  one eye white, the other a scene: the scene's mean brought to the white's, the white eye as it was; the other way round
//   4  "flasheyes 2": measured, nothing drawn; the log's lines for a flash alike and one apart, for the view after one (its exposures alike and apart) and
//      for a fade to black in both eyes and in one
//   5  the card's state after a step as before it; a window of another shape left alone; an sRGB window's typed view
// The exit code is the number of failed checks.

#include <windows.h>
#include <d3d11.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <functional>
#include <string>
#include <vector>

#include "../src/finale.h"
#include "../src/flasheyes.h"
#include "../src/log.h"

namespace {
std::string g_log;
}
void logx::Write(const char* format, ...) {
    char text[800];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    g_log += text;
    g_log += '\n';
}

namespace {
int g_failed = 0, g_count = 0;
void Check(const char* id, bool pass, const char* format, ...) {
    char text[600];
    va_list a;
    va_start(a, format);
    vsnprintf(text, sizeof(text), format, a);
    va_end(a);
    ++g_count;
    g_failed += pass ? 0 : 1;
    printf("%s %-4s %s\n", pass ? "PASS" : "FAIL", id, text);
}

constexpr UINT kEye = 256;
struct Card {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
};
struct Window {
    UINT width = 2 * kEye, height = kEye;
    ID3D11Texture2D *texture = nullptr, *staging = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    bool Make(Card& c, UINT w, UINT h, DXGI_FORMAT format, DXGI_FORMAT view) {
        width = w, height = h;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1;
        d.Format = format;
        d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        D3D11_RENDER_TARGET_VIEW_DESC v{};
        v.Format = view;
        v.ViewDimension = D3D11_RTV_DIMENSION_TEXTURE2D;
        if (FAILED(c.device->CreateTexture2D(&d, nullptr, &texture)) || FAILED(c.device->CreateRenderTargetView(texture, &v, &target)))
            return false;
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(c.device->CreateTexture2D(&d, nullptr, &staging));
    }
    using Picture = std::vector<unsigned char>;
    static Picture Paint(UINT w, UINT h, const std::function<int(UINT, UINT)>& grey) {
        Picture p(static_cast<size_t>(w) * h * 4);
        for (UINT y = 0; y < h; ++y)
            for (UINT x = 0; x < w; ++x) {
                const int v = grey(x, y);
                unsigned char* q = &p[(static_cast<size_t>(y) * w + x) * 4];
                q[0] = q[1] = q[2] = static_cast<unsigned char>(v < 0 ? 0 : v > 255 ? 255 : v);
                q[3] = 77;
            }
        return p;
    }
    void Put(Card& c, const Picture& p) { c.ctx->UpdateSubresource(texture, 0, nullptr, p.data(), width * 4, 0); }
    Picture Get(Card& c) {
        c.ctx->CopyResource(staging, texture);
        D3D11_MAPPED_SUBRESOURCE m{};
        Picture p(static_cast<size_t>(width) * height * 4);
        if (SUCCEEDED(c.ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (UINT y = 0; y < height; ++y)
                memcpy(&p[static_cast<size_t>(y) * width * 4], static_cast<const char*>(m.pData) + y * m.RowPitch, width * 4);
            c.ctx->Unmap(staging, 0);
        }
        return p;
    }
};
float Mean(const Window::Picture& p, int eye) {
    double sum = 0.0;
    for (UINT y = 0; y < kEye; ++y)
        for (UINT x = 0; x < kEye; ++x)
            sum += p[(static_cast<size_t>(y) * 2 * kEye + eye * kEye + x) * 4];
    return static_cast<float>(sum / (kEye * kEye) / 255.0);
}
bool HalfSame(const Window::Picture& a, const Window::Picture& b, int eye) {
    for (UINT y = 0; y < kEye; ++y)
        if (memcmp(&a[(static_cast<size_t>(y) * 2 * kEye + eye * kEye) * 4], &b[(static_cast<size_t>(y) * 2 * kEye + eye * kEye) * 4], kEye * 4))
            return false;
    return true;
}
int Scene(UINT x, UINT y, int base) {
    return base + static_cast<int>(((x * 7 + y * 3) % 64)) - 32;
}
}  // namespace

int main() {
    Card c;
    Window w;
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &c.device, nullptr, &c.ctx)) ||
        !w.Make(c, 2 * kEye, kEye, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM)) {
        printf("SKIP      no software graphics card here\n");
        return 0;
    }
    const auto eyes = [](int left, int right) {
        return Window::Paint(2 * kEye, kEye, [=](UINT x, UINT y) { return Scene(x % kEye, y, x < kEye ? left : right); });
    };
    const auto step = [&](const Window::Picture& p) {
        w.Put(c, p);
        c.ctx->OMSetRenderTargets(1, &w.target, nullptr);
        flasheyes::Step(c.ctx);
        return w.Get(c);
    };
    // 1
    const Window::Picture flash = eyes(400, 80), other = eyes(80, 400);
    {
        flasheyes::SetMode(0);
        Check("1", step(flash) == flash && g_log.empty(), "\"flasheyes 0\": the window as it was, no line");
    }
    // 2
    {
        flasheyes::SetMode(1);
        const Window::Picture same = eyes(130, 130), near_ = eyes(170, 190), dark = eyes(40, 140), white = eyes(400, 400);
        Check("2", step(same) == same && step(near_) == near_ && step(dark) == dark && step(white) == white, "the same in both, a little apart, apart in the dark, both white: every pixel as it was");
    }
    // 3
    {
        const Window::Picture a = step(flash), b = step(other);
        Check("3a", HalfSame(a, flash, 0) && Mean(a, 1) > 0.97f, "white in the left eye alone: the right's mean %.2f -> %.2f, the left as it was", Mean(flash, 1), Mean(a, 1));
        Check("3b", HalfSame(b, other, 1) && Mean(b, 0) > 0.97f, "white in the right eye alone: the left's mean %.2f -> %.2f, the right as it was", Mean(other, 0), Mean(b, 0));
        const Window::Picture half = eyes(200, 100), h = step(half);
        const float want = Mean(half, 1) + (1.0f - Mean(half, 1)) * finale::FlashLift(Mean(half, 1), Mean(half, 0));
        Check("3c", HalfSame(h, half, 0) && std::fabs(Mean(h, 1) - want) < 0.02f, "a flash half gone: %.2f beside %.2f becomes %.2f (the rule: %.2f)", Mean(half, 1), Mean(half, 0), Mean(h, 1), want);
        bool alpha = true;
        for (size_t i = 3; i < a.size(); i += 4)
            alpha = alpha && a[i] == 77;
        Check("3d", alpha, "the window's alpha as it was");
    }
    // 4
    {
        const Window::Picture calm = eyes(90, 90), white = eyes(400, 400);
        const auto settle = [&](const Window::Picture& p, int n) {
            for (int i = 0; i < n; ++i)
                step(p), Sleep(1);
        };
        settle(calm, 12);
        flasheyes::SetMode(2);
        g_log.clear();
        settle(white, 8);
        settle(calm, 12);
        const bool alike = g_log.find("both eyes the same white") != std::string::npos && g_log.find("APART") == std::string::npos;
        Check("4a", alike, "a flash in both eyes: said so (%s)", g_log.empty() ? "no line" : "its lines there");
        g_log.clear();
        settle(flash, 7);
        const Window::Picture left = step(flash);
        settle(calm, 12);
        const bool apart = g_log.find("the eyes APART in ") != std::string::npos && g_log.find("only measured (flasheyes 2)") != std::string::npos;
        Check("4b", left == flash && apart, "one in the left eye alone with \"flasheyes 2\": said, nothing drawn");
        // (One after the other, each step waits for the card: the means are there when they're asked for.)
        const auto run = [&](const Window::Picture& p, int n) {
            for (int i = 0; i < n; ++i)
                step(p);
        };
        const auto said = [&](const char* what) { return g_log.find(what) != std::string::npos; };
        g_log.clear();
        run(white, 8), run(calm, 230);
        const bool after = said("Flash: the view after it") && said("both eyes alike") && !said("APART");
        g_log.clear();
        run(white, 8), run(eyes(90, 130), 230);
        Check("4c", after && said("Flash: the view after it") && said("the two APART"), "the view after a flash: told alike with one exposure in both eyes, apart with an eye still darker");
        g_log.clear();
        const Window::Picture black = eyes(-255, -255), one = eyes(90, -255);
        run(black, 9), run(calm, 9);
        const bool together = said("both eyes black together") && !said("ALONE");
        g_log.clear();
        run(one, 8);
        const Window::Picture dark = step(one);
        run(calm, 9);
        Check("4d", together && dark == one && said("the right eye's black ALONE"), "a fade to black: told in both eyes together, and in the right alone; nothing drawn");
    }
    // 5
    {
        flasheyes::SetMode(1);
        w.Put(c, flash);
        D3D11_RASTERIZER_DESC rd{};
        rd.FillMode = D3D11_FILL_WIREFRAME, rd.CullMode = D3D11_CULL_FRONT;
        ID3D11RasterizerState* raster = nullptr;
        c.device->CreateRasterizerState(&rd, &raster);
        D3D11_BLEND_DESC bd{};
        bd.RenderTarget[0].RenderTargetWriteMask = 3;
        ID3D11BlendState* blend = nullptr;
        c.device->CreateBlendState(&bd, &blend);
        const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        const D3D11_VIEWPORT view{3.0f, 4.0f, 50.0f, 60.0f, 0.1f, 0.9f};
        c.ctx->OMSetRenderTargets(1, &w.target, nullptr);
        c.ctx->RSSetState(raster);
        c.ctx->RSSetViewports(1, &view);
        c.ctx->OMSetBlendState(blend, factor, 0x55);
        c.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP);
        flasheyes::Step(c.ctx);
        ID3D11RenderTargetView* target = nullptr;
        ID3D11RasterizerState* raster2 = nullptr;
        ID3D11BlendState* blend2 = nullptr;
        ID3D11PixelShader* ps = nullptr;
        ID3D11ShaderResourceView* seen = nullptr;
        float factor2[4] = {};
        UINT mask = 0, count = 1;
        D3D11_VIEWPORT view2{};
        D3D11_PRIMITIVE_TOPOLOGY topology{};
        c.ctx->OMGetRenderTargets(1, &target, nullptr);
        c.ctx->RSGetState(&raster2);
        c.ctx->RSGetViewports(&count, &view2);
        c.ctx->OMGetBlendState(&blend2, factor2, &mask);
        c.ctx->IAGetPrimitiveTopology(&topology);
        c.ctx->PSGetShader(&ps, nullptr, nullptr);
        c.ctx->PSGetShaderResources(0, 1, &seen);
        Check("5a", target == w.target && raster2 == raster && !memcmp(&view, &view2, sizeof(view)) && blend2 == blend && mask == 0x55 && factor2[2] == 0.3f &&
                        topology == D3D11_PRIMITIVE_TOPOLOGY_LINESTRIP && !ps && !seen,
              "the card's state after it as before it");
        c.ctx->ClearState();
        Window menu, typed;
        const bool made = menu.Make(c, 640, 480, DXGI_FORMAT_R8G8B8A8_UNORM, DXGI_FORMAT_R8G8B8A8_UNORM) &&
                          typed.Make(c, 2 * kEye, kEye, DXGI_FORMAT_R8G8B8A8_TYPELESS, DXGI_FORMAT_R8G8B8A8_UNORM_SRGB);
        const Window::Picture m = Window::Paint(640, 480, [](UINT x, UINT) { return x < 320 ? 255 : 0; });
        menu.Put(c, m);
        c.ctx->OMSetRenderTargets(1, &menu.target, nullptr);
        flasheyes::Step(c.ctx);
        Check("5b", made && menu.Get(c) == m, "a window that isn't two eyes side by side: left alone");
        typed.Put(c, flash);
        c.ctx->OMSetRenderTargets(1, &typed.target, nullptr);
        flasheyes::Step(c.ctx);
        const Window::Picture t = typed.Get(c);
        Check("5c", HalfSame(t, flash, 0) && Mean(t, 1) > 0.95f, "a window written through an sRGB view: the right's mean %.2f -> %.2f", Mean(flash, 1), Mean(t, 1));
    }
    printf("%d checks, %d failed\n", g_count, g_failed);
    return g_failed;
}
