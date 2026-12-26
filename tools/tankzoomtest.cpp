// The tank's own zoom (src/tankzoom.h, header only, as src/tankrun.cpp, src/views.cpp and src/camera.cpp run it), without the game:
//   m  the times by the game camera's angle: 50 degrees once, 20 degrees 2.65 times; the mod's own angle left there told; the sight's signs the size they were
//   p  the picture: what's under the cross stays where it is, the world round it 2.65 times as large; the head turned, it stands still; near things' depth kept
//   k  the key: held is zoomed, let go is not, whatever the pulls and however late the game answers; a level that takes no zoom; a game where it's held
//   t  the turret: a third as fast, finer near the middle
//   b  the boost by one click (src/tankboost.h): on till the stick is let go or clicked again, held as before; what the hands get
//   s  the sources: each hook in its place
// Usage: tankzoomtest. The exit code is the number of failed checks.

#include <windows.h>
#undef near
#undef far

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/tankseat.h"

namespace {

using namespace tankzoom;

int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format = "", ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
constexpr float kDeg = 3.14159265f / 180.0f;
constexpr float kWide = 105.9f * kDeg;
constexpr double kFrame = 1.0 / 72.0;
const float kTimes = std::tan(25.0f * kDeg) / std::tan(10.0f * kDeg);

void Times() {
    const float left = Narrowed(kWide, kTimes);
    const float plain = MagnifyOf(50.0f * kDeg, kWide, 50.0f * kDeg, 1.0f), in = MagnifyOf(20.0f * kDeg, kWide, 20.0f * kDeg, 1.0f);
    Report("m1", "50 degrees once, 20 degrees 2.65 times, the picture as much narrower", plain == 1.0f && std::fabs(in - kTimes) < 1e-3f && std::fabs(in - 2.6447f) < 0.001f &&
               std::fabs(std::tan(kWide / 2) / std::tan(left / 2) - in) < 1e-3f && Narrowed(kWide, 1.0f) == kWide,
           "%.4f; %.1f degrees drawn over %.1f", in, left / kDeg, kWide / kDeg);
    const float back = MagnifyOf(left, left, 20.0f * kDeg, kTimes), out = MagnifyOf(kWide, kWide, 20.0f * kDeg, 1.0f), blind = MagnifyOf(left, left, 0.0f, kTimes),
                none = MagnifyOf(std::nanf(""), 0.0f, 0.0f, 1.0f);
    Report("m2", "the angle the mod left there told: the camera's source says; neither read, as it was", std::fabs(back - kTimes) < 1e-3f && std::fabs(out - kTimes) < 1e-3f && blind == kTimes && none == 1.0f,
           "%.3f %.3f %.3f %.3f", back, out, blind, none);
    // The sight's glass hangs 0.212 m further off than its camera without the zoom and 0.5612 with it (the blueprint's MeshOffset); it's 0.35 m wide.
    const float was = 0.35f / 0.212f, is = 0.35f / 0.5612f * in;
    Report("m3", "the sight's signs as large zoomed as before", std::fabs(is / was - 1.0f) < 0.005f, "%.4f", is / was);
    tankseat::Words w;
    const bool on = w.zoom;
    tankseat::ReadWord("tankzoom 0", w);
    tankseat::ReadWord("tankfine 0.5", w);
    Report("m4", "tankzoom on without a line, 0 off; tankfine", on && !w.zoom && w.fine == 0.5f && tankseat::Words{}.fine == 1.0f);
}

// A camera's rows (right, up, back) turned yaw left, pitch up, roll.
void Rows(float yaw, float pitch, float roll, float* m) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const float right[3] = {cy, 0, -sy}, up[3] = {sy * sp, cp, cy * sp}, back[3] = {sy * cp, -sp, cy * cp};
    for (int i = 0; i < 3; ++i) {
        m[i] = right[i] * cr + up[i] * sr;
        m[4 + i] = up[i] * cr - right[i] * sr;
        m[8 + i] = back[i];
    }
}
void Way(float yaw, float pitch, float* d) {
    float m[12] = {};
    Rows(yaw, pitch, 0.0f, m);
    for (int i = 0; i < 3; ++i)
        d[i] = -m[8 + i];
}
// Where a direction is seen in the headset: drawn by a camera that many times narrower, shown over the whole view; then in the room, by the head's own rows.
void Seen(const float* camera, const float* head, float times, const float* d, float* room) {
    float v[3];
    for (int r = 0; r < 3; ++r)
        v[r] = camera[4 * r] * d[0] + camera[4 * r + 1] * d[1] + camera[4 * r + 2] * d[2];
    v[0] *= times, v[1] *= times;
    float l = 0.0f;
    for (int i = 0; i < 3; ++i)
        room[i] = head[i] * v[0] + head[4 + i] * v[1] + head[8 + i] * v[2], l += room[i] * room[i];
    for (int i = 0; i < 3; ++i)
        room[i] /= std::sqrt(l);
}
float Apart(const float* a, const float* b) {
    const float c[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    return std::atan2(std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]), a[0] * b[0] + a[1] * b[1] + a[2] * b[2]) / kDeg;
}

