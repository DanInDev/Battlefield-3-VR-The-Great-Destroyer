// Going Hunting's targeting pod on its screen (src/podscreen.h, header only, as src/podrun.cpp and src/xr_runtime.cpp run it), without the game: a
// pretend game that takes the view count a frame later and shows each frame built a frame after that, its frames at 72 a second.
//   o1  when it is on: the pod seat alone, in per-eye stereo, in a level, with a session, the word 1 or 2; every other seat (told by jetseat.h's own Tell:
//       the back seat, another vehicle's entry 2, no seat, "jetseat 0"), the menus, F8's flat picture, "podscreen 0", no session, no soldier: never
//   s1  into the seat: one view asked at the first frame that tells it, the headset on the eyes' last picture till the frames are surely of one view (never
//       a frame of two views on the screen, never a frame of one view as eyes), within 0.1 s
//   s2  out of it: two views asked at once, the screen's last picture till a frame with both eyes' pictures, the same way
//   s3  a read missed 0.2 s (jetseat::HoldStep) switches nothing; seat changes 0.05 s apart for 3 s ask at most one change each 0.3 s
//   s4  a game that never takes the switch: the eyes again within 0.6 s, not asked again till the seat is left; tried afresh at the next sitting
//   s5  no builds at all (a load's black) either way: the wait ends by 0.6 s, never held on
//   s6  F8, or the mode changed, mid-pod: gone at once, both ways; back, the screen again
//   s7  the game back on two views by itself, or the runtime taking no picture: refused, the eyes back
//   s8  a death in the seat (the soldier gone), the seat again after the load: eyes, then the screen again; the session lost: the eyes
//   s9  10 minutes of changes at random: never held longer than 0.6 s, never a wrong kind of frame shown
//   p1  the place: the middle at (0, -0.191, -1.083) from the eyes, facing them, 48.9 by 25.6 degrees; from eyes anywhere; other tilts
//   p2  the words' numbers: defaults, clamped, left out, not finite
//   z1  the zoom told: 0.419 rad out, 0.087 in, others
//   z2  "podzoom toggle": the key as the trigger is; "podzoom hold": in at the pull, out at the letting go, a quick pull, an answer missed, one already zoomed
//   k1  the right stick: nothing at rest, the pad's value from 0.41, the turning (from the game's measured speeds) even with the push zoomed out and in,
//       each axis by its share, no jump over the whole throw, the back seat's map as it was
//   h1  "podscale 2" (podhalf.h) on Windows' software graphics device: the view halved once a build; its finished picture onto the window and an effect with
//       the view's viewport drawn twice as large, the viewport and the scissor put back; the HUD, a blended picture, a picture of another size, a draw into
//       another picture, and everything with the word off left to the game
//   f1  one picture a frame with the pod's screen on never starts a film (filmwatch.h with the count off), and would have without that
//   w1  the wiring, read from src: the count off while the screen is on, the view count, the window's width as in per-eye play, the turn off, the
//       recenter; the words taken before any word they contain (skin.cpp's chain)
// Usage: podscreentest [from the project's folder or a worktree]. The exit code is the number of failed checks.

#include <windows.h>
#include <d3d11.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <random>
#include <string>
#include <utility>
#include <vector>

#include "../src/filmwatch.h"
#include "../src/jetseat.h"
#include "../src/podhalf.h"
#include "../src/podscreen.h"

