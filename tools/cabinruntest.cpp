// The tank's cabin in the running game (docs/research/tank-cabin.md, "In the running game"), without the game.
// The sums of src/cabinways.h, held against the rules they are for:
//   W  weapon.txt's words: what stands without a line, their borders, no other word of the tank's taken      L  the two levels, by a sub-level's name
//   H  the head's share the game's cameras get      R  a camera turned up after the gun, and the turn the headset is told for it
//   P  how each picture was drawn, by its pose's number      K  the tank's rock as its cannon fires
// And src/cabinrun.cpp whole, with the rules, the hands, the steel and the drawing as the mod has them, round a made-up game that paints here what its cameras
// would have seen: a sky, a ground, and a mark where the gun points.
//   F  the full view: not a pixel and not a control of it touched      O  the way out: the mark stays where the full view had it
//   S  in the seat: the mark in the monitor's middle for both eyes, wherever the head looks and the gun points; the controls handed on; the rock
//   E  a pause, a scene, a picture of another size, the word at 0 with nothing kept back, begun and cut short and begun again
// The second part needs the cabin's file (the first argument, CABIN_FILE or build\cabin\*.bin; SKIP without) and a graphics card or Windows' software device.
// Usage: cabinruntest [cabin.bin] [talk] [pictures <folder>]; the exit code is 1 if a check failed.
#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>
#include <string>
#include <vector>

#include "../src/cabinfile.h"
#include "../src/cabinmake.h"
#include "../src/cabinmap.h"
#include "../src/cabinown.h"
#include "../src/cabinplaces.h"
#include "../src/cabinrun.h"
#include "../src/cabinways.h"
#include "../src/crewseats.h"
#include "../src/tankcontrols.h"

// ---- The made-up game: what cabinrun.cpp asks of the rest of the mod.
namespace test {
std::vector<uint8_t> g_file;
std::atomic<int> g_made{0};       // times the file was asked for
std::atomic<bool> g_slow{false};  // it takes a while, and is given up when asked to
unsigned g_soldier = 1;
bool g_there = false, g_dead = false, g_paused = false, g_talk = false;
float g_life = -1.0f, g_place[3] = {}, g_ahead[3] = {};
int g_buzzes = 0, g_marks = 0;
std::mutex g_lock;
std::vector<std::string> g_log;
void Say(const char* before, const char* format, va_list args) {
    char text[1200];
    std::vsnprintf(text, sizeof(text), format, args);
    const std::lock_guard<std::mutex> hold(g_lock);
    g_log.push_back(std::string(before) + text);
    if (g_talk)
        std::printf("    %s%s\n", before, text);
}
bool Said(const char* what) {
    const std::lock_guard<std::mutex> hold(g_lock);
    for (const std::string& l : g_log)
        if (l.find(what) != std::string::npos)
            return true;
    return false;
}
void Forget() {
    const std::lock_guard<std::mutex> hold(g_lock);
    g_log.clear();
}
}  // namespace test
namespace logx {
void Write(const char* format, ...) {
    va_list args;
    va_start(args, format);
    test::Say("", format, args);
    va_end(args);
}
}  // namespace logx
namespace launchreport {
void Line(const char* format, ...) {
    va_list args;
    va_start(args, format);
    test::Say("LAUNCH: ", format, args);
    va_end(args);
}
}  // namespace launchreport
namespace camera {
bool SafeRead(uintptr_t, void*, size_t) { return false; }
}
namespace god {
uintptr_t PlayerClientSoldier() { return test::g_there ? 0x1000 : 0; }
bool PlayerDead() { return test::g_dead; }
unsigned SoldierSerial() { return test::g_soldier; }
}  // namespace god
namespace input {
void Buzz(int, float, float, float) { ++test::g_buzzes; }
}
namespace skin {
bool GamePaused() { return test::g_paused; }
}
namespace tankrun {
std::atomic<bool> g_driving{false};
}
namespace crewrun {
std::atomic<int> g_seat{0};
std::atomic<bool> g_waits{false};
}  // namespace crewrun
namespace hands {
void LeftLineUp(float (&out)[12]) {  // (the mod's built-in one: hands.cpp)
    constexpr float kIt[12] = {-0.65114f, -0.68371f, -0.32949f, 1.15898f, -0.54118f, 0.72265f, -0.43004f, -0.39106f, 0.53211f, -0.10169f, -0.84054f, 0.02741f};
    std::memcpy(out, kIt, sizeof(out));
}
}  // namespace hands
namespace cabinmake {
std::vector<uint8_t> Get(const Setup& setup) {
    ++test::g_made;
    for (int i = 0; test::g_slow && i < 200; ++i) {
        if (setup.stop())
            return {};
        Sleep(10);
    }
    return test::g_file;
}
}  // namespace cabinmake
namespace cabinmap {
int Blips(const float* own, const float* ahead, cabin::Blip* out, int most) {
    std::copy_n(own, 3, test::g_place), std::copy_n(ahead, 3, test::g_ahead);
    ++test::g_marks;
    if (most > 0)
        out[0] = {40.0f, 90.0f, 0.5f, cabin::Blip::kEnemy, true};
    return most > 0 ? 1 : 0;
}
bool OwnLife(float& share) { return test::g_life >= 0.0f ? (share = test::g_life, true) : false; }
}  // namespace cabinmap

namespace {

using cabin::Pose;
using cabin::Q4;
using cabin::V3;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    ++g_checks;
    if (good) {
        std::printf("ok %s\n", name);
        return true;
    }
    ++g_failed;
    char text[700];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    std::printf("FAIL %s: %s\n", name, text);
    return false;
}

// ---- Turns, the test's own: a rotation as three rows, a thing's axes into the room's.
constexpr float kPi = 3.14159265f, kDegree = kPi / 180.0f;
struct M3 {
    float m[3][3];
};
M3 Of(const Q4& q) {
    const float x = q.x, y = q.y, z = q.z, w = q.w;
    return {{{1 - 2 * (y * y + z * z), 2 * (x * y - w * z), 2 * (x * z + w * y)},
             {2 * (x * y + w * z), 1 - 2 * (x * x + z * z), 2 * (y * z - w * x)},
             {2 * (x * z - w * y), 2 * (y * z + w * x), 1 - 2 * (x * x + y * y)}}};
}
V3 On(const M3& r, const V3& v) {
    const auto row = [&](int i) { return r.m[i][0] * v.x + r.m[i][1] * v.y + r.m[i][2] * v.z; };
    return {row(0), row(1), row(2)};
}
V3 Off(const M3& r, const V3& v) {  // the other way
    const auto column = [&](int i) { return r.m[0][i] * v.x + r.m[1][i] * v.y + r.m[2][i] * v.z; };
    return {column(0), column(1), column(2)};
}
Q4 Head(float right, float up) {  // degrees: about the upright first, then about his own right
    const float a = -0.5f * right * kDegree, b = 0.5f * up * kDegree;
    const float sa = std::sin(a), ca = std::cos(a), sb = std::sin(b), cb = std::cos(b);
    return {ca * sb, sa * cb, -sa * sb, ca * cb};
}
float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
float Apart(const V3& a, const V3& b) { return std::sqrt((a.x - b.x) * (a.x - b.x) + (a.y - b.y) * (a.y - b.y) + (a.z - b.z) * (a.z - b.z)); }
V3 Ahead(const Q4& q) { return On(Of(q), {0.0f, 0.0f, -1.0f}); }
float RightOf(const V3& ahead) { return std::atan2(ahead.x, -ahead.z) / kDegree; }

