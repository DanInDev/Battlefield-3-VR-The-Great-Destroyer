// Going Hunting's jet seats (src/jetseat.h, header only, as src/mountseat.cpp, views.cpp, camera.cpp and input.cpp run it), without the game:
//   k  the seats told: the back seat (entry 1 of the jet's mesh while the player controls it), the pod seat (entry 2, whoever he controls), every other
//      entry, vehicle and read none; weapon.txt "jetseat 0" none; a read missed a moment held, longer let go; k3 a vehicle's seat read without its name
//      or its entry held as a read missed
//   q  the quiet list: everything but the fire, the use button, the recenter and the grips' quick-time presses in both seats; on foot, in a gun's seat and
//      in another vehicle's seat as mountgun.h has them; InVehicle in both
//   f  the jet's frame from its transform (right, up, forward, place): made square, of the game camera's hand, its own right row compared; refused not
//      unit, not square, not finite, too far from the camera; the camera's place in it (the log's right, up, forward)
//   g  the gimbal from the jet's frame and the game camera's rows (yaw about the jet's up, then pitch), with the jet banked, climbing and turned; the
//      head's angles from its orientation; g3 the gimbal read from the game's own rows standing at the head's yaw, their pitch apart (told from the
//      mod's by all nine numbers, never the yaw alone)
//   t  the head's target: yaw within 160, pitch -75 to +35 within 130 of the nose and 0 beyond; past 180 no swing across the back; overhead the yaw kept
//   p  the back seat's picture: the eye's rows the jet's frame turned by the head (R_jet R_head, never levelled: the cockpit stays round the head as the
//      jet rolls), against viewturn.h's own TurnLocal; the head's place squeezed into the cockpit; which cameras take it (a scripted one within 4 m); p4
//      a scripted cockpit shot's body: its turn to the jet's frame turned by the head (not level) taken as it is, the body's views turned by the body lock
//   s  the steering against a simulated gimbal: its angle set by the counts (as measured), a frame's delay, the game camera's 10-frame average, the
//      limits: a step at the right degrees a count, at 4.7 times them (the study's nudge: 300 counts, about 140 degrees), the pitch inverted, a sweep
//      followed, a still head sending nothing, a head's tremor, a game that takes no counts, the game moving the gimbal itself, the limits, the game
//      behind, two frames' delay; never a hunt against the filter, every one settling; s13 the pitch's sector (the yaw out past 130 and back, into
//      its edge and back, the head pitched up) with the game's limit three ways; s14 quick glances over its edge and back, before a rest could come
//      (the second build's rules: the degrees a count from 0.45 and -0.31, learned within 0.5..2 then 0.8..1.25, kept within 0.2..1; a reading none:
//      the head's moves fed forward till the gap)
//   v  the look in flight (LookStep as mountseat.cpp's JetLook runs it, against a simulated jet and game: the gimbal set by the counts a frame late
//      within the game's limits, the camera the average of its last 10 orientations as quaternions, its rows built each frame or only when they change
//      with the mod's left otherwise, the weapon camera as written): v1 the jet turning at 30, 90 and 180 a second three ways with the head still, each
//      jetmeasure: no count, nothing learned, the command where it was; v2 the head turning 60 degrees in such a turn: the gimbal on it within 3 degrees
//      0.5 s after, never 3 past; v3 the deck's rows left, the held reading: followed within a second; v4 the canopy open (the game deaf): probes only;
//      v5 the camera filter's model within 0.2 degrees at 180 a second; v6 nothing learned from a move not read trusted all through; v7 the weapon
//      camera's reading, fresh only; v8 camera.cpp never turns the weapon camera in a jet seat (its source); v9 the look afresh on a new jet or a load;
//      v10 the deck's narrowing pitch never teaches; v11 a death's camera never learned or steered from; v12 the eye at the seat's point; v13 the
//      counts' allowance; v14 a stop found by no answer holds; v15 the learning's windows and the way borne out
//      (s and v: the second build's rule, weapon.txt "jetsteer 1")
//   o  the third build's steering (src/jetsteer.h, weapon.txt "jetsteer 2", the default) against the back seat as its flight showed it: the word; turns
//      at 20 to 120 degrees a second; the game other than measured (its base's lag, the counts' delay, counts lost, 40 to 90 builds a
//      second, stutters); begun in the air with nothing learned, the mouse a quarter to four times this PC's and inverted; scripted moments, a pause menu,
//      a death's camera; looks behind; the game deaf; the deck; the jet's frame jumping
//   r  the flight of 2026-12-21 flown again (tools/testdata/jet_flight.bin)
//   b  the buttons: the flick (past 0.7, back under 0.3; up nothing), each seat's routing (the right trigger fires in both; the left the flares once a
//      pull in the back seat, the zoom held in the pod seat; the flicks 1, 2, 3; the click C in the pod seat), a pull or a push already there as the seat
//      begins waiting to be let go; the right stick as the pad's right stick
//   z  the time
//   c  the aiming circle calm (src/jetcalm.h, weapon.txt "jetcalm"): a still head's tremble, slow and fast turns, against the same without it; the glass's swing
// Usage: jetseattest. The exit code is the number of failed checks.

#include <windows.h>
#undef near  // (windows.h's old words: the checks' own names below)
#undef far

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "../src/jetseat.h"
#include "../src/jetcalm.h"
#include "../src/jetsteer.h"
#include "../src/viewturn.h"
#define HEADMOVE_CORE_ONLY
#include "../src/headmove.h"
#include "owntime.h"

