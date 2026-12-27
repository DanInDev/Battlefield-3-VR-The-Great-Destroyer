#pragma once
// The small things the game moves (a camera on its tripod, a chair: its "bangers"), pushed by a hand and carried by its grip (weapon.txt "loosegrab 1";
// docs/research/loosegrab.md 3). The one the physics really moves is the server's; the client's, the one that's drawn and that a hand's rays meet, only follows
// it. So a hand's push goes to the server's one, on the server's thread, through the game's own three ways of moving such a thing: a knock at a point (what a
// bullet does to it, 005C5850), a speed (005C5A20) and a turning (005C5AA0). It's never put anywhere: walls, the floor and its own weight stay the game's.
//
// Pure, header only: what's read, by the caller's reader; the sums; what's asked from the frame's thread. src/loosepushrun.cpp calls, tools/loosepushtest.cpp
// tests it. Every address is the original build's; gamebuild1210_loosepush.h has the 2026-12-10 update's.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "loosethings.h"

namespace loosepush {

// ---------------------------------------------------------------- the game's ----------------------------------------------------------------
struct Addr {
    uint32_t serverThing = 0x020DA480, clientThing = 0x02143810;  // ServerBangerEntity, ClientBangerEntity
    uint32_t physics = 0x020841B8;                                // DynamicPhysicsEntity, the server's and the client's alike
    uint32_t serverWorld = 0x0236B60C, serverWorldVt = 0x020D60A8;
    uint32_t knock = 0x005C5850, speed = 0x005C5A20, turning = 0x005C5AA0;
    uint32_t hit = 0x00A43620;                                    // the server's thing's own way to be hit (its slot 51): it calls knock
};
struct CodeRow {
    uint32_t at, size;
    uint64_t fnv;
    const char* what;
};
constexpr CodeRow kCode[] = {
    {0x005C5850, 101, 0xA827DAF110DB6986ull, "a knock at a point of a thing"},
    {0x005C5A20, 124, 0xA0A27106B9EDE4E2ull, "a thing's speed"},
    {0x005C5AA0, 124, 0xBAC484B212A713A6ull, "a thing's turning"},
    {0x015828C0, 111, 0x55CCB8ED291009A3ull, "a body woken"},
    {0x0159EBA0, 105, 0x34BD642DFF85E0A2ull, "its island put among those awake"},
    {0x015837D0, 86, 0x18E4CDBBF66FA829ull, "its resting count begun again"},
    {0x00A43620, 68, 0x9CF09714880BB4D0ull, "a bullet's push of a thing"},
};
struct Table {
    const CodeRow* code;
    int codes;
};
inline Table GameTable() { return {kCode, static_cast<int>(sizeof(kCode) / sizeof(kCode[0]))}; }
inline constexpr int kHitSlot = 51;

// The two classes' (server +0xA0, client +0xB0: its physics entity). A physics entity: +0x30 whose it is, +0x60 and +0x70 its box, +0xA0 its body, +0xC8 how
// many hinges and the like hold it. A body (Havok's): +0x8 the world it's in, +0xE0 its motion (first its own functions), +0xE8 how it's moved, +0xF0 its place,
// +0x170 its weight's middle, +0x1A0 one over its three inertias and its weight, +0x1B0 its speed, +0x1C0 its turning.
inline constexpr uint32_t kServerPhysics = 0xA0, kClientPhysics = 0xB0, kOwner = 0x30, kBox = 0x60, kBody = 0xA0, kHinges = 0xC8;
inline constexpr uint32_t kBodyWorld = 0x8, kMotion = 0xE0, kWay = 0xE8, kPlace = 0xF0, kMiddle = 0x170, kLight = 0x1A0, kSpeed = 0x1B0, kTurning = 0x1C0;
inline constexpr uint32_t kMotionSpeed = 0x40, kMotionTurning = 0x44, kMotionKnock = 0x50;
// A world's lists of its things by class (as the dropped guns' and the sub-levels' are walked: pickups.cpp, levelfix.h).
inline constexpr uint32_t kWorldLists = 0x820, kWorldListsEnd = 0x824, kWorldFirstClass = 0x834, kClassId = 0x14, kSegmentNext = 0x18;
inline constexpr int kMostSegments = 64, kMostEntities = 4096;
inline constexpr uint32_t kImageFrom = 0x00401000, kImageTo = 0x02400000;

inline uint64_t Fnv(const uint8_t* bytes, size_t size) {
    uint64_t h = 0xCBF29CE484222325ull;
    for (size_t i = 0; i < size; ++i)
        h = (h ^ bytes[i]) * 0x100000001B3ull;
    return h;
}
inline bool Pointer(uint32_t p) { return p >= 0x10000 && p < 0xFFFF0000u && p % 4 == 0; }
template <class Reader>
uint32_t Word(const Reader& read, uint32_t at) {
    uint32_t v = 0;
    return at >= 0x10000 && read(at, &v, 4) ? v : 0;
}

}  // namespace loosepush

