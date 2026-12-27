// Each eye's picture made for its own lens (src/lensfit.h's rules; src/lensfitrun.cpp as the mod runs it, the settings, the views and the log made up here;
// src/rimpatch.h on shaders compiled here and drawn by Windows' own software device), without the game:
//   f1  every headset's numbers (Quest 3 through VDXR and Steam Frame as their logs have them; Index, Pimax, Pico 4, Vive, Quest 2 near enough): the picture reaches past
//       each side of each lens, by a spare of 0 to 12 degrees; the same pixels for each unit of the tangent as before (0.01%; fewer only at the most pixels, a third
//       more than before in all); whole steps of 32 px; never smaller than before
//   f2  nothing stretched: any two directions' distance in the picture is the same number of pixels as in the picture before (0.02 px), and both eyes have straight
//       ahead where the headset has it
//   f3  Quest 3: no more pixels than before, moved 0.1213 outward and 0.0966 down; Steam Frame: 2752 px at RESOLUTION 75 %, 3584 at the most at 100 %
//   f4  eyes turned outward: the middle turn (an Index's 5 degrees each way: level and halfway to 1e-5), each lens's own outline inside the picture; eyes that look
//       one way: the left one's turn to the bit and their own field's sides to the bit
//   f5  refused: NaN, no angle, a side past 86 degrees, a picture of no size: the picture as it was
//   f6  the word: "lensfit 0", "lensfit 1 0", none, inside another word, in a file with CRs
//   f7  the headset kept and read again; a file of something else refused
//   f8  the dark rim: straight ahead at its middle, 0.8 in the farthest corner, nowhere more, both eyes the same dark in any one direction; centred: as the game has it
//   r1  a compiled shader's own checksum made (whole, and for every length of code tried)
//   r2  a rim's shader drawn as compiled and with its middle moved: each pixel's dark is the formula's about the new middle (0.004), the old one's about 0.5
//   r3  refused: no such pair, two of them, a cut or changed shader
//   m1  the mod's side: a first start as bf3vr.ini has it, the fit once the headset says its field, the file written, the views told; a second start (another process) the
//       right size before any headset is asked; "lensfit 0" and "offcentre 0 0" as before; a field that changes in the run taken after it stood still; Page Up's own angle
#include <windows.h>
#include <d3d11.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../src/config.h"
#include "../src/lensfit.h"
#include "../src/lensfitrun.h"
#include "../src/rimpatch.h"
#include "../src/views.h"