void Picture() {
    float cross = 0.0f, crossFar = 0.0f, worstTimes = 0.0f, still = 0.0f, unit = 0.0f;
    for (int i = 0; i < 4000; ++i) {
        const auto r = [&](int k) { return std::fmod(std::sin(i * 12.9898f + k * 78.233f) * 43758.5453f, 1.0f); };
        const float gunYaw = r(0) * 180.0f, gunUp = r(1) * 20.0f, off = r(2) * 45.0f, offUp = r(3) * 25.0f, roll = r(4) * 30.0f;
        float aim[3], head[12] = {}, camera[12] = {}, at[3];
        Way(gunYaw * kDeg, gunUp * kDeg, aim);
        Rows((gunYaw + off) * kDeg, (gunUp + offUp) * kDeg, roll * kDeg, head);
        std::memcpy(camera, head, sizeof(head));
        TurnToward(aim, kTimes, camera);
        for (int a = 0; a < 3; ++a)
            for (int b = 0; b < 3; ++b) {
                const float dot = camera[4 * a] * camera[4 * b] + camera[4 * a + 1] * camera[4 * b + 1] + camera[4 * a + 2] * camera[4 * b + 2];
                unit = std::max(unit, std::fabs(dot - (a == b)));
            }
        Seen(camera, head, kTimes, aim, at);
        const float away = std::hypot(off, offUp);
        (away < 15.0f ? cross : crossFar) = std::max(away < 15.0f ? cross : crossFar, Apart(at, aim));
        if (away < 10.0f) {  // (a tank a degree off the cross)
            float d[3], seen[3];
            Way((gunYaw + 1.0f) * kDeg, gunUp * kDeg, d);
            Seen(camera, head, kTimes, d, seen);
            worstTimes = std::max(worstTimes, std::fabs(Apart(seen, at) / Apart(d, aim) / kTimes - 1.0f));
        }
        // The head turned a degree more: what he looks at stays where it was in the room.
        float ahead[3] = {-camera[8], -camera[9], -camera[10]}, head2[12] = {}, camera2[12] = {}, before[3], after[3];
        Rows((gunYaw + off + 0.8f) * kDeg, (gunUp + offUp - 0.6f) * kDeg, (roll + 0.5f) * kDeg, head2);
        std::memcpy(camera2, head2, sizeof(head2));
        TurnToward(aim, kTimes, camera2);
        Seen(camera, head, kTimes, ahead, before);
        Seen(camera2, head2, kTimes, ahead, after);
        still = std::max(still, Apart(before, after));
    }
    Report("p1", "what's under the cross stays where it is, wherever the head is turned", cross < 0.5f && crossFar < 9.0f && unit < 1e-5f,
           "%.2f degrees at most with the head within 15 of it, %.2f within 50", cross, crossFar);
    Report("p2", "a tank a degree off the cross stands 2.65 degrees off it", worstTimes < 0.12f, "%.1f %% off at most, the head within 10", 100.0f * worstTimes);
    Report("p3", "the head turned a degree, the picture stands still in the room", still < 0.20f, "%.3f degrees at most (all of the head's turn drawn: 1.65)", still);
    float same[12] = {}, was[12] = {}, aim[3];
    Way(0.4f, 0.1f, aim);
    Rows(0.9f, 0.2f, 0.1f, same);
    std::memcpy(was, same, sizeof(same));
    const bool untouched = !TurnToward(aim, 1.0f, same) && std::memcmp(was, same, sizeof(same)) == 0;
    // An eye half the eyes' distance off, that much nearer in the zoom: a thing 1.5 m ahead has the same disparity.
    const float ipd = 0.064f, plain = ipd / 1.5f / std::tan(kWide / 2), zoomed = ipd / kTimes / 1.5f / std::tan(Narrowed(kWide, kTimes) / 2);
    Report("p4", "not zoomed nothing is turned; near things as deep as without it", untouched && std::fabs(zoomed / plain - 1.0f) < 1e-3f, "%.4f", zoomed / plain);
}