#include "gamebuild1210_loosepush.h"

namespace loosepush {

// The first thing that isn't as read, or null.
template <class Reader>
const char* NotAsRead(const Reader& read, const Addr& a, const Table& t) {
    uint8_t bytes[256];
    for (int i = 0; i < t.codes; ++i) {
        const CodeRow& c = t.code[i];
        if (c.size > sizeof(bytes) || !read(c.at, bytes, c.size) || Fnv(bytes, c.size) != c.fnv)
            return c.what;
    }
    if (Word(read, a.serverThing + 4u * kHitSlot) != a.hit)
        return "the server's things' slots";
    return nullptr;
}

// ---------------------------------------------------------------- a thing as it is ----------------------------------------------------------------
struct Body {
    uint32_t thing = 0, physics = 0, body = 0;
    float low[3] = {}, high[3] = {}, pose[16] = {};  // (loosethings.h's)
    float middle[3] = {};                            // its weight's middle, the world
    float light = 0.0f, inertia[3] = {};             // one over its weight, one over its inertias (its own axes)
    float speed[3] = {}, turning[3] = {};
};
enum class No : uint8_t { kNone, kGone, kNotSmall, kFixed, kHeld, kWeight, kNotRead, kMissions };
inline const char* Text(No n) {
    switch (n) {
    case No::kGone: return "it isn't there any more, or isn't one of the game's loose things";
    case No::kNotSmall: return "it's too big, or not where it should be";
    case No::kFixed: return "the game has it fixed, or moves it itself";
    case No::kHeld: return "it hangs on something (a hinge)";
    case No::kWeight: return "it has no weight, or too much";
    case No::kMissions: return "something of the mission's goes by it";
    case No::kNotRead: return "it isn't as read";
    default: return "";
    }
}
inline constexpr float kHeaviest = 90.0f, kLightest = 1.0f;  // kg
// Those a mission's own logic is wired to, by where the levels put them. Of the 203 such things the campaign's files place only these five oil drums have a
// connection to or from anything (what burns and explodes in Kaffarov and in The Great Destroyer); the camera, the chair and the work light have none.
inline constexpr float kMissions[][3] = {
    {-77.520f, 49.575f, 1174.310f}, {-232.076f, 274.107f, -417.797f}, {-202.599f, 277.307f, -445.432f}, {-211.232f, 277.307f, -441.460f}, {-218.686f, 277.307f, -445.864f}};
inline constexpr float kMissionsBy = 0.6f;   // m
inline bool Missions(const float* at) {
    for (const auto& m : kMissions)
        if ((at[0] - m[0]) * (at[0] - m[0]) + (at[1] - m[1]) * (at[1] - m[1]) + (at[2] - m[2]) * (at[2] - m[2]) < kMissionsBy * kMissionsBy)
            return true;
    return false;
}

// The physics entity of one (server or client), all of it looked at. Everything a call would go through is read here, right before it.
template <class Reader>
No Look(const Reader& read, const Addr& a, uint32_t physics, bool server, Body& b) {
    b = Body{};
    if (!Pointer(physics) || Word(read, physics) != a.physics)
        return No::kGone;
    b.physics = physics;
    b.thing = Word(read, physics + kOwner);
    if (!Pointer(b.thing) || Word(read, b.thing) != (server ? a.serverThing : a.clientThing) || Word(read, b.thing + (server ? kServerPhysics : kClientPhysics)) != physics)
        return No::kGone;
    b.body = Word(read, physics + kBody);
    float box[8], light[4], middle[4], v[8];
    uint8_t way = 0;
    if (!Pointer(b.body) || !read(physics + kBox, box, sizeof(box)) || !read(b.body + kPlace, b.pose, sizeof(b.pose)) || !read(b.body + kWay, &way, 1) ||
        !read(b.body + kMiddle, middle, sizeof(middle)) || !read(b.body + kLight, light, sizeof(light)) || !read(b.body + kSpeed, v, sizeof(v)))
        return No::kNotRead;
    std::memcpy(b.low, box, sizeof(b.low)), std::memcpy(b.high, box + 4, sizeof(b.high));
    if (!loosethings::Small(b.low, b.high) || !loosethings::Placed(b.pose))
        return No::kNotSmall;
    for (int i = 0; i < 3; ++i) {
        b.middle[i] = b.pose[12 + i] + b.pose[i] * middle[0] + b.pose[4 + i] * middle[1] + b.pose[8 + i] * middle[2];
        b.inertia[i] = light[i], b.speed[i] = v[i], b.turning[i] = v[4 + i];
        if (!std::isfinite(b.middle[i]) || !std::isfinite(v[i]) || !std::isfinite(v[4 + i]) || !(light[i] >= 0.0f) || !(light[i] < 1e4f))
            return No::kNotRead;
    }
    b.light = light[3];
    if (!server)
        return No::kNone;
    if (way == 0 || way >= 4)
        return No::kFixed;
    if (Missions(b.pose + 12))
        return No::kMissions;
    if (Word(read, physics + kHinges))
        return No::kHeld;
    if (!(b.light >= 1.0f / kHeaviest) || !(b.light <= 1.0f / kLightest))
        return No::kWeight;
    const uint32_t motion = Word(read, b.body + kMotion);
    if (!Pointer(Word(read, b.body + kBodyWorld)) || motion < kImageFrom || motion >= kImageTo)
        return No::kNotRead;
    for (const uint32_t slot : {kMotionSpeed, kMotionTurning, kMotionKnock}) {
        const uint32_t f = Word(read, motion + slot);
        if (f < kImageFrom || f >= kImageTo)
            return No::kNotRead;
    }
    return No::kNone;
}

// The server's own one of a client's: of its class, the same box, the nearest within kTwin (the client's follows it, a moment behind). 0: none; seen: of how many.
inline constexpr float kTwin = 0.60f;
template <class Reader>
uint32_t Twin(const Reader& read, const Addr& a, const Body& client, int& seen) {
    seen = 0;
    const uint32_t world = Word(read, a.serverWorld);
    if (!Pointer(world) || Word(read, world) != a.serverWorldVt)
        return 0;
    // (Its class's number, from its first function: mov eax, its type; ret.)
    uint8_t name[6] = {};
    uint32_t type = 0;
    uint16_t first = 0, cls = 0;
    if (!read(Word(read, a.serverThing), name, sizeof(name)) || name[0] != 0xB8 || name[5] != 0xC3)
        return 0;
    std::memcpy(&type, name + 1, 4);
    if (!read(type + kClassId, &cls, 2) || !read(world + kWorldFirstClass, &first, 2) || cls < first)
        return 0;
    const uint32_t lists = Word(read, world + kWorldLists), at = lists + 8u * static_cast<uint32_t>(cls - first);
    if (!Pointer(lists) || at + 8 > Word(read, world + kWorldListsEnd))
        return 0;
    uint32_t best = 0;
    float near_ = kTwin;
    uint32_t segment = Word(read, at);
    for (int guard = 0; Pointer(segment) && guard < kMostSegments; ++guard, segment = Word(read, segment + kSegmentNext)) {
        const uint32_t begin = Word(read, segment), end = Word(read, segment + 4);
        if (!Pointer(begin) || end < begin || end - begin > 4u * kMostEntities)
            continue;
        for (uint32_t e = begin; e < end; e += 4) {
            const uint32_t thing = Word(read, e);
            if (!Pointer(thing) || Word(read, thing) != a.serverThing)
                continue;
            ++seen;
            const uint32_t physics = Word(read, thing + kServerPhysics), body = Pointer(physics) ? Word(read, physics + kBody) : 0;
            float box[8], p[3];
            if (!Pointer(body) || !read(body + kPlace + 48, p, sizeof(p)))
                continue;
            const float d = std::sqrt((p[0] - client.pose[12]) * (p[0] - client.pose[12]) + (p[1] - client.pose[13]) * (p[1] - client.pose[13]) + (p[2] - client.pose[14]) * (p[2] - client.pose[14]));
            if (!(d < near_) || !read(physics + kBox, box, sizeof(box)))
                continue;
            bool same = true;
            for (int i = 0; i < 3; ++i)
                same = same && std::fabs(box[i] - client.low[i]) < 0.002f && std::fabs(box[4 + i] - client.high[i]) < 0.002f;
            if (same)
                near_ = d, best = physics;
        }
    }
    return best;
}

inline bool Within(const Body& b, const float* point, float by) { return loosethings::InBox(b.low, b.high, b.pose, point, by); }

// ---------------------------------------------------------------- the sums ----------------------------------------------------------------
namespace detail {
inline float Dot(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross(const float* a, const float* b, float* o) {
    const float x = a[1] * b[2] - a[2] * b[1], y = a[2] * b[0] - a[0] * b[2], z = a[0] * b[1] - a[1] * b[0];
    o[0] = x, o[1] = y, o[2] = z;
}
inline float Length(const float* a) { return std::sqrt(Dot(a, a)); }
}  // namespace detail

// How a point of it goes.
inline void SpeedAt(const Body& b, const float* at, float* v) {
    const float r[3] = {at[0] - b.middle[0], at[1] - b.middle[1], at[2] - b.middle[2]};
    detail::Cross(b.turning, r, v);
    for (int i = 0; i < 3; ++i)
        v[i] += b.speed[i];
}
// How readily that point gives way along a way (one long): one over the weight felt there.
inline float Gives(const Body& b, const float* at, const float* way) {
    const float r[3] = {at[0] - b.middle[0], at[1] - b.middle[1], at[2] - b.middle[2]};
    float t[3], own[3], w[3] = {}, v[3];
    detail::Cross(r, way, t);
    for (int i = 0; i < 3; ++i)
        own[i] = detail::Dot(t, b.pose + i * 4) * b.inertia[i];
    for (int i = 0; i < 3; ++i)
        for (int k = 0; k < 3; ++k)
            w[k] += own[i] * b.pose[i * 4 + k];
    detail::Cross(w, r, v);
    return b.light + detail::Dot(v, way);
}

// A hand's push: it goes no faster than the hand does, by no more than an arm can, and the hand's way back out of it is never a pull.
inline constexpr float kArm = 260.0f;       // N: an arm's push
inline constexpr float kFastest = 3.0f;     // m/s
inline constexpr float kOutOf = 4.0f;       // 1/s: a hand held still inside it has it out of there by so much of the way a second
inline constexpr float kLeast = 0.05f;      // m/s: slower than this isn't pushing
inline constexpr float kLongTick = 0.05f;   // s
struct Push {
    float at[3] = {}, way[3] = {};          // the place touched and the way the hand goes there (one long, into the thing): the world
    float speed = 0.0f;                     // the hand's along that
    float depth = 0.0f;                     // how far the real hand is in there
};
// The knock (N s, along its way): 0 none.
inline float Knock(const Body& b, const Push& p, float dt) {
    if (!(dt > 0.0f) || !std::isfinite(p.speed) || !std::isfinite(p.depth))
        return 0.0f;
    const float want = std::fmin(std::fmax(p.speed, 0.0f) + kOutOf * std::clamp(p.depth, 0.0f, 0.10f), kFastest);
    float v[3];
    SpeedAt(b, p.at, v);
    const float has = detail::Dot(v, p.way), gives = Gives(b, p.at, p.way);
    if (!(want > kLeast) || !(want > has) || !(gives > 1e-5f))
        return 0.0f;
    const float j = std::fmin((want - has) / gives, kArm * std::fmin(dt, kLongTick));
    return std::isfinite(j) ? j : 0.0f;
}

// Carried: where the hands would have it (one place each), its speed and turning led there. It lags by its weight, stops at walls, and let go of it keeps the
// speed it has: thrown.
inline constexpr float kSoon = 0.08f;                    // s: ... it would be there in
inline constexpr float kCarryFastest = 5.0f, kTurnFastest = 7.0f;  // m/s, 1/s
inline constexpr float kGrip = 420.0f;                   // N: one hand's, holding
inline constexpr float kTurnGrip = 60.0f;                // 1/s2, for something of 25 kg; less the heavier
struct Lead {
    float speed[3], turning[3];
    bool lifts;                                          // else too heavy for so many hands: it's dragged
};
inline void TurnTo(const float* from, const float* to, float* w) {  // the turn from one to the other, as a vector (radians)
    float r[3][3];                                       // to * from^-1, rows
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i][j] = to[i] * from[j] + to[4 + i] * from[4 + j] + to[8 + i] * from[8 + j];
    const float v[3] = {r[2][1] - r[1][2], r[0][2] - r[2][0], r[1][0] - r[0][1]};
    const float s = detail::Length(v) * 0.5f, c = (r[0][0] + r[1][1] + r[2][2] - 1.0f) * 0.5f, angle = std::atan2(s, c);
    if (s > 1e-4f) {
        for (int i = 0; i < 3; ++i)
            w[i] = v[i] * 0.5f / s * angle;
    } else if (c > 0.0f) {
        w[0] = w[1] = w[2] = 0.0f;
    } else {                                             // half a turn: about the axis its own matrix says
        int k = r[0][0] > r[1][1] ? (r[0][0] > r[2][2] ? 0 : 2) : (r[1][1] > r[2][2] ? 1 : 2);
        float n[3] = {r[0][k], r[1][k], r[2][k]};
        n[k] += 1.0f;
        const float l = detail::Length(n);
        for (int i = 0; i < 3; ++i)
            w[i] = l > 1e-4f ? n[i] / l * angle : 0.0f;
    }
}
inline Lead Follow(const Body& b, const float (*to)[16], int hands, float dt) {
    Lead o{};
    dt = std::clamp(dt, 0.0f, kLongTick);
    float want[3] = {}, turn[3] = {};
    const float own[3] = {b.middle[0] - b.pose[12], b.middle[1] - b.pose[13], b.middle[2] - b.pose[14]};
    for (int h = 0; h < hands; ++h) {
        const float* const t = to[h];
        float w[3];
        TurnTo(b.pose, t, w);
        for (int i = 0; i < 3; ++i) {
            float middle = t[12 + i];                    // the weight's middle, there
            for (int k = 0; k < 3; ++k)
                middle += t[k * 4 + i] * detail::Dot(own, b.pose + k * 4);
            want[i] += (middle - b.middle[i]) / static_cast<float>(hands);
            turn[i] += w[i] / static_cast<float>(hands);
        }
    }
    const auto within = [](float* v, float most) {
        if (const float l = detail::Length(v); l > most)
            for (int i = 0; i < 3; ++i)
                v[i] *= most / l;
    };
    for (int i = 0; i < 3; ++i)
        want[i] /= kSoon, turn[i] /= kSoon;
    within(want, kCarryFastest), within(turn, kTurnFastest);
    const float grip = kGrip * static_cast<float>(hands), weight = 9.81f / b.light;
    o.lifts = weight < grip;
    for (int i = 0; i < 3; ++i)
        want[i] -= b.speed[i], turn[i] -= b.turning[i];
    if (!o.lifts)
        want[1] = 0.0f;
    within(want, (o.lifts ? std::fmax(grip - weight, 0.35f * grip) : grip) * b.light * dt + (o.lifts ? 9.81f * dt : 0.0f));
    within(turn, kTurnGrip * static_cast<float>(hands) * std::fmin(25.0f * b.light, 2.0f) * dt);
    for (int i = 0; i < 3; ++i)
        o.speed[i] = b.speed[i] + want[i], o.turning[i] = b.turning[i] + turn[i];
    return o;
}

// How he himself goes, at the hand: walking, and turning by the stick, carry it on through the world, and its controller's own speed knows nothing of that. The
// real hand's way there over the last moments, less what its controller went meanwhile.
inline constexpr float kWalkOver = 0.08f;    // s: ... so long a moment
inline constexpr float kWalkLeast = 0.15f, kWalkMost = 6.0f;  // m/s: less is none (a seated player's hand goes by its controller alone); a run and a turn together
inline constexpr float kWalkJump = 0.5f;     // m in one picture: put somewhere else
struct Walk {
    static constexpr int kPast = 24;
    float p[kPast][3] = {}, own[kPast][3] = {}, t[kPast] = {};
    int next = 0, count = 0;
    unsigned long long at = 0;
    // The real palm in the world now, its controller's own speed (the world's axes); v: how he goes there.
    void Step(const float* palm, const float* hand, float dt, unsigned long long now, float* v) {
        v[0] = v[1] = v[2] = 0.0f;
        if (!std::isfinite(palm[0] + palm[1] + palm[2]) || !std::isfinite(hand[0] + hand[1] + hand[2]) || !(dt >= 0.0f)) {
            count = 0;
            return;
        }
        const int last = (next + kPast - 1) % kPast;
        if (count) {
            const float d[3] = {palm[0] - p[last][0], palm[1] - p[last][1], palm[2] - p[last][2]};
            if (detail::Length(d) > kWalkJump || dt > 0.1f || (now > at && now - at > 200))
                count = 0;
        }
        at = now;
        for (int i = 0; i < 3; ++i)
            p[next][i] = palm[i], own[next][i] = count ? own[last][i] + hand[i] * dt : 0.0f;
        t[next] = count ? t[last] + dt : 0.0f;
        const int here = next;
        next = (next + 1) % kPast, count = count < kPast ? count + 1 : kPast;
        int then = here;
        for (int k = 1; k < count && t[here] - t[then] < kWalkOver; ++k)
            then = (here + kPast - k) % kPast;
        const float over = t[here] - t[then];
        if (over < 0.5f * kWalkOver)
            return;
        for (int i = 0; i < 3; ++i)
            v[i] = ((p[here][i] - p[then][i]) - (own[here][i] - own[then][i])) / over;
        const float l = detail::Length(v), share = l < kWalkLeast ? 0.0f : l > kWalkMost ? kWalkMost / l : 1.0f;
        for (int i = 0; i < 3; ++i)
            v[i] *= share;
    }
};

// ---------------------------------------------------------------- places ----------------------------------------------------------------
// A glove is 3x4, row by row (a right one with its mirror in it); a thing's place sixteen numbers, axis by axis.
inline void ThingAsRows(const float* pose, float* m) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            m[i * 4 + j] = pose[j * 4 + i];
}
inline void RowsAsThing(const float* m, float* pose) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            pose[j * 4 + i] = m[i * 4 + j];
    pose[3] = pose[7] = pose[11] = 0.0f, pose[15] = 1.0f;
}
// b seen from a: a^-1 b (a: its axes one long, at right angles).
inline void From(const float* a, const float* b, float* o) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j) {
            float x = 0.0f;
            for (int k = 0; k < 3; ++k)
                x += a[k * 4 + i] * (b[k * 4 + j] - (j == 3 ? a[k * 4 + 3] : 0.0f));
            o[i * 4 + j] = x;
        }
}
inline void Then(const float* a, const float* b, float* o) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            o[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
}