namespace {

using namespace jetseat;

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

// ------------------------------------------------------------------ k: the seats ------------------------------------------------------------------

mountgun::SeatRead ReadOf(bool known, bool vehicle, int entry, const char* name, bool controls) {
    mountgun::SeatRead r;
    r.known = known;
    r.vehicle = vehicle;
    r.entry = entry;
    r.name = name;
    r.controls = controls;
    return r;
}

void Seats() {
    const char* jet = "vehicles/f18_sp03/f16_sp_ride_Mesh";
    const char* humvee = "vehicles/hmmwv/hmmwv_Mesh";
    struct Case {
        const char* what;
        mountgun::SeatRead read;
        bool on;
        Kind want;
    } cases[] = {
        {"the jet's entry 1, he controls it", ReadOf(true, true, 1, jet, true), true, Kind::kBack},
        {"the jet's entry 1, he keeps his soldier", ReadOf(true, true, 1, jet, false), true, Kind::kNone},
        {"the jet's entry 2, he controls it", ReadOf(true, true, 2, jet, true), true, Kind::kPod},
        {"the jet's entry 2, not his +0x3D8", ReadOf(true, true, 2, jet, false), true, Kind::kPod},
        {"the jet's entry 0 (the pilot's)", ReadOf(true, true, 0, jet, true), true, Kind::kNone},
        {"the jet's entry 3", ReadOf(true, true, 3, jet, true), true, Kind::kNone},
        {"the Humvee's entry 1", ReadOf(true, true, 1, humvee, true), true, Kind::kNone},
        {"the Humvee's entry 2", ReadOf(true, true, 2, humvee, true), true, Kind::kNone},
        {"a vehicle not named, entry 1", ReadOf(true, true, 1, nullptr, true), true, Kind::kNone},
        {"a name one letter short", ReadOf(true, true, 1, "vehicles/f18_sp03/f16_sp_ride_Mes", true), true, Kind::kNone},
        {"on foot", ReadOf(true, false, -1, nullptr, false), true, Kind::kNone},
        {"the read not known", ReadOf(false, true, 1, jet, true), true, Kind::kNone},
        {"jetseat 0: the back seat", ReadOf(true, true, 1, jet, true), false, Kind::kNone},
        {"jetseat 0: the pod seat", ReadOf(true, true, 2, jet, true), false, Kind::kNone},
    };
    int wrong = 0;
    char first[160] = "";
    for (const Case& c : cases)
        if (Tell(c.read, c.on) != c.want && !wrong++)
            std::snprintf(first, sizeof(first), "%s: %s", c.what, KindName(Tell(c.read, c.on)));
    Report("k1", "the seats told: the back seat by entry 1 of the jet's mesh while he controls it, the pod seat by entry 2 whoever he controls; every "
                 "other entry, vehicle and read none; jetseat 0 none",
           wrong == 0, "%zu cases, %d wrong%s%s", sizeof(cases) / sizeof(cases[0]), wrong, wrong ? ": " : "", first);
    // A read missed a moment: held 0.25 s, then let go; a known read at once.
    Hold h;
    bool ok = HoldStep(h, Kind::kBack, true, 10.0) == Kind::kBack;
    ok = ok && HoldStep(h, Kind::kNone, false, 10.1) == Kind::kBack && HoldStep(h, Kind::kNone, false, 10.34) == Kind::kBack;
    const bool lapsed = HoldStep(h, Kind::kNone, false, 10.36) == Kind::kNone;
    const bool back = HoldStep(h, Kind::kPod, true, 10.4) == Kind::kPod && HoldStep(h, Kind::kNone, true, 10.41) == Kind::kNone;
    Report("k2", "a read missed for a moment holds the seat 0.25 s; a known read goes at once", ok && lapsed && back, "held %d, let go after 0.25 s %d, known "
           "reads at once %d", ok, lapsed, back);
    // k3: a vehicle's seat read without its name or its entry (seatread::Read's kName, kData, kEntry: still a read to the reader, known, a vehicle) is held
    // as a read missed (Known), as mountseat.cpp's Frame now steps it: a frame of it in the back seat changes nothing; misses running on 0.25 s let the
    // seat go; on foot, or a known seat of another vehicle, at once. (With the reader's known alone, as the first build stepped it, such a frame dropped the
    // seat at once: the review of the jet's first build, 2026-12-18.)
    {
        Hold k;
        const auto step = [&k](const mountgun::SeatRead& r, double t) { return HoldStep(k, Tell(r, true), Known(r), t); };
        const mountgun::SeatRead seated = ReadOf(true, true, 1, jet, true), nameless = ReadOf(true, true, 1, nullptr, true),
                                 entryless = ReadOf(true, true, -1, nullptr, true);
        bool held = step(seated, 20.0) == Kind::kBack;
        held = held && step(nameless, 20.014) == Kind::kBack && step(entryless, 20.028) == Kind::kBack && step(seated, 20.042) == Kind::kBack;
        const bool lapsed2 = step(nameless, 21.0) == Kind::kBack && step(nameless, 21.2) == Kind::kBack && step(nameless, 21.26) == Kind::kNone;
        step(seated, 22.0);
        const bool foot = step(ReadOf(true, false, -1, nullptr, false), 22.014) == Kind::kNone;
        step(ReadOf(true, true, 2, jet, false), 23.0);
        const bool podHeld = step(ReadOf(true, true, 2, nullptr, false), 23.014) == Kind::kPod;
        const bool other = step(ReadOf(true, true, 1, humvee, true), 23.028) == Kind::kNone;
        const bool known = Known(seated) && Known(ReadOf(true, false, -1, nullptr, false)) && !Known(nameless) && !Known(entryless) &&
                           !Known(ReadOf(true, true, -1, jet, true)) && !Known(ReadOf(false, true, 1, jet, true));
        Hold was;
        HoldStep(was, Tell(seated, true), seated.known, 30.0);
        const bool wasDropped = HoldStep(was, Tell(nameless, true), nameless.known, 30.014) == Kind::kNone;
        Report("k3", "a vehicle's seat read without its name or entry is held as a read missed (Known): one frame of it changes nothing, 0.25 s of them let "
                     "the seat go, on foot or another vehicle's seat at once",
               held && lapsed2 && foot && podHeld && other && known,
               "held through a name and an entry missed %d (the pod seat %d), let go after 0.25 s %d, on foot %d, the Humvee %d, Known %d; the reader's known "
               "alone dropped it at once %d",
               held, podHeld, lapsed2, foot, other, known, wasDropped);
    }
}

// ------------------------------------------------------------------ q: the quiet list ------------------------------------------------------------------

void QuietList() {
    int wrong = 0;
    char first[200] = "";
    for (int w = 0; w < mountgun::kWhatCount; ++w) {
        const auto what = static_cast<mountgun::What>(w);
        const bool open = what == mountgun::kFire || what == mountgun::kUse || what == mountgun::kRecenter || what == mountgun::kQuickTimeGrips;
        for (Kind k : {Kind::kBack, Kind::kPod})
            if (Quiet(k, what) == open && !wrong++)
                std::snprintf(first, sizeof(first), "%s in %s", mountgun::WhatName(w), KindName(k));
        if (Quiet(Kind::kNone, what) && !wrong++)
            std::snprintf(first, sizeof(first), "%s with no jet seat", mountgun::WhatName(w));
        // A gun's seat as mountgun.h has it, whatever the jet's; on foot and another seat nothing.
        for (mountgun::State s : {mountgun::State::kOnFoot, mountgun::State::kOtherSeat, mountgun::State::kClimbIn, mountgun::State::kGun})
            if (SeatQuiet(s, Kind::kNone, what) != mountgun::Quiet(s, what) && !wrong++)
                std::snprintf(first, sizeof(first), "%s in state %d", mountgun::WhatName(w), static_cast<int>(s));
        if (SeatQuiet(mountgun::State::kOtherSeat, Kind::kBack, what) != !open && !wrong++)
            std::snprintf(first, sizeof(first), "%s in the back seat (another vehicle's seat to mountgun.h)", mountgun::WhatName(w));
    }
    Report("q1", "the quiet list in both jet seats: everything but the fire, the use button, the recenter and the grips' quick-time presses; a gun's seat, "
                 "on foot and other seats as mountgun.h has them",
           wrong == 0, "%d of %d wrong%s%s", wrong, mountgun::kWhatCount * 8, wrong ? ": " : "", first);
    const bool inVehicle = InVehicle(false, Kind::kBack) && InVehicle(false, Kind::kPod) && !InVehicle(false, Kind::kNone) && InVehicle(true, Kind::kNone);
    Report("q2", "InVehicle in both jet seats, and wherever seatfix has it", inVehicle, "%d", inVehicle);
}

// ------------------------------------------------------------------ f, g: the jet's frame and the gimbal ------------------------------------------------------------------

// A turn by yaw (about up, turning right positive), pitch (up positive) and roll (right wing down positive) of the world's frame: the jet's forward, up
// and right as the game would hold them (right = forward x up, the viewer's right with y up and the camera rows' hand +1).
struct Pose {
    float forward[3], up[3], right[3];
};
Pose PoseOf(float yawDeg, float pitchDeg, float rollDeg) {
    const float y = yawDeg * kDeg, p = pitchDeg * kDeg, r = rollDeg * kDeg;
    // Forward from yaw and pitch: yaw 0 along -z (the camera's way), turning right toward +x.
    Pose o;
    o.forward[0] = std::sin(y) * std::cos(p), o.forward[1] = std::sin(p), o.forward[2] = -std::cos(y) * std::cos(p);
    const float up0[3] = {-std::sin(y) * std::sin(p), std::cos(p), std::cos(y) * std::sin(p)};
    float right0[3];
    Cross3(o.forward, up0, right0);
    // Roll about the forward: right wing down positive.
    for (int i = 0; i < 3; ++i) {
        o.up[i] = up0[i] * std::cos(r) + right0[i] * std::sin(r);
        o.right[i] = right0[i] * std::cos(r) - up0[i] * std::sin(r);
    }
    return o;
}
void TransformOf(const Pose& o, const float* place, float* m16, float rightSign = 1.0f) {
    std::memset(m16, 0, 16 * sizeof(float));
    for (int i = 0; i < 3; ++i) {
        m16[i] = o.right[i] * rightSign;
        m16[4 + i] = o.up[i];
        m16[8 + i] = o.forward[i];
        m16[12 + i] = place[i];
    }
    m16[15] = 1.0f;
}
// The game camera's rows (right, up, back) looking along a gimbal yaw and pitch in the jet.
void CameraRows(const Frame& j, float yawDeg, float pitchDeg, float* rows9) {
    const float y = yawDeg * kDeg, p = pitchDeg * kDeg;
    const float f[3] = {std::sin(y) * std::cos(p), std::sin(p), -std::cos(y) * std::cos(p)};
    const float u[3] = {-std::sin(y) * std::sin(p), std::cos(p), std::cos(y) * std::sin(p)};
    float fw[3], uw[3], back[3], right[3];
    OutOfJet(j, f, fw);
    OutOfJet(j, u, uw);
    for (int i = 0; i < 3; ++i)
        back[i] = -fw[i];
    Cross3(uw, back, right);
    for (int i = 0; i < 3; ++i) {
        rows9[i] = right[i];
        rows9[3 + i] = uw[i];
        rows9[6 + i] = back[i];
    }
}
float Det3(const float* r, const float* u, const float* b) {
    float c[3];
    Cross3(r, u, c);
    return Dot3(c, b);
}

void JetFrame() {
    const float place[3] = {1200.0f, 1000.0f, -3400.0f};
    float eye[3];
    // The camera 1.445 m up and 1.5 m forward in a level jet.
    {
        const Pose o = PoseOf(37.0f, 0.0f, 0.0f);
        for (int i = 0; i < 3; ++i)
            eye[i] = place[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
        float m[16];
        TransformOf(o, place, m);
        Frame j;
        const FrameWhy why = FrameOf(m, eye, 1, j);
        float off[3] = {};
        if (why == FrameWhy::kOk)
            CameraInJet(j, eye, off);
        const float det = Det3(j.right, j.up, j.back);
        const bool ok = why == FrameWhy::kOk && std::fabs(off[0]) < 1e-3f && std::fabs(off[1] - 1.445f) < 1e-3f && std::fabs(off[2] - 1.5f) < 1e-3f &&
                        std::fabs(det - 1.0f) < 1e-4f && std::fabs(j.rightDot - 1.0f) < 1e-4f;
        Report("f1", "a level jet's frame: the camera's place in it right 0, up 1.445, forward 1.5 (the study's); its rows of the camera's hand, its own right "
                     "the viewer's",
               ok, "%s; right %.4f up %.4f forward %.4f; det %.4f; its right row %.3f", FrameWhyName(why), off[0], off[1], off[2], det, j.rightDot);
    }
    // Banked, climbing, turned: its back the forward's opposite, its up the transform's, everything square; a mirrored hand mirrors the right only.
    {
        const Pose o = PoseOf(-120.0f, 25.0f, 60.0f);
        for (int i = 0; i < 3; ++i)
            eye[i] = place[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
        float m[16];
        TransformOf(o, place, m);
        Frame j, mirrored;
        const bool ok = FrameOf(m, eye, 1, j) == FrameWhy::kOk && FrameOf(m, eye, -1, mirrored) == FrameWhy::kOk;
        float worst = 0.0f;
        for (int i = 0; i < 3; ++i) {
            worst = std::max(worst, std::fabs(j.back[i] + o.forward[i]));
            worst = std::max(worst, std::fabs(j.up[i] - o.up[i]));
            worst = std::max(worst, std::fabs(j.right[i] - o.right[i]));
            worst = std::max(worst, std::fabs(mirrored.right[i] + o.right[i]));
        }
        const float det = Det3(j.right, j.up, j.back), detMirrored = Det3(mirrored.right, mirrored.up, mirrored.back);
        // The transform's right row stored the other way round: the frame the same, its rightDot -1.
        float m2[16];
        TransformOf(o, place, m2, -1.0f);
        Frame j2;
        const bool other = FrameOf(m2, eye, 1, j2) == FrameWhy::kOk && std::fabs(j2.rightDot + 1.0f) < 1e-4f &&
                           std::fabs(Dot3(j2.right, j.right) - 1.0f) < 1e-5f;
        Report("f2", "a jet turned 120 left, climbing 25, banked 60: its frame square and of the camera's hand (mirrored with a mirrored camera); a right row "
                     "stored the other way round changes nothing but rightDot",
               ok && worst < 1e-4f && std::fabs(det - 1.0f) < 1e-4f && std::fabs(detMirrored + 1.0f) < 1e-4f && other,
               "made %d, the axes off by %.6f at most, det %.4f, mirrored %.4f, the other right row %d", ok, worst, det, detMirrored, other);
    }
    // Refused: not unit, not square, not finite, too far.
    {
        const Pose o = PoseOf(10.0f, 5.0f, 3.0f);
        for (int i = 0; i < 3; ++i)
            eye[i] = place[i] + 1.445f * o.up[i];
        float m[16], bad[16];
        TransformOf(o, place, m);
        Frame j;
        std::memcpy(bad, m, sizeof(bad));
        for (int i = 0; i < 3; ++i)
            bad[4 + i] *= 1.03f;
        const FrameWhy unit = FrameOf(bad, eye, 1, j);
        std::memcpy(bad, m, sizeof(bad));
        for (int i = 0; i < 3; ++i)
            bad[4 + i] = o.up[i] + 0.03f * o.forward[i];
        Normalize3(bad + 4);
        const FrameWhy square = FrameOf(bad, eye, 1, j);
        std::memcpy(bad, m, sizeof(bad));
        bad[9] = std::numeric_limits<float>::quiet_NaN();
        const FrameWhy finite = FrameOf(bad, eye, 1, j);
        std::memcpy(bad, m, sizeof(bad));
        bad[12] = eye[0] + 51.0f, bad[13] = eye[1], bad[14] = eye[2];
        const FrameWhy far = FrameOf(bad, eye, 1, j);
        std::memcpy(bad, m, sizeof(bad));
        bad[12] = eye[0], bad[13] = eye[1] - 49.0f, bad[14] = eye[2];
        const FrameWhy near = FrameOf(bad, eye, 1, j);
        std::memcpy(bad, m, sizeof(bad));
        for (int i = 0; i < 3; ++i)
            bad[4 + i] *= 1.015f;  // (within the slack: taken, made unit)
        const FrameWhy slack = FrameOf(bad, eye, 1, j);
        const bool ok = unit == FrameWhy::kNotUnit && square == FrameWhy::kNotSquare && finite == FrameWhy::kNotFinite && far == FrameWhy::kFar &&
                        near == FrameWhy::kOk && slack == FrameWhy::kOk && std::fabs(std::sqrt(Dot3(j.up, j.up)) - 1.0f) < 1e-5f;
        Report("f3", "a transform refused: an axis 3% long, two axes 1.7 degrees off square, a NaN, its place 51 m from the camera; taken 49 m off and 1.5% long "
                     "(made unit)",
               ok, "%s, %s, %s, %s; %s, %s", FrameWhyName(unit), FrameWhyName(square), FrameWhyName(finite), FrameWhyName(far), FrameWhyName(near),
               FrameWhyName(slack));
    }
}

void GimbalAngles() {
    const float place[3] = {-500.0f, 900.0f, 250.0f};
    float worst = 0.0f;
    int n = 0;
    for (float jy : {0.0f, 75.0f, -160.0f})
        for (float jp : {-20.0f, 0.0f, 30.0f})
            for (float jr : {-70.0f, 0.0f, 45.0f}) {
                const Pose o = PoseOf(jy, jp, jr);
                float m[16], eye[3];
                for (int i = 0; i < 3; ++i)
                    eye[i] = place[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
                TransformOf(o, place, m);
                Frame j;
                if (FrameOf(m, eye, 1, j) != FrameWhy::kOk) {
                    worst = 999.0f;
                    continue;
                }
                for (float gy : {-159.0f, -90.0f, -10.0f, 0.0f, 33.0f, 140.0f})
                    for (float gp : {-74.0f, -30.0f, 0.0f, 20.0f, 34.0f}) {
                        float rows[9], yaw = 0.0f, pitch = 0.0f;
                        CameraRows(j, gy, gp, rows);
                        if (!Gimbal(j, rows, yaw, pitch)) {
                            worst = 999.0f;
                            continue;
                        }
                        worst = std::max(worst, std::max(std::fabs(yaw - gy), std::fabs(pitch - gp)));
                        ++n;
                    }
            }
    Report("g1", "the gimbal told from the jet's frame and the camera's rows (R_jet^T R_camera: yaw about the jet's up, then pitch), the jet turned, "
                 "climbing, diving and banked either way",
           worst < 0.01f, "%d cases, %.5f degrees off at most", n, worst);
    // The head's angles: OpenXR's turn about +y by +a is a turn left (yaw -a here); about +x by +b a look up.
    float worstHead = 0.0f;
    for (float a : {-170.0f, -45.0f, 0.0f, 30.0f, 120.0f})
        for (float b : {-60.0f, -10.0f, 0.0f, 25.0f, 70.0f}) {
            const float qy[4] = {0.0f, std::sin(a * kDeg / 2), 0.0f, std::cos(a * kDeg / 2)}, qp[4] = {std::sin(b * kDeg / 2), 0.0f, 0.0f, std::cos(b * kDeg / 2)};
            float q[4];
            viewturn::QuatMul(qy, qp, q);
            float yaw = 0.0f, pitch = 0.0f;
            HeadAngles(q, yaw, pitch);
            worstHead = std::max(worstHead, std::max(std::fabs(mountgun::WrapDegrees(yaw + a)), std::fabs(pitch - b)));
        }
    Report("g2", "the head's angles from its orientation: a turn right positive, a look up positive", worstHead < 0.01f, "%.5f degrees off at most",
           worstHead);
    // g3: the gimbal read from the game's own rows, which views.cpp tells from the mod's left at the build before by their nine numbers alone
    // (headmove::ArmRowsAlike, mountseat::JetBuild's rowsLeft). Straight and level flight, the gimbal's yaw within 0.004 degrees of the head's as the
    // steering keeps them, the head nodded 20 up and the gimbal level: headmove::ArmRowsStale's yaw alone called the game's rows the mod's, and no gimbal
    // was read while the yaws stood together (the review of the jet's first build, 2026-12-18); the nine numbers tell them apart, and the gimbal read from
    // them is the game's. The mod's own rows left exactly as they were: both call them the mod's.
    {
        const Pose o = PoseOf(70.0f, 0.0f, 0.0f);
        float m[16], eye[3];
        for (int i = 0; i < 3; ++i)
            eye[i] = place[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
        TransformOf(o, place, m);
        Frame j;
        const bool framed = FrameOf(m, eye, 1, j) == FrameWhy::kOk;
        const float headYaw = 20.004f, headPitch = 20.0f;
        const float qy[4] = {0.0f, std::sin(-headYaw * kDeg / 2), 0.0f, std::cos(-headYaw * kDeg / 2)},
                    qp[4] = {std::sin(headPitch * kDeg / 2), 0.0f, 0.0f, std::cos(headPitch * kDeg / 2)};
        float q[4], eyeRows[16] = {}, left[9], game[9];
        viewturn::QuatMul(qy, qp, q);
        EyeRows(j, q, eyeRows);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                left[3 * r + i] = eyeRows[4 * r + i];
        CameraRows(j, 20.0f, 0.0f, game);
        float yaw = 0.0f, pitch = 0.0f;
        const bool read = Gimbal(j, game, yaw, pitch);
        const bool staleByYaw = headmove::ArmRowsStale(game, left), alike = headmove::ArmRowsAlike(game, left);
        const bool ownLeft = headmove::ArmRowsAlike(left, left) && headmove::ArmRowsStale(left, left);
        float nudged[9];
        std::memcpy(nudged, left, sizeof(nudged));
        nudged[4] += 3e-4f;  // (one number of the nine 3e-4 off: the game's, if the game built it)
        const bool nudgedApart = !headmove::ArmRowsAlike(nudged, left);
        Report("g3", "the gimbal read from the game's own rows when their yaw is the head's to 0.004 degrees and their pitch 20 apart (the nine numbers tell "
                     "them from the mod's, where the yaw alone took them for the mod's); the mod's own rows left as they were never read",
               framed && read && std::fabs(yaw - 20.0f) < 0.01f && std::fabs(pitch) < 0.01f && staleByYaw && !alike && ownLeft && nudgedApart,
               "the yaw alone said the mod's %d, the nine numbers %d; the gimbal read yaw %.3f pitch %.3f; the mod's own: %d; one number 3e-4 off told apart %d",
               staleByYaw, alike, yaw, pitch, ownLeft, nudgedApart);
    }
}

// ------------------------------------------------------------------ t: the head's target ------------------------------------------------------------------

void Targets() {
    struct Case {
        float yaw, pitch, wantYaw, wantPitch;
    } cases[] = {{0, 0, 0, 0},         {30, 20, 30, 20},    {-100, 40, -100, 35}, {-129, 34, -129, 34}, {131, 34, 131, 0},
                 {150, -80, 150, -75}, {175, 10, 160, 0},   {-175, -10, -160, -10}, {90, -74, 90, -74}};
    int wrong = 0;
    char first[160] = "";
    for (const Case& c : cases) {
        Target t;
        float y = 0.0f, p = 0.0f;
        TargetStep(t, c.yaw, c.pitch, y, p);
        if ((std::fabs(y - c.wantYaw) > 1e-4f || std::fabs(p - c.wantPitch) > 1e-4f) && !wrong++)
            std::snprintf(first, sizeof(first), "the head at %.0f %.0f: %.1f %.1f", c.yaw, c.pitch, y, p);
    }
    Report("t1", "the target within the gimbal's limits: yaw 160 each way, pitch -75 to +35 within 130 of the nose and to 0 beyond", wrong == 0,
           "%zu cases, %d wrong%s%s", sizeof(cases) / sizeof(cases[0]), wrong, wrong ? ": " : "", first);
    // Round past 180 to the right and back: the target holds +160 (never -160) till the head is back within 150 of the nose on the other side.
    Target t;
    float y = 0.0f, p = 0.0f, worstJump = 0.0f, last = 0.0f;
    bool stayed = true;
    for (int i = 0; i <= 400; ++i) {
        const float head = mountgun::WrapDegrees(static_cast<float>(i));  // 0 .. 400 degrees round to the right
        TargetStep(t, head, 0.0f, y, p);
        if (i > 0)
            worstJump = std::max(worstJump, std::fabs(y - last));
        last = y;
        if (i >= 160 && i <= 210 && y != 160.0f)
            stayed = false;
    }
    // ... the swing comes once the head is back within 150 of the nose (round past 210: -150), never at 180.
    const bool swungLate = worstJump > 300.0f && y == 40.0f;
    Target t2;
    float y2 = 0.0f, p2 = 0.0f;
    TargetStep(t2, 20.0f, 0.0f, y2, p2);
    TargetStep(t2, 140.0f, 85.0f, y2, p2);  // (straight up: the yaw kept)
    const bool overhead = y2 == 20.0f && p2 == kPitchHigh;
    Report("t2", "a head turned round past 180: no swing across the back (+160 held till it's 150 round the other side); straight up its yaw kept",
           stayed && swungLate && overhead, "held %d, the one swing %.0f degrees at 210 (ends at %.0f), overhead %d", stayed, worstJump, y, overhead);
}

// ------------------------------------------------------------------ p: the picture ------------------------------------------------------------------

// A view's per-view upload (352 bytes) as the game makes the body's: a camera's rows (right, up, back) at an eye, the view (its rows, its translation),
// a perspective projection of fovDeg (its w row 0 0 -1 0: the view's z row the camera's back row), the view-projection and the one for points less the
// eye (as viewturn.h makes them again), the eye at +320; the rest 0.
void BodyUpload(float* f, const float* rows9, const double* eye, float fovDeg) {
    std::memset(f, 0, viewturn::kPerViewBytes);
    float* view = f + viewturn::kViewAt;
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            view[4 * r + i] = rows9[3 * r + i];
        view[4 * r + 3] = static_cast<float>(-(rows9[3 * r] * eye[0] + rows9[3 * r + 1] * eye[1] + rows9[3 * r + 2] * eye[2]));
    }
    view[15] = 1.0f;
    float* p = f + viewturn::kProjectionAt;
    const float scale = 1.0f / std::tan(fovDeg * kDeg / 2.0f), nearPlane = 0.06f, farPlane = 5000.0f;
    p[0] = scale, p[5] = scale;
    p[10] = -farPlane / (farPlane - nearPlane), p[11] = -farPlane * nearPlane / (farPlane - nearPlane);
    p[14] = -1.0f;
    viewturn::Mul4(p, view, f + viewturn::kViewProjectionAt);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            f[viewturn::kFromEyeAt + 4 * r + c] = p[4 * r] * view[c] + p[4 * r + 1] * view[4 + c] + p[4 * r + 2] * view[8 + c];
        f[viewturn::kFromEyeAt + 4 * r + 3] = p[4 * r + 3];
    }
    for (int i = 0; i < 3; ++i)
        f[viewturn::kEyeAt + i] = static_cast<float>(eye[i]);
}

void Picture() {
    const float place[3] = {300.0f, 1000.0f, 700.0f};
    float worst = 0.0f, worstDet = 0.0f, worstLevel = 0.0f;
    int n = 0;
    for (float jr : {0.0f, 35.0f, -80.0f})
        for (float jp : {0.0f, 20.0f})
            for (float hy : {0.0f, 40.0f, -100.0f})
                for (float hp : {0.0f, -30.0f, 20.0f}) {
                    const Pose o = PoseOf(15.0f, jp, jr);
                    float m[16], eye[3];
                    for (int i = 0; i < 3; ++i)
                        eye[i] = place[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
                    TransformOf(o, place, m);
                    Frame j;
                    FrameOf(m, eye, 1, j);
                    const float qy[4] = {0.0f, std::sin(-hy * kDeg / 2), 0.0f, std::cos(-hy * kDeg / 2)},
                                qp[4] = {std::sin(hp * kDeg / 2), 0.0f, 0.0f, std::cos(hp * kDeg / 2)};
                    float q[4];
                    viewturn::QuatMul(qy, qp, q);
                    float mine[16] = {}, theirs[16] = {};
                    for (int i = 0; i < 3; ++i) {
                        theirs[i] = j.right[i], theirs[4 + i] = j.up[i], theirs[8 + i] = j.back[i];
                    }
                    EyeRows(j, q, mine);
                    viewturn::TurnLocal(theirs, q);
                    for (int k = 0; k < 12; ++k)
                        worst = std::max(worst, std::fabs(mine[k] - theirs[k]));
                    worstDet = std::max(worstDet, std::fabs(Det3(mine, mine + 4, mine + 8) - 1.0f));
                    // The eye's view in the jet is the head's look in the room: the picture turns with the jet, never levelled.
                    const float view[3] = {-mine[8], -mine[9], -mine[10]};
                    float in[3], yaw = 0.0f, pitch = 0.0f;
                    IntoJet(j, view, in);
                    AnglesOf(in, yaw, pitch);
                    worstLevel = std::max(worstLevel, std::max(std::fabs(yaw - hy), std::fabs(pitch - hp)));
                    ++n;
                }
    Report("p1", "the eye's rows: the jet's frame turned by the head (R_jet R_head), as viewturn.h's TurnLocal turns a camera, of the camera's hand; the "
                 "eye's look in the jet the head's in the room, the jet banked and climbing (no horizon levelling)",
           worst < 1e-5f && worstDet < 1e-4f && worstLevel < 0.01f, "%d cases: rows %.7f off at most, det %.6f off, the look %.5f degrees off", n, worst,
           worstDet, worstLevel);
    // The head's place squeezed into the cockpit: one to one to 0.20 m, never past 0.30 m.
    const float a[3] = {0.05f, -0.10f, 0.08f}, b[3] = {0.0f, 0.0f, -0.6f}, c[3] = {0.0f, 0.25f, 0.0f};
    float oa[3], ob[3], oc[3];
    HeadOffset(a, oa);
    HeadOffset(b, ob);
    HeadOffset(c, oc);
    const float nan[3] = {std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f};
    float on[3];
    HeadOffset(nan, on);
    const bool squeeze = std::fabs(oa[0] - a[0]) < 1e-6f && std::fabs(oa[1] - a[1]) < 1e-6f && std::fabs(oa[2] - a[2]) < 1e-6f && ob[2] < -0.29f &&
                         ob[2] > -0.30f && oc[1] > 0.20f && oc[1] < 0.25f && on[0] == 0.0f && on[1] == 0.0f && on[2] == 0.0f;
    Report("p2", "the head's place in the cockpit: one to one within 0.20 m, squeezed toward 0.30 m (0.6 m forward shows %.3f), nothing for a place not known",
           squeeze, "a lean %.3f %.3f %.3f as it is; 0.6 m: %.3f; 0.25 m up: %.3f", oa[0], oa[1], oa[2], ob[2], oc[1]);
    // Which cameras take the picture: the player's kind always, a scripted one within 4 m of the jet's place, nothing else.
    Frame j;
    for (int i = 0; i < 3; ++i)
        j.place[i] = place[i];
    const float near[3] = {place[0] + 1.0f, place[1] + 3.0f, place[2] + 2.0f}, far[3] = {place[0] + 30.0f, place[1], place[2]};
    const bool which = PictureFor(1, far, j) && PictureFor(2, near, j) && !PictureFor(2, far, j) && !PictureFor(0, near, j);
    Report("p3", "the jet's picture for the player's camera always, a scripted camera within 4 m of the jet (its cockpit shots), never one outside it",
           which, "%d", which);
    // p4: a scripted cockpit shot given the jet's picture, the player's body with it (camera.cpp's jet branch; the review of the jet's first build,
    // 2026-12-18: the body's views had been left as the game made them there, fixed in the picture and swimming with the head). The turn from the scripted
    // camera's rows (rolled and pitched with the jet) to the jet's frame turned by the head (R_jet R_head: not level, not about any upright) is one
    // viewturn.h takes as it is: OwnFrameTurn gives it, TurnWith brings the scripted camera's rows to the eye's. As skin.cpp's body lock runs it
    // (LockBodyPerView), the main view's upload (the eye's rows in the world) names the build, the body's own view (made by the game from the scripted
    // camera, in the arms' space) comes out with the eye's rows, its eye and its products made again, and a view 6 degrees off the scripted camera (as
    // the study logged the first-person camera +0x930) comes out as TurnWith turns the first-person camera: the two kept in step.
    {
        const Pose o = PoseOf(40.0f, 20.0f, 60.0f);  // the jet turned 40 right, climbing 20, banked 60
        const float jetAt[3] = {800.0f, 1100.0f, -2200.0f};
        float m[16], eye[3];
        for (int i = 0; i < 3; ++i)
            eye[i] = jetAt[i] + 1.445f * o.up[i] + 1.5f * o.forward[i];
        TransformOf(o, jetAt, m);
        Frame jet;
        const bool framed = FrameOf(m, eye, 1, jet) == FrameWhy::kOk;
        // The scripted camera at the back seat's eye, 15 right of the nose and 10 down in the jet, its w lanes filled (a scripted camera's are).
        float rows9[9], before[16] = {};
        CameraRows(jet, 15.0f, -10.0f, rows9);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                before[4 * r + i] = rows9[3 * r + i];
        before[3] = 0.10f, before[7] = -0.21f, before[11] = 0.97f;
        for (int i = 0; i < 3; ++i)
            before[12 + i] = eye[i];
        before[15] = 1.0f;
        const bool scripted = viewturn::Classify(before, true) == viewturn::kScripted;
        // The head turned 50 right and 15 up: the eye's rows (EyeRows on the scripted camera, its place and w lanes kept).
        const float qy[4] = {0.0f, std::sin(-50.0f * kDeg / 2), 0.0f, std::cos(-50.0f * kDeg / 2)}, qp[4] = {std::sin(15.0f * kDeg / 2), 0.0f, 0.0f,
                                                                                                         std::cos(15.0f * kDeg / 2)};
        float q[4], after[16];
        viewturn::QuatMul(qy, qp, q);
        std::memcpy(after, before, sizeof(after));
        EyeRows(jet, q, after);
        // The turn, as camera.cpp's NoteBodyTurn notes it for the body lock.
        camera::BodyTurn b;
        b.build = 1;
        const bool taken = viewturn::OwnFrameTurn(before, after, b.turn);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i) {
                b.before[3 * r + i] = before[4 * r + i];
                b.after[3 * r + i] = after[4 * r + i];
            }
        for (int i = 0; i < 3; ++i)
            b.place[i] = before[12 + i];
        float copy[16], rowsOff = 0.0f;
        std::memcpy(copy, before, sizeof(copy));
        const bool turnedWith = viewturn::TurnWith(copy, before, after);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                rowsOff = std::max(rowsOff, std::fabs(copy[4 * r + i] - after[4 * r + i]));
        // The first-person camera 6 degrees off the scripted camera (pitched 6 more), turned with it.
        float fp[16] = {}, fpRows[9];
        CameraRows(jet, 15.0f, -4.0f, fpRows);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                fp[4 * r + i] = fpRows[3 * r + i];
        fp[15] = 1.0f;
        const bool fpTurned = viewturn::TurnWith(fp, before, after);
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                b.firstPerson[3 * r + i] = fp[4 * r + i], b.firstPersonMade[3 * r + i] = fpRows[3 * r + i];
        // The uploads: the main view's (the eye's rows at the camera's place in the world, the picture's 106 degrees), then the body's own (the scripted
        // camera's rows, its eye in the arms' space as the study logged one, the game's 65), then a view 6 degrees off it.
        float mainUpload[viewturn::kPerViewBytes / 4], bodyUpload[viewturn::kPerViewBytes / 4], offUpload[viewturn::kPerViewBytes / 4];
        const double worldEye[3] = {eye[0], eye[1], eye[2]}, armsEye[3] = {0.153, 2.294, 0.260};
        float afterRows[9];
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i)
                afterRows[3 * r + i] = after[4 * r + i];
        BodyUpload(mainUpload, afterRows, worldEye, 105.9f);
        BodyUpload(bodyUpload, rows9, armsEye, 65.0f);
        BodyUpload(offUpload, fpRows, armsEye, 65.0f);
        viewturn::BodyPick pick;
        viewturn::BodyView v;
        viewturn::PerViewFault fault = viewturn::kPerViewOk;
        const viewturn::BodyVerdict mainVerdict = viewturn::LockBodyPerView(mainUpload, &b, 1, pick, v, fault);
        const viewturn::BodyVerdict bodyVerdict = viewturn::LockBodyPerView(bodyUpload, &b, 1, pick, v, fault);
        viewturn::BodyView offView;
        const viewturn::BodyVerdict offVerdict = viewturn::LockBodyPerView(offUpload, &b, 1, pick, offView, fault);
        float bodyOff = 0.0f, offOff = 0.0f;
        for (int r = 0; r < 3; ++r)
            for (int i = 0; i < 3; ++i) {
                bodyOff = std::max(bodyOff, std::fabs(bodyUpload[viewturn::kViewAt + 4 * r + i] - after[4 * r + i]));
                offOff = std::max(offOff, std::fabs(offUpload[viewturn::kViewAt + 4 * r + i] - fp[4 * r + i]));
            }
        viewturn::BodyView again;
        const bool readAgain = viewturn::ReadPerView(bodyUpload, again) == viewturn::kPerViewOk;
        const double eyeOff = std::sqrt((again.eye[0] - armsEye[0]) * (again.eye[0] - armsEye[0]) + (again.eye[1] - armsEye[1]) * (again.eye[1] - armsEye[1]) +
                                        (again.eye[2] - armsEye[2]) * (again.eye[2] - armsEye[2]));
        // (not level: the eye's right row has a part along the world's up)
        const float tilt = std::asin(std::fabs(after[1])) / kDeg;
        const bool ok = framed && scripted && taken && turnedWith && rowsOff < 1e-4f && fpTurned && mainVerdict == viewturn::kMainView && pick.named &&
                        bodyVerdict == viewturn::kBodyTurned && bodyOff < 2e-4f && readAgain && eyeOff < 1e-4 && offVerdict == viewturn::kBodyTurned &&
                        offOff < 2e-4f && tilt > 10.0f;
        Report("p4", "a scripted cockpit shot's body in the jet's picture: its turn to the jet's frame turned by the head (not level) taken as it is, the body's "
                     "own view turned to the eye's rows by the body lock, a view 6 degrees off it as the first-person camera is",
               ok, "the turn taken %d, TurnWith %.6f off the eye's rows (the eye's right %.0f degrees off level); the main view %d (named %d), the body's view "
               "%d, %.6f off the eye's rows, read again %d, its eye %.6f m off; the view 6 degrees off %d, %.6f off the first-person camera's",
               taken, rowsOff, tilt, static_cast<int>(mainVerdict), pick.named, static_cast<int>(bodyVerdict), bodyOff, readAgain, eyeOff,
               static_cast<int>(offVerdict), offOff);
    }
}

// ------------------------------------------------------------------ s: the steering against a simulated gimbal ------------------------------------------------------------------

// The game's gimbal: its angle set by the counts (each count gameSign * perCount degrees), clamped at its limits, the counts taking delay frames to
// arrive, the camera the average of its last filter frames (AverageFilterFrames 10). A frame each step at 72 Hz.
struct SimGimbal {
    float perCount = 0.1f, gameSign = 1.0f;
    float lo = -160.0f, hi = 160.0f;
    int delay = 1, filter = 10;
    bool deaf = false;  // takes no counts
    float shownHigh = 1e9f;  // the camera shows the angle no higher than this (a limit the game might show without clamping the angle: s13)
    float angle = 0.0f;
    std::vector<float> pending;  // counts' turns arriving, one a frame
    std::vector<float> history;
    void Start(float at) {
        angle = at;
        pending.assign(8, 0.0f);
        history.assign(filter, at);
    }
    // A frame: what arrives now applied, the camera made; then the counts sent this frame put on the way.
    float Camera() {
        angle = mountgun::Clamp(angle + pending.front(), lo, hi);
        pending.erase(pending.begin());
        pending.push_back(0.0f);
        history.erase(history.begin());
        history.push_back(std::fmin(angle, shownHigh));
        float sum = 0.0f;
        for (float h : history)
            sum += h;
        return sum / static_cast<float>(history.size());
    }
    void Send(int counts) {
        if (!deaf)
            pending[static_cast<size_t>(delay - 1)] += static_cast<float>(counts) * gameSign * perCount;
    }
};

struct Run {
    float worstAfter = 0.0f;  // |camera - target| at the end
    int reversals = 0;        // the camera's turns of way while the target stands still after settling has begun
    float overshoot = 0.0f;   // past the target the far side (the target's way from where it began)
    int countsLate = 0;       // counts sent over the run's last second
    float learned = 0.0f;
    float worstGimbalLag = 0.0f;  // |gimbal - target| over a window (the sweep)
};

// A run: the target over time (degrees), the steering's rules; frames at 72 Hz. Measures over [from, to) seconds.
template <class TargetOf>
Run Simulate(SimGimbal& g, SteerAxis& s, const SteerRules& rules, TargetOf targetOf, float seconds, float from, float lo, float hi, bool allowedAll = true,
             float allowedFrom = -1.0f, float allowedTo = -1.0f, float jumpAt = -1.0f, float jumpBy = 0.0f) {
    Run run;
    const int frames = static_cast<int>(seconds * 72.0f);
    float lastCamera = std::numeric_limits<float>::quiet_NaN(), lastWay = 0.0f, startTarget = targetOf(0.0f);
    for (int f = 0; f < frames; ++f) {
        const float t = static_cast<float>(f) / 72.0f;
        if (jumpAt >= 0.0f && f == static_cast<int>(jumpAt * 72.0f))
            g.angle = mountgun::Clamp(g.angle + jumpBy, g.lo, g.hi);
        const float camera = g.Camera();
        const float target = targetOf(t);
        const bool allowed = allowedAll && !(t >= allowedFrom && t < allowedTo);
        const SteerOut o = SteerStep(s, target, lo, hi, camera, true, t, allowed, rules);
        g.Send(o.counts);
        if (t >= from) {
            const float way = std::isfinite(lastCamera) ? camera - lastCamera : 0.0f;
            if (std::fabs(way) > 0.02f) {
                if (lastWay != 0.0f && (way > 0.0f) != (lastWay > 0.0f))
                    ++run.reversals;
                lastWay = way;
            }
            const float side = target >= startTarget ? 1.0f : -1.0f;
            run.overshoot = std::max(run.overshoot, (camera - target) * side);
            run.worstGimbalLag = std::max(run.worstGimbalLag, std::fabs(g.angle - target));
        }
        if (t >= seconds - 1.0f)
            run.countsLate += std::abs(o.counts);
        lastCamera = camera;
        run.worstAfter = std::fabs(camera - target);
    }
    run.learned = s.perCount;
    return run;
}

void Steering() {
    const SteerRules yaw = YawRules(), pitch = PitchRules();
    // s1: a step of 30 degrees at the starting degrees a count (the game's 0.43, the rules' 0.45).
    {
        SimGimbal g;
        g.perCount = 0.43f;
        g.Start(0.0f);
        SteerAxis s;
        const Run r = Simulate(g, s, yaw, [](float t) { return t < 0.5f ? 0.0f : 30.0f; }, 4.0f, 0.5f, -kYawMost, kYawMost);
        Report("s1", "a 30-degree step at the degrees a count started from: the probe's 4 degrees, then the rest; settled within a degree, never a hunt",
               r.worstAfter < 1.0f && r.reversals <= 1 && r.overshoot < 1.0f && r.countsLate == 0,
               "%.2f off at the end, %d reversals, overshoot %.2f, %d counts in the last second, %.4f degrees a count", r.worstAfter, r.reversals,
               r.overshoot, r.countsLate, r.learned);
    }
    // s2: nearly twice the start (0.85 against 0.45: the first rest's window 0.5..2): the probe swings the camera 8 degrees at most, the first rest
    // learns it, then everything settles.
    {
        SimGimbal g;
        g.perCount = 0.85f;
        g.Start(0.0f);
        SteerAxis s;
        const Run r = Simulate(g, s, yaw, [](float t) { return t < 0.5f ? 0.0f : t < 3.0f ? 30.0f : t < 5.0f ? -45.0f : 10.0f; }, 8.0f, 5.0f, -kYawMost,
                               kYawMost);
        SimGimbal g2;
        g2.perCount = 0.85f;
        g2.Start(0.0f);
        SteerAxis s2;
        const Run first = Simulate(g2, s2, yaw, [](float t) { return t < 0.5f ? 0.0f : 30.0f; }, 3.0f, 0.5f, -kYawMost, kYawMost);
        Report("s2", "1.9 times the degrees a count started from: learned within 10% from the first rest, the probe's swing short of the target, each step "
                     "after settled with no hunt",
               std::fabs(r.learned - 0.85f) < 0.085f && r.worstAfter < 1.0f && r.reversals <= 1 && r.overshoot < 1.0f && first.overshoot < 1.0f &&
                   first.worstAfter < 1.0f,
               "learned %.4f (%d times), %.2f off at the end, %d reversals, overshoot %.2f; the first step's overshoot %.2f, %.2f off", r.learned, s.learned,
               r.worstAfter, r.reversals, r.overshoot, first.overshoot, first.worstAfter);
    }
    // s3: the pitch with the game's invert on (the mouse's down looks up): the way learned at the first rest, the wrong way's swing at most the probe's.
    {
        SimGimbal g;
        g.perCount = 0.25f;
        g.gameSign = 1.0f;  // (inverted: the pitch's rules start from -1)
        g.lo = kPitchLow, g.hi = kPitchHigh;
        g.Start(-5.0f);
        SteerAxis s;
        float wrongWay = 0.0f;
        const auto target = [](float t) { return t < 0.5f ? -5.0f : t < 3.0f ? -40.0f : 20.0f; };
        Run r;
        {
            const int frames = 6 * 72;
            for (int f = 0; f < frames; ++f) {
                const float t = static_cast<float>(f) / 72.0f;
                const float camera = g.Camera();
                if (t >= 0.5f && t < 3.0f)
                    wrongWay = std::max(wrongWay, camera - -5.0f);
                const SteerOut o = SteerStep(s, target(t), kPitchLow, PitchHighAt(0.0f), camera, true, t, true, pitch);
                g.Send(o.counts);
                r.worstAfter = std::fabs(camera - target(t));
            }
        }
        Report("s3", "the pitch with the game's invert on: its way turned round at the first rest, the camera's swing the wrong way no more than the probe's, "
                     "then settled",
               s.flips == 1 && s.sign == 1.0f && wrongWay < 2.0f * pitch.probeMost * 2.0f + 0.5f && r.worstAfter < 1.0f && std::fabs(s.perCount - 0.25f) < 0.025f,
               "%d flips, its way %+.0f, the wrong way's swing %.2f, %.2f off at the end, %.4f degrees a count", s.flips, s.sign, wrongWay, r.worstAfter,
               s.perCount);
    }
    // s4: a sweep followed: 40 degrees each way at 0.4 Hz (100 degrees a second at its fastest), once learned; the gimbal itself (what the game aims by)
    // within 3 degrees of the target a frame late, the camera behind it only by the filter.
    {
        SimGimbal g;
        g.perCount = 0.3f;
        g.Start(0.0f);
        SteerAxis s;
        // (learned first on two steps)
        Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : t < 1.5f ? 20.0f : -10.0f; }, 3.0f, 3.0f, -kYawMost, kYawMost);
        float worst = 0.0f;
        float last = -10.0f;
        for (int f = 0; f < 5 * 72; ++f) {
            const float t = static_cast<float>(f) / 72.0f;
            const float camera = g.Camera();
            const float target = -10.0f + 40.0f * std::sin(2.0f * kPi * 0.4f * t);
            if (f > 2)
                worst = std::max(worst, std::fabs(g.angle - last));  // (the gimbal against the target a frame before: the counts' delay)
            last = target;
            g.Send(SteerStep(s, target, -kYawMost, kYawMost, camera, true, 3.0f + t, true, yaw).counts);
        }
        Report("s4", "a sweep of 40 degrees each way at 0.4 Hz: the gimbal within 3 degrees of the head a frame late all the way (no lag building)",
               worst < 3.0f, "%.2f degrees at most, %.4f degrees a count learned", worst, s.perCount);
    }
    // s5: a head held still after settling: nothing sent for 4 s (no dithering), the camera within half a degree.
    {
        SimGimbal g;
        g.perCount = 0.4f;
        g.Start(0.0f);
        SteerAxis s;
        const Run r = Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 23.3f; }, 7.0f, 2.0f, -kYawMost, kYawMost);
        int sent = 0;
        {
            for (int f = 0; f < 4 * 72; ++f) {
                const float t = 7.0f + static_cast<float>(f) / 72.0f;
                const float camera = g.Camera();
                const int c = SteerStep(s, 23.3f, -kYawMost, kYawMost, camera, true, t, true, yaw).counts;
                g.Send(c);
                sent += std::abs(c);
            }
        }
        Report("s5", "a head held still: nothing sent over 4 s, the camera within half a degree", sent == 0 && r.worstAfter < 0.5f,
               "%d counts sent, %.3f off", sent, r.worstAfter);
    }
    // s6: a head's tremor (0.1 degree noise about a still look): a handful of counts at most, no drift.
    {
        SimGimbal g;
        g.perCount = 0.45f;
        g.Start(0.0f);
        SteerAxis s;
        std::mt19937 rng(7);
        std::normal_distribution<float> noise(0.0f, 0.1f);
        Simulate(g, s, yaw, [](float t) { return t < 0.2f ? 0.0f : 12.0f; }, 3.0f, 3.0f, -kYawMost, kYawMost);
        int sent = 0;
        float worst = 0.0f;
        for (int f = 0; f < 5 * 72; ++f) {
            const float t = 3.0f + static_cast<float>(f) / 72.0f;
            const float camera = g.Camera();
            const int c = SteerStep(s, 12.0f + noise(rng), -kYawMost, kYawMost, camera, true, t, true, yaw).counts;
            g.Send(c);
            sent += std::abs(c);
            worst = std::max(worst, std::fabs(camera - 12.0f));
        }
        Report("s6", "a head's tremor (0.1 degree): few counts, the camera within a degree, no drift", sent <= 60 && worst < 1.0f,
               "%d counts in 5 s, %.2f off at most", sent, worst);
    }
    // s7: a game that takes no counts (deaf for 2 s): nothing learned from it (the degrees a count kept), nothing runs away; heard again, settled.
    {
        SimGimbal g;
        g.perCount = 0.35f;
        g.Start(0.0f);
        SteerAxis s;
        Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 15.0f; }, 3.0f, 3.0f, -kYawMost, kYawMost);
        const float before = s.perCount;
        g.deaf = true;
        int sentDeaf = 0;
        for (int f = 0; f < 2 * 72; ++f) {
            const float t = 3.0f + static_cast<float>(f) / 72.0f;
            const int c = SteerStep(s, t < 3.5f ? 15.0f : 40.0f, -kYawMost, kYawMost, g.Camera(), true, t, true, yaw).counts;
            g.Send(c);
            sentDeaf += std::abs(c);
        }
        const float kept = s.perCount;
        g.deaf = false;
        float off = 0.0f;
        for (int f = 0; f < 3 * 72; ++f) {
            const float t = 5.0f + static_cast<float>(f) / 72.0f;
            const float camera = g.Camera();
            g.Send(SteerStep(s, 40.0f, -kYawMost, kYawMost, camera, true, t, true, yaw).counts);
            off = std::fabs(camera - 40.0f);
        }
        Report("s7", "a game that takes no counts for 2 s (a menu): the degrees a count not learned from it, a second's quiet then a probe's counts only; "
                     "heard again, settled within a degree",
               std::fabs(kept - before) < 1e-6f && sentDeaf <= 160 && s.unanswered >= 1 && off < 1.0f,
               "%.4f before, %.4f after, %d counts sent deaf (%d unanswered), %.2f off at the end", before, kept, sentDeaf, s.unanswered, off);
    }
    // s8: the game moving the gimbal itself (40 degrees at once, the head still): started again where it stands, back on the target.
    {
        SimGimbal g;
        g.perCount = 0.5f;
        g.Start(0.0f);
        SteerAxis s;
        const Run r = Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 25.0f; }, 6.0f, 4.0f, -kYawMost, kYawMost, true, -1.0f, -1.0f, 2.5f,
                               40.0f);
        Report("s8", "the game moving the gimbal 40 degrees itself: back on the target within a degree, no hunt after",
               r.worstAfter < 1.0f && r.reversals <= 1 && (s.rebases >= 1 || s.learned >= 1), "%.2f off, %d reversals, %d restarts", r.worstAfter,
               r.reversals, s.rebases);
    }
    // s9: the limits: the head at 175 (the target held at 160); the game's own stop at 158 (nearer than ours): nothing learned against it, no runaway.
    {
        SimGimbal g;
        g.perCount = 0.45f;
        g.hi = 158.0f;
        g.Start(0.0f);
        SteerAxis s;
        Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 30.0f; }, 2.0f, 2.0f, -kYawMost, kYawMost);
        const float before = s.perCount;
        Target tg;
        int sent = 0;
        float camera = 0.0f;
        for (int f = 0; f < 6 * 72; ++f) {
            const float t = 2.0f + static_cast<float>(f) / 72.0f;
            camera = g.Camera();
            float ty = 0.0f, tp = 0.0f;
            TargetStep(tg, 175.0f, 0.0f, ty, tp);
            const int c = SteerStep(s, ty, -kYawMost, kYawMost, camera, true, t, true, yaw).counts;
            g.Send(c);
            if (t > 6.0f)
                sent += std::abs(c);
        }
        Report("s9", "the head at 175 (the target 160) and the game's own stop at 158: nothing learned against the stop, no counts pushed into it",
               std::fabs(s.perCount - before) < 1e-6f && sent < 30 && camera > 155.0f, "%.4f a count before, %.4f after, %d counts in the last 2 s, the "
               "camera at %.1f", before, s.perCount, sent, camera);
    }
    // s10: the game behind another window (nothing allowed) for 1.5 s while the head turns: nothing sent, no drift; in front again, settled.
    {
        SimGimbal g;
        g.perCount = 0.45f;
        g.Start(0.0f);
        SteerAxis s;
        int sentBehind = 0;
        float off = 0.0f;
        Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 10.0f; }, 2.0f, 2.0f, -kYawMost, kYawMost);
        for (int f = 0; f < 4 * 72; ++f) {
            const float t = 2.0f + static_cast<float>(f) / 72.0f;
            const float camera = g.Camera();
            const bool allowed = !(t >= 2.0f && t < 3.5f);
            const int c = SteerStep(s, t < 2.5f ? 10.0f : 50.0f, -kYawMost, kYawMost, camera, true, t, allowed, yaw).counts;
            g.Send(c);
            if (!allowed)
                sentBehind += std::abs(c);
            off = std::fabs(camera - 50.0f);
        }
        Report("s10", "the game behind another window for 1.5 s: nothing sent then; in front again, on the target within a degree", sentBehind == 0 && off < 1.0f,
               "%d counts sent behind, %.2f off at the end", sentBehind, off);
    }
    // s11: two frames' delay and the pitch: steps settle, no hunt.
    {
        SimGimbal g;
        g.perCount = 0.28f;
        g.gameSign = -1.0f;
        g.delay = 2;
        g.lo = kPitchLow, g.hi = kPitchHigh;
        g.Start(0.0f);
        SteerAxis s;
        const Run r = Simulate(g, s, pitch, [](float t) { return t < 0.3f ? 0.0f : t < 2.5f ? -30.0f : 15.0f; }, 6.0f, 2.5f, kPitchLow, kPitchHigh);
        Report("s11", "two frames' delay, the pitch: each step settled within a degree, no hunt", r.worstAfter < 1.0f && r.reversals <= 1 && r.overshoot < 1.0f,
               "%.2f off, %d reversals, overshoot %.2f, %.4f a count", r.worstAfter, r.reversals, r.overshoot, s.perCount);
    }
    // s12: no reading (a scripted picture, a stale camera): the head's move fed forward till the gap (0.25 s) stops the steering, nothing after; read
    // again, started where the camera stands, nothing judged across the gap.
    {
        SimGimbal g;
        g.perCount = 0.45f;
        g.Start(0.0f);
        SteerAxis s;
        Simulate(g, s, yaw, [](float t) { return t < 0.3f ? 0.0f : 8.0f; }, 2.0f, 2.0f, -kYawMost, kYawMost);
        const int learned = s.learned;
        int sent = 0, sentLate = 0;
        for (int f = 0; f < 72; ++f) {
            const int c = std::abs(SteerStep(s, 50.0f, -kYawMost, kYawMost, 0.0f, false, 2.0f + f / 72.0f, true, yaw).counts);
            sent += c;
            if (f / 72.0f > yaw.gapSeconds + 0.02f)
                sentLate += c;
        }
        g.angle = -20.0f;  // (moved meanwhile)
        g.history.assign(g.filter, -20.0f);
        float off = 0.0f;
        for (int f = 0; f < 3 * 72; ++f) {
            const float t = 3.0f + static_cast<float>(f) / 72.0f;
            const float camera = g.Camera();
            g.Send(SteerStep(s, 8.0f, -kYawMost, kYawMost, camera, true, t, true, yaw).counts);
            off = std::fabs(camera - 8.0f);
        }
        Report("s12", "no reading for a second: the head's move fed forward till the gap stops it, nothing after; read again (the gimbal moved meanwhile), "
                      "on the target within a degree, nothing wrong learned",
               sent <= 96 && sentLate == 0 && off < 1.0f && std::fabs(s.perCount - 0.45f) < 0.0045f && s.learned >= learned,
               "%d sent unread (%d after the gap), %.2f off, %.4f a count", sent, sentLate, off, s.perCount);
    }
    // s13: the pitch's sector. Both axes together (mountseat.cpp's JetLook: TargetStep, SectorStep with the camera's yaw, SteerStep each), the head
    // pitched up 25: the yaw out to 145 (past the game's 130) and back to 100, then into the sector's edge (128: the game's pitch still free to 35 there,
    // the steering's sector already left) and back. The game's gimbal limits its pitch to 0 while its own yaw (not the camera's) is past 130, three ways
    // it might (nothing measured): its angle clamped after the frame's counts, clamped before them (the counts then lost against 0), or held where it was
    // and only shown at 0. Each way: the pitch at 0 beyond and at the edge, at 25 inside; never under 0 by more than a degree (no count sent for the
    // game's own move); nothing learned from it (no flip, no unanswered rest, the degrees a count kept); no hunt (the turns of way the moves need, two more
    // where the game shows its held pitch again by itself).
    {
        const char* ways[3] = {"clamped after the counts", "clamped before them", "held and shown at 0"};
        const auto ramp = [](float t, float t0, float t1, float a, float b) { return a + (b - a) * std::clamp((t - t0) / (t1 - t0), 0.0f, 1.0f); };
        const auto head = [&](float t, float& y, float& p) {
            p = t < 0.3f ? 0.0f : t < 2.5f ? 10.0f : 25.0f;
            y = t < 0.3f    ? 0.0f
                : t < 2.5f  ? 30.0f
                : t < 4.5f  ? 100.0f
                : t < 7.5f  ? ramp(t, 4.5f, 5.25f, 100.0f, 145.0f)
                : t < 10.5f ? ramp(t, 7.5f, 8.25f, 145.0f, 100.0f)
                : t < 13.5f ? ramp(t, 10.5f, 11.0f, 100.0f, 128.0f)
                            : ramp(t, 13.5f, 14.0f, 128.0f, 100.0f);
        };
        int failedWays = 0;
        char said[1200] = "";
        size_t used = 0;
        for (int way = 0; way < 3; ++way) {
            SimGimbal gy, gp;
            gy.perCount = 0.43f;
            gy.Start(0.0f);
            gp.perCount = 0.30f;
            gp.gameSign = -1.0f;
            gp.lo = kPitchLow, gp.hi = kPitchHigh;
            gp.Start(0.0f);
            SteerAxis sy, sp;
            Target tg;
            Sector sector;
            float beyond = 0.0f, inside = 0.0f, edge = 0.0f, end = 0.0f, endYaw = 0.0f, lowest = 1e9f, highest = -1e9f, lastPitch = 0.0f, lastWay = 0.0f;
            float perYaw = 0.0f, perPitch = 0.0f;
            int flips = 0, unanswered = 0, reversals = 0;
            const int frames = 16 * 72;
            for (int f = 0; f < frames; ++f) {
                const float t = static_cast<float>(f) / 72.0f;
                const float yawCamera = gy.Camera();
                const float gameHigh = std::fabs(gy.angle) <= kHighSector ? kPitchHigh : kPitchHighBeyond;  // (the gimbal's own yaw, its counts in)
                if (way == 0) {
                    gp.hi = gameHigh;
                } else if (way == 1) {
                    gp.hi = gameHigh;
                    gp.angle = mountgun::Clamp(gp.angle, gp.lo, gp.hi);
                } else {
                    gp.shownHigh = gameHigh;
                }
                const float pitchCamera = gp.Camera();
                float hy = 0.0f, hp = 0.0f, ty = 0.0f, tp = 0.0f;
                head(t, hy, hp);
                TargetStep(tg, hy, hp, ty, tp);
                const float high = SectorStep(sector, ty, yawCamera, true);
                gy.Send(SteerStep(sy, ty, -kYawMost, kYawMost, yawCamera, true, t, true, yaw).counts);
                gp.Send(SteerStep(sp, tp, kPitchLow, high, pitchCamera, true, t, true, pitch).counts);
                if (f == static_cast<int>(2.5f * 72.0f)) {
                    flips = sy.flips + sp.flips;
                    unanswered = sy.unanswered + sp.unanswered;
                }
                if (f == static_cast<int>(4.5f * 72.0f))
                    perYaw = sy.perCount, perPitch = sp.perCount;
                if (t >= 2.5f) {
                    lowest = std::fmin(lowest, pitchCamera);
                    highest = std::fmax(highest, pitchCamera);
                    const float w = pitchCamera - lastPitch;
                    if (std::fabs(w) > 0.02f) {
                        if (lastWay != 0.0f && (w > 0.0f) != (lastWay > 0.0f))
                            ++reversals;
                        lastWay = w;
                    }
                }
                lastPitch = pitchCamera;
                if (f == static_cast<int>(7.4f * 72.0f))
                    beyond = pitchCamera;
                if (f == static_cast<int>(10.4f * 72.0f))
                    inside = pitchCamera;
                if (f == static_cast<int>(13.4f * 72.0f))
                    edge = pitchCamera;
                end = pitchCamera, endYaw = yawCamera;
            }
            const bool learnedNothing = sy.flips + sp.flips == flips && sy.unanswered + sp.unanswered == unanswered &&
                                        std::fabs(sy.perCount - perYaw) <= 0.05f * perYaw && std::fabs(sp.perCount - perPitch) <= 0.05f * perPitch;
            // (The moves from 2.5 s need four turns of way: up to 25, down beyond, up inside, down at the edge, up at the end.)
            const int reversalsMost = way == 2 ? 6 : 4;
            const bool ok = std::fabs(beyond) < 1.0f && std::fabs(inside - 25.0f) < 1.0f && std::fabs(edge) < 1.0f && std::fabs(end - 25.0f) < 1.0f &&
                            std::fabs(endYaw - 100.0f) < 1.0f && lowest > -1.0f && learnedNothing && reversals <= reversalsMost;
            failedWays += !ok;
            used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                      "%s%s: %s, the pitch beyond %.2f, inside %.2f, at the edge %.2f, at the end %.2f (the yaw %.2f), lowest "
                                                      "%.2f, highest %.2f, %d turns of way, the degrees a count %.4f %.4f (from %.4f %.4f), %d flips, %d "
                                                      "unanswered, %d limit clamps",
                                                      way ? "; " : "", ways[way], ok ? "ok" : "WRONG", beyond, inside, edge, end, endYaw, lowest, highest,
                                                      reversals, sy.perCount, sp.perCount, perYaw, perPitch, sy.flips + sp.flips,
                                                      sy.unanswered + sp.unanswered, sp.limitClamps));
            if (used >= sizeof(said))
                used = sizeof(said) - 1;
        }
        Report("s13", "the pitch's sector: the yaw out past 130 and back, into its edge (128) and back, the head pitched up 25, the game's limit three ways: "
                      "the pitch at 0 beyond and at the edge, at 25 inside, never under 0 by a degree, nothing learned from it, no hunt",
               failedWays == 0, "%s", said);
    }
    // s14: quick glances over the sector's edge, in and out before a rest could come (the review of the jet's first build, 2026-12-18): the head pitched up
    // 15 at yaw 120, glancing to 129 and back within a quarter of a second (the game's gimbal never past its 130: the pitch kept), and to 136 and back
    // (past it: the game's limit three ways, as s13's), twice, each held still 2.5 s after. The command had been put at the limit with nothing sent: back
    // inside, the gap from the limit went on top of a pitch the game had kept (up to 30 for a third of a second), and after a pitch the game had clamped the
    // rest judged the counts that brought it back unanswered against the angle from before the glance (the pitch stopped for a second, then probes). Now:
    // the pitch never over the head's 15 by more than 1.5, back at 15 within a degree each time, never under 0 by a degree, nothing judged from the game's
    // own moves (no unanswered rest, no flip, the degrees a count kept), the yaw back at 120.
    {
        const char* ways[4] = {"to 129, the pitch kept", "to 136, clamped after the counts", "to 136, clamped before them", "to 136, held and shown at 0"};
        const auto ramp = [](float t, float t0, float t1, float a, float b) { return a + (b - a) * std::clamp((t - t0) / (t1 - t0), 0.0f, 1.0f); };
        int failedWays = 0;
        char said[1600] = "";
        size_t used = 0;
        for (int way = 0; way < 4; ++way) {
            const float peak = way == 0 ? 129.0f : 136.0f;
            const auto glance = [&](float t, float at) {
                return t < at + 0.1f ? ramp(t, at, at + 0.1f, 120.0f, peak) : t < at + 0.15f ? peak : ramp(t, at + 0.15f, at + 0.25f, peak, 120.0f);
            };
            const auto head = [&](float t, float& y, float& p) {
                p = t < 0.3f ? 0.0f : t < 1.5f ? 10.0f : t < 2.5f ? 5.0f : 15.0f;
                y = t < 0.3f ? 0.0f : t < 1.5f ? 30.0f : t < 2.5f ? 100.0f : t < 4.5f ? 120.0f : t < 7.0f ? glance(t, 4.5f) : glance(t, 7.0f);
            };
            SimGimbal gy, gp;
            gy.perCount = 0.43f;
            gy.Start(0.0f);
            gp.perCount = 0.30f;
            gp.gameSign = -1.0f;
            gp.lo = kPitchLow, gp.hi = kPitchHigh;
            gp.Start(0.0f);
            SteerAxis sy, sp;
            Target tg;
            Sector sector;
            float highest = -1e9f, lowest = 1e9f, settledA = 0.0f, settledB = 0.0f, endYaw = 0.0f, perYaw = 0.0f, perPitch = 0.0f, gimbalYawMost = 0.0f;
            int flips = 0, unanswered = 0, waits = 0;
            bool confirmed = false;
            const int frames = static_cast<int>(9.5f * 72.0f);
            for (int f = 0; f < frames; ++f) {
                const float t = static_cast<float>(f) / 72.0f;
                const float yawCamera = gy.Camera();
                const float gameHigh = std::fabs(gy.angle) <= kHighSector ? kPitchHigh : kPitchHighBeyond;
                if (way == 1) {
                    gp.hi = gameHigh;
                } else if (way == 2) {
                    gp.hi = gameHigh;
                    gp.angle = mountgun::Clamp(gp.angle, gp.lo, gp.hi);
                } else if (way == 3) {
                    gp.shownHigh = gameHigh;
                } else {
                    gp.hi = gameHigh;  // (never below 35 here: the gimbal's yaw stays within 130)
                }
                const float pitchCamera = gp.Camera();
                float hy = 0.0f, hp = 0.0f, ty = 0.0f, tp = 0.0f;
                head(t, hy, hp);
                TargetStep(tg, hy, hp, ty, tp);
                const float high = SectorStep(sector, ty, yawCamera, true);
                gy.Send(SteerStep(sy, ty, -kYawMost, kYawMost, yawCamera, true, t, true, yaw).counts);
                gp.Send(SteerStep(sp, tp, kPitchLow, high, pitchCamera, true, t, true, pitch).counts);
                if (f == static_cast<int>(4.5f * 72.0f)) {
                    flips = sy.flips + sp.flips;
                    unanswered = sy.unanswered + sp.unanswered;
                    perYaw = sy.perCount, perPitch = sp.perCount;
                    confirmed = sy.confirmed && sp.confirmed;
                    waits = sp.limitClamps;
                }
                if (t >= 4.5f) {
                    highest = std::fmax(highest, pitchCamera);
                    lowest = std::fmin(lowest, pitchCamera);
                    gimbalYawMost = std::fmax(gimbalYawMost, gy.angle);
                }
                if (f == static_cast<int>(6.9f * 72.0f))
                    settledA = pitchCamera;
                if (f == static_cast<int>(9.4f * 72.0f))
                    settledB = pitchCamera;
                endYaw = yawCamera;
            }
            const bool learnedNothing = sy.flips + sp.flips == flips && sy.unanswered + sp.unanswered == unanswered &&
                                        std::fabs(sy.perCount - perYaw) <= 0.05f * perYaw && std::fabs(sp.perCount - perPitch) <= 0.05f * perPitch;
            const bool passedTheGames = way == 0 ? gimbalYawMost < kHighSector : gimbalYawMost > kHighSector;
            const bool ok = confirmed && passedTheGames && highest < 16.5f && lowest > -1.0f && std::fabs(settledA - 15.0f) < 1.0f &&
                            std::fabs(settledB - 15.0f) < 1.0f && std::fabs(endYaw - 120.0f) < 1.0f && learnedNothing && sp.limitClamps - waits == 2;
            failedWays += !ok;
            used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                      "%s%s: %s, the gimbal's yaw at most %.1f, the pitch highest %.2f lowest %.2f, after each %.2f %.2f, the yaw "
                                                      "%.2f, the degrees a count %.4f %.4f (from %.4f %.4f), %d flips, %d unanswered, %d waits",
                                                      way ? "; " : "", ways[way], ok ? "ok" : "WRONG", gimbalYawMost, highest, lowest, settledA, settledB,
                                                      endYaw, sy.perCount, sp.perCount, perYaw, perPitch, sy.flips + sp.flips - flips,
                                                      sy.unanswered + sp.unanswered - unanswered, sp.limitClamps - waits));
            if (used >= sizeof(said))
                used = sizeof(said) - 1;
        }
        Report("s14", "quick glances over the sector's edge (to 129 and to 136 and back in a quarter of a second, the head pitched up 15): the pitch never "
                      "sent up on a pitch the game kept, back at 15 each time, nothing learned from the game's own moves",
               failedWays == 0, "%s", said);
    }
}