// The game: a press changes its view after late seconds; with holds the view is in while the key is down; refuses: no answer.
struct Game {
    double late = 0.08;
    bool holds = false, refuses = false;
    bool in = false, key = false;
    double due = -1.0;
    int presses = 0;
    void Step(bool down, double now) {
        if (down && !key)
            ++presses;
        if (!refuses && holds && down != key)
            due = now + late;
        if (!refuses && !holds && down && !key && due < 0.0)
            due = now + late;
        key = down;
        if (due >= 0.0 && now >= due) {
            in = holds ? key : !in;
            due = -1.0;
        }
    }
};

void TheKey() {
    unsigned seed = 5;
    const auto dice = [&] { return static_cast<double>((seed = seed * 1664525u + 1013904223u) >> 8) / 16777216.0; };
    int wrong = 0, extra = 0;
    double longest = 0.0;
    for (int run = 0; run < 2000; ++run) {
        Game g;
        g.late = 0.02 + 0.25 * dice();
        g.in = dice() < 0.3;  // (zoomed as he takes the seat)
        Key k;
        double now = 10.0;
        bool want = false;
        for (int pull = 0; pull < 6; ++pull) {
            want = !want;
            const int before = g.presses;
            const int frames = pull == 5 ? 144 : static_cast<int>(2 + dice() * 60.0);
            double right = 0.0;
            for (int i = 0; i < frames; ++i, now += kFrame) {
                g.Step(KeyStep(k, want, true, g.in, now), now);
                if (g.in != want)
                    right = (i + 1) * kFrame;
            }
            if (pull == 5) {
                longest = std::max(longest, right);
                wrong += g.in != want || k.down;
            }
            extra += g.presses - before > 3;
        }
    }
    Report("k1", "2000 times pulls of every length, the game 0.02 to 0.27 s late, zoomed or not as he sits down: in while held, out once let go", !wrong && !extra && longest < 1.0,
           "%d wrong, %.2f s the longest", wrong, longest);
    {
        Game g;
        Key k;
        double now = 10.0, in = 0.0, out = 0.0;
        for (int i = 0; i < 144; ++i, now += kFrame) {
            g.Step(KeyStep(k, true, true, g.in, now), now);
            in = g.in ? in : (i + 1) * kFrame;
        }
        const int presses = g.presses;
        for (int i = 0; i < 144; ++i, now += kFrame) {
            g.Step(KeyStep(k, false, true, g.in, now), now);
            out = g.in ? (i + 1) * kFrame : out;
        }
        Report("k2", "one press in, one out, each within a tenth of a second", presses == 1 && g.presses == 2 && in < 0.12 && out < 0.12, "%d presses, %.3f s and %.3f s", g.presses, in, out);
    }
    {
        Game g;
        g.refuses = true;
        Key k;
        double now = 10.0;
        int said = 0;
        for (int i = 0; i < 720; ++i, now += kFrame) {
            g.Step(KeyStep(k, true, true, g.in, now), now);
            said += k.said == Said::kNoAnswerYet;
        }
        const int refused = g.presses;
        g.refuses = false;
        for (int i = 0; i < 288; ++i, now += kFrame)
            g.Step(KeyStep(k, true, true, g.in, now), now);
        Report("k3", "a level that takes no zoom: three presses, a rest, again; in as soon as it does", refused <= 12 && said >= 2 && g.in, "%d presses in 10 s, said %d times", refused, said);
        KeyStep(k, false, false, true, now += 1.0);
        bool any = false;
        for (int i = 0; i < 72; ++i)
            any = any || KeyStep(k, false, false, true, now += kFrame);
        Report("k4", "the view not known (a scene's camera): no press", !any);
    }
    {
        Game g;
        g.holds = true;
        g.late = 0.03;
        Key k;
        double now = 10.0;
        int held = 0;
        for (int i = 0; i < 144; ++i, now += kFrame) {
            g.Step(KeyStep(k, true, true, g.in, now), now);
            held += i > 72 && g.in;
        }
        for (int i = 0; i < 72; ++i, now += kFrame)
            g.Step(KeyStep(k, false, true, g.in, now), now);
        Report("k5", "a game where the zoom is held: the key held with the trigger", k.holds && held == 71 && !g.in, "%d of 71", held);
    }
}