namespace {

using namespace podscreen;

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

constexpr double kFrame = 1.0 / 72.0;

// The game, and the rules on it: the count asked at one Present is what the next build has; that build is the picture at the Present `depth` later.
struct Game {
    State s;
    In in;
    bool takesSwitch = true, builds = true;
    int depth = 1;
    int count = 2;                      // what the settings say
    std::vector<int> pipe{2, 2, 2, 2};  // the last builds, the newest last
    int wrongShown = 0;                 // frames shown as what they are not
    double held = 0.0, longest = 0.0;
    int asks = 0;
    double lastAsk = -10.0, closest = 1e9;
    Out last;
    Game() {
        in.perEye = in.session = in.soldier = true;
        in.builtViews = 2;
    }
    // One Present.
    Out Frame() {
        in.now += kFrame;
        const int shown = pipe[pipe.size() - 1 - depth];
        in.eyePictures = !builds ? 0 : in.builtViews == 2 ? (shown == 2 ? 2 : 5) : 0;  // (a frame of one view counted while two are built: anything)
        last = Step(s, in);
        if (last.event == Event::kAskedOne || last.event == Event::kAskedTwo) {
            ++asks;
            closest = std::min(closest, in.now - lastAsk);
            lastAsk = in.now;
        }
        if (builds && takesSwitch && last.show == Show::kScreen && shown != 1)
            ++wrongShown;
        if (builds && takesSwitch && last.show == Show::kEyes && in.perEye && shown != 2)
            ++wrongShown;
        const bool hold = last.show == Show::kHoldEyes || last.show == Show::kHoldScreen;
        held = hold ? held + kFrame : 0.0;
        longest = std::max(longest, held);
        if (takesSwitch)
            count = in.perEye && !last.one ? 2 : 1;
        if (builds) {
            pipe.erase(pipe.begin());
            pipe.push_back(count);
            in.builtViews = count;
            ++in.builds;
        }
        return last;
    }
    void Run(double seconds) {
        for (int n = static_cast<int>(seconds / kFrame + 0.5); n > 0; --n)
            Frame();
    }
};

void On() {
    mountgun::SeatRead pod;
    pod.known = true, pod.vehicle = true, pod.controls = false, pod.name = jetseat::kMesh, pod.entry = 2;
    mountgun::SeatRead back = pod, other = pod, none = pod, truck = pod;
    back.entry = 1, back.controls = true;
    other.name = "vehicles/humvee_asrad/humvee_asrad_Mesh";
    none.vehicle = false;
    truck.name = "vehicles/kamaz/kamaz_Mesh", truck.controls = true;
    const auto up = [](bool seat, int word, bool perEye, bool session, bool soldier) {
        Game g;
        Words w;
        SetScreen(w, 1, static_cast<float>(word), 0, 0, 0);
        g.in.podSeat = seat, g.in.wordOn = w.screen != 0, g.in.perEye = perEye, g.in.session = session, g.in.soldier = soldier;
        g.Run(2.0);
        return g.last.show == Show::kScreen && g.last.one && g.wrongShown == 0 ? 1 : g.last.show == Show::kEyes && !g.last.one && g.asks == 0 ? 0 : -1;
    };
    const auto seat = [](const mountgun::SeatRead& r, bool jetseatOn) { return jetseat::Tell(r, jetseatOn) == jetseat::Kind::kPod; };
    const int one = up(seat(pod, true), 1, true, true, true), two = up(seat(pod, true), 2, true, true, true);
    const int off[] = {up(seat(back, true), 1, true, true, true),  up(seat(other, true), 1, true, true, true), up(seat(none, true), 1, true, true, true),
                       up(seat(truck, true), 1, true, true, true), up(seat(pod, false), 1, true, true, true),  up(seat(pod, true), 0, true, true, true),
                       up(seat(pod, true), 1, false, true, true),  up(seat(pod, true), 1, true, false, true),  up(seat(pod, true), 1, true, true, false)};
    int on = 0;
    for (int o : off)
        on += o != 0;
    Report("o1", "on in the pod seat alone; never in the back seat, the Humvee's or the truck's, on foot, with jetseat 0 or podscreen 0, flat, without a session or a soldier",
           one == 1 && two == 1 && on == 0, "podscreen 1: %d, 2: %d; of the %zu others, on: %d", one, two, std::size(off), on);
}

void Switches() {
    for (int depth : {0, 1, 2}) {
        Game g;
        g.depth = depth;
        g.Run(1.0);
        g.in.podSeat = true;
        const Out first = g.Frame();
        const bool asked = first.one && first.event == Event::kAskedOne && first.show == Show::kHoldEyes;
        int frames = 1;
        while (g.last.show != Show::kScreen && frames < 100)
            g.Frame(), ++frames;
        g.Run(60.0);
        Report("s1", "into the pod seat: one view asked at once, the eyes' last picture held, the screen from a frame that has one view, within 0.1 s",
               asked && frames * kFrame <= 0.1 && g.wrongShown == 0 && g.asks == 1 && g.last.show == Show::kScreen,
               "a frame shown %d after its build: %d frames (%.0f ms), wrong frames shown %d", depth, frames, frames * kFrame * 1000.0, g.wrongShown);
        g.in.podSeat = false;
        const Out left = g.Frame();
        const bool back = !left.one && left.event == Event::kAskedTwo && left.show == Show::kHoldScreen;
        frames = 1;
        while (g.last.show != Show::kEyes && frames < 100)
            g.Frame(), ++frames;
        g.Run(42.0);
        Report("s2", "back to the back seat: two views asked at once, the screen's last picture held, the eyes from a frame that has both, within 0.1 s",
               back && frames * kFrame <= 0.1 && g.wrongShown == 0 && g.asks == 2 && g.last.show == Show::kEyes && g.s.why == Why::kLeftSeat,
               "a frame shown %d after its build: %d frames (%.0f ms), wrong frames shown %d", depth, frames, frames * kFrame * 1000.0, g.wrongShown);
    }
    {
        // A read missed, as src/mountseat.cpp holds it.
        Game g;
        jetseat::Hold hold;
        const auto read = [&](bool known) { g.in.podSeat = jetseat::HoldStep(hold, jetseat::Kind::kPod, known, g.in.now) == jetseat::Kind::kPod; };
        for (int i = 0; i < 300; ++i)
            read(!(i >= 200 && i < 214)), g.Frame();
        const bool still = g.asks == 1 && g.last.show == Show::kScreen;
        Game f;
        f.Run(1.0);
        for (int i = 0; i < 216; ++i)
            f.in.podSeat = (i / 4) % 2 == 0, f.Frame();
        f.in.podSeat = true;
        f.Run(1.0);
        Report("s3", "a read missed 0.19 s switches nothing; seat changes every 0.056 s for 3 s: changes asked at least 0.3 s apart, the screen at the end",
               still && f.closest >= kApart - 1e-6 && f.asks <= 12 && f.wrongShown == 0 && f.last.show == Show::kScreen,
               "asked %d time(s) with the read missed; flipping: %d, the closest %.2f s apart, wrong frames shown %d", g.asks, f.asks, f.closest, f.wrongShown);
    }
    {
        Game g;
        g.takesSwitch = false;
        g.in.podSeat = true;
        g.Run(5.0);
        const bool gave = g.last.show == Show::kEyes && !g.last.one && g.s.refused && g.s.why == Why::kNotTaken && g.asks == 1 && g.longest <= 0.6;
        g.in.podSeat = false;
        g.Run(0.5);
        g.takesSwitch = true;
        g.in.podSeat = true;
        g.Run(1.0);
        Report("s4", "a game that keeps drawing two views: the eyes again, not asked again in that sitting; the next sitting tried afresh",
               gave && g.last.show == Show::kScreen, "held %.2f s at the most, then %s; the next sitting %s", g.longest, gave ? "the eyes" : "NOT the eyes",
               g.last.show == Show::kScreen ? "the screen" : "no screen");
    }
    {
        Game g;
        g.Run(1.0);
        g.builds = false;
        g.in.podSeat = true;
        g.Run(3.0);
        const double in = g.longest;
        g.builds = true;
        g.Run(1.0);
        const bool up = g.last.show == Show::kScreen && !g.s.refused;
        g.builds = false;
        g.longest = 0.0;
        g.in.podSeat = false;
        g.Run(3.0);
        const bool eyes = g.last.show == Show::kEyes;
        g.builds = true;
        g.Run(1.0);
        const bool out = g.last.show == Show::kEyes;
        // One more build the old way as it is asked, then none for 3 s (the level's black, the airfield loading): not taken for a game that refuses.
        Game h;
        h.Run(1.0);
        h.in.podSeat = true;
        h.Frame();
        h.in.builtViews = 2, ++h.in.builds;
        h.builds = false;
        h.Run(3.0);
        h.builds = true;
        h.Run(1.0);
        const bool one = h.last.show == Show::kScreen && !h.s.refused;
        Report("s5", "no build at all while a switch waits (a load, a black), or one the old way: the wait ends by 0.6 s, both ways, and the switch stands",
               up && eyes && out && one && in <= 0.6 && g.longest <= 0.6 && h.longest <= 0.6, "in %.2f s (stands %d), out %.2f s (eyes %d), one build first %.2f s (stands %d)", in, up,
               g.longest, eyes && out, h.longest, one);
    }
    {
        Game g;
        g.in.podSeat = true;
        g.Run(1.0);
        g.in.perEye = false;
        const Out f8 = g.Frame();
        g.Run(1.0);
        const bool gone = f8.event == Event::kDropped && f8.show == Show::kEyes && !f8.one && g.last.show == Show::kEyes;
        g.in.perEye = true;
        const Out first = g.Frame();
        g.Run(1.0);
        Report("s6", "F8 in the pod seat: the flat picture at once, none of the screen's; F8 again: the screen again", gone && first.one && g.last.show == Show::kScreen,
               "gone at once %d, back %d", gone, g.last.show == Show::kScreen);
    }
    {
        Game g;
        g.in.podSeat = true;
        g.Run(1.0);
        g.takesSwitch = false;
        g.count = 2;
        g.Run(2.0);
        const bool wentBack = g.s.refused && g.s.why == Why::kWentBack && g.last.show == Show::kEyes && !g.last.one;
        Game h;
        h.in.podSeat = true;
        h.Run(1.0);
        h.in.badHandovers = kBadHandovers;
        h.Run(1.0);
        const bool bad = h.s.refused && h.s.why == Why::kNotHanded && h.last.show == Show::kEyes && !h.last.one && h.wrongShown == 0;
        Report("s7", "the game back on two views by itself, or no picture taken by the runtime: the eyes for the rest of the sitting", wentBack && bad,
               "went back %d, not handed %d", wentBack, bad);
    }
    {
        Game g;
        g.in.podSeat = true;
        g.Run(10.0);
        g.in.soldier = false;
        g.Run(3.0);
        const bool eyes = g.last.show == Show::kEyes && g.s.why == Why::kNoSoldier;
        g.in.podSeat = false, g.builds = false;
        g.Run(8.0);
        g.builds = true, g.in.soldier = true;
        g.Run(0.1);
        g.in.podSeat = true;
        g.Run(1.0);
        const bool again = g.last.show == Show::kScreen;
        g.in.session = false;
        g.Run(1.0);
        Report("s8", "a death in the seat: the eyes; the checkpoint in the seat again: the screen; the VR session lost: two views again",
               eyes && again && g.last.show == Show::kEyes && !g.last.one, "dead %d, again %d, no session %d", eyes, again, g.last.show == Show::kEyes);
    }
    {
        std::mt19937 rng(1221);
        std::uniform_real_distribution<double> at(0.0, 1.0);
        Game g;
        double next = 0.0;
        int changes = 0;
        for (double t = 0.0; t < 600.0; t += kFrame) {
            if (t >= next) {
                next = t + 0.02 + 1.5 * at(rng) * at(rng);
                ++changes;
                const double what = at(rng);
                if (what < 0.6)
                    g.in.podSeat = !g.in.podSeat;
                else if (what < 0.75)
                    g.in.soldier = !g.in.soldier;
                else if (what < 0.9)
                    g.in.session = !g.in.session;
                else
                    g.in.wordOn = !g.in.wordOn;
            }
            g.Frame();
        }
        g.in.podSeat = false, g.in.soldier = g.in.session = g.in.wordOn = true;
        g.Run(1.0);
        Report("s9", "10 minutes of changes at random: never held over 0.6 s, never a frame shown as the other kind, the eyes at the end",
               g.longest <= 0.6 && g.wrongShown == 0 && g.last.show == Show::kEyes && g.asks > 50, "%d changes, %d switches, held %.2f s at the most, wrong frames shown %d",
               changes, g.asks, g.longest, g.wrongShown);
    }
}

void Turned(const float* q, const float* v, float* out) {
    const float x = q[0], y = q[1], z = q[2], w = q[3];
    const float t[3] = {2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])};
    out[0] = v[0] + w * t[0] + y * t[2] - z * t[1];
    out[1] = v[1] + w * t[1] + z * t[0] - x * t[2];
    out[2] = v[2] + w * t[2] + x * t[1] - y * t[0];
}

