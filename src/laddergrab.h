#pragma once
// A squeeze at a ladder puts him on it, and the hand stays round the very bar it took (weapon.txt "ladderhands", with ladder.h).
//
// The campaign's ladders, each by its foot in the world and the way it faces (from the levels' own data; docs/research/ladders.md), and what each is made
// of: two side rails and rungs, measured from the props' meshes. A free hand's fresh squeeze within kNear of a bar, from the ground before it or from the
// floor above it, takes that ladder at once: the game's own forward is pressed for him towards it till its climbing state is on (the game takes a soldier
// onto a ladder by walking into it, looking within 90 degrees of it), with no use key, and the hand's pull counts from the squeeze. While he climbs by
// hand the glove is drawn on the bar: the nearer side rail, or a rung when the hand is well between them, the same spot of the ladder while the body moves.
//
// Ladder space: metres from its foot, x along its right (the climber's right as he looks at it), y up, z the way it faces (towards the climber).
//
// Pure, header only (tools/laddertest.cpp); src/ladder.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstring>

#include "ladder.h"
#include "laddergrips.h"

namespace laddergrab {

// ------------------------------------------------------------------ the ladders ------------------------------------------------------------------

struct Kind {
    const char* name;
    float railX, railZ, railLow, railHigh;  // the side rails' middle lines, straight from low to high
    float endY, endZ;                       // ... and where their ends above that are (bent back over the wall's edge)
    laddergrips::Kind rail;
    float rungFirst, rungPitch, rungLast, rungZ;
    laddergrips::Kind rung;
    bool carries = false;                   // its top is known to carry a man past the floor's edge (stood on in the game: laddertop.h)
};
inline constexpr Kind kKinds[] = {
    {"Ladder02_10m_Sniper", 0.2549f, 0.0014f, -0.16f, 9.30f, 10.32f, -0.28f, laddergrips::kFlatRail, 0.119f, 0.30f, 9.117f, 0.0f, laddergrips::kFlatRung, true},
    {"Ladder_5m_01", 0.25f, 0.0f, 0.0f, 5.37f, 5.37f, 0.0f, laddergrips::kSquareRail, 0.329f, 0.33f, 5.28f, 0.0f, laddergrips::kSquareRung},
    {"Ladder02_5m", 0.2549f, 0.0014f, -0.06f, 5.00f, 5.33f, -0.10f, laddergrips::kFlatRail, 0.220f, 0.30f, 5.02f, 0.0f, laddergrips::kFlatRung},
    {"Sewer_Ladder", 0.224f, 0.0698f, 0.07f, 6.00f, 6.00f, 0.0698f, laddergrips::kFlatRail, 0.273f, 0.30f, 5.67f, 0.069f, laddergrips::kFlatRung},
};
struct Place {
    float foot[3];
    float faces[2];  // x, z
    float height;    // as the game has it (the 5 m one's and the sewer's by their meshes)
    int kind;
};
inline constexpr Place kPlaces[] = {
    {{149.536f, 65.47f, -129.894f}, {-1.0f, 0.0f}, 9.47f, 0},           // Night Shift
    {{-112.457f, 65.0711f, 84.9036f}, {1.0f, 0.0f}, 9.47f, 0},
    {{-150.123f, 64.914f, 98.8281f}, {0.0f, 1.0f}, 9.47f, 0},
    {{87.2694f, 58.2032f, -71.0241f}, {0.00702519f, -0.999975f}, 5.38f, 1},
    {{-256.924f, 266.22f, -157.558f}, {-1.0f, 0.0f}, 5.1f, 2},          // Kaffarov
    {{-71.5657f, 49.5749f, 1174.06f}, {-1.0f, 0.0f}, 6.0f, 3},          // The Great Destroyer
};
constexpr int kPlaceCount = static_cast<int>(sizeof(kPlaces) / sizeof(kPlaces[0]));

// A world point into a ladder's space and back; a direction likewise with point false.
inline void ToLadder(const Place& p, const float w[3], float out[3], bool point = true) {
    const float d[3] = {w[0] - (point ? p.foot[0] : 0.0f), w[1] - (point ? p.foot[1] : 0.0f), w[2] - (point ? p.foot[2] : 0.0f)};
    out[0] = d[0] * p.faces[1] - d[2] * p.faces[0];
    out[1] = d[1];
    out[2] = d[0] * p.faces[0] + d[2] * p.faces[1];
}
inline void ToWorld(const Place& p, const float l[3], float out[3], bool point = true) {
    out[0] = l[0] * p.faces[1] + l[2] * p.faces[0] + (point ? p.foot[0] : 0.0f);
    out[1] = l[1] + (point ? p.foot[1] : 0.0f);
    out[2] = -l[0] * p.faces[0] + l[2] * p.faces[1] + (point ? p.foot[2] : 0.0f);
}

constexpr float kBeside = 2.5f;  // m level from its line, and ...
constexpr float kOver = 3.0f;    // m over its top or under its foot: which ladder is meant at all
// The ladder he's at (his eyes in the world), -1 none. Six rows: every frame.
inline int Near(const float eye[3]) {
    for (int i = 0; i < kPlaceCount; ++i) {
        const Place& p = kPlaces[i];
        const float x = eye[0] - p.foot[0], y = eye[1] - p.foot[1], z = eye[2] - p.foot[2];
        if (x * x + z * z < kBeside * kBeside && y > -kOver && y < p.height + kOver)
            return i;
    }
    return -1;
}
// The ladder with this foot, as the game's climb has it.
inline int AtFoot(const float foot[3]) {
    for (int i = 0; i < kPlaceCount; ++i)
        if (std::fabs(foot[0] - kPlaces[i].foot[0]) < 0.3f && std::fabs(foot[1] - kPlaces[i].foot[1]) < 0.6f && std::fabs(foot[2] - kPlaces[i].foot[2]) < 0.3f)
            return i;
    return -1;
}

// ------------------------------------------------------------------- the spots -------------------------------------------------------------------

constexpr float kMiddle = 0.12f;     // m either side of the ladder's middle: a rung there, further out the rail
constexpr float kHalfHand = 0.085f;  // m: half a hand's breadth and half a rung, the rail's hold kept so far from a rung's middle
struct Spot {
    int bar = -1;       // laddergrips::Kind, -1 none
    bool rail = false;
    float at[3] = {};   // the bar's middle under the hand, ladder space
    float apart = 0.0f; // m from the hand to it
};
// Where a hand at `at` (ladder space) takes hold: the rail on its side, between two rungs, or a rung.
inline Spot SpotFor(const Place& p, const float at[3]) {
    const Kind& k = kKinds[p.kind];
    Spot s;
    const float nth = std::round((at[1] - k.rungFirst) / k.rungPitch), last = std::round((k.rungLast - k.rungFirst) / k.rungPitch);
    s.rail = std::fabs(at[0]) >= kMiddle || at[1] > k.rungLast + 0.5f * k.rungPitch;
    if (s.rail) {
        s.bar = k.rail;
        s.at[0] = at[0] < 0.0f ? -k.railX : k.railX;
        s.at[2] = k.railZ;
        s.at[1] = std::clamp(at[1], k.railLow + 0.10f, k.railHigh - 0.06f);
        const float n = std::floor((s.at[1] - k.rungFirst) / k.rungPitch), low = k.rungFirst + n * k.rungPitch;
        if (n >= 0.0f && n < last)
            s.at[1] = std::clamp(s.at[1], low + kHalfHand, low + k.rungPitch - kHalfHand);
        else if (n >= last)
            s.at[1] = low + kHalfHand <= k.railHigh - 0.06f ? (std::max)(s.at[1], low + kHalfHand) : (std::min)(s.at[1], k.rungLast - kHalfHand);  // (no room over the last)
        else
            s.at[1] = (std::min)(s.at[1], k.rungFirst - kHalfHand);
    } else {
        s.bar = k.rung;
        s.at[0] = at[0];
        s.at[1] = k.rungFirst + std::clamp(nth, 0.0f, last) * k.rungPitch;
        s.at[2] = k.rungZ;
    }
    const float d[3] = {at[0] - s.at[0], at[1] - s.at[1], at[2] - s.at[2]};
    s.apart = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return s;
}

constexpr float kNear = 0.25f;     // m from a bar: the hand is at the ladder
constexpr float kStoop = 0.60f;    // m more above the rails' ends: standing on the floor over it, he needn't kneel
// How far a hand is from the ladder's bars, for the squeeze that takes it.
inline float FromBars(const Place& p, const float at[3]) {
    const Kind& k = kKinds[p.kind];
    const auto far2 = [](float x, float y, float z) { return x * x + y * y + z * z; };
    const float ax = std::fabs(at[0]);
    // The rails and the rungs between them as one flat frame, then the rails' ends over it.
    const float x = (std::max)(ax - k.railX, 0.0f);
    const float y = at[1] < k.railLow ? k.railLow - at[1] : at[1] > k.railHigh ? at[1] - k.railHigh : 0.0f;
    float best = far2(x, y, at[2] - k.railZ);
    const float up = k.endY - k.railHigh, back = k.endZ - k.railZ, len2 = up * up + back * back;
    const float t = len2 > 1e-6f ? std::clamp(((at[1] - k.railHigh) * up + (at[2] - k.railZ) * back) / len2, 0.0f, 1.0f) : 0.0f;
    const float dy = at[1] - (k.railHigh + t * up), dz = at[2] - (k.railZ + t * back);
    best = (std::min)(best, far2(x, dy > 0.0f ? (std::max)(dy - kStoop, 0.0f) : dy, dz));
    return std::sqrt(best);
}

// The glove on its spot (the hand's bind space into the ladder's): the fitted row of that bar for the left hand; the right's its mirror image.
inline void GloveOn(const Spot& s, int side, int mesh, float out[12]) {  // (mesh: laddergrips::Mesh)
    const float* on = laddergrips::On(s.bar, side, mesh);
    for (int r = 0; r < 3; ++r) {  // (a turn and a shift: the inverse is the transpose)
        for (int c = 0; c < 3; ++c)
            out[r * 4 + c] = on[c * 4 + r];
        out[r * 4 + 3] = -(on[r] * on[3] + on[4 + r] * on[7] + on[8 + r] * on[11]);
    }
    if (side == 1) {
        out[1] = -out[1], out[2] = -out[2], out[3] = -out[3];
        out[4] = -out[4], out[8] = -out[8];
    }
    for (int r = 0; r < 3; ++r)
        out[r * 4 + 3] += s.at[r];
}

// -------------------------------------------------------------------- the take --------------------------------------------------------------------

constexpr float kGoFor = 1.2f;       // s: not on it by then, the walk ends
constexpr float kGunNear = 0.12f;    // m: a gun hand whose grip was never squeezed must be right at a bar (else that squeeze is the gun's)
constexpr float kReachable = 1.4f;   // m level from the ladder's line he may stand
constexpr float kPast = 0.30f;       // m past it: where the push from above goes to (it ends before that: laddertop.h kStop)
constexpr float kAimOut = 0.17f;     // from above the game's own aim must be within 80 degrees of the way out: past 90 it takes nobody, and he'd be pushed off
constexpr float kSlow = 0.5f;        // the stick's push from above: some 5 cm a tick of the game's
constexpr float kFromAbove = 0.45f;  // m his eyes are over the ladder's top: he stands on the floor over it

enum class End : unsigned char { kNone, kOn, kTime, kBack, kPastIt, kFaces, kLeft, kGone };
inline const char* EndName(End e) {
    switch (e) {
    case End::kOn: return "he's on it";
    case End::kTime: return "not on it in time (the game wants him to look within 90 degrees of it, and nothing in the way)";
    case End::kBack: return "the stick pulled the other way";
    case End::kPastIt: return "at the ladder's top and not taken: no step further, back onto the floor";
    case End::kFaces: return "turned away from the way out over it: the game takes nobody so";
    case End::kLeft: return "he's no longer at it";
    case End::kGone: return "off foot, or a scene";
    default: return "";
    }
}
struct HandAt {
    bool tracked = false, read = false;
    bool free = false, openGun = false;   // ladder::HandIn's
    bool holster = false, atGun = false, atAmmo = false;
    float fromGun = 9.0f;
    float squeeze = 0.0f;
    float at[3] = {};                     // ladder space
};
struct In {
    float dt = 0.0f;
    bool ready = false;                   // on foot in play, at a known ladder (`place`), not on one
    bool climbing = false;                // on one
    int place = -1;
    float eye[3] = {};                    // ladder space
    float body[3] = {};                   // ... where the soldier stands (his feet; or the game's own eye, his lean not in it)
    bool feet = false;                    // ... his feet it is
    float out = 1.0f;                     // the game's aim along the way out over it (the way it faces), level: 1 straight out, -1 his back to it
    float stick[2] = {};                  // his own left stick as a level way in ladder space (x, z), its push as long
    float y[2] = {};                      // each hand's height in the room
    HandAt hand[2];
};
struct Grab {
    bool armed[2] = {};
    int side = -1;       // the hand taking it, till he's on
    int place = -1;
    bool above = false, openGun = false;
    float y = 0.0f;      // that hand's height at the squeeze, in the room
    float waited = 0.0f;
    laddertop::Walk walk;  // from above: the way out over it
    float home = 0.0f;   // s left of the way back onto the floor, not taken from above
    bool holds = false;  // still squeezed
};
struct Out {
    int took = -1;
    End end = End::kNone;
    bool push = false;
    float way[2] = {};      // ladder space (x, z), as long as the stick's push
    int no = -1;            // a free hand's fresh squeeze at the ladder that took none, and why
    const char* why = "";
    bool down = false;      // the look written to the game is held down (from above: laddertop::Look)
    bool close[2] = {};     // a hand that could take the ladder: nobody's palm and no wall's stop moves it
};

inline Out Step(Grab& g, const In& in) {
    Out o;
    const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.0f, 0.1f) : 0.0f;
    const bool at = in.place >= 0 && in.place < kPlaceCount;
    const Place* p = at ? &kPlaces[in.place] : nullptr;
    const float level = std::sqrt(in.eye[0] * in.eye[0] + in.eye[2] * in.eye[2]);
    const bool here = at && level < kReachable;
    for (int s = 0; s < 2; ++s) {
        const HandAt& h = in.hand[s];
        const float squeeze = h.read && std::isfinite(h.squeeze) ? h.squeeze : -1.0f;
        if (g.side == s && squeeze >= 0.0f && squeeze < ladder::kLetGo)
            g.holds = false;
        const bool seen = h.tracked && std::isfinite(h.at[0]) && std::isfinite(h.at[1]) && std::isfinite(h.at[2]);
        const float apart = here && seen ? FromBars(*p, h.at) : 9.0f;
        o.close[s] = (in.ready || in.climbing) && h.free && apart < kNear + 0.05f;
        if (squeeze >= 0.0f && squeeze < ladder::kArm)
            g.armed[s] = true;
        if (squeeze < ladder::kTake || !g.armed[s])
            continue;
        g.armed[s] = false;
        if (!in.ready || g.side >= 0 || !(h.free ? apart < kNear : h.openGun && apart < kGunNear))
            continue;
        const bool above = in.eye[1] > p->height + kFromAbove;
        const char* const why = h.holster ? "in a holster's place or at the head"
                                : h.atAmmo ? "at the belly, where the ammunition of the gun in the other hand is"
                                : h.atGun || h.fromGun < apart ? "nearer the gun the other hand holds than the ladder"
                                : (above ? in.body[2] > kPast : in.body[2] < 0.0f || in.eye[1] < 0.3f) ? "he stands behind it or under it"
                                : above && !(in.out > kAimOut) ? "he faces away from the way out over it, and the game would let him fall: look out over the edge" : nullptr;
        if (why) {
            o.no = s, o.why = why;
            continue;
        }
        g.side = o.took = s;
        g.place = in.place;
        g.above = above;
        laddertop::Begin(g.walk, in.body, in.feet, kKinds[p->kind].carries);
        g.home = 0.0f;
        g.openGun = !h.free;
        g.y = in.y[s];
        g.waited = 0.0f;
        g.holds = true;
    }
    if (g.side < 0) {
        g.home = std::fmax(g.home - dt, 0.0f);
        if (!in.ready || in.place != g.place || !here || in.body[2] < laddertop::kHome || std::hypot(in.stick[0], in.stick[1]) > 0.2f)
            g.home = 0.0f;  // (back on the floor, or his own stick has him)
        if (g.home > 0.0f)
            o.push = true, o.way[1] = -kSlow;
        return o;
    }
    if (in.climbing) {
        o.end = End::kOn;
        return o;
    }
    g.waited += dt;
    // (From before it: at its middle. From above: over the edge onto its climber's side.)
    float way[2] = {-in.body[0], (g.above ? kPast : 0.0f) - in.body[2]};
    const float l = std::sqrt(way[0] * way[0] + way[1] * way[1]);
    if (!in.ready)
        o.end = End::kGone;
    else if (in.place != g.place || !here)
        o.end = End::kLeft;
    else if (g.waited > (g.above ? laddertop::kGoFor : kGoFor))
        o.end = End::kTime;
    else if (g.above && !(in.out > kAimOut))
        o.end = End::kFaces;
    else if (l > 1e-3f && in.stick[0] * way[0] + in.stick[1] * way[1] < -0.3f * l)
        o.end = End::kBack;
    const laddertop::Go go = g.above && o.end == End::kNone ? laddertop::Step(g.walk, in.body, in.feet) : laddertop::Go::kOut;
    if (go == laddertop::Go::kEnd)
        o.end = End::kPastIt;
    if (o.end != End::kNone) {
        g.home = g.above ? laddertop::kHomeFor : 0.0f;  // (whatever ended it: not left standing out there)
        g.side = -1;
        return o;
    }
    o.down = g.above;
    if (go == laddertop::Go::kBack) {
        o.push = true, o.way[1] = -kSlow;
        return o;
    }
    if (go == laddertop::Go::kAside) {
        o.push = true, o.way[0] = in.body[0] > 0.0f ? -kSlow : kSlow;
        return o;
    }
    o.push = l > 1e-3f;
    if (const float push = g.above ? kSlow : 1.0f; o.push)
        o.way[0] = way[0] / l * push, o.way[1] = way[1] / l * push;
    return o;
}
// On the ladder: the hand that took it holds it, its pull counted from the squeeze (from above, from here on: the game turns him round meanwhile).
inline void Begin(Grab& g, ladder::Hands& hands, float handY) {
    if (g.side >= 0 && g.holds) {
        ladder::Hold& k = hands.hold[g.side];
        k = ladder::Hold{};
        k.on = true;
        k.lastY = g.above ? handY : g.y;
        hands.lead = g.side;
        ++hands.rungs;
    }
    g.side = -1;
}