// ------------------------------------------------------------------ the sums ------------------------------------------------------------------

void WordsOf() {
    using cabinways::ReadWord;
    using cabinways::Words;
    const auto read = [](std::initializer_list<const char*> lines, int& taken) {
        Words w;
        taken = 0;
        for (const char* l : lines)
            taken += ReadWord(l, w);
        return w;
    };
    int n = 0;
    Words w = read({}, n);
    Check(w.on && !w.log && w.test == 0 && w.motion == -1, "W1 without a line: on, no lines a second, nothing by itself, the sticks as the panel has them");
    w = read({"tankcabin 0", "tankcabinlog 1", "tankcabintest 1", "tankmotion 1"}, n);
    Check(n == 4 && !w.on && w.log && w.test == 1 && w.motion == 1, "W2 each with its number", "%d taken, on %d log %d test %d motion %d", n, w.on, w.log, w.test, w.motion);
    w = read({"tankmotion 0", "tankcabintest 2", "tankcabin 1"}, n);
    Check(n == 3 && w.on && w.test == 2 && w.motion == 0, "W3 the others", "%d taken, test %d motion %d", n, w.test, w.motion);
    w = read({"tankcabintest 9"}, n);
    const int high = w.test;
    w = read({"tankcabintest -3"}, n);
    Check(high >= 0 && high <= 2 && w.test >= 0 && w.test <= 2, "W4 a number past the ends stays within them", "%d and %d", high, w.test);
    w = read({"tankcabinx 0", "tank 0", "tanksteer 0", "tanklog 1", "tankzoom 0", "xtankcabin 0", "", "cabin 0", "tankcabinlogs 1", "tankseat 0"}, n);
    Check(n == 0 && w.on && !w.log, "W5 no other word taken", "%d taken", n);
    Check(!ReadWord(nullptr, w), "W6 no line at all");
    {   // The tank's own movement: how it leans, and how it rocks him.
        const float a = std::sin(0.1745f), b = std::cos(0.1745f);
        const float level[3] = {0, 1, 0}, nose[3] = {0, b, a}, side[3] = {a, b, 0}, over[3] = {0, -1, 0};
        const auto front = [](const float* up) { return cabinways::Turn(cabinways::TiltOf(up), {0, 0, -1}).y; };
        const auto right = [](const float* up) { return cabinways::Turn(cabinways::TiltOf(up), {1, 0, 0}).y; };
        Check(std::fabs(front(nose) - a) < 1e-4f && std::fabs(right(nose)) < 1e-5f && std::fabs(right(side) + a) < 1e-4f && std::fabs(front(side)) < 1e-5f && front(level) == 0.0f &&
                  right(level) == 0.0f && front(over) == 0.0f,
              "R1 the cabin leans as the tank: its nose up, its right side down, nothing on the level or upside down");
        {
            float before = 0.0f;
            bool goes = true;
            for (int i = 1; i <= 80; ++i) {
                const float t = i * kDegree, shown = cabinways::LeanShown(t);
                goes &= shown > before && shown <= 20.0f * kDegree && shown <= t + 1e-6f && (i > 10 || std::fabs(shown - t) < 1e-6f), before = shown;
            }
            const float steep[3] = {0, std::cos(35.0f * kDegree), std::sin(35.0f * kDegree)};
            const float front = std::asin(cabinways::Turn(cabinways::LeanOf(steep), {0, 0, -1}).y) / kDegree;
            Check(goes && front > 18.0f && front < 20.0f, "R3 one to one up to 10 degrees, on steep ground never over 20", "%.1f of 35", front);
        }
        cabinways::Sway s;
        float most[7] = {}, slid = 0.0f;
        double clock = 0.0;
        for (int i = 0; i < 72 * 24; ++i) {
            // Steady; a bump at 4 s; the brake at 8 s; elsewhere at 12 s; the turret turns from 16 s; a shot throws the standing tank at 20 s. The clock is uneven all along.
            const float t = i / 72.0f, turned = t < 16.0f ? 0.0f : std::min(t - 16.0f, 2.0f) * 0.84f;
            const auto along = [](float at) { return at < 8.0f ? 14.0f * at : at < 10.0f ? 112.0f + 14.0f * (at - 8.0f) - 3.5f * (at - 8.0f) * (at - 8.0f) : 126.0f; };
            const auto high = [](float at) { return at < 4.0f ? 0.0f : at < 4.1f ? 1.2f * (at - 4.0f) : 0.12f; };
            const float jump = t < 12.0f ? 0.0f : 400.0f, shot = t < 20.0f ? 0.0f : 0.15f * std::exp(-(t - 20.0f) / 0.2f) * std::sin((t - 20.0f) * 12.0f);
            cabinways::Rock r;
            r.known = true;
            r.level[0][0] = std::cos(turned), r.level[0][2] = std::sin(turned), r.level[2][0] = -std::sin(turned), r.level[2][2] = std::cos(turned);
            r.hull[0] = jump, r.hull[1] = high(t), r.hull[2] = shot - along(t);
            for (int k = 0; k < 3; ++k)
                r.eye[k] = r.hull[k] + 0.6f * r.level[0][k] + 1.4f * (k == 1) - 0.7f * r.level[2][k];
            const double now = i / 72.0 + 0.004 * std::sin(i * 2.4) * (i % 3 ? 1.0 : 0.3);
            s.Step(r, static_cast<float>(i ? now - clock : 1.0 / 72.0)), clock = now;
            const V3 at = s.Now(r);
            const float moved = std::sqrt(at.x * at.x + at.y * at.y + at.z * at.z);
            const int part = t < 2.0f ? 5 : t < 4.0f ? 0 : t < 5.0f ? 1 : t < 6.5f ? 5 : t < 8.0f ? 0 : t < 10.5f ? 2 : t < 12.0f ? 5 : t < 16.0f ? 3 : t < 20.0f ? 4 : 6;
            most[part] = std::max(most[part], moved);
            if (t > 2.0f && t < 9.5f)
                slid = std::max(slid, std::fabs(at.z));
        }
        const float cap = cabinways::Sway::kMost;
        Check(most[0] < 0.004f && most[1] > 0.03f && most[1] <= cap && most[3] < 0.002f && most[4] < 0.004f && most[6] > 0.03f && most[6] <= cap,
              "R2 a bump and a shot rock him, steady driving, a load and the turret don't, however uneven the clock", "%.1f mm steady, %.1f a bump, %.1f the brake, %.1f a load, %.1f the turret, %.1f a shot",
              most[0] * 1000, most[1] * 1000, most[2] * 1000, most[3] * 1000, most[4] * 1000, most[6] * 1000);
        Check(slid < 0.004f, "R4 driving never slides the cabin to and fro", "%.1f mm", slid * 1000);
    }
    w = read({}, n);
    const float own = w.light;
    w = read({"tankcabinshake 1.5", "tankcabinlog 2"}, n);
    Check(n == 2 && w.shake == 1.5f && w.log && w.record && cabinways::Words{}.shake == 1.0f && !cabinways::Words{}.record, "W8 how hard it rocks, and the record");
    w = read({"tankcabinlight 0.3"}, n);
    const float asked = w.light;
    w = read({"tankcabinlight 9"}, n);
    Check(own == cabinways::kLight && asked == 0.3f && w.light == 2.0f && w.on && !w.log, "W7 how brightly it is lit", "%.2f by itself, %.2f asked for, %.2f at the most", own, asked, w.light);
}

