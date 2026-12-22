// The in-VR settings panel (#26): see vrsettings.h for the rows and rules, vrsettings_draw.h for where it's called.
#include "vrsettings_draw.h"

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "config.h"
#include "log.h"
#include "textpic.h"
#include "togetherpolicy.h"
#include "vrsettings.h"

namespace vrsettings {
namespace {

std::mutex g_lock;
HWND g_window = nullptr;
bool g_open = false;
Press g_press;
std::vector<int> g_values;      // the rows' values as weapon.txt last had them
ULONGLONG g_valuesAt = 0;
unsigned g_change = 1;           // bumped whenever what's drawn changes (open, a value, the row under the pointer)
int g_hover = kNothing;

std::wstring FilePath() {
    wchar_t path[MAX_PATH] = {};
    HMODULE self = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&FilePath), &self);
    GetModuleFileNameW(self, path, MAX_PATH);
    if (wchar_t* slash = wcsrchr(path, L'\\'))
        wcscpy_s(slash + 1, MAX_PATH - (slash + 1 - path), L"weapon.txt");
    return path;
}

std::string ReadFile() {
    std::string text;
    FILE* f = nullptr;
    if (_wfopen_s(&f, FilePath().c_str(), L"rb") != 0 || !f)
        return text;
    char buffer[4096];
    size_t n = 0;
    while ((n = fread(buffer, 1, sizeof(buffer), f)) > 0)
        text.append(buffer, n);
    fclose(f);
    return text;
}

bool WriteFile(const std::string& text) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, FilePath().c_str(), L"wb") != 0 || !f)
        return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    fclose(f);
    return ok;
}

// (Under g_lock.) The values read again at most twice a second, or at once after a write.
void Refresh(bool now) {
    const ULONGLONG t = GetTickCount64();
    if (!now && g_valuesAt && t - g_valuesAt < 500)
        return;
    g_valuesAt = t;
    const std::string text = ReadFile();
    std::vector<int> values;
    for (const Row& r : Rows())
        values.push_back(ValueIn(text, r));
    if (values != g_values) {
        g_values = values;
        ++g_change;
    }
}

bool CursorAt(float& u, float& v) {
    POINT at{};
    RECT client{};
    if (!g_window || !GetCursorPos(&at) || !ScreenToClient(g_window, &at) || !GetClientRect(g_window, &client) || client.right <= 0 || client.bottom <= 0)
        return false;
    u = static_cast<float>(at.x) / client.right;
    v = static_cast<float>(at.y) / client.bottom;
    return true;
}

bool Shown() {
    return togetherpolicy::Current() == togetherpolicy::Mode::kTogether && config::Get().mode == config::Mode::Theater && g_window != nullptr;
}

// ---- Pictures (RGBA8, opaque: copied straight into the back buffer) ----

struct Pic {
    ID3D11Texture2D* tex = nullptr;
    int w = 0, h = 0;
    DXGI_FORMAT format = DXGI_FORMAT_UNKNOWN;
    unsigned change = 0;
};
Pic g_tabPic, g_panelPic;

void Fill(std::vector<unsigned char>& rgba, int w, int x0, int y0, int x1, int y1, const unsigned char (&c)[4]) {
    const int h = static_cast<int>(rgba.size() / 4 / w);
    for (int y = std::max(0, y0); y < std::min(h, y1); ++y)
        for (int x = std::max(0, x0); x < std::min(w, x1); ++x)
            std::copy(c, c + 4, &rgba[(static_cast<size_t>(y) * w + x) * 4]);
}

void Words(std::vector<unsigned char>& rgba, int w, int h, const std::string& text, int left, int right, int top, int tall, textpic::Align align,
           const unsigned char (&ink)[4]) {
    std::vector<unsigned char> cover;
    textpic::Draw(cover, w, h, text, left, right, top, tall, align);
    textpic::Ink(cover, w, h, ink, 0, rgba);
}

constexpr unsigned char kCard[4] = {18, 22, 28, 255}, kRowBack[4] = {34, 40, 50, 255}, kRowHover[4] = {60, 74, 96, 255}, kWhite[4] = {245, 245, 245, 255},
                        kOn[4] = {120, 220, 130, 255}, kOff[4] = {230, 120, 110, 255}, kEdge[4] = {200, 200, 200, 255};

// Into the back buffer at (x, y): made again when its size, format or contents changed.
bool Put(Pic& pic, ID3D11Device* device, ID3D11DeviceContext* context, ID3D11Texture2D* back, DXGI_FORMAT format, int x, int y, int w, int h,
         unsigned change, const std::vector<unsigned char>& rgba, bool bgra) {
    if (w <= 0 || h <= 0)
        return false;
    if (!pic.tex || pic.w != w || pic.h != h || pic.format != format) {
        if (pic.tex)
            pic.tex->Release();
        pic = Pic{};
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(w), td.Height = static_cast<UINT>(h), td.MipLevels = 1, td.ArraySize = 1;
        td.Format = format, td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_DEFAULT;
        if (FAILED(device->CreateTexture2D(&td, nullptr, &pic.tex)) || !pic.tex)
            return false;
        pic.w = w, pic.h = h, pic.format = format;
    }
    if (pic.change != change) {
        std::vector<unsigned char> out(rgba);
        if (bgra)
            for (size_t i = 0; i + 3 < out.size(); i += 4)
                std::swap(out[i], out[i + 2]);
        context->UpdateSubresource(pic.tex, 0, nullptr, out.data(), static_cast<UINT>(w) * 4, 0);
        pic.change = change;
    }
    context->CopySubresourceRegion(back, 0, static_cast<UINT>(x), static_cast<UINT>(y), 0, pic.tex, 0, nullptr);
    return true;
}

}  // namespace

