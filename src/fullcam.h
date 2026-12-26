#pragma once
// The cameras in the sky seen from inside: Going Hunting's targeting pod and Thunder Run's drone with the world all round, both eyes, the head free, at life
// size, and the game's own zoom filling the view too (weapon.txt "podfull", on without a line; "podfull 0": the flat screen of podscreen.h). The arithmetic
// alone, nothing of the game's: fullcamrun.cpp asks it, tools/fullcamtest.cpp checks it. docs/research/full-camera.md.
//
// The picture's frame is the game's own camera's (right, up, back, as it stands in the world): its cross is straight ahead in the room, the right stick turns
// the world round the player, the head looks about in it. The game's camera itself is only read, never written, so all that aims by it aims as in the flat game.
//
// Enlarged M times, a point of the world at (x, y, -1) from the camera's middle is seen at (M x, M y, -1): a flat picture held before the player, and no rate
// of the head's turn moves anything in it. It is made exactly so: the eye's camera stands on the picture's middle with an angle M times as small in tangents,
// and the headset is told a picture of the usual angle in the middle's direction. The middle stands still while the head stays within kStill of it; past that
// it comes along behind the head, the world under it going 1/M as fast, so what the head looks at stays where it is and only what lies far to the side slides.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "jetseat.h"
#include "podpace.h"
#include "podscreen.h"
#include "weaponwords.h"

namespace fullcam {

constexpr float kDeg = 0.017453293f;

// ------------------------------------------------------------------ turns (x, y, z, w; the room's axes: x right, y up, z back) ------------------------------------------------------------------

struct Quat {
    float x = 0, y = 0, z = 0, w = 1;
};
inline Quat Mul(const Quat& a, const Quat& b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x, a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w,
            a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Quat Back(const Quat& q) { return {-q.x, -q.y, -q.z, q.w}; }
inline Quat Unit(Quat q) {
    const float l = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z + q.w * q.w);
    if (!(l > 1e-6f) || !std::isfinite(l))
        return {};
    return {q.x / l, q.y / l, q.z / l, q.w / l};
}
inline void Turn(const Quat& q, const float v[3], float out[3]) {
    const float t[3] = {2 * (q.y * v[2] - q.z * v[1]), 2 * (q.z * v[0] - q.x * v[2]), 2 * (q.x * v[1] - q.y * v[0])};
    const float r[3] = {v[0] + q.w * t[0] + (q.y * t[2] - q.z * t[1]), v[1] + q.w * t[1] + (q.z * t[0] - q.x * t[2]),
                        v[2] + q.w * t[2] + (q.x * t[1] - q.y * t[0])};
    out[0] = r[0], out[1] = r[1], out[2] = r[2];
}
// The turn as an axis times its angle (radians, the short way round), and back.
inline void Vector(Quat q, float out[3]) {
    if (q.w < 0)
        q = {-q.x, -q.y, -q.z, -q.w};
    const float s = std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z);
    const float k = s > 1e-7f ? 2.0f * std::atan2(s, q.w) / s : 2.0f;
    out[0] = q.x * k, out[1] = q.y * k, out[2] = q.z * k;
}
inline Quat OfVector(const float v[3]) {
    const float a = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    const float k = a > 1e-6f ? std::sin(0.5f * a) / a : 0.5f;
    return Unit({v[0] * k, v[1] * k, v[2] * k, std::cos(0.5f * a)});
}
inline float Angle(const Quat& a, const Quat& b) {
    float v[3];
    Vector(Mul(Back(a), b), v);
    return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
}
// q = look x roll: the look a turn about an axis across the room's front, the roll about the front itself (first).
inline void Split(const Quat& q, Quat& look, Quat& roll) {
    const float l = std::sqrt(q.z * q.z + q.w * q.w);
    roll = l > 1e-5f ? Quat{0, 0, q.z / l, q.w / l} : Quat{};
    look = Unit(Mul(q, Back(roll)));
}
// The look with its angle times k.
inline Quat Share(const Quat& look, float k) {
    float v[3];
    Vector(look, v);
    for (float& a : v)
        a *= k;
    return OfVector(v);
}

