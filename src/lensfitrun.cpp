#include "lensfitrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>
#include <string>

#include "config.h"
#include "log.h"
#include "resolution.h"
#include "views.h"

namespace lensfitrun {
namespace {

constexpr const wchar_t* kFile = L"bf3vr.lens.ini";
constexpr float kPi = 3.14159265f;
constexpr ULONGLONG kSettle = 1000;  // a field that changes is taken once it has stood still this long (an eye distance being turned by hand; the first one of a run at once)

std::atomic<bool> g_word{lensfit::kOnByDefault}, g_rimWord{true}, g_wholeWord{true};

// The fit in use: what the game's window and camera are made by. Written by the render thread (and by the first who asks, from the file); read by any.
std::atomic<int> g_size{0};      // 0: none yet
std::atomic<float> g_fov{0.0f};
std::mutex g_mutex;              // the rest
lensfit::Fit g_fit;
lensfit::Sides g_sides[2];
bool g_have = false, g_fromFile = false, g_looked = false;
float g_asked = 0.0f;  // bf3vr.ini's angle as the fit in use was made with it
char g_name[128] = "";
uint32_t g_mostWide = 0, g_mostHigh = 0;

const std::wstring& Path() {
    static const std::wstring s_path = [] {
        wchar_t path[MAX_PATH] = {};
        HMODULE self = nullptr;
        GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, reinterpret_cast<LPCWSTR>(&On), &self);
        GetModuleFileNameW(self, path, MAX_PATH);
        const std::wstring all = path;
        return all.substr(0, all.find_last_of(L"\\/") + 1) + kFile;
    }();
    return s_path;
}

bool ReadKept(lensfit::Sides (&sides)[2]) {
    FILE* f = nullptr;
    if (_wfopen_s(&f, Path().c_str(), L"rb") != 0 || !f)
        return false;
    char text[1024] = {};
    const size_t n = fread(text, 1, sizeof(text) - 1, f);
    fclose(f);
    text[n] = 0;
    return lensfit::Parse(text, sides[0], sides[1]);
}

void Keep(const lensfit::Sides (&sides)[2], const char* name) {
    char line[256];
    if (lensfit::Write(line, sizeof(line), sides[0], sides[1], name) <= 0)
        return;
    const std::wstring part = Path() + L".part";
    FILE* f = nullptr;
    if (_wfopen_s(&f, part.c_str(), L"wb") != 0 || !f)
        return;  // (a folder that can't be written: the next start finds it out again)
    const bool ok = fprintf(f, "; How far each eye of the headset last used sees (tangents: left, right, up, down of the left eye, then of the right), so the next start draws\r\n"
                               "; the right picture from its first moment on. Made by the mod; deleting it does no harm.\r\n%s", line) > 0;
    if (fclose(f) != 0 || !ok || !MoveFileExW(part.c_str(), Path().c_str(), MOVEFILE_REPLACE_EXISTING))
        DeleteFileW(part.c_str());
}

// The picture bf3vr.ini and VR SETTINGS' RESOLUTION ask for: its pixels, and the pixels for each unit of the tangent. False with the game's own view (no wider one asked).
bool Asked(int& base, float& sharp) {
    const config::Settings& s = config::Get();
    if (!(s.renderFovDeg > 1.0f) || !(s.renderFovDeg < 170.0f) || s.windowSize <= 0)
        return false;
    base = s.windowSize;
    sharp = static_cast<float>(s.windowSize) / (2.0f * std::tan(0.5f * s.renderFovDeg * kPi / 180.0f));
    return true;
}

// The most pixels across and high the headset's runtime takes for an eye: both eyes lie side by side in one picture. (Not told yet: any.)
int Most() {
    return static_cast<int>(std::min(g_mostWide ? g_mostWide / 2 : 0xFFFFu, g_mostHigh ? g_mostHigh : 0xFFFFu));
}

// Under g_mutex: the fit for these eyes put to use. False when the numbers make none (the picture as it is).
bool Use(const lensfit::Sides (&sides)[2], const char* from) {
    int base = 0;
    float sharp = 0.0f;
    lensfit::Fit fit;
    if (!Asked(base, sharp))
        return false;
    // A size under the mod's own is the player's, lowered in bf3vr.ini for a graphics card that needs it (README.md, "Low frame rate or stutter"): not a pixel more than that.
    const bool less = base < resolution::kSize[0];
    if (!lensfit::For(sides[0], sides[1], base, sharp, fit, less))
        return false;
    const int most = Most();
    if (fit.size > most && most >= base)
        fit.size = most / lensfit::kWhole * lensfit::kWhole;
    const bool own = config::Get().renderFovOwn;  // (Page Up / Page Down: the player's own angle, and the size that goes with it)
    g_fit = fit;
    g_sides[0] = sides[0], g_sides[1] = sides[1];
    g_asked = config::Get().renderFovDeg;
    g_have = true;
    g_fov.store(own ? 0.0f : fit.fov, std::memory_order_relaxed);
    if (!own || !g_size.load(std::memory_order_relaxed))
        g_size.store(own ? base : fit.size, std::memory_order_relaxed);
    const auto deg = [](float t) { return std::atan(t) * 180.0f / kPi; };
    Log("Lens fit: %s: the left eye sees %.1f degrees left, %.1f right, %.1f up, %.1f down, the right eye %.1f, %.1f, %.1f, %.1f of straight ahead: each eye's window moved %.4f "
        "of its width outward and %.4f of its height down, %.2f degrees across and high in %d x %d pixels (%s)%s%s",
        from, deg(sides[0].left), deg(sides[0].right), deg(sides[0].up), deg(sides[0].down), deg(sides[1].left), deg(sides[1].right), deg(sides[1].up), deg(sides[1].down), fit.outward,
        fit.down, fit.fov * 180.0f / kPi, fit.size, fit.size, fit.wider ? "wider than bf3vr.ini's, as sharp" : less ? "bf3vr.ini's own smaller size, kept" : "as wide as bf3vr.ini has it: enough for this lens",
        fit.short_ ? "; the lens shows still more at its far sides, left black" : "", own ? "; the player's own angle kept (Page Up / Page Down)" : "");
    return true;
}

// The headset as last seen, from the file: once, before the game's window gets its first size.
void Look() {
    std::lock_guard lock(g_mutex);
    if (g_looked)
        return;
    g_looked = true;
    lensfit::Sides sides[2];
    if (!g_have && ReadKept(sides) && Use(sides, "the headset as last seen (bf3vr.lens.ini)")) {
        g_fromFile = true;
        views::SetHeadsetField(g_fit.outward, g_fit.down, true);
    }
}

}  // namespace