// Held by both hands: where they'd have it together. The line between its two held places goes where the line between the hands is (one end raised tips it), about
// that line it turns as the wrists do, its middle between the two. held: the two places, the thing's own axes. False: they're too near each other to say.
inline constexpr float kApart = 0.08f;       // m
inline void TurnedBy(const float* w, const float* v, float* o) {  // v turned by w (an axis, radians long)
    const float a = detail::Length(w);
    if (!(a > 1e-6f)) {
        o[0] = v[0], o[1] = v[1], o[2] = v[2];
        return;
    }
    const float k[3] = {w[0] / a, w[1] / a, w[2] / a}, c = std::cos(a), s = std::sin(a), d = detail::Dot(k, v);
    float x[3];
    detail::Cross(k, v, x);
    for (int i = 0; i < 3; ++i)
        x[i] = v[i] * c + x[i] * s + k[i] * d * (1.0f - c);
    o[0] = x[0], o[1] = x[1], o[2] = x[2];
}
inline void PlaceOf(const float* thing, const float* own, float* o) {
    const float x[3] = {own[0], own[1], own[2]};
    for (int i = 0; i < 3; ++i)
        o[i] = thing[12 + i] + thing[i] * x[0] + thing[4 + i] * x[1] + thing[8 + i] * x[2];
}
inline bool Together(const float* thing, const float (*to)[16], const float (*held)[3], float* out) {
    float is[2][3], want[2][3], a[3], b[3];
    for (int h = 0; h < 2; ++h)
        PlaceOf(thing, held[h], is[h]), PlaceOf(to[h], held[h], want[h]);
    for (int i = 0; i < 3; ++i)
        a[i] = is[1][i] - is[0][i], b[i] = want[1][i] - want[0][i];
    const float la = detail::Length(a), lb = detail::Length(b);
    if (!(la > kApart) || !(lb > kApart))
        return false;
    for (int i = 0; i < 3; ++i)
        a[i] /= la, b[i] /= lb;
    float w[3], turned[16];
    detail::Cross(a, b, w);
    const float s = detail::Length(w), c = detail::Dot(a, b);
    if (s < 1e-5f && c < 0.0f)
        return false;                        // (the hands crossed over: no one way round)
    const float angle = std::atan2(s, c);
    for (float& v : w)
        v = s > 1e-6f ? v / s * angle : 0.0f;
    std::memcpy(turned, thing, sizeof(turned));
    for (int i = 0; i < 3; ++i)
        TurnedBy(w, thing + i * 4, turned + i * 4);
    float round = 0.0f;
    for (int h = 0; h < 2; ++h) {
        float left[3];
        TurnTo(turned, to[h], left);
        round += 0.5f * detail::Dot(left, b);
    }
    for (int i = 0; i < 3; ++i)
        w[i] = b[i] * round;
    std::memcpy(out, turned, sizeof(turned));
    for (int i = 0; i < 3; ++i)
        TurnedBy(w, turned + i * 4, out + i * 4);
    float at[2][3];
    out[12] = out[13] = out[14] = 0.0f;
    for (int h = 0; h < 2; ++h)
        PlaceOf(out, held[h], at[h]);
    for (int i = 0; i < 3; ++i)
        out[12 + i] = 0.5f * (want[0][i] + want[1][i] - at[0][i] - at[1][i]);
    return true;
}