// A menu over the zoom: no press reaches the game there. known: whether KeyStep is told so (tankrun::Press).
void InAMenu() {
    double longest = 0.0;
    int presses = 0, said = 0;
    for (int run = 0; run < 100; ++run) {
        Game g;
        Key k;
        double now = 10.0, out = 0.0;
        for (int i = 0; i < 72; ++i, now += kFrame)
            g.Step(KeyStep(k, true, true, g.in, now), now);
        const int before = g.presses;
        for (int i = 0; i < 72 + run * 9; ++i, now += kFrame) {
            presses += KeyStep(k, false, false, g.in, now);
            said += k.said != Said::kNothing;
            g.Step(false, now);
        }
        for (int i = 0; i < 288; ++i, now += kFrame) {
            g.Step(KeyStep(k, false, true, g.in, now), now);
            out = g.in ? (i + 1) * kFrame : out;
        }
        longest = std::max(longest, out);
        presses += g.presses - before != 1;
    }
    Report("k6", "let go in a menu, 1 to 13 s: no press and no line there, out within a tenth of a second after it", !presses && !said && longest < 0.12, "%d, %d, %.3f s", presses, said, longest);
    // "tankzoom 0" written while he's zoomed.
    Game g;
    Key k;
    double now = 10.0;
    bool on = false, plain = false;
    for (int i = 0; i < 288; ++i, now += kFrame) {
        const bool word = i < 100;
        on = Works(word, true, on, g.in, now - k.at);
        g.Step(on && KeyStep(k, word, true, g.in, now), now);
        plain = plain || (!word && !on);
        if (!on)
            k = Key{};
    }
    Report("k7", "the word off with the view in: the mod brings it out, then has the key no more; never outside the driver's seat", !g.in && plain && !on && g.presses == 2 && !Works(true, false, true, true, 0.0) &&
               !Works(false, true, false, true, 0.0), "%d presses", g.presses);
}