void Levels() {
    char name[48];
    const auto is = [&name](const char* path, const char* level) { return cabinways::LevelOf(path, name) && std::strcmp(name, level) == 0; };
    Check(is("Levels/SP_Tank/SP_Tank_Geometry", "SP_Tank") && is("Levels/SP_Tank_b/SP_Tank_b_Logic", "SP_Tank_b") && is("levels\\sp_jet\\x", "sp_jet") && is("SP_Tank", "SP_Tank"),
          "L1 a level's name out of a sub-level's", "the last: %s", name);
    Check(!cabinways::LevelOf("Levels/MP_001/MP_001", name) && !cabinways::LevelOf("", name) && !cabinways::LevelOf(nullptr, name), "L2 none in others");
    const std::string longest = "Levels/SP_" + std::string(200, 'a');
    Check(cabinways::LevelOf(longest.c_str(), name) && std::strlen(name) == sizeof(name) - 1, "L3 a very long one cut short");
    Check(cabinways::TankLevel("SP_Tank") && cabinways::TankLevel("sp_tank_b") && !cabinways::TankLevel("SP_Tank_c") && !cabinways::TankLevel("SP_Jet") &&
              !cabinways::TankLevel("") && !cabinways::TankLevel(nullptr),
          "L4 the two tank missions and no other");
}

void Heads() {
    const float apart = 0.064f;
    const auto eyes = [&](const Q4& q, const V3& p, Pose(&eye)[2]) {
        for (int e = 0; e < 2; ++e) {
            const V3 off = On(Of(q), {e ? 0.5f * apart : -0.5f * apart, 0.0f, 0.0f});
            eye[e] = {q, {p.x + off.x, p.y + off.y, p.z + off.z}};
        }
    };
    const Q4 turned = Head(38.0f, -17.0f);
    const V3 at{0.11f, -0.06f, 0.19f};
    {
        Pose eye[2], before[2];
        eyes(turned, at, eye), eyes(turned, at, before);
        Q4 q = turned;
        V3 p = at;
        cabinways::Follow(1.0f, q, p, eye);
        Check(std::memcmp(eye, before, sizeof(eye)) == 0 && std::memcmp(&q, &turned, sizeof(q)) == 0 && std::memcmp(&p, &at, sizeof(p)) == 0, "H1 the whole head: to the bit as it was");
    }
    {
        Pose eye[2];
        eyes(turned, at, eye);
        Q4 q = turned;
        V3 p = at;
        cabinways::Follow(0.0f, q, p, eye);
        const V3 l = eye[0].p, r = eye[1].p;
        Check(Apart(Ahead(q), {0, 0, -1}) < 1e-5f && Apart(p, {}) < 1e-6f && Apart(Ahead(eye[0].q), {0, 0, -1}) < 1e-5f, "H2 none of it: straight ahead along the sight, at rest");
        Check(std::fabs(l.x + 0.5f * apart) < 1e-5f && std::fabs(r.x - 0.5f * apart) < 1e-5f && std::fabs(l.y) + std::fabs(l.z) + std::fabs(r.y) + std::fabs(r.z) < 1e-5f,
              "H3 ... the eyes side by side, as far apart as they are", "left %.4f %.4f %.4f, right %.4f %.4f %.4f", l.x, l.y, l.z, r.x, r.y, r.z);
    }
    {
        Pose eye[2];
        const Q4 aside = Head(40.0f, 0.0f);
        eyes(aside, at, eye);
        Q4 q = aside;
        V3 p = at;
        cabinways::Follow(0.5f, q, p, eye);
        Check(std::fabs(RightOf(Ahead(q)) - 20.0f) < 0.01f && Apart(p, {0.5f * at.x, 0.5f * at.y, 0.5f * at.z}) < 1e-6f && std::fabs(Apart(eye[0].p, eye[1].p) - apart) < 1e-5f,
              "H4 half of it: half the turn, half the way", "%.2f degrees", RightOf(Ahead(q)));
    }
    {
        Q4 minus = Head(40.0f, 0.0f);
        minus = {-minus.x, -minus.y, -minus.z, -minus.w};  // (the same turn, told the other way)
        const float right = RightOf(Ahead(cabinways::Share(minus, 0.25f)));
        Check(std::fabs(right - 10.0f) < 0.01f, "H5 a turn told by its other quaternion goes the short way", "%.2f degrees", right);
        const Q4 none = cabinways::Share({0, 0, 0, 0}, 0.5f), odd = cabinways::Share({NAN, 0, 0, 1}, 0.5f);
        Check(none.w == 1.0f && std::isfinite(odd.x) && std::isfinite(odd.w), "H6 numbers that are no turn: none");
    }
}

void Rises() {
    // A camera on the frame turned up by the rise, its head's turn over it, sees where the turn the headset is told for it says.
    float worst = 0.0f;
    for (const float rise : {-0.2f, 0.0f, 0.13f, 0.35f})
        for (const float right : {-50.0f, 0.0f, 33.0f})
            for (const float up : {-20.0f, 0.0f, 25.0f}) {
                float u[3] = {0, 1, 0}, b[3] = {0, 0, 1};
                cabinways::RiseFrame(rise, u, b);
                const Q4 head = Head(right, up), told = cabinways::Mul(cabinways::Rise(rise), head);
                for (const V3& v : {V3{0, 0, -1}, V3{0.6f, 0, -0.8f}, V3{0, 0.6f, -0.8f}}) {
                    const V3 h = On(Of(head), v), camera = {h.x, h.y * u[1] + h.z * b[1], h.y * u[2] + h.z * b[2]};
                    worst = std::max(worst, Apart(camera, On(Of(told), v)));
                }
            }
    Check(worst < 1e-5f, "R1 the camera and what is told of it agree", "%.6f apart", worst);
    float u[3] = {0, 1, 0}, b[3] = {0, 0, 1};
    cabinways::RiseFrame(0.2f, u, b);
    Check(-b[1] > 0.19f && -b[1] < 0.21f && b[2] > 0.97f, "R2 a gun raised: the camera looks up", "ahead's height %.3f", -b[1]);
    Check(cabinways::RiseOf(0.2f, 1.0f) == 0.0f && cabinways::RiseOf(0.2f, 0.0f) == 0.2f && std::fabs(cabinways::RiseOf(-0.2f, 0.25f) + 0.15f) < 1e-6f,
          "R3 none of it in the full view, all of it in the seat");
    Check(cabinways::RiseOf(NAN, 0.0f) == 0.0f && std::fabs(cabinways::RiseOf(9.0f, 0.0f)) < 0.8f, "R4 no number, or a mad one");
}

