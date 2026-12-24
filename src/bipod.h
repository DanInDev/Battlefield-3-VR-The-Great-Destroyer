#pragma once
// A bipod by hand (#78, #75; together mode): its legs swung out and in by a hand, and the gun resting on them on a real surface (the ground, a wall, a
// car's bonnet). Pure: no game calls and no logs. hands_bipod.inl feeds it, skin_bipod.inl draws it, bipodtest runs it.
//
// The legs: a free hand pinches them (its trigger, within kReach of them) and swings them about their hinge, folded forward under the barrel to straight
// down; let go of on the way they snap to the nearer end, as the real ones' detents have it.
//
// The rest: with the legs out and the gun roughly level, their feet meeting a surface plant it. Planted, the hinge stands a leg's length over the feet and
// the gun turns about it: the trigger hand's place alone points it (hands.cpp steers the gun by the line from that hand to the hinge, as by a hand on the
// handguard), so the stock moved down raises the muzzle. The feet slide with the hands along the surface once these pull or push more than kGrip. Lifted off
// by the hands (Lift), or slid over an edge, it's in the hands again.

#include <cmath>
#include <cstring>

namespace bipod {

inline constexpr float kReach = 0.09f;       // m from the legs' line a pinch takes them
inline constexpr float kNear = 0.35f;
inline constexpr float kPinch = 0.6f, kOpen = 0.4f;
inline constexpr float kSnap = 9.0f;         // of the whole swing a second, let go of
inline constexpr float kOut = 0.97f;         // out far enough to stand on
inline constexpr float kTouch = 0.012f;      // m the feet may be over the surface and stand on it
inline constexpr float kLiftTwo = 0.05f;     // m the hands have to raise the hinge to lift it off: two hands on the gun ...
inline constexpr float kLiftOne = 0.10f;     // ... one hand, whose wrist alone says where the front is
inline constexpr float kGrip = 0.02f;        // m the hands may be off the gun's own length before the feet slide
inline constexpr float kEdge = 0.10f;        // m the surface may rise or fall under sliding feet
inline constexpr float kLevel = 0.64f;       // the gun's up against the world's (50 degrees)
inline constexpr float kFlat = 0.64f;        // the surface's normal against the world's up
inline constexpr float kEase = 0.06f;        // s: Rest::weight
inline constexpr float kKick = 0.2f;         // the kick left with it planted (the game's own supported state: its GunSwayModifier's recoil 0.2)

struct Gun {              // on the gun's frame (x to its left, y up, z to the muzzle; m)
    float hinge[3] = {};  // the middle of the legs' hinge
    float folded[3] = {}, out[3] = {};  // the middle of the feet, folded and out
};
struct Hand {
    bool may = false;     // seen and free
    float at[3] = {};     // its fist's middle on the gun's frame
    float trigger = 0.0f;
};
struct Legs {
    float out = 0.0f;     // 0 folded .. 1 out
    int side = -1;        // the hand on them, -1 none
    float off = 0.0f;     // that hand's own angle less the legs' as it took them
    bool known = false;   // off read (taken at the hinge itself it can't be told till the hand is off it)
    float end = 0.0f;     // the end they last came to ...
    bool left = false;    // ... and whether they've been well off it since (a hand trembling against the stop reaches it once)
    float to = 0.0f;      // where they snap to, let go of
    bool open[2] = {false, false};  // each trigger opened since it last pinched (a trigger already pulled takes nothing)
};
struct LegsOut {
    int taken = -1;       // the hand that closed on them this frame
    int missed = -1;      // a free hand that pinched out of their reach (within kNear), and by how much
    float by = 0.0f;
    bool letGo = false, stopped = false;  // let go of; come to one of their ends
};

inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }

inline float LegLength(const Gun& g) {
    const float d[3] = {g.out[0] - g.hinge[0], g.out[1] - g.hinge[1], g.out[2] - g.hinge[2]};
    return Length(d);
}
// How far round the swing a point is: 0 where the legs are folded, 1 out; outside of both past them. False: too near the hinge to tell.
inline bool SwingOf(const Gun& g, const float* at, float* swing) {
    float a[3], b[3], v[3];
    for (int i = 0; i < 3; ++i)
        a[i] = g.folded[i] - g.hinge[i], b[i] = g.out[i] - g.hinge[i], v[i] = at[i] - g.hinge[i];
    const float la = Length(a), lb = Length(b);
    if (!(la > 0.01f) || !(lb > 0.01f))
        return false;
    for (int i = 0; i < 3; ++i)
        a[i] /= la, b[i] /= lb;
    const float c = Dot(a, b), s = std::sqrt(std::fmax(1.0f - c * c, 0.0f));
    if (s < 0.05f)
        return false;
    float across[3];
    for (int i = 0; i < 3; ++i)
        across[i] = (b[i] - c * a[i]) / s;
    const float x = Dot(v, a), y = Dot(v, across);
    if (x * x + y * y < 0.03f * 0.03f)
        return false;
    *swing = std::atan2(y, x) / std::atan2(s, c);
    return true;
}
// The feet's middle with the legs that far out.
inline void FeetAt(const Gun& g, float out, float* feet) {
    float a[3], b[3];
    for (int i = 0; i < 3; ++i)
        a[i] = g.folded[i] - g.hinge[i], b[i] = g.out[i] - g.hinge[i];
    const float la = Length(a), lb = Length(b), c = la > 0.0f && lb > 0.0f ? Dot(a, b) / (la * lb) : 1.0f;
    const float whole = std::acos(c > 1.0f ? 1.0f : c < -1.0f ? -1.0f : c), s = std::sin(whole);
    const float ka = s > 0.01f ? std::sin((1.0f - out) * whole) / s : 1.0f - out, kb = s > 0.01f ? std::sin(out * whole) / s : out;
    for (int i = 0; i < 3; ++i)
        feet[i] = g.hinge[i] + a[i] * ka + b[i] * kb;
}
inline float FromLegs(const Gun& g, float out, const float* at) {
    float feet[3], d[3], v[3];
    FeetAt(g, out, feet);
    for (int i = 0; i < 3; ++i)
        d[i] = feet[i] - g.hinge[i], v[i] = at[i] - g.hinge[i];
    const float along = std::fmin(std::fmax(Dot(v, d) / std::fmax(Dot(d, d), 1e-6f), 0.0f), 1.0f);
    for (int i = 0; i < 3; ++i)
        v[i] -= along * d[i];
    return Length(v);
}

inline LegsOut StepLegs(const Gun& g, const Hand* hands, float dt, Legs& s) {
    LegsOut r;
    if (s.side >= 0 && (!hands[s.side].may || hands[s.side].trigger < kOpen)) {
        s.side = -1;
        s.to = s.out >= 0.5f ? 1.0f : 0.0f;
        r.letGo = true;
    }
    for (int h = 0; h < 2; ++h) {
        if (hands[h].trigger < kOpen) {
            s.open[h] = true;
        } else if (hands[h].trigger > kPinch) {
            float at = 0.0f;
            const float away = hands[h].may ? FromLegs(g, s.out, hands[h].at) : 1e9f;
            if (s.side < 0 && s.open[h] && away < kReach) {
                s.side = h;
                s.known = SwingOf(g, hands[h].at, &at);
                s.off = at - s.out;
                r.taken = h;
            } else if (s.side < 0 && s.open[h] && away < kNear) {
                r.missed = h;
                r.by = away;
            }
            s.open[h] = false;
        }
    }
    const float was = s.out;
    if (s.side >= 0) {
        if (float at = 0.0f; !SwingOf(g, hands[s.side].at, &at)) {
        } else if (!s.known) {
            s.known = true;
            s.off = at - s.out;
        } else {
            s.out = std::fmin(std::fmax(at - s.off, 0.0f), 1.0f);
        }
    } else if (s.out != s.to) {
        const float step = kSnap * dt;
        s.out = s.out < s.to ? std::fmin(s.out + step, s.to) : std::fmax(s.out - step, s.to);
    }
    s.left = s.left || std::fabs(s.out - s.end) > 0.1f;
    if (was != s.out && (s.out == 0.0f || s.out == 1.0f) && s.left) {
        r.stopped = true;
        s.end = s.out;
        s.left = false;
    }
    return r;
}