// ------------------------------------------------------------------ v: the look in flight ------------------------------------------------------------------

// An orientation as a quaternion (x, y, z, w) of a camera's rows (right, up, back: the turn's columns), and back. The simulated game camera averages
// these (sign-aligned, normalized): the game's own way of averaging isn't known, and the look's model (jetseat::ModelGimbal) averages the rows instead,
// so the model is checked against a filter it doesn't share.
struct Quat {
    double x = 0.0, y = 0.0, z = 0.0, w = 1.0;
};
Quat QuatOfRows(const float* r) {
    const double m00 = r[0], m10 = r[1], m20 = r[2], m01 = r[3], m11 = r[4], m21 = r[5], m02 = r[6], m12 = r[7], m22 = r[8];
    Quat q;
    const double trace = m00 + m11 + m22;
    if (trace > 0.0) {
        const double s = 2.0 * std::sqrt(trace + 1.0);
        q.w = 0.25 * s, q.x = (m21 - m12) / s, q.y = (m02 - m20) / s, q.z = (m10 - m01) / s;
    } else if (m00 > m11 && m00 > m22) {
        const double s = 2.0 * std::sqrt(1.0 + m00 - m11 - m22);
        q.w = (m21 - m12) / s, q.x = 0.25 * s, q.y = (m01 + m10) / s, q.z = (m02 + m20) / s;
    } else if (m11 > m22) {
        const double s = 2.0 * std::sqrt(1.0 + m11 - m00 - m22);
        q.w = (m02 - m20) / s, q.x = (m01 + m10) / s, q.y = 0.25 * s, q.z = (m12 + m21) / s;
    } else {
        const double s = 2.0 * std::sqrt(1.0 + m22 - m00 - m11);
        q.w = (m10 - m01) / s, q.x = (m02 + m20) / s, q.y = (m12 + m21) / s, q.z = 0.25 * s;
    }
    return q;
}
void RowsOfQuat(const Quat& q, float* r) {
    const double x = q.x, y = q.y, z = q.z, w = q.w;
    r[0] = static_cast<float>(1.0 - 2.0 * (y * y + z * z)), r[1] = static_cast<float>(2.0 * (x * y + z * w)), r[2] = static_cast<float>(2.0 * (x * z - y * w));
    r[3] = static_cast<float>(2.0 * (x * y - z * w)), r[4] = static_cast<float>(1.0 - 2.0 * (x * x + z * z)), r[5] = static_cast<float>(2.0 * (y * z + x * w));
    r[6] = static_cast<float>(2.0 * (x * z + y * w)), r[7] = static_cast<float>(2.0 * (y * z - x * w)), r[8] = static_cast<float>(1.0 - 2.0 * (x * x + y * y));
}
// A vector turned about a unit axis (Rodrigues), in doubles.
void TurnAbout(const float* axis, double radians, const float* v, float* out) {
    const double c = std::cos(radians), s = std::sin(radians);
    const double k[3] = {axis[0], axis[1], axis[2]}, w[3] = {v[0], v[1], v[2]};
    const double cross[3] = {k[1] * w[2] - k[2] * w[1], k[2] * w[0] - k[0] * w[2], k[0] * w[1] - k[1] * w[0]};
    const double along = k[0] * w[0] + k[1] * w[1] + k[2] * w[2];
    for (int i = 0; i < 3; ++i)
        out[i] = static_cast<float>(w[i] * c + cross[i] * s + k[i] * along * (1.0 - c));
}