void Rings() {
    cabinways::Pictures p;
    Check(!p.Drawn(5) && !p.Find(0), "P1 a pose never asked for is a picture of the full view");
    p.Ask(5, 0.25f);
    const cabinways::Picture* d = p.Drawn(5);
    Check(d && d->share == 0.25f && !d->built && d->rise == 0.0f, "P2 asked and not built yet: as asked");
    p.Find(5)->built = true, p.Find(5)->rise = 0.1f;
    p.Ask(6, 0.2f);
    d = p.Drawn(6);
    Check(d && d->id == 5 && d->rise == 0.1f && p.Drawn(5)->id == 5, "P3 its cameras not noted: the last one's before it");
    p.Find(6)->built = true, p.Find(6)->rise = 0.2f;
    Check(p.Drawn(6)->id == 6 && p.Drawn(6)->rise == 0.2f, "P4 noted: itself");
    for (uint32_t i = 7; i < 7 + cabinways::Pictures::kMost; ++i)
        p.Ask(i, 0.0f);
    Check(!p.Drawn(5) && !p.Drawn(6) && p.Drawn(7) && p.Drawn(38), "P5 long gone ones are forgotten");
}

void Kicks() {
    using cabinways::KickAt;
    float back = 0.0f, nose = 0.0f, late = 0.0f, step = 0.0f, was = 0.0f;
    for (int i = 0; i <= 5000; ++i) {
        const double t = i * 0.0001;
        const cabinways::Kick k = KickAt(t);
        back = std::max(back, k.back), nose = std::max(nose, k.nose);
        if (t > 0.55)
            late = std::max(late, std::fabs(k.back));
        step = std::max(step, std::fabs(k.back - was)), was = k.back;
    }
    Check(back > 0.030f && back < 0.042f && nose > 0.7f * kDegree && nose < 1.3f * kDegree, "K1 3 to 4 cm and about a degree", "%.1f mm, %.2f degrees", back * 1000.0f, nose / kDegree);
    Check(KickAt(0.0).back == 0.0f && KickAt(-1.0).back == 0.0f && KickAt(0.7).back == 0.0f && KickAt(1e9).light == 0.0f && KickAt(NAN).back == 0.0f && late < 0.001f,
          "K2 nothing before, nothing after 0.7 s, hardly anything in the last of it", "%.2f mm", late * 1000.0f);
    Check(step < 0.0006f, "K3 without a jump", "%.2f mm in a tenth of a millisecond", step * 1000.0f);
    Check(KickAt(0.001).light > 0.9f && KickAt(0.2).light < 0.02f, "K4 the flash at once, and gone");
    float most = 0.0f, tilt = 0.0f, jump = 0.0f;
    V3 last{};
    for (int i = 0; i <= 7000; ++i) {
        const cabinways::Blow b = cabinways::BlowAt(i * 0.0001, 0.15f, 1), other = cabinways::BlowAt(i * 0.0001, 0.15f, 2);
        most = std::max(most, Apart(b.off, {})), tilt = std::max(tilt, std::fabs(b.roll)), jump = std::max(jump, Apart(b.off, last)), last = b.off;
        if (b.off.x != -other.off.x || b.off.y != other.off.y || b.roll != -other.roll)
            most = 1.0f;
    }
    Check(most > 0.025f && most < 0.045f && tilt > 0.8f * kDegree && tilt < 1.6f * kDegree && jump < 0.0006f && Apart(last, {}) == 0.0f, "K5 a hit: 3 to 4 cm from the side and a degree, the next from the other side",
          "%.1f mm, %.2f degrees, %.2f mm in a tenth of a millisecond", most * 1000.0f, tilt / kDegree, jump * 1000.0f);
    Check(Apart(cabinways::BlowAt(0.02, 0.02f, 1).off, {}) < 0.7f * Apart(cabinways::BlowAt(0.02, 0.15f, 1).off, {}) && Apart(cabinways::BlowAt(NAN, 0.15f, 1).off, {}) == 0.0f &&
              Apart(cabinways::BlowAt(0.02, NAN, 1).off, {}) == 0.0f, "K6 a light one less, and none of no hit");
}

void Alarms() {
    using cabinways::Alarm;
    const double dt = 1.0 / 72.0;
    Alarm a;
    double now = 100.0;
    float peak = 0.0f, least = 1.0f;
    const auto run = [&](float life, double seconds) {
        peak = 0.0f, least = 1.0f;
        int hits = 0;
        for (const double end = now + seconds; now < end; now += dt)
            hits += a.Step(life, now), peak = std::max(peak, a.level), least = std::min(least, a.level);
        return hits;
    };
    Check(run(1.0f, 3.0) == 0 && peak == 0.0f, "A1 a whole tank: no red");
    const bool hit = a.Step(0.85f, now);
    const float level = a.level, beat = a.beat;
    now += dt;
    const int more = run(0.85f, 2.4);
    const float held = least;
    run(0.85f, 6.0);
    const float stays = least, calm = a.beat;
    run(1.0f, 0.6);
    Check(hit && level == 1.0f && beat > 0.99f && more == 0 && held == 1.0f && stays == 1.0f && calm > 0.2f && calm < 0.4f && a.level == 0.0f,
          "A2 a hit: red at once and at its brightest, calmer after three seconds, and red until the tank is whole again", "level %.2f, beat %.2f, held %.2f, stays %.2f at %.2f, then %.2f", level, beat,
          held, stays, calm, a.level);
    int beats = 0;
    bool bright = false;
    a.Step(0.70f, now);
    for (int i = 0; i < 72 * 2; ++i, now += dt) {   // hit again and again, ten times a second: never more than two flashes a second
        a.Step(0.70f - 0.03f * static_cast<float>(i / 7 % 3), now);
        if (!bright && a.beat > 0.7f)
            bright = true, ++beats;
        else if (a.beat < 0.3f)
            bright = false;
    }
    Check(beats >= 2 && beats <= 4, "A3 hits in a row don't make it flash faster", "%d flashes in two seconds", beats);
    a = {}, now = 100.0;
    Check(run(0.30f, 2.0) == 0 && peak == 0.0f, "A4 a number that never was a whole tank's nor fell: no red");
    a.Step(0.26f, now), now += dt;
    const auto swing = [&](float life) {   // how far the red goes up and down once the hit is over
        run(life, 6.0);
        float high = 0.0f, low = 1.0f;
        for (int i = 0; i < 180; ++i, now += dt)
            a.Step(life, now), high = std::max(high, a.beat), low = std::min(low, a.beat);
        return high - low;
    };
    const float lost = swing(0.23f), half = swing(0.55f);
    Check(lost > 0.95f && half > 0.05f && half < 0.2f && a.level == 1.0f, "A5 nearly lost: it goes on beating; else it's calm", "up and down by %.2f at 23 %%, %.2f at 55 %%", lost, half);
    run(-1.0f, 1.0);
    const float gone = a.level;
    int loads = run(1.0f, 1.0);
    loads += run(-1.0f, 0.1);
    loads += run(0.6f, 1.0);
    const float warned = a.level;
    now += 5.0;
    const int back = run(0.45f, 1.0);
    Check(gone == 0.0f && loads == 0 && back == 0 && warned == 1.0f && a.level == 1.0f && a.beat < 0.4f, "A6 a load, another tank, a while in the full view: no hit, only red while it isn't whole", "%d, %d", loads, back);
    a = {}, now = 100.0;
    run(0.60f, 2.0);
    const float unknown = a.level;
    run(0.62f, 0.1);
    Check(unknown == 0.0f && a.level == 1.0f, "A8 first seen damaged: red as soon as the number moves");
    float slow = 0.9f;
    int counted = 0;
    for (int i = 0; i < 360; ++i, now += dt)
        slow -= 0.001f, counted += a.Step(slow, now);
    Check(counted >= 12 && counted <= 18 && !a.Step(NAN, now), "A7 many small ones add up", "%d of 36 %%", counted);
}