void Finer() {
    // The turret as measured, the game's own third while zoomed.
    const auto settled = [](float push, float zoom, float games) {
        tankseat::Turret t;
        const tankseat::Words w;
        tankseat::TurretStick(t, 0, 0, 0.0139f, w, 0, 0, false);
        tankseat::TurretOut o;
        float rate = 0.0f;
        for (int i = 0; i < 288; ++i) {
            o = tankseat::TurretStick(t, push, 0.0f, static_cast<float>(kFrame), w, rate, 0.0f, true, i * 0.1, zoom);
            const float pad = o.rx / 32767.0f;
            rate = 0.0f;
            for (int k = 1; k < static_cast<int>(std::size(tankseat::kTurretPad)); ++k) {
                const auto &a = tankseat::kTurretPad[k - 1], &b = tankseat::kTurretPad[k];
                if (pad > a.pad && pad <= b.pad)
                    rate = (a.rate + (b.rate - a.rate) * (pad - a.pad) / (b.pad - a.pad)) * games;
            }
        }
        return rate;
    };
    const float plain = settled(1.0f, 1.0f, 1.0f), in = settled(1.0f, kTimes, 0.33f), little = settled(0.2f, kTimes, 0.33f), more = settled(1.0f, kTimes, 0.7f), all = settled(1.0f, kTimes, 1.0f);
    Report("t1", "zoomed the turret turns a third as fast; a fifth of a push moves the cross a few metres a second at 600 m", plain > 47.5f && in > 15.0f && in < 17.0f && little > 0.05f &&
               little * kDeg * 600.0f < 6.0f,
           "%.1f a second, %.1f zoomed, a fifth of a push %.2f (%.1f m at 600 m)", plain, in, little, little * kDeg * 600.0f);
    float worst = 0.0f, least = 1000.0f;
    for (float games = 0.30f; games < 1.005f; games += 0.05f) {
        const float r = settled(1.0f, kTimes, games);
        worst = std::max(worst, r), least = std::min(least, r);
    }
    Report("t2", "whatever the game leaves of it, from three tenths to all, the mod takes the rest", worst < 1.25f * 48.0f / kTimes && least > 0.75f * 48.0f / kTimes, "%.1f to %.1f a second; seven tenths %.1f, all %.1f",
           least, worst, more, all);
    // In and out with the stick held over, a game that slows it and one that doesn't: out it's whole at once.
    float after = 1.0f;
    for (float games : {0.33f, 1.0f}) {
        tankseat::Turret t;
        const tankseat::Words w;
        tankseat::TurretStick(t, 0, 0, 0.0139f, w, 0, 0, false);
        float spin = 0.0f;
        for (int i = 0; i < 1440; ++i) {
            const bool in = i / 180 % 2 == 1;
            tankseat::TurretStick(t, 1.0f, 0.0f, static_cast<float>(kFrame), w, spin, 0.0f, true, (i / 6) * 0.083, in ? kTimes : 1.0f);
            spin += (48.0f * t.yaw.share * (in ? games : 1.0f) - spin) * (1.0f - std::exp(-static_cast<float>(kFrame) / 0.2f));
            if (!in)
                after = std::min(after, t.yaw.share);
        }
    }
    Report("t3", "in and out with the stick held: not zoomed the share is never less for it", after == 1.0f, "%.2f", after);
    tankseat::Words w2;
    w2.fine = 2.0f;
    tankseat::Turret t2;
    tankseat::TurretStick(t2, 0, 0, 0.0139f, w2, 0, 0, false);
    for (int i = 0; i < 288; ++i)
        tankseat::TurretStick(t2, 1.0f, 0.0f, static_cast<float>(kFrame), w2, 2.0f * 48.0f / kTimes, 0.0f, true, i * 0.1, kTimes);
    Report("t4", "more asked for by tankfine isn't taken off again", t2.yaw.share == 1.0f, "%.2f", t2.yaw.share);
}

// Fear No Evil's plaza, 2026-12-23, the boost's key held from rest on the straight, some 8 a second: seconds, metres east, metres north.
const float kPlaza[][3] = {
    {0.00f, 0.00f, 0.00f}, {0.10f, 0.00f, 0.00f}, {0.23f, 0.00f, -0.01f}, {0.35f, 0.04f, -0.03f}, {0.48f, 0.17f, -0.09f}, {0.60f, 0.40f, -0.17f},
    {0.73f, 0.72f, -0.27f}, {0.85f, 1.11f, -0.39f}, {0.98f, 1.55f, -0.53f}, {1.10f, 2.00f, -0.67f}, {1.23f, 2.55f, -0.85f}, {1.35f, 3.06f, -1.01f},
    {1.47f, 3.58f, -1.17f}, {1.60f, 4.14f, -1.33f}, {1.72f, 4.72f, -1.49f}, {1.85f, 5.30f, -1.66f}, {1.97f, 5.87f, -1.82f}, {2.10f, 6.52f, -2.00f},
    {2.22f, 7.14f, -2.14f}, {2.34f, 7.85f, -2.31f}, {2.47f, 8.52f, -2.46f}, {2.61f, 9.31f, -2.63f}, {2.73f, 10.12f, -2.81f}, {2.85f, 10.91f, -2.97f},
    {2.98f, 11.74f, -3.15f}, {3.10f, 12.73f, -3.36f}, {3.22f, 13.62f, -3.53f}, {3.34f, 14.55f, -3.71f}, {3.47f, 15.64f, -3.89f},
    {3.59f, 16.71f, -4.06f}, {3.72f, 17.76f, -4.24f}, {3.84f, 18.92f, -4.48f}, {3.97f, 20.00f, -4.74f}, {4.09f, 21.32f, -5.02f},
    {4.20f, 22.31f, -5.21f}, {4.31f, 23.26f, -5.37f}, {4.43f, 24.65f, -5.61f}, {4.55f, 25.91f, -5.85f}, {4.68f, 27.35f, -6.12f},
    {4.80f, 28.86f, -6.40f}, {4.93f, 30.41f, -6.68f}, {5.05f, 32.04f, -6.97f}, {5.17f, 33.61f, -7.24f}, {5.30f, 35.16f, -7.53f},
    {5.42f, 36.43f, -7.76f}, {5.55f, 37.93f, -8.02f}, {5.67f, 39.54f, -8.31f}, {5.79f, 40.93f, -8.56f}, {5.93f, 42.69f, -8.83f},
    {6.06f, 44.23f, -8.98f}, {6.17f, 45.47f, -9.08f}, {6.29f, 46.71f, -9.16f}, {6.41f, 47.89f, -9.25f}, {6.54f, 48.99f, -9.43f},
    {6.66f, 50.06f, -9.66f}, {6.79f, 51.12f, -9.89f}, {6.91f, 52.11f, -10.05f}, {7.04f, 53.22f, -10.22f}, {7.16f, 54.21f, -10.38f},
    {7.28f, 55.29f, -10.54f}, {7.41f, 56.38f, -10.71f}, {7.53f, 57.50f, -10.90f},
};