// (No wider view asked, or no size of the mod's: there is nothing to fit, and everything goes the way it did before: xr_runtime.cpp's own off-centre windows for a headset that needs them.)
bool On() {
    int base = 0;
    float sharp = 0.0f;
    return g_word.load(std::memory_order_relaxed) && !views::OffCentreGiven() && Asked(base, sharp);
}

void ReadWords(const char* text) {
    const lensfit::Words w = lensfit::Read(text);
    if (g_word.exchange(w.on) != w.on)
        Log("Lens fit: %s", w.on ? "on: each eye's picture made for its own lens" : "off (weapon.txt lensfit 0): the pictures as wide as bf3vr.ini has them, straight ahead in their middle");
    if (g_rimWord.exchange(w.rim) != w.rim)
        Log("Lens fit: the game's dark rim %s", w.rim ? "laid about straight ahead" : "left as the post pin has it (weapon.txt lensfit 1 0)");
    if (g_wholeWord.exchange(w.whole) != w.whole)
        Log("Lens fit: what lies over the whole picture (blood, drops, dirt, the sun's flares) %s", w.whole ? "about straight ahead" : "about the picture's own middle, as the game has it (weapon.txt lensfit 1 1 0)");
}

bool WholeAhead() { return g_wholeWord.load(std::memory_order_relaxed); }

bool Taken(const char* line) { return lensfit::WordOf(line, nullptr); }