// ------------------------------------------------------------------ the made-up game ------------------------------------------------------------------

template <class T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
unsigned long Holders(IUnknown* p) {
    p->AddRef();
    return p->Release();
}

struct Picture {
    int width = 0, height = 0;
    std::vector<uint8_t> rgba;
    const uint8_t* at(int x, int y) const { return &rgba[(static_cast<size_t>(y) * width + x) * 4]; }
};
bool Save(const std::string& path, const Picture& in) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") != 0 || !f)
        return false;
    const int row = (in.width * 3 + 3) / 4 * 4;
    uint8_t head[54] = {'B', 'M'};
    const uint32_t size = 54 + static_cast<uint32_t>(row) * in.height, at = 54, forty = 40;
    const uint16_t one = 1, bits = 24;
    std::memcpy(head + 2, &size, 4), std::memcpy(head + 10, &at, 4), std::memcpy(head + 14, &forty, 4), std::memcpy(head + 18, &in.width, 4);
    std::memcpy(head + 22, &in.height, 4), std::memcpy(head + 26, &one, 2), std::memcpy(head + 28, &bits, 2);
    std::fwrite(head, 1, 54, f);
    std::vector<uint8_t> line(row);
    for (int y = in.height - 1; y >= 0; --y) {
        for (int x = 0; x < in.width; ++x)
            line[x * 3] = in.at(x, y)[2], line[x * 3 + 1] = in.at(x, y)[1], line[x * 3 + 2] = in.at(x, y)[0];
        std::fwrite(line.data(), 1, line.size(), f);
    }
    std::fclose(f);
    return true;
}

// Each eye's field as a headset has it, in tangents: left, right, up, down.
constexpr float kField[2][4] = {{-1.684f, 1.196f, 1.1544f, -1.760f}, {-1.196f, 1.684f, 1.1544f, -1.760f}};
constexpr float kApart = 0.064f;

struct Spot {  // the mark as an eye's half of a picture has it: pixels from that half's corner; how many are of it
    float x = 0.0f, y = 0.0f;
    int count = 0;
};
Spot MarkIn(const Picture& p, int eye) {
    const int half = p.width / 2;
    double x = 0, y = 0;
    int n = 0;
    for (int r = 0; r < p.height; ++r)
        for (int c = 0; c < half; ++c) {
            const uint8_t* v = p.at(eye * half + c, r);
            if (v[0] > 110 && v[2] > 110 && v[1] < 0.55f * std::min(v[0], v[2]))
                x += c + 0.5, y += r + 0.5, ++n;
        }
    return n ? Spot{static_cast<float>(x / n), static_cast<float>(y / n), n} : Spot{};
}
// Where an eye sees a point of the cabin.
Spot Seen(const V3& point, const Pose& from, int eye, int width, int height) {
    const V3 d = Off(Of(from.q), {point.x - from.p.x, point.y - from.p.y, point.z - from.p.z});
    const float* f = kField[eye];
    return {(d.x / -d.z - f[0]) / (f[1] - f[0]) * width, (f[2] - d.y / -d.z) / (f[2] - f[3]) * height, 1};
}
float Between(const Spot& a, const Spot& b) { return std::max(std::fabs(a.x - b.x), std::fabs(a.y - b.y)); }

struct Game {
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    ID3D11Texture2D *back = nullptr, *read = nullptr;
    int width = 0, height = 0;
    bool software = false;

    double clock = 100.0;
    float step = 1.0f / 72.0f;
    Pose head;                 // the room's
    cabinrun::Pad pad[2];
    float gun = 0.0f, hull = 0.0f;
    const char* no = nullptr;  // a scene, a load
    struct Named {             // a pose the cameras were asked for with, and how they were built
        uint32_t id = 0;
        Q4 turn;
        Pose eye[2];
        float up[3] = {0, 1, 0}, back[3] = {0, 0, 1};
    } named[64];
    uint32_t pose = 10;

    // What a frame came to.
    bool drawn = false, asDrawn = false;
    Picture before, after;     // the game's picture, and what goes out (where looked at)