// ------------------------------------------------------------------ the head's part ------------------------------------------------------------------

// How far the head looks from an enlarged picture's middle before the middle comes along. The usual picture's angle (some 105 degrees) and the edge carried on
// past it (edgefill.h, 6 degrees past the headset's own field) cover this much; a still head's tremble and small looks move nothing at all.
constexpr float kStill = 3.0f * kDeg;
// ... and nothing of that in a fast turn of the head, where the edge carried on is wanted whole for the picture's own lateness: less from kSlowTurn on, none
// at kFastTurn (radians a second). Where the middle stands moves nothing the head looks at, so it is free to come nearer.
constexpr float kSlowTurn = 40.0f * kDeg, kFastTurn = 120.0f * kDeg;
// The picture's middle for a head: at life size the head itself; enlarged the last one, or the nearest to it within kStill of the head. Its roll is always the
// head's own.
struct Middle {
    Quat at;
    bool have = false;
    Quat head;           // the last one
    float speed = 0.0f;  // the head's, radians a second, over some 50 ms
};
inline Quat MiddleStep(Middle& m, const Quat& head, bool enlarged, float dt = 0.0f) {
    if (!enlarged || !m.have) {
        m.at = m.head = head;
        m.have = enlarged;
        m.speed = 0.0f;
        return head;
    }
    if (dt > 1e-4f)
        m.speed += (1.0f - std::exp(-dt / 0.05f)) * (Angle(m.head, head) / dt - m.speed);
    m.head = head;
    const float still = kStill * std::clamp((kFastTurn - m.speed) / (kFastTurn - kSlowTurn), 0.0f, 1.0f);
    Quat look, roll;
    Split(Mul(Back(head), m.at), look, roll);  // (from the head to the middle, in the head's own frame: the middle's roll against it left out)
    float v[3];
    Vector(look, v);
    const float a = std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]);
    m.at = Unit(Mul(head, a > still ? Share(look, still / a) : look));
    return m.at;
}
// Where the eye's camera looks for that middle, in the game camera's frame: at life size the same; enlarged M times the look's angle M times as small, the
// roll whole.
inline Quat CameraFor(const Quat& middle, float magnify) {
    if (!(magnify > 1.0f))
        return middle;
    Quat look, roll;
    Split(middle, look, roll);
    return Unit(Mul(Share(look, 1.0f / magnify), roll));
}
// The frame to give camera::SetFrameJet, which puts the head's turn (here the middle's) on it itself: so that the two together come out as the game
// camera's frame turned by CameraFor.
inline void FrameFor(const jetseat::Frame& game, const Quat& middle, float magnify, jetseat::Frame& out) {
    const Quat q = Mul(CameraFor(middle, magnify), Back(middle));
    const float axes[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    float* const rows[3] = {out.right, out.up, out.back};
    for (int a = 0; a < 3; ++a) {
        float t[3];
        Turn(q, axes[a], t);
        jetseat::OutOfJet(game, t, rows[a]);
    }
}

// ------------------------------------------------------------------ the zoom ------------------------------------------------------------------

inline float TanHalf(float fov) { return std::tan(0.5f * fov); }
// The angle to draw at so that the picture handed over at angle fov is enlarged M times.
inline float DrawnFov(float fov, float magnify) { return magnify > 1.0f ? 2.0f * std::atan(TanHalf(fov) / magnify) : fov; }

// The steps, a pull of the left trigger each: life size, the game's own view over the whole view, the game's close view (its own zoom key) over the whole
// view, life size again. The drone's camera is zoomed by its level, so it has the first two. With "podzoom hold": close while the trigger is held.
enum class Step : int { kLife = 0, kView = 1, kClose = 2 };
inline const char* StepName(Step s) { return s == Step::kLife ? "life size" : s == Step::kView ? "the game's view over the whole view" : "the game's close view over the whole view"; }
constexpr double kAnswer = 0.6;  // seconds the game has to change its view before what it shows is taken as it is
struct Zoom {
    Step step = Step::kLife;
    bool pulled = false;
    bool key = false;       // this pull is the game's
    double askedAt = -10.0;
};
// True while the game's zoom key is to be down. view: what the game's camera shows (podscreen::ZoomOf); own: the camera has the player's own zoom (the pod).
inline bool ZoomStep(Zoom& z, bool pull, podscreen::Zoom view, bool own, double now) {
    if (pull && !z.pulled) {
        const Step was = z.step;
        if (!own)
            z.step = was == Step::kLife ? Step::kView : Step::kLife;
        else if (was == Step::kLife)
            z.step = view == podscreen::Zoom::kIn ? Step::kClose : Step::kView;
        else
            z.step = was == Step::kView ? Step::kClose : Step::kLife;
        z.key = own && ((z.step == Step::kClose && view != podscreen::Zoom::kIn) || (z.step == Step::kLife && view == podscreen::Zoom::kIn));
        if (z.key)
            z.askedAt = now;
    }
    z.pulled = pull;
    if (!pull)
        z.key = false;
    // The game's own answer: it didn't change, or changed by itself (a new sitting begins at its wide view).
    if (own && now - z.askedAt > kAnswer) {
        if (z.step == Step::kClose && view == podscreen::Zoom::kOut)
            z.step = Step::kView;
        else if (z.step == Step::kView && view == podscreen::Zoom::kIn)
            z.step = Step::kClose;
    }
    return z.key;
}
// How many times life size: the game camera's own angle (top to bottom) over the eye's whole picture. Never under life size.
constexpr float kMost = 60.0f;
inline float Magnify(Step step, float eyeFov, float gameFov) {
    if (step == Step::kLife || !(eyeFov > 0.2f) || !(eyeFov < 2.8f) || !(gameFov > 0.02f) || !(gameFov < 2.8f))
        return 1.0f;
    return std::clamp(TanHalf(eyeFov) / TanHalf(gameFov), 1.0f, kMost);
}

// ------------------------------------------------------------------ the game camera's turning, evened ------------------------------------------------------------------

// Should the game turn a camera in steps of its simulation, about 30 a second, against 72 pictures, every step shown as it comes is a jump, 29 times as large
// in the close view. Then each new reading is gone to evenly over the time a step takes (measured: the time between the last changes), so a steady turn is
// steady and a still camera shows its reading exactly. What it lags is one step: 33 ms, at most kLongest.
// A camera that turns with every build is shown as it is read, whatever the pictures' own times: to glide there makes an even turn uneven. (So the drone's:
// 2026-12-23, 58 new readings in 58 builds; and the jet's frame in a flight: 2026-12-21, in 26,815 of 27,193 builds.) Told by the builds between two new
// readings, never by milliseconds; what is known of a camera is kept over its rests.
// The pod hangs in a jet that turns with every build, so it is its turn in the jet that is evened (EvenOn), and the jet's own goes on as it is.
constexpr float kShortest = 0.006f, kLongest = 0.045f;
constexpr float kSame = 2e-5f;         // radians between two readings that are one (a float's own noise in rows is less)
constexpr float kCut = 12.0f * kDeg;   // a jump to be shown at once: another camera, a scene's cut
constexpr int kRest = 8;               // builds without a new reading: it stood still, which tells nothing of its steps
constexpr float kStepsFrom = 1.4f, kStepsTo = 1.2f;  // builds a new reading, on average: evened from here, shown as it is from there
struct Even {
    Quat from, to, now;
    double at = 0.0, changedAt = 0.0;  // the glide's start, the last change
    float over = 0.030f;               // the glide's length
    float gap = 0.030f;                // between changes, on average
    float builds = 1.0f;               // ... in builds, while it turns
    int since = 0;                     // builds since the last change
    bool steps = false;                // it turns by steps: evened
    bool have = false;
};
inline Quat EvenAt(const Even& e, double now) {
    const float s = e.over > 0.0f ? std::clamp(static_cast<float>((now - e.at) / e.over), 0.0f, 1.0f) : 1.0f;
    if (s >= 1.0f)
        return e.to;
    Quat look = Mul(Back(e.from), e.to);
    return Unit(Mul(e.from, Share(look, s)));
}
// reading: the game's camera now, null when its rows are the mod's own (nothing new known).
inline Quat EvenStep(Even& e, const Quat* reading, double now) {
    if (!e.have) {
        if (!reading)
            return {};
        e = Even{};
        e.from = e.to = e.now = *reading;
        e.at = e.changedAt = now;
        e.have = true;
        return e.now;
    }
    ++e.since;
    if (reading) {
        const float step = Angle(e.to, *reading);
        if (step > kCut) {
            e.from = e.to = *reading;
            e.at = e.changedAt = now;
        } else if (step > kSame) {
            const float since = static_cast<float>(now - e.changedAt);
            if (since < 0.1f)
                e.gap += 0.2f * (since - e.gap);
            e.changedAt = now;
            if (e.since <= kRest)
                e.builds += 0.06f * (static_cast<float>(e.since) - e.builds);
            e.since = 0;
            e.steps = e.builds > (e.steps ? kStepsTo : kStepsFrom);
            e.from = EvenAt(e, now);
            e.to = *reading;
            e.at = now;
            e.over = std::clamp(1.35f * e.gap, kShortest, kLongest);
            if (!e.steps)
                e.from = e.to;  // (it turns with every build: nothing to even)
        }
    }
    e.now = EvenAt(e, now);
    return e.now;
}
// The same for a camera that hangs in a frame of its own (base: the jet's this build; null: none, the world's): only its turn in there is evened.
inline Quat EvenOn(Even& e, const Quat* base, const Quat* reading, double now) {
    if (!base)
        return EvenStep(e, reading, now);
    const Quat in = reading ? Unit(Mul(Back(*base), *reading)) : Quat{};
    const Quat shown = EvenStep(e, reading ? &in : nullptr, now);
    return e.have ? Unit(Mul(*base, shown)) : shown;
}

// How fast the camera swings the world past the player, 0 to 1, for the VIGNETTE he may have chosen: by the degrees a second in the view (enlarged: that many
// times the camera's own).
constexpr float kSwingFrom = 25.0f * kDeg, kSwingWhole = 70.0f * kDeg;
inline float SwingOf(float rate, float magnify) {
    const float v = rate * std::max(1.0f, magnify);
    return std::isfinite(v) ? std::clamp((v - kSwingFrom) / (kSwingWhole - kSwingFrom), 0.0f, 1.0f) : 0.0f;
}

// A camera's rows (right, up, back) as a turn and back; hand: 1 right-handed, -1 its right row the other way (kept so by the caller).
inline Quat OfRows(const float* r) {
    const float m00 = r[0], m10 = r[1], m20 = r[2], m01 = r[3], m11 = r[4], m21 = r[5], m02 = r[6], m12 = r[7], m22 = r[8];
    const float t = m00 + m11 + m22;
    Quat q;
    if (t > 0) {
        const float s = 2 * std::sqrt(t + 1);
        q = {(m21 - m12) / s, (m02 - m20) / s, (m10 - m01) / s, 0.25f * s};
    } else if (m00 > m11 && m00 > m22) {
        const float s = 2 * std::sqrt(1 + m00 - m11 - m22);
        q = {0.25f * s, (m01 + m10) / s, (m02 + m20) / s, (m21 - m12) / s};
    } else if (m11 > m22) {
        const float s = 2 * std::sqrt(1 + m11 - m00 - m22);
        q = {(m01 + m10) / s, 0.25f * s, (m12 + m21) / s, (m02 - m20) / s};
    } else {
        const float s = 2 * std::sqrt(1 + m22 - m00 - m11);
        q = {(m02 + m20) / s, (m12 + m21) / s, 0.25f * s, (m10 - m01) / s};
    }
    return Unit(q);
}
inline void ToRows(const Quat& q, float* r) {
    const float axes[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    for (int a = 0; a < 3; ++a)
        Turn(q, axes[a], r + 3 * a);
}

// ------------------------------------------------------------------ the right stick ------------------------------------------------------------------

// The pod's stick with the picture enlarged: how fast the world goes by in the view, not in the sky, at most kAcross at the whole throw, slow at first; and no
// faster than the pod turns. At life size evenly with the push, the pod's whole speed at the edge.
constexpr float kAcross = 60.0f;  // degrees a second in the view
inline float PaceFor(float push, float magnify, bool close) {  // degrees a second of the camera itself
    const float p = std::clamp(push, 0.0f, 1.0f), whole = close ? podpace::kFree : podpace::kFastest;
    if (!(magnify > 1.0f))
        return whole * std::min(1.0f, close ? p : p < 2.0f / 3.0f ? 1.11f * p : 0.74f + 0.78f * (p - 2.0f / 3.0f));
    return std::min(whole, kAcross / magnify) * (0.25f * p + 0.75f * p * p);
}
// ... on each axis by its own share of the push (one with next to none of it stays at rest: a push straight to the side doesn't creep up or down).
inline float PaceAsked(float x, float y, float rest, float magnify, bool close, float out[2]) {
    out[0] = out[1] = 0.0f;
    const float length = std::sqrt(x * x + y * y);
    if (!std::isfinite(length) || !(length > rest))
        return 0.0f;
    const float rate = PaceFor((length - rest) / (1.0f - rest), magnify, close), v[2] = {x, y};
    for (int i = 0; i < 2; ++i)
        out[i] = std::fabs(v[i]) < 0.05f * length ? 0.0f : rate * v[i] / length;
    return rate;
}
// As before podpace.h (weapon.txt "podpace 0"): by podscreen.h's table alone, which is too coarse where the pod starts.
inline float RateFor(float push, float magnify, bool zoomedIn) {
    const float p = std::clamp(push, 0.0f, 1.0f), fastest = zoomedIn ? 8.0f : 11.5f;
    return std::min(fastest, kAcross / std::max(1.0f, magnify)) * (0.25f * p + 0.75f * p * p);
}
// The pad's value that turns the pod at that many degrees a second (podscreen.h's table read the other way).
inline float PadForRate(float rate, bool zoomedIn) {
    if (!(rate > 0.0f))
        return 0.0f;
    if (zoomedIn)
        return std::min(1.0f, podscreen::kPadMoves + (1.0f - podscreen::kPadMoves) * rate / 8.0f);
    return rate <= 8.5f ? podscreen::kPadMoves + (podscreen::kPadBend - podscreen::kPadMoves) * rate / 8.5f
                        : std::min(1.0f, podscreen::kPadBend + (1.0f - podscreen::kPadBend) * (rate - 8.5f) / 3.0f);
}
inline void Stick(float x, float y, float rest, float magnify, bool zoomedIn, short& sx, short& sy) {
    if (!(magnify > 1.0f)) {
        podscreen::Stick(x, y, rest, zoomedIn, sx, sy);
        return;
    }
    sx = sy = 0;
    if (!std::isfinite(x) || !std::isfinite(y))
        return;
    const float length = std::sqrt(x * x + y * y);
    if (!(length > rest))
        return;
    const float rate = RateFor((length - rest) / (1.0f - rest), magnify, zoomedIn);
    const auto axis = [&](float v) {
        if (std::fabs(v) < 0.05f * length)
            return static_cast<short>(0);
        return static_cast<short>(std::copysign(PadForRate(rate * std::fabs(v) / length, zoomedIn) * 32767.0f, v));
    };
    sx = axis(x), sy = axis(y);
}

// The drone's (its data: the camera hangs under two turning bodies, across and up and down, each 0 to 55 degrees one way; the seat's own pad curve,
// Vehicles/common/PadInputCurve_RemoteGunner_Roll and _Pitch: half the stick a fifth of the speed). Seen in the game 2026-12-23: a second of the whole stick to
// the left turned it some 5 degrees, to the right nothing, as the one-way limit has it. The speed is made even over the stick's throw, the curve undone, after
// the 0.30 the game takes off the middle.
constexpr float kDroneCurve[][2] = {{0.0f, 0.0f}, {0.2f, 0.006f}, {0.5f, 0.018f}, {0.85f, 0.045f}, {1.0f, 0.085f}};
constexpr float kDroneFastest = 5.5f;  // degrees a second at the whole stick, about (for the log)
inline float DronePad(float share) {   // share: of the fastest, 0 to 1; what the seat's curve is to be given
    const float want = std::clamp(share, 0.0f, 1.0f) * kDroneCurve[4][1];
    for (int i = 1; i < 5; ++i)
        if (want <= kDroneCurve[i][1])
            return kDroneCurve[i - 1][0] + (kDroneCurve[i][0] - kDroneCurve[i - 1][0]) * (want - kDroneCurve[i - 1][1]) / (kDroneCurve[i][1] - kDroneCurve[i - 1][1]);
    return 1.0f;
}
inline float DroneStick(float x, float y, float rest, short& sx, short& sy) {  // (the share asked)
    constexpr float kDead = 0.30f;
    sx = sy = 0;
    const float length = std::sqrt(x * x + y * y);
    if (!(length > rest))
        return 0.0f;
    const float share = std::clamp((length - rest) / (1.0f - rest), 0.0f, 1.0f);
    const float cx = std::copysign(DronePad(share * std::fabs(x) / length), x), cy = std::copysign(DronePad(share * std::fabs(y) / length), y);
    const float c = std::sqrt(cx * cx + cy * cy);
    if (!(c > 1e-4f))
        return 0.0f;
    const float k = (kDead + (1.0f - kDead) * std::min(1.0f, c)) / c * 32767.0f;
    sx = static_cast<short>(std::clamp(cx * k, -32767.0f, 32767.0f)), sy = static_cast<short>(std::clamp(cy * k, -32767.0f, 32767.0f));
    return share;
}

// ------------------------------------------------------------------ the camera's symbols ------------------------------------------------------------------

// The letters, the circle and the cross are one mesh hung before the game's camera (the camera's data: vehicles/f18_sp03/f16_sp_ride, Dummy_UAV): the pod's a
// quad of 10.1 x 5.7 m at 8 m, 38.92 m in the close view, so that it covers the same part of the flat picture; the drone's 3.2 x 1.8 m at 1.58 and 3.80 m.
struct Hung {
    const char* name;
    unsigned count, start, stride;
    float wide, close;  // metres ahead of the camera in its two views
    float halfHigh, halfWide;  // of the mesh, metres
    float size;         // how large it is shown against the way it hangs in the wide view: inside what the eyes see at ease, some 60 degrees across
};
constexpr Hung kHung[] = {{"the targeting pod's symbols", 6, 0, 32, 8.0f, 38.92f, 2.855f, 5.045f, 0.92f},
                          {"the drone's symbols", 3480, 0, 32, 1.58f, 3.80f, 0.900f, 1.590f, 0.58f}};
constexpr int kPodHud = 0, kDroneHud = 1;
constexpr float kHungOff = 0.6f;  // metres a mesh may stand from there (the camera of another step of the game's)

// How much smaller across it is drawn: always the same size in the view, whatever the picture is enlarged and however far it hangs. hung: metres ahead.
inline float SymbolShare(const Hung& h, float hung, float magnify) { return h.size * hung / (h.wide * std::max(1.0f, magnify)); }

// The move for one eye of a mesh hung before the game's camera: seen from the eye as from that camera's place (both eyes the same: as far off as the world
// below), its middle on the picture's own middle (shown: the evened rows, right, up, back), its sides share times as far out. hung9: the mesh camera's rows as the
// mesh's own draw has them. world: for a point as it stands; relative: for a point less the eye (made of differences: kilometres out a float is a millimetre
// off). Row-major, column vectors.
inline void SymbolMove(const float hung9[9], const float shown9[9], const float camera[3], const float eye[3], float share, float world[16], float relative[16]) {
    const float k[3] = {share, share, 1.0f};
    float m[9];
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c) {
            m[3 * r + c] = 0.0f;
            for (int a = 0; a < 3; ++a)
                m[3 * r + c] += shown9[3 * a + r] * k[a] * hung9[3 * a + c];
        }
    for (int r = 0; r < 3; ++r) {
        double at = eye[r];
        float rel = 0.0f;
        for (int c = 0; c < 3; ++c) {
            world[4 * r + c] = relative[4 * r + c] = m[3 * r + c];
            at -= double(m[3 * r + c]) * camera[c];
            rel += m[3 * r + c] * (eye[c] - camera[c]);
        }
        world[4 * r + 3] = static_cast<float>(at);
        relative[4 * r + 3] = rel;
        world[12 + r] = relative[12 + r] = 0.0f;
    }
    world[15] = relative[15] = 1.0f;
}

// ------------------------------------------------------------------ the picture's dark rim ------------------------------------------------------------------

// The camera's visual environment darkens its picture's sides (VE_FLIR_WhiteHot_Jet: a vignette of 2.5 across, exponent 10): in the flat game the rim of a
// lens, over an eye's picture a black wall at each side. The vignette's amount in the tone map's constants (tankseat.h's kVignetteAmountAt, postpin.cpp's copy
// for one draw) to nothing.
constexpr unsigned kRimAmountAt = 103;  // floats
inline bool LeaveRim(float* c, unsigned floats) {
    if (floats <= kRimAmountAt || !(std::fabs(c[kRimAmountAt]) > 0.0f))
        return false;
    c[kRimAmountAt] = 0.0f;
    return true;
}

// ------------------------------------------------------------------ weapon.txt's words ------------------------------------------------------------------

struct Words {
    int on = 1;          // "podfull": 0 the flat screen (podscreen.h)
    float eyes = 1.0f;   // "podeyes": the eyes' distance times this (at life size; enlarged M times it is M times as small)
    int even = 1;        // "podeven": 0 the game camera's turning as it comes, step by step
    int rim = 0;         // "podrim": 1 the camera's dark rim as the game draws it
    float size = 1.0f;   // "podhudsize": the symbols' size
    int pace = 1;        // "podpace": 0 the pod's stick by the table alone
    podpace::Tune tune;  // ... its numbers after the 1 (podpace.h)
};
inline bool ReadLine(const char* line, Words& w) {
    const auto number = [line](const char* word, float& v) {
        const char* at = weaponwords::WordAt(line, word);
        if (!at)
            return false;
        v = 1.0f;
        float read = 0.0f;
#ifdef _MSC_VER
        if (sscanf_s(at + std::strlen(word), "%f", &read) == 1)
#else
        if (std::sscanf(at + std::strlen(word), "%f", &read) == 1)
#endif
            v = read;
        return std::isfinite(v);
    };
    float v = 0.0f;
    if (number("podfull", v))
        w.on = v >= 1.0f;
    else if (number("podeyes", v))
        w.eyes = std::clamp(v, 0.0f, 2.0f);
    else if (number("podeven", v))
        w.even = v >= 1.0f;
    else if (number("podrim", v))
        w.rim = v >= 1.0f;
    else if (number("podhudsize", v))
        w.size = std::clamp(v, 0.3f, 2.0f);
    else if (number("podpace", v)) {
        w.pace = v >= 1.0f;
        w.tune = podpace::Tune{};
        float to[4] = {w.tune.lead, w.tune.learn, w.tune.kick, w.tune.over}, one = 0.0f;
        const char* const at = weaponwords::WordAt(line, "podpace") + 7;
#ifdef _MSC_VER
        sscanf_s(at, "%f %f %f %f %f", &one, &to[0], &to[1], &to[2], &to[3]);
#else
        std::sscanf(at, "%f %f %f %f %f", &one, &to[0], &to[1], &to[2], &to[3]);
#endif
        w.tune = {std::clamp(to[0], 0.0f, 3.0f), std::clamp(to[1], 0.05f, 10.0f), std::clamp(to[2], 0.0f, 2.0f), std::clamp(to[3], 0.01f, 1.0f)};
    } else
        return false;
    return true;
}

}  // namespace fullcam