// The place read as the game gives it: steps of the game's own 30 a second, and the clock's unevenness.
void Uneven() {
    unsigned seed = 11;
    const auto dice = [&] { return static_cast<double>((seed = seed * 1664525u + 1013904223u) >> 8) / 16777216.0; };
    // One click at 9.9 m/s; it gains 1.6 m/s a second up to top; then a minute steady. The pulses in the first 4 s, and after.
    const auto drive = [&](double jitter, bool stepped, float top, int& early, int& late) {
        tankboost::State s;
        tankboost::Feel f;
        double now = 10.0, way = 0.0, v = 9.9, shown = 0.0, due = 0.0;
        early = late = 0;
        for (int i = 0; i < 72 * 64; ++i, now += kFrame) {
            const bool down = tankboost::Step(s, i < 6, 1.0f, true, now);
            v = down && v < top ? v + 1.6 * kFrame : v;
            way += v * kFrame;
            if (!stepped || now >= due)
                shown = way, due = std::max(due + 1.0 / 30.0, now - 1.0 / 30.0);
            const float place[3] = {static_cast<float>(shown), 0.0f, 0.0f};
            const tankboost::Pulse p = tankboost::FeelStep(f, s, place, false, now + (dice() * 2.0 - 1.0) * jitter);
            (i < 72 * 4 ? early : late) += p.amplitude > 0.0f && p.amplitude < 0.4f;
        }
    };
    int least = 1000, most = 0, barred = 0;
    for (double jitter : {0.0, 0.0005, 0.001, 0.002, 0.004})
        for (bool stepped : {false, true})
            for (int run = 0; run < 20; ++run) {
                int early = 0, late = 0;
                drive(jitter, stepped, 13.2f, early, late);
                least = std::min(least, early), most = std::max(most, late);
                drive(jitter, stepped, 9.9f, early, late);
                barred = std::max(barred, early + late);
            }
    Report("b6", "the place in steps, the clock uneven: the pull is felt, a minute's steady drive after it is quiet, and so is one where the level bars the boost", least >= 5 && most <= 2 && barred <= 5,
           "%d pulses at least while it gains; %d at most in the 60 s after; %d at most in 64 s barred", least, most, barred);
    // The plaza's own up to its top (6.2 s: there he began to steer and slow down), then its last second and a bit, as uneven as it was read, over and over.
    tankboost::State s;
    tankboost::Feel f;
    int rows = 0;
    while (rows < static_cast<int>(std::size(kPlaza)) && kPlaza[rows][0] < 6.2f)
        ++rows;
    const int kRows = rows;
    int early = 0, late = 0;
    double now = 10.0;
    float base[2] = {};
    int from = 0;
    double t0 = now;
    for (int lap = 0; lap < 50; ++lap) {
        int row = from;
        const double start = now;
        while (row + 1 < kRows) {
            const double t = kPlaza[from][0] + now - start;
            while (row + 1 < kRows && kPlaza[row + 1][0] <= t)
                ++row;
            const float place[3] = {base[0] + kPlaza[row][1] - kPlaza[from][1], 0.0f, base[1] + kPlaza[row][2] - kPlaza[from][2]};
            tankboost::Step(s, now - t0 < 0.1, 1.0f, true, now);
            const tankboost::Pulse p = tankboost::FeelStep(f, s, place, false, now);
            (now - t0 < 6.0 ? early : late) += p.amplitude > 0.0f && p.amplitude < 0.4f;
            now += kFrame;
        }
        base[0] += kPlaza[kRows - 1][1] - kPlaza[from][1], base[1] += kPlaza[kRows - 1][2] - kPlaza[from][2];
        while (kPlaza[from][0] < 5.0f)
            ++from;
    }
    Report("b7", "the plaza's own drive as read there: the pull from rest to 13 m/s, then its uneven pace for the best part of a minute, quiet", early >= 12 && late <= 3, "%d pulses in 6 s, %d in the %.0f s after",
           early, late, now - t0 - 6.0);
}