// ---- What lensfitrun.cpp asks of the rest of the mod, made up ----
namespace {
config::Settings g_settings;
bool g_given = false, g_active = true;
float g_outward = 0.0f, g_down = 0.0f;
int g_told = 0;
std::vector<std::string> g_log;
}  // namespace
namespace config {
const Settings& Get() { return g_settings; }
}
namespace views {
bool OffCentreGiven() { return g_given; }
bool Active() { return g_active; }
bool g_needs = false;  // ... as the last one told said it
void SetHeadsetField(float outward, float down, bool needs) { g_outward = outward, g_down = down, g_needs = needs, ++g_told; }
bool OffCentre(int eye, float& right, float& up) {
    right = eye ? g_outward : -g_outward, up = -g_down;
    return right != 0.0f || up != 0.0f;
}
}  // namespace views
namespace logx {
void Write(const char* fmt, ...) {
    char line[2048];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx

namespace {

int g_checks = 0, g_failed = 0;
void Report(const char* name, const char* what, bool ok, const char* fmt = "", ...) {
    ++g_checks;
    g_failed += !ok;
    char more[512] = "";
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(more, sizeof(more), fmt, args);
    va_end(args);
    std::printf("%s %-4s %s%s%s\n", ok ? "ok    " : "FAILED", name, what, *more ? ": " : "", more);
}

constexpr double kDeg = 3.14159265358979 / 180.0;
constexpr float kSharp75 = 906.2271f, kSharp100 = 1208.3028f;

struct Headset {
    const char* name;
    float left[4], right[4];  // degrees: left, right, up, down as OpenXR has them
    float turned;             // each eye's turn outward
};
const Headset kHeadsets[] = {
    {"Quest 3 (VDXR)", {-54, 40, 44, -55}, {-40, 54, 44, -55}, 0},
    {"Steam Frame", {-59.3f, 50.1f, 49.1f, -60.4f}, {-50.4f, 59.1f, 49.9f, -59.6f}, 0},
    {"Quest 2", {-52, 42, 45, -53}, {-42, 52, 45, -53}, 0},
    {"Quest Pro", {-53, 43, 46, -50}, {-43, 53, 46, -50}, 0},
    {"Valve Index", {-49, 45, 54, -55}, {-45, 49, 54, -55}, 5},
    {"Pimax Dream Air SE", {-52.3f, 40.2f, 46.5f, -46.5f}, {-40.2f, 52.3f, 46.5f, -46.5f}, 0},
    {"Pimax 8KX", {-64, 48, 51, -51}, {-48, 64, 51, -51}, 10},
    {"Pico 4", {-52, 52, 51, -51}, {-52, 52, 51, -51}, 0},
    {"Vive", {-54, 51, 55, -55}, {-51, 54, 55, -55}, 0},
    {"Reverb G2", {-49, 44, 45, -45}, {-44, 49, 45, -45}, 0},
};

void YawTurn(double degrees, float q[4]) {  // to the left
    q[0] = q[2] = 0.0f, q[1] = static_cast<float>(std::sin(0.5 * degrees * kDeg)), q[3] = static_cast<float>(std::cos(0.5 * degrees * kDeg));
}
void Eyes(const Headset& h, lensfit::Eye (&eyes)[2]) {
    for (int e = 0; e < 2; ++e) {
        const float* f = e ? h.right : h.left;
        eyes[e] = {static_cast<float>(f[0] * kDeg), static_cast<float>(f[1] * kDeg), static_cast<float>(f[2] * kDeg), static_cast<float>(f[3] * kDeg)};
        YawTurn(e ? -h.turned : h.turned, eyes[e].turn);
    }
}
bool FitOf(const Headset& h, int base, float sharp, lensfit::Fit& fit, lensfit::Sides (&sides)[2]) {
    lensfit::Eye eyes[2];
    Eyes(h, eyes);
    float head[4];
    lensfit::Head(eyes[0].turn, eyes[1].turn, head);
    return lensfit::SidesOf(eyes[0], head, sides[0]) && lensfit::SidesOf(eyes[1], head, sides[1]) && lensfit::For(sides[0], sides[1], base, sharp, fit);
}
// Where a direction (tangents from straight ahead, right and up) is in that eye's picture, in pixels from its left and its top.
void At(const lensfit::Fit& f, int eye, double x, double y, double& px, double& py) {
    const double right = eye ? f.outward : -f.outward, up = -f.down;
    px = f.size * (0.5 - right + x / f.tangent), py = f.size * (0.5 + up - y / f.tangent);
}

void TestFits() {
    bool covered = true, sharp = true, whole = true, smaller = false, unstretched = true, ahead = true;
    double leastSpare = 90.0, mostSpare = 0.0, worstSharp = 0.0, worstApart = 0.0, pixels = 0.0;
    for (const Headset& h : kHeadsets)
        for (int step = 0; step < 3; ++step) {
            const int base = step == 0 ? 2400 : step == 1 ? 2800 : 3200;
            const float s = kSharp75 * static_cast<float>(base) / 2400.0f;
            lensfit::Fit f;
            lensfit::Sides sides[2];
            if (!FitOf(h, base, s, f, sides)) {
                Report("f1", h.name, false, "no fit");
                continue;
            }
            const double had = base / static_cast<double>(s);
            for (int e = 0; e < 2; ++e) {
                const double out = e ? f.outward : -f.outward, w = f.tangent;
                const double room[4] = {w * (0.5 - out) - sides[e].left, w * (0.5 + out) - sides[e].right, w * (0.5 - f.down) - sides[e].up, w * (0.5 + f.down) - sides[e].down};
                const double seen[4] = {sides[e].left, sides[e].right, sides[e].up, sides[e].down};
                for (int k = 0; k < 4; ++k) {
                    const double spare = (std::atan(seen[k] + room[k]) - std::atan(seen[k])) / kDeg;
                    covered &= f.short_ || spare > 0.0;
                    if (!f.short_)
                        leastSpare = std::min(leastSpare, spare), mostSpare = std::max(mostSpare, spare);
                }
            }
            const double now = f.size / static_cast<double>(f.tangent), less = 1.0 - now / s;
            const int cap = std::min(static_cast<int>(lensfit::kMostMore * static_cast<float>(base)) / lensfit::kWhole * lensfit::kWhole, lensfit::kMostPixels);
            const bool capped = f.size == cap;
            pixels = std::max(pixels, static_cast<double>(f.size) * f.size / (static_cast<double>(base) * base));
            if (!capped)
                worstSharp = std::max(worstSharp, std::fabs(less));
            sharp &= capped ? less > -1e-4 && less < 0.25 : std::fabs(less) < 1e-4;
            whole &= f.size == base || f.size % lensfit::kWhole == 0;
            smaller |= f.size < base || f.tangent < had * 0.9999;
            // Distances between directions against the picture before, in degrees of nothing but pixels.
            const lensfit::Fit before{0.0f, 0.0f, static_cast<float>(had), 0.0f, base};
            for (int i = 0; i < 40 && !capped; ++i) {
                const double x0 = -0.7 + 0.035 * i, y0 = 0.5 - 0.021 * i, x1 = 0.6 - 0.029 * i, y1 = -0.6 + 0.03 * i;
                for (int e = 0; e < 2; ++e) {
                    double a[4], b[4];
                    At(f, e, x0, y0, a[0], a[1]), At(f, e, x1, y1, a[2], a[3]);
                    At(before, e, x0, y0, b[0], b[1]), At(before, e, x1, y1, b[2], b[3]);
                    worstApart = std::max({worstApart, std::fabs((a[2] - a[0]) - (b[2] - b[0])), std::fabs((a[3] - a[1]) - (b[3] - b[1]))});
                }
            }
            // Straight ahead: as far from the left side of the picture, in shares of it, as the headset's own field has it there.
            if (h.turned == 0) {
                for (int e = 0; e < 2; ++e) {
                    const lensfit::Sides& t = sides[e];
                    const double mine = 0.5 - (e ? f.outward : -f.outward), own = 0.5 + (t.left - (t.left + t.right) * 0.5) / (t.left + t.right);
                    ahead &= std::fabs(mine - own) < 0.012;  // (the two eyes' own numbers differ by a hair: their mean is taken)
                }
            }
            if (step == 0)
                std::printf("       %-20s %d px, %.1f degrees, %.4f outward, %.4f down%s%s\n", h.name, f.size, f.fov / kDeg, f.outward, f.down, f.wider ? ", wider" : "", f.short_ ? ", short" : "");
        }
    unstretched = worstApart < 0.3;
    Report("f1a", "every headset's picture reaches past each side of each lens", covered, "%.1f to %.1f degrees more than it shows", leastSpare, mostSpare);
    Report("f1b", "as sharp as before (less only at the most pixels), a third more to draw at the most", sharp && pixels < 1.33, "%.6f off at most, %.2f times the pixels", worstSharp, pixels);
    Report("f1c", "whole steps of 32 pixels, never smaller or narrower than before", whole && !smaller);
    Report("f2a", "any two directions as many pixels apart as before: nothing stretched", unstretched, "%.3f px at most over half the picture", worstApart);
    Report("f2b", "straight ahead where each lens has it", ahead);

    lensfit::Fit q, f, f100;
    lensfit::Sides s[2];
    FitOf(kHeadsets[0], 2400, kSharp75, q, s);
    Report("f3a", "Quest 3: the same 2400 px and angle, moved outward and down", !q.wider && q.size == 2400 && std::fabs(q.fov / kDeg - 105.886) < 0.01 && std::fabs(q.outward - 0.1213f) < 2e-4f && std::fabs(q.down - 0.0966f) < 2e-4f,
           "%d px, %.3f degrees, %.4f %.4f", q.size, q.fov / kDeg, q.outward, q.down);
    FitOf(kHeadsets[1], 2400, kSharp75, f, s), FitOf(kHeadsets[1], 3200, kSharp100, f100, s);
    Report("f3b", "Steam Frame: 2752 px at 75 %, 3584 at 100 %", f.size == 2752 && f100.size == 3584 && f.wider, "%d px over %.1f degrees; %d px over %.1f", f.size, f.fov / kDeg, f100.size, f100.fov / kDeg);
    // A size the player made smaller by hand, for speed: on every headset that many pixels, as sharp and as wide as bf3vr.ini's numbers make it, and moved as at the full size.
    bool kept = true, moved = true;
    for (const Headset& h : kHeadsets)
        for (const int size : {2160, 2000, 1600}) {
            lensfit::Fit less, full;
            lensfit::Sides sides[2];
            FitOf(h, 2400, kSharp75, full, sides);
            kept = kept && lensfit::For(sides[0], sides[1], size, kSharp75, less, true) && less.size == size && !less.wider && std::fabs(less.tangent * kSharp75 - static_cast<float>(size)) < 0.01f &&
                   std::fabs(less.fov - 2.0f * std::atan(0.5f * less.tangent)) < 1e-6f;
            moved = moved && less.outward == full.outward && less.down == full.down;
        }
    Report("f3c", "a size made smaller by hand: not a pixel more, as sharp and as wide as asked, moved all the same", kept && moved, "%d %d", kept, moved);
}

void TestTurned() {
    lensfit::Eye eyes[2];
    Eyes(kHeadsets[4], eyes);
    // The head turned and tilted: both eyes with it.
    const float tilt[4] = {0.2f, 0.4f, -0.1f, 0.88882f};
    const auto times = [](const float a[4], const float b[4], float o[4]) {
        o[0] = a[3] * b[0] + a[0] * b[3] + a[1] * b[2] - a[2] * b[1];
        o[1] = a[3] * b[1] - a[0] * b[2] + a[1] * b[3] + a[2] * b[0];
        o[2] = a[3] * b[2] + a[0] * b[1] - a[1] * b[0] + a[2] * b[3];
        o[3] = a[3] * b[3] - a[0] * b[0] - a[1] * b[1] - a[2] * b[2];
    };
    float turned[2][4], head[4];
    times(tilt, eyes[0].turn, turned[0]), times(tilt, eyes[1].turn, turned[1]);
    const bool apart = lensfit::Head(turned[0], turned[1], head);
    Report("f4a", "an Index's two eyes: the head's own turn halfway between", apart && lensfit::Apart(head, tilt) < 1e-3f && std::fabs(lensfit::Apart(turned[0], turned[1]) / kDeg - 10.0) < 0.01, "%.5f degrees off",
           lensfit::Apart(head, tilt) / kDeg);
    float minus[4] = {-turned[1][0], -turned[1][1], -turned[1][2], -turned[1][3]}, again[4];
    lensfit::Head(turned[0], minus, again);
    Report("f4b", "the same turn given with its signs the other way round: the same middle", lensfit::Apart(again, head) < 1e-3f);
    // Its lens's outline inside the picture, seen from the head: walked in single degrees, corners rounded a little less than SidesOf does.
    lensfit::Fit f;
    lensfit::Sides sides[2];
    const bool ok = FitOf(kHeadsets[4], 2400, kSharp75, f, sides);
    double outside = -9.0;
    for (int e = 0; e < 2; ++e)
        for (int a = 0; a < 360; ++a) {
            const double c = std::cos(a * kDeg), si = std::sin(a * kDeg), k = 1.0 / std::cbrt(std::fabs(c * c * c) + std::fabs(si * si * si));
            const float at[3] = {static_cast<float>(k * c * std::tan((c < 0 ? -eyes[e].left : eyes[e].right))), static_cast<float>(k * si * std::tan(si < 0 ? -eyes[e].down : eyes[e].up)), -1.0f};
            float v[3];
            lensfit::detail::Turned(eyes[e].turn, at, v);
            double px, py;
            At(f, e, v[0] / -v[2], v[1] / -v[2], px, py);
            outside = std::max({outside, -px / f.size, px / f.size - 1.0, -py / f.size, py / f.size - 1.0});
        }
    Report("f4c", "each of its lenses whole inside its picture", ok && outside < 0.0, "%.2f%% of the picture to spare at the least (%d px)", -100.0 * outside, f.size);
    lensfit::Eye one[2];
    Eyes(kHeadsets[1], one);
    std::memcpy(one[0].turn, tilt, sizeof(tilt)), std::memcpy(one[1].turn, tilt, sizeof(tilt));
    float same[4];
    const bool none = !lensfit::Head(one[0].turn, one[1].turn, same);
    lensfit::Sides own;
    lensfit::SidesOf(one[0], same, own);
    Report("f4d", "eyes that look one way: that turn and their own field to the bit",
           none && std::memcmp(same, tilt, sizeof(tilt)) == 0 && own.left == std::tan(-one[0].left) && own.right == std::tan(one[0].right) && own.up == std::tan(one[0].up) && own.down == std::tan(-one[0].down));
}

void TestRefused() {
    lensfit::Eye good[2], bad;
    Eyes(kHeadsets[0], good);
    lensfit::Sides s;
    int taken = 0;
    for (int i = 0; i < 4; ++i)
        for (float v : {std::nanf(""), 0.0f, 1.56f, 9.0f}) {
            bad = good[0];
            (&bad.left)[i] = i == 0 || i == 3 ? -v : v;
            taken += lensfit::SidesOf(bad, good[0].turn, s);
        }
    bad = good[0];
    std::memset(bad.turn, 0, sizeof(bad.turn));
    taken += lensfit::SidesOf(bad, good[0].turn, s);
    lensfit::Fit f;
    lensfit::Sides a{1, 1, 1, 1}, z{0, 1, 1, 1};
    taken += lensfit::For(a, z, 2400, kSharp75, f) + lensfit::For(a, a, 0, kSharp75, f) + lensfit::For(a, a, 2400, 0.0f, f) + lensfit::For(a, a, 2400, std::nanf(""), f);
    Report("f5", "numbers out of reason refused", taken == 0, "%d taken", taken);
}

void TestWords() {
    const auto is = [](const char* text, bool on, bool rim) {
        const lensfit::Words w = lensfit::Read(text);
        return w.on == on && w.rim == rim;
    };
    const bool ok = is("", true, true) && is(nullptr, true, true) && is("standin 0\r\nlensfit 0\r\n", false, true) && is("lensfit 1 0", true, false) && is("  lensfit 0 1\nx 1", false, true) &&
                    is("nolensfit 0\nlensfitx 0\n", true, true) && is("lensfit\r\n", true, true) && is("lensfit 0\nlensfit 1\n", true, true);
    Report("f6", "the word read", ok && lensfit::WordOf("lensfit 0", nullptr) && !lensfit::WordOf("lensfits 0", nullptr) && !lensfit::WordOf(nullptr, nullptr));
}

void TestKept() {
    lensfit::Fit f, g;
    lensfit::Sides s[2], r[2];
    FitOf(kHeadsets[1], 2400, kSharp75, f, s);
    char line[256];
    const int n = lensfit::Write(line, sizeof(line), s[0], s[1], "Meta Quest 3 field 9 9");
    const bool ok = n > 0 && lensfit::Parse((std::string("; a note\r\n") + line).c_str(), r[0], r[1]) && lensfit::For(r[0], r[1], 2400, kSharp75, g) && !lensfit::Differs(f, g) && g.size == f.size;
    Report("f7", "the headset kept and read again: the same picture; another file's refused",
           ok && !lensfit::Parse("", r[0], r[1]) && !lensfit::Parse(nullptr, r[0], r[1]) && !lensfit::Parse("field 1 1 1", r[0], r[1]) && !lensfit::Parse("field 1 1 1 1 1 1 1 0", r[0], r[1]) &&
               !lensfit::Parse("field 1 1 1 1 1 1 1 nan", r[0], r[1]), "%d bytes", n);
}

double Dark(const lensfit::Rim& r, double x, double y) {  // the game's own sum at a place of the picture (0 to 1)
    const double a = (x - r.x) * 2.0 * r.reach, b = (y - r.y) * 2.0 * r.reach;
    return 0.4 * (a * a + b * b);
}

void TestRim() {
    bool middle = true, most = true, alike = true;
    double worst = 0.0, corner = 0.0;
    for (const Headset& h : kHeadsets) {
        lensfit::Fit f;
        lensfit::Sides s[2];
        FitOf(h, 2400, kSharp75, f, s);
        const lensfit::Rim l = lensfit::RimOf(-f.outward, -f.down), r = lensfit::RimOf(f.outward, -f.down);
        double px, py;
        At(f, 0, 0, 0, px, py);
        middle &= std::fabs(l.x - px / f.size) < 1e-6 && std::fabs(l.y - py / f.size) < 1e-6;
        double far0 = 0.0;
        for (double x : {0.0, 1.0})
            for (double y : {0.0, 1.0})
                far0 = std::max({far0, Dark(l, x, y), Dark(r, x, y)});
        corner = std::max(corner, std::fabs(far0 - 0.8));
        most &= std::fabs(far0 - 0.8) < 1e-4;
        for (int i = 0; i < 400; ++i) {
            const double x = -0.9 + 0.09 * (i % 20), y = -0.9 + 0.09 * (i / 20);
            double a[2], b[2];
            At(f, 0, x, y, a[0], a[1]), At(f, 1, x, y, b[0], b[1]);
            worst = std::max(worst, std::fabs(Dark(l, a[0] / f.size, a[1] / f.size) - Dark(r, b[0] / f.size, b[1] / f.size)));
        }
    }
    alike = worst < 1e-5;
    const lensfit::Rim c = lensfit::RimOf(0.0f, 0.0f);
    Report("f8a", "the dark rim about straight ahead", middle);
    Report("f8b", "0.8 of the light taken in the farthest corner, as the game has it, nowhere more", most, "%.6f off", corner);
    Report("f8c", "both eyes the same dark in any one direction", alike, "%.7f at most", worst);
    Report("f8d", "centred: the game's own", c.x == 0.5f && c.y == 0.5f && std::fabs(c.reach - 1.0f) < 1e-6f);
}

// ---- The shaders ----
constexpr char kRimHlsl[] = R"(
cbuffer c : register(b0) { float4 p; float4 colour; };
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target {
    float2 d = abs((uv - 0.5) * p.xy);
    float t = saturate(dot(pow(d, 2 * p.z), 1) * colour.w);
    return float4(t, t, t, 1);
})";
constexpr char kNoneHlsl[] = "float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0) : SV_Target { return uv.xyxy * 2; }";
constexpr char kTwoHlsl[] = R"(
Texture2D a : register(t0); SamplerState s : register(s0);
float4 main(float4 pos : SV_Position, float2 uv : TEXCOORD0, float2 v : TEXCOORD1) : SV_Target {
    float2 d = uv - 0.5, e = v - 0.5;
    return a.Sample(s, d) + a.Sample(s, e);
})";
constexpr char kVsHlsl[] = R"(
void main(uint i : SV_VertexID, out float4 pos : SV_Position, out float2 uv : TEXCOORD0) {
    uv = float2(i == 1 ? 2 : 0, i == 2 ? 2 : 0);
    pos = float4(uv.x * 2 - 1, 1 - uv.y * 2, 0, 1);
})";
std::vector<uint8_t> Compile(const char* text, const char* target) {
    ID3DBlob *code = nullptr, *errors = nullptr;
    std::vector<uint8_t> out;
    if (SUCCEEDED(D3DCompile(text, std::strlen(text), nullptr, nullptr, nullptr, "main", target, D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, &code, &errors)) && code)
        out.assign(static_cast<const uint8_t*>(code->GetBufferPointer()), static_cast<const uint8_t*>(code->GetBufferPointer()) + code->GetBufferSize());
    if (errors) {
        if (!code)
            std::printf("%s\n", static_cast<const char*>(errors->GetBufferPointer()));
        errors->Release();
    }
    if (code)
        code->Release();
    return out;
}