void Place() {
    const float origin[3] = {}, eyes[3] = {0.12f, 1.31f, -0.2f}, face[3] = {0, 0, 1}, side[3] = {1, 0, 0};
    const Pose p = ScreenPose(origin, kDistance, kTilt), q = ScreenPose(eyes, kDistance, kTilt), up = ScreenPose(origin, 2.0f, -20.0f);
    const auto facing = [&](const Pose& s, const float* from) {
        float n[3], r[3];
        Turned(s.orientation, face, n);
        Turned(s.orientation, side, r);
        float to[3] = {from[0] - s.position[0], from[1] - s.position[1], from[2] - s.position[2]};
        const float length = std::sqrt(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
        const float dot = (n[0] * to[0] + n[1] * to[1] + n[2] * to[2]) / length;
        return dot > 0.99999f && r[0] > 0.99999f;
    };
    const float height = HeightOf(kWidth, 4320, 2160), wide = Degrees(kWidth, kDistance), high = Degrees(height, kDistance);
    const bool at = std::fabs(p.position[0]) < 1e-5f && std::fabs(p.position[1] + 0.191f) < 0.0006f && std::fabs(p.position[2] + 1.083f) < 0.0006f;
    const bool moved = std::fabs(q.position[0] - 0.12f) < 1e-5f && std::fabs(q.position[1] - (1.31f - 0.191f)) < 0.0006f &&
                       std::fabs(q.position[2] - (-0.2f - 1.083f)) < 0.0006f;
    Report("p1", "the screen 1.1 m from the eyes, its middle 10 degrees below them, facing them, level, 48.9 by 25.6 degrees; from eyes elsewhere (after a recenter: 0 0 0)",
           at && moved && facing(p, origin) && facing(q, eyes) && facing(up, origin) && up.position[1] > 0.6f && std::fabs(wide - 48.9f) < 0.1f &&
               std::fabs(high - 25.6f) < 0.1f && HeightOf(1.0f, 0, 5) == 0.0f,
           "(%.3f, %.3f, %.3f), facing %d %d %d, %.1f by %.1f degrees", p.position[0], p.position[1], p.position[2], facing(p, origin), facing(q, eyes), facing(up, origin),
           wide, high);

    Words d, none, far1, near1, odd, tilt, part;
    SetScreen(none, 0, 7, 7, 7, 7);  // ("podscreen" alone)
    SetScreen(far1, 4, 1, 500, 500, 500);
    SetScreen(near1, 4, 1, 0.01f, 0.01f, -90);
    SetScreen(odd, 4, NAN, NAN, INFINITY, NAN);
    SetScreen(tilt, 4, 2, 1.4f, 1.2f, 0);
    SetScreen(part, 2, 1, 1.5f, 0, 0);
    const auto same = [](const Words& a, int s, float dist, float width, float t) { return a.screen == s && a.distance == dist && a.width == width && a.tilt == t; };
    Report("p2", "the words' numbers: the defaults alone or left out, a tilt of 0 kept, distance, width and tilt held within reason, none of them not finite",
           same(d, 1, kDistance, kWidth, kTilt) && same(none, 1, kDistance, kWidth, kTilt) && same(far1, 1, filmwatch::kMostDistance, filmwatch::kMostWidth, kMostTilt) &&
               same(near1, 1, filmwatch::kLeast, filmwatch::kLeast, kLeastTilt) && same(odd, 1, kDistance, kWidth, kTilt) && same(tilt, 2, 1.4f, 1.2f, 0.0f) &&
               same(part, 1, 1.5f, kWidth, kTilt),
           "far %.1f %.1f %.0f, near %.2f %.2f %.0f, not finite %.1f %.1f %.0f", far1.distance, far1.width, far1.tilt, near1.distance, near1.width, near1.tilt, odd.distance,
           odd.width, odd.tilt);
}

void Zooms() {
    Report("z1", "the zoom told from the field of view: 24 degrees out, 5 in, 65 out, nothing unknown",
           ZoomOf(0.419f) == Zoom::kOut && ZoomOf(0.087f) == Zoom::kIn && ZoomOf(1.134f) == Zoom::kOut && ZoomOf(0.0f) == Zoom::kUnknown && ZoomOf(NAN) == Zoom::kUnknown,
           "0.419, 0.087, 1.134, 0, NaN");
    // The game: each fresh press of the key changes the view two frames later (deaf: the first so many presses do nothing).
    struct Pod {
        bool in = false, key = false, told = true;
        int deaf = 0, presses = 0;
        int pending = 0;
        ZoomKey z;
        double now = 0.0;
        void Run(double seconds, bool hold, bool pull) {
            for (int n = static_cast<int>(seconds / kFrame + 0.5); n > 0; --n) {
                now += kFrame;
                if (pending && --pending == 0)
                    in = !in;
                const bool down = ZoomStep(z, hold, pull, !told ? Zoom::kUnknown : in ? Zoom::kIn : Zoom::kOut, now);
                if (down && !key) {
                    ++presses;
                    if (deaf)
                        --deaf;
                    else
                        pending = 2;
                }
                key = down;
            }
        }
    };
    Pod t;
    t.Run(1.0, false, false), t.Run(0.8, false, true);
    const bool in = t.in && t.key;
    t.Run(1.0, false, false);
    const bool stays = t.in;
    t.Run(0.05, false, true), t.Run(1.0, false, false);
    const bool toggle = in && stays && !t.in && t.presses == 2;
    Pod h;
    h.Run(1.0, true, false);
    const bool idle = h.presses == 0;
    h.Run(2.0, true, true);
    const bool held = h.in && h.presses == 1 && !h.key;
    h.Run(1.0, true, false);
    const bool out = !h.in && h.presses == 2;
    h.Run(0.05, true, true), h.Run(1.5, true, false);
    const bool quick = !h.in && h.presses == 4;
    Pod deaf;
    deaf.deaf = 1;
    deaf.Run(1.5, true, true);
    const bool again = deaf.in && deaf.presses == 2;
    deaf.deaf = 100;
    deaf.Run(5.0, true, false);
    const bool stops = deaf.presses == 5;
    Pod zoomed;
    zoomed.in = true;
    zoomed.Run(1.0, true, true);
    const bool already = zoomed.presses == 0 && zoomed.in;
    zoomed.Run(1.0, true, false);
    const bool then = !zoomed.in;
    Pod blind;
    blind.told = false;
    blind.Run(1.0, true, true), blind.Run(1.0, true, false);
    const bool one = blind.presses == 2 && !blind.in;
    Report("z2", "podzoom toggle: a change a pull; hold: in while pulled, out after, a quick pull ends out, a press not answered again (three at most), none when already there",
           toggle && idle && held && out && quick && again && stops && already && then && one,
           "toggle %d; hold: idle %d, held %d, out %d, quick %d, again %d, stops %d, already %d, then %d, view unknown %d", toggle, idle, held, out, quick, again, stops, already,
           then, one);
}

// The pod's turning the game was measured to give for a pad's value (degrees a second, 2026-12-21), as a line through its points.
float Speed(float pad, bool in) {
    if (pad <= 0.41f)
        return 0.0f;
    if (in)
        return 8.0f * (pad - 0.41f) / 0.59f;
    return pad <= 0.48f ? 8.5f * (pad - 0.41f) / 0.07f : 8.5f + 3.0f * (pad - 0.48f) / 0.52f;
}

void Sticks() {
    const float rest = jetseat::kLookRest;
    const auto pad = [&](float x, float y, bool in) {
        short sx = 0, sy = 0;
        Stick(x, y, rest, in, sx, sy);
        return std::pair<float, float>{sx / 32767.0f, sy / 32767.0f};
    };
    bool still = true, steps = true, even = true, backSeat = true;
    for (float v : {0.0f, 0.05f, 0.119f})
        still = still && pad(v, 0, false).first == 0.0f && pad(0, -v, true).second == 0.0f;
    still = still && pad(NAN, 0, false).first == 0.0f && pad(0.0f, 1.0f, false).first == 0.0f;
    float most = 0.0f;
    for (bool in : {false, true}) {
        float was = pad(0.1201f, 0, in).first;
        steps = steps && std::fabs(was - 0.41f) < 0.002f;
        for (float v = 0.125f; v <= 1.0f; v += 0.005f) {
            const float now = pad(v, 0, in).first;
            steps = steps && now >= was && now - was < 0.012f && std::fabs(pad(-v, 0, in).first + now) < 1e-4f && std::fabs(pad(0, v, in).second - now) < 1e-4f;
            was = now;
            const float push = (v - rest) / (1.0f - rest);
            const float wanted = in ? 8.0f * push : push <= kBendAt ? 8.5f * push / kBendAt : 8.5f + 3.0f * (push - kBendAt) / (1.0f - kBendAt);
            const float off = std::fabs(Speed(now, in) - wanted);
            most = std::max(most, off);
        }
        steps = steps && std::fabs(pad(1, 0, in).first - 1.0f) < 0.002f && std::fabs(pad(0, -1.2f, in).second + 1.0f) < 0.002f;
    }
    even = most < 0.05f;
    // A push at 30 degrees up from the side: the pod turns that way (each axis turned by its own value), within 3 degrees, up to two thirds of the throw.
    float worst = 0.0f;
    for (float v = 0.25f; v <= 0.70f; v += 0.05f) {
        const auto [x, y] = pad(v * 0.8660f, v * 0.5f, false);
        worst = std::max(worst, std::fabs(std::atan2(Speed(y, false), Speed(x, false)) * 57.29578f - 30.0f));
    }
    short x = 0, y = 0;
    jetseat::LookStick(0.5f, 0.0f, x, y);
    backSeat = std::fabs(x / 32767.0f - (0.15f + 0.85f * 0.38f / 0.88f)) < 0.001f && y == 0;
    Report("k1", "the right stick in the pod: nothing at rest, from 0.41 of the pad's to its whole, the turning even with the push in both views and along the push",
           still && steps && even && worst < 3.0f && backSeat, "rest %d, steps %d, off the even turning %.3f degrees a second at the most, 30 degrees off by %.2f; the back seat's map as it was %d",
           still, steps, most, worst, backSeat);
}

void Half() {
    ID3D11Device* d = nullptr;
    ID3D11DeviceContext* c = nullptr;
    const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
    if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 1, D3D11_SDK_VERSION, &d, nullptr, &c))) {
        Report("h1", "Windows' software graphics device (WARP)", false, "not made");
        return;
    }
    struct Pic {
        ID3D11RenderTargetView* target = nullptr;
        ID3D11ShaderResourceView* read = nullptr;
    };
    const auto make = [&](UINT w, UINT h) {
        D3D11_TEXTURE2D_DESC td{};
        td.Width = w, td.Height = h, td.MipLevels = td.ArraySize = 1, td.Format = DXGI_FORMAT_R8G8B8A8_UNORM, td.SampleDesc.Count = 1;
        td.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        Pic p;
        ID3D11Texture2D* t = nullptr;
        if (SUCCEEDED(d->CreateTexture2D(&td, nullptr, &t))) {
            d->CreateRenderTargetView(t, nullptr, &p.target);
            d->CreateShaderResourceView(t, nullptr, &p.read);
            t->Release();
        }
        return p;
    };
    const Pic window = make(2048, 1024), view = make(1024, 512), blurred = make(512, 256), letters = make(1000, 512);
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0] = {TRUE, D3D11_BLEND_SRC_ALPHA, D3D11_BLEND_INV_SRC_ALPHA, D3D11_BLEND_OP_ADD, D3D11_BLEND_ONE, D3D11_BLEND_ZERO, D3D11_BLEND_OP_ADD, 15};
    ID3D11BlendState* blend = nullptr;
    d->CreateBlendState(&bd, &blend);
    // One draw: 1 drawn twice as large and all put back, 0 left to the game untouched, -1 anything else.
    const auto draw = [&](const Pic& to, const Pic& from, float w, float h, bool blended, UINT count) {
        const D3D11_VIEWPORT at{0, 0, w, h, 0, 1};
        const D3D11_RECT rect{10, 20, 300, 200};
        c->RSSetViewports(1, &at);
        c->RSSetScissorRects(1, &rect);
        ID3D11ShaderResourceView* none = nullptr;
        c->PSSetShaderResources(2, 1, &none);
        c->OMSetRenderTargets(1, &to.target, nullptr);
        c->PSSetShaderResources(2, 1, &from.read);
        c->OMSetBlendState(blended ? blend : nullptr, nullptr, ~0u);
        D3D11_VIEWPORT during{}, after{};
        D3D11_RECT rects{}, rectAfter{};
        UINT one = 1;
        int drawn = 0;
        const bool done = podhalf::Draw(c, count, [&] {
            ++drawn;
            one = 1, c->RSGetViewports(&one, &during);
            one = 1, c->RSGetScissorRects(&one, &rects);
        });
        one = 1, c->RSGetViewports(&one, &after);
        one = 1, c->RSGetScissorRects(&one, &rectAfter);
        const bool back = after.Width == w && after.Height == h && rectAfter.right == 300 && rectAfter.top == 20;
        if (!done)
            return drawn == 0 && back ? 0 : -1;
        return drawn == 1 && back && during.Width == 2 * w && during.Height == 2 * h && during.TopLeftX == 0 && rects.left == 20 && rects.bottom == 400 ? 1 : -1;
    };
    int32_t port[4] = {0, 0, 2048, 1024};
    podhalf::Smaller(port);
    const bool off = port[2] == 2048 && !podhalf::On() && draw(window, view, 2048, 1024, false, 3) == 0;
    podhalf::Want(true);
    int32_t odd[4] = {0, 157288800, 7, 6}, right[4] = {1024, 0, 1024, 1024};
    podhalf::Smaller(odd), podhalf::Smaller(right);
    const bool kept = odd[2] == 7 && right[2] == 1024 && !podhalf::On();
    podhalf::Smaller(port);
    podhalf::Smaller(port);  // (a build that kept the last one's: once only)
    const bool halved = port[0] == 0 && port[1] == 0 && port[2] == 1024 && port[3] == 512 && podhalf::On();
    const int picture = draw(window, view, 2048, 1024, false, 3), blur = draw(window, blurred, 2048, 1024, false, 6), effect = draw(window, letters, 1024, 512, true, 6);
    const int hud = draw(window, letters, 2048, 1024, true, 6), hudOver = draw(window, view, 2048, 1024, true, 6), letter = draw(window, letters, 2048, 1024, false, 6),
              scene = draw(view, letters, 1024, 512, false, 3), piece = draw(window, view, 400, 300, false, 6), mesh = draw(window, view, 2048, 1024, false, 900);
    podhalf::Want(false);
    const bool over = !podhalf::On() && draw(window, view, 2048, 1024, false, 3) == 0;
    Report("h1", "podscale 2: the view halved once, its picture and its effects onto the window twice as large, everything else and the word off as the game draws it",
           off && kept && halved && picture == 1 && blur == 1 && effect == 1 && !hud && !hudOver && !letter && !scene && !piece && !mesh && over,
           "off %d, odd sizes kept %d, halved %d; picture %d, blurred %d, effect %d; the HUD %d %d %d, a scene's own %d, a piece %d, a mesh %d; off again %d", off, kept, halved, picture,
           blur, effect, hud, hudOver, letter, scene, piece, mesh, over);
    if (blend)
        blend->Release();
    for (const Pic& p : {window, view, blurred, letters}) {
        if (p.target)
            p.target->Release();
        if (p.read)
            p.read->Release();
    }
    c->Release();
    d->Release();
}