void Boost() {
    using tankboost::End;
    const auto run = [](tankboost::State& s, double& now, double seconds, bool click, float push, bool drives = true) {
        bool down = false;
        for (double t = 0.0; t < seconds; t += kFrame, now += kFrame)
            down = tankboost::Step(s, click, push, drives, now);
        return down;
    };
    tankboost::State s;
    double now = 10.0;
    const bool before = run(s, now, 0.5, false, 1.0f), clicked = run(s, now, 0.1, true, 1.0f), kept = run(s, now, 5.0, false, 1.0f), little = run(s, now, 2.0, false, 0.5f),
               wobble = run(s, now, 0.2, false, 0.0f) && run(s, now, 1.0, false, -1.0f * -0.9f), over = run(s, now, 0.4, false, 0.0f), again = run(s, now, 1.0, false, 1.0f);
    Report("b1", "one click keeps it, through a wobble and from forward to back; let go it's over, and pushed again it stays off", !before && clicked && kept && little && wobble && !over && !again);
    run(s, now, 0.1, true, 1.0f), run(s, now, 1.0, false, 1.0f);
    const bool off = run(s, now, 0.5, true, 1.0f), after = run(s, now, 1.0, false, 1.0f), on = run(s, now, 0.1, true, 1.0f);
    Report("b2", "clicked again it's off, as long as that click lasts and after it; the third on again", !off && !after && on);
    s = {};
    const bool held = run(s, now, 3.0, true, 1.0f) && run(s, now, 3.0, true, 0.0f), rest = run(s, now, 0.4, false, 0.0f);
    run(s, now, 0.1, true, 1.0f);
    const bool scene = run(s, now, 0.1, false, 1.0f, false), back = run(s, now, 1.0, false, 1.0f);
    Report("b3", "held in it does what it did, whatever the stick; a scene or the seat left ends it, and it doesn't come back by itself", held && !rest && !scene && !back);
    // The tank from rest: 9.9 m/s without, 13.2 with it (measured), then a steady drive.
    const auto feel = [&](bool moves, bool shot) {
        s = {};
        tankboost::Feel f;
        float place[3] = {}, v = 9.9f;
        int kicks = 0, pulls = 0, late = 0;
        double t0 = now;
        for (int i = 0; i < 72 * 12; ++i, now += kFrame) {
            const bool down = tankboost::Step(s, i < 6, 1.0f, true, now);
            v += moves && down && v < 13.2f ? static_cast<float>(1.6 * kFrame) : 0.0f;
            place[0] += v * static_cast<float>(kFrame);
            const tankboost::Pulse p = tankboost::FeelStep(f, s, place, shot, now);
            kicks += p.amplitude > 0.6f, pulls += p.amplitude > 0.0f && p.amplitude < 0.4f;
            late += p.amplitude > 0.0f && now - t0 > 4.0;
        }
        return kicks * 10000 + pulls * 100 + late;
    };
    const int with = feel(true, false), without = feel(false, false), firing = feel(true, true);
    Report("b4", "a kick as it goes on, the pull while it gains speed, nothing at a steady speed; nothing over a shot", with / 10000 == 1 && with / 100 % 100 >= 5 && with % 100 == 0 && without == 10000 &&
               firing == 0, "%d %d %d", with, without, firing);
    tankseat::Words w;
    const bool def = w.boost.on && w.boost.feel == 1.0f;
    tankseat::ReadWord("tankboost 0", w);
    const bool none = !w.boost.on;
    tankseat::ReadWord("tankboost 1 0.5", w);
    Report("b5", "tankboost on without a line; 0 as before; the second number how strong", def && none && w.boost.on && w.boost.feel == 0.5f);
}