// The simulated flight, a frame each step at 72 Hz, as the game and mountseat.cpp run it: the jet turning about an axis fixed in the world (a banked turn
// about the world's up, a roll about its own nose, a pull about its own right) at `rate` degrees a second from `turnFrom` (the rate reached over 0.3 s)
// to `turnTo`; the game's gimbal set by the counts a frame after they're sent (each count yawPer or pitchPer degrees, the way yawWay or pitchWay),
// within the game's limits (the yaw 160 each way, the pitch -75 to +35 within 130 of the nose and 0 beyond; with `narrowing` the deck's: the pitch's low
// limit -2.8 at a yaw of 118 rising to -0.2 at 158, the game holding the pitch there); the game's camera the average of its last 10 orientations, built
// each frame or (writeOnChange: a still deck) only when it changed, the mod's rows left otherwise (JetBuild's ReadRows holding the last fresh reading);
// the weapon camera as the game wrote it (unfiltered); the look (LookStep) as JetLook runs it, its counts sent to the gimbal unless the game is deaf (the
// canopy open, a death). A death's camera: scripted (cameraKind 2), away from the seat (seated false), frozen in the world (freeze) or turning by
// itself (drift, degrees added to the camera's yaw, not the gimbal's).
struct Flight {
    float startYaw = 30.0f, startPitch = 5.0f, startRoll = 0.0f;
    float axis[3] = {0.0f, 1.0f, 0.0f};
    double rate = 0.0, turnFrom = 1e9, turnTo = 1e9;
    float yaw = 0.0f, pitch = 0.0f;
    float yawPer = 0.43f, pitchPer = 0.30f, yawWay = 1.0f, pitchWay = -1.0f;
    bool deaf = false, narrowing = false;
    float arriveYaw = 0.0f, arrivePitch = 0.0f;
    std::vector<Quat> seen;
    bool writeOnChange = false;
    float written[9] = {};
    bool haveWritten = false;
    int cameraKind = 1;
    bool seated = true, scripted = false, front = true, freeze = false;
    float frozen[9] = {};
    float drift = 0.0f;
    double weaponAgeMs = 5.0;
    int source = kDefaultSource;
    Held held;
    Look look;
    Target target;
    int sentYaw = 0, sentPitch = 0;
    int fresh = 0, held_ = 0, refused = 0, trusted = 0, untrusted = 0, none = 0;
    float cameraYaw = 0.0f, cameraPitch = 0.0f;
    Rows rows = Rows::kNone;
    LookOut last;
    // The jet's frame at t.
    Frame Jet(double t) const {
        const double ramp = 0.3, u = std::min(t, turnTo) - turnFrom;
        const double degrees = u <= 0.0 ? 0.0 : u < ramp ? rate * u * u / (2.0 * ramp) : rate * (ramp / 2.0 + (u - ramp));
        const Pose o = PoseOf(startYaw, startPitch, startRoll);
        Frame j;
        float forward[3];
        TurnAbout(axis, degrees * 3.14159265358979323846 / 180.0, o.right, j.right);
        TurnAbout(axis, degrees * 3.14159265358979323846 / 180.0, o.up, j.up);
        TurnAbout(axis, degrees * 3.14159265358979323846 / 180.0, o.forward, forward);
        for (int i = 0; i < 3; ++i)
            j.back[i] = -forward[i];
        j.place[0] = 300.0f, j.place[1] = 1000.0f, j.place[2] = 700.0f;
        return j;
    }
    // The axis of a turn of the jet's own (its start's nose or right), or the world's up.
    void TurnKind(int kind) {
        const Pose o = PoseOf(startYaw, startPitch, startRoll);
        const float up[3] = {0.0f, 1.0f, 0.0f};
        const float* a = kind == 1 ? o.forward : kind == 2 ? o.right : up;
        for (int i = 0; i < 3; ++i)
            axis[i] = a[i];
    }
    void Limits(float gimbalYaw, float& lo, float& hi) const {
        lo = kPitchLow;
        hi = std::fabs(gimbalYaw) <= kHighSector ? kPitchHigh : kPitchHighBeyond;
        if (narrowing && std::fabs(gimbalYaw) > 118.0f)
            lo = std::fmin(hi, -2.8f + 2.6f * std::fmin(1.0f, (std::fabs(gimbalYaw) - 118.0f) / 40.0f));
    }
    LookOut Step(double t, float headYaw, float headPitch) {
        yaw = mountgun::Clamp(yaw + arriveYaw, -kYawMost, kYawMost);
        float lo = 0.0f, hi = 0.0f;
        Limits(yaw, lo, hi);
        pitch = mountgun::Clamp(pitch + arrivePitch, lo, hi);
        arriveYaw = arrivePitch = 0.0f;
        const Frame jet = Jet(t);
        float now[9], weaponRows[9];
        CameraRows(jet, yaw, pitch, weaponRows);
        if (freeze) {
            for (int i = 0; i < 9; ++i)
                now[i] = frozen[i];
        } else {
            CameraRows(jet, yaw + drift, pitch, now);
            for (int i = 0; i < 9; ++i)
                frozen[i] = now[i];
        }
        seen.push_back(QuatOfRows(now));
        if (seen.size() > 10)
            seen.erase(seen.begin());
        Quat sum;
        sum.w = 0.0;
        const Quat& newest = seen.back();
        for (const Quat& q : seen) {
            const double way = q.x * newest.x + q.y * newest.y + q.z * newest.z + q.w * newest.w < 0.0 ? -1.0 : 1.0;
            sum.x += way * q.x, sum.y += way * q.y, sum.z += way * q.z, sum.w += way * q.w;
        }
        const double l = std::sqrt(sum.x * sum.x + sum.y * sum.y + sum.z * sum.z + sum.w * sum.w);
        sum.x /= l, sum.y /= l, sum.z /= l, sum.w /= l;
        float built[9];
        RowsOfQuat(sum, built);
        bool left = false;
        if (writeOnChange && haveWritten) {
            left = true;
            for (int i = 0; i < 9; ++i)
                if (built[i] != written[i])
                    left = false;
        }
        if (!left) {
            for (int i = 0; i < 9; ++i)
                written[i] = built[i];
            haveWritten = true;
        }
        float gy = 0.0f, gp = 0.0f, wy = 0.0f, wp = 0.0f;
        rows = ReadRows(held, cameraKind == 1 && seated, left, jet, built, gy, gp);
        cameraYaw = gy, cameraPitch = gp;
        LookIn in;
        in.fresh = true;
        in.frameRead = true;
        in.jet = jet;
        in.builtAt = t;
        in.cameraKind = cameraKind;
        in.seated = seated;
        in.rows = rows;
        in.cameraYaw = gy, in.cameraPitch = gp;
        in.weapon = Gimbal(jet, weaponRows, wy, wp);
        in.weaponYaw = wy, in.weaponPitch = wp;
        in.weaponAgeMs = weaponAgeMs;
        in.scripted = scripted;
        in.allowed = front && !scripted;
        in.steer = true;
        float ty = 0.0f, tp = 0.0f;
        TargetStep(target, headYaw, headPitch, ty, tp);
        in.targetYaw = ty, in.targetPitch = tp;
        in.source = source;
        in.now = t;
        const LookOut o = LookStep(look, in);
        if (o.allowed) {
            if (!deaf) {
                arriveYaw = static_cast<float>(o.yaw.counts) * yawWay * yawPer;
                arrivePitch = static_cast<float>(o.pitch.counts) * pitchWay * pitchPer;
            }
            sentYaw += std::abs(o.yaw.counts);
            sentPitch += std::abs(o.pitch.counts);
        }
        fresh += rows == Rows::kFresh;
        held_ += o.camera && rows == Rows::kHeld;
        refused += o.heldStale;
        trusted += o.reading == Reading::kTrusted;
        untrusted += o.reading == Reading::kUntrusted;
        none += o.reading == Reading::kNone;
        last = o;
        return o;
    }
    int Learned() const { return look.yaw.learned + look.pitch.learned; }
    int Flips() const { return look.yaw.flips + look.pitch.flips; }
};
const char* const kTurnNames[3] = {"banked 60, turning about the world's up", "rolling about its nose", "pulling about its right"};

// A source file of the project (src\ from the worktree, or from build\ beside it), its CRs out; empty when not found.
std::string ReadProjectFile(const char* name) {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string own = self;
    own = own.substr(0, own.find_last_of("\\/") + 1);
    const std::string tries[3] = {std::string("src\\") + name, std::string("..\\src\\") + name, own + "..\\src\\" + name};
    for (const std::string& path : tries) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
            continue;
        std::string text;
        char buffer[65536];
        for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
            text.append(buffer, n);
        std::fclose(f);
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        if (!text.empty())
            return text;
    }
    return std::string();
}

