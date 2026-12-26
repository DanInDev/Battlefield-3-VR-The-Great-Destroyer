#pragma once
// A good thumbs up on every hand the player has (2026-12-23): fist closed, thumb off the controller, wherever that hand is empty. The pose is the game's own:
// the pilot's hand as she gives the deck crew her thumbs up in Going Hunting's takeoff (her clip CockpitTakeoff1p, the picture 28 of it), her thumb as it is and
// her four fingers opened by a few degrees where they went 5 to 11 mm into her palm, each character's by his own hand's mesh (thumbsupposes.h, made by
// tools/ant/pilothands.py; docs/research/thumbs-up.md). The left hand's is the right's mirror image.
//
// Here: when it's shown (Step: the controller's own feeling of the thumb, fingerfollow.h's ThumbUp; one that can't feel it: its grip and its trigger held and the
// hand turned thumb up), its way in and out (0.12 s), and its bones onto a posed hand's (Onto, for handpose.cpp). Pure: tools/thumbsuptest.cpp.

#include <cmath>
#include <cstring>

#include "thumbsupposes.h"

namespace thumbsup {

inline constexpr bool kDefault = true;    // weapon.txt "thumbsup" without its line
inline constexpr float kEase = 0.12f;     // seconds in, and out
inline constexpr float kBrushed = 0.10f;  // a thumb back on a button for less than this was only brushing it: the pose stays
inline constexpr float kClosed = 0.8f, kOpened = 0.35f;  // the grip and the trigger: held, let go of
inline constexpr float kTurned = 0.15f;   // a controller that feels no thumb: held up like that this long first
inline constexpr float kUpIn = 0.819f, kUpOut = 0.643f;  // cosines: the thumb's side within 35 degrees of up, till it's 50 off

struct Sense {
    bool free = false;    // that hand has nothing in it, is on nothing and works nothing
    bool feels = false;   // its controller can feel the thumb
    bool up = false;      // ... and it's off everything over a closed fist (fingerfollow::ThumbUp)
    float pull = 0.0f, squeeze = 0.0f;
    float thumb = 0.0f;   // how far up the thumb's side of the hand points (1 straight up, 0 level, less down)
};
struct Hand {
    float share = 0.0f;   // of the way in, even
    float for_ = 0.0f;    // seconds a hand that isn't felt has been held so
    float gone = 0.0f;    // seconds the thumb has been back on something
    bool on = false;
};

// The thumb's side of the hand on a controller's own grip pose (its -z: out of the fist past the thumb), up: from its turn (x y z w).
inline float ThumbSideUp(float x, float y, float z, float w) { return -2.0f * (y * z - w * x); }

// The sign itself, whatever that hand is on: a whole fist, its thumb off everything and up (a controller that feels no thumb: grip and trigger held, the hand turned so).
inline bool Signs(const Sense& s) {
    return s.feels ? s.up && s.thumb > kUpOut : s.pull > kClosed && s.squeeze > kClosed && s.thumb > kUpIn;
}

// One picture. Returns how much of the pose is shown (0 to 1, soft at both ends).
inline float Step(Hand& h, const Sense& s, float seconds) {
    const auto number = [](float v) { return std::isfinite(v) ? v : 0.0f; };
    const float dt = seconds > 0.0f ? (seconds < 0.1f ? seconds : 0.1f) : 0.0f;
    const float pull = number(s.pull), squeeze = number(s.squeeze), up = number(s.thumb);
    const bool fist = pull > (h.on ? kOpened : 0.5f) && squeeze > (h.on ? kOpened : 0.5f);
    bool want = false;
    if (s.feels) {
        h.for_ = 0.0f;
        want = s.up;
        h.gone = want ? 0.0f : h.gone + dt;
        want = want || (h.on && fist && h.gone < kBrushed);
    } else {
        const bool held = h.on ? fist && up > kUpOut : pull > kClosed && squeeze > kClosed && up > kUpIn;
        h.for_ = held ? h.for_ + dt : 0.0f;
        want = held && (h.on || h.for_ >= kTurned);
        h.gone = 0.0f;
    }
    h.on = want && s.free;
    h.share += (h.on ? 1.0f : -1.0f) * dt / kEase;
    h.share = h.share < 0.0f ? 0.0f : h.share > 1.0f ? 1.0f : h.share;
    return h.share * h.share * (3.0f - 2.0f * h.share);
}

namespace detail {
inline void Mul(const float* a, const float* b, float* out) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        out[i * 4 + 3] += a[i * 4 + 3];
    }
}
inline void Undo(const float* m, float* out) {
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = m[j * 4 + i];
        out[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
}
inline void At(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
// a towards b by a share, both turns about (nearly) the joint p: the turn between them about its own axis, the joint straight across.
inline void Toward(const float* a, const float* b, float share, const float* p, float* out) {
    float back[12], d[12], pa[3], pb[3];
    Undo(a, back);
    Mul(b, back, d);  // (b = d a)
    const float c = std::fmin(1.0f, std::fmax(-1.0f, 0.5f * (d[0] + d[5] + d[10] - 1.0f)));
    float x[3] = {d[9] - d[6], d[2] - d[8], d[4] - d[1]};
    const float n = std::sqrt(x[0] * x[0] + x[1] * x[1] + x[2] * x[2]);
    float r[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    if (n > 1e-6f) {  // (never half a turn between two poses of a finger)
        const float angle = std::atan2(0.5f * n, c) * share, co = std::cos(angle), si = std::sin(angle), t = 1.0f - co;
        for (float& v : x)
            v /= n;
        const float turn[9] = {t * x[0] * x[0] + co, t * x[0] * x[1] - si * x[2], t * x[0] * x[2] + si * x[1], t * x[0] * x[1] + si * x[2], t * x[1] * x[1] + co,
                               t * x[1] * x[2] - si * x[0], t * x[0] * x[2] - si * x[1], t * x[1] * x[2] + si * x[0], t * x[2] * x[2] + co};
        for (int i = 0; i < 9; ++i)
            r[i / 3 * 4 + i % 3] = turn[i];
    }
    float at[12];
    std::memcpy(at, a, sizeof(at));
    at[3] = at[7] = at[11] = 0.0f;
    At(a, p, pa), At(b, p, pb);  // (before out is written: it may be a itself)
    Mul(r, at, out);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = pa[i] + (pb[i] - pa[i]) * share - (out[i * 4] * p[0] + out[i * 4 + 1] * p[1] + out[i * 4 + 2] * p[2]);
}
}  // namespace detail

// A posed hand's fingers (the left's layout: each finger's moves after one, two and three joints from the palm, thumb first) onto another pose by a share.
// joint: their joints as posed there; own: the hand's own joints (the palm not widened), which the table is made on. Bend by bend: no bone's length changes.
inline void Onto(float chain[5][3][12], const float joint[5][4][3], const float own[5][4][3], const float (*pose)[3][12], float share) {
    using namespace detail;
    if (!(share > 0.0f))
        return;
    share = share < 1.0f ? share : 1.0f;
    for (int f = 0; f < 5; ++f) {
        float was[3][12], to[3][12];
        std::memcpy(was, chain[f], sizeof(was));
        for (int d = 0; d < 3; ++d) {  // (about where this hand's knuckle is)
            std::memcpy(to[d], pose[f][d], sizeof(to[d]));
            float s[3];
            for (int i = 0; i < 3; ++i)
                s[i] = joint[f][0][i] - own[f][0][i];
            for (int i = 0; i < 3; ++i)
                to[d][i * 4 + 3] += s[i] - (to[d][i * 4] * s[0] + to[d][i * 4 + 1] * s[1] + to[d][i * 4 + 2] * s[2]);
        }
        for (int d = 0; d < 3; ++d) {
            float a[12], b[12], m[12], back[12];
            if (d == 0) {
                std::memcpy(a, was[0], sizeof(a)), std::memcpy(b, to[0], sizeof(b));
            } else {
                Undo(was[d - 1], back), Mul(back, was[d], a);
                Undo(to[d - 1], back), Mul(back, to[d], b);
            }
            Toward(a, b, share, joint[f][d], m);
            if (d == 0)
                std::memcpy(chain[f][0], m, sizeof(m));
            else
                Mul(chain[f][d - 1], m, chain[f][d]);
        }
    }
}

inline void Onto(float chain[5][3][12], const float joint[5][4][3], const float own[5][4][3], int who, float share) {
    Onto(chain, joint, own, kPose[who >= 0 && who < kWho ? who : kMarine], share);
}

}  // namespace thumbsup