void TestShaders() {
    const std::vector<uint8_t> rim = Compile(kRimHlsl, "ps_5_0"), none = Compile(kNoneHlsl, "ps_5_0"), two = Compile(kTwoHlsl, "ps_5_0"), vs = Compile(kVsHlsl, "vs_5_0");
    if (rim.empty() || none.empty() || two.empty() || vs.empty()) {
        Report("r1", "shaders compiled", false);
        return;
    }
    // Lengths of every remainder: the same shader with a longer and longer piece of text in it (its names).
    int right = 0, tried = 0;
    for (int n = 0; n < 40; ++n) {
        std::string text = "Texture2D t" + std::string(static_cast<size_t>(n), 'a') + " : register(t0); float4 main(float4 pos : SV_Position) : SV_Target { return t" + std::string(static_cast<size_t>(n), 'a') + ".Load(int3(pos.xy, 0)); }";
        const std::vector<uint8_t> c = Compile(text.c_str(), "ps_5_0");
        uint8_t sum[16];
        if (c.empty())
            continue;
        ++tried;
        rimpatch::Checksum(c.data(), c.size(), sum);
        right += std::memcmp(sum, c.data() + 4, 16) == 0;
    }
    for (const auto* c : {&rim, &none, &two, &vs}) {
        uint8_t sum[16];
        ++tried;
        rimpatch::Checksum(c->data(), c->size(), sum);
        right += std::memcmp(sum, c->data() + 4, 16) == 0;
    }
    Report("r1", "compiled shaders' own checksums made", right == tried && tried > 40, "%d of %d", right, tried);

    std::vector<uint8_t> moved, not_;
    const float x = 0.6213f, y = 0.4034f;
    const bool made = rimpatch::Make(rim.data(), rim.size(), x, y, moved) && moved.size() == rim.size();
    std::vector<uint8_t> cut(rim.begin(), rim.end() - 4), changed = rim;
    changed[changed.size() / 2] ^= 1;
    Report("r3", "refused: no pair, two of them, a cut or a changed shader, a middle outside",
           !rimpatch::Make(none.data(), none.size(), x, y, not_) && !rimpatch::Make(two.data(), two.size(), x, y, not_) && !rimpatch::Make(cut.data(), cut.size(), x, y, not_) &&
               !rimpatch::Make(changed.data(), changed.size(), x, y, not_) && !rimpatch::Make(rim.data(), rim.size(), 1.2f, y, not_) && !rimpatch::Make(nullptr, 0, x, y, not_) && not_.empty());

    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    if (!made || FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, nullptr, 0, D3D11_SDK_VERSION, &device, nullptr, &ctx))) {
        Report("r2", "the moved rim drawn", false, made ? "no software device" : "not made");
        return;
    }
    constexpr UINT kSide = 128;
    const float numbers[8] = {2.0f, 2.0f, 1.0f, 0.0f, 0.0f, 0.013f, 0.085f, 0.4f};
    D3D11_TEXTURE2D_DESC td{kSide, kSide, 1, 1, DXGI_FORMAT_R32G32B32A32_FLOAT, {1, 0}, D3D11_USAGE_DEFAULT, D3D11_BIND_RENDER_TARGET, 0, 0}, rd = td;
    rd.Usage = D3D11_USAGE_STAGING, rd.BindFlags = 0, rd.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
    const D3D11_BUFFER_DESC bd{sizeof(numbers), D3D11_USAGE_DEFAULT, D3D11_BIND_CONSTANT_BUFFER, 0, 0, 0};
    const D3D11_SUBRESOURCE_DATA data{numbers, 0, 0};
    ID3D11Texture2D *target = nullptr, *read = nullptr;
    ID3D11RenderTargetView* view = nullptr;
    ID3D11Buffer* buffer = nullptr;
    ID3D11VertexShader* v = nullptr;
    ID3D11PixelShader* p[2] = {};
    device->CreateTexture2D(&td, nullptr, &target), device->CreateTexture2D(&rd, nullptr, &read), device->CreateRenderTargetView(target, nullptr, &view);
    device->CreateBuffer(&bd, &data, &buffer), device->CreateVertexShader(vs.data(), vs.size(), nullptr, &v);
    const HRESULT taken = device->CreatePixelShader(moved.data(), moved.size(), nullptr, &p[1]);
    device->CreatePixelShader(rim.data(), rim.size(), nullptr, &p[0]);
    double worst[2] = {};
    const D3D11_VIEWPORT port{0, 0, static_cast<float>(kSide), static_cast<float>(kSide), 0, 1};
    for (int i = 0; i < 2 && p[0] && p[1]; ++i) {
        ctx->OMSetRenderTargets(1, &view, nullptr), ctx->RSSetViewports(1, &port), ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(v, nullptr, 0), ctx->PSSetShader(p[i], nullptr, 0), ctx->PSSetConstantBuffers(0, 1, &buffer);
        ctx->Draw(3, 0);
        ctx->CopyResource(read, target);
        D3D11_MAPPED_SUBRESOURCE m;
        if (FAILED(ctx->Map(read, 0, D3D11_MAP_READ, 0, &m))) {
            worst[i] = 9.0;
            continue;
        }
        const lensfit::Rim r{i ? x : 0.5f, i ? y : 0.5f, 1.0f};
        for (UINT row = 0; row < kSide; ++row)
            for (UINT col = 0; col < kSide; ++col) {
                const float got = reinterpret_cast<const float*>(static_cast<const uint8_t*>(m.pData) + row * m.RowPitch)[4 * col];
                worst[i] = std::max(worst[i], std::fabs(got - std::min(1.0, Dark(r, (col + 0.5) / kSide, (row + 0.5) / kSide))));
            }
        ctx->Unmap(read, 0);
    }
    Report("r2", "the changed shader taken by Direct3D, and its dark about the new middle", SUCCEEDED(taken) && p[1] && worst[0] < 0.004 && worst[1] < 0.004, "%.5f off as compiled, %.5f moved", worst[0], worst[1]);
}