void Draw(ID3D11Texture2D* back, const D3D11_TEXTURE2D_DESC& desc, ID3D11Device* device, HWND window) {
    std::lock_guard<std::mutex> hold(g_lock);
    g_window = window;
    if (!back || !device || !Shown())
        return;
    // Only plain 8-bit pictures of one sample: copied in as they are (no shader, no blend). Others are said once and left alone.
    const bool rgba8 = desc.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS || desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM || desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    const bool bgra8 = desc.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if ((!rgba8 && !bgra8) || desc.SampleDesc.Count != 1) {
        static bool said = false;
        if (!std::exchange(said, true))
            Log("VR settings: the flat screen's picture (format %d, %u samples) takes no panel", static_cast<int>(desc.Format), desc.SampleDesc.Count);
        return;
    }
    Refresh(false);
    const Layout l = LayoutFor(Rows().size());
    float u = -1, v = -1;
    const int hover = CursorAt(u, v) ? HitAt(l, g_open, u, v) : kNothing;
    if (hover != g_hover) {
        g_hover = hover;
        ++g_change;
    }
    ID3D11DeviceContext* context = nullptr;
    device->GetImmediateContext(&context);
    if (!context)
        return;
    const int W = static_cast<int>(desc.Width), H = static_cast<int>(desc.Height);
    const auto px = [&](float f, int whole) { return static_cast<int>(f * whole + 0.5f); };
    // The tab.
    {
        const int x = px(l.tab.u0, W), y = px(l.tab.v0, H), w = px(l.tab.u1, W) - x, h = px(l.tab.v1, H) - y;
        std::vector<unsigned char> rgba(static_cast<size_t>(std::max(w, 0)) * std::max(h, 0) * 4, 0);
        if (w > 0 && h > 0) {
            Fill(rgba, w, 0, 0, w, h, kEdge);
            Fill(rgba, w, 2, 2, w - 2, h - 2, hover == kTab ? kRowHover : kCard);
            Words(rgba, w, h, g_open ? "VR SETTINGS  x" : "VR SETTINGS", 4, w - 4, h / 6, h * 2 / 3, textpic::Align::kMiddle, kWhite);
        }
        Put(g_tabPic, device, context, back, desc.Format, x, y, w, h, g_change, rgba, bgra8);
    }
    if (g_open) {
        const int x = px(l.panel.u0, W), y = px(l.panel.v0, H), w = px(l.panel.u1, W) - x, h = px(l.panel.v1, H) - y;
        std::vector<unsigned char> rgba(static_cast<size_t>(std::max(w, 0)) * std::max(h, 0) * 4, 0);
        if (w > 0 && h > 0) {
            Fill(rgba, w, 0, 0, w, h, kEdge);
            Fill(rgba, w, 2, 2, w - 2, h - 2, kCard);
            for (size_t i = 0; i <= Rows().size(); ++i) {
                const Box& b = i < Rows().size() ? l.rows[i] : l.close;
                const int bx = px(b.u0, W) - x, by = px(b.v0, H) - y, bw = px(b.u1, W) - x - bx, bh = px(b.v1, H) - y - by;
                const bool over = i < Rows().size() ? hover == static_cast<int>(i) : hover == kClose;
                Fill(rgba, w, bx, by, bx + bw, by + bh, over ? kRowHover : kRowBack);
                if (i < Rows().size()) {
                    const Row& r = Rows()[i];
                    const int value = i < g_values.size() ? g_values[i] : r.fallback;
                    Words(rgba, w, h, r.label, bx + bw / 30, bx + bw * 2 / 3, by + bh / 6, bh * 2 / 3, textpic::Align::kLeft, kWhite);
                    Words(rgba, w, h, Says(r, value), bx + bw * 2 / 3, bx + bw - bw / 30, by + bh / 6, bh * 2 / 3, textpic::Align::kRight,
                          !IsSwitch(r) ? kWhite : value ? kOn : kOff);
                } else {
                    Words(rgba, w, h, "CLOSE", bx, bx + bw, by + bh / 6, bh * 2 / 3, textpic::Align::kMiddle, kWhite);
                }
            }
        }
        Put(g_panelPic, device, context, back, desc.Format, x, y, w, h, g_change, rgba, bgra8);
    }
    context->Release();
}

bool GameGetsPress(bool down) {
    std::lock_guard<std::mutex> hold(g_lock);
    const bool shown = Shown();
    const Layout l = LayoutFor(Rows().size());
    float u = -1, v = -1;
    const bool at = shown && CursorAt(u, v);
    const Did d = Step(g_press, down, l, g_open, at, u, v);
    if (d.toggleOpen || d.close) {
        g_open = d.toggleOpen ? !g_open : false;
        ++g_change;
        if (g_open)
            Refresh(true);
        Log("VR settings: the panel %s", g_open ? "opened" : "closed");
    }
    if (d.row >= 0 && d.row < static_cast<int>(Rows().size())) {
        const Row& r = Rows()[static_cast<size_t>(d.row)];
        const std::string text = ReadFile();
        const int now = ValueIn(text, r), next = Next(r, now);
        const bool wrote = WriteFile(Set(text, r, next));
        Refresh(true);
        Log("VR settings: %s %s -> %s (weapon.txt \"%s %d\"%s)", r.label, Says(r, now).c_str(), Says(r, next).c_str(), r.key, next,
            wrote ? "" : ": NOT WRITTEN, the file couldn't be opened");
    }
    return d.take ? false : down;
}

}  // namespace vrsettings