// The foot: his feet are on the ground, and a hand pushes on down, or he has climbed by hand and both have let go: he's off it, as by the stick pulled back
// (the game's own way off, a short step back). The hands alone: with no hand on it since it began, the stick as ever.
constexpr float kFootRest = 0.30f;   // s on the ground with no hand on it
constexpr float kFootUp = 0.15f;     // m he must have been up it for that (else he has only taken hold: he stays)
constexpr float kFootPush = 0.10f;   // m a hand pushes on up with his feet down
struct Foot {
    float rest = 0.0f, most = -1e3f, least = 1e3f;  // m up it since it began
    bool off = false;
};
inline bool StepFoot(Foot& f, const ladder::Read& r, const ladder::Hands& hands, bool any, float dt) {
    dt = std::isfinite(dt) ? std::clamp(dt, 0.0f, 0.1f) : 0.0f;
    if (!r.climbing) {
        f = Foot{};
        return false;
    }
    if (r.phase != ladder::kStart)  // (its first tick has the height of the ladder before)
        f.most = (std::max)(f.most, r.up), f.least = (std::min)(f.least, r.up);
    if (!r.ground || r.phase != ladder::kClimb || !hands.rungs) {
        f.rest = 0.0f, f.off = false;
        return false;
    }
    f.rest = any ? 0.0f : f.rest + dt;
    f.off = f.off || (f.most - f.least > kFootUp && f.rest >= kFootRest) || (any && hands.aim && hands.target < r.up - kFootPush);
    return f.off;
}