void InFlight() {
    // v0: the simulation's own turns: a camera's rows to a quaternion and back, any orientation; ten alike averaged, the same.
    {
        float worst = 0.0f;
        for (float y : {0.0f, 75.0f, -170.0f})
            for (float p : {0.0f, 40.0f, -85.0f})
                for (float r : {0.0f, 120.0f, -60.0f}) {
                    const Pose o = PoseOf(y, p, r);
                    Frame j;
                    for (int i = 0; i < 3; ++i)
                        j.right[i] = o.right[i], j.up[i] = o.up[i], j.back[i] = -o.forward[i];
                    float rows[9], back[9];
                    CameraRows(j, 33.0f, -12.0f, rows);
                    RowsOfQuat(QuatOfRows(rows), back);
                    for (int i = 0; i < 9; ++i)
                        worst = std::max(worst, std::fabs(rows[i] - back[i]));
                }
        Report("v0", "the simulation's turns: a camera's rows to a quaternion and back, 27 orientations", worst < 1e-5f, "%.7f off at most", worst);
    }
    // v1: the jet turning at 30, 90 and 180 degrees a second (banked and turning about the world's up, rolling about its nose, pulling about its right),
    // the game camera's 10-frame average lagging it, a frame's delay, the head still (25 right, 10 down, learned and on it before the turn), each source
    // (jetmeasure 0, 1, 2): from the turn's start to 3 s after its end, no count sent, nothing learned, no flip, no stop, no rebase, the command where it
    // was. (The first build read the lag as the gimbal turning: in flight it overshot and wandered with the head still.) And jetmeasure 1's model borne
    // out in the turns: nine readings in ten trusted there.
    {
        int failed = 0, cases = 0, trustedInTurn[3] = {}, readsInTurn[3] = {};
        float worstBias = 0.0f;
        char said[1400] = "";
        size_t used = 0;
        for (int source = 0; source < 3; ++source)
            for (double rate : {30.0, 90.0, 180.0})
                for (int kind = 0; kind < 3; ++kind) {
                    Flight s;
                    s.source = source;
                    s.startRoll = kind == 0 ? 60.0f : 0.0f;
                    s.TurnKind(kind);
                    s.rate = rate, s.turnFrom = 4.0, s.turnTo = 8.0;
                    int sentBefore = 0, learned = 0, flips = 0, stops = 0, rebases = 0;
                    float commandYaw = 0.0f, commandPitch = 0.0f, gimbalYaw = 0.0f, gimbalPitch = 0.0f;
                    bool onTarget = false;
                    for (int f = 0; f < 11 * 72; ++f) {
                        const double t = f / 72.0;
                        s.Step(t, 25.0f, -10.0f);
                        if (f == static_cast<int>(3.9 * 72.0)) {
                            sentBefore = s.sentYaw + s.sentPitch;
                            learned = s.Learned(), flips = s.Flips();
                            stops = s.look.yaw.stopsFound + s.look.pitch.stopsFound;
                            rebases = s.look.yaw.rebases + s.look.pitch.rebases;
                            commandYaw = s.look.yaw.command, commandPitch = s.look.pitch.command;
                            gimbalYaw = s.yaw, gimbalPitch = s.pitch;
                            onTarget = std::fabs(s.yaw - 25.0f) < 1.0f && std::fabs(s.pitch + 10.0f) < 1.0f && s.look.yaw.confirmed && s.look.pitch.confirmed;
                        }
                        if (t >= 4.3 && t < 8.0) {
                            readsInTurn[source] += s.last.reading != Reading::kNone;
                            trustedInTurn[source] += s.last.reading == Reading::kTrusted;
                            if (s.rows == Rows::kFresh)
                                worstBias = std::max(worstBias, std::fabs(s.cameraYaw - s.yaw) + std::fabs(s.cameraPitch - s.pitch));
                        }
                    }
                    const int sent = s.sentYaw + s.sentPitch - sentBefore;
                    const bool ok = onTarget && sent == 0 && s.Learned() == learned && s.Flips() == flips &&
                                    s.look.yaw.stopsFound + s.look.pitch.stopsFound == stops && s.look.yaw.rebases + s.look.pitch.rebases == rebases &&
                                    std::fabs(s.look.yaw.command - commandYaw) < 1e-4f && std::fabs(s.look.pitch.command - commandPitch) < 1e-4f &&
                                    s.yaw == gimbalYaw && s.pitch == gimbalPitch;
                    ++cases;
                    if (!ok) {
                        ++failed;
                        used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                                  "%sWRONG jetmeasure %d at %.0f, %s: on the target before %d, %d counts, %d learned, %d "
                                                                  "flips, the command moved %.4f %.4f",
                                                                  used ? "; " : "", source, rate, kTurnNames[kind], onTarget, sent, s.Learned() - learned,
                                                                  s.Flips() - flips, s.look.yaw.command - commandYaw, s.look.pitch.command - commandPitch));
                        if (used >= sizeof(said))
                            used = sizeof(said) - 1;
                    }
                }
        Report("v1", "the jet turning at 30, 90 and 180 degrees a second three ways, the camera's average lagging it, the head still, each jetmeasure: no "
                     "count, nothing learned, no flip, stop or rebase, the command and the gimbal where they were; jetmeasure 1's model borne out in the turns",
               failed == 0 && trustedInTurn[1] * 10 >= readsInTurn[1] * 9 && readsInTurn[1] > 0, "%d of %d cases right; the camera's reading off the gimbal by %.1f degrees at most in the turns (its lag); in the turns the "
               "readings trusted %d of %d (jetmeasure 0), %d of %d (1: the model borne out), %d of %d (2)%s%s",
               cases - failed, cases, worstBias, trustedInTurn[0], readsInTurn[0], trustedInTurn[1], readsInTurn[1], trustedInTurn[2], readsInTurn[2],
               used ? "; " : "", said);
    }
    // v2: the head turning 60 right and 10 up in a quarter of a second while the jet turns (banked 60, about the world's up) at 30, 90 and 180 degrees a
    // second, each source: the gimbal (what the game aims by) within 3 degrees of the head's target 0.5 s after the head stopped, never past it by more
    // than 3, nothing learned from the turn's moves (their readings not trusted all through).
    {
        int failed = 0, cases = 0;
        float worstAfter = 0.0f, worstOver = 0.0f;
        char said[1200] = "";
        size_t used = 0;
        for (int source = 0; source < 3; ++source)
            for (double rate : {30.0, 90.0, 180.0}) {
                Flight s;
                s.source = source;
                s.startRoll = 60.0f;
                s.TurnKind(0);
                s.rate = rate, s.turnFrom = 4.0, s.turnTo = 9.0;
                const auto head = [](double t, float& y, float& p) {
                    const float u = static_cast<float>(std::clamp((t - 5.0) / 0.25, 0.0, 1.0));
                    y = -20.0f + 60.0f * u, p = -5.0f + 10.0f * u;
                };
                int learned = 0;
                float after = 1e9f, over = 0.0f;
                for (int f = 0; f < 10 * 72; ++f) {
                    const double t = f / 72.0;
                    float hy = 0.0f, hp = 0.0f;
                    head(t, hy, hp);
                    s.Step(t, hy, hp);
                    if (f == static_cast<int>(3.9 * 72.0))
                        learned = s.Learned();
                    if (t >= 5.0 && t < 9.0)
                        over = std::max(over, std::max(s.yaw - 40.0f, s.pitch - 5.0f));
                    if (f == static_cast<int>(5.75 * 72.0))
                        after = std::max(std::fabs(s.yaw - 40.0f), std::fabs(s.pitch - 5.0f));
                }
                const bool ok = after < 3.0f && over <= 3.0f && s.Learned() == learned && s.Flips() == 0;
                worstAfter = std::max(worstAfter, after), worstOver = std::max(worstOver, over);
                ++cases;
                if (!ok) {
                    ++failed;
                    used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                              "%sWRONG jetmeasure %d at %.0f: %.2f off 0.5 s after, %.2f past, %d learned in the turn, %d flips",
                                                              used ? "; " : "", source, rate, after, over, s.Learned() - learned, s.Flips()));
                    if (used >= sizeof(said))
                        used = sizeof(said) - 1;
                }
            }
        Report("v2", "the head turning 60 degrees in a quarter of a second while the jet turns at 30, 90, 180 a second, each jetmeasure: the gimbal within 3 "
                     "of the target 0.5 s after, never 3 past it, nothing learned in the turn",
               failed == 0, "%d of %d cases right; %.2f degrees off 0.5 s after at worst, %.2f past at worst%s%s", cases - failed, cases, worstAfter, worstOver,
               used ? "; " : "", said);
    }
    // v3: the deck (the jet still): the game builds its camera only when it changes, so its rows are the mod's left from the build before nearly
    // always, and the last fresh reading is held (ReadRows; the first build read nothing there, and had no reading at all once its counts stopped);
    // the head steps three times: the gimbal within a degree of the target within a second of each, the steering never stopped.
    {
        Flight s;
        s.writeOnChange = true;
        const auto head = [](double t, float& y, float& p) {
            y = t < 2.0 ? 0.0f : t < 4.0 ? 30.0f : t < 6.0 ? -40.0f : 10.0f;
            p = t < 2.0 ? 0.0f : t < 4.0 ? -10.0f : t < 6.0 ? 5.0f : -20.0f;
        };
        float worst = 0.0f;
        bool steering = true;
        for (int f = 0; f < 8 * 72; ++f) {
            const double t = f / 72.0;
            float hy = 0.0f, hp = 0.0f;
            head(t, hy, hp);
            s.Step(t, hy, hp);
            if (f == 3 * 72 || f == 5 * 72 || f == 7 * 72) {
                head(t, hy, hp);
                worst = std::max(worst, std::max(std::fabs(s.yaw - hy), std::fabs(s.pitch - hp)));
                steering = steering && s.look.yaw.have && s.look.pitch.have;
            }
        }
        Report("v3", "the deck: the game's rows left but when its camera moves, the last fresh reading held: each of three steps followed within a degree "
                     "within a second, the steering never stopped, nothing unanswered",
               worst < 1.0f && steering && s.look.yaw.unanswered + s.look.pitch.unanswered == 0 && s.Flips() == 0 && s.held_ > 200,
               "%.2f off at worst a second after a step, steering %d; readings fresh %d, held %d, refused %d; %d unanswered, %d flips; the degrees a count "
               "%.4f %.4f",
               worst, steering, s.fresh, s.held_, s.refused, s.look.yaw.unanswered + s.look.pitch.unanswered, s.Flips(), s.look.yaw.perCount * s.look.yaw.sign,
               s.look.pitch.perCount * s.look.pitch.sign);
    }
    // v4: before the canopy closes (the game takes no counts) for 10 s on the deck while the head looks about, the camera built every frame or only when it
    // changes: probes only (a handful of counts, then a stop and a second's quiet), nothing learned, no flip; the canopy shut, the head followed within
    // 3.5 s.
    {
        int failed = 0;
        char said[900] = "";
        size_t used = 0;
        for (int onChange = 0; onChange < 2; ++onChange) {
            Flight s;
            s.writeOnChange = onChange != 0;
            s.deaf = true;
            const auto head = [](double t, float& y, float& p) {
                y = t < 1.0 ? 0.0f : t < 3.0 ? 30.0f : t < 5.5 ? -40.0f : t < 7.0 ? 0.0f : t < 9.0 ? 50.0f : 20.0f;
                p = t < 1.0 ? 0.0f : t < 3.0 ? -10.0f : t < 5.5 ? 0.0f : t < 7.0 ? 15.0f : t < 9.0 ? -20.0f : -8.0f;
            };
            int perSecond[10][2] = {};
            float off = 0.0f;
            int learnedDeaf = 0, flipsDeaf = 0;
            float perYaw = 0.0f, perPitch = 0.0f;
            for (int f = 0; f < 14 * 72; ++f) {
                const double t = f / 72.0;
                float hy = 0.0f, hp = 0.0f;
                head(t, hy, hp);
                if (f == 10 * 72)
                    s.deaf = false;
                const int y0 = s.sentYaw, p0 = s.sentPitch;
                s.Step(t, hy, hp);
                if (t < 10.0) {
                    perSecond[static_cast<int>(t)][0] += s.sentYaw - y0;
                    perSecond[static_cast<int>(t)][1] += s.sentPitch - p0;
                }
                if (f == 10 * 72 - 1) {
                    learnedDeaf = s.Learned(), flipsDeaf = s.Flips();
                    perYaw = s.look.yaw.perCount * s.look.yaw.sign, perPitch = s.look.pitch.perCount * s.look.pitch.sign;
                }
                if (f == static_cast<int>(13.5 * 72.0))
                    off = std::max(std::fabs(s.yaw - 20.0f), std::fabs(s.pitch + 8.0f));
            }
            int most = 0, total = 0;
            for (auto& second : perSecond) {
                most = std::max(most, std::max(second[0], second[1]));
                total += second[0] + second[1];
            }
            const bool ok = learnedDeaf == 0 && flipsDeaf == 0 && perYaw == YawRules().startPerCount && perPitch == -PitchRules().startPerCount &&
                            most <= 30 && total <= 200 && s.look.yaw.unanswered >= 1 && off < 1.0f;
            failed += !ok;
            used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                      "%s%s: %s, %d counts in the 10 s (%d in a second at most), %d learned, %d flips, the degrees a count "
                                                      "%.3f %.3f, %d and %d unanswered; shut, %.2f off 3.5 s after",
                                                      onChange ? "; " : "", onChange ? "built when it changes" : "built every frame", ok ? "ok" : "WRONG", total,
                                                      most, learnedDeaf, flipsDeaf, perYaw, perPitch, s.look.yaw.unanswered, s.look.pitch.unanswered, off));
            if (used >= sizeof(said))
                used = sizeof(said) - 1;
        }
        Report("v4", "the canopy still open (the game deaf to the mouse) for 10 s while the head looks about: probes only, nothing learned; shut, followed",
               failed == 0, "%s", said);
    }
    // v5: the model of the game camera's filter (jetseat::ModelGimbal: the jet's frames turned by the gimbal commanded, averaged over 10 builds) against
    // the simulated camera (quaternions averaged) at 180 degrees a second, the three turns: within 0.2 degrees on each axis at every build of the turn,
    // the head still; and while the head turns 60 degrees in a quarter of a second in such a turn (the command moving), the worst said.
    {
        float worst = 0.0f, worstMoving = 0.0f;
        int builds = 0;
        for (int kind = 0; kind < 3; ++kind)
            for (int moving = 0; moving < 2; ++moving) {
                Flight s;
                s.source = 1;
                s.startRoll = kind == 0 ? 60.0f : 0.0f;
                s.TurnKind(kind);
                s.rate = 180.0, s.turnFrom = 4.0, s.turnTo = 8.0;
                for (int f = 0; f < 9 * 72; ++f) {
                    const double t = f / 72.0;
                    const float u = moving ? static_cast<float>(std::clamp((t - 5.0) / 0.25, 0.0, 1.0)) : 0.0f;
                    s.Step(t, 25.0f - 60.0f * u, -10.0f + 10.0f * u);
                    if (t >= 4.0 && t < 8.0 && s.last.residual) {
                        const float r = std::max(std::fabs(s.last.residualYaw), std::fabs(s.last.residualPitch));
                        if (moving)
                            worstMoving = std::max(worstMoving, r);
                        else
                            worst = std::max(worst, r), ++builds;
                    }
                }
            }
        Report("v5", "the camera filter's model at 180 degrees a second, the three turns, the head still: within 0.2 degrees of the simulated camera at "
                     "every build of the turn",
               worst < 0.2f && builds > 600, "%.3f degrees at worst over %d builds; with the head turning 60 degrees in the turn, %.3f at worst", worst, builds,
               worstMoving);
    }
    // v6: nothing learned from a move not read trusted all through: the game's degrees a count 0.6 and 0.25 (the rules start from 0.45 and 0.31), the
    // jet turning at 90 a second from 1 s to 6 s while the head moves about, each source: nothing learned and no flip in the turn; calm after it, the next
    // moves learn both within 5%.
    {
        int failed = 0;
        char said[900] = "";
        size_t used = 0;
        for (int source = 0; source < 3; ++source) {
            Flight s;
            s.source = source;
            s.yawPer = 0.6f, s.pitchPer = 0.25f;
            s.startRoll = 60.0f;
            s.TurnKind(0);
            s.rate = 90.0, s.turnFrom = 1.0, s.turnTo = 6.0;
            const float steps[][2] = {{20.0f, -5.0f}, {-15.0f, 10.0f}, {30.0f, -15.0f}, {0.0f, 0.0f}, {-25.0f, 5.0f}, {10.0f, -10.0f}};
            int learnedTurn = 0, flipsTurn = 0;
            for (int f = 0; f < 13 * 72; ++f) {
                const double t = f / 72.0;
                float hy = 0.0f, hp = 0.0f;
                if (t >= 1.5 && t < 6.0) {
                    const int k = static_cast<int>((t - 1.5) / 0.8) % 6;
                    hy = steps[k][0], hp = steps[k][1];
                } else if (t >= 7.0) {
                    const int k = static_cast<int>((t - 7.0) / 1.5) % 6;
                    hy = steps[k][0], hp = steps[k][1];
                }
                s.Step(t, hy, hp);
                if (f == 6 * 72)
                    learnedTurn = s.Learned(), flipsTurn = s.Flips();
            }
            const float yawPer = s.look.yaw.perCount * s.look.yaw.sign, pitchPer = s.look.pitch.perCount * s.look.pitch.sign;
            const bool ok = learnedTurn == 0 && flipsTurn == 0 && s.look.yaw.learned >= 1 && s.look.pitch.learned >= 1 && std::fabs(yawPer - 0.6f) < 0.03f &&
                            std::fabs(pitchPer + 0.25f) < 0.0125f && s.Flips() == 0;
            failed += !ok;
            used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                      "%sjetmeasure %d: %s, %d learned and %d flips in the turn, then %d and %d learned: %.4f %.4f", source ? "; " : "",
                                                      source, ok ? "ok" : "WRONG", learnedTurn, flipsTurn, s.look.yaw.learned, s.look.pitch.learned, yawPer,
                                                      pitchPer));
            if (used >= sizeof(said))
                used = sizeof(said) - 1;
        }
        // (and one move, 3.5 degrees at the game's 0.6: its first count on a reading not trusted, its rest read trusted and settled, not judged; the same
        // move read trusted all through, learned)
        const auto move = [](bool trustedFirst, int& judged) {
            SimGimbal g;
            g.perCount = 0.6f;
            g.Start(0.0f);
            SteerAxis s;
            judged = 0;
            for (int f = 0; f < 2 * 72; ++f) {
                const double t = f / 72.0;
                const float camera = g.Camera();
                const Reading reading = !trustedFirst && f >= 35 && f <= 40 ? Reading::kUntrusted : Reading::kTrusted;
                const SteerOut o = SteerStep(s, f < 36 ? 0.0f : 3.5f, -kYawMost, kYawMost, camera, reading, t, true, YawRules());
                g.Send(o.counts);
                judged += o.judged;
            }
            return s.learned;
        };
        int judgedSplit = 0, judgedWhole = 0;
        const int learnedSplit = move(false, judgedSplit), learnedWhole = move(true, judgedWhole);
        const bool span = learnedSplit == 0 && judgedSplit == 0 && learnedWhole == 1 && judgedWhole == 1;
        Report("v6", "learning only from moves read trusted all through: none in a turn whatever the head does, each jetmeasure; calm, learned within 5%; a "
                     "move begun on a reading not trusted never judged, the same move read trusted all through learned",
               failed == 0 && span, "%s; begun untrusted: %d judged, %d learned; trusted all through: %d judged, %d learned", said, judgedSplit, learnedSplit,
               judgedWhole, learnedWhole);
    }
    // v7: the weapon camera's reading (jetmeasure 2): used while its write is younger than 30 ms (trusted with the jet calm), none from an older one; on
    // the deck the head followed by it.
    {
        Flight s;
        s.source = 2;
        for (int f = 0; f < 36; ++f)
            s.Step(f / 72.0, 0.0f, 0.0f);
        const LookOut young = s.last;
        s.weaponAgeMs = 45.0;
        s.Step(36 / 72.0, 0.0f, 0.0f);
        const LookOut old = s.last;
        Flight d;
        d.source = 2;
        const auto head = [](double t, float& y, float& p) {
            y = t < 1.0 ? 0.0f : t < 3.0 ? -35.0f : 15.0f;
            p = t < 1.0 ? 0.0f : t < 3.0 ? 12.0f : -25.0f;
        };
        float worst = 0.0f;
        for (int f = 0; f < 5 * 72; ++f) {
            const double t = f / 72.0;
            float hy = 0.0f, hp = 0.0f;
            head(t, hy, hp);
            d.Step(t, hy, hp);
            if (f == 2 * 72 || f == 4 * 72) {
                head(t, hy, hp);
                worst = std::max(worst, std::max(std::fabs(d.yaw - hy), std::fabs(d.pitch - hp)));
            }
        }
        const bool ok = young.used == Source::kWeapon && young.reading == Reading::kTrusted && young.weaponFresh && !old.weaponFresh &&
                        old.reading == Reading::kNone && worst < 1.0f && d.look.yaw.learned >= 1 && d.look.pitch.learned >= 1;
        Report("v7", "the weapon camera's reading (jetmeasure 2): taken from a write 5 ms old (trusted, the jet calm), none from one 45 ms old; on the deck "
                     "each step followed within a degree within a second",
               ok, "5 ms: %s, %s; 45 ms: %s; %.2f off at worst; learned %d and %d", SourceName(young.used), ReadingName(young.reading),
               ReadingName(old.reading), worst, d.look.yaw.learned, d.look.pitch.learned);
    }
    // v8: the game's weapon camera never turned in a jet seat (camera.cpp's debug-register handler, read from the source): its rows recorded as the game
    // wrote them first, then TurnLocal only where jetseat::WeaponCameraTurned says (outside the jet's seats), the weapon camera's test move (wcam) only
    // outside them; WeaponCameraTurned false in both seats.
    {
        const std::string camera = ReadProjectFile("camera.cpp");
        const size_t branch = camera.find("        if (watched == g_weaponAddress.load(std::memory_order_relaxed)) {");
        const size_t end = branch == std::string::npos ? std::string::npos : camera.find("            continue;  // the weapon camera never gets the eye shift", branch);
        bool ok = branch != std::string::npos && end != std::string::npos;
        int turns = 0;
        if (ok) {
            const std::string block = camera.substr(branch, end - branch);
            const size_t rows = block.find("g_weaponRows[3 * r + k].store(m[4 * r + k], std::memory_order_relaxed);");
            const size_t gate = block.find("            if (jetseat::WeaponCameraTurned(view.active, jetSeat) && !(view.turn.ride && cockpit::SightOnGun(seat))) {");
            const size_t turn = block.find("                TurnLocal(m, local);");
            const size_t test = block.find("            if (g_weaponTest.load(std::memory_order_relaxed) && jetSeat == jetseat::Kind::kNone) {");
            for (size_t at = block.find("TurnLocal("); at != std::string::npos; at = block.find("TurnLocal(", at + 1))
                ++turns;
            ok = rows != std::string::npos && gate != std::string::npos && turn != std::string::npos && test != std::string::npos && rows < gate &&
                 gate < turn && turn < test && turns == 1 && block.find("            const jetseat::Kind jetSeat = mountseat::Jet();") < gate;
        }
        const bool rule = !WeaponCameraTurned(true, Kind::kBack) && !WeaponCameraTurned(true, Kind::kPod) && WeaponCameraTurned(true, Kind::kNone) &&
                          !WeaponCameraTurned(false, Kind::kNone);
        Report("v8", "camera.cpp: the weapon camera's rows recorded as written, then turned only outside the jet's seats (the one TurnLocal in its branch "
                     "behind WeaponCameraTurned), its test move only outside them; WeaponCameraTurned false in both seats",
               ok && rule, "the source %s (%d TurnLocal in the branch); the rule %s", camera.empty() ? "NOT FOUND" : ok ? "as it should be" : "WRONG", turns,
               rule ? "right" : "WRONG");
    }
    // v9: a new jet, a checkpoint's load, the seat left (the seat's key: its kind, the jet's address, the soldier as the server found it) start the look
    // afresh: everything from the rules' start (the first build kept -0.025 and 2.000 degrees a count across a death's reload). Learned wrong on a first
    // jet (the game's yaw 0.8, its pitch inverted), the key changed: the start's 0.45 and -0.31 again, nothing steered, learned or noted kept; on the
    // second jet (the game's 0.43 and 0.30) learned from there. And mountseat.cpp wired so (read from the source).
    {
        SeatKey a;
        a.kind = Kind::kBack, a.vehicle = 0xEA3093C0u, a.soldier = 7;
        SeatKey b = a, c = a, d = a, e = a;
        b.vehicle = 0xEA438430u, c.soldier = 8, d.kind = Kind::kNone, e.kind = Kind::kPod;
        const bool keys = !SeatKeyChanged(a, a) && SeatKeyChanged(a, b) && SeatKeyChanged(a, c) && SeatKeyChanged(a, d) && SeatKeyChanged(a, e);
        Flight s;
        s.yawPer = 0.8f, s.pitchWay = 1.0f;
        for (int f = 0; f < 4 * 72; ++f) {
            const double t = f / 72.0;
            s.Step(t, t < 1.0 ? 0.0f : t < 2.5 ? 40.0f : -20.0f, t < 1.0 ? 0.0f : t < 2.5 ? -15.0f : 10.0f);
        }
        const float firstYaw = s.look.yaw.perCount * s.look.yaw.sign, firstPitch = s.look.pitch.perCount * s.look.pitch.sign;
        LookReset(s.look);
        s.held = Held{};
        const Look fresh;
        const bool reset = s.look.yaw.perCount == fresh.yaw.perCount && s.look.pitch.perCount == fresh.pitch.perCount && !s.look.yaw.started &&
                           !s.look.pitch.started && !s.look.yaw.have && !s.look.pitch.have && s.look.yaw.command == 0.0f && s.look.pitch.command == 0.0f &&
                           s.look.history.count == 0 && !s.look.haveFresh && s.look.yaw.learned == 0 && s.look.pitch.flips == 0;
        // (the second jet: the gimbal where the game puts it in the new seat, the game's own numbers)
        s.yawPer = 0.43f, s.pitchWay = -1.0f, s.yaw = 0.0f, s.pitch = 0.0f;
        s.seen.clear();
        s.target = Target{};
        float startYaw = 0.0f, startPitch = 0.0f;
        bool startTaken = false;
        for (int f = 0; f < 4 * 72; ++f) {
            const double t = 10.0 + f / 72.0;
            s.Step(t, f < 72 ? 0.0f : 30.0f, f < 72 ? 0.0f : -12.0f);
            if (!startTaken && s.look.yaw.started) {
                startTaken = true;
                startYaw = s.look.yaw.perCount * s.look.yaw.sign, startPitch = s.look.pitch.perCount * s.look.pitch.sign;
            }
        }
        const std::string seat = ReadProjectFile("mountseat.cpp");
        const auto has = [&](const char* what) { return seat.find(what) != std::string::npos; };
        const bool wired = has("        key.soldier = god::SoldierSerial();") && has("        if (jetseat::SeatKeyChanged(g_jetKey, key)) {") &&
                           has("            g_jetSerial.fetch_add(1, std::memory_order_release);") &&
                           has("    if (kind != j.kind || steer != j.steering || serial != j.serial) {") && has("        jetseat::LookReset(j.look);") &&
                           has("        g_jetHeld = jetseat::Held{};");
        const bool ok = keys && reset && startYaw == YawRules().startPerCount && startPitch == -PitchRules().startPerCount &&
                        std::fabs(s.look.yaw.perCount * s.look.yaw.sign - 0.43f) < 0.02f && std::fabs(s.look.pitch.perCount * s.look.pitch.sign + 0.30f) < 0.015f &&
                        std::fabs(s.yaw - 30.0f) < 1.0f && std::fabs(s.pitch + 12.0f) < 1.0f && wired;
        Report("v9", "the look afresh on a new jet, a checkpoint's load or the seat left: the key's three parts each tell it; what the first jet taught "
                     "(the yaw 0.8, the pitch inverted) gone, the second started from the rules' 0.45 and -0.31 and learned its own; mountseat.cpp wired so",
               ok, "keys %s; the first jet learned %.3f %.3f; reset %s; the second started from %.3f %.3f, learned %.4f %.4f, the gimbal %.2f %.2f; the source "
               "%s",
               keys ? "right" : "WRONG", firstYaw, firstPitch, reset ? "whole" : "NOT whole", startYaw, startPitch, s.look.yaw.perCount * s.look.yaw.sign,
               s.look.pitch.perCount * s.look.pitch.sign, s.yaw, s.pitch, seat.empty() ? "NOT FOUND" : wired ? "wired" : "NOT wired");
    }
    // v10: the game's limits never teach (the deck of 2026-12-18: the head at a yaw of 118 to 158 each side, pitched down 5; the game held the pitch between
    // -0.2 and -2.8, and the first build learned 0.010 degrees a count, sent 1200 counts a second and flipped the yaw). The game's pitch narrowing with its
    // yaw past 118 (-2.8 there, -0.2 at 158), the head swinging side to side every second for 20 s, then back at 60: nothing learned on the pitch, no flip,
    // the yaw's degrees a count kept, few counts; back inside, the pitch at -5 within 2 s.
    {
        Flight s;
        s.narrowing = true;
        const float fractions[10] = {0.0f, 0.55f, 0.8f, 0.05f, 0.42f, 0.95f, 0.27f, 0.68f, 0.12f, 1.0f};
        const auto head = [&](double t, float& y, float& p) {
            p = -5.0f;
            if (t < 3.0 || t >= 23.0) {
                y = 60.0f;
                return;
            }
            const int k = static_cast<int>(t - 3.0);
            y = (k % 2 ? -1.0f : 1.0f) * (118.0f + 40.0f * fractions[k % 10]);
        };
        float perYaw = 0.0f, perPitch = 0.0f;
        int learnedPitch = 0, mostPitch = 0, mostYaw = 0, sweepPitch = 0, second[2] = {};
        int lastSecond = -1;
        float off = 0.0f, lowest = 0.0f;
        for (int f = 0; f < 26 * 72; ++f) {
            const double t = f / 72.0;
            float hy = 0.0f, hp = 0.0f;
            head(t, hy, hp);
            const int y0 = s.sentYaw, p0 = s.sentPitch;
            s.Step(t, hy, hp);
            if (f == 3 * 72 - 1) {
                perYaw = s.look.yaw.perCount * s.look.yaw.sign, perPitch = s.look.pitch.perCount * s.look.pitch.sign;
                learnedPitch = s.look.pitch.learned;
            }
            if (t >= 3.0 && t < 23.0) {
                const int now = static_cast<int>(t);
                if (now != lastSecond) {
                    mostYaw = std::max(mostYaw, second[0]), mostPitch = std::max(mostPitch, second[1]);
                    second[0] = second[1] = 0;
                    lastSecond = now;
                }
                second[0] += s.sentYaw - y0, second[1] += s.sentPitch - p0;
                sweepPitch += s.sentPitch - p0;
                lowest = std::min(lowest, s.pitch);
            }
            if (f == 25 * 72)
                off = std::fabs(s.pitch + 5.0f);
        }
        const float yawNow = s.look.yaw.perCount * s.look.yaw.sign, pitchNow = s.look.pitch.perCount * s.look.pitch.sign;
        const bool ok = s.look.pitch.learned == learnedPitch && pitchNow == perPitch && s.Flips() == 0 && std::fabs(yawNow - 0.43f) < 0.03f &&
                        std::fabs(perYaw - 0.43f) < 0.03f && mostPitch <= 60 && sweepPitch <= 600 && off < 1.0f;
        Report("v10", "the deck's narrowing pitch (the head swinging between 118 and 158 each side, pitched down 5, for 20 s): nothing learned on the pitch, "
                      "no flip, the yaw's degrees a count kept, the pitch's counts few; back inside, the pitch at -5",
               ok, "the pitch's degrees a count %.4f (from %.4f), learned %d times in the swing; the yaw's %.4f (from %.4f); %d flips; the pitch's counts %d in "
               "the 20 s, %d in a second at most (the yaw's %d at most); %d stops found on the pitch; the gimbal's pitch down to %.2f; back inside, %.2f off",
               pitchNow, perPitch, s.look.pitch.learned - learnedPitch, yawNow, perYaw, s.Flips(), sweepPitch, mostPitch, mostYaw, s.look.pitch.stopsFound,
               lowest, off);
    }
    // v11: a death (the game's camera for about 3 s before the checkpoint's load is the death's): nothing learned or steered from it. Four ways it might
    // look: a scripted camera; the player's camera away from the seat; the player's at the seat, frozen in the world while the jet tumbles (rolling 300 a
    // second); the player's at the seat turning by itself (40 degrees at 20 a second) with the jet still. The game deaf to the mouse throughout, the head
    // looking about. Nothing learned and no flip in any; the first two: no count and no reading at all; frozen in a tumble: nothing trusted past the
    // tumble's first frames, no stop, no start again, the counts no more than the head's moves; turning by itself: once it has settled, a start there and
    // the way back to the head sent, no answer, a stop. Then the load: the look afresh, the steering back on the head within 2 s.
    {
        const char* ways[4] = {"scripted", "away from the seat", "frozen while the jet tumbles", "turning by itself, the jet still"};
        int failed = 0;
        char said[3600] = "";
        size_t used = 0;
        for (int run = 0; run < 8; ++run) {
            const int way = run % 4, source = run < 4 ? kDefaultSource : 2;  // (the weapon camera's reading too: it reads the gimbal whatever is drawn)
            Flight s;
            s.source = source;
            if (way == 2) {
                s.TurnKind(1);
                s.rate = 300.0, s.turnFrom = 4.0, s.turnTo = 7.0;
            }
            const auto head = [](double t, float& y, float& p) {
                y = t < 4.5 ? 20.0f : t < 5.5 ? -30.0f : t < 6.3 ? 10.0f : 25.0f;
                p = t < 4.5 ? -8.0f : t < 5.5 ? 6.0f : t < 6.3 ? -20.0f : -5.0f;
            };
            int learned = 0, flips = 0, stops = 0, rebases = 0, learnedDeath = 0, flipsDeath = 0, stopsDeath = 0, rebasesDeath = 0;
            int sentDeath = 0, readDeath = 0, trustedLate = 0;
            float perYaw = 0.45f, perPitch = 0.31f, off = 0.0f;
            for (int f = 0; f < 10 * 72; ++f) {
                const double t = f / 72.0;
                if (f == 4 * 72) {
                    learned = s.Learned(), flips = s.Flips();
                    stops = s.look.yaw.stopsFound + s.look.pitch.stopsFound, rebases = s.look.yaw.rebases + s.look.pitch.rebases;
                    perYaw = s.look.yaw.perCount, perPitch = s.look.pitch.perCount;
                    s.deaf = true;
                    if (way == 0)
                        s.cameraKind = 2;
                    else if (way == 1)
                        s.seated = false;
                    else if (way == 2)
                        s.freeze = true;
                }
                if (way == 3)
                    s.drift = t < 4.0 || t >= 7.0 ? 0.0f : static_cast<float>(std::min(40.0, 20.0 * (t - 4.0)));
                if (f == 7 * 72) {
                    learnedDeath = s.Learned() - learned, flipsDeath = s.Flips() - flips;
                    stopsDeath = s.look.yaw.stopsFound + s.look.pitch.stopsFound - stops;
                    rebasesDeath = s.look.yaw.rebases + s.look.pitch.rebases - rebases;
                    // The load: a new soldier (the seat's key: the look afresh, JetBuild's held reading gone), the player's own camera at the seat again,
                    // the jet and the gimbal where the game starts them.
                    s.deaf = false, s.cameraKind = 1, s.seated = true, s.freeze = false, s.drift = 0.0f, s.rate = 0.0;
                    s.yaw = 0.0f, s.pitch = 0.0f, s.arriveYaw = s.arrivePitch = 0.0f;
                    s.seen.clear();
                    LookReset(s.look);
                    s.held = Held{};
                    s.target = Target{};
                }
                float hy = 0.0f, hp = 0.0f;
                head(t, hy, hp);
                const int before = s.sentYaw + s.sentPitch;
                s.Step(t, hy, hp);
                if (t >= 4.0 && t < 7.0) {
                    sentDeath += s.sentYaw + s.sentPitch - before;
                    readDeath += s.last.reading != Reading::kNone;
                    trustedLate += t >= 4.2 && s.last.reading == Reading::kTrusted;
                }
                if (f == 9 * 72)
                    off = std::max(std::fabs(s.yaw - 25.0f), std::fabs(s.pitch + 5.0f));
            }
            // (the head's moves in the death: 105 degrees of yaw, 55 of pitch, at the degrees a count learned before it)
            const int headWorth = static_cast<int>(105.0f / perYaw + 55.0f / perPitch) + 4;
            bool ok = learnedDeath == 0 && flipsDeath == 0 && off < 1.0f;
            if (way <= 1)
                ok = ok && sentDeath == 0 && readDeath == 0;
            else if (way == 2)
                ok = ok && trustedLate == 0 && stopsDeath == 0 && rebasesDeath == 0 && sentDeath <= headWorth;
            else if (source != 2)
                ok = ok && sentDeath <= headWorth + static_cast<int>(40.0f / perYaw) + 40;
            else
                ok = ok && sentDeath <= headWorth + 40;  // (the weapon camera reads the gimbal, not the turning picture: no start there)
            failed += !ok;
            used += static_cast<size_t>(std::snprintf(said + used, sizeof(said) - used,
                                                      "%s%s, jetmeasure %d: %s, %d counts in the death (the head's moves %d), %d readings (%d trusted after its "
                                                      "first 0.2 s), %d learned, %d flips, %d stops, %d rebases; after the load %.2f off at 9 s",
                                                      run ? "; " : "", ways[way], source, ok ? "ok" : "WRONG", sentDeath, headWorth, readDeath, trustedLate,
                                                      learnedDeath, flipsDeath, stopsDeath, rebasesDeath, off));
            if (used >= sizeof(said))
                used = sizeof(said) - 1;
        }
        Report("v11", "a death's camera for 3 s (scripted, away from the seat, frozen while the jet tumbles, turning by itself): nothing learned from it, no "
                      "flip, nothing read or sent from the first two, counts bounded in the others; the load: the look afresh, back on the head within 2 s",
               failed == 0, "%s", said);
    }
    // v12: the back seat's eye at the seat's point (SeatEyeMove): the game's camera swaying about the seat (the flight's extremes: sideways -0.16 to 0.19,
    // up 1.25 to 1.55, forward 2.96 to 3.26), the jet banked and climbing: the eye moved to the same point of the jet every time (within 0.1 mm), none
    // for a camera over a metre from it or anything not finite; AtSeat true for all those places, false for the scripted intro's camera and one 5 m
    // behind (a death's).
    {
        Flight s;
        s.startYaw = -40.0f, s.startPitch = 20.0f, s.startRoll = 70.0f;
        const Frame j = s.Jet(0.0);
        const float places[][3] = {{-0.16f, 1.25f, 2.96f}, {0.19f, 1.55f, 3.26f}, {0.0f, 1.47f, 3.17f}, {0.08f, 1.30f, 3.05f}, {-0.1f, 1.52f, 3.22f}};
        float worst = 0.0f;
        bool all = true, seated = true;
        for (const auto& p : places) {
            const float inJet[3] = {p[0], p[1], -p[2]};
            float world[3], eye[3], move[3], at[3];
            OutOfJet(j, inJet, world);
            for (int i = 0; i < 3; ++i)
                eye[i] = j.place[i] + world[i];
            all = all && SeatEyeMove(j, eye, kSeatEye, move);
            for (int i = 0; i < 3; ++i)
                eye[i] += move[i];
            CameraInJet(j, eye, at);
            for (int i = 0; i < 3; ++i)
                worst = std::max(worst, std::fabs(at[i] - kSeatEye[i]));
            seated = seated && AtSeat(p);
        }
        const float farPlace[3] = {0.0f, 1.47f, 1.6f}, intro[3] = {-1.02f, 0.55f, 4.07f}, behind[3] = {0.0f, 2.5f, -1.8f};
        float farEye[3], world[3], move[3] = {1.0f, 1.0f, 1.0f};
        const float farInJet[3] = {farPlace[0], farPlace[1], -farPlace[2]};
        OutOfJet(j, farInJet, world);
        for (int i = 0; i < 3; ++i)
            farEye[i] = j.place[i] + world[i];
        const bool farRefused = !SeatEyeMove(j, farEye, kSeatEye, move) && move[0] == 0.0f && move[1] == 0.0f && move[2] == 0.0f;
        const float nan[3] = {std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f};
        const bool nanRefused = !SeatEyeMove(j, nan, kSeatEye, move) && !AtSeat(nan);
        const bool ok = all && worst < 1e-4f && farRefused && nanRefused && seated && !AtSeat(intro) && !AtSeat(behind);
        Report("v12", "the back seat's eye at the seat's point wherever the game's camera sways (within a metre), the jet banked and climbing; none from a "
                      "camera 1.6 m off or not finite; at the seat for the flight's places, not for the intro's camera or a death's 5 m behind",
               ok, "moved %d, %.6f m off at worst; 1.6 m off %s; not finite %s; at the seat %d, the intro's %d, behind %d", all, worst,
               farRefused ? "refused" : "TAKEN", nanRefused ? "refused" : "TAKEN", seated, AtSeat(intro), AtSeat(behind));
    }
    // v14: a stop of the game's found by no answer holds (the second build's C): the game's own stop at 150 (nearer than the steering's 160, where
    // nothing is learned), the head going on from 140 to 158: the answer short of it teaching nothing, asked again from where the camera stands, no
    // answer: a stop. Nothing sent toward it while it stands (2 s, past the quiet's second too); forgotten after its time, probed again (a handful of
    // counts); the other way served once the quiet is over; the degrees a count kept.
    {
        SimGimbal g;
        g.perCount = 0.43f;
        g.hi = 150.0f;
        g.Start(0.0f);
        SteerAxis s;
        const SteerRules r = YawRules();
        Simulate(g, s, r, [](float t) { return t < 0.3f ? 0.0f : t < 1.5f ? 5.0f : 0.0f; }, 3.0f, 3.0f, -kYawMost, kYawMost);  // (learned on small moves)
        double stopAt = -1.0;
        int sentHeld = 0, sentAfter = 0, stopsThen = 0;
        float off = 0.0f;
        for (int f = 0; f < 8 * 72; ++f) {
            const double t = 3.0 + f / 72.0;
            const float camera = g.Camera();
            const SteerOut o = SteerStep(s, t < 4.0 ? 140.0f : t < 8.0 ? 158.0f : 100.0f, -kYawMost, kYawMost, camera, Reading::kTrusted, t, true, r);
            g.Send(o.counts);
            if (o.stopped && stopAt < 0.0)
                stopAt = t, stopsThen = s.stopsFound;
            if (stopAt >= 0.0 && t > stopAt && t < stopAt + r.stopSeconds - 0.05 && o.counts > 0)
                sentHeld += o.counts;
            if (stopAt >= 0.0 && t >= stopAt + r.stopSeconds && t < stopAt + r.stopSeconds + 0.5)
                sentAfter += std::abs(o.counts);
            off = std::fabs(camera - 100.0f);
        }
        const bool ok = stopAt > 4.0 && stopAt < 5.5 && sentHeld == 0 && sentAfter > 0 && sentAfter <= 30 && off < 1.0f && s.flips == 0 &&
                        std::fabs(s.perCount - 0.43f) < 0.02f;
        Report("v14", "a stop found by no answer at the game's own stop (150, the head going to 158): nothing sent toward it while it stands (2 s, past "
                      "the quiet's second), then probed again; the other way served; nothing learned against it",
               ok, "the stop found at %.2f s (%d found then, %d in all), %d counts toward it while it stood, %d in the half second after it went, %.2f off "
               "the other way at the end, %d flips, %.4f a count",
               stopAt, stopsThen, s.stopsFound, sentHeld, sentAfter, off, s.flips, s.perCount);
    }
    // v15: the learning's windows and the way borne out (the second build's 5): each rest's ratio taken within its window (the first rest's 0.5..2,
    // a later one's 0.8..1.25 on half a step), so a rest the game spoiled (its gimbal moved by itself mid-move) moves the degrees a count by that much
    // at most and the rests after bring it back on the game's (within the rests' own error, 0.9..1.11); never past 1.0 a count; the way turned round
    // by a rest going the other way by half the turn asked or more, only while it hasn't been borne out twice; a rest going the other way by less is no
    // answer (a stop), never a turn of way.
    {
        const SteerRules r = YawRules();
        struct Rig {
            SimGimbal g;
            SteerAxis s;
            double clock = 0.0;
            explicit Rig(float game) {
                g.perCount = game;
                g.Start(0.0f);
            }
        };
        // The axis steered to target for seconds on its own clock; kick: the game moving its gimbal by itself on the frame after the move's first
        // counts (mid-move: the rest not yet judged); firstLearned: the degrees a count as the call's first learning left them (else as before it).
        const auto drive = [&r](Rig& k, float target, float seconds, float kick = 0.0f, float* firstLearned = nullptr) {
            bool kicked = kick == 0.0f, sent = false;
            const int learnedBefore = k.s.learned;
            if (firstLearned)
                *firstLearned = k.s.started ? k.s.perCount : r.startPerCount;
            for (int f = 0; f < static_cast<int>(seconds * 72.0f); ++f, k.clock += 1.0 / 72.0) {
                if (!kicked && sent) {
                    k.g.angle = mountgun::Clamp(k.g.angle + kick, k.g.lo, k.g.hi);
                    kicked = true;
                }
                const SteerOut o = SteerStep(k.s, target, -kYawMost, kYawMost, k.g.Camera(), Reading::kTrusted, k.clock, true, r);
                k.g.Send(o.counts);
                sent = sent || o.counts != 0;
                if (firstLearned && k.s.learned == learnedBefore + 1 && o.learned)
                    *firstLearned = k.s.perCount;
            }
        };
        const auto steps = [&drive](Rig& k, int n) {
            for (int i = 0; i < n; ++i)
                drive(k, i % 2 ? -10.0f : 10.0f, 1.0f);
        };
        // The first rest spoiled (a probe of 3 made 15 by the game: a ratio of 5): twice at most; the rests after back within their error.
        Rig a(0.45f);
        drive(a, 0.0f, 0.5f);
        float first = 0.0f;
        drive(a, 3.0f, 1.5f, 12.0f, &first);
        steps(a, 12);
        drive(a, 0.0f, 1.5f);
        const float back = a.s.perCount;
        // A later rest spoiled (a move of 5 made 15: a ratio of about 3): 1.118 times at most (1.25 on half a step).
        const float before = a.s.perCount;
        float later = 0.0f;
        drive(a, 5.0f, 1.5f, 10.0f, &later);
        // A game far quicker than the bounds (1.2 degrees a count): learned up to 1.0, never past it.
        Rig b(1.2f);
        drive(b, 0.0f, 0.5f);
        float most = 0.0f;
        for (int i = 0; i < 10; ++i) {
            drive(b, i % 2 ? -10.0f : 10.0f, 1.0f);
            most = std::max(most, b.s.perCount);
        }
        // The way: an axis borne out twice or more, the game turning its gimbal 12 back mid-move: never turned round. A fresh one so spoiled: turned
        // round (the rule's other side). A fresh one turned back by a share under a half: no answer, never turned round.
        Rig c(0.45f);
        drive(c, 0.0f, 0.5f);
        steps(c, 4);
        drive(c, 0.0f, 1.5f);
        const int confirmations = c.s.confirmations;
        drive(c, 4.0f, 1.5f, -12.0f);
        Rig d(0.45f);
        drive(d, 0.0f, 0.5f);
        drive(d, 3.0f, 1.5f, -12.0f);
        Rig e(0.45f);
        drive(e, 0.0f, 0.5f);
        drive(e, 10.0f, 1.5f, -5.2f);
        const bool ok = first <= 0.45f * 2.0f + 1e-4f && first >= 0.45f * 2.0f - 1e-3f && back >= 0.45f / 1.11f - 1e-3f && back <= 0.45f / 0.9f + 1e-3f &&
                        later <= before * 1.1185f && later >= before * 1.11f && most <= 1.0f && most >= 0.999f && confirmations >= 2 && c.s.flips == 0 &&
                        c.s.sign == 1.0f && d.s.flips >= 1 && e.s.flips == 0 && e.s.sign == 1.0f && e.s.stopsFound >= 1 && e.s.learned == 0;
        Report("v15", "the learning's windows: a first rest spoiled to a ratio of 5 learns twice at most and the rests after bring it back within their "
                      "error; a later one spoiled to 3 moves it 1.118 times at most; a game of 1.2 a count learned to 1.0, never past; a way borne out twice "
                      "not turned round by the game turning the gimbal back, a fresh one turned, a share under a half no answer",
               ok, "the first rest %.4f (the game's 0.45), back to %.4f; a later ratio of 3: %.4f to %.4f; the game's 1.2: %.4f at most; the way borne out "
               "%d times then %d flips (its way %+.0f); a fresh one %d flips; a share under a half %d flips, %d stops, %d learned",
               first, back, before, later, most, confirmations, c.s.flips, c.s.sign, d.s.flips, e.s.flips, e.s.stopsFound, e.s.learned);
    }
    // v13: every axis's counts within its allowance (budgetRanges times its range a second at its degrees a count): a target flung 300 degrees across
    // every frame for 3 s (nothing real does that), the reading not trusted (no stop or rest to hold it): the counts sent no more than the allowance
    // (a second's worth at the start and the rate after), and cut.
    {
        SteerAxis s;
        const SteerRules r = YawRules();
        for (int f = 0; f < 20; ++f)
            SteerStep(s, 0.0f, -kYawMost, kYawMost, 0.0f, Reading::kTrusted, f / 72.0, true, r);
        s.confirmed = true, s.confirmations = r.signConfirmations;  // (its degrees a count borne out: no probe's cut)
        int sent = 0, cut = 0;
        for (int f = 0; f < 3 * 72; ++f) {
            const SteerOut o = SteerStep(s, f % 2 ? -150.0f : 150.0f, -kYawMost, kYawMost, 0.0f, Reading::kUntrusted, (20 + f) / 72.0, true, r);
            sent += std::abs(o.counts);
            cut += o.cut;
        }
        const float rate = r.budgetRanges * 2.0f * kYawMost / r.startPerCount;
        Report("v13", "the counts' allowance: a target flung 300 degrees each frame for 3 s: no more sent than a second's worth and 3 s at its rate",
               sent <= static_cast<int>(rate * 4.0f) + 1 && cut > 0 && sent > static_cast<int>(rate), "%d counts sent (the allowance %.0f a second), %d "
               "frames cut", sent, rate, cut);
    }
}