    bool Open() {
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_1, D3D_FEATURE_LEVEL_10_0};
        for (const bool soft : {false, true}) {
            software = soft;
            if (SUCCEEDED(D3D11CreateDevice(nullptr, soft ? D3D_DRIVER_TYPE_WARP : D3D_DRIVER_TYPE_HARDWARE, nullptr, 0, levels, 3, D3D11_SDK_VERSION, &device, nullptr, &context)))
                return true;
        }
        return false;
    }
    bool Size(int w, int h) {
        Let(back), Let(read);
        width = w, height = h;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = w, d.Height = h, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1, d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &back)))
            return false;
        d.Usage = D3D11_USAGE_STAGING, d.BindFlags = 0, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(device->CreateTexture2D(&d, nullptr, &read));
    }
    void Close() { Let(back), Let(read), Let(context), Let(device); }
    Picture Look() {
        Picture p{width, height, std::vector<uint8_t>(static_cast<size_t>(width) * height * 4)};
        context->CopyResource(read, back);
        D3D11_MAPPED_SUBRESOURCE m;
        if (SUCCEEDED(context->Map(read, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < height; ++y)
                std::memcpy(&p.rgba[static_cast<size_t>(y) * width * 4], static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(m.RowPitch) * y, static_cast<size_t>(width) * 4);
            context->Unmap(read, 0);
        }
        return p;
    }
    const Named& Finished() const { return named[(pose - 1) % 64]; }  // the pose of the picture the next frame shows: asked for two frames before
    // The two pictures as the game's cameras of that pose see the world: sky, ground, and the mark where the gun points.
    void Paint(const Named& n) {
        std::vector<uint8_t> px(static_cast<size_t>(width) * height * 4, 255);
        const M3 r = Of(n.turn);
        const V3 at{0.0f, std::sin(gun), -std::cos(gun)};
        const float size = std::cos(3.0f * kDegree);
        const int half = width / 2;
        for (int e = 0; e < 2; ++e)
            for (int y = 0; y < height; ++y)
                for (int x = 0; x < half; ++x) {
                    const float* f = kField[e];
                    const V3 h = On(r, {f[0] + (f[1] - f[0]) * (x + 0.5f) / half, f[2] - (f[2] - f[3]) * (y + 0.5f) / height, -1.0f});
                    const V3 w = {h.x, h.y * n.up[1] + h.z * n.back[1], h.y * n.up[2] + h.z * n.back[2]};
                    uint8_t* p = &px[(static_cast<size_t>(y) * width + e * half + x) * 4];
                    const bool mark = Dot(w, at) > size * std::sqrt(Dot(w, w)), sky = w.y > 0;
                    p[0] = mark ? 255 : sky ? 70 : 60, p[1] = mark ? 0 : sky ? 120 : 110, p[2] = mark ? 255 : sky ? 190 : 50;
                }
        context->UpdateSubresource(back, 0, nullptr, px.data(), width * 4, 0);
    }
    Pose EyeOf(int e) const {
        const V3 off = On(Of(head.q), {e ? 0.5f * kApart : -0.5f * kApart, 0.0f, 0.0f});
        return {head.q, {head.p.x + off.x, head.p.y + off.y, head.p.z + off.z}};
    }

    // One frame in xr_runtime.cpp's own order. look: the game's pictures painted, and both read back.
    void Frame(bool look = false) {
        cabinrun::Told told;
        told.no = no, told.play = true, told.seconds = clock;
        if (cabinrun::Wants())
            told.head = true, told.at = head;
        cabinrun::Begin(told, device);
        if (cabinrun::Reads())
            cabinrun::Hands(pad);
        cabinrun::Settle();

        const Named n = Finished();
        if (look)
            Paint(n), before = Look();
        Pose raised[2] = {n.eye[0], n.eye[1]};
        if (cabinrun::Builds())
            for (Pose& p : raised)
                cabinrun::Raised(n.id, &p.q.x);
        drawn = asDrawn = false;
        if (cabinrun::Out()) {
            asDrawn = cabinrun::AsDrawn(n.id);
            cabinrun::Shown s;
            s.back = back, s.pose = n.id, s.turn = raised[0].q;
            for (int e = 0; e < 2; ++e) {
                s.eye[e] = asDrawn ? raised[e] : EyeOf(e);
                std::copy_n(kField[e], 4, s.field[e]);
            }
            drawn = cabinrun::Draw(device, s);
        }
        if (look)
            after = Look();

        Named& next = named[++pose % 64];
        next = Named{};
        next.id = pose, next.turn = head.q, next.eye[0] = EyeOf(0), next.eye[1] = EyeOf(1);
        float place[3] = {head.p.x, head.p.y, head.p.z};
        if (cabinrun::Out())
            cabinrun::Follow(next.id, &next.turn.x, place, next.eye);
        // (The builder's thread, tankrun.cpp's BuildFrame.)
        if (cabinrun::Builds()) {
            const float at[3] = {1200.0f, 80.0f, -300.0f}, ahead[3] = {0.0f, 0.0f, -1.0f};
            cabinways::RiseFrame(cabinrun::Build(next.id, gun, hull, at, ahead), next.up, next.back);
        }
        clock += step;
    }
    void Frames(int count) {
        for (int i = 0; i < count; ++i)
            Frame();
    }
};

void Word(std::initializer_list<const char*> lines) {
    cabinrun::ReadBegin();
    for (const char* l : lines)
        cabinrun::ReadWord(l);
    cabinrun::ReadEnd();
}
// Real time goes on till it is so (the cabin is made on a thread of its own).
template <class F>
bool Till(Game& g, F so, double seconds) {
    const ULONGLONG end = GetTickCount64() + static_cast<ULONGLONG>(seconds * 1000.0);
    while (!so()) {
        if (GetTickCount64() > end)
            return false;
        g.Frame();
        Sleep(5);
    }
    return true;
}

std::string g_folder;
void Keep(const Picture& p, const char* name) {
    if (!g_folder.empty() && !Save(g_folder + "\\" + name + ".bmp", p))
        std::printf("  not written: %s\n", name);
}

void FullView(Game& g) {
    test::g_there = true;
    Word({"tankcabin 1"});
    g.Frames(20);
    Check(test::g_made == 0 && !cabinrun::Usable() && !cabinrun::Wants(), "F1 on foot in another mission nothing is begun");
    crewrun::g_seat = static_cast<int>(crewseats::Seat::kDriver), tankrun::g_driving = true;
    if (!Check(Till(g, [] { return cabinrun::Usable(); }, 60.0), "F2 in the tank it is made and ready", "not within a minute"))
        return;
    Check(test::g_made == 1 && test::Said("MB of the game's memory free"), "F3 ... once, and said so");
    bool same = true, quiet = true;
    for (int i = 0; i < 60; ++i) {
        const float t = i * 0.1f;
        g.head = {Head(30.0f * std::sin(t), 12.0f * std::cos(1.3f * t)), {0.05f * std::sin(t), 0.02f * std::cos(t), 0.04f * std::sin(0.7f * t)}};
        g.pad[0].x = std::sin(t), g.pad[0].y = 1.0f, g.pad[1].x = 0.4f, g.pad[1].trigger = i % 20 < 5 ? 1.0f : 0.0f, g.pad[0].trigger = i % 30 < 9 ? 1.0f : 0.0f;
        g.pad[0].squeeze = i % 16 < 6 ? 1.0f : 0.0f;
        const bool look = i % 6 == 0;
        g.Frame(look);
        same &= !look || g.before.rgba == g.after.rgba;
        quiet &= !cabinrun::Out() && !g.drawn && !cabinrun::Feeds() && !cabinrun::Builds() && !cabinrun::Drawn() && cabinrun::Grip(0, 0.7f) == 0.7f;
    }
    Check(same, "F4 the full view: every pixel the game's own");
    Check(quiet, "F5 ... every control and camera too");
    for (cabinrun::Pad& p : g.pad)
        p.x = p.y = p.trigger = p.squeeze = 0.0f;
    g.head = {};
    g.Frames(20);
}