// ---------------------------------------------------------------- the grip ----------------------------------------------------------------
inline constexpr float kTakes = 0.6f, kOpens = 0.35f, kArms = 0.4f;  // (toygrab.h's)
inline constexpr float kReach = 0.03f;                   // m off it: near enough to take
inline constexpr float kOn = 0.02f;                      // m off its box: a place touched there is its
inline constexpr float kFar = 0.55f;                     // m: ... carried, the hand so far from where it's drawn
inline constexpr float kFarFor = 0.7f;                   // s: ... for so long: it's stuck on something, or too heavy
inline constexpr float kUnseen = 0.4f;                   // s a hand not seen keeps it (one bad picture of the tracking drops nothing)
struct Grip {
    bool armed = false, holds = false;
    float far_ = 0.0f, unseen = 0.0f;
    bool told = false;                                   // ... its two places below are set
    bool again = false;                                  // the other hand let go of it: from here on by this one alone, as it is now
    float seen[12] = {};                                 // the glove as drawn, from the thing
    float has[12] = {};                                  // the thing, from the real glove
};
struct GripIn {
    bool on = true;                                      // it may be done at all
    bool tracked = false, read = false, empty = false, scene = false;
    float squeeze = 0.0f;
    bool at = false;                                     // on one that may be taken, a moment ago
    bool there = false;                                  // carried: it's still there
};
enum class Did : uint8_t { kNothing, kTook, kLet };
struct GripOut {
    Did did = Did::kNothing;
    const char* why = "";
    bool busy = false;                                   // its squeeze is this one's
};
inline GripOut Step(Grip& g, const GripIn& in, float dt) {
    GripOut o;
    const auto let = [&](const char* why) {
        g = Grip{};
        o.did = Did::kLet, o.why = why;
        return o;
    };
    if (g.holds) {
        o.busy = true;
        if (in.scene)
            return let("a scene of the game's began");
        if (!in.on)
            return let("it's off");
        if (!in.there)
            return let("it isn't there any more");
        g.unseen = in.tracked ? 0.0f : g.unseen + dt;
        if (g.unseen > kUnseen)
            return let("the hand isn't seen");
        if (!in.tracked)
            return o;                                    // (held on to where it was)
        if (in.read && in.squeeze < kOpens)
            return let("the grip opened");
        if (g.far_ > kFarFor)
            return let("the hand is half a metre and more from it: it's stuck on something, or too heavy for one hand");
        return o;
    }
    const bool was = g.armed;
    if (!in.on || !in.tracked || !in.read)
        return g.armed = false, o;
    if (in.squeeze < kArms)
        g.armed = true;
    else if (in.squeeze > kTakes)
        g.armed = false;
    if (in.scene || !in.empty || !in.at || !was)
        return o;
    o.busy = in.squeeze >= kArms;
    if (in.squeeze > kTakes) {
        g = Grip{};
        g.holds = true;
        o.did = Did::kTook;
    }
    return o;
}
// The glove as drawn and the real one, as it's taken (all in the world): from then on it's drawn on the thing.
// (As drawn: with whatever has lifted it onto the floor he's on. That goes as the hand rises, and the glove stays where it holds.)
inline void Taken(Grip& g, const float* thing, const float* drawn, const float* real) {
    float rows[12];
    ThingAsRows(thing, rows);
    From(rows, drawn, g.seen);
    From(real, rows, g.has);
    g.told = true;
}
inline void Drawn(const Grip& g, const float* thing, float* glove) {
    float rows[12];
    ThingAsRows(thing, rows);
    Then(rows, g.seen, glove);
}
inline void Wanted(const Grip& g, const float* real, float* thing) {
    float rows[12];
    Then(real, g.has, rows);
    RowsAsThing(rows, thing);
}
// One picture of a hand that carries: the glove as drawn (shown) and the real one, all in the world; palm: the palm's middle in the gloves' space. glove: where it's
// drawn, on the thing; to: where the hand would have the thing; held: the place it holds, the thing's own axes.
inline void Carry(Grip& g, const float* thing, const float* shown, const float* real, const float* palm, float dt, float* glove, float* to, float* held) {
    if (!g.told)
        Taken(g, thing, shown, real);
    if (g.again) {
        float rows[12];
        ThingAsRows(thing, rows), From(real, rows, g.has);
        g.again = false;
    }
    Drawn(g, thing, glove), Wanted(g, real, to);
    for (int i = 0; i < 3; ++i)
        held[i] = g.seen[i * 4] * palm[0] + g.seen[i * 4 + 1] * palm[1] + g.seen[i * 4 + 2] * palm[2] + g.seen[i * 4 + 3];
    float is[3], want[3];
    PlaceOf(thing, held, is), PlaceOf(to, held, want);
    const float d[3] = {is[0] - want[0], is[1] - want[1], is[2] - want[2]};
    g.far_ = detail::Length(d) > kFar ? g.far_ + dt : 0.0f;
}