// ------------------------------------------------------------------ o, r: the third build's steering ------------------------------------------------------------------

// The back seat as the flight of 2026-12-21 showed it (jetsteer.h's comment), written on its own: the base three stabilised joints (roll, pitch, yaw), each
// locked to the world and sprung back with lag, or one exponential of the whole frame (whole); the gimbal on the counts, each spread evenly from delay to
// delay + spread after it was sent, some lost (loss); the limits (yaw 160, pitch 75 up, 35 down within 130 of the nose and to nothing at 175; holdLow: the
// lowest past a yaw of 118 instead).
using Nine = jetsteer::Rows;
Nine NineOf(double yaw, double pitch, double roll) {  // the jet's frame from its angles (right, up, back in the world), as the extract has them
    const double d = 3.14159265358979323846 / 180.0, y = yaw * d, p = pitch * d, c = std::cos(roll * d), s = std::sin(roll * d);
    const double back[3] = {-std::sin(y) * std::cos(p), -std::sin(p), std::cos(y) * std::cos(p)}, flat[3] = {std::cos(y), 0.0, std::sin(y)};
    const double up[3] = {back[1] * flat[2] - back[2] * flat[1], back[2] * flat[0] - back[0] * flat[2], back[0] * flat[1] - back[1] * flat[0]};
    Nine r;
    for (int i = 0; i < 3; ++i)
        r.m[i] = c * flat[i] - s * up[i], r.m[3 + i] = s * flat[i] + c * up[i], r.m[6 + i] = back[i];
    return r;
}
struct Game {
    double lag = 0.37, delay = 0.028, spread = 0.050, yawPer = 0.43, pitchPer = -0.415, loss = 0.0, holdLow = -1e9;
    bool whole = false, deaf = false, writeOnChange = false;
    int cameraKind = 1;
    bool seated = true, scripted = false, front = true, frozen = false;
    double gimbal[2] = {};
    double kick[2] = {};  // degrees the game moves the gimbal by itself at the next build
    // its own state
    double joint[3] = {}, lastAt = -1.0, shown[2] = {};
    Nine parent[3], filtered;
    struct One {
        double at, degrees;
    };
    std::vector<One> sends[2];
    double view[3] = {}, written[2] = {-1000.0, -1000.0};
    Nine writtenJet;
    std::mt19937 chance{1221};
    jetsteer::Look look;
    jetsteer::Out out;
    LookIn in;
    int sent = 0;           // counts, all of them
    double off = 0.0;       // the camera's view off the head (degrees) at the last build
    bool reachable = true;  // the head's direction within the game's limits then

    double Low(double yaw) const {
        const double past = std::fabs(yaw) - 130.0, low = past <= 0.0 ? -35.0 : past >= 45.0 ? 0.0 : -35.0 * (1.0 - past / 45.0);
        return std::fabs(yaw) > 118.0 ? std::fmax(low, holdLow) : low;
    }
    static Nine Spin(const Nine& r, int axis, double angle) {
        const int i = (axis + 1) % 3, j = (axis + 2) % 3;
        const double c = std::cos(angle), s = std::sin(angle);
        Nine o = r;
        for (int k = 0; k < 3; ++k)
            o.m[3 * i + k] = c * r.m[3 * i + k] + s * r.m[3 * j + k], o.m[3 * j + k] = c * r.m[3 * j + k] - s * r.m[3 * i + k];
        return o;
    }
    static double About(const Nine& a, const Nine& b, int axis) {  // the turn from a to b about one of a's axes (radians)
        double w[3];
        jetsteer::TurnOf(a, b, w);
        return w[axis];
    }
    Nine BaseOf(const Nine& jet, double dt) {
        if (whole) {
            if (lastAt < 0.0)
                filtered = jet;
            const double k = 1.0 - std::exp(-dt / lag);
            double* m = filtered.m;
            for (int i = 3; i < 9; ++i)
                m[i] += (jet.m[i] - m[i]) * k;
            double l = std::sqrt(m[6] * m[6] + m[7] * m[7] + m[8] * m[8]);
            for (int i = 6; i < 9; ++i)
                m[i] /= l;
            const double along = m[3] * m[6] + m[4] * m[7] + m[5] * m[8];
            for (int i = 0; i < 3; ++i)
                m[3 + i] -= along * m[6 + i];
            l = std::sqrt(m[3] * m[3] + m[4] * m[4] + m[5] * m[5]);
            for (int i = 3; i < 6; ++i)
                m[i] /= l;
            m[0] = m[4] * m[8] - m[5] * m[7], m[1] = m[5] * m[6] - m[3] * m[8], m[2] = m[3] * m[7] - m[4] * m[6];
            return filtered;
        }
        Nine now = jet;
        const int axes[3] = {2, 0, 1};
        for (int k = 0; k < 3; ++k) {
            if (lastAt >= 0.0)
                joint[k] = (joint[k] - About(parent[k], now, axes[k])) * std::exp(-dt / lag);
            parent[k] = now;
            now = Spin(now, axes[k], joint[k]);
        }
        return now;
    }
    // A build of the game's camera at t, then the rule's step, its counts sent.
    const jetsteer::Out& Build(double t, const Nine& jet, double headYaw, double headPitch) {
        const Nine base = BaseOf(jet, lastAt < 0.0 ? 0.0 : t - lastAt);
        lastAt = t;
        for (int a = 0; a < 2; ++a) {
            double now = 0.0;
            for (const One& s : sends[a])
                now += s.degrees * std::clamp((t - delay - s.at) / spread, 0.0, 1.0);
            gimbal[a] += now - shown[a] + kick[a];
            shown[a] = now;
            kick[a] = 0.0;
        }
        gimbal[0] = std::clamp(gimbal[0], -160.0, 160.0);
        gimbal[1] = std::clamp(gimbal[1], Low(gimbal[0]), 75.0);
        double g[3], w[3];
        jetsteer::Direction(gimbal[0], gimbal[1], g);
        jetsteer::OutOf(base, g, w);
        if (!frozen)
            view[0] = w[0], view[1] = w[1], view[2] = w[2];
        double inJet[3], head[3], yaw = 0.0, pitch = 0.0;
        jetsteer::Into(jet, view, inJet);
        jetsteer::Angles(inJet, yaw, pitch);
        jetsteer::Direction(headYaw, headPitch, head);
        off = jetsteer::Between(inJet, head);
        {
            double world[3], inBase[3], y = 0.0, p = 0.0;
            jetsteer::OutOf(jet, head, world);
            jetsteer::Into(base, world, inBase);
            jetsteer::Angles(inBase, y, p);
            reachable = std::fabs(y) < 158.0 && p < 74.0 && p > Low(y) + 1.0;
        }
        in = LookIn{};
        in.fresh = in.frameRead = true;
        for (int i = 0; i < 3; ++i)
            in.jet.right[i] = static_cast<float>(jet.m[i]), in.jet.up[i] = static_cast<float>(jet.m[3 + i]),
            in.jet.back[i] = static_cast<float>(jet.m[6 + i]);
        in.builtAt = in.now = t;
        in.cameraKind = cameraKind;
        in.seated = seated;
        in.rows = cameraKind != 1 || !seated ? Rows::kNone : Rows::kFresh;
        if (writeOnChange && in.rows == Rows::kFresh) {
            // (a still deck: the rows not built again while nothing changed; the reading held is the last one's)
            bool same = std::fabs(yaw - written[0]) < 1e-9 && std::fabs(pitch - written[1]) < 1e-9;
            for (int i = 0; i < 9; ++i)
                same = same && jet.m[i] == writtenJet.m[i];
            if (same)
                in.rows = Rows::kHeld;
            written[0] = yaw, written[1] = pitch, writtenJet = jet;
        }
        in.cameraYaw = static_cast<float>(yaw), in.cameraPitch = static_cast<float>(pitch);
        in.scripted = scripted;
        in.allowed = front && !scripted;
        in.steer = true;
        out = jetsteer::Step(look, in, static_cast<float>(headYaw), static_cast<float>(headPitch));
        for (int a = 0; a < 2; ++a) {
            sent += std::abs(out.counts[a]);
            if (out.counts[a] && !deaf && !(loss > 0.0 && std::uniform_real_distribution<double>(0.0, 1.0)(chance) < loss))
                sends[a].push_back({t, out.counts[a] * (a ? pitchPer : yawPer)});
        }
        return out;
    }
    // A frame with the game's views stopped (a pause menu): the last build given again, not fresh; what it sends goes to the menu.
    const jetsteer::Out& Stopped(double t, double headYaw, double headPitch) {
        in.fresh = false;
        in.now = t;
        out = jetsteer::Step(look, in, static_cast<float>(headYaw), static_cast<float>(headPitch));
        sent += std::abs(out.counts[0]) + std::abs(out.counts[1]);
        return out;
    }
    bool Sure() const { return look.gain[0].sure && look.gain[1].sure; }
    int Taught() const { return look.gain[0].taught + look.gain[1].taught; }
};
// The builds' times: rate a second, a fifth more or less each; a stutter at each of the times given (seconds of no build).
struct Beat {
    double rate = 72.0;
    std::vector<std::pair<double, double>> stutters;
    double t = 0.0;
    std::mt19937 chance{7};
    double Next() {
        double dt = std::uniform_real_distribution<double>(0.8, 1.2)(chance) / rate;
        for (const auto& s : stutters)
            if (t < s.first && t + dt >= s.first)
                dt += s.second;
        return t += dt;
    }
};
double Part(std::vector<double> v, double part) {
    if (v.empty())
        return -1.0;
    std::sort(v.begin(), v.end());
    return v[std::min(v.size() - 1, static_cast<size_t>(part * static_cast<double>(v.size())))];
}
// What a check says, piece by piece.
struct Text {
    char said[3000] = "";
    size_t used = 0;
    void Add(const char* format, ...) {
        va_list args;
        va_start(args, format);
        const int n = std::vsnprintf(said + used, sizeof(said) - used, format, args);
        va_end(args);
        used = std::min(sizeof(said) - 1, used + static_cast<size_t>(std::max(n, 0)));
    }
    const char* Gap() const { return used ? "; " : ""; }
};
Nine JetAt(const Flight& path, double t) { return jetsteer::RowsOf(path.Jet(t)); }
Flight Turning(double rate, double from) {  // banked 60 and turning about the world's up
    Flight path;
    path.startRoll = 60.0f;
    path.TurnKind(0);
    path.rate = rate, path.turnFrom = from;
    return path;
}
// A head about its work in a fight: looks held for a second or so, moves of 20 to 90 degrees between them in a third of a second, small sways.
void HeadAt(double t, double& yaw, double& pitch) {
    const double looks[8][2] = {{0, 0}, {25, 10}, {-35, 5}, {-60, 30}, {10, -15}, {70, 20}, {30, 45}, {-20, -10}};
    const double step = 1.6, u = std::fmax(0.0, t - 1.0) / step;
    const int i = static_cast<int>(u) + (t >= 1.0 ? 1 : 0);
    const double part = t >= 1.0 ? std::clamp((u - std::floor(u)) * step / 0.35, 0.0, 1.0) : 1.0, ease = part * part * (3.0 - 2.0 * part);
    const double* from = looks[(i > 0 ? i - 1 : 0) % 8];
    const double* to = looks[i % 8];
    yaw = from[0] + (to[0] - from[0]) * ease + 0.8 * std::sin(2.1 * t);
    pitch = from[1] + (to[1] - from[1]) * ease + 0.5 * std::sin(2.9 * t);
}
// A flight of the simulated game: HeadAt's head, the jet turning at rate three ways, a third of the time each (about the world's up, rolling about its
// nose, pulling about its right). The aim off the head at the builds with the head slow (under 20 degrees a second over the last quarter), from `from` on.
std::vector<double> Fly(Game& g, double rate, double seconds, Beat beat, double from) {
    std::vector<double> slow;
    std::vector<std::array<double, 3>> heads;
    Nine last = JetAt(Turning(0.0, 1e9), 0.0), now = last;
    int way = 0;
    double startedAt = 0.0;
    for (double t = 0.0; t < seconds; t = beat.Next()) {
        const int w = std::min(2, static_cast<int>(3.0 * t / seconds));
        if (w != way)
            way = w, startedAt = t, last = now;
        const double u = t - startedAt, ramp = 0.6, degrees = u < ramp ? rate * u * u / (2.0 * ramp) : rate * (u - ramp / 2.0), up[3] = {0.0, 1.0, 0.0};
        double axis[3] = {way == 2 ? 1.0 : 0.0, 0.0, way == 1 ? 1.0 : 0.0};
        if (way == 0)
            jetsteer::Into(last, up, axis);
        for (double& x : axis)
            x *= degrees * 3.14159265358979323846 / 180.0;
        now = jetsteer::Turned(last, axis);
        double yaw = 0.0, pitch = 0.0;
        HeadAt(t, yaw, pitch);
        g.Build(t, now, yaw, pitch);
        heads.push_back({t, yaw, pitch});
        if (!g.reachable || t < from)
            continue;
        size_t back = heads.size() - 1;
        while (back > 0 && t - heads[back][0] < 0.25)
            --back;
        const double over = t - heads[back][0];
        if (over > 0.0 && over < 1.0 && std::hypot(yaw - heads[back][1], pitch - heads[back][2]) / over < 20.0)
            slow.push_back(g.off);
    }
    return slow;
}

