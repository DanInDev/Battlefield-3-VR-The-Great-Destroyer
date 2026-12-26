#pragma once
// A grenade by hand, from the swing to the bang (2026-12-23): the let-go at the swing's peak, its power a curve, and one body drawn the whole way.
// Pure: no game calls and no logs. grenade.h takes the let-go and the power from here, grenades.cpp the one body (with grenadereal.h, which finds the
// game's own grenade); tools/grenadeflighttest.cpp runs all of it. grenades.txt "peak 0", "curve 0", "oneflight 0": each as before it, on with no line.
//
// 1. THE LET-GO. Every one of the 23 throws in the logs of 2026-12-22 had its fastest 80 ms end in the very frame the grip opened: the fingers open while
//    the hand is still speeding up, so the throw went at less than the swing had, and at a direction the swing hadn't come round to. Now:
//      - a hand still speeding up as its fingers open keeps the grenade till the swing's peak is past, kAfter at the most (Rises);
//      - the fastest window within kBefore before the opening and up to the let-go is the throw's (Best): fingers opening late lose nothing either;
//      - never backwards: of a hand that swung back and then forward in that time, the forward one counts (the way the head looks); one going back as its
//        fingers slip open is waited for as long;
//      - a hand at rest, or slowing, lets go at once, as before: a drop stays a drop.
// 2. THE POWER. One factor for every throw made either the lobs too strong or the full throws short. His own throws of that evening, by the hand's
//    speed as it was measured then: 3.38-3.86 m/s at 22.6-25 m/s he liked; 2.40-2.65 m/s came out at 16.0-17.7 and were wanted at 10 or 11. The curve
//    (Power) goes through both and is smooth between; at most kMost. It's asked with the swing's peak, always: one swing is one throw, whether the fingers
//    open early in it or late. The evening's speeds were measured before the peak (the fastest 80 ms ended as the fingers opened): the curve's own
//    numbers are those times what the peak has over that (kFullOver, kLobOver).
// 3. ONE BODY. The mod's own body leaves the hand at once; the game's own grenade comes 0.32 to 0.36 s later, and till now took over there with a jump.
//    Now the game's is measured each frame beside ours (grenadereal.h) and ours is led onto it (Tether): never by more than kLead of its speed, so
//    neither its step nor its way changes by a tenth; ours is what's seen till the game's goes off, the game's own mesh left out by its own hide time.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

