#pragma once
// Looking through a magnified scope made easy (weapon.txt "scopeease", on without a line; 0: every number as before). The owner's roof strike of 2026-12-22 took
// five tries: with the M40A5's 1.2 cm eyepiece 11 to 20 cm before his eye and that eye 1 to 5 cm off its line, the cross (which stands where the eye's
// way is square to the glass) lay beside the glass, and past a slope of 0.38 off the line everything in it was black. Four things, for every
// magnified sight of the game (not for a red dot, nor the Javelin's CLU):
//   (a) The picture and the marks stay in the MIDDLE OF THE GLASS wherever the eye is behind it: what a point of the glass shows goes by its place on the
//       glass, not by the eye's way to it (Look; the lens's shader in gunshaders.h does the same sums). The middle always shows what lies along the
//       sight's line, where the bullets go. Black only with the eye really beside it (past 40 degrees, all of it at 50) or before it, a soft edge between.
//   (b) The glass is brought to the eye: a scope with an eye behind it slides back on its gun along its own line, as far as 9 cm before that eye, 11 cm
//       at the most (Slide). The gun stays in the hands, the line stays the line; the glass is as big in the view as in a real scope held right. It never
//       comes nearer than those 9 cm by itself, so its rim stays past the picture's near plane (6 cm) and out of the eye. Going by places alone, it has no
//       time of its own (but where the other eye takes over: a tenth of a second): nothing lags, both eyes see it in one place. A floor or a wall that
//       moves the gun aside takes the sight with it only past 2 cm, and never slides it back up to the eye so near that its glass goes dark (Aside, Room).
//       Only the eye that looks sees a picture in it, as with a real one: the other's glass is dark (Placed).
//   (c) The hands' small fast tremble is taken out of the gun's turn (Steady): a low-pass whose cut-off is low while the gun is held on something and opens
//       with the gun's speed, told over 100, 125 and 150 ms (the least of the three: a tremble of 6 to 12 a second comes back to where it was
//       within one of them, a swing doesn't). Lower with both hands on the gun, crouched, lying, resting, and at a high power.
//   (d) The shot: the drawn gun, its sights, the look the game aims by and the bullets' start all go by the steer's turn, and (c) is put into that very
//       turn; (a) and (b) don't touch the line. What's left is the round's own drop: the glass looks along the line leant down by as much as the round falls on
//       the way to what the cross is on (Lean), so the cross stands where it lands at every distance. The round isn't touched.
// Pure, header only: tools/scopeeasetest.cpp runs it.

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "steer.h"
#include "weaponwords.h"