struct RestIn {           // the world's own metres, y up
    bool may = false;     // the legs out, the gun held by its pistol grip, no scripted moment
    bool two = false;     // a hand on its front too
    float level = 1.0f;   // the gun's up against the world's
    float hinge[3] = {};  // the hinge as the hands alone hold the gun
    float hand[3] = {};   // the trigger hand's own place on it (its anchor)
    float arm = 0.0f;     // the anchor to the hinge on the gun
    float leg = 0.0f;     // LegLength
    bool cast = false;    // a ray down through the hinge's column came back this frame
    bool hit = false;
    float point[3] = {};  // where
    float normalY = 0.0f;
    float dt = 0.0f;
};
struct Rest {
    bool on = false;
    float feet[3] = {};   // where they stand
    float weight = 0.0f;  // 0-1, eased: how much of the kick it takes
};
struct RestOut {
    bool planted = false, lifted = false;
    const char* why = nullptr;  // lifted: by what
};

inline void HingeOver(const Rest& s, float leg, float* hinge) {
    hinge[0] = s.feet[0], hinge[1] = s.feet[1] + leg, hinge[2] = s.feet[2];
}
inline RestOut StepRest(const RestIn& in, Rest& s) {
    RestOut r;
    const bool floor = in.cast && in.hit && in.normalY >= kFlat;
    if (s.on) {
        float hinge[3];
        HingeOver(s, in.leg, hinge);
        const bool lost = in.cast && (!floor || std::fabs(in.point[1] - s.feet[1]) > kEdge);
        r.why = !in.may ? "folded, let go of or a scripted moment" : in.level < kLevel ? "the gun tipped over" : lost ? "over an edge"
              : in.hinge[1] - hinge[1] > (in.two ? kLiftTwo : kLiftOne) ? "lifted off" : nullptr;
        if (r.why) {
            s.on = false;
            r.lifted = true;
        } else {
            if (floor)
                s.feet[1] = in.point[1];
            // The feet slide where the hands take them, along the ground from the trigger hand.
            HingeOver(s, in.leg, hinge);
            const float v[3] = {hinge[0] - in.hand[0], hinge[1] - in.hand[1], hinge[2] - in.hand[2]};
            const float flat = std::sqrt(v[0] * v[0] + v[2] * v[2]), off = Length(v) - in.arm;
            if (std::fabs(off) > kGrip && flat > 0.05f) {
                const float want = in.arm + std::copysign(kGrip, off), level = want * want - v[1] * v[1];
                const float to = level > 0.0025f ? std::sqrt(level) : 0.05f;
                s.feet[0] = in.hand[0] + v[0] * to / flat;
                s.feet[2] = in.hand[2] + v[2] * to / flat;
            }
        }
    } else if (in.may && in.level >= kLevel && floor && in.hinge[1] - in.point[1] <= in.leg + kTouch) {
        s.on = true;
        std::memcpy(s.feet, in.point, sizeof(s.feet));
        r.planted = true;
    }
    const float k = 1.0f - std::exp(-std::fmax(in.dt, 0.0f) / kEase);
    s.weight += ((s.on ? 1.0f : 0.0f) - s.weight) * k;
    if (s.weight < 0.002f && !s.on)
        s.weight = 0.0f;
    return r;
}
// What's left of the gun's kick.
inline float KickOf(const Rest& s) {
    return 1.0f - (1.0f - kKick) * s.weight;
}

}  // namespace bipod