std::string Source(const char* name) {
    std::ifstream file(std::string("src/") + name, std::ios::binary);
    std::string text((std::istreambuf_iterator<char>(file)), {});
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}
void Sources() {
    const std::string views = Source("views.cpp"), camera = Source("camera.cpp"), input = Source("input.cpp"), run = Source("tankrun.cpp"), sky = Source("skyrays.cpp"),
                      hud = Source("hudplacerun.cpp"), runtime = Source("xr_runtime.cpp");
    if (views.empty() || camera.empty() || input.empty() || run.empty()) {
        std::printf("s    SKIP  the sources not read here (run from the project's folder)\n");
        return;
    }
    const auto at = [](const std::string& text, const char* what) { return text.find(what); };
    constexpr size_t kNo = std::string::npos;
    Report("s1", "views.cpp: the picture asked for, then the eyes nearer, the angle narrower, the headset told the same as ever",
           at(views, "mountseat::JetBuild(game,") < at(views, "/ tankrun::Magnify();\n        for (float* m") && at(views, "tankrun::Narrowed(fov));") != kNo &&
               at(views, "drawn = fov;  // (magnified") < at(views, "    g_fov.store(LooksLikeFov(drawn)") && at(views, "g_fov.store(LooksLikeFov(drawn)") != kNo);
    const size_t rows = at(camera, "jetseat::EyeRows(g_frameJet"), turn = at(camera, "tankrun::ZoomTurn(transform);"), pose = camera.find("NoteBuildPose(transform, view.turn, before);", turn);
    Report("s2", "camera.cpp: the turn after the head's, before the build is known by its rows; the body by the head's whole turn",
           rows != kNo && rows < turn && turn < pose && at(camera, "NoteFrameBody(whole, view.turn, mirrored, scripted);") != kNo);
    const size_t quiet = at(input, "if (seated && m.action != &g_fire && m.action != &g_use)\n            down = false;"), zoom = at(input, "down = tankrun::Zoom(down) && !menustate::Up();");
    Report("s3", "input.cpp: the zoom's key after the seats' quiet line, which holds the aim button up; none into a menu", quiet != kNo && zoom != kNo && quiet < zoom);
    Report("s8", "input.cpp: B opens the pause menu with the zoom held: in the driver's seat the right trigger alone is a fight's",
           at(input, "in.trigger = tankrun::g_driving.load(std::memory_order_relaxed) && tankrun::ZoomWord() ? g_rightTriggerNow : std::max(g_leftTrigger, g_rightTriggerNow);") != kNo);
    Report("s6", "tankrun.cpp: the boost by the stick as pushed, before the zoom", at(run, "BoostNow(Now(), now);") != kNo && at(run, "g_leftPush = std::hypot(leftX, leftY);") != kNo);
    Report("s4", "the sky by the angle drawn, the world's markers by the zoom, what hangs on the camera as narrow",
           at(sky, "views::DrawnFov()") != kNo && at(hud, "g_env.head.rows[k] *= c.zoom;") != kNo && at(runtime, "tankrun::Narrowed(wideFov)") != kNo);
    Report("s5", "tankrun.cpp: off the tank and in a scene's camera never", at(run, "g_magnify.store(1.0f, std::memory_order_relaxed);  // (no picture of the tank's") != kNo &&
                                                                               at(run, "crewrun::SeatNow() == crewseats::Seat::kDriver)\n        times =") != kNo);
    Report("s7", "tankrun.cpp: in a menu no press is made or counted; behind another window, and with no wider view, nothing magnified",
           at(run, "< 300 && !menustate::Up();") != kNo && at(run, "g_zoomWaits.load(std::memory_order_relaxed) || !tankzoom::Sound(wanted))\n        times = 1.0f;") != kNo);
}

}  // namespace

int main() {
    Times();
    Picture();
    TheKey();
    InAMenu();
    Finer();
    Boost();
    Uneven();
    Sources();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