std::string Source(const char* name) {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string own = self;
    own = own.substr(0, own.find_last_of("\\/") + 1);
    for (const std::string& path : {std::string("src\\") + name, own + "..\\src\\" + name}) {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            continue;
        std::string text((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        return text;
    }
    return {};
}

void FilmAndWiring() {
    const auto film = [](bool podCounts) {
        Game g;
        g.in.podSeat = true;
        filmwatch::State f;
        int started = 0;
        for (int i = 0; i < 72 * 120; ++i) {
            const Out o = g.Frame();
            const bool busy = o.one || o.show != Show::kEyes;
            started += filmwatch::Step(f, podCounts || !busy, 1, g.in.now * 1000.0) == filmwatch::Change::kStarted;
        }
        return started;
    };
    Report("f1", "2 minutes of one picture a frame in the pod seat: never a film with the count off, one without that", film(false) == 0 && film(true) == 1, "%d; with it on %d",
           film(false), film(true));

    const std::string xr = Source("xr_runtime.cpp"), views = Source("views.cpp"), skin = Source("skin.cpp"), input = Source("input.cpp");
    if (xr.empty() || views.empty() || skin.empty() || input.empty()) {
        std::printf("w1   SKIP the wiring (src\\xr_runtime.cpp, views.cpp, skin.cpp, input.cpp) | not here\n");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    const bool count = has(xr, "FilmStep(perEyeViews && views::RightEyeAtLeft() && !podrun::Busy(),");
    const size_t step = xr.find("podrun::Step(perEye,"), one = xr.find("views::SetOne(podrun::OneView());"), update = xr.find("views::Update(perEye);"),
                 wide = xr.find("window::SetWide(perEye);");
    const bool order = step < one && one < update && update < wide && wide != std::string::npos;  // (the window's width as in per-eye play whatever the pod)
    const bool turn = has(xr, "tankrun::Driving()) && !podrun::OneView()) {");
    const bool room = has(xr, "podrun::RoomMoved();");
    const bool builder = has(views, "SetViewCount(want && !one ? 2 : 1);") && has(views, "camera::SetViewsMode(eyes || g_one.load(std::memory_order_relaxed));") &&
                         views.find("podrun::OnBuild(") < views.find("        MakeEyes(views);");
    const bool zoom = has(input, "podrun::ZoomDown(g_jetRoute.zoom);") && has(input, "if (jet != jetseat::Kind::kPod || !podrun::Stick(") &&
                      has(views, "IsEyeSize(first[2], first[3])");
    // The reader's chain up to the pod's words: none of the words found inside a line (strstr's way) is part of theirs.
    const size_t mine = skin.find("if (podrun::Word(line)) {");
    std::string taken;
    for (size_t at = skin.find("void ReadWeaponSelection() {"); at != std::string::npos && at < mine;) {
        at = skin.find("std::strstr(line, \"", at);
        if (at == std::string::npos || at > mine)
            break;
        at += 19;
        const std::string word = skin.substr(at, skin.find('"', at) - at);
        for (const char* line : {"podscreen 1 1.1 1.0 10", "podscreen 0", "podzoom hold", "podzoom toggle", "podstick 0", "podscale 2"})
            if (std::strstr(line, word.c_str()))
                taken += word + " ";
    }
    size_t reads = 0;
    for (size_t at = skin.find("podrun::WordsRead();"); at != std::string::npos; at = skin.find("podrun::WordsRead();", at + 1))
        ++reads;
    Report("w1", "the wiring: no film counted, the view count then the window as in per-eye play, the turn off, a recenter, the view builder, the zoom, the words",
           count && order && turn && room && builder && zoom && mine != std::string::npos && taken.empty() && reads == 2,
           "count %d, order %d, turn %d, recenter %d, builder %d, zoom, stick and the eyes' size %d, the words' line %d (taken before by: %s), in force %zu times", count, order, turn, room, builder,
           zoom, mine != std::string::npos, taken.empty() ? "none" : taken.c_str(), reads);
}

}  // namespace

int main() {
    On();
    Switches();
    Place();
    Zooms();
    Sticks();
    Half();
    FilmAndWiring();
    std::printf("%d of %d checks failed\n", g_failed, g_counted);
    return g_failed;
}