// The circle calm (src/jetcalm.h, weapon.txt "jetcalm") on the same simulated back seat: the head through HeadStep and Led for the counts, the circle where
// Shown puts it; without it the head as it is and the circle where the game's camera looks.
struct Seen {
    double most = 0.0;     // the circle's way from its middle over the time looked at, in the jet, at worst (degrees)
    double step = 0.0;     // its change from picture to picture at worst
    double behind = 0.0;   // off the head: the middle case ...
    double worst = 0.0;    // ... and the worst
    double untrue = 0.0;   // the circle off the game's own aim at worst
    int sent = 0;
};
template <class HeadFn>
Seen Circle(bool calm, double jetRate, double seconds, double from, double to, const HeadFn& headAt, double band = jetcalm::kBand) {
    Game g;
    // (The mouse's way borne out before: a minute of looking about.)
    double t = 0.0;
    Beat beat;
    const Nine still = JetAt(Turning(0.0, 1e9), 0.0);
    double yaw0 = 0.0, pitch0 = 0.0;
    headAt(0.0, yaw0, pitch0);
    jetcalm::Head head;
    std::vector<std::array<double, 2>> at;
    std::vector<double> off;
    Seen s;
    const double warm = 40.0;
    double lastYaw = 0.0, lastPitch = 0.0;
    bool have = false;
    int sentBefore = 0;
    for (; t < warm + seconds; t = beat.Next()) {
        double yaw = yaw0, pitch = pitch0;
        Nine jet = still;
        if (t < warm - 5.0) {
            HeadAt(t, yaw, pitch);
        } else if (t >= warm) {
            headAt(t - warm, yaw, pitch);
        }
        if (t > warm - 5.0 && jetRate > 0.0) {
            double up[3] = {0.0, 1.0, 0.0}, axis[3];
            jetsteer::Into(still, up, axis);
            for (double& x : axis)
                x *= jetRate * (t - warm + 5.0) * 3.14159265358979323846 / 180.0;
            jet = jetsteer::Turned(still, axis);
        }
        double wantYaw = yaw, wantPitch = pitch;
        if (calm) {
            jetcalm::HeadStep(head, yaw, pitch, t);
            jetcalm::Led(head, wantYaw, wantPitch);
        }
        g.Build(t, jet, wantYaw, wantPitch);
        const double u = t - warm;
        if (u < from)
            sentBefore = g.sent;
        if (u < from || u > to)
            continue;
        double inJet[3], own[3];
        jetsteer::Into(jet, g.view, inJet);
        jetsteer::Direction(yaw, pitch, own);
        double circle[3] = {inJet[0], inJet[1], inJet[2]};
        if (calm) {
            double c[3];
            jetsteer::Direction(head.calm[0], head.calm[1], c);
            const float aim[3] = {float(inJet[0]), float(inJet[1]), float(inJet[2])}, look[3] = {float(c[0]), float(c[1]), float(c[2])};
            float out[3];
            jetcalm::Shown(aim, look, out, band);
            for (int i = 0; i < 3; ++i)
                circle[i] = out[i];
        }
        double y = 0.0, p = 0.0;
        jetsteer::Angles(circle, y, p);
        s.untrue = std::max(s.untrue, jetsteer::Between(circle, inJet));
        off.push_back(jetsteer::Between(circle, own));
        if (have)
            s.step = std::max(s.step, std::hypot(jetsteer::Wrap(y - lastYaw) * std::cos(p * 0.01745), p - lastPitch));
        lastYaw = y, lastPitch = p, have = true;
        at.push_back({y, p});
        s.sent = g.sent - sentBefore;
    }
    double low[2] = {1e9, 1e9}, high[2] = {-1e9, -1e9};
    for (const auto& a : at)
        for (int i = 0; i < 2; ++i)
            low[i] = std::min(low[i], a[i]), high[i] = std::max(high[i], a[i]);
    s.most = 0.5 * std::hypot(high[0] - low[0], high[1] - low[1]);
    s.behind = Part(off, 0.5), s.worst = Part(off, 1.0);
    return s;
}
void Calm() {
    int on = 1, off = 1, bare = 0, other = 5;
    Report("c1", "weapon.txt \"jetcalm\": 0 as before, 1 or alone on; other words left alone",
           jetcalm::Word("jetcalm 1\n", on) && on == 1 && jetcalm::Word("jetcalm 0 // as before\n", off) && off == 0 && jetcalm::Word("jetcalm\n", bare) && bare == 1 &&
               !jetcalm::Word("jetsteer 2\n", other) && !jetcalm::Word("jetcalms 0\n", other) && other == 5,
           "%d %d %d %d", on, off, bare, other);
    const auto say = [](const char* id, const char* what, bool pass, const Seen& a, const Seen& b) {
        Report(id, what, pass,
               "the circle moves %.3f degrees either way (before %.3f), %.3f from picture to picture (%.3f); off the head %.2f in the middle, %.2f at worst (%.2f, %.2f); off the "
               "game's own aim %.2f at worst; counts %d (%d)",
               a.most, b.most, a.step, b.step, a.behind, a.worst, b.behind, b.worst, a.untrue, a.sent, b.sent);
    };
    // A still head with 0.2 degrees of tremble at 3.5 to 9 a second, the jet straight and in a turn of 25 degrees a second.
    const auto tremble = [](double t, double& yaw, double& pitch) {
        yaw = 17.0 + 0.12 * std::sin(6.2832 * 3.5 * t) + 0.08 * std::sin(6.2832 * 8.7 * t + 1.0);
        pitch = -11.0 + 0.12 * std::cos(6.2832 * 4.1 * t) + 0.08 * std::sin(6.2832 * 7.3 * t);
    };
    for (double rate : {0.0, 25.0}) {
        const Seen a = Circle(true, rate, 12.0, 4.0, 12.0, tremble), b = Circle(false, rate, 12.0, 4.0, 12.0, tremble);
        say(rate > 0.0 ? "c3" : "c2", rate > 0.0 ? "... with the jet turning 25 degrees a second" : "a still head, 0.2 degrees of tremble: the circle under 0.05", a.most < 0.05 && a.untrue < jetcalm::kBand + 0.01, a, b);
        const Seen g = Circle(true, rate, 12.0, 4.0, 12.0, tremble, jetcalm::kBandGun);
        say(rate > 0.0 ? "c3g" : "c2g", "... with the cannon chosen: as still, and where the rounds go within half a count", g.most < 0.05 && g.untrue < jetcalm::kBandGun + 0.01, g, b);
    }
    {
        const auto slow = [](double t, double& yaw, double& pitch) { yaw = -20.0 + 5.0 * t, pitch = 3.0 + 0.5 * t; };
        const Seen a = Circle(true, 0.0, 8.0, 2.0, 8.0, slow), b = Circle(false, 0.0, 8.0, 2.0, 8.0, slow);
        say("c4", "a slow turn of 5 degrees a second: even (0.07 a picture)", a.step < 0.11 && a.worst < 1.0, a, b);
    }
    for (double rate : {30.0, 100.0}) {
        const auto turn = [rate](double t, double& yaw, double& pitch) {  // up to its speed in 0.15 s, held, stopped the same way
            const double r = 0.15, hold = 100.0 / rate;
            const auto way = [r](double u) { return u <= 0.0 ? 0.0 : u < r ? u * u / (2 * r) : u - r / 2; };
            yaw = -50.0 + rate * (way(t - 1.0) - way(t - 1.0 - hold)), pitch = 5.0;
        };
        const double end = 1.0 + 100.0 / rate;
        const Seen a = Circle(true, 0.0, 6.0, 1.3, end, turn), b = Circle(false, 0.0, 6.0, 1.3, end, turn);
        say(rate > 50.0 ? "c6" : "c5", rate > 50.0 ? "a turn of 100 degrees a second: under a degree behind" : "a turn of 30 degrees a second: under a degree behind", a.behind < 1.0 && a.worst < 1.6, a, b);
        const Seen g = Circle(true, 0.0, 6.0, 1.3, end, turn, jetcalm::kBandGun);
        say(rate > 50.0 ? "c6g" : "c5g", "... with the cannon chosen: within half a count of the rounds, still under a degree behind", g.untrue < jetcalm::kBandGun + 0.01 && g.behind < 1.0, g, b);
        const Seen c = Circle(true, 0.0, 6.0, end, end + 0.5, turn), d = Circle(false, 0.0, 6.0, end, end + 0.5, turn);
        say(rate > 50.0 ? "c6b" : "c5b", "... its stop and the half second after", c.worst < std::max(1.5, d.worst), c, d);
    }
    {
        double band = jetcalm::kBandGun;
        int pictures = 0;
        while (band < jetcalm::kBand && pictures < 200)
            jetcalm::BandStep(band, jetcalm::BandFor(2), 1.0 / 72), ++pictures;
        const bool there = band == jetcalm::kBand;
        jetcalm::BandStep(band, jetcalm::BandFor(1), 1e9);
        Report("c8", "the circle's way off the game's aim: the missiles' 0.8 degrees, gone to in under half a second; the cannon's, a bomb's and an unknown weapon's half a count",
               there && pictures > 20 && pictures < 36 && band < jetcalm::kBand && jetcalm::BandFor(0) == jetcalm::kBandGun && jetcalm::BandFor(1) == jetcalm::kBandGun && jetcalm::BandFor(3) == jetcalm::kBandGun,
               "%d pictures", pictures);
    }
    {
        // The turn the glass is drawn by: from the game's aim to the circle's place, before the one that stands it up.
        const float from[3] = {0.1f, 0.2f, -std::sqrt(0.95f)}, far_[3] = {0.0f, 0.0f, 1.0f};
        float to[3];
        const float look[3] = {0.12f, 0.19f, -std::sqrt(1.0f - 0.12f * 0.12f - 0.19f * 0.19f)};
        jetcalm::Shown(from, look, to, jetcalm::kBandGun);
        float turn[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, same[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        jetcalm::Swing(from, to, turn);
        jetcalm::Swing(from, far_, same);
        double worst = 0.0;
        for (int i = 0; i < 3; ++i)
            worst = std::max(worst, std::fabs(double(turn[3 * i]) * from[0] + double(turn[3 * i + 1]) * from[1] + double(turn[3 * i + 2]) * from[2] - to[i]));
        const double a[3] = {from[0], from[1], from[2]}, b[3] = {to[0], to[1], to[2]};
        Report("c7", "the glass swung from the game's aim to the circle's place, half a count from it at most; never by another build's", worst < 1e-6 && std::fabs(jetsteer::Between(a, b) - jetcalm::kBandGun) < 0.01 && same[0] == 1.0f && same[4] == 1.0f,
               "%.1e, %.3f degrees", worst, jetsteer::Between(a, b));
    }
}

void Observer() {
    // o1: the word.
    {
        int a = 7, b = 7, c = 7, d = 7, e = 7;
        const bool took = jetsteer::Word("jetsteer 1\n", a) && jetsteer::Word("jetsteer 2 // back\n", b) && jetsteer::Word("jetsteer\n", c) &&
                          jetsteer::Word("jetsteer 9\n", d);
        const bool other = !jetsteer::Word("jetseat 1\n", e) && !jetsteer::Word("jetsteers 1\n", e);
        Report("o1", "weapon.txt \"jetsteer\": 1 the second build's rule, 2, no number or another the new one's; other words left alone",
               took && other && a == 1 && b == 2 && c == 2 && d == 2 && e == 7, "%d %d %d %d, others %d", a, b, c, d, e);
    }
    // o2: turns: at 20 to 120 degrees a second three ways, the head about its work; the game as measured.
    {
        Text say;
        bool ok = true;
        for (double rate : {0.0, 20.0, 45.0, 90.0, 120.0}) {
            Game g;
            const std::vector<double> slow = Fly(g, rate, 24.0, Beat{}, 3.0);
            const bool good = Part(slow, 0.5) < 1.0 && Part(slow, 0.9) < 2.5 && g.Sure();
            ok = ok && good;
            say.Add("%s%s%.0f a second: %.2f, %.2f", say.Gap(), good ? "" : "WRONG ", rate, Part(slow, 0.5), Part(slow, 0.9));
        }
        Report("o2", "the jet turning three ways, the head about its work: the aim off the head with the head slow, in the middle under 1 degree, nine "
                     "tenths under 2.5",
               ok, "%s", say.said);
    }
    // o3: the game not as measured: the base slower, quicker, one exponential, the counts' delay, one in twenty counts lost; 40 to 90 builds a second,
    // stutters. (The average of ten builds the second build took the camera for isn't among them: the flight ruled it out.)
    {
        struct Case {
            const char* what;
            void (*set)(Game&, Beat&);
        } const cases[] = {
            {"the base 0.28 s", [](Game& g, Beat&) { g.lag = 0.28; }},
            {"the base 0.48 s", [](Game& g, Beat&) { g.lag = 0.48; }},
            {"one exponential 0.33 s", [](Game& g, Beat&) { g.whole = true, g.lag = 0.33; }},
            {"counts at once", [](Game& g, Beat&) { g.delay = 0.0, g.spread = 0.02; }},
            {"counts 45 to 105 ms", [](Game& g, Beat&) { g.delay = 0.045, g.spread = 0.060; }},
            {"a twentieth lost", [](Game& g, Beat&) { g.loss = 0.05; }},
            {"40 builds a second", [](Game&, Beat& b) { b.rate = 40.0; }},
            {"60 builds a second", [](Game&, Beat& b) { b.rate = 60.0; }},
            {"90 builds a second", [](Game&, Beat& b) { b.rate = 90.0; }},
            {"stutters of 0.1, 0.2 and 0.7 s", [](Game&, Beat& b) { b.stutters = {{4.0, 0.1}, {7.3, 0.2}, {11.0, 0.7}, {17.1, 0.2}}; }},
            {"40 builds a second, the mouse a third as quick", [](Game& g, Beat& b) { b.rate = 40.0, g.yawPer *= 0.33, g.pitchPer *= 0.33; }},
        };
        Text say;
        bool ok = true;
        for (const Case& c : cases) {
            Game g;
            Beat b;
            c.set(g, b);
            const std::vector<double> slow = Fly(g, 45.0, 24.0, b, 3.0);
            const bool good = Part(slow, 0.5) < 1.5 && Part(slow, 0.9) < 3.5 && g.look.gain[0].perCount * g.yawPer > 0.0 &&
                              g.look.gain[1].perCount * g.pitchPer > 0.0;
            ok = ok && good;
            say.Add("%s%s%s: %.2f, %.2f", say.Gap(), good ? "" : "WRONG ", c.what, Part(slow, 0.5), Part(slow, 0.9));
        }
        Report("o3", "the game other than measured, the jet turning at 45 a second: with the head slow under 1.5 degrees in the middle, nine tenths under 3.5",
               ok, "%s", say.said);
    }
    // o4: begun in the air with nothing learned (a checkpoint's load), the jet turning at 45 a second, the head still for a second, then moved 25 degrees:
    // the player's mouse setting from a quarter to four times this PC's, either way round.
    {
        Text say;
        bool ok = true;
        const Flight path = Turning(45.0, -5.0);
        for (double by : {0.25, 0.5, 1.0, 2.0, 4.0, -0.25, -0.5, -1.0, -2.0, -4.0}) {
            Game g;
            g.yawPer *= by, g.pitchPer *= by;
            Beat beat;
            double since = -1.0, worst = 0.0;
            const double fine = std::fmax(2.0, 0.6 * std::fabs(g.yawPer) + 1.2);  // (a count of 1.7 degrees can't stand nearer than half of it)
            for (double t = 0.0; t < 3.4; t = beat.Next()) {
                const double part = std::clamp((t - 1.0) / 0.3, 0.0, 1.0);
                g.Build(t, JetAt(path, t), 24.0 * part, -9.0 * part);
                if (t <= 1.0)
                    continue;
                if (g.off > fine)
                    since = -1.0;
                else if (since < 0.0)
                    since = t - 1.0;
                worst = std::fmax(worst, g.off);
            }
            const bool good = since >= 0.0 && since < 1.2;
            ok = ok && good;
            say.Add("%s%sx%.2f: on it in %.2f s (%.0f off at most on the way), learned %.3f %.3f", say.Gap(), good ? "" : "WRONG ", by, since, worst,
                    g.look.gain[0].perCount, g.look.gain[1].perCount);
        }
        Report("o4", "begun in a turn with nothing learned, the head then moved 25 degrees: the aim on it for good within 1.2 s of its first move, the mouse "
                     "setting a quarter to four times this PC's, either way round",
               ok, "%s", say.said);
    }
    // o5: ... and flown on.
    {
        Text say;
        bool ok = true;
        for (double by : {0.25, 4.0, -1.0, -4.0}) {
            Game g;
            g.yawPer *= by, g.pitchPer *= by;
            const std::vector<double> slow = Fly(g, 45.0, 24.0, Beat{}, 4.0);
            const double y = g.look.gain[0].perCount / g.yawPer, p = g.look.gain[1].perCount / g.pitchPer, had = g.look.gain[0].perCount;
            bool good = Part(slow, 0.5) < 1.2 && Part(slow, 0.9) < 2.5 && g.Sure() && std::fabs(y - 1.0) < 0.12 && std::fabs(p - 1.0) < 0.12;
            jetsteer::Reset(g.look);
            good = good && g.look.gain[0].start == had && !g.look.have && !g.look.gain[0].sure;
            ok = ok && good;
            say.Add("%s%sx%.2f: %.2f, %.2f, learned to %.2f and %.2f of the game's", say.Gap(), good ? "" : "WRONG ", by, Part(slow, 0.5), Part(slow, 0.9), y,
                    p);
        }
        Report("o5", "... and flown on: the head slow, under 1.2 degrees in the middle, nine tenths under 2.5; learned within an eighth; a new jet or a load "
                     "begins from what was learned",
               ok, "%s", say.said);
    }
    // o6: in a turn at 45 a second, the head moving 30 meanwhile: a scripted moment of 3 seconds (the game's own camera, its gimbal left elsewhere); a
    // scripted picture; a pause menu of a second (no build); a death's camera (away from the seat, still in the world). Nothing sent, nothing learned in
    // it; the aim on the head within half a second of the player's camera back.
    {
        Text say;
        bool ok = true;
        const char* ways[4] = {"a scripted moment", "a scripted picture", "the views stopped", "the camera away from the seat"};
        const Flight path = Turning(45.0, -5.0);
        for (int way = 0; way < 4; ++way) {
            Game g;
            Beat beat;
            const double from = 6.0, till = way == 2 ? 7.0 : 9.0;
            int sentIn = 0, taughtIn = 0;
            double atHalf = -1.0, after = 0.0, stopped = 0.0, before = 0.0, last = 0.0;
            for (double t = 0.0; t < till + 3.0; t = beat.Next()) {
                const bool within = t >= from && t < till;
                const double part = std::clamp((t - from - 0.1) / 0.3, 0.0, 1.0);
                double yaw = 0.0, pitch = 0.0;
                HeadAt(std::fmin(t, 5.0), yaw, pitch);
                yaw += 30.0 * part, pitch -= 12.0 * part;
                g.cameraKind = within && way == 0 ? 2 : 1;
                g.scripted = within && way == 1;
                g.seated = !(within && way == 3);
                g.frozen = within && way == 3;
                const int sent = g.sent, taught = g.Taught();
                if (within && way == 0 && last < from)
                    g.kick[0] = -25.0, g.kick[1] = 14.0;
                if (within && way == 2) {
                    g.Stopped(t, yaw, pitch);
                    stopped += t - last;
                } else {
                    g.Build(t, JetAt(path, t - stopped), yaw, pitch);
                }
                last = t;
                if (within)
                    sentIn += g.sent - sent, taughtIn += g.Taught() - taught;
                if (t > from - 0.5 && t < from)
                    before = std::fmax(before, g.off);
                if (t > till + 0.5) {
                    if (atHalf < 0.0)
                        atHalf = g.off;
                    after = std::fmax(after, g.off);
                }
            }
            const bool good = sentIn == 0 && taughtIn == 0 && atHalf >= 0.0 && after < 2.5 && before < 2.5;
            ok = ok && good;
            say.Add("%s%s%s: %d counts in it, %.2f off before, %.2f half a second after, %.2f at worst from then", say.Gap(), good ? "" : "WRONG ", ways[way],
                    sentIn, before, atHalf, after);
        }
        Report("o6", "a scripted moment, a scripted picture, the game's views stopped, the camera away from the seat, in a turn at 45 a second with the head "
                     "moving 30: nothing sent or learned in it, the aim within 2.5 degrees from half a second after",
               ok, "%s", say.said);
    }
    // o7: looking behind: the head at (170, -30) or (140, -30) for two seconds in a turn, then forward at (20, -10); the game's limits as measured, and with
    // the pitch held at -3 or above past a yaw of 118. The aim at the front right as soon as the head's there. And a glance behind with the pitch up 25,
    // kept all the way.
    {
        Text say;
        bool ok = true;
        const Flight path = Turning(45.0, 1.0);
        const double behind[3][2] = {{170.0, -30.0}, {140.0, -30.0}, {140.0, 25.0}};
        for (double hold : {-1e9, -3.0})
            for (int glance = 0; glance < 3; ++glance) {
                Game g;
                g.holdLow = hold;
                Beat beat;
                const double ahead[2] = {20.0, glance == 2 ? 25.0 : -10.0};
                double worst = 0.0, atBack = 0.0;
                for (double t = 0.0; t < 11.0; t = beat.Next()) {
                    const double out = std::clamp((t - 5.0) / 0.4, 0.0, 1.0) - std::clamp((t - 7.4) / 0.4, 0.0, 1.0);
                    const double first = std::clamp((t - 1.5) / 0.3, 0.0, 1.0);
                    g.Build(t, JetAt(path, t), ahead[0] * first + (behind[glance][0] - ahead[0]) * out, ahead[1] * first + (behind[glance][1] - ahead[1]) * out);
                    if (t > 6.4 && t < 7.4)
                        atBack = std::fmax(atBack, g.off);
                    if (t > 7.8 + 0.4)
                        worst = std::fmax(worst, g.off);
                }
                const bool good = worst < 2.0 && (glance != 2 || atBack < 2.0);
                ok = ok && good;
                say.Add("%s%s(%.0f, %.0f)%s: %.1f off there, %.2f at worst from 0.4 s after it is forward", say.Gap(), good ? "" : "WRONG ", behind[glance][0],
                        behind[glance][1], hold > -100.0 ? " held at -3" : "", atBack, worst);
            }
        Report("o7", "a look behind for two seconds in a turn, then forward: the aim within 2 degrees from 0.4 s after the head is forward, the game's limits "
                     "as measured or the pitch held at -3 behind",
               ok, "%s", say.said);
    }
    // o8: the game deaf to the mouse (the canopy open): 10 s on a still deck, its rows left or built each time, the head looking about: nothing learned;
    // then followed. And deaf for a second in flight: the degrees a count kept, a 25 degree move followed within a second.
    {
        Text say;
        bool ok = true;
        const Flight still;
        for (bool left : {false, true}) {
            Game g;
            g.writeOnChange = left;
            Beat beat;
            double since = -1.0;
            int deafSent = 0, taught = 0;
            for (double t = 0.0; t < 16.0; t = beat.Next()) {
                g.deaf = t < 10.0;
                g.Build(t, JetAt(still, 0.0), t < 10.0 ? 40.0 * std::sin(0.9 * t) : 35.0, t < 10.0 ? 15.0 * std::sin(1.3 * t) : -8.0);
                if (t < 10.0)
                    deafSent = g.sent, taught = g.Taught();
                else if (g.off > 2.0)
                    since = -1.0;
                else if (since < 0.0)
                    since = t - 10.0;
            }
            const bool good = since >= 0.0 && since < 2.0 && taught == 0;
            ok = ok && good;
            say.Add("%s%sthe deck, its rows %s: %d counts in 10 s deaf, %d turns taught, then on the head in %.2f s", say.Gap(), good ? "" : "WRONG ",
                    left ? "left" : "built", deafSent, taught, since);
        }
        Game g;
        const Flight path = Turning(45.0, 4.0);
        Beat beat;
        double since = -1.0, kept = 0.0;
        for (double t = 0.0; t < 10.0; t = beat.Next()) {
            g.deaf = t >= 5.0 && t < 6.0;
            double yaw = 0.0, pitch = 0.0;
            HeadAt(std::fmin(t, 4.9), yaw, pitch);
            g.Build(t, JetAt(path, t), yaw + (t < 5.0 ? 0.0 : t < 7.0 ? 15.0 : 40.0), pitch);
            if (t < 7.0)
                kept = g.look.gain[0].perCount;
            else if (g.off > 2.0)
                since = -1.0;
            else if (since < 0.0)
                since = t - 7.0;
        }
        const bool good = since >= 0.0 && since < 1.0 && std::fabs(kept / g.yawPer - 1.0) < 0.15;
        ok = ok && good;
        say.Add("; %sin flight deaf a second: %.3f degrees a count kept, the next move followed in %.2f s", good ? "" : "WRONG ", kept, since);
        Report("o8", "the game deaf to the mouse: nothing learned from it on the deck or in flight, followed again once it hears", ok, "%s", say.said);
    }
    // o9: a still deck, the game's rows left while nothing changes: each of four looks followed within a second, then nothing more sent; a head's tremor
    // of a third of a degree sends little.
    {
        Game g;
        g.writeOnChange = true;
        const Flight still;
        Beat beat;
        bool ok = true;
        const double looks[4][2] = {{30, -10}, {-50, 20}, {-55, 22}, {100, 5}};
        double since[4] = {-1, -1, -1, -1};
        int after = 0, tremor = 0;
        double t = 0.0;
        for (; t < 12.0; t = beat.Next()) {
            const int i = static_cast<int>(t / 3.0), sent = g.sent;
            g.Build(t, JetAt(still, 0.0), looks[i][0], looks[i][1]);
            const double u = t - 3.0 * i;
            if (g.off > 1.0)
                since[i] = -1.0;
            else if (since[i] < 0.0)
                since[i] = u;
            if (u > 1.5)
                after += g.sent - sent;
        }
        for (; t < 17.0; t = beat.Next()) {
            const int sent = g.sent;
            g.Build(t, JetAt(still, 0.0), 100.0 + 0.3 * std::sin(40.0 * t), 5.0 + 0.3 * std::sin(33.0 * t));
            tremor += g.sent - sent;
        }
        for (double s : since)
            ok = ok && s >= 0.0 && s < 1.0;
        Report("o9", "a still deck, the game's rows left: four looks each followed within a degree in a second, then nothing sent; a tremor of the head's, "
                     "little",
               ok && after <= 4 && tremor < 600, "in %.2f, %.2f, %.2f, %.2f s, %d counts sent with the head still, %d in 5 s of a tremor of 0.3 degrees",
               since[0], since[1], since[2], since[3], after, tremor);
    }
    // o10: the jet's frame jumping 90 degrees for a tick (0.08 s) and back, as after the flares, the game's camera thrown about with it.
    {
        Game g;
        Flight path = Turning(20.0, 0.0);
        Beat beat;
        int jumps = 0;
        double before = 0.0, moved = 0.0, was = 0.0, after = 0.0;
        for (double t = 0.0; t < 14.0; t = beat.Next()) {
            Nine jet = JetAt(path, t);
            double yaw = 0.0, pitch = 0.0;
            HeadAt(std::fmin(t, 5.0), yaw, pitch);
            if (t >= 8.0 && t < 8.08) {
                const double turn[3] = {0.0, 1.55, 0.0};
                jet = jetsteer::Turned(jet, turn);
            }
            g.Build(t, jet, yaw, pitch);
            jumps += g.out.jump;
            if (t < 8.0)
                before = g.off, was = g.gimbal[0];
            else if (t < 8.3)
                moved = std::fmax(moved, std::fabs(g.gimbal[0] - was));
            else
                after = std::fmax(after, g.off);
        }
        const double y = g.look.gain[0].perCount / g.yawPer, p = g.look.gain[1].perCount / g.pitchPer;
        Report("o10", "the jet's frame jumping 90 degrees for a tick and back: held off (never followed), the degrees a count kept, the aim on the head "
                      "again within 0.3 s",
               jumps > 0 && moved < 25.0 && std::fabs(y - 1.0) < 0.15 && std::fabs(p - 1.0) < 0.15 && after < 2.5,
               "%d builds held off, the counts moved the gimbal %.1f within 0.3 s (the camera's base thrown 17 by the jump), %.2f off before, %.2f at worst from "
               "0.3 s after, learned to %.2f and %.2f of the game's",
               jumps, moved, before, after, y, p);
    }
    // o11: the second's sum.
    {
        jetsteer::Second s;
        float middle = -1.0f, worst = -1.0f;
        const bool none = !jetsteer::SecondRead(s, middle, worst) && jetsteer::SecondWhy(s) == jetsteer::Why::kThere;
        for (int i = 0; i < 300; ++i) {
            jetsteer::Out o;
            o.aim = true;
            o.off = (i * 37) % 101;
            o.why = i % 3 ? jetsteer::Why::kScripted : jetsteer::Why::kThere;
            jetsteer::SecondAdd(s, o);
        }
        const bool read = jetsteer::SecondRead(s, middle, worst), why = jetsteer::SecondWhy(s) == jetsteer::Why::kScripted;
        Report("o11", "the second's sum: the middle, the worst, why nothing went", none && read && why && middle > 45.0f && middle < 55.0f && worst == 100.0f,
               "%.0f, %.0f, %s", middle, worst, jetsteer::WhyName(jetsteer::SecondWhy(s)));
    }
    // o12: the head looking about to the sides only, the jet weaving its nose up and down, the game's base quicker by far than the model's: the counts of
    // the pitch then only take up what the model misses, and nothing is learned from them (the flight of 21:46: the pitch's -0.415 led to -0.27).
    {
        Game g;
        g.lag = 0.20;
        Beat beat;
        const Nine level = JetAt(Turning(0.0, 1e9), 0.0);
        double least = 1e9, most = 0.0;
        for (double t = 0.0; t < 20.0; t = beat.Next()) {
            const double w = 2.0 * 3.14159265358979323846 / 3.0, turn[3] = {90.0 / w * (1.0 - std::cos(w * t)) * 3.14159265358979323846 / 180.0, 0.0, 0.0};
            g.Build(t, jetsteer::Turned(level, turn), 60.0 * std::sin(1.3 * t), 0.0);
            const double k = g.look.gain[1].perCount / g.pitchPer;
            least = std::fmin(least, k), most = std::fmax(most, k);
        }
        Report("o12", "the head to the sides only, the jet's nose weaving at up to 90 degrees a second in a base the model misses: the pitch's degrees a count "
                      "kept within a tenth",
               least > 0.9 && most < 1.1 && g.sent > 500, "%.2f to %.2f of the game's, %d counts sent", least, most, g.sent);
    }
}

// The flight itself: tools\testdata\jet_flight.bin, 85 seconds from 20:30:00 of 2026-12-21 (hard turns and rolls, looks behind, the camera shaken by up to
// 25 degrees for half a second at 50.7 s, a scripted moment of three seconds at 66 s): at each of the game's builds the time since the one before (10
// microseconds), the jet's yaw, pitch and roll, the head's yaw and pitch, how far the game's gimbal stood in its base from what the counts sent had made of
// it (yaw and pitch: all the camera did by itself, its shake, the scripted moment's, what the base's model misses), in hundredths of a degree, and 1 for the
// player's own camera.
struct FlightRow {
    double t = 0.0, jet[3] = {}, head[2] = {}, own[2] = {};
    bool player = false;
};
std::vector<FlightRow> ReadFlight() {
    std::vector<FlightRow> rows;
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string own = self;
    own = own.substr(0, own.find_last_of("\\/") + 1);
    const std::string tries[3] = {"tools\\testdata\\jet_flight.bin", "..\\tools\\testdata\\jet_flight.bin", own + "..\\tools\\testdata\\jet_flight.bin"};
    for (const std::string& path : tries) {
        FILE* f = nullptr;
        if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
            continue;
        char head[16] = {};
        if (std::fread(head, 1, 16, f) == 16 && !std::memcmp(head, "JETFLT01", 8)) {
            unsigned char b[17];
            double t = 0.0;
            while (std::fread(b, 1, 17, f) == 17) {
                const auto At = [&](int i) { return static_cast<double>(static_cast<int16_t>(b[2 * i] | (b[2 * i + 1] << 8))) / 100.0; };
                FlightRow r;
                t += static_cast<double>(b[0] | (b[1] << 8)) * 1e-5;
                r.t = t;
                for (int i = 0; i < 3; ++i)
                    r.jet[i] = At(1 + i);
                for (int i = 0; i < 2; ++i)
                    r.head[i] = At(4 + i), r.own[i] = At(6 + i);
                r.player = b[16] != 0;
                rows.push_back(r);
            }
        }
        std::fclose(f);
        if (!rows.empty())
            break;
    }
    return rows;
}

void Replay() {
    const std::vector<FlightRow> rows = ReadFlight();
    if (rows.empty()) {
        Report("r1", "the flight of 2026-12-21 flown again", false, "tools\\testdata\\jet_flight.bin not found");
        return;
    }
    struct Case {
        const char* id;
        const char* what;
        double by, lag;
        bool whole;
    } const cases[] = {{"r1", "the flight of 2026-12-21 flown again, this PC's mouse", 1.0, 0.37, false},
                       {"r2", "... the mouse a quarter as quick", 0.25, 0.37, false},
                       {"r3", "... four times as quick", 4.0, 0.37, false},
                       {"r4", "... inverted", -1.0, 0.37, false},
                       {"r5", "... the base one exponential of 0.33 s", 1.0, 0.33, true}};
    for (const Case& c : cases) {
        Game g;
        g.yawPer *= c.by, g.pitchPer *= c.by, g.lag = c.lag, g.whole = c.whole;
        g.gimbal[0] = rows[0].head[0], g.gimbal[1] = rows[0].head[1];
        std::vector<double> slow, all, back, ahead;
        double backAt = -1.0, forwardAt = -1.0, onIt = -1.0, sureAt = -1.0, lastPlayer = -1.0;
        bool behind = false;
        int looks = 0, moments = 0, sentScripted = 0;
        for (size_t i = 0; i < rows.size(); ++i) {
            const FlightRow& r = rows[i];
            if (i) {
                g.kick[0] = std::remainder(r.own[0] - rows[i - 1].own[0], 360.0);
                g.kick[1] = r.own[1] - rows[i - 1].own[1];
            }
            g.cameraKind = r.player ? 1 : 2;
            const int sent = g.sent;
            g.Build(r.t, NineOf(r.jet[0], r.jet[1], r.jet[2]), r.head[0], r.head[1]);
            if (sureAt < 0.0 && g.Sure())
                sureAt = r.t;
            if (!r.player) {
                sentScripted += g.sent - sent;
                continue;
            }
            // The player's camera back after a scripted moment.
            if (lastPlayer >= 0.0 && r.t - lastPlayer > 0.5)
                backAt = r.t, onIt = -1.0, ++moments;
            lastPlayer = r.t;
            // A look behind over: the head within 90 degrees of the nose again.
            if (std::fabs(r.head[0]) > 120.0)
                behind = true, forwardAt = -1.0;
            else if (behind && std::fabs(r.head[0]) < 90.0)
                behind = false, forwardAt = r.t, ++looks;
            size_t k = i;
            while (k > 0 && r.t - rows[k].t < 0.25)
                --k;
            const double over = r.t - rows[k].t;
            const bool still = over > 0.0 && over < 0.6 && std::hypot(r.head[0] - rows[k].head[0], r.head[1] - rows[k].head[1]) / over < 20.0;
            if (backAt >= 0.0 && onIt < 0.0 && g.off < 2.5)
                onIt = r.t - backAt;
            if (backAt >= 0.0 && r.t - backAt >= 0.5 && r.t - backAt < 4.0 && still && g.reachable)
                back.push_back(g.off);
            if (forwardAt >= 0.0 && r.t - forwardAt < 3.0 && still && g.reachable)
                ahead.push_back(g.off);
            if (!g.reachable || r.t < 0.5)
                continue;
            all.push_back(g.off);
            if (still)
                slow.push_back(g.off);
        }
        const double y = g.look.gain[0].perCount / g.yawPer, p = g.look.gain[1].perCount / g.pitchPer;
        const bool ok = Part(slow, 0.5) < 1.0 && Part(slow, 0.9) < 2.5 && moments == 1 && onIt >= 0.0 && onIt < 0.5 && Part(back, 0.5) < 1.5 &&
                        sentScripted == 0 && looks >= 1 && Part(ahead, 0.5) < 1.5 && Part(ahead, 0.9) < 2.5 && std::fabs(y - 1.0) < 0.2 &&
                        std::fabs(p - 1.0) < 0.2;
        Report(c.id, c.what, ok,
               "%zu builds, %.0f s; the aim off the head with the head slow %.2f in the middle, nine tenths under %.2f, 99 of 100 under %.1f (%zu builds); at "
               "every build %.2f and %.2f; %d scripted moment (%d counts in it): the aim on the head %.2f s after, %.2f off in the middle of the 3.5 s from half a second on; %d "
               "looks behind over: %.2f in the middle at the front after, nine tenths under %.2f; borne out at %.1f s, learned to %.2f and %.2f of the game's",
               rows.size(), rows.back().t, Part(slow, 0.5), Part(slow, 0.9), Part(slow, 0.99), slow.size(), Part(all, 0.5), Part(all, 0.9), moments, sentScripted,
               onIt, Part(back, 0.5), looks, Part(ahead, 0.5), Part(ahead, 0.9), sureAt, y, p);
    }
}

// ------------------------------------------------------------------ b: the buttons ------------------------------------------------------------------

void ButtonsCheck() {
    // The flick.
    {
        Flick f;
        int presses[5] = {};
        const float path[][2] = {{0, 0}, {-0.5f, 0}, {-0.75f, 0.1f}, {-0.9f, 0}, {-0.6f, 0}, {-0.35f, 0}, {-0.2f, 0}, {0.8f, 0.2f}, {0.9f, 0}, {0.1f, 0},
                                 {0, -0.72f}, {0.2f, -0.2f}, {0, 0.95f}, {0, 0}, {0.6f, 0.6f}, {0.69f, 0.69f}, {0.71f, 0.69f}, {0, 0}};
        FlickWay ways[sizeof(path) / sizeof(path[0])];
        int i = 0;
        for (const auto& p : path) {
            ways[i] = FlickStep(f, p[0], p[1]);
            ++presses[static_cast<int>(ways[i])];
            ++i;
        }
        const bool ok = ways[2] == FlickWay::kLeft && ways[3] == FlickWay::kNone && presses[1] == 1 && ways[7] == FlickWay::kRight && presses[2] == 2 &&
                        ways[10] == FlickWay::kDown && ways[12] == FlickWay::kUp && ways[16] == FlickWay::kRight && ways[15] == FlickWay::kNone &&
                        WeaponKeyOf(FlickWay::kLeft) == 1 && WeaponKeyOf(FlickWay::kRight) == 2 && WeaponKeyOf(FlickWay::kDown) == 3 &&
                        WeaponKeyOf(FlickWay::kUp) == 0;
        Report("b1", "the left stick's flick: past 0.7 one way presses once, back under 0.3 before the next; left 1, right 2, down 3, up nothing", ok,
               "left %d, right %d, down %d, up %d", presses[1], presses[2], presses[3], presses[4]);
    }
    // Each seat's routing.
    {
        Buttons b;
        ButtonsIn in;
        int fires = 0, flares = 0, zooms = 0, cameras = 0, keys[4] = {};
        const auto step = [&](Kind k) {
            const ButtonsOut o = RouteButtons(b, k, in);
            fires += o.fire, flares += o.flares, zooms += o.zoom, cameras += o.camera;
            ++keys[o.weaponKey];
            return o;
        };
        // The back seat: the right trigger held fires every frame it's held; the left a flare once a pull; the click nothing; the flicks the keys.
        step(Kind::kBack);
        in.rightTrigger = 0.7f;
        for (int i = 0; i < 5; ++i)
            step(Kind::kBack);
        in.rightTrigger = 0.5f;
        const bool heldOn = step(Kind::kBack).fire;  // (between 0.4 and 0.6: held)
        in.rightTrigger = 0.3f;
        const bool letGo = !step(Kind::kBack).fire;
        in.leftTrigger = 0.9f;
        for (int i = 0; i < 5; ++i)
            step(Kind::kBack);
        in.leftTrigger = 0.1f;
        step(Kind::kBack);
        in.leftTrigger = 0.8f;
        step(Kind::kBack);
        in.leftClick = true;
        step(Kind::kBack);
        in.leftClick = false;
        in.leftX = -0.8f;
        step(Kind::kBack);
        in.leftX = 0.0f;
        step(Kind::kBack);
        const bool back = fires == 6 && heldOn && letGo && flares == 2 && zooms == 0 && cameras == 0 && keys[1] == 1;
        // The pod seat (the left trigger still pulled as it begins: nothing till let go): the zoom held while pulled, the click C once a click.
        fires = flares = zooms = cameras = 0;
        std::memset(keys, 0, sizeof(keys));
        in.leftTrigger = 0.8f;
        step(Kind::kPod);
        step(Kind::kPod);
        const int zoomsHeldOff = zooms;
        in.leftTrigger = 0.0f;
        step(Kind::kPod);
        in.leftTrigger = 0.7f;
        for (int i = 0; i < 4; ++i)
            step(Kind::kPod);
        in.leftClick = true;
        step(Kind::kPod);
        step(Kind::kPod);
        in.leftClick = false;
        step(Kind::kPod);
        in.leftClick = true;
        step(Kind::kPod);
        in.leftY = -0.9f;
        step(Kind::kPod);
        in.leftY = 0.0f;
        in.leftX = 0.85f;
        step(Kind::kPod);  // (not back under 0.3 between: nothing)
        in.leftX = 0.0f;
        step(Kind::kPod);
        in.leftX = 0.85f;
        step(Kind::kPod);
        const bool pod = zoomsHeldOff == 0 && zooms == 12 && flares == 0 && cameras == 2 && keys[3] == 1 && keys[2] == 1 && fires == 0;
        // No jet seat: nothing at all.
        in = ButtonsIn{};
        in.rightTrigger = 1.0f, in.leftTrigger = 1.0f, in.leftClick = true, in.leftX = -1.0f;
        const ButtonsOut none = RouteButtons(b, Kind::kNone, in);
        const bool nothing = !none.fire && !none.zoom && !none.flares && !none.camera && none.weaponKey == 0;
        // A trigger already pulled as the seat begins waits to be let go.
        Buttons fresh;
        ButtonsIn pulled;
        pulled.rightTrigger = 0.9f;
        const bool waits = !RouteButtons(fresh, Kind::kBack, pulled).fire && !RouteButtons(fresh, Kind::kBack, pulled).fire;
        pulled.rightTrigger = 0.0f;
        RouteButtons(fresh, Kind::kBack, pulled);
        pulled.rightTrigger = 0.9f;
        const bool thenFires = RouteButtons(fresh, Kind::kBack, pulled).fire;
        Report("b2", "the buttons in each seat: the right trigger fires (both); the left the flares once a pull (back) or the zoom held (pod); the flicks 1, 2, "
                     "3; the click C once a click (pod); nothing without a seat; a pull already there as the seat begins waits to be let go",
               back && pod && nothing && waits && thenFires, "back %d (fires %d, flares %d), pod %d (zooms %d, held off %d, C %d), none %d, waits %d then %d",
               back, fires, flares, pod, zooms, zoomsHeldOff, cameras, nothing, waits, thenFires);
    }
    // The pod seat's whole layout, each control on its own (the pod's screen, src/podscreen.h): the right trigger from 0.6 till under 0.4, one zoom press a
    // pull, one C a click, each flick its one key, up none; every other control isn't an input here at all (ButtonsIn: no A, no D-pad, no View button).
    {
        Buttons b;
        ButtonsIn in;
        RouteButtons(b, Kind::kPod, in);
        const float pull[] = {0.3f, 0.59f, 0.61f, 0.9f, 0.45f, 0.41f, 0.39f, 0.5f, 0.0f};
        const bool fires[] = {false, false, true, true, true, true, false, false, false};
        bool fire = true, alone = true;
        for (int i = 0; i < 9; ++i) {
            in.rightTrigger = pull[i];
            const ButtonsOut o = RouteButtons(b, Kind::kPod, in);
            fire = fire && o.fire == fires[i];
            alone = alone && !o.zoom && !o.flares && !o.camera && o.weaponKey == 0;
        }
        int presses = 0;
        bool was = false;
        for (int i = 0; i < 90; ++i) {
            in.leftTrigger = i % 30 < 15 ? 0.95f : 0.05f;
            const ButtonsOut o = RouteButtons(b, Kind::kPod, in);
            presses += o.zoom && !was;
            was = o.zoom;
            alone = alone && !o.fire && !o.flares && !o.camera && o.weaponKey == 0;
        }
        in.leftTrigger = 0.0f;
        int cameras = 0, keys[4] = {};
        for (int i = 0; i < 40; ++i) {
            in.leftClick = i % 20 < 10;
            const ButtonsOut o = RouteButtons(b, Kind::kPod, in);
            cameras += o.camera;
            alone = alone && !o.fire && !o.zoom && !o.flares && o.weaponKey == 0;
        }
        in.leftClick = false;
        const float ways[4][2] = {{-1.0f, 0.0f}, {1.0f, 0.0f}, {0.0f, -1.0f}, {0.0f, 1.0f}};
        int pressed[4] = {};
        for (int w = 0; w < 4; ++w)
            for (int i = 0; i < 20; ++i) {
                in.leftX = i < 10 ? ways[w][0] : 0.0f, in.leftY = i < 10 ? ways[w][1] : 0.0f;
                const ButtonsOut o = RouteButtons(b, Kind::kPod, in);
                ++keys[o.weaponKey];
                pressed[w] = o.weaponKey ? o.weaponKey : pressed[w];
            }
        const bool flicks = keys[1] == 1 && keys[2] == 1 && keys[3] == 1 && pressed[0] == 1 && pressed[1] == 2 && pressed[2] == 3 && pressed[3] == 0;
        Report("b4", "the pod seat's controls each alone: the right trigger fires from 0.6 to under 0.4, three pulls of the left three zoom presses, two clicks two of C, "
                     "flicks left, right, down 1, 2, 3 once each, up nothing",
               fire && alone && presses == 3 && cameras == 2 && flicks, "fire %d, nothing else with it %d, zoom presses %d, C %d, keys %d %d %d", fire, alone, presses, cameras,
               keys[1], keys[2], keys[3]);
    }
    // The right stick as the pad's: nothing at rest, past the game's dead zone at once, whole at the edge, its way kept.
    {
        short x = 0, y = 0;
        LookStick(0.1f, 0.05f, x, y);
        const bool rest = x == 0 && y == 0;
        LookStick(0.13f, 0.0f, x, y);
        const bool small = x > static_cast<short>(0.15f * 32767.0f) && x < static_cast<short>(0.17f * 32767.0f) && y == 0;
        LookStick(0.0f, -1.0f, x, y);
        const bool edge = x == 0 && y == -32767;
        LookStick(0.6f, 0.8f, x, y);
        const bool diagonal = x > 0 && y > 0 && std::fabs(static_cast<float>(y) / static_cast<float>(x) - 0.8f / 0.6f) < 0.01f;
        Report("b3", "the right stick as the pad's right stick: nothing inside 0.12, the game's dead zone (0.15) at once past it, whole at the edge, its way "
                     "unturned",
               rest && small && edge && diagonal, "rest %d, a small push %d, the edge %d, a diagonal %d", rest, small, edge, diagonal);
    }
}

}  // namespace

int main() {
    const double start = owntime::Micros();
    Seats();
    QuietList();
    JetFrame();
    GimbalAngles();
    Targets();
    Picture();
    Steering();
    InFlight();
    Observer();
    Calm();
    Replay();
    ButtonsCheck();
    // The time a frame's work takes: the frame, the gimbal, the target and both axes' steering, 100000 times.
    {
        const Pose o = PoseOf(20.0f, 5.0f, 30.0f);
        const float place[3] = {0.0f, 1000.0f, 0.0f};
        float m[16], eye[3] = {0.0f, 1001.445f, 0.0f};
        TransformOf(o, place, m);
        SteerAxis sy, sp;
        Target tg;
        Sector sector;
        float sink = 0.0f;
        // (The quickest thousand of a hundred, by the thread's own time: a busy PC's other programs aren't in it.)
        const double us = owntime::Quickest(100, 1000, [&](int i) {
            m[12] += 1e-4f;
            Frame j;
            FrameOf(m, eye, 1, j);
            float rows[9];
            CameraRows(j, 10.0f, -5.0f, rows);
            float gy = 0.0f, gp = 0.0f, ty = 0.0f, tp = 0.0f;
            Gimbal(j, rows, gy, gp);
            TargetStep(tg, 10.0f + (i % 7), -5.0f, ty, tp);
            sink += static_cast<float>(SteerStep(sy, ty, -kYawMost, kYawMost, gy, true, i / 72.0, true, YawRules()).counts +
                                       SteerStep(sp, tp, kPitchLow, SectorStep(sector, ty, gy, true), gp, true, i / 72.0, true, PitchRules()).counts);
        });
        Report("z1", "a frame's work (the jet's frame, the gimbal, the target, both axes' steering)", us < 20.0 && std::isfinite(sink), "%.2f us a frame", us);
    }
    const double ms = (owntime::Micros() - start) / 1000.0;
    Report("z2", "the time", ms < 10000.0, "%.0f ms", ms);
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
