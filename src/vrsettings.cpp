// The in-VR settings panel (#26): see vrsettings.h for the rows and rules, vrsettings_draw.h for where it's called.
#include "vrsettings_draw.h"

#include <algorithm>
#include <cstdio>
#include <mutex>
#include <string>
#include <vector>

#include "config.h"
#include "hudparts.h"
#include "log.h"
#include "posebridge.h"
#include "textpic.h"
#include "togetherpolicy.h"
#include "vrsettings.h"

namespace vrsettings {
namespace {

std::mutex g_lock;
HWND g_window = nullptr;
bool g_open = false;
int g_page = 0;
Press g_press;
std::vector<int> g_values;      // the rows' values as weapon.txt last had them
ULONGLONG g_valuesAt = 0;
ULONGLONG g_pressSeen = 0;       // the last GameGetsPress: a gap means the flat screen was away (stereo), so a press seen then is forgotten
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

// Written whole beside it, then put in its place in one move: the mod's reader (every 300 ms, on a new write time) never sees it half written.
bool WriteFile(const std::string& text) {
    const std::wstring path = FilePath(), part = path + L".part";
    FILE* f = nullptr;
    if (_wfopen_s(&f, part.c_str(), L"wb") != 0 || !f)
        return false;
    const bool ok = fwrite(text.data(), 1, text.size(), f) == text.size();
    fclose(f);
    return ok && MoveFileExW(part.c_str(), path.c_str(), MOVEFILE_REPLACE_EXISTING | MOVEFILE_WRITE_THROUGH);
}

// With no line, the mod's own value: the turn speed is bf3vr.ini's turn_speed, not the header's 15.
int FallbackOf(const Row& r) {
    const std::string key = r.key;
    const config::Settings& s = config::Get();
    return key == "turnspeed"      ? static_cast<int>(s.turnSpeed + 0.5f)
           : key == "panelgesture" ? s.togetherWristPanels
           : key == "panelflare"   ? s.togetherLensFlare
           : key == "panelglare"   ? s.togetherLightGlare
           : key == "panelblur"    ? s.togetherSuppressionBlur
           : key == "horizon"      ? s.vehicleLevelHorizon
           : key == "darkedge"     ? s.vehicleDarkEdge
                                   : r.fallback;
}

// The rows' own fallbacks, but a part the gesture HUD takes away reads off with it (hudparts.h).
int ValueOf(const std::string& text, const Row& r) {
    if (r.session)
        return posebridge::CopyShown();
    int none = FallbackOf(r);
    if (hudparts::GoneByGesture(r.key))
        for (const Row& g : Rows())
            if (std::string(g.key) == "panelgesture" && ValueIn(text, g, weaponwords::kTextMost, FallbackOf(g)))
                none = 0;
    return ValueIn(text, r, weaponwords::kTextMost, none);
}

std::vector<int> ValuesIn(const std::string& text) {
    std::vector<int> values;
    for (const Row& r : Rows())
        values.push_back(ValueOf(text, r));
    return values;
}

// (Under g_lock.) The values as read from text.
void Took(const std::vector<int>& values) {
    g_valuesAt = GetTickCount64();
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
    unsigned change = 0;     // what was uploaded
    ID3D11Device* device = nullptr;
    std::vector<unsigned char> rgba;  // built for change; made again only when it moves (or the size does)
    unsigned built = 0;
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
         unsigned change, bool bgra) {
    if (w <= 0 || h <= 0)
        return false;
    if (!pic.tex || pic.w != w || pic.h != h || pic.format != format || pic.device != device) {
        if (pic.tex)
            pic.tex->Release();
        pic.tex = nullptr, pic.w = pic.h = 0, pic.format = DXGI_FORMAT_UNKNOWN, pic.change = 0, pic.device = nullptr;  // (the picture built stays: it's for this size)
        D3D11_TEXTURE2D_DESC td{};
        td.Width = static_cast<UINT>(w), td.Height = static_cast<UINT>(h), td.MipLevels = 1, td.ArraySize = 1;
        td.Format = format, td.SampleDesc.Count = 1, td.Usage = D3D11_USAGE_DEFAULT;
        if (FAILED(device->CreateTexture2D(&td, nullptr, &pic.tex)) || !pic.tex)
            return false;
        pic.w = w, pic.h = h, pic.format = format, pic.device = device;
    }
    if (pic.rgba.size() != static_cast<size_t>(w) * h * 4)
        return false;  // (never built for this size: nothing to upload, and an empty one is a null read in the driver)
    if (pic.change != change) {
        std::vector<unsigned char> out(pic.rgba);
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
    // Under the lock only what's shared, copied out: the pictures are built (GDI, only when they changed) and copied in outside it, so the input
    // thread's GameGetsPress never waits on them.
    bool open = false, refresh = false;
    ULONGLONG readFrom = 0;  // g_valuesAt when the read began: a click's write since is newer than it
    unsigned change = 0;
    std::vector<int> values;
    int hover = kNothing;
    int page = 0;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        g_window = window;
        page = g_page;
        if (!back || !device || !Shown())
            return;
        refresh = !g_valuesAt || GetTickCount64() - g_valuesAt >= 500;
        readFrom = g_valuesAt;
    }
    // Only plain 8-bit pictures of one sample: copied in as they are (no shader, no blend). Others are said once and left alone.
    const bool rgba8 = desc.Format == DXGI_FORMAT_R8G8B8A8_TYPELESS || desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM || desc.Format == DXGI_FORMAT_R8G8B8A8_UNORM_SRGB;
    const bool bgra8 = desc.Format == DXGI_FORMAT_B8G8R8A8_TYPELESS || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM || desc.Format == DXGI_FORMAT_B8G8R8A8_UNORM_SRGB;
    if ((!rgba8 && !bgra8) || desc.SampleDesc.Count != 1) {
        static bool said = false;
        if (!std::exchange(said, true))
            Log("VR settings: the flat screen's picture (format %d, %u samples) takes no panel", static_cast<int>(desc.Format), desc.SampleDesc.Count);
        return;
    }
    const std::vector<int> shown = RowsOn(page);
    const Layout l = LayoutFor(shown.size());
    const std::vector<int> read = refresh ? ValuesIn(ReadFile()) : std::vector<int>();  // (twice a second, outside the lock)
    float u = -1, v = -1;
    {
        std::lock_guard<std::mutex> hold(g_lock);
        if (refresh && g_valuesAt == readFrom)
            Took(read);
        open = g_open;
        const int now = CursorAt(u, v) ? HitAt(l, open, u, v) : kNothing;
        if (now != g_hover) {
            g_hover = now;
            ++g_change;
        }
        hover = g_hover, change = g_change, values = g_values;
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
        Pic& pic = g_tabPic;
        if (w > 0 && h > 0 && (pic.built != change || pic.rgba.size() != static_cast<size_t>(w) * h * 4)) {
            pic.rgba.assign(static_cast<size_t>(w) * h * 4, 0);
            Fill(pic.rgba, w, 0, 0, w, h, kEdge);
            Fill(pic.rgba, w, 2, 2, w - 2, h - 2, hover == kTab ? kRowHover : kCard);
            Words(pic.rgba, w, h, open ? "VR SETTINGS  x" : "VR SETTINGS", 4, w - 4, h / 6, h * 2 / 3, textpic::Align::kMiddle, kWhite);
            pic.built = change;
        }
        Put(pic, device, context, back, desc.Format, x, y, w, h, change, bgra8);
    }
    if (open) {
        const int x = px(l.panel.u0, W), y = px(l.panel.v0, H), w = px(l.panel.u1, W) - x, h = px(l.panel.v1, H) - y;
        Pic& pic = g_panelPic;
        if (w > 0 && h > 0 && (pic.built != change || pic.rgba.size() != static_cast<size_t>(w) * h * 4)) {
            pic.rgba.assign(static_cast<size_t>(w) * h * 4, 0);
            std::vector<unsigned char>& rgba = pic.rgba;
            Fill(rgba, w, 0, 0, w, h, kEdge);
            Fill(rgba, w, 2, 2, w - 2, h - 2, kCard);
            for (int i = 0; i < kPageCount; ++i) {
                const Box& b = l.pages[static_cast<size_t>(i)];
                const int bx = px(b.u0, W) - x, by = px(b.v0, H) - y, bw = px(b.u1, W) - x - bx, bh = px(b.v1, H) - y - by;
                Fill(rgba, w, bx, by, bx + bw, by + bh, hover == kPage0 + i ? kRowHover : i == page ? kRowBack : kCard);
                if (i == page)
                    Fill(rgba, w, bx, by + bh - std::max(2, bh / 14), bx + bw, by + bh, kOn);
                Words(rgba, w, h, kPages[i], bx, bx + bw, by + bh / 4, bh / 2, textpic::Align::kMiddle, kWhite);
            }
            for (size_t i = 0; i <= shown.size(); ++i) {
                const Box& b = i < shown.size() ? l.rows[i] : l.close;
                const int bx = px(b.u0, W) - x, by = px(b.v0, H) - y, bw = px(b.u1, W) - x - bx, bh = px(b.v1, H) - y - by;
                const bool over = i < shown.size() ? hover == static_cast<int>(i) : hover == kClose;
                Fill(rgba, w, bx, by, bx + bw, by + bh, over ? kRowHover : kRowBack);
                if (i < shown.size()) {
                    const size_t at = static_cast<size_t>(shown[i]);
                    const Row& r = Rows()[at];
                    const int value = at < values.size() ? values[at] : FallbackOf(r);
                    Words(rgba, w, h, r.label, bx + bw / 30, bx + bw * 2 / 3, by + bh / 6, bh * 2 / 3, textpic::Align::kLeft, kWhite);
                    Words(rgba, w, h, Says(r, value), bx + bw * 2 / 3, bx + bw - bw / 30, by + bh / 6, bh * 2 / 3, textpic::Align::kRight,
                          !IsSwitch(r) ? kWhite : value ? kOn : kOff);
                } else {
                    Words(rgba, w, h, "CLOSE", bx, bx + bw, by + bh / 6, bh * 2 / 3, textpic::Align::kMiddle, kWhite);
                }
            }
            pic.built = change;
        }
        Put(pic, device, context, back, desc.Format, x, y, w, h, change, bgra8);
    }
    context->Release();
}

bool GameGetsPress(bool down) {
    std::lock_guard<std::mutex> hold(g_lock);
    const bool shown = Shown();
    const std::vector<int> onPage = RowsOn(g_page);
    const Layout l = LayoutFor(onPage.size());
    float u = -1, v = -1;
    const bool at = shown && CursorAt(u, v);
    const ULONGLONG now = GetTickCount64();
    if (g_pressSeen && now - g_pressSeen > 250 && down != g_press.down)
        g_press = Press{};  // (the flat screen was away and the trigger moved meanwhile: what it holds now is new to it; held the same across a mere stall, kept)
    g_pressSeen = now;
    const Did d = Step(g_press, down, l, g_open, at, u, v);
    if (d.toggleOpen || d.close) {
        g_open = d.toggleOpen ? !g_open : false;
        ++g_change;
        if (g_open)
            Took(ValuesIn(ReadFile()));
        Log("VR settings: the panel %s", g_open ? "opened" : "closed");
    }
    if (d.page >= 0 && d.page != g_page) {
        g_page = d.page;
        ++g_change;
        Log("VR settings: the page %s", kPages[g_page]);
    }
    if (d.row >= 0 && d.row < static_cast<int>(onPage.size())) {
        const Row& r = Rows()[static_cast<size_t>(onPage[static_cast<size_t>(d.row)])];
        if (r.session) {
            posebridge::CopyClicked();
            Took(ValuesIn(ReadFile()));
            return false;
        }
        const std::string text = ReadFile();
        const int was = ValueOf(text, r), next = Next(r, was);
        const std::string edited = Set(text, r, next);
        const bool wrote = WriteFile(edited);
        Took(ValuesIn(wrote ? edited : text));
        Log("VR settings: %s %s -> %s (weapon.txt \"%s %d\"%s)", r.label, Says(r, was).c_str(), Says(r, next).c_str(), r.key, next,
            wrote ? "" : ": NOT WRITTEN, the file couldn't be opened");
        if (r.page == 3)
            posebridge::CopyAgain();  // (the copy that stands there now: put where, and as, the new value says)
    }
    return d.take ? false : down;
}

int Value(const char* key, int fallback) {
    static std::mutex s_lock;
    static std::vector<int> s_values;
    static ULONGLONG s_at = 0;
    std::lock_guard<std::mutex> hold(s_lock);
    if (const ULONGLONG now = GetTickCount64(); s_values.empty() || now - s_at >= 500)
        s_values = ValuesIn(ReadFile()), s_at = now;
    for (size_t i = 0; i < Rows().size(); ++i)
        if (std::strcmp(Rows()[i].key, key) == 0)
            return s_values[i];
    return fallback;
}

bool On(const char* key) { return Value(key, 1) != 0; }

}  // namespace vrsettings
