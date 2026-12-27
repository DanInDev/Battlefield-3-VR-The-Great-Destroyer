// Tossed from one hand and caught with the other (weapon.txt "tosscatch 1"; docs/research/small-fixes.md 8): a loose thing of the player's own in flight
// is taken at once by a hand whose grip closes within kReach of it, in that hand, where the hand is.
//   - A magazine a hand let go of (skin.cpp's loose ones; never one the button threw out, which may be spent), taken as one from the belly is (pouch.h's
//     reach: hands.cpp), with the rounds it had when it was let go of ("magrounds 1"); the flying one is gone. The game is told of it when it's pushed home,
//     as ever. Which hand: with the gun in a hand, the other one (the hand at work), or the gun's own once the gun has changed hands. With the gun in neither
//     (put away, or lying) either hand, so it goes from hand to hand; and a magazine in a hand as the gun leaves the hands stays in that hand
//     instead of being let go of, till it's thrown, put back at the belly, or the gun is back and it's pushed home.
//   - One pulled out of the gun isn't caught by a hand at the belly: that hand wants a fresh one, and gets it.
//   - A grenade with its pin in (grenade.h): let go of at kTossSpeed or more, away from the chest, it flies (the mod's own, drawn whole; the game knows
//     nothing of it: its count is as it was) until a hand catches it or it has fallen kFall below the neck, then it's back at the chest as a slower
//     let-go puts it there at once. With its pin out it's the game's throw, as before: never caught.
// Pure and header only: tools/tosscatchtest.cpp runs it, with grenade.h.
#pragma once

#include <cmath>
#include <cstring>

namespace tosscatch {

constexpr float kReach = 0.12f;       // m from the thing's middle to the hand's
constexpr float kTossSpeed = 0.8f;    // m/s at the let-go: slower isn't a toss
constexpr float kFall = 1.3f;         // m below the neck: past catching (the floor, or near it)
constexpr float kLongest = 3.0f;      // s in the air at most
constexpr float kGravity = -9.81f;
constexpr float kClosedEarly = 0.12f;  // s: a grip closed this short a while before it's there still catches it

struct Toss {
    bool on = false;
    float p[3] = {}, v[3] = {};  // its middle and its speed (the room)
    float before[3] = {};        // its middle the frame before
    float t = 0.0f;              // s since it left the hand
    int from = -1;               // the hand it left
    float closed[2] = {1e9f, 1e9f};  // s since each hand's grip closed (1e9: open, or closed before the toss)
};

inline void Start(Toss& s, const float p[3], const float v[3], int from) {
    s = Toss{};
    s.on = true;
    s.from = from;
    std::memcpy(s.p, p, sizeof(s.p));
    std::memcpy(s.before, p, sizeof(s.before));
    std::memcpy(s.v, v, sizeof(s.v));
}
// A frame on. False: it has fallen past catching (over: not `on` any more).
inline bool Step(Toss& s, float dt, bool body, float neckY) {
    std::memcpy(s.before, s.p, sizeof(s.p));
    s.t += dt;
    for (int i = 0; i < 3; ++i)
        s.p[i] += s.v[i] * dt;
    s.p[1] += 0.5f * kGravity * dt * dt;
    s.v[1] += kGravity * dt;
    const bool flies = s.t < kLongest && std::isfinite(s.p[0] + s.p[1] + s.p[2]) && !(body && s.p[1] < neckY - kFall);
    s.on = flies;
    return flies;
}
// How near a point comes to the way from a to b.
inline float Apart(const float a[3], const float b[3], const float at[3]) {
    float ab[3], ap[3], l = 0, u = 0;
    for (int i = 0; i < 3; ++i)
        ab[i] = b[i] - a[i], ap[i] = at[i] - a[i], l += ab[i] * ab[i], u += ab[i] * ap[i];
    u = l > 1e-12f ? std::fmin(std::fmax(u / l, 0.0f), 1.0f) : 0.0f;
    float d = 0;
    for (int i = 0; i < 3; ++i)
        d += (ap[i] - ab[i] * u) * (ap[i] - ab[i] * u);
    return std::sqrt(d);
}
// Each frame while it flies, each hand: its fresh squeeze, whether its grip is closed, whether it may take, its middle. True: it catches it.
inline bool Catches(Toss& s, int hand, bool fresh, bool closed, bool mayTake, const float at[3], float dt, float* apart) {
    float& since = s.closed[hand == 1 ? 1 : 0];
    since = fresh ? 0.0f : closed ? since + dt : 1e9f;
    const float d = Apart(s.before, s.p, at);
    if (apart)
        *apart = d;
    return mayTake && since <= kClosedEarly && d <= kReach;
}

// The hand the flying magazine is nearer to (apart: each hand's distance from it; kNoHand: that hand isn't there); -1: neither.
constexpr float kNoHand = 1e9f;
inline int Nearer(const float apart[2]) {
    if (apart[0] >= kNoHand && apart[1] >= kNoHand)
        return -1;
    return apart[1] < apart[0] ? 1 : 0;
}
// The nearest magazine in the air within reach of at (loose::Pose's fields): of this kind, not at rest, not in its gun, and a hand's own (byHand(id)). Its id;
// 0 none, and reach as it was; else reach is how far.
template <class P, class ByHand>
inline int NearestMag(const P* poses, int count, int kind, const float middle[3], const float at[3], float& reach, ByHand byHand) {
    int found = 0;
    for (int k = 0; k < count; ++k) {
        const P& p = poses[k];
        if (p.resting || p.inGun || p.kind != kind || !byHand(p.id))
            continue;
        float d = 0.0f;
        for (int i = 0; i < 3; ++i) {
            const float* row = p.bone + i * 4;
            const float off = row[0] * middle[0] + row[1] * middle[1] + row[2] * middle[2] + row[3] - at[i];
            d += off * off;
        }
        d = std::sqrt(d);
        if (d <= reach)
            found = p.id, reach = d;
    }
    return found;
}

}  // namespace tosscatch