namespace grenadeflight {

constexpr bool kOnForEveryone = true;  // peak, curve and oneflight with no line in grenades.txt (a repair)

namespace fdetail {
inline float Dot(const float a[3], const float b[3]) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline float Length(const float a[3]) { return std::sqrt(Dot(a, a)); }
inline bool Finite(const float a[3]) { return std::isfinite(a[0]) && std::isfinite(a[1]) && std::isfinite(a[2]); }
inline float Smooth(float u) {
    u = u < 0.0f ? 0.0f : u > 1.0f ? 1.0f : u;
    return u * u * (3.0f - 2.0f * u);
}
}  // namespace fdetail

// ---------------------------------------------------------------- 1. the let-go

constexpr float kBefore = 0.12f, kAfter = 0.12f;  // s round the fingers' opening
constexpr float kShort = 0.025f;                  // s: the hand's speed now is the mean over this long
constexpr float kRisesOver = 0.04f;               // s: ... against as long ago as this
constexpr float kRises = 1.03f;                   // that much faster than then: still speeding up (past a swing's peak it's under it within a frame or two)
constexpr float kRisingLeast = 1.0f;              // m/s: slower, it's no swing: let go at once
constexpr float kTurnsOver = 0.12f;               // m/s gained forward over kRisesOver: a wind-up coming round
constexpr float kForwardLeast = 1.0f;             // m/s: a forward swing this fast counts before a faster one back
// A hand still speeding up as it lets go, slower than a throw: a soft toss, whole from kTossTo. Shares of grenades.txt's "throwspeed" (1.8 m/s: 1.0, 1.35).
constexpr float kTossFrom = 0.55f, kTossTo = 0.75f;
constexpr float kThrowSpeed = 1.8f;

struct Pick {
    bool ok = false;
    float v[3] = {};
    float speed = 0.0f;
    float ends = 0.0f;  // s: its window's end from the opening, + after it
};

// get(k): the sample k back from the newest (t, point[3], velocity[3], sensed: grenade.h's Sample). The hand's velocity at one: its sensors', or with none
// at all in the ring's last (anySensed false) the step from the place before it.
template <class Get>
bool VelocityAt(const Get& get, int count, int k, bool anySensed, float v[3]) {
    const auto& e = get(k);
    if (anySensed) {
        if (!e.sensed || !fdetail::Finite(e.velocity))
            return false;
        std::memcpy(v, e.velocity, 3 * sizeof(float));
        return true;
    }
    if (k + 1 >= count)
        return false;
    const auto& b = get(k + 1);
    const float dt = e.t - b.t;
    if (!(dt > 1e-3f) || !fdetail::Finite(e.point) || !fdetail::Finite(b.point))
        return false;
    for (int i = 0; i < 3; ++i)
        v[i] = (e.point[i] - b.point[i]) / dt;
    return true;
}
template <class Get>
bool AnySensed(const Get& get, int count, float from) {
    for (int k = 0; k < count && get(k).t >= from - 1e-4f; ++k)
        if (get(k).sensed)
            return true;
    return false;
}
// The mean velocity over window ending at sample k. False: none to go by.
template <class Get>
bool Mean(const Get& get, int count, int k, float window, bool anySensed, float v[3]) {
    const float end = get(k).t;
    int used = 0;
    v[0] = v[1] = v[2] = 0.0f;
    for (int j = k; j < count && end - get(j).t <= window + 1e-4f; ++j) {
        float one[3];
        if (!VelocityAt(get, count, j, anySensed, one))
            continue;
        for (int i = 0; i < 3; ++i)
            v[i] += one[i];
        ++used;
    }
    for (int i = 0; i < 3 && used; ++i)
        v[i] /= static_cast<float>(used);
    return used > 0;
}

// The hand now: still speeding up (its throw's peak not come), or on its way back and slowing (forward: the way the head looks, level, unit; null not
// known): the let-go waits. kNow: let go.
enum class Wait { kNow, kRising, kBack };
template <class Get>
Wait Waits(const Get& get, int count, float openAt, float now, const float* forward) {
    if (count < 3 || now - openAt >= kAfter - 1e-4f)
        return Wait::kNow;
    const bool sensed = AnySensed(get, count, now - 0.2f);
    float v[3], was[3];
    int then = -1;
    for (int k = 1; k < count; ++k)
        if (get(0).t - get(k).t >= kRisesOver - 1e-4f) {
            then = k;
            break;
        }
    if (then < 0 || get(0).t - get(then).t > 0.12f || !Mean(get, count, 0, kShort, sensed, v) || !Mean(get, count, then, kShort, sensed, was))
        return Wait::kNow;
    const float speed = fdetail::Length(v), before = fdetail::Length(was);
    if (forward) {
        const float ahead = fdetail::Dot(v, forward), gains = ahead - fdetail::Dot(was, forward);
        float back = 0.0f;  // (the fastest it went back in the last fifth of a second)
        for (int k = 0; k < count && get(0).t - get(k).t <= 0.2f; ++k)
            if (float one[3]; VelocityAt(get, count, k, sensed, one))
                back = std::max(back, -fdetail::Dot(one, forward));
        if (back > kRisingLeast && ahead < kRisingLeast) {
            if (gains > kTurnsOver)
                return Wait::kBack;  // (a wind-up slowing, turning round, or just come forward: its throw is still to come)
            if (ahead < -0.5f * speed)
                return Wait::kNow;   // (a throw back over the shoulder, still speeding up, goes as it is)
        }
    }
    return speed >= kRisingLeast && speed >= kRises * before ? Wait::kRising : Wait::kNow;
}

// The throw's own window: the fastest mean over window ending from kBefore before the opening to the newest sample; a forward one of kForwardLeast before a
// faster one back.
template <class Get>
Pick Best(const Get& get, int count, float openAt, float window, const float* forward) {
    Pick any, ahead;
    if (count <= 0)
        return any;
    const bool sensed = AnySensed(get, count, openAt - kBefore);
    // (Twice: a hand just come round from its wind-up has no whole window forward yet, but a short one.)
    for (int pass = 0; pass < 2 && !(pass && (!forward || !any.ok || fdetail::Dot(any.v, forward) >= 0.0f)); ++pass) {
        for (int k = 0; k < count; ++k) {
            const float end = get(k).t;
            if (openAt - end > kBefore + 1e-4f)
                break;
            float v[3];
            if (!Mean(get, count, k, pass ? kShort : window, sensed, v))
                continue;
            const float speed = fdetail::Length(v);
            if (!std::isfinite(speed))
                continue;
            const auto take = [&](Pick& p) {
                if (p.ok && speed <= p.speed)
                    return;
                p.ok = true, p.speed = speed, p.ends = end - openAt;
                std::memcpy(p.v, v, sizeof(v));
            };
            if (!pass)
                take(any);
            if (forward && fdetail::Dot(v, forward) > -0.17f * speed)
                take(ahead);
        }
    }
    return ahead.ok && ahead.speed >= kForwardLeast && ahead.speed >= 0.4f * any.speed ? ahead : any;
}

// ---------------------------------------------------------------- 2. the power

// The peak's speed over the same swing's as it was measured that evening, the fingers opening some 20 ms before it: a full throw's short swing, a lob's long
// one. Estimates, from no recorded swing: each throw's line gives both speeds, and the hand's round it (Trace), for the measured ones.
constexpr float kFullOver = 1.20f, kLobOver = 1.09f;
constexpr float kLobTimes = 4.17f / kLobOver, kFullTimes = 6.67f / kFullOver;  // the peak's speed times this: a lob's, a full throw's (4 over 0.6, as his file had it)
constexpr float kLobTo = 2.60f * kLobOver, kFullFrom = 3.40f * kFullOver;      // m/s of the peak's
constexpr float kMost = 25.0f;                                                 // m/s
// The grenade's speed for a swing's peak of x. thrown false: a drop, as slow as the hand. throwSpeed: grenades.txt's.
inline float Power(float x, bool thrown = true, float throwSpeed = kThrowSpeed) {
    if (!std::isfinite(x) || x <= 0.0f)
        return 0.0f;
    if (!thrown)
        return x < kMost ? x : kMost;
    const float full = kLobTimes + (kFullTimes - kLobTimes) * fdetail::Smooth((x - kLobTo) / (kFullFrom - kLobTo));
    const float from = kTossFrom * throwSpeed, to = kTossTo * throwSpeed;
    const float times = 1.0f + (full - 1.0f) * (to > from ? fdetail::Smooth((x - from) / (to - from)) : 1.0f);
    return std::min(x * times, kMost);
}

// ---------------------------------------------------------------- the hand round a let-go, for the log

// Each hand's speed every frame, and once kAfterSaid past a let-go its line: how fast before and after the opening, and how far off the throw's way.
struct Trace {
    static constexpr int kKept = 128;
    static constexpr float kAfterSaid = 0.20f, kBeforeSaid = 0.12f;
    struct At {
        float t = -1e9f, v[3] = {};
    };
    At ring[2][kKept];
    int next[2] = {};
    float clock = 0.0f;
    int side = -1;  // a let-go waiting for its line
    float openAt = 0.0f, letAt = 0.0f, way[3] = {};
    void Tick(float dt) { clock += std::isfinite(dt) && dt > 0.0f ? std::min(dt, 0.1f) : 0.0f; }
    void Add(int hand, const float v[3]) {
        At& a = ring[hand][next[hand]];
        a.t = clock;
        std::memcpy(a.v, v, sizeof(a.v));
        next[hand] = (next[hand] + 1) % kKept;
    }
    void LetGo(int hand, float sinceOpen, const float v[3]) {
        side = hand == 1 ? 1 : 0;
        openAt = clock - sinceOpen, letAt = clock;
        const float l = fdetail::Length(v);
        for (int i = 0; i < 3; ++i)
            way[i] = l > 1e-4f ? v[i] / l : 0.0f;
    }
    // True once, with the line: ms from the opening : m/s : degrees off the throw's way.
    bool Line(char* out, size_t size) {
        if (side < 0 || clock - letAt < kAfterSaid)
            return false;
        size_t n = 0;
        out[0] = 0;
        float last = -1e9f;
        for (int k = 0; k < kKept; ++k) {
            const At& a = ring[side][(next[side] + k) % kKept];
            const float t = a.t - openAt;
            if (t < -kBeforeSaid - 1e-4f || a.t > letAt + kAfterSaid + 1e-4f || a.t - last < 0.005f)
                continue;
            last = a.t;
            const float l = fdetail::Length(a.v), c = l > 0.05f ? fdetail::Dot(a.v, way) / l : 1.0f;
            const int put = std::snprintf(out + n, size - n, "%s%d:%.2f:%d", n ? " " : "", static_cast<int>(std::lround(t * 1000.0f)), l,
                                          static_cast<int>(std::lround(std::acos(c < -1.0f ? -1.0f : c > 1.0f ? 1.0f : c) * 57.29578f)));
            if (put <= 0 || n + static_cast<size_t>(put) >= size)
                break;
            n += static_cast<size_t>(put);
        }
        side = -1;
        return n > 0;
    }
};

// ---------------------------------------------------------------- 3. the one body

constexpr float kPull = 12.0f;        // 1/s: how fast ours comes onto the game's own: 95 % of the way in 0.4 s, for a gap its limit allows that
constexpr float kLead = 0.08f;        // of its speed, at most: how fast it may be led off its own flight (its step and its way each under a tenth off)
constexpr float kLeadLeast = 0.5f;    // m/s: ... and this much more as it comes to lie, from kSlow down
constexpr float kSlow = 2.0f;         // m/s
constexpr float kCatchUp = 4.0f;      // 1/s of the gap: ... once ours had to take the game's own way anew (it missed a bounce: up to a metre or two behind)
constexpr float kLeadIn = 0.08f;      // s its lead takes to come up to its most: no knock where the game's own is first seen
constexpr float kOtherWay = 0.16f;    // s the two may fly different ways (one has bounced, the other not yet) before ours takes the game's own way
constexpr float kLost = 8.0f;         // m apart: not this grenade, or not this flight any more: the game's own shown again
constexpr float kLies = 0.3f;         // m/s: the game's own lying

struct Tether {
    bool on = false;
    float rate[3] = {};       // m/s: how ours is being led
    float t = 0.0f;           // s since the game's own was first seen
    float otherFor = 0.0f;
    bool turned = false;
    // The game's own last places, for its speed (its own data's isn't read: the measured is what's seen).
    static constexpr int kPlaces = 16;
    float at[kPlaces][3] = {}, when[kPlaces] = {};
    int count = 0;
    float gapNow = 0.0f, gapMost = 0.0f;
    float speed[3] = {};
    bool speedKnown = false;
};
struct Led {
    float move[3] = {};       // m: ours moved on by this now, over its own flight
    bool turn = false;        // ours takes this speed from where it is now (it flew on where the game's bounced, or the other way)
    float speed[3] = {};      // m/s, the world
    bool rests = false;       // ... lying there
    bool lost = false;        // too far apart
};
// A frame: ours at place, flying at speed; the game's own at real now (as it was read this frame), dt since the last.
inline Led StepTether(Tether& e, float dt, const float place[3], const float speed[3], const float real[3]) {
    Led out;
    dt = std::isfinite(dt) ? std::clamp(dt, 0.0f, 0.1f) : 0.0f;
    if (!fdetail::Finite(place) || !fdetail::Finite(speed) || !fdetail::Finite(real))
        return out;
    e.t = e.on ? e.t + dt : 0.0f;
    e.on = true;
    // Its speed: over its last 60 ms at least.
    const int slot = e.count % Tether::kPlaces;
    std::memcpy(e.at[slot], real, 3 * sizeof(float));
    e.when[slot] = e.t;
    ++e.count;
    e.speedKnown = false;
    for (int k = 1; k < std::min(e.count, Tether::kPlaces); ++k) {
        const int b = (e.count - 1 - k) % Tether::kPlaces;
        const float over = e.t - e.when[b];
        if (over < 0.06f)
            continue;
        for (int i = 0; i < 3; ++i)
            e.speed[i] = (real[i] - e.at[b][i]) / over;
        e.speedKnown = over < 0.2f;
        break;
    }
    float gap[3];
    for (int i = 0; i < 3; ++i)
        gap[i] = real[i] - place[i];
    e.gapNow = fdetail::Length(gap);
    e.gapMost = std::max(e.gapMost, e.gapNow);
    if (e.gapNow > kLost) {
        out.lost = true;
        return out;
    }
    // Another way than ours for longer than one of them is late at a bounce: ours takes it, from where it is.
    const float mine = fdetail::Length(speed);
    if (e.speedKnown) {
        const float d[3] = {e.speed[0] - speed[0], e.speed[1] - speed[1], e.speed[2] - speed[2]};
        const float now = fdetail::Length(e.speed);
        e.otherFor = fdetail::Length(d) > std::max(1.5f, 0.35f * std::max(mine, now)) ? e.otherFor + dt : 0.0f;
        if (e.otherFor > kOtherWay) {
            e.otherFor = 0.0f;
            out.turn = e.turned = true;
            out.rests = now < kLies;
            for (int i = 0; i < 3; ++i)
                out.speed[i] = out.rests ? 0.0f : e.speed[i];
        }
    }
    const float most = std::max(kLead * mine + kLeadLeast * (1.0f - fdetail::Smooth(mine / kSlow)), e.turned ? kCatchUp * e.gapNow : 0.0f), pull = most / kLeadIn;
    const int steps = std::max(1, static_cast<int>(std::ceil(dt * 144.0f)));
    const float h = dt / static_cast<float>(steps);
    for (int s = 0; s < steps; ++s) {
        float a[3];
        for (int i = 0; i < 3; ++i)
            a[i] = kPull * kPull * (gap[i] - out.move[i]) - 2.0f * kPull * e.rate[i];
        const float l = fdetail::Length(a), k = l > pull ? pull / l : 1.0f;
        for (int i = 0; i < 3; ++i)
            e.rate[i] += a[i] * k * h;
        const float r = fdetail::Length(e.rate), c = r > most ? most / r : 1.0f;
        for (int i = 0; i < 3; ++i) {
            e.rate[i] *= c;
            out.move[i] += e.rate[i] * h;
        }
    }
    return out;
}

// When ours goes and the game's own shows: grenades.cpp's word on the game's hide time (ProjectileEntityData's InitMeshHideTime, copied into the entity as it's
// made, counted down by it, its mesh not drawn till it's 0).
constexpr float kHideAtKey = 0.60f;     // s: written for the throw: the game's own made with it, unseen from its first frame
constexpr float kHideKept = 0.35f;      // s: kept up in the game's own while ours is drawn; ours gone for any reason, the game's shows by itself after it
constexpr float kFindWithin = 0.20f;    // s after the count goes down: not found by then, ours flies on till the game's shows by its written time
constexpr float kNearAtFirst = 5.0f;    // m from ours as it's first seen
constexpr float kLongest = 8.0f;        // s: ours never longer (the M67's fuse is 3.6 s)

// A magnified sight's own picture (scopeview.h) has nothing of the mod's in it, so not ours: looked through while ours flies, the game's own is given back,
// seen in the eyes and in the glass alike. Not before ours has come onto it (kOnIt), or has had kGivenAnyway for that; ours is drawn kBothFor frames more,
// on it, so there's never a picture with none.
constexpr float kOnIt = 0.03f, kGivenAnyway = 1.0f;  // m, s
constexpr int kBothFor = 2;
inline bool GivesToSight(const Tether& e, bool lookedThrough) { return lookedThrough && e.on && (e.gapNow < kOnIt || e.t > kGivenAnyway); }

}  // namespace grenadeflight