void WayOut(Game& g) {
    test::Forget();
    Word({"tankcabin 1", "tankcabintest 1"});
    int out = 0, over = 0;
    float first = 0.0f, middle = 0.0f, worst = 0.0f, grown = 0.0f;
    std::vector<float> apart;
    bool told = true;
    for (int i = 0; i < 200; ++i) {
        if (i < 60)  // (his head is not quite still meanwhile: what is drawn for other eyes than the picture's would show)
            g.head.q = Head(4.0f * std::sin(i * 0.2f), 2.0f * std::sin(i * 0.31f));
        g.Frame(i < 60);
        out += cabinrun::Out();
        if (i < 60 && g.drawn && g.asDrawn) {
            if (over == 6)
                Keep(g.after, "way_out");
            ++over;
            apart.push_back(0.0f);
            for (int e = 0; e < 2; ++e) {
                const Spot a = MarkIn(g.before, e), b = MarkIn(g.after, e);
                apart.back() = std::max(apart.back(), Between(a, b)), grown = std::max(grown, static_cast<float>(b.count) / std::max(a.count, 1));
            }
        } else if (i < 60 && i % 10 == 9 && g.drawn) {
            char name[24];
            std::snprintf(name, sizeof(name), "way_%d", i);
            Keep(g.after, name);
        }
        told &= !g.drawn || cabinrun::Drawn();
    }
    Check(out > 190, "O1 the test's word takes him out", "%d of 200 frames", out);
    // (Then the window becomes a screen and both eyes' marks come together: the two pictures may not be seen apart, so next to nothing while most of the full view is
    // still there, half a degree each by two thirds of its fading, and under two degrees as the last of it goes.)
    const float perDegree = 0.5f * static_cast<float>(g.width) / (kField[0][1] - kField[0][0]) / 57.3f;  // pixels, straight ahead
    for (size_t i = 0; i < apart.size(); ++i) {
        const float degrees = apart[i] / perDegree;
        worst = std::max(worst, degrees);
        if (i < apart.size() * 2 / 3)
            middle = std::max(middle, degrees);
        if (i < 8)
            first = std::max(first, degrees);
    }
    Check(over >= 12 && first < 0.03f && middle < 0.5f && worst < 2.0f && grown < 1.3f, "O2 while the full view still lies over the cabin the window shows the same at the same place",
          "%d pictures, the mark %.2f degrees off in the first 8 of them, %.2f in two thirds, %.2f at the most, %.2f times as big", over, first, middle, worst, grown);
    Check(told, "O3 every picture with the cabin in it says so (the cards wait for it)");
    Check(test::Said("Cabin: in the seat"), "O4 he gets to the seat");
    Check(g.drawn && cabinrun::Out(), "O5 ... and stays there");
}

void Seat(Game& g) {
    // (He kept his head still from the 60th frame on: its middle has come to the seat's own place.)
    const V3 from = g.head.p, seat = cabinplaces::kSeatEye;
    const auto inCabin = [&](int e) {
        const Pose p = g.EyeOf(e);
        return Pose{p.q, {p.p.x - from.x + seat.x, p.p.y - from.y + seat.y, p.p.z - from.z + seat.z}};
    };
    struct Look {
        float right, up, gun;
        const char* name;
    };
    float off = 0.0f, aside = 0.0f;
    int least = 1 << 30;
    char where[160] = "";
    for (const Look& l : {Look{0, 0, 0, "seat"}, Look{0, 0, 9, "seat_gun_up"}, Look{0, 0, -8, "seat_gun_down"}, Look{25, 10, 9, "seat_head_right_up"}, Look{-32, -22, -6, "seat_head_left_down"}}) {
        const Q4 was = g.head.q, to = Head(l.right, l.up);
        for (int i = 1; i <= 30; ++i) {
            const float s = i / 30.0f;
            g.head.q = cabinways::Unit({was.x + (to.x - was.x) * s, was.y + (to.y - was.y) * s, was.z + (to.z - was.z) * s, was.w + (to.w - was.w) * s});
            g.gun += (l.gun * kDegree - g.gun) * 0.35f;
            g.Frame();
        }
        g.gun = l.gun * kDegree;
        g.Frames(4);
        g.Frame(true);
        Keep(g.after, l.name);
        for (int e = 0; e < 2; ++e) {
            const Spot m = MarkIn(g.after, e), want = Seen(cabinplaces::kUpper.middle, inCabin(e), e, g.width / 2, g.height);
            least = std::min(least, m.count);
            if (Between(m, want) > off)
                off = Between(m, want), std::snprintf(where, sizeof(where), "%s, eye %d: at %.1f %.1f, wanted %.1f %.1f", l.name, e, m.x, m.y, want.x, want.y);
            const float* f = kField[e];
            const Spot straight{-f[0] / (f[1] - f[0]) * (g.width / 2), f[2] / (f[2] - f[3]) * g.height, 1};
            aside = std::max(aside, Between(MarkIn(g.before, e), straight));
        }
    }
    Check(aside < 1.0f, "S1 the game's own picture looks where the gun points, whatever the head does", "the mark %.1f pixels from its straight ahead", aside);
    Check(off < 3.0f && least >= 12, "S2 the mark in the monitor's middle for both eyes, wherever the head looks and the gun points", "%s (%d pixels of it at the least)", where, least);
    Check(test::g_marks > 0 && test::g_place[0] == 1200.0f && test::g_place[2] == -300.0f && test::g_ahead[2] == -1.0f, "S3 the map's marks asked for the tank's own place and way");

    // The controls: the thumbsticks and triggers handed on.
    g.head.q = {};
    g.pad[0].y = 1.0f, g.pad[1].x = -0.8f, g.pad[1].trigger = 1.0f;
    g.Frames(12);
    float lx = 9, ly = 9, rx = 9, ry = 9, fire = 9, zoom = 9;
    cabinrun::Sticks(lx, ly, rx, ry), cabinrun::Triggers(fire, zoom);
    Check(cabinrun::Feeds() && ly > 0.9f && std::fabs(lx) < 0.1f && rx < -0.6f && std::fabs(ry) < 0.1f && fire > 0.9f && zoom == 0.0f, "S4 thumbsticks and triggers reach the tank",
          "%.2f %.2f, %.2f %.2f, fire %.2f, zoom %.2f", lx, ly, rx, ry, fire, zoom);
    g.pad[0].squeeze = 1.0f;
    g.Frames(3);
    const float had = cabinrun::Grip(0, 1.0f);
    g.pad[0].squeeze = 0.0f;
    g.Frames(3);
    Check(had == 0.0f, "S5 a grip in here is nobody else's");
    g.pad[0].y = g.pad[1].x = g.pad[1].trigger = 0.0f;
    g.Frames(12);

    // The rock: looked at within its first hundredths of a second.
    g.Frame(true);
    const Spot still = MarkIn(g.after, 0);
    Spot rocked;
    for (int i = 0; i < 10 && !rocked.count; ++i) {
        g.Paint(g.Finished());
        LARGE_INTEGER f, a, b;
        QueryPerformanceFrequency(&f), QueryPerformanceCounter(&a);
        cabinrun::Shot();
        Sleep(8);
        g.Frame();
        QueryPerformanceCounter(&b);
        if (static_cast<double>(b.QuadPart - a.QuadPart) < 0.028 * static_cast<double>(f.QuadPart))
            rocked = MarkIn(g.Look(), 0);
        Sleep(420);
    }
    Check(rocked.count && still.y - rocked.y > 0.3f && still.y - rocked.y < 6.0f, "S6 a shot: the tank's front goes up", "the monitor %.2f pixels up", still.y - rocked.y);


    // The red lamp: only where the tank has been seen whole before.
    const auto red = [&] {
        int most = 0;
        for (int i = 0; i < 12; ++i) {  // (it blinks)
            g.Frame(true);
            const Spot at = Seen({0.80f, 2.300f, 0.150f}, inCabin(0), 0, g.width / 2, g.height);
            int n = 0;
            for (int y = -6; y <= 6; ++y)
                for (int x = -6; x <= 6; ++x) {
                    const uint8_t* v = g.after.at(std::clamp(static_cast<int>(at.x) + x, 0, g.width / 2 - 1), std::clamp(static_cast<int>(at.y) + y, 0, g.height - 1));
                    n += v[0] > 150 && v[1] < 0.6f * v[0];
                }
            most = std::max(most, n);
            Sleep(60);
        }
        return most;
    };
    test::g_life = 0.0f;
    const int never = red();
    test::g_life = 1.0f;
    const int whole = red();
    test::g_life = 0.2f;
    const int low = red();
    test::g_life = -1.0f;
    Check(never == whole && low > whole + 5, "S7 the red lamp: the tank nearly lost, and never for a number that was 0 from the first", "%d, %d, %d red pixels of it", never, whole, low);
}