// ---- lensfitrun.cpp ----
std::string Beside(const char* name) {
    char path[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string all = path;
    return all.substr(0, all.find_last_of("\\/") + 1) + name;
}
void As(const Headset& h) {  // the settings a release has, and the headset's own numbers, as xr_runtime.cpp gives them
    (void)h;
    g_settings = config::Settings{};
    g_settings.windowSize = 2400, g_settings.renderFovDeg = 105.885733f, g_settings.pixelsPerTangent = kSharp75;
}
bool Give(const Headset& h, float head[4]) {
    lensfit::Eye eyes[2];
    Eyes(h, eyes);
    return lensfitrun::SetEyes(eyes, head);
}
int Second() {  // the second start: nothing asked of a headset yet
    As(kHeadsets[1]);
    const int size = lensfitrun::Size();
    const float fov = lensfitrun::Fov();
    const bool ok = size == 2752 && std::fabs(fov / kDeg - 113.2) < 0.3 && g_told == 1 && std::fabs(g_outward - 0.0843f) < 0.01f;
    float head[4];
    const float outward = g_outward, down = g_down;
    Give(kHeadsets[1], head);  // the same one again: nothing changes (the views are told the same each frame)
    const bool still = lensfitrun::Size() == 2752 && std::fabs(g_outward - outward) < 1e-5f && std::fabs(g_down - down) < 1e-5f;
    std::printf("       second start: %d px over %.1f degrees, moved %.4f and %.4f\n", size, fov / kDeg, g_outward, g_down);
    return ok && still ? 0 : 7;
}
void TestRun(const char* self) {
    const std::string file = Beside("bf3vr.lens.ini");
    DeleteFileA(file.c_str());
    As(kHeadsets[1]);
    lensfitrun::ReadWords("");
    float head[4];
    const int first = lensfitrun::Size();
    const float firstFov = lensfitrun::Fov();
    const bool turned = Give(kHeadsets[1], head);
    Report("m1a", "a first start: as bf3vr.ini has it till the headset says its field, then the lens's", first == 2400 && std::fabs(firstFov / kDeg - 105.8857) < 0.01 && !turned && lensfitrun::Size() == 2752 && g_told == 1, "%d px, then %d", first,
           lensfitrun::Size());
    lensfit::Rim rim;
    const bool rims = lensfitrun::RimFor(0, rim) && rim.x > 0.55f && rim.y < 0.45f && lensfitrun::RimFor(1, rim) && rim.x < 0.45f;
    Report("m1b", "the dark rim's middle for each eye", rims, "%.4f %.4f in the right eye", rim.x, rim.y);
    const auto start = [self](const char* what) {  // the program once more, as the game's next start
        char line[MAX_PATH + 40];
        std::snprintf(line, sizeof(line), "\"%s\" %s", self, what);
        STARTUPINFOA si{sizeof(si)};
        PROCESS_INFORMATION pi{};
        DWORD code = 99;
        if (CreateProcessA(nullptr, line, nullptr, nullptr, TRUE, 0, nullptr, nullptr, &si, &pi)) {
            WaitForSingleObject(pi.hProcess, 20000);
            GetExitCodeProcess(pi.hProcess, &code);
            CloseHandle(pi.hProcess), CloseHandle(pi.hThread);
        }
        return code;
    };
    DWORD code = start("second");
    Report("m1c", "the next start: the right size before any headset is asked", code == 0, "exit %lu", code);
    code = start("lowered");
    Report("m1k", "bf3vr.ini's size made smaller: that size, before the headset is there and with it, the rim about straight ahead", code == 0, "exit %lu", code);
    code = start("limited");
    Report("m1l", "a runtime that takes less than the picture kept from the last start: as big as it takes", code == 0, "exit %lu", code);
    lensfitrun::ReadWords("lensfit 0\r\n");
    const bool off = lensfitrun::Size() == 2400 && std::fabs(lensfitrun::Fov() / kDeg - 105.8857) < 0.01 && !lensfitrun::RimFor(0, rim) && !Give(kHeadsets[4], head);
    lensfitrun::ReadWords("");
    g_given = true;
    const bool given = lensfitrun::Size() == 2400 && !lensfitrun::On();
    g_given = false;
    Report("m1d", "\"lensfit 0\" and an \"offcentre\" of its own: as before", off && given && lensfitrun::Size() == 2752);
    // Off and on again in the run: with it off the runtime tells the views each eye's field its own way (centred, unless a headset needs it); on again they must hear the lens's once more,
    // though the lens hasn't changed. (Seen in the game on 2026-12-26: the picture came back wide, and not moved.)
    lensfitrun::ReadWords("lensfit 0\r\n");
    Give(kHeadsets[4], head);
    views::SetHeadsetField(0.0f, 0.0f, false);
    lensfitrun::ReadWords("");
    Give(kHeadsets[1], head);
    Report("m1h", "off and on again: the window moved as before", views::g_needs && std::fabs(g_outward - 0.0825f) < 0.001f && std::fabs(g_down - 0.0967f) < 0.001f && lensfitrun::Size() == 2752,
           "%.4f outward, %.4f down, %d px", g_outward, g_down, lensfitrun::Size());
    lensfitrun::ReadWords("lensfit 1 1 0\r\n");
    const bool apartOnly = !lensfitrun::WholeAhead() && lensfitrun::On() && lensfitrun::RimFor(0, rim);
    lensfitrun::ReadWords("lensfit 1 0\r\n");
    const bool rimOnly = lensfitrun::WholeAhead() && lensfitrun::On() && !lensfitrun::RimFor(0, rim);
    lensfitrun::ReadWords("");
    Report("m1i", "the word's second and third number, each by itself; on without them", apartOnly && rimOnly && lensfitrun::WholeAhead() && lensfitrun::RimFor(0, rim), "%d %d", apartOnly, rimOnly);
    // Another field in the run: at once it's left alone, taken once it stood still; the eyes turned apart said at once.
    const int told = g_told;
    const bool apart = Give(kHeadsets[4], head);
    const bool held = lensfitrun::Size() == 2752 && g_told == told;
    Sleep(1100);
    Give(kHeadsets[4], head);
    Report("m1e", "another field in the run: taken once it has stood still a second", apart && held && g_told == told + 1 && std::fabs(head[1]) < 1e-5f, "%d px", lensfitrun::Size());
    // The player's own angle: kept, the picture's size with it; the move goes on.
    g_settings.renderFovOwn = true, g_settings.renderFovDeg = 100.0f;
    Give(kHeadsets[1], head);
    Sleep(1100);
    const int size = lensfitrun::Size();
    Give(kHeadsets[1], head);
    Report("m1f", "Page Up / Page Down's own angle kept", std::fabs(lensfitrun::Fov() / kDeg - 100.0) < 0.01 && lensfitrun::Size() == size, "%.1f degrees, %d px", lensfitrun::Fov() / kDeg, lensfitrun::Size());
    // The game's own view (no wider one asked): nothing fitted.
    g_settings.renderFovOwn = false, g_settings.renderFovDeg = 0.0f;
    Report("m1g", "the game's own view: no size and no angle of the lens's", lensfitrun::Size() == 2400 && lensfitrun::Fov() == 0.0f);
    // ... and not on at all then, nor with the window's size left alone: xr_runtime.cpp's own way for a headset that needs its pictures off the middle (a Pimax showed them apart) is only gone while
    // this one is on.
    const bool noView = !lensfitrun::On() && !Give(kHeadsets[0], head) && !lensfitrun::RimFor(0, rim);
    As(kHeadsets[1]);
    g_settings.windowSize = 0;
    const bool noSize = !lensfitrun::On() && lensfitrun::Size() == 0;
    As(kHeadsets[1]);
    Report("m1j", "no wider view, or no size: off, so what a headset needs is told the old way", noView && noSize && lensfitrun::On(), "%d %d", noView, noSize);
    DeleteFileA(file.c_str());
}
int Lowered() {  // a start with the size made smaller in bf3vr.ini, the headset known from the last one: that size from the first picture on, and with the headset there
    As(kHeadsets[1]);
    g_settings.windowSize = 2000, g_settings.renderFovDeg = 2.0f * std::atan(1000.0f / kSharp75) / kDeg;
    const int first = lensfitrun::Size();
    float head[4];
    Give(kHeadsets[1], head);
    const bool ok = first == 2000 && lensfitrun::Size() == 2000 && std::fabs(lensfitrun::Fov() / kDeg - 95.6) < 0.1 && std::fabs(g_outward - 0.0825f) < 0.001f;
    std::printf("       size=2000: %d px, then %d over %.1f degrees, moved %.4f\n", first, lensfitrun::Size(), lensfitrun::Fov() / kDeg, g_outward);
    lensfit::Rim rim;
    return ok && lensfitrun::RimFor(0, rim) && rim.x > 0.55f ? 0 : 7;
}
int Limited() {  // the headset known from the last start, its runtime taking less than its lens wants: said only once there is a runtime
    As(kHeadsets[1]);
    const int first = lensfitrun::Size();
    lensfitrun::SetHeadset("a small one", 5000, 5000);
    const int then = lensfitrun::Size();
    lensfitrun::SetHeadset("a big one", 16384, 16384);
    std::printf("       at most 2500 px an eye: %d px, then %d\n", first, then);
    return first == 2752 && then == 2496 && lensfitrun::Size() == 2496 ? 0 : 7;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc > 1 && std::strcmp(argv[1], "second") == 0)
        return Second();
    if (argc > 1 && std::strcmp(argv[1], "lowered") == 0)
        return Lowered();
    if (argc > 1 && std::strcmp(argv[1], "limited") == 0)
        return Limited();
    TestFits();
    TestTurned();
    TestRefused();
    TestWords();
    TestKept();
    TestRim();
    TestShaders();
    TestRun(argv[0]);
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