void SetHeadset(const char* name, uint32_t mostWide, uint32_t mostHigh) {
    std::lock_guard lock(g_mutex);
    strncpy_s(g_name, name ? name : "", _TRUNCATE);
    g_mostWide = mostWide, g_mostHigh = mostHigh;
    // The picture may stand already, made for the headset as last seen before there was a runtime to ask: no bigger than this one takes after all.
    if (g_have && g_fit.size > Most()) {
        const lensfit::Sides sides[2] = {g_sides[0], g_sides[1]};
        Use(sides, "no bigger than this headset's runtime takes");
    }
}

bool SetEyes(const lensfit::Eye (&eyes)[2], float head[4]) {
    if (!On())
        return false;
    const bool apart = lensfit::Head(eyes[0].turn, eyes[1].turn, head);
    lensfit::Sides sides[2];
    if (!lensfit::SidesOf(eyes[0], head, sides[0]) || !lensfit::SidesOf(eyes[1], head, sides[1]))
        return apart;
    // Looked at only when it isn't the field in use any more (each frame's numbers move in their last digits).
    static lensfit::Sides s_next[2];
    static ULONGLONG s_since = 0;
    const auto alike = [](const lensfit::Sides (&a)[2], const lensfit::Sides (&b)[2]) {
        for (int e = 0; e < 2; ++e)
            if (std::fabs(a[e].left - b[e].left) > 0.004f || std::fabs(a[e].right - b[e].right) > 0.004f || std::fabs(a[e].up - b[e].up) > 0.004f || std::fabs(a[e].down - b[e].down) > 0.004f)
                return false;
        return true;
    };
    std::lock_guard lock(g_mutex);
    const float asked = config::Get().renderFovDeg;
    if (g_have && asked == g_asked && alike(sides, g_sides)) {
        s_since = 0;
        views::SetHeadsetField(g_fit.outward, g_fit.down, true);  // (each frame: "lensfit 0" and back on puts another in between)
        if (g_fromFile) {
            g_fromFile = false;
            Log("Lens fit: the headset is the one last seen: the picture was right from the start");
        }
        return apart;
    }
    const ULONGLONG now = GetTickCount64();
    if (!s_since || !alike(sides, s_next)) {
        s_next[0] = sides[0], s_next[1] = sides[1];
        s_since = now ? now : 1;
        if (g_have && !g_fromFile && asked == g_asked)
            return apart;  // (another field in the middle of a run: once it has stood still)
    }
    if (g_have && !g_fromFile && asked == g_asked && now - s_since < kSettle)
        return apart;
    s_since = 0;
    char from[192];
    std::snprintf(from, sizeof(from), "%s%s", g_name[0] ? g_name : "the headset", apart ? " (its eyes turned outward: both pictures drawn from the middle of the two)" : "");
    if (Use(sides, from)) {
        g_fromFile = false;
        views::SetHeadsetField(g_fit.outward, g_fit.down, true);
        Keep(sides, g_name);
    }
    return apart;
}

int Size() {
    if (On()) {
        Look();
        if (const int size = g_size.load(std::memory_order_relaxed); size > 0 && config::Get().windowSize > 0 && config::Get().renderFovDeg > 0.0f)
            return size;
    }
    return config::Get().windowSize;
}

float Fov() {
    const float asked = config::Get().renderFovDeg;
    if (!(asked > 0.0f))
        return 0.0f;
    if (On() && !config::Get().renderFovOwn)
        if (const float fov = g_fov.load(std::memory_order_relaxed); fov > 0.0f)
            return fov;
    return asked * kPi / 180.0f;
}

bool RimFor(int eye, lensfit::Rim& out) {
    if (!On() || !g_rimWord.load(std::memory_order_relaxed) || !views::Active())
        return false;
    float right = 0.0f, up = 0.0f;
    if (!views::OffCentre(eye, right, up))
        right = up = 0.0f;  // (a lens that sees as far to every side: the rim in the middle, and as far out as the picture)
    out = lensfit::RimOf(right, up);
    return true;
}

}  // namespace lensfitrun