void Between(Game& g) {
    test::g_paused = true;
    g.Frame(true);
    Check(!cabinrun::Out() && !g.drawn && g.before.rgba == g.after.rgba && !cabinrun::Feeds(), "E1 a pause: the full view at once");
    g.Frames(30);
    test::g_paused = false;
    g.Frame();
    const bool blink = cabinrun::Out();   // (as a menu comes, "paused" is gone for a single picture now and then)
    test::g_paused = true;
    g.Frames(10);
    test::g_paused = false;
    g.Frames(20);
    Check(!blink && cabinrun::Out() && g.drawn, "E2 ... and after it he sits where he sat, with no flash of it before");
    g.Frames(40);

    ID3D11Texture2D* was = g.back;
    was->AddRef();
    g.Size(900, 520);
    const unsigned long left = Holders(was);
    was->Release();
    g.Frame(true);
    Check(left == 1 && g.drawn && MarkIn(g.after, 1).count > 8, "E3 a picture of another size, and nothing had hold of the old one", "%lu holders, drawn %d", left, g.drawn);

    Word({"tankcabin 1"});
    g.Frames(3);
    const bool sat = cabinrun::Out();
    g.no = "a scene of the game's";
    g.Frame(true);
    Check(sat && !cabinrun::Out() && g.before.rgba == g.after.rgba, "E4 a scene: the full view");
    g.no = nullptr;
    g.Frames(5);
    Check(!cabinrun::Out() && cabinrun::Usable(), "E5 ... and after it he begins there");

    Word({"tankcabin 1", "tankcabintest 1"});
    g.Frames(150);
    const bool again = cabinrun::Out() && g.drawn;
    Word({"tankcabin 1", "tankcabintest 2"});
    test::Forget();
    g.Frames(170);
    Check(again && !cabinrun::Out() && test::Said("Cabin: the full view") && test::Said("back in the full view after"), "E6 out once more, and in again by itself");
    g.Frames(cabinways::Pictures::kMost + 4);
    Check(!cabinrun::Builds() && !cabinrun::Feeds(), "E7 ... where nothing is asked of the cameras any more");
    tankrun::g_driving = false, crewrun::g_seat = 0;
    g.Frames(5);
    Check(!cabinrun::Wants() && cabinrun::Usable(), "E8 out of the tank it waits for the next time");
    tankrun::g_driving = true, crewrun::g_seat = static_cast<int>(crewseats::Seat::kDriver);
}

void Gone(Game& g, unsigned long holders) {
    Word({"tankcabin 0"});
    g.Frames(3);
    g.context->ClearState(), g.context->Flush();
    const unsigned long now = Holders(g.device);
    Check(!cabinrun::Usable() && !cabinrun::Wants() && now <= holders, "E9 the word at 0: gone, and nothing of the card's kept back", "%lu holders of the device, %lu before", now, holders);

    test::g_slow = true;
    Word({"tankcabin 1"});
    g.Frames(3);
    Sleep(50);
    Word({"tankcabin 0"});
    g.Frames(1);
    Word({"tankcabin 1"});
    const int made = test::g_made;
    const bool anew = Till(g, [made] { return test::g_made > made; }, 10.0);
    test::g_slow = false;
    Check(anew && Till(g, [] { return cabinrun::Usable(); }, 60.0), "E10 cut short as it was made and wanted again: made anew, whole", "asked for %d times", test::g_made.load());
    Word({"tankcabin 0"});
    g.Frames(3);
}

void Whole(Game& g) {
    if (!Check(g.Open() && g.Size(1200, 608), "a device and its picture"))
        return;
    std::printf("  on %s\n", g.software ? "Windows' software device" : "this PC's graphics card");
    for (int i = 0; i < 2; ++i) {  // his hands in his lap
        g.pad[i].tracked = true;
        g.pad[i].grip = {{}, {i ? 0.16f : -0.16f, -0.48f, -0.30f}};
    }
    g.gun = 7.0f * kDegree, g.hull = 0.6f;
    const unsigned long holders = Holders(g.device);
    FullView(g);
    if (!cabinrun::Usable())
        return;
    WayOut(g);
    Seat(g);
    Between(g);
    Gone(g, holders);
}

std::vector<uint8_t> Read(const char* path) {
    std::vector<uint8_t> out;
    if (FILE* f = nullptr; fopen_s(&f, path, "rb") == 0 && f) {
        std::fseek(f, 0, SEEK_END);
        const long size = std::ftell(f);
        std::fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? size : 0);
        if (std::fread(out.data(), 1, out.size(), f) != out.size())
            out.clear();
        std::fclose(f);
    }
    return out;
}
std::vector<uint8_t> CabinFile(const char* given) {
    if (given)
        return Read(given);
    char named[MAX_PATH] = {};
    if (GetEnvironmentVariableA("CABIN_FILE", named, MAX_PATH) && *named)
        return Read(named);
    WIN32_FIND_DATAA found{};
    const HANDLE h = FindFirstFileA("build\\cabin\\*.bin", &found);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    FindClose(h);
    return Read((std::string("build\\cabin\\") + found.cFileName).c_str());
}

}  // namespace

int main(int count, char** word) {
    const char* file = nullptr;
    for (int i = 1; i < count; ++i) {
        if (std::strcmp(word[i], "talk") == 0)
            test::g_talk = true;
        else if (std::strcmp(word[i], "pictures") == 0 && i + 1 < count)
            g_folder = word[++i];
        else
            file = word[i];
    }
    WordsOf();
    Levels();
    Heads();
    Rises();
    Rings();
    Kicks();
    Alarms();
    test::g_file = CabinFile(file);
    if (test::g_file.empty()) {
        std::printf("SKIP F, O, S, E, the whole of it: no cabin file\n");
    } else if (Check(cabinfile::Good(test::g_file.data(), static_cast<uint32_t>(test::g_file.size())), "the file", "not a good one")) {
        Game g;
        Whole(g);
        g.Close();
    }
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    std::fflush(stdout);
    return g_failed ? 1 : 0;
}