// ------------------------------------------------------------------- the holds -------------------------------------------------------------------

constexpr float kSlips = 0.50f;  // m the hand may be from the spot it holds: further, it takes the spot it's at
constexpr float kSlipsStick = 0.28f;  // ... while the stick carries him past it: from one space between two rungs to the next
constexpr int kSlipsFor = 3;          // pictures it has to be out of reach: one alone is the hand's place read half a metre off (seen climbing down by hand, 2026-12-23: the glove up the rail for one picture)
struct Hold {
    Spot spot;
    int slips = 0, farFor = 0;
};
// Two hands on one bar: a hand's breadth and a little between them (along a rail there's room for one between two rungs: the next space, up or down).
constexpr float kTwoHands = 0.125f;
inline Spot SpotBeside(const Place& p, const float at[3], const Spot& other) {
    Spot s = SpotFor(p, at);
    if (other.bar < 0 || s.rail != other.rail)
        return s;
    const Kind& k = kKinds[p.kind];
    if (s.rail ? s.at[0] != other.at[0] || std::fabs(s.at[1] - other.at[1]) >= kTwoHands : std::fabs(s.at[1] - other.at[1]) > 0.01f || std::fabs(s.at[0] - other.at[0]) >= kTwoHands)
        return s;
    float next[3] = {at[0], at[1], at[2]};
    if (s.rail) {
        next[1] = s.at[1] + (at[1] >= other.at[1] ? k.rungPitch : -k.rungPitch);
        if (next[1] > k.railHigh - 0.06f || next[1] < k.railLow + 0.10f)
            next[1] = s.at[1] - (next[1] - s.at[1]);
        s = SpotFor(p, next);
    } else {
        const float way = at[0] >= other.at[0] ? 1.0f : -1.0f, x = other.at[0] + way * kTwoHands;
        s.at[0] = std::fabs(x) <= k.railX - 0.085f ? x : other.at[0] - way * kTwoHands;
    }
    const float d[3] = {at[0] - s.at[0], at[1] - s.at[1], at[2] - s.at[2]};
    s.apart = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    return s;
}
// Each frame a hand is on the ladder (`at`: ladder space; other: where the other hand holds). True: a new spot this frame.
inline bool StepHold(Hold& h, bool on, const Place* p, const float at[3], const Spot& other = Spot{}, float slips = kSlips) {
    if (!on || !p || !std::isfinite(at[0]) || !std::isfinite(at[1]) || !std::isfinite(at[2])) {
        h = Hold{};
        return false;
    }
    if (h.spot.bar < 0) {
        h.spot = SpotBeside(*p, at, other);
        return true;
    }
    const float d[3] = {at[0] - h.spot.at[0], at[1] - h.spot.at[1], at[2] - h.spot.at[2]};
    h.spot.apart = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    h.farFor = h.spot.apart > slips ? h.farFor + 1 : 0;
    if (h.farFor < kSlipsFor)
        return false;
    const Spot next = SpotBeside(*p, at, other);
    if (next.apart >= h.spot.apart - 0.05f)
        return false;
    h.spot = next, h.farFor = 0;
    ++h.slips;
    return true;
}

}  // namespace laddergrab