// ---------------------------------------------------------------- asked for ----------------------------------------------------------------
// From the frame's thread to the server's: what each hand does now. Old news is none.
inline constexpr unsigned long long kStale = 150;        // ms
inline bool Old(unsigned long long at, unsigned long long now) { return !at || (now > at && now - at > kStale); }
struct Ask {
    uint32_t client = 0;                                 // the client's physics entity of the thing (0: the hand does nothing)
    bool carries = false;
    Push push;
    float to[16] = {};                                   // carried: where the hand would have it
    float held[3] = {};                                  // ... and the place it holds it by, the thing's own axes
    unsigned long long at = 0;
};
// What a tick does for each hand (both: at the same thing). Carried by one, the other's push is nothing; carried by both it's led once. Either way the other is told
// what the thing is, as if it had been asked for alone: a hand takes only what it has been told of, so it can still take hold of what the first one carries.
enum class Part : uint8_t { kNone, kMoves, kTold };
inline int Parts(const Ask (&q)[2], const bool (&fresh)[2], Part (&part)[2]) {  // how many hands carry the one that's led
    for (int s = 0; s < 2; ++s)
        part[s] = fresh[s] && q[s].client ? Part::kMoves : Part::kNone;
    if (part[0] == Part::kNone || part[1] == Part::kNone || q[0].client != q[1].client || (!q[0].carries && !q[1].carries))
        return 1;
    part[q[0].carries ? 1 : 0] = Part::kTold;
    return q[0].carries && q[1].carries ? 2 : 1;
}

}  // namespace loosepush