namespace scopeease {

inline constexpr bool kOnByDefault = true;

inline bool Finite3(const float* v) {
    return std::isfinite(v[0]) && std::isfinite(v[1]) && std::isfinite(v[2]);
}
inline float Smooth(float from, float to, float v) {
    return steer::Smooth((v - from) / (to - from));
}

// ---- (a) What the glass shows ----
inline constexpr float kPower = 1.2f;                // magnified over this (the shader's own line: under it a reflex sight)
inline constexpr float kOpen = 0.85f, kShut = 1.2f;  // the eye this far off the line for each metre behind the glass (a slope): all seen to the first, black from the second
inline constexpr float kRim = 0.15f;                 // ... how much of that sooner at the glass's far edge than in its middle: the dark comes in from one side

// Which eye the glass is dark for though it's behind it, and how much (0 to 1: Placed, below; the hands' thread writes it, the lens reads it): the other
// eye's, a second picture beside the first else. In the shader's constant 1 + dark.
inline std::atomic<float> g_dark[2] = {};
inline float DarkFor(int eye) {
    return eye == 0 || eye == 1 ? g_dark[eye].load(std::memory_order_relaxed) : 0.0f;
}

struct Seen {
    float slope[2] = {};  // the way seen there: off the sight's line in its own axes, magnifying taken out (0 0: along the line)
    float light = 0.0f;   // 1 seen, 0 black (the field's own edge at 0.30 to 0.38, the shader's, is not in it)
};
// eye: from the glass's middle in the sight's axes (right or left, up, along the line: under 0 behind it); at: a point of the glass from its middle.
inline Seen Look(const float eye[3], const float at[2], float radius, float power, float dark = 0.0f) {
    Seen s;
    const float behind = -eye[2];
    if (!(behind > 0.001f) || !(radius > 0.0f) || !(power > 0.0f))
        return s;
    float aside[2];
    for (int i = 0; i < 2; ++i) {
        s.slope[i] = at[i] / behind / power;
        aside[i] = eye[i] / behind + at[i] / radius * kRim;
    }
    s.light = (1.0f - Smooth(kOpen, kShut, std::sqrt(aside[0] * aside[0] + aside[1] * aside[1]))) * (1.0f - dark);
    return s;
}

// The scope's own picture (scopeview.cpp, scopegov.h's rules, which stop at a slope of 0.38): the lens's "off its line" given to them so that they go on
// to kShut; and a lens seen small on a headset of fewer pixels, or from 30 cm, turns it on all the same (40 pixels in radius do for 80, 28 for 55). Only
// with an eye at the scope (Looked: a gun carried, or fired from the hip, keeps the old rules: its second picture of the world costs too much for that).
inline float Off(float off) {
    return off * (0.38f / kShut);
}
inline float Big(float radius) {
    return radius >= 80.0f ? radius : std::fmin(radius * 2.0f, 80.0f);
}
inline constexpr float kLooked = 0.5f;  // AtScope of this much turns it on so; any at all keeps it
inline bool Looked(float atScope, bool on) {
    return on ? atScope > 0.0f : atScope >= kLooked;
}
// How wide its picture is made, as a slope with the magnifying left in: the glass from its eye, the gun's turn to the frame it's shown in (radians, a
// frame's; two of them) and a little. Tight, or the glass shows a few of its pixels blown up.
inline float Width(float spread, float turn, float power) {
    const float w = spread + 0.03f + 2.0f * turn * power;
    return std::fmin(std::fmax(w, 0.12f), 0.45f);
}

// ---- (b) The scope to the eye ----
inline constexpr float kRelief = 0.09f;                  // the glass this far before the eye (metres)
inline constexpr float kSlideMost = 0.11f;               // ... slid back so far at the most
inline constexpr float kFarFull = 0.28f, kFarNone = 0.38f;  // the eye this far behind the glass at its own place: wholly to it, not at all
inline constexpr float kSideFull = 0.055f, kSideNone = 0.10f;  // ... and this far off its line

// How much an eye is at a scope (0 to 1). eye: from the glass at its own place on the gun, in the sight's axes.
inline float AtScope(const float eye[3]) {
    if (!Finite3(eye) || eye[2] > 0.0f)
        return 0.0f;
    return (1.0f - Smooth(kFarFull, kFarNone, -eye[2])) * (1.0f - Smooth(kSideFull, kSideNone, std::sqrt(eye[0] * eye[0] + eye[1] * eye[1])));
}
// Something pushes the gun back along its own line (a comrade who walks into it, a wall he's shoved against): the glass comes to an eye that didn't come to
// it. Such an eye counts from where the hands hold the glass: 48 cm off stays 48 cm off, however near the push brings it. (Night Shift's mall, 2026-12-23,
// 13:11:44 to 13:13:18: the M40A5's own picture on 22 times in 95 s with nobody at it, up to a millisecond on each of two threads.) How far back, metres: the
// hands' thread writes it (0 with no push), the lens reads it.
inline std::atomic<float> g_back{0.0f};
inline float AtScope(const float eye[3], float back) {
    const float held[3] = {eye[0], eye[1], eye[2] - back};
    return AtScope(held);
}
// ... and the glass as its picture's own switch is told of it (scopegov.h's rules, which know a glass by how big it is and how far off its line): as much
// smaller and nearer its line than it's drawn. behind: the eye behind it as it's drawn.
inline float Told(float behind, float back) {
    return behind > 0.001f && back > 0.0f ? behind / (behind + back) : 1.0f;
}
// How far back it may come to an eye: kRelief before it, and further from one off its line (pushed there by a floor or a wall), or its glass would go dark.
inline constexpr float kLit = 0.7f;  // (a slope: under kOpen less the far edge's)
inline float Room(const float eye[3]) {
    const float aside = std::sqrt(eye[0] * eye[0] + eye[1] * eye[1]);
    return std::fmin(std::fmax(-eye[2] - std::fmax(kRelief, aside / kLit), 0.0f), kSlideMost);
}
inline float Slide(const float eye[3], float atScope) {
    return atScope > 0.0f ? atScope * Room(eye) : 0.0f;
}
inline constexpr float kAside = 0.02f;  // the sight kept to the eye over a push of the gun so far (more, and it would go into the gun's own top)
inline constexpr float kSwitch = 0.01f;  // the other eye is the one that looks once it's this much nearer the line
inline constexpr float kOtherFull = 0.045f, kOtherNone = 0.065f;  // the other eye this near the line has its own room too (between the eyes: 3.2 cm); this far, not

// The glass in the gun's space, its line falling fall a metre along z, and both eyes there: each in the sight's axes, the one that looks (nearest that line,
// behind the glass), how much, and the slide. eyes with an eye not finite: that one passed over.
struct Held {
    float at = 0.0f;     // AtScope, the better eye's
    float slide = 0.0f;  // metres back along the line
    int eye = -1;
    float from[3] = {};  // that eye, in the sight's axes, from the glass at its own place
    float aside[2] = {};  // the sight moved so far on its gun, its right and up (metres: Aside)
    float back = 0.0f;    // the gun pushed back so far along the line from where the hands hold it (metres: AtScope)
};
// The sight kept to the eye while something pushes the gun from under it (a floor he leans down onto, a wall): back towards where the hands hold it, no
// further than brings it nearest the eye, kAside at the most. drawn, held: the eye off its line with the gun where it's drawn and where it's held. A hand
// that pushes the gun down on its own while the head stays has the eye on the drawn one's line already: nothing then.
inline void Aside(const float drawn[2], const float held[2], float most, float out[2]) {
    const float m[2] = {held[0] - drawn[0], held[1] - drawn[1]}, square = m[0] * m[0] + m[1] * m[1];
    float t = square > 1e-10f ? -(drawn[0] * m[0] + drawn[1] * m[1]) / square : 0.0f;
    t = std::fmin(std::fmax(t, 0.0f), 1.0f);
    const float length = t * std::sqrt(square);
    if (length > most)
        t *= most / length;
    out[0] = -t * m[0], out[1] = -t * m[1];
}
inline void LineOf(float fall, float line[3]) {
    const float n = std::sqrt(1.0f + fall * fall);
    line[0] = 0.0f, line[1] = -fall / n, line[2] = 1.0f / n;
}
// was: the eye that looked last (-1 none): kept till the other is clearly nearer. held: the eyes to the gun as the hands hold it, before a floor or a wall
// moved it (null: nothing did): an eye at either is at the scope, so a push doesn't take the glass off it.
inline Held AtGlass(const float glass[3], float fall, const float eyes[2][3], int was = -1, const float held[2][3] = nullptr) {
    Held h;
    float line[3], in[2][3], own[2][3], at[2] = {}, nearest = 0.0f;
    LineOf(fall, line);
    if (!Finite3(glass) || !std::isfinite(fall))
        return h;
    const auto turned = [&](const float* eye, float* to) {
        const float d[3] = {eye[0] - glass[0], eye[1] - glass[1], eye[2] - glass[2]};
        to[0] = d[0], to[1] = d[1] * line[2] - d[2] * line[1], to[2] = d[1] * line[1] + d[2] * line[2];
    };
    for (int e = 0; e < 2; ++e) {
        turned(eyes[e], in[e]);
        turned(held ? held[e] : eyes[e], own[e]);
        if (!Finite3(in[e]) || !Finite3(own[e]))
            continue;
        const float back = held ? std::fmax(in[e][2] - own[e][2], 0.0f) : 0.0f;
        h.back = std::fmax(h.back, back);
        at[e] = std::fmax(AtScope(in[e], back), held ? AtScope(own[e]) : 0.0f);
        const float aside = std::hypot(in[e][0], in[e][1]) - (e == was ? kSwitch : 0.0f);
        if (at[e] > 0.0f && (h.eye < 0 || aside < nearest))
            nearest = aside, h.eye = e;
    }
    if (h.eye < 0)
        return h;
    h.at = std::fmax(at[0], at[1]);
    std::memcpy(h.from, in[h.eye], sizeof(h.from));
    if (held)
        Aside(in[h.eye], own[h.eye], kAside * h.at, h.aside);
    float room = kSlideMost;
    for (int e = 0; e < 2; ++e) {
        if (!Finite3(in[e]))
            continue;
        const float eye[3] = {in[e][0] - h.aside[0], in[e][1] - h.aside[1], in[e][2]};
        const float counts = e == h.eye ? 1.0f : 1.0f - Smooth(kOtherFull, kOtherNone, std::hypot(eye[0], eye[1]));
        room = std::fmin(room, kSlideMost + (Room(eye) - kSlideMost) * counts);
    }
    h.slide = h.at * room;
    return h;
}

// From frame to frame: the eye that looks remembered, the slide carried over when the other takes over, the other's glass dark.
inline constexpr float kOver = 0.04f;  // seconds (its time constant)
struct Placed {
    int eye = -1;
    float slide = 0.0f, left = 0.0f;
    float dark[2] = {};
};
inline float Place(Placed& p, const Held& h, float dt) {
    const float k = dt > 0.0f && dt < 1.0f ? std::exp(-dt / kOver) : 0.0f;
    p.left = h.eye >= 0 && p.eye >= 0 && h.eye != p.eye ? p.slide - h.slide : p.left;
    p.left = h.eye >= 0 && std::fabs(p.left * k) > 1e-4f ? p.left * k : 0.0f;
    p.eye = h.eye;
    p.slide = std::fmin(std::fmax(h.slide + p.left, 0.0f), kSlideMost);
    for (int e = 0; e < 2; ++e) {
        const float to = h.eye >= 0 && e != h.eye ? Smooth(0.5f, 1.0f, h.at) : 0.0f;
        p.dark[e] = std::fabs(p.dark[e] - to) < 0.01f ? to : to + (p.dark[e] - to) * k;
    }
    return p.slide;
}

// ---- (c) The hands' tremble ----
inline constexpr float kStill = 0.4f * steer::kDegree;  // radians a second: slower than this is holding still
inline constexpr float kOpens = 3.0f;                   // the cut-off's rise for each degree a second over that (Hz)
inline constexpr float kSlowest = 0.5f;                 // the cut-off's least (Hz): under it the last of a small move, from one man to the next, creeps in
inline constexpr float kInOver = 0.10f;                 // seconds: taken on and let go of over this
inline constexpr float kGap = 0.10f;                    // a frame longer than this, or none for as long: afresh

// The cut-off while the gun is held on something (Hz). stance: 0 standing, 1 crouched, 2 lying.
inline float CutOff(bool twoHands, int stance, bool resting, float power) {
    float hz = twoHands ? 1.3f : 1.8f;
    hz *= stance == 2 ? 0.65f : stance == 1 ? 0.8f : 1.0f;
    hz *= resting ? 0.65f : 1.0f;
    hz *= std::fmin(std::fmax(std::sqrt(4.0f / std::fmax(power, 1.0f)), 0.6f), 1.3f);
    return std::fmax(hz, kSlowest);
}

struct State {
    static constexpr int kKept = 32;       // (0.2 s at 144 pictures a second)
    steer::Quat was[kKept];                // the gun as the hands had it, the newest at head
    float age[kKept] = {};                 // ... seconds before the newest
    int head = 0, count = 0;
    steer::Quat smooth;                    // the gun steadied
    float weight = 0.0f;
    bool have = false;
    float speed = 0.0f, hz = 0.0f;         // for the log: radians a second as told, the cut-off now
};

// The gun as the hands had it ago seconds before the newest (between the two frames round it; the oldest kept if there's none so old).
inline steer::Quat Was(const State& s, float ago) {
    for (int i = 0; i + 1 < s.count; ++i) {
        const int a = (s.head - i + State::kKept) % State::kKept, b = (a - 1 + State::kKept) % State::kKept;
        if (s.age[b] >= ago) {
            const float span = s.age[b] - s.age[a];
            return steer::Slerp(s.was[a], s.was[b], span > 0.0f ? (ago - s.age[a]) / span : 0.0f);
        }
    }
    return s.was[(s.head - s.count + 1 + State::kKept) % State::kKept];
}
// The angle a turn turns by, told of the smallest too (steer.h's AngleOf goes by the cosine: nothing under 0.03 degrees).
inline float Angle(const steer::Quat& q) {
    return 2.0f * std::atan2(std::sqrt(q.x * q.x + q.y * q.y + q.z * q.z), std::fabs(q.w));
}
// The least of its speeds over 100, 125 and 150 ms.
inline float Speed(const State& s) {
    float least = 1e9f;
    for (const float over : {0.100f, 0.125f, 0.150f})
        least = std::fmin(least, Angle(steer::Mul(s.was[s.head], steer::Conjugate(Was(s, over)))) / over);
    return least;
}

// raw: the gun as the hands hold it (its space -> the room); at: how much an eye is at its scope (0: only what's left of the steadying going out).
// Back: the turn onto that, in the gun's own space (none: the identity).
inline steer::Quat Steady(State& s, const steer::Quat& raw, float dt, float at, float cutOff) {
    const float size = raw.x * raw.x + raw.y * raw.y + raw.z * raw.z + raw.w * raw.w;
    if (!(size > 0.5f && size < 2.0f) || !(dt > 0.0f && dt < kGap)) {  // (a number not finite, a long frame: afresh)
        s = State{};
        return {};
    }
    if (!s.have) {
        s = State{};
        s.smooth = raw;
        s.have = true;
    }
    for (int i = 0; i < State::kKept; ++i)
        s.age[i] += dt;
    s.head = (s.head + 1) % State::kKept;
    s.was[s.head] = raw;
    s.age[s.head] = 0.0f;
    s.count = s.count < State::kKept ? s.count + 1 : State::kKept;
    s.weight += (std::fmin(std::fmax(at, 0.0f), 1.0f) - s.weight) * (1.0f - std::exp(-dt / kInOver));
    if (at <= 0.0f && s.weight < 0.01f) {
        s.weight = 0.0f;
        s.smooth = raw;
        return {};
    }
    s.speed = Speed(s);
    s.hz = cutOff + kOpens * std::fmax(s.speed - kStill, 0.0f) / steer::kDegree;
    s.smooth = steer::Slerp(s.smooth, raw, 1.0f - std::exp(-6.2831853f * s.hz * dt));
    return steer::Slerp(steer::Quat{}, steer::Normalized(steer::Mul(steer::Conjugate(raw), s.smooth)), s.weight);
}

// A turn as rows (3 x 3) to a quaternion.
inline steer::Quat FromRows(const float* m) {
    steer::Quat q;
    const float trace = m[0] + m[4] + m[8];
    if (trace > 0.0f) {
        const float s = std::sqrt(trace + 1.0f) * 2.0f;
        q = {(m[7] - m[5]) / s, (m[2] - m[6]) / s, (m[3] - m[1]) / s, s * 0.25f};
    } else if (m[0] > m[4] && m[0] > m[8]) {
        const float s = std::sqrt(1.0f + m[0] - m[4] - m[8]) * 2.0f;
        q = {s * 0.25f, (m[1] + m[3]) / s, (m[2] + m[6]) / s, (m[7] - m[5]) / s};
    } else if (m[4] > m[8]) {
        const float s = std::sqrt(1.0f + m[4] - m[0] - m[8]) * 2.0f;
        q = {(m[1] + m[3]) / s, s * 0.25f, (m[5] + m[7]) / s, (m[2] - m[6]) / s};
    } else {
        const float s = std::sqrt(1.0f + m[8] - m[0] - m[4]) * 2.0f;
        q = {(m[2] + m[6]) / s, (m[5] + m[7]) / s, s * 0.25f, (m[3] - m[1]) / s};
    }
    return steer::Normalized(q);
}

// ---- (d) The round's own drop ----
// Its fall over the way to what the cross is on, as a slope: the glass looks that much under the sight's line (in the world's down), so the cross stands where
// it lands. speed: the round's as the gun has it (m/s); gravity: its own (its BulletEntityData's, m/s/s, under 0: -9.81 the snipers', -15 the assault
// rifles'); range: metres. 0 with a number no round has.
inline constexpr float kRangeMost = 600.0f, kRangeFirst = 150.0f;  // no ray goes further; till one has come back, and with nothing met: this, or the last known
inline float Lean(float speed, float gravity, float range) {
    if (!(speed > 100.0f && speed < 5000.0f) || !(gravity < -0.5f && gravity > -40.0f) || !(range > 0.0f))
        return 0.0f;
    return -gravity * std::fmin(range, kRangeMost) / (2.0f * speed * speed);
}
inline constexpr float kLeanOver = 0.05f;  // seconds: from a near thing's to a far one's, its time constant (0.09 degrees from 100 m to 300)
inline float StepLean(float lean, float to, float dt) {
    return dt > 0.0f && dt < 1.0f ? to + (lean - to) * std::exp(-dt / kLeanOver) : to;
}
// The sight's line (a unit way in the arms' space, whose y is the world's up) as its glass looks.
inline void LeanLine(float line[3], float lean) {
    if (!(lean > 0.0f))
        return;
    line[1] -= lean;
    const float n = std::sqrt(line[0] * line[0] + line[1] * line[1] + line[2] * line[2]);
    for (int i = 0; i < 3; ++i)
        line[i] /= n;
}
inline std::atomic<float> g_lean{0.0f};  // as it's now (the hands' thread writes it, the lens's draws read it)

// ---- The word ----
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }
inline std::atomic<bool> g_drop{true};  // ... with the round's drop

// "scopeease 0" as before, "scopeease" or "scopeease 1" on, "scopeease 2" on without the round's drop (the glass along the sight's own line); out of the whole text, before the reader's chain sees its lines ("scopeease" holds no other
// word and no other holds it, but its line is blanked all the same). text null (no file): the default.
inline bool WordIn(char* text, bool* drop = nullptr) {
    bool on = kOnByDefault;
    if (drop)
        *drop = true;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        char one[160];
        const size_t keep = n < sizeof(one) - 1 ? n : sizeof(one) - 1;
        std::memcpy(one, line, keep);
        one[keep] = 0;
        const char* at = one + std::strspn(one, " \t");
        if (at == weaponwords::WordAt(one, "scopeease") && *at) {
            int v = 1;
            std::sscanf(at + 9, "%d", &v);
            on = v != 0;
            if (drop)
                *drop = v != 2;
            for (size_t i = 0; i < n; ++i)
                if (line[i] != '\r')
                    line[i] = ' ';
        }
        line = end ? end + 1 : nullptr;
    }
    return on;
}

}  // namespace scopeease
