#include "shellload.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "ammozone.h"
#include "m1014rows.h"

namespace shellload {

// The M1014 (Semper Fidelis; measured 2026-11-18 from its mesh dump mesh_13377_0_* and the game's own reloads, build\survey\M1014_partial.bin and
// M1014_dry.bin, on its frame bone 3). Its shell's bone: the shell's line at x -0.0013, y -0.1026, its base at z 0.049, its nose at 0.113. The way
// in is the game's own top-up (3.75 to 4.06 s of M1014_partial.bin): the nose at the loading port's mouth (the lifter's plate, y 0.062, z 0.415 to
// 0.503), up at 63 degrees, tilting forward as it rises, then along the tube's line (y 0.080) until the game hides it. In the ejection port the game
// lays it with its base at (0 0.104 0.463) (4.9 to 5.0 s of M1014_dry.bin). The release: the round button on the receiver's right face under the
// port. The handle: its knob's end on the bolt (bone 0), 6.0 cm of travel (the bolt held open in M1014_dry.bin).
const Gun kM1014 = {
    {-0.0013f, -0.1026f, 0.049f},
    {-0.0013f, -0.1026f, 0.113f},
    7,
    {{0.0f, 0.005f, 0.452f}, {0.0f, 0.031f, 0.462f}, {0.0f, 0.050f, 0.471f}, {0.0f, 0.066f, 0.480f}, {0.0f, 0.071f, 0.504f}, {0.0f, 0.077f, 0.530f}, {0.0f, 0.080f, 0.535f}},
    {63.0f, 52.0f, 35.0f, 27.0f, 15.0f, 3.0f, 0.0f},
    0.015f,
    {-0.001f, 0.104f, 0.463f},
    {-0.008f, 0.106f, 0.495f},
    0.045f,
    {-0.019f, 0.084f, 0.4915f},
    0.03f,
    {-0.030f, 0.1045f, 0.492f},
    0.07f,
    0.060f,
    0.0f, 0.0f, 0.0f, 0.0f,  // (no catch of its own: the first build's, with "shellcatch 0")
    // The forgiving catch: its loading port, the lifter's plate under the receiver (y 0.062, x -0.012 to 0.010, z 0.415 to 0.503: m1014.md), its walls'
    // outer faces at x -0.0162 and +0.0170 by the mesh (mesh_13377_0), 2 cm up the way (its nose at the tube's line, past the lifter) home by itself at
    // the game's own pace (its top-up: the way's 12.4 cm in 0.31 s).
    {-0.012f, 0.010f, 0.415f, 0.503f, 0.062f, 0.017f, 0.02f, 0.40f},
    // Its bolt handle's hands, either side's, over the top and from below (m1014rows.h).
    {{{m1014rows::kLeftOver.m, magposes::kBarLittleFingers}, {m1014rows::kLeftUnder.m, magposes::kBarIndexFingers}},
     {{m1014rows::kRightOver.m, magposes::kBarIndexFingers}, {m1014rows::kRightUnder.m, magposes::kBarLittleFingers}}},
};

const float kHandInGlove[3] = {0.5363f, 1.0976f, 0.2092f};
const float kPalmInGlove[3] = {-0.639f, -0.748f, -0.179f};
const float kHoldBase[3] = {-0.0013f, -0.1026f, 0.049f};

namespace {

constexpr float kPi = 3.14159265f;
constexpr float kPress = 0.6f, kLetGo = 0.35f;  // a hand's grip or trigger: pressed past the first, let go under the second
constexpr float kOutFor = 0.2f;        // s out of use before what the hand has falls
constexpr float kLostFor = 1.0f;       // s a hand unseen keeps its shell (where it was in the room)
constexpr float kHandleCoast = 0.2f;   // s a hand unseen keeps the handle
constexpr float kPalmUnder = 0.25f;    // the palm this far up on the gun as it takes the handle: from below (the rifles' levers': handmag.cpp's kLeverPalmUnder)
constexpr float kHandleHandNear = 0.05f;  // m: taken as well by a hand this near where its gun's own hand on the handle is drawn (Gun::handleHand: the
                                          // M1014's lie with their middles 5.9 and 9.0 cm from the knob, the second out of handleReach of it)
constexpr float kEnterReach = 0.03f;   // m: the nose this near the way's first stretch goes onto it
constexpr float kEnterAlong = 0.03f;   // ... the first this much of the way
constexpr float kEnterCos = 0.5f;      // ... turned at most 60 degrees from the way it lies there
constexpr float kRearm = 0.06f;        // m away from the mouth before a shell pulled out or knocked back goes in again
constexpr float kStray = 0.09f;        // m: the hand this far off the way takes the shell off it
// (More than kEnterReach, or a shell taken onto the way short of the mouth is thrown off it the next frame; less than kRearm. In the game 2026-11-18 it
// was 1.5 cm: every shell that came up to the mouth along the port's line went on up to 3 cm short of it and was out again 12 ms later, 5 of 5.)
constexpr float kBackOut = 0.045f;     // m: the hand this far back past the way's start: its nose is clear
constexpr float kFinish = 0.5f;        // m/s: its last stretch by itself
constexpr float kPortCos = 0.5f;       // within 60 degrees of the bore, nose forward
constexpr float kPortHold = 0.3f;      // s after a port drop before that hand presses the release
constexpr float kPokeSpeed = 0.15f;    // m/s on the gun: a hand arriving on the release, or poking it
constexpr float kPokeMemory = 0.15f;   // s that speed is remembered
constexpr float kRackShare = 0.85f;    // of the bolt's travel: drawn this far from home and let go, it's racked
constexpr float kTug = 0.006f;         // m further back on the held-open bolt: a tug
constexpr float kOverTravel = 0.012f;  // m the hand may draw it past its stop (the drawing stops 4 mm past)
constexpr float kBoltHome = 0.07f;     // s for the bolt's whole way home
constexpr float kMostThrow = 3.0f;     // m/s
constexpr float kOverWay = 0.015f;     // m: a gun's own catch never takes a nose more than this over the way (at the ejection port, over the receiver)
constexpr float kOwnStray = 0.06f;     // m: ... the nose this far across the port's line from where it went on takes the shell off the way
constexpr float kOwnSide = 0.77f;      // ... and never a shell turned more than 50 degrees to the gun's side (its x), however near the way's cone has it
constexpr float kOwnIn = 0.015f;       // m: ... onto the way past the mouth only with the nose this near it there: in the port already (never from beside
                                       // the receiver's walls or under the front of the port, 4 cm off a place up the way that's inside the receiver;
                                       // the forgiving catch's too, from the way's nose at the place for its height)
constexpr float kOwnShort = 0.01f;     // m: ... and never further up the way than this short of its catch: a push of the hand always takes it home
constexpr float kOwnPortSide = 0.012f; // m: ... and with the ejection port taking a shell, never a nose this far to the gun's right of the mouth (the
                                       // ejection port's side: a shell brought there is the port's)
// The forgiving catch (Gun::port; the owner, 2026-12-09, 51 shells taken: 39 home, 16 pulled back out, 10 fallen). Its nose:
constexpr float kUnder = 0.05f;        // m: at most this far under the opening's underside ...
constexpr float kAside = 0.03f;        // ... this far past the opening's sides ...
constexpr float kEnds = 0.015f;        // ... this far past its back and front edges ...
constexpr float kNear = 0.05f;         // ... and this near the opening (its rectangle; what's over the underside counts by its sides alone)
constexpr float kPlate = 0.003f;       // m: a nose this far over the underside is at it (the carrier's plate at the mouth); up in the port, never more
                                       // than this over the way's nose where it goes on (never pulled down onto the way)
constexpr float kWallUnder = 0.005f;   // m: outside the receiver's walls only this far under the underside or more (never beside them)
constexpr float kColumn = 0.04f;       // m: over the opening inside the receiver, up to this high: the port, where a shell pushed up has its nose
constexpr float kForgiveCos = 0.26f;   // the shell within 75 degrees of the way at the mouth (and 50 to the side: kOwnSide) ...
constexpr float kNoseDown = 0.5f;      // ... never more than 30 degrees nose down (the 12-03 catch took the 870's 10 to 20 down, its base under the gun) ...
constexpr float kNoseBack = 0.17f;     // ... never more than 10 degrees past upright toward the stock (its nose back) ...
constexpr float kBaseOver = 0.002f;    // ... its base never over the underside (through the gun)
constexpr float kLineSlack = 0.003f;   // m: a nose already up in the port: the shell's line through the opening, within this
constexpr float kPortSideUnder = 0.01f;  // m: the ejection port taking a shell, its side (kOwnPortSide right of the mouth) is its only less than this under
                                         // the underside (a hand from the gun's right under it, the right hand's way, is the loading port's)
constexpr float kGrace = 0.01f;        // m: a nose pulled out has left the catch grown by this: in again at once once back
constexpr float kDriftOut = 0.04f, kDriftIn = 0.035f;  // m: on the way the hand's push counts while its middle keeps within this of its line up the
                                                       // way from where it went on (off past 4 cm, on again under 3.5), either way, never outside
constexpr float kOutBack = 0.06f;      // m: out when the hand's middle has come back this far down the port's line from its furthest push ...
constexpr float kOutNear = 0.10f;      // ... or has moved the nose this far from the port (out of the shell's reach: its glove's release) ...
constexpr float kOutTurn = 90.0f;      // ... or turned the shell this far from how it went on (degrees) ...
constexpr float kOutAxis = 120.0f;     // ... or its line this far from the way's where it's drawn (degrees: the glove drawn on it upside down) ...
constexpr float kGlueMost = 0.25f;     // ... or the glove drawn on the shell this far from the hand's middle (m: the arms rule's release, as the bolt
                                       // lever's, the M320's and the rifle handle's; the catch's own places draw it at most 21 cm off: shellloadtest p) ...
constexpr int kOutFrames = 3;          // ... for this many frames ...
constexpr float kStrayFor = 0.04f;     // ... and this long (s)
constexpr float kRearmFor = 0.3f;      // s after a pull-out it goes in again (at once once its nose has left the catch grown by kGrace)
constexpr float kKnockAway = 0.08f;    // m: a full tube's knock again only once the nose has been this far from the mouth
constexpr float kLetGoNear = 0.06f;    // m: a shell let go of with the hand-moved nose this near the port is said to be near it (the log)
constexpr float kSlideBack = 0.05f;    // m: a shell on the way let go of at most this far back down the port's line from the mouth slides in
constexpr float kRearmNear = 0.02f;    // m: kRearmFor after a pull-out, a nose this near the opening goes in again
constexpr float kSearchNear = 0.08f;   // m: a nose this near the mouth kSearchFor without going on is said (the log), once till it's been
constexpr float kSearchFor = 0.5f;     // ... kSearchNear + 4 cm away (or goes on)
constexpr float kJumpSpeed = 2.5f;     // m/s: a step of the hand on the gun faster than this is the tracking's jump, not a push
constexpr float kPullLeast = 0.08f, kPullMost = 0.5f;    // s: the pull onto the way (and a slide onto it), its least and most ...
constexpr float kPullPerMetre = 2.1f, kPullPerDegree = 0.0016f;  // ... long enough for its way and turn: at its peak never faster than 0.72 m/s or 940
                                                                  // degrees a second (1 cm and 13 degrees a frame at 72 Hz: LawTime)
constexpr float kEaseMost = 0.5f;      // s: a release (pulled out, caught, let go of) eases the glove back onto the hand by the same law, at most this long
constexpr float kLeaveGap = 0.03f, kLeaveMost = 0.25f;  // m, s: a gun's own hand off the shell it let go of opens its fingers this far from there, or this
                                                        // long after at the most
constexpr float kPastMost = 0.12f, kPastSide = 0.06f;   // m: ... and waits at the port for a hand pushed on past it: up to this far up the port's line, this
                                                        // near it (out beside the gun it goes to the hand) ...
constexpr float kPastIn = 0.04f;       // ... and further up still this near it, in the gun itself, till the glove is the arms rule's kGlueMost from the hand
constexpr float kGripFor = 0.3f;       // s: the grip's and trigger's highest over this long before a let-go (the log)
constexpr int kRing = 64;              // ... kept frame by frame (0.3 s: 22 frames at 72 Hz, 43 at 144)

// The loading port's catch for a gun: its own (Gun::enterReach), or the first build's (the M1014's) for a gun without.
struct Catch {
    float reach, cosine, backOut, rearm, stray, at, finish;
    bool own;  // its own: never from over the way, and pushed on from where it went on (AlongFromEntry) rather than by where its base lies
};
Catch CatchOf(const Gun& gun, float length) {
    Catch c{kEnterReach, kEnterCos, kBackOut, kRearm, kStray, length - gun.latch, kFinish, false};
    if (gun.enterReach > 0.0f && std::isfinite(gun.enterReach)) {
        // (Out again 4.5 cm back along the port's line from where it went on, or 6 cm across it, both by the nose from there: nothing of the reach to
        // clear first, as the first build's base had: it starts at its own place, 0 off. In again only 3 cm further from the mouth than the reach, as the
        // first build's: never back in at once where it came out.)
        c.reach = gun.enterReach;
        c.cosine = gun.enterCos;
        c.backOut = kBackOut;
        c.rearm = gun.enterReach + (kRearm - kEnterReach);
        c.stray = kOwnStray;
        if (gun.catchAt > 0.0f)
            c.at = std::min(gun.catchAt, c.at);
        if (gun.finish > 0.0f)
            c.finish = gun.finish;
        c.own = true;
    }
    return c;
}

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}

// A rigid matrix's inverse.
void InvertRigid(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11]);
    std::memcpy(out, r, sizeof(r));
}

void Transform(const float* m, const float* p, float* out) {
    const float r[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7], m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    std::memcpy(out, r, sizeof(r));
}

// A 3x4 seen in a mirror across x (both its spaces): the right glove's from the left's (handpose::Mirror).
void Mirror(const float* m, float* out) {
    std::memcpy(out, m, 12 * sizeof(float));
    out[1] = -out[1], out[2] = -out[2], out[3] = -out[3], out[4] = -out[4], out[8] = -out[8];
}

bool Finite(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]))
            return false;
    return true;
}

float Distance(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

// The shell's bone on the gun with its base's middle at base and its nose tilted up from the gun's z by tilt (radians, about x), then turned to the gun's
// left by yaw (about y).
void ShellAt(const Gun& gun, const float* base, float tilt, float yaw, float* out) {
    const float c = std::cos(tilt), s = std::sin(tilt);
    // The bone's z onto (0, s, c), its y onto (0, c, -s), its x kept.
    const float r[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, c, s, 0.0f, 0.0f, -s, c, 0.0f};
    std::memcpy(out, r, sizeof(r));
    if (yaw != 0.0f) {
        const float cy = std::cos(yaw), sy = std::sin(yaw);
        const float turn[12] = {cy, 0.0f, sy, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, -sy, 0.0f, cy, 0.0f};
        Compose(turn, r, out);
    }
    float at[3];
    Transform(out, gun.baseOnBone, at);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = base[i] - at[i];
}

// The shell's own line, base to nose, tilted and turned so.
void ShellLine(float tilt, float yaw, float* out) {
    out[0] = std::cos(tilt) * std::sin(yaw), out[1] = std::sin(tilt), out[2] = std::cos(tilt) * std::cos(yaw);
}

// The way's base point, tilt and turn (radians) u along it.
void PathAt(const Gun& gun, float u, float* base, float& tilt, float& yaw) {
    for (int k = 0; k + 1 < gun.keys; ++k) {
        const float length = Distance(gun.keyBase[k], gun.keyBase[k + 1]);
        if (u <= length || k + 2 == gun.keys) {
            const float t = length > 1e-6f ? std::clamp(u / length, 0.0f, 1.0f) : 0.0f;
            for (int i = 0; i < 3; ++i)
                base[i] = gun.keyBase[k][i] + (gun.keyBase[k + 1][i] - gun.keyBase[k][i]) * t;
            tilt = (gun.keyTilt[k] + (gun.keyTilt[k + 1] - gun.keyTilt[k]) * t) * kPi / 180.0f;
            yaw = (gun.keyYaw[k] + (gun.keyYaw[k + 1] - gun.keyYaw[k]) * t) * kPi / 180.0f;
            return;
        }
        u -= length;
    }
    std::memcpy(base, gun.keyBase[0], 3 * sizeof(float));
    tilt = gun.keyTilt[0] * kPi / 180.0f;
    yaw = gun.keyYaw[0] * kPi / 180.0f;
}

// The point of the way nearest p, within [from, to] along it: how far along, and how far off.
float NearestOnPath(const Gun& gun, const float* p, float from, float to, float& off) {
    float best = from, bestOff = 1e9f, at = 0.0f;
    for (int k = 0; k + 1 < gun.keys; ++k) {
        const float* a = gun.keyBase[k];
        const float* b = gun.keyBase[k + 1];
        const float length = Distance(a, b);
        if (length > 1e-6f && at + length >= from && at <= to) {
            float t = ((p[0] - a[0]) * (b[0] - a[0]) + (p[1] - a[1]) * (b[1] - a[1]) + (p[2] - a[2]) * (b[2] - a[2])) / (length * length);
            t = std::clamp(t, std::max(0.0f, (from - at) / length), std::min(1.0f, (to - at) / length));
            const float q[3] = {a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t};
            if (const float d = Distance(p, q); d < bestOff)
                bestOff = d, best = at + t * length;
        }
        at += length;
    }
    off = bestOff;
    return best;
}

// The first stretch's direction (the port's line at the mouth).
void FirstWay(const Gun& gun, float* way) {
    const float* a = gun.keyBase[0];
    const float* b = gun.keyBase[1];
    const float l = Distance(a, b);
    for (int i = 0; i < 3; ++i)
        way[i] = l > 1e-6f ? (b[i] - a[i]) / l : (i == 1 ? 1.0f : 0.0f);
}

// The shell's bone on the gun u along the way; under 0: short of the mouth, back down the port's line from the way's start, turned as at the start.
void ShellOnWay(const Gun& gun, float u, float* out) {
    ShellOnPath(gun, u, out);
    if (u < 0.0f) {
        float way[3];
        FirstWay(gun, way);
        out[3] += way[0] * u, out[7] += way[1] * u, out[11] += way[2] * u;
    }
}

// Where the hand has the shell along the way (its base at `base` on the gun), looked for within 3 cm of `around`: over 0 on the way, under 0 short of the
// mouth (back down the port's line from the way's start); off: how far from the way.
float AlongWay(const Gun& gun, const float* base, float around, float length, float& off) {
    const float at = std::max(around, 0.0f);
    const float along = NearestOnPath(gun, base, std::max(0.0f, at - 0.03f), std::min(length, at + 0.03f), off);
    if (along > 0.0f)
        return along;
    float way[3];
    FirstWay(gun, way);
    const float* a = gun.keyBase[0];
    const float ahead = (base[0] - a[0]) * way[0] + (base[1] - a[1]) * way[1] + (base[2] - a[2]) * way[2];
    return std::min(ahead, 0.0f);
}

// Whether a glove of side's on the gun has its palm up: the bolt handle taken so is taken from below, else over the top.
bool PalmUp(int side, const float* glove) {
    const float palm[3] = {side == 1 ? -kPalmInGlove[0] : kPalmInGlove[0], kPalmInGlove[1], kPalmInGlove[2]};
    return glove[4] * palm[0] + glove[5] * palm[1] + glove[6] * palm[2] > kPalmUnder;
}

void FromNeck(const Frame& f, const float* gripRoom, float* out) {
    const float forward[3] = {-std::sin(f.yaw), 0.0f, -std::cos(f.yaw)};
    const float right[3] = {std::cos(f.yaw), 0.0f, -std::sin(f.yaw)};
    const float d[3] = {gripRoom[0] - f.neck[0], gripRoom[1] - f.neck[1], gripRoom[2] - f.neck[2]};
    out[0] = d[0] * right[0] + d[2] * right[2];
    out[1] = d[1];
    out[2] = d[0] * forward[0] + d[2] * forward[2];
}

struct Hand {
    bool pressed = false;       // its grip or trigger held (with the hysteresis)
    bool known = false;         // ... seen once (a hand that arrives squeezed is no fresh squeeze)
    bool onRelease = false;     // it pressed the release this visit (off it and on again presses again)
    bool haveTouch = false;     // lastTouch is last frame's
    float lastTouch[3] = {};    // its nearest touch to the release last frame, on the gun
    float poke = 0.0f;          // its touch's speed on the gun lately (m/s), and how long ago
    float pokeAge = 1e9f;
    float sincePort = 1e9f;     // s since it laid a shell into the ejection port
};

struct State {
    Hand hand[2];
    // A shell in the hand at work.
    bool have = false;
    int side = 0;
    // Shell by shell (SetOwnHold's other): the gun whose shells are counted, and how many have been taken on it since its first (even: in its own hold,
    // odd: in the other). A new life, another gun, start again with its own.
    const Gun* mixGun = nullptr;
    int mixTaken = 0;
    bool onLine = false;        // ... on the way in through the loading port
    float u = 0.0f;
    bool caught = false;        // ... past the latch
    bool rearm = false;         // a shell pulled out or knocked back: not in again until it's been taken away
    float entryNose[3] = {};    // a gun's own catch: the hand's shell's nose on the gun as it went onto the way, and where on the way it went on
    float entryU = 0.0f;
    float roll = 0.0f;          // ... and its turn about the shell's line against the way's (Gun::keepRoll; else 0)
    float shellRoom[12] = {};   // its bone in the room as last known (a hand unseen keeps it there)
    bool haveRoom = false;
    float lastAt[3] = {};       // ... its base there a frame ago, and that frame's length (its speed when let go of)
    float lastDt = 0.0f;
    bool haveLast = false;
    float velocity[3] = {};
    float lostFor = 0.0f;
    float outFor = 0.0f;
    float glove = 0.0f;         // the hand's glove on the gun, eased
    float gloveOnGun[12] = {};
    float fingers = 0.0f;       // the pinch, eased
    // The bolt handle.
    int handle = -1;            // the side holding it
    bool fromLocked = false;
    float grabZ = 0.0f;         // the hand's middle along the gun as it took it, and the bolt's place then
    float pull0 = 0.0f;
    float pull = 0.0f, pullMost = 0.0f;
    float handleLost = 0.0f;
    float gloveOnKnob[12] = {}; // the glove on the gun with the bolt home: the gun's own hand on its handle (HandleGlove), or as it took the knob
    const float (*handleFingers)[12] = nullptr;  // ... that hand's fingers (none: a fist), and how far in, its thumb apart
    float handleShare = 0.0f, handleThumb = 0.0f;
    bool comingOff = false;     // let go of, the glove still on its way from the handle to the hand
    // The bolt as drawn.
    float bolt = 0.0f;
    int boltWait = 0;           // frames it waits where it is for the count's answer to a rack
    bool cleared = true;
    // The forgiving catch's (Gun::port with Frame::forgiving).
    bool forg = false;          // the shell on the way went on under it
    float pullT = 0.0f, pullFor = 0.0f;  // its pull onto the way: how long it takes, how long since it began
    // (A gun's own hand's pull, TurnFirst: how long it turns, where it went on, and the turn it goes to, its sign as it began (TurnInPlace); then whether
    // it's on its way up from there, since when in the pull, and from how far off its place on the way, on the gun.)
    float turnT = 0.0f;
    float turnTo[4] = {};
    bool rising = false;
    float riseAt = 0.0f, riseFrom[3] = {};
    float handOnGun[12] = {};   // the hand's shell on the gun, as last seen (the pull's start)
    float entryOnGun[12] = {};  // ... as it went on (the hand's turn since)
    float lastH[3] = {};        // the hand's middle on the gun a frame ago
    float D[3] = {};            // ... its way since it went on, the tracking's jumps left out
    float aMost = 0.0f;         // ... the furthest along the port's line that has taken it
    bool pushOn = true;         // ... near enough its line up the way for its push to count
    float N0[3] = {};           // the hand's shell's nose on the gun as it went on
    float uMost = 0.0f;         // the furthest up the way it has been pushed
    int outFrames = 0;          // frames past an out limit in a row, and how long
    float outTime = 0.0f;
    int tries = 0;              // times on the way since it was taken
    float sinceTake = 0.0f, onWayFor = 0.0f;
    bool waitOut = false, leftSince = false;  // pulled out: in again once its nose has left the catch, or kRearmFor later at the opening
    float sinceOut = 0.0f;
    bool knockWait = false;     // a full tube's knock: again only once the nose has been kKnockAway from the mouth
    float searchFor = 0.0f;     // s its nose has been near the mouth without going on, and whether that's been said
    bool searchSaid = false;
    bool haveNearest = false;   // its nearest approach to the mouth since the take (or the last pull-out)
    Near nearest;
    float nearestAt = 0.0f;
    // A shell going home by itself, let go of at the port or caught: drawn only (counted as it was let go of, or caught), its own roll about its line
    // kept against the way's (slideTwist: OnWayTwisted).
    bool slide = false;
    float slideFrom[12] = {};
    float slideTwist[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    float slideU = 0.0f, slideFor = 0.0f, slideT = 0.0f;
    float slideTurn = -1.0f;    // ... a gun's own hand going with it: the first of slideT, turned in place, then brought up (SlidePlace); under 0: none's
    bool slideNext = false;     // ... that begins with the next frame (in the one it's let go of in the pull onto the way has moved it already)
    bool slideSaid = false;     // ... its click said (r.caught: as it passes the catch, or as it was caught)
    // A release eased: the glove of easeSide back from where it was drawn onto the hand, by the pull's own law (StartEase, Eased).
    bool ease = false;
    // ... with a gun's own hand (OwnHold): not begun yet, the hand on the shell it let go of till that's out of its fingers (SlideOn) and the player's isn't
    // pushed on up past it (PushedPast); then its fingers kept closed as they are till it's kLeaveGap from where it left the shell (leftAt: the glove's
    // middle there, on the gun), or kLeaveMost has gone by.
    bool stay = false, leaving = false;
    float leftAt[3] = {}, leftFor = 0.0f;
    int easeSide = 0;
    float easeGap[3] = {};      // the drawn glove's middle from the hand's, on the gun, as it began
    float easeTurn[4] = {1, 0, 0, 0};  // ... and its turn from the hand's (w, x, y, z)
    float easeT = 0.0f, easeFor = 0.0f;
    // Each hand's grip and trigger lately (the let-go's lines).
    float clock = 0.0f;
    float ringAt[2][kRing] = {}, ringGrip[2][kRing] = {}, ringTrigger[2][kRing] = {};
    int ringNext[2] = {};
    // The glove of the hand at work as drawn and as tracked a frame ago, on the gun (Result::gloveStep).
    bool haveStep = false;
    int stepSide = 0;
    float stepDrawn[12] = {}, stepHand[12] = {};
};
State g;

float g_inGlove[2][12] = {};  // the shell's bone in each glove's bind space, as fitted (the M1014's shell: its base at kHoldBase on its bone)
const float (*g_fingers)[12] = nullptr;
bool g_haveHold = false;
// ... and for the gun in use: its own shell's bone held by the same base (a gun whose shell's base lies elsewhere on its bone, the 870's).
float g_inGloveGun[2][12] = {};
const Gun* g_holdGun = nullptr;
// A gun's own hand on its shell (SetOwnHold): the one in use (the shell in the hand's, or the last one's), the ones told last, and those as UseHold took
// them once the hand had no shell and eased off none: the gun's own, and the other its shells take by turns with it (TakeHold).
const OwnHold* g_own = nullptr;
const OwnHold* g_ownTold = nullptr;
const OwnHold* g_otherTold = nullptr;
const OwnHold* g_ownSet = nullptr;
const OwnHold* g_otherSet = nullptr;
// ... of the gun in use (g_holdGun), or none: its shell in the pinch.
const OwnHold* OwnNow() {
    return g_own && g_holdGun && g_own->gun == g_holdGun ? g_own : nullptr;
}

// A gun's own catch: where the hand has the shell along the way, from where it went on by its nose's way along the port's line since (the way's first
// stretch: up and forward, as the game's own shell goes up the 870's port, 35 degrees up from its bore); off: the nose's way across that line. However
// the shell is turned in the hand (up to the catch's 75 degrees from the way), the hand's push up the port counts, not where its base lies: by its base,
// a shell turned 62 degrees from the way with its nose at the mouth lies 6.6 cm off the way, 9.3 with its nose 4 cm short (thrown off it at once).
float AlongFromEntry(const Gun& gun, const float* nose, float& off) {
    float way[3];
    FirstWay(gun, way);
    const float d[3] = {nose[0] - g.entryNose[0], nose[1] - g.entryNose[1], nose[2] - g.entryNose[2]};
    const float along = d[0] * way[0] + d[1] * way[1] + d[2] * way[2];
    const float across[3] = {d[0] - along * way[0], d[1] - along * way[1], d[2] - along * way[2]};
    off = std::sqrt(across[0] * across[0] + across[1] * across[1] + across[2] * across[2]);
    return g.entryU + along;
}

// ---- The forgiving catch (Gun::port, Frame::forgiving) ----
bool HasPort(const Gun& gun) {
    const Gun::Port& p = gun.port;
    return p.y > 0.0f && std::isfinite(p.y) && p.x1 > p.x0 && p.z1 > p.z0 && p.catchAt > 0.0f && p.finish > 0.0f;
}
float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
// The mouth (the nose's place at the way's start) and the nose's z at the way's end.
void MouthNose(const Gun& gun, float* out) {
    float on[12];
    ShellOnPath(gun, 0.0f, on);
    Transform(on, gun.noseOnBone, out);
}
float EndNoseZ(const Gun& gun) {
    float on[12], nose[3];
    ShellOnPath(gun, PathLength(gun), on);
    Transform(on, gun.noseOnBone, nose);
    return nose[2];
}
float Outside(float v, float lo, float hi) {
    return std::fmax(std::fmax(lo - v, v - hi), 0.0f);
}
// A nose from the opening (its rectangle in the underside; over the underside it counts by the sides alone) ...
float FromOpening(const Gun::Port& p, const float* n) {
    const float dx = Outside(n[0], p.x0, p.x1), dz = Outside(n[2], p.z0, p.z1), under = std::fmax(p.y - n[1], 0.0f);
    return std::sqrt(dx * dx + dz * dz + under * under);
}
// ... and from the port (the opening and the receiver over it, kColumn up, as far forward as the way's end).
float FromPort(const Gun& gun, const float* n) {
    const Gun::Port& p = gun.port;
    const float dx = Outside(n[0], p.x0, p.x1), dz = Outside(n[2], p.z0, std::fmax(p.z1, EndNoseZ(gun))), dy = Outside(n[1], p.y, p.y + kColumn);
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
// Under the opening (the catch's place, grown by `grow`), or in the port over it (PushPlace: the catch grown by kGrace, a nose pulled out has left it).
bool BeneathPlace(const Gun::Port& p, const float* n, float grow, const char** why) {
    const char* w = "";
    const float under = p.y - n[1], dx = Outside(n[0], p.x0, p.x1), dz = Outside(n[2], p.z0, p.z1);
    if (under > kUnder + grow)
        w = "too far under the port";
    else if (dx > kAside + grow)
        w = "too far to the side of the port";
    else if (dz > kEnds + grow)
        w = n[2] < p.z0 ? "too far behind the port" : "too far in front of the port";
    else if (FromOpening(p, n) > kNear + grow)
        w = "too far from the port";
    else if (std::fabs(n[0]) > p.wall && under < kWallUnder - grow)
        w = "beside the receiver's wall";
    if (why)
        *why = w;
    return !*w;
}
bool InColumn(const Gun& gun, const float* n, float grow) {
    const Gun::Port& p = gun.port;
    return n[1] > p.y && n[1] <= p.y + kColumn + grow && Outside(n[0], p.x0, p.x1) <= grow && Outside(n[2], p.z0, EndNoseZ(gun)) <= grow;
}
bool PushPlace(const Gun& gun, const float* n) {
    return (n[1] <= gun.port.y + kPlate + kGrace && BeneathPlace(gun.port, n, kGrace, nullptr)) || InColumn(gun, n, kGrace);
}
// kHigh: up in the port past where a push is still needed: never on, but let go of there it slides in (from u).
enum class At { kNo, kBeneath, kInPort, kHigh };
bool Takes(At at) {
    return at == At::kBeneath || at == At::kInPort;
}
// The way's nose u along it, and its height (the way rises all its first stretch); the furthest place along it, by `step` up to `to`, whose nose is no
// higher than y.
void WayNose(const Gun& gun, float u, float* n) {
    float on[12];
    ShellOnPath(gun, u, on);
    Transform(on, gun.noseOnBone, n);
}
float WayNoseY(const Gun& gun, float u) {
    float n[3];
    WayNose(gun, u, n);
    return n[1];
}
float PlaceForHeight(const Gun& gun, float y, float to, float step) {
    float best = 0.0f;
    for (int k = 1; k <= 400; ++k) {
        const float uk = std::min(step * static_cast<float>(k), to);
        if (WayNoseY(gun, uk) > y)
            break;
        best = uk;
        if (uk >= to)
            break;
    }
    return best;
}
// The catch's rule: whether a shell (base, nose, unit axis on the gun) goes onto the way, where on it (u), and where it is against the port.
At Where(const Gun& gun, const float* base, const float* nose, const float* axis, bool portOpen, float& u, Near* nearOut) {
    const Gun::Port& p = gun.port;
    float way[3], mouth[3];
    FirstWay(gun, way);
    MouthNose(gun, mouth);
    Near n;
    n.fromMouth = Distance(nose, mouth);
    n.left = nose[0] - mouth[0], n.up = nose[1] - mouth[1], n.ahead = nose[2] - mouth[2];
    n.under = p.y - nose[1];
    n.fromOpening = FromOpening(p, nose);
    const float cw = Dot(axis, way);
    n.offWay = std::acos(std::clamp(cw, -1.0f, 1.0f)) * 180.0f / kPi;
    n.aside = std::asin(std::clamp(std::fabs(axis[0]), 0.0f, 1.0f)) * 180.0f / kPi;
    n.down = std::asin(std::clamp(-axis[1], -1.0f, 1.0f)) * 180.0f / kPi;
    At at = At::kNo;
    const char* why = "";
    u = 0.0f;
    if (!Finite(base, 3) || !Finite(nose, 3) || !Finite(axis, 3)) {
        why = "not a number";
    } else if (nose[1] <= p.y + kPlate) {
        if (BeneathPlace(p, nose, 0.0f, &why))
            at = At::kBeneath;
    } else {
        // Over the underside: only a nose up the port already: within kOwnIn of the way's own nose at the place for its height (never from beside the
        // receiver's walls, nor over the carrier's plate off the way), the shell's line up through the opening. It goes on at that place (never pulled
        // down onto the way: the critic's item 11), at most kOwnShort short of the catch (a push always takes it home; up to kPlate down to there).
        // Higher up the way: kHigh, never on, but let go of there it slides in from its height's place.
        bool through = false;
        if (axis[1] > 0.05f) {
            const float t = (nose[1] - p.y) / axis[1];
            const float x = nose[0] - axis[0] * t, z = nose[2] - axis[2] * t;
            through = Outside(x, p.x0, p.x1) <= kLineSlack && Outside(z, p.z0, p.z1) <= kLineSlack;
        }
        const float upTo = std::max(p.catchAt - kOwnShort, 0.0f);
        const bool high = nose[1] > WayNoseY(gun, upTo) + kPlate;
        const float uh = high ? PlaceForHeight(gun, nose[1], PathLength(gun), 0.002f) : PlaceForHeight(gun, nose[1], upTo, 0.001f);
        float there[3];
        WayNose(gun, uh, there);
        if (std::fabs(nose[0]) > p.wall)
            why = "beside the receiver's wall";
        else if (nose[1] > p.y + kColumn)
            why = "over the receiver";
        else if (Distance(nose, there) > kOwnIn)
            why = "in the receiver, not up the port";
        else if (!through)
            why = "in the receiver, its line not up through the opening";
        else if (high)
            at = At::kHigh, u = uh, why = "up the port past where a push is still needed";
        else
            at = At::kInPort, u = uh;
    }
    if (at != At::kNo) {
        const char* held = why;  // (kHigh's own, kept unless the shell's turn refuses it outright)
        why = "";
        if (std::fabs(axis[0]) > kOwnSide)
            why = "turned too far to the side";
        else if (axis[1] < -kNoseDown)
            why = "nose down";
        else if (axis[2] < -kNoseBack)
            why = "nose back toward the stock";
        else if (base[1] > p.y + kBaseOver)
            why = "its base over the underside (through the gun)";
        else if (cw < kForgiveCos)
            why = "turned too far from the way";
        else if (portOpen && nose[0] < mouth[0] - kOwnPortSide && n.under < kPortSideUnder)
            why = "on the ejection port's side (the action open)";
        if (*why)
            at = At::kNo;
        else
            why = held;
    }
    if (at != At::kInPort && at != At::kHigh)
        u = 0.0f;
    n.why = why;
    if (nearOut)
        *nearOut = n;
    return at;
}
void ShellParts(const Gun& gun, const float* shellGun, float* base, float* nose, float* axis) {
    Transform(shellGun, gun.baseOnBone, base);
    Transform(shellGun, gun.noseOnBone, nose);
    const float span = std::fmax(Distance(base, nose), 1e-6f);
    for (int i = 0; i < 3; ++i)
        axis[i] = (nose[i] - base[i]) / span;
}
// Rotations as quaternions (w, x, y, z), for the pull onto the way.
void ToQuat(const float* m, float* q) {
    const float t = m[0] + m[5] + m[10];
    if (t > 0.0f) {
        const float s = std::sqrt(t + 1.0f) * 2.0f;
        q[0] = 0.25f * s, q[1] = (m[9] - m[6]) / s, q[2] = (m[2] - m[8]) / s, q[3] = (m[4] - m[1]) / s;
    } else if (m[0] > m[5] && m[0] > m[10]) {
        const float s = std::sqrt(1.0f + m[0] - m[5] - m[10]) * 2.0f;
        q[0] = (m[9] - m[6]) / s, q[1] = 0.25f * s, q[2] = (m[1] + m[4]) / s, q[3] = (m[2] + m[8]) / s;
    } else if (m[5] > m[10]) {
        const float s = std::sqrt(1.0f + m[5] - m[0] - m[10]) * 2.0f;
        q[0] = (m[2] - m[8]) / s, q[1] = (m[1] + m[4]) / s, q[2] = 0.25f * s, q[3] = (m[6] + m[9]) / s;
    } else {
        const float s = std::sqrt(1.0f + m[10] - m[0] - m[5]) * 2.0f;
        q[0] = (m[4] - m[1]) / s, q[1] = (m[2] + m[8]) / s, q[2] = (m[6] + m[9]) / s, q[3] = 0.25f * s;
    }
}
void FromQuat(const float* q, float* m) {
    const float w = q[0], x = q[1], y = q[2], z = q[3];
    m[0] = 1 - 2 * (y * y + z * z), m[1] = 2 * (x * y - w * z), m[2] = 2 * (x * z + w * y);
    m[4] = 2 * (x * y + w * z), m[5] = 1 - 2 * (x * x + z * z), m[6] = 2 * (y * z - w * x);
    m[8] = 2 * (x * z - w * y), m[9] = 2 * (y * z + w * x), m[10] = 1 - 2 * (x * x + y * y);
}
float TurnBetween(const float* a, const float* b) {  // degrees
    float qa[4], qb[4];
    ToQuat(a, qa);
    ToQuat(b, qb);
    const float d = std::fabs(qa[0] * qb[0] + qa[1] * qb[1] + qa[2] * qb[2] + qa[3] * qb[3]);
    return 2.0f * std::acos(std::clamp(d, 0.0f, 1.0f)) * 180.0f / kPi;
}
float QuatDot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2] + a[3] * b[3];
}
// Part way (s 0 to 1) from the turn qa to qb at an even rate (so a turn law's peak is the turn's own: a plain blend of the two runs 6 percent faster in its
// middle at 95 degrees), the way round qb's sign has it ...
void SlerpOn(const float* qa, const float* qb, float s, float* q) {
    const float d = QuatDot(qa, qb);
    float wa = 1.0f - s, wb = s;
    if (std::fabs(d) < 0.9995f) {
        const float th = std::acos(std::clamp(d, -1.0f, 1.0f)), sa = std::sin(th);
        wa = std::sin((1.0f - s) * th) / sa, wb = std::sin(s * th) / sa;
    }
    float l = 0.0f;
    for (int i = 0; i < 4; ++i)
        q[i] = qa[i] * wa + qb[i] * wb, l += q[i] * q[i];
    l = std::sqrt(std::fmax(l, 1e-12f));
    for (int i = 0; i < 4; ++i)
        q[i] /= l;
}
// ... or along the shortest arc.
void Slerp(const float* qa, const float* qb, float s, float* q) {
    const float sign = QuatDot(qa, qb) < 0.0f ? -1.0f : 1.0f;
    const float to[4] = {qb[0] * sign, qb[1] * sign, qb[2] * sign, qb[3] * sign};
    SlerpOn(qa, to, s, q);
}
// The shell's bone part way from a to b (s 0 to 1), moved about its own middle.
void Blend(const Gun& gun, const float* a, const float* b, float s, float* out) {
    const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
    float pa[3], pb[3], qa[4], qb[4], q[4];
    Transform(a, mid, pa);
    Transform(b, mid, pb);
    ToQuat(a, qa);
    ToQuat(b, qb);
    Slerp(qa, qb, s, q);
    FromQuat(q, out);
    float at[3];
    out[3] = out[7] = out[11] = 0.0f;
    Transform(out, mid, at);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = pa[i] + (pb[i] - pa[i]) * s - at[i];
}
float Smooth(float s) {
    s = std::clamp(s, 0.0f, 1.0f);
    return s * s * (3.0f - 2.0f * s);
}
// The hand's middle in its glove's bind space (the right glove's bind space is the left's mirrored), and on the gun.
void MiddleBind(int side, float* out) {
    out[0] = side == 1 ? -kHandInGlove[0] : kHandInGlove[0], out[1] = kHandInGlove[1], out[2] = kHandInGlove[2];
}
// Every drawn move's law (the pull onto the way, a slide, a release eased): long enough that nothing of it goes faster than 0.72 m/s or 940 degrees a second
// at its smoothstep's peak, 1 cm and 13 degrees a frame at 72 Hz. `path`: the farthest any point of the shell or the glove on it goes, its pivot's way and
// the arc of the farthest point about it (m); `turn` (degrees).
float LawTime(float path, float turn, float most) {
    const float t = std::fmax(std::fmax(kPullLeast, kPullPerMetre * path), kPullPerDegree * turn);
    return std::isfinite(t) ? std::min(t, most) : kPullLeast;
}
// The hand's middle on the shell's bone, as `side`'s glove holds it (the gun in use's hold).
void MiddleInShell(int side, float* out) {
    float inverse[12], bind[3];
    InvertRigid(g_inGloveGun[side & 1], inverse);
    MiddleBind(side & 1, bind);
    Transform(inverse, bind, out);
}
// The pull onto the way (side: the glove rides the shell) or a slide (side -1, the shell alone; a gun's own hand rides it there): its time by the law, the
// shell turned about its middle (Blend) so its base and nose, and the glove's middle, go at most its middle's way and their arcs about it. turnT, where
// asked for (TurnFirst): the turn by itself, its middle still, and then its middle's way, one after the other; turnT the turn's own time.
float PullTime(const Gun& gun, const float* from, const float* to, int side, float* turnT = nullptr) {
    const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
    float a[3], b[3];
    Transform(from, mid, a);
    Transform(to, mid, b);
    const float turn = TurnBetween(from, to);
    float r = Distance(mid, gun.baseOnBone);
    if (side >= 0) {
        float middle[3];
        MiddleInShell(side, middle);
        r = std::fmax(r, Distance(mid, middle));
    }
    const float arc = r * turn * kPi / 180.0f;
    if (turnT) {
        *turnT = turn > 0.5f ? LawTime(arc, turn, kPullMost) : 0.0f;
        return *turnT + LawTime(Distance(a, b), 0.0f, kPullMost);
    }
    return LawTime(Distance(a, b) + arc, turn, kPullMost);
}
void MiddleOnGun(int side, const float* glove, const float* toGun, float* out) {
    float bind[3], view[3];
    MiddleBind(side, bind);
    Transform(glove, bind, view);
    Transform(toGun, view, out);
}
// Why a shell placed and turned to go on doesn't (for the log).
const char* HeldBack(const Frame& f, bool armed) {
    return f.gameReload ? "the game's own reload asked for (X held)"
           : !f.canLoad ? (f.tubeFull ? "the tube full" : "no shells at the belly")
           : !armed     ? "just pulled out: in again once taken away, or at the opening 0.3 s later"
                        : "";
}
// The least turn (3x3, rows) that takes the line a onto the line b (both of length 1).
void LeastTurn(const float* a, const float* b, float* m) {
    const float c = Dot(a, b);
    if (!(c > -0.9999f)) {  // (opposite, or not a number: half a turn about a line across a)
        float p[3] = {0.0f, -a[2], a[1]};
        if (Dot(p, p) < 1e-4f)
            p[0] = a[2], p[1] = 0.0f, p[2] = -a[0];
        const float l = std::sqrt(std::fmax(Dot(p, p), 1e-12f));
        for (float& v : p)
            v /= l;
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                m[i * 3 + j] = 2.0f * p[i] * p[j] - (i == j ? 1.0f : 0.0f);
        return;
    }
    const float v[3] = {a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]};
    const float k = 1.0f / (1.0f + c);
    m[0] = 1.0f - k * (v[1] * v[1] + v[2] * v[2]), m[1] = -v[2] + k * v[0] * v[1], m[2] = v[1] + k * v[0] * v[2];
    m[3] = v[2] + k * v[0] * v[1], m[4] = 1.0f - k * (v[0] * v[0] + v[2] * v[2]), m[5] = -v[0] + k * v[1] * v[2];
    m[6] = -v[1] + k * v[0] * v[2], m[7] = v[0] + k * v[1] * v[2], m[8] = 1.0f - k * (v[0] * v[0] + v[1] * v[1]);
}
// The shell's bone on the gun u along the way (under 0 short of the mouth), turned about its own line by `twist` (3x3: a turn about the bone's z, its
// line): the shell where the way has it, rolled as the hand rolls it.
void OnWayTwisted(const Gun& gun, float u, const float* twist, float* out) {
    float way[12], base[3], at[3];
    ShellOnWay(gun, u, way);
    Transform(way, gun.baseOnBone, base);
    float r[12] = {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = way[i * 4] * twist[j] + way[i * 4 + 1] * twist[3 + j] + way[i * 4 + 2] * twist[6 + j];
    Transform(r, gun.baseOnBone, at);
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = base[i] - at[i];
    std::memcpy(out, r, sizeof(r));
}
// The hand's own roll of its shell about the shell's line, against the way's at u: the shell in the hand turned onto the way's line there by the least
// turn, its roll then taken from the way's (the turn about the bone's z that OnWayTwisted takes). The glove drawn on the way keeps the hand's twist.
void TwistOf(const Gun& gun, float u, const float* handOnGun, float* twist) {
    float way[12], q[9], rd[9];
    ShellOnWay(gun, u, way);
    const float aw[3] = {way[2], way[6], way[10]}, ah[3] = {handOnGun[2], handOnGun[6], handOnGun[10]};
    LeastTurn(ah, aw, q);
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            rd[i * 3 + j] = q[i * 3] * handOnGun[j] + q[i * 3 + 1] * handOnGun[4 + j] + q[i * 3 + 2] * handOnGun[8 + j];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            twist[i * 3 + j] = way[i] * rd[j] + way[4 + i] * rd[3 + j] + way[8 + i] * rd[6 + j];
    if (!Finite(twist, 9)) {
        const float none[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        std::memcpy(twist, none, sizeof(none));
    }
}
// A gun's own hand on its shell (OwnHold), as it's drawn on the way: no further up it than upTo, nor back down the port's line than downTo (elsewhere than
// with it: where the push has it) ...
float DrawnUp(float u) {
    const OwnHold* own = OwnNow();
    return own ? std::fmin(std::fmax(u, -own->downTo), own->upTo) : u;
}
void RollTurn(float degrees, float* twist) {
    const float c = std::cos(degrees * kPi / 180.0f), s = std::sin(degrees * kPi / 180.0f);
    const float turn[9] = {c, -s, 0, s, c, 0, 0, 0, 1};
    std::memcpy(twist, turn, sizeof(turn));
}
// ... and its roll about the shell's line (TwistOf's turn) the hand's own only within rollBy of the game's own there: past it, held at that, eased back to
// the middle from a quarter turn off to a half (so a hand rolled on past half a turn never flips from one side to the other).
void HoldRoll(int side, float* twist) {
    const OwnHold* own = OwnNow();
    if (!own)
        return;
    const float middle = own->roll[side & 1];
    float off = std::atan2(twist[3] - twist[1], twist[0] + twist[4]) * 180.0f / kPi - middle;
    off -= 360.0f * std::round(off / 360.0f);
    const float most = own->rollBy * std::fmin(1.0f, (180.0f - std::fabs(off)) / 90.0f);
    RollTurn(middle + (std::isfinite(off) ? std::clamp(off, -most, most) : 0.0f), twist);
}
// Degrees between two shells' lines (their bones' z).
float LinesApart(const float* a, const float* b) {
    const float c = a[2] * b[2] + a[6] * b[6] + a[10] * b[10];
    return std::acos(std::clamp(c, -1.0f, 1.0f)) * 180.0f / kPi;
}
// The turn, s of it done (0 to 1): from `from` to `to`'s turn, the shell's middle still where `from` has it. kept (where given; all 0 as it begins): the
// turn it goes to, its sign as it began: a hand rolled near half a turn from the game's that rolls on past it meanwhile is still turned the way round it
// began, longer (by the shorter way chosen again each frame, the glove went over to the other way's place in one: 12.6 cm).
void TurnInPlace(const Gun& gun, const float* from, const float* to, float s, float* kept, float* out) {
    const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
    float qa[4], qb[4], q[4], a[3], at[3], m[12] = {};
    ToQuat(from, qa);
    ToQuat(to, qb);
    if (QuatDot(qb, kept && QuatDot(kept, kept) > 0.5f ? kept : qa) < 0.0f)
        for (float& v : qb)
            v = -v;
    if (kept)
        std::memcpy(kept, qb, sizeof(qb));
    SlerpOn(qa, qb, s, q);
    FromQuat(q, m);
    Transform(from, mid, a);
    Transform(m, mid, at);
    for (int i = 0; i < 3; ++i)
        m[i * 4 + 3] = a[i] - at[i];
    std::memcpy(out, m, sizeof(m));
}
// A gun's own hand pulled onto the way (`way`: its place there now): turned first, its shell's middle still where it went on, then brought up onto the
// way, each by the law. Both at once, a hand rolled 30 degrees off the game's is at the port before it has turned, and a fingertip goes through the gun's
// underside on its way round. The hand may push on while it turns: how far it has to come up (and so how long) is taken as it starts up, and from there
// it goes up with the hand's own push.
void TurnFirst(const Gun& gun, const float* way, float* out) {
    const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
    if (!g.rising && g.pullFor >= g.turnT) {
        float from[3], to[3];
        Transform(g.entryOnGun, mid, from);
        Transform(way, mid, to);
        g.rising = true, g.riseAt = g.pullFor;
        for (int i = 0; i < 3; ++i)
            g.riseFrom[i] = from[i] - to[i];
        g.pullT = g.riseAt + LawTime(Distance(from, to), 0.0f, kPullMost);
    }
    if (!g.rising) {
        TurnInPlace(gun, g.entryOnGun, way, Smooth(g.pullFor / g.turnT), g.turnTo, out);
        return;
    }
    const float left = 1.0f - Smooth((g.pullFor - g.riseAt) / (g.pullT - g.riseAt));
    std::memcpy(out, way, 12 * sizeof(float));
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += g.riseFrom[i] * left;
}
// The shell on the way as drawn: where the way has it, rolled as the hand has it (TwistOf), pulled from the hand's onto it over pullT. (A gun's own hand
// on its shell: no further up than it may be drawn, nor back, its roll held to the game's own there: DrawnUp, HoldRoll; its pull TurnFirst's.)
void ForgDrawn(const Gun& gun, float* out) {
    float twist[9], way[12];
    const float u = DrawnUp(g.u);
    TwistOf(gun, u, g.handOnGun, twist);
    HoldRoll(g.side, twist);
    OnWayTwisted(gun, u, twist, way);
    if (OwnNow() && g.pullT > 0.0f && (!g.rising || g.pullFor < g.pullT))
        TurnFirst(gun, way, out);
    else if (!OwnNow() && g.pullT > 0.0f && g.pullFor < g.pullT)
        Blend(gun, g.handOnGun, way, Smooth(g.pullFor / g.pullT), out);
    else
        std::memcpy(out, way, sizeof(way));
}
// A shell going home by itself (let go of at the port, or caught): drawn only, counted already. From `from` (on the gun) onto the way at u0 by the pull's
// own law (none when it's there already), its roll about its line kept, then on up it at the gun's own pace; its click (r.caught) as it passes the catch,
// unless said already.
// (A gun's own hand on its shell, of `side`: it stays on it, its fingers closed, till the shell has gone out of them: g.stay, below. So it's turned first
// and then brought up, as TurnFirst does, each by the law for the hand on it, not for the shell alone; and that hand is on the shell from here on, however
// long this frame is: a frame of 80 ms and more has the shell on the way and out of its fingers at once, and the hand eased back from wherever it was drawn
// the shell before.)
void SlideOn(const Gun& gun, int side, const float* from, float u0, bool said) {
    g.slide = true;
    g.slideSaid = said;
    std::memcpy(g.slideFrom, from, sizeof(g.slideFrom));
    g.slideU = u0, g.slideFor = 0.0f;
    TwistOf(gun, u0, from, g.slideTwist);
    HoldRoll(side, g.slideTwist);
    float to[12], d = 0.0f;
    OnWayTwisted(gun, u0, g.slideTwist, to);
    for (int i = 0; i < 12; ++i)
        d = std::fmax(d, std::fabs(to[i] - from[i]));
    g.slideT = d < 1e-4f ? 0.0f : PullTime(gun, from, to, -1);  // (already on the way as drawn: straight on up it)
    g.slideTurn = -1.0f;
    if (OwnNow()) {
        float inverse[12];
        g.stay = g.ease = true, g.easeSide = side;
        g.slideTurn = 0.0f;
        if (g.slideT > 0.0f)
            g.slideT = PullTime(gun, from, to, side, &g.slideTurn), g.slideNext = true;
        InvertRigid(g_inGloveGun[side & 1], inverse);
        Compose(from, inverse, g.gloveOnGun);
    }
}
// Where a slide has its shell now, whose place on the way is `to`.
void SlidePlace(const Gun& gun, const float* to, float* out) {
    if (g.slideTurn < 0.0f) {
        Blend(gun, g.slideFrom, to, g.slideT > 0.0f ? Smooth(g.slideFor / g.slideT) : 1.0f, out);
    } else if (g.slideFor < g.slideTurn) {
        TurnInPlace(gun, g.slideFrom, to, Smooth(g.slideFor / g.slideTurn), nullptr, out);
    } else {
        const float mid[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
        const float left = g.slideFor < g.slideT ? 1.0f - Smooth((g.slideFor - g.slideTurn) / (g.slideT - g.slideTurn)) : 0.0f;
        float from[3], at[3];
        Transform(g.slideFrom, mid, from);
        Transform(to, mid, at);
        std::memcpy(out, to, 12 * sizeof(float));
        for (int i = 0; i < 3; ++i)
            out[i * 4 + 3] += (from[i] - at[i]) * left;
    }
}
// Let go of at the loading port: it slides home by itself, counted now (the count's room right at once), its click as it passes the catch.
void SlideIn(Result& r, const Gun& gun, int side, const float* from, float u0) {
    r.slidIn = r.loaded = true;
    r.tries = g.tries;
    SlideOn(gun, side, from, u0, false);
    g.have = false, g.onLine = false, g.caught = false, g.haveRoom = false, g.haveLast = false, g.forg = false;
}
// A release eased (pulled out, caught, let go of on the way, left for the ejection port): the glove of `side` from where it's drawn (`drawn`, on the gun)
// back onto the hand (`hand`, on the gun, this frame's): its middle's gap and its turn taken out by the pull's own law (Eased). Says the gap and turn.
void StartEase(int side, const float* drawn, const float* hand, float& gap, float& turn) {
    float bind[3], md[3], mh[3];
    MiddleBind(side, bind);
    Transform(drawn, bind, md);
    Transform(hand, bind, mh);
    for (int i = 0; i < 3; ++i)
        g.easeGap[i] = md[i] - mh[i];
    float o[12] = {};  // the drawn glove's turn from the hand's: drawn times the hand's transposed
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            o[i * 4 + j] = drawn[i * 4] * hand[j * 4] + drawn[i * 4 + 1] * hand[j * 4 + 1] + drawn[i * 4 + 2] * hand[j * 4 + 2];
    ToQuat(o, g.easeTurn);
    float l = 0.0f;
    for (const float v : g.easeTurn)
        l += v * v;
    l = std::sqrt(std::fmax(l, 1e-12f));
    for (float& v : g.easeTurn)
        v /= l;
    if (g.easeTurn[0] < 0.0f)
        for (float& v : g.easeTurn)
            v = -v;
    gap = std::sqrt(Dot(g.easeGap, g.easeGap));
    turn = 2.0f * std::acos(std::clamp(g.easeTurn[0], 0.0f, 1.0f)) * 180.0f / kPi;
    // (Turned about the glove's middle: a shell in the hand, its base and nose, go the arcs about it too.)
    const Gun* gun = g_holdGun ? g_holdGun : &kM1014;
    float middle[3];
    MiddleInShell(side, middle);
    const float r = std::fmax(Distance(middle, gun->baseOnBone), Distance(middle, gun->noseOnBone));
    g.easeT = LawTime(gap + r * turn * kPi / 180.0f, turn, kEaseMost);
    g.easeFor = 0.0f;
    g.easeSide = side;
    g.ease = Finite(g.easeGap, 3) && Finite(g.easeTurn, 4) && (gap > 1e-5f || turn > 0.01f);
    if (!g.ease)
        g.glove = 0.0f;  // (none to ease, or not a number: the glove is the hand's at once)
    if (!Finite(g.easeGap, 3) || !Finite(g.easeTurn, 4))
        gap = 0.0f, turn = 0.0f;
}
// The glove as drawn while a release eases: the hand's own (on the gun), turned about its middle and moved by what's left of the gap.
void Eased(int side, const float* hand, float* out) {
    const float s = Smooth(g.easeT > 0.0f ? g.easeFor / g.easeT : 1.0f);
    const float none[4] = {1.0f, 0.0f, 0.0f, 0.0f};
    float q[4];
    Slerp(g.easeTurn, none, s, q);
    float turn[12] = {}, bind[3], mh[3];
    FromQuat(q, turn);
    float r[12] = {};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = turn[i * 4] * hand[j] + turn[i * 4 + 1] * hand[4 + j] + turn[i * 4 + 2] * hand[8 + j];
    MiddleBind(side, bind);
    Transform(hand, bind, mh);
    float at[3];
    Transform(r, bind, at);
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = mh[i] + (1.0f - s) * g.easeGap[i] - at[i];
    std::memcpy(out, r, sizeof(r));
}
// The hand (its glove on the gun) pushed on up the port's line past where a gun's own hand on its shell is drawn (`drawn`): the gun's in its way there.
// (Far up it's waited for only in the gun's middle: one beside it is on its way somewhere, the bolt handle. Not waited for there at all, a hand pushed
// straight on 15 cm past took the glove up through the receiver after it, 31 mm in, for 0.3 s.)
bool PushedPast(const Gun& gun, int side, const float* drawn, const float* hand) {
    float bind[3], at[3], now[3], way[3];
    MiddleBind(side, bind);
    Transform(drawn, bind, at);
    Transform(hand, bind, now);
    FirstWay(gun, way);
    const float d[3] = {now[0] - at[0], now[1] - at[1], now[2] - at[2]};
    const float up = Dot(d, way), aside = Dot(d, d) - up * up;
    return up > 0.0f && (up < kPastMost ? aside < kPastSide * kPastSide : aside < kPastIn * kPastIn && Dot(d, d) < kGlueMost * kGlueMost);
}
// This frame's grip and trigger of each hand, and at a let-go: them, and their highest over the kGripFor before.
void NoteGrip(const Frame& f, float dt) {
    g.clock += dt;
    for (int s = 0; s < 2; ++s) {
        const HandIn& in = f.hand[s];
        const int k = g.ringNext[s];
        g.ringAt[s][k] = g.clock;
        g.ringGrip[s][k] = in.tracked && std::isfinite(in.squeeze) ? in.squeeze : 0.0f;
        g.ringTrigger[s][k] = in.tracked && std::isfinite(in.trigger) ? in.trigger : 0.0f;
        g.ringNext[s] = (k + 1) % kRing;
    }
}
void GripAtLetGo(Result& r, const Frame& f, int s) {
    r.grip = std::isfinite(f.hand[s].squeeze) ? f.hand[s].squeeze : 0.0f;
    r.trigger = std::isfinite(f.hand[s].trigger) ? f.hand[s].trigger : 0.0f;
    r.gripMost = r.grip, r.triggerMost = r.trigger;
    for (int k = 0; k < kRing; ++k)
        if (g.ringAt[s][k] > 0.0f && g.clock - g.ringAt[s][k] <= kGripFor)
            r.gripMost = std::fmax(r.gripMost, g.ringGrip[s][k]), r.triggerMost = std::fmax(r.triggerMost, g.ringTrigger[s][k]);
}

// The shell's bone in each glove, for the gun in use (gun) and the hold in use (g_own).
void MakeHold(const Gun* gun) {
    g_holdGun = gun;
    std::memcpy(g_inGloveGun, g_inGlove, sizeof(g_inGloveGun));
    if (!gun)
        return;
    if (const OwnHold* own = OwnNow()) {
        // Its own hand, on its own shell's bone (another gun's, OwnHold::lineUp: on the shell it was fitted on, lined up on this one). The right's is the
        // left's in a mirror: the glove's bind space flipped in x, and the shell about its own line (which lies at baseOnBone's x, not at the bone's 0; the
        // shell's the same either way round it).
        float hold[12];
        std::memcpy(hold, own->shellInGlove, sizeof(hold));
        if (own->lineUp[0] != 0.0f || own->lineUp[1] != 0.0f || own->lineUp[2] != 0.0f) {
            const float move[12] = {1, 0, 0, own->lineUp[0], 0, 1, 0, own->lineUp[1], 0, 0, 1, own->lineUp[2]};
            Compose(own->shellInGlove, move, hold);
        }
        std::memcpy(g_inGloveGun[0], hold, sizeof(g_inGloveGun[0]));
        const float line[12] = {1, 0, 0, -2.0f * gun->baseOnBone[0], 0, 1, 0, 0, 0, 0, 1, 0};
        float mirrored[12];
        Mirror(hold, mirrored);
        Compose(mirrored, line, g_inGloveGun[1]);
        return;
    }
    if (gun->hold) {
        std::memcpy(g_inGloveGun[0], gun->hold, sizeof(g_inGloveGun[0]));
        Mirror(g_inGloveGun[0], g_inGloveGun[1]);
        return;
    }
    const float d[3] = {kHoldBase[0] - gun->baseOnBone[0], kHoldBase[1] - gun->baseOnBone[1], kHoldBase[2] - gun->baseOnBone[2]};
    if (d[0] == 0.0f && d[1] == 0.0f && d[2] == 0.0f)
        return;  // (the M1014's own: as fitted, bit for bit)
    for (int s = 0; s < 2; ++s) {
        // (The right's hold is the left's seen in the mirror across x in both its spaces: its move along the shell's x the other way.)
        const float move[12] = {1, 0, 0, s == 1 ? -d[0] : d[0], 0, 1, 0, d[1], 0, 0, 1, d[2]};
        Compose(g_inGlove[s], move, g_inGloveGun[s]);
    }
}
void UseHold(const Gun* gun) {
    if ((g_ownTold != g_ownSet || g_otherTold != g_otherSet) && !g.have && !g.ease)
        g_ownSet = g_ownTold, g_otherSet = g_otherTold, g_own = g_ownTold, g_holdGun = nullptr;  // (made again below)
    if (gun != g_holdGun)
        MakeHold(gun);
}
// The hold a shell taken now is held in, till it's home, dropped or put back: with another told for the gun (SetOwnHold's other), its own and that by
// turns, shell by shell, counted for each gun from its first (in its own), whichever hand takes it; else its own, as before.
void TakeHold(const Gun* gun) {
    if (!gun || !g_ownSet || !g_otherSet || g_ownSet->gun != gun || g_otherSet->gun != gun)
        return;
    if (g.mixGun != gun)
        g.mixGun = gun, g.mixTaken = 0;
    const OwnHold* hold = g.mixTaken++ % 2 ? g_otherSet : g_ownSet;
    if (hold != g_own) {
        g_own = hold;
        MakeHold(gun);
    }
}

// The shell's bone in the view from this side's glove.
void InHand(int side, const float* glove, float* out) {
    Compose(glove, g_inGloveGun[side & 1], out);
}

void DropFromHand(Result& r, const Frame& f, const float* shellView, bool fromHand) {
    r.letGo = true;
    r.dropFromHand = fromHand;
    std::memcpy(r.dropView, shellView, sizeof(r.dropView));
    float speed = std::sqrt(g.velocity[0] * g.velocity[0] + g.velocity[1] * g.velocity[1] + g.velocity[2] * g.velocity[2]);
    const float scale = fromHand && std::isfinite(speed) ? (speed > kMostThrow ? kMostThrow / speed : 1.0f) : 0.0f;
    for (int i = 0; i < 3; ++i)
        r.dropVelocityRoom[i] = g.velocity[i] * scale;
    (void)f;
    g.have = false, g.onLine = false, g.caught = false, g.haveRoom = false, g.haveLast = false;
}

}  // namespace

float PathLength(const Gun& gun) {
    float length = 0.0f;
    for (int k = 0; k + 1 < gun.keys; ++k)
        length += Distance(gun.keyBase[k], gun.keyBase[k + 1]);
    return length;
}

void ShellOnPath(const Gun& gun, float u, float* out) {
    float base[3], tilt = 0.0f, yaw = 0.0f;
    PathAt(gun, std::clamp(u, 0.0f, PathLength(gun)), base, tilt, yaw);
    ShellAt(gun, base, tilt, yaw, out);
}

void RollShell(const Gun& gun, float roll, float* shell) {
    if (roll == 0.0f)
        return;
    const float c = std::cos(roll), s = std::sin(roll), x = gun.baseOnBone[0], y = gun.baseOnBone[1];
    const float turn[12] = {c, -s, 0.0f, x - c * x + s * y, s, c, 0.0f, y - s * x - c * y, 0.0f, 0.0f, 1.0f, 0.0f};
    float out[12];
    Compose(shell, turn, out);
    std::memcpy(shell, out, sizeof(out));
}

void ShellInPort(const Gun& gun, float* out) {
    ShellAt(gun, gun.portBase, 0.0f, 0.0f, out);
}

void CatchRound(const Gun& gun, float c, float* shellOnGun, float& squeeze, bool& belly) {
    auto ease = [](float from, float to, float now) { return Smooth((now - from) / (to - from)); };
    // A shell's bone with its nose at n, tilted up from the gun's z by `tilt` degrees, then turned `yaw` about y; moved by (x, y, z).
    auto withNose = [&](const float* n, float tilt, float yaw, float x, float y, float z, float* out) {
        const float t = tilt * kPi / 180.0f, w = yaw * kPi / 180.0f;
        const float rx[12] = {1, 0, 0, 0, 0, std::cos(t), std::sin(t), 0, 0, -std::sin(t), std::cos(t), 0};
        const float ry[12] = {std::cos(w), 0, std::sin(w), 0, 0, 1, 0, 0, -std::sin(w), 0, std::cos(w), 0};
        Compose(ry, rx, out);
        float at[3];
        Transform(out, gun.noseOnBone, at);
        out[3] = n[0] - at[0] + x, out[7] = n[1] - at[1] + y, out[11] = n[2] - at[2] + z;
    };
    const Gun::Port& p = gun.port;
    const float n1[3] = {(p.x0 + p.x1) * 0.5f, p.y - 0.035f, p.z0 + 0.006f};
    const float n2[3] = {p.wall + 0.008f, p.y + 0.005f, (p.z0 + p.z1) * 0.5f};
    belly = false;
    squeeze = 0.0f;
    float roll = 0.0f;
    if (c < 1.0f) {  // at the belly: squeezed from 0.5 s
        withNose(n1, 20.0f, 10.0f, 0.10f, -0.25f, -0.25f, shellOnGun), belly = true, squeeze = c > 0.5f ? 1.0f : 0.0f;
    } else if (c < 2.5f) {  // carried to 12 cm straight under its place
        const float s = ease(1.0f, 2.5f, c);
        withNose(n1, 20.0f, 10.0f, 0.10f * (1.0f - s), -0.25f + 0.13f * s, -0.25f * (1.0f - s), shellOnGun), squeeze = 1.0f;
    } else if (c < 3.0f) {  // up to it
        withNose(n1, 20.0f, 10.0f, 0.0f, -0.12f * (1.0f - ease(2.5f, 3.0f, c)), 0.0f, shellOnGun), squeeze = 1.0f;
    } else if (c < 4.0f) {  // held still
        withNose(n1, 20.0f, 10.0f, 0.0f, 0.0f, 0.0f, shellOnGun), squeeze = 1.0f;
    } else if (c < 5.0f) {  // wobbled: 1.5 cm across and 25 degrees of roll about the hand's middle, 3 Hz
        const float w = std::sin(2.0f * kPi * 3.0f * (c - 4.0f));
        withNose(n1, 20.0f, 10.0f, 0.015f * w, 0.0f, 0.0f, shellOnGun), squeeze = 1.0f;
        roll = 25.0f * w;
    } else if (c < 5.2f) {  // let go of there at 5 s
        withNose(n1, 20.0f, 10.0f, 0.0f, 0.0f, 0.0f, shellOnGun);
    } else if (c < 6.0f) {  // the hand away
        withNose(n1, 20.0f, 10.0f, -0.10f, -0.12f, 0.0f, shellOnGun);
    } else if (c < 7.0f) {  // the belly again
        withNose(n2, 0.0f, 0.0f, 0.10f, -0.25f, -0.25f, shellOnGun), belly = true, squeeze = c > 6.5f ? 1.0f : 0.0f;
    } else if (c < 7.5f) {  // out to the gun's left at the wall's height
        const float s = ease(7.0f, 7.5f, c);
        withNose(n2, 0.0f, 0.0f, 0.10f + 0.05f * s, -0.25f * (1.0f - s), -0.25f * (1.0f - s), shellOnGun), squeeze = 1.0f;
    } else if (c < 8.0f) {  // in level to beside the wall
        withNose(n2, 0.0f, 0.0f, 0.15f * (1.0f - ease(7.5f, 8.0f, c)), 0.0f, 0.0f, shellOnGun), squeeze = 1.0f;
    } else if (c < 8.5f) {  // held there
        withNose(n2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, shellOnGun), squeeze = 1.0f;
    } else if (c < 8.7f) {  // let go of there at 8.5 s
        withNose(n2, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, shellOnGun);
    } else {
        withNose(n2, 0.0f, 0.0f, 0.12f, -0.15f, 0.0f, shellOnGun);
    }
    if (roll != 0.0f) {  // (the whole hand rolled about the gun's z through its middle, as the left glove holds this shell)
        float glove[12], middle[3];
        GloveFor(0, shellOnGun, glove);
        Transform(glove, kHandInGlove, middle);
        const float a = roll * kPi / 180.0f, cs = std::cos(a), sn = std::sin(a);
        const float turn[12] = {cs, -sn, 0, middle[0] - (cs * middle[0] - sn * middle[1]), sn, cs, 0, middle[1] - (sn * middle[0] + cs * middle[1]), 0, 0, 1, 0};
        Compose(turn, shellOnGun, shellOnGun);
    }
}

void ShellToPort(const Gun& gun, int side, float out, float* shellOnGun) {
    constexpr float kTurned = 0.70710678f;  // (the sine and cosine of 45 degrees)
    // The hand so about the shell's line from the way's own turn: each in the middle of where the pinch and either gun's own hand are clear of the M1014.
    constexpr float kRoll[2] = {-105.0f, -45.0f};
    const OwnHold* own = OwnNow();
    float twist[9], at[3];
    RollTurn(kRoll[side == 1 ? 1 : 0] - (own ? own->roll[side == 1 ? 1 : 0] : 0.0f), twist);  // (GloveFor adds a gun's own hold's)
    const float line[12] = {kTurned, 0, kTurned, 0, 0, 1, 0, 0, -kTurned, 0, kTurned, 0};
    const float turn[12] = {twist[0], twist[1], twist[2], 0, twist[3], twist[4], twist[5], 0, twist[6], twist[7], twist[8], 0};
    const float middle[3] = {(gun.baseOnBone[0] + gun.noseOnBone[0]) * 0.5f, (gun.baseOnBone[1] + gun.noseOnBone[1]) * 0.5f, (gun.baseOnBone[2] + gun.noseOnBone[2]) * 0.5f};
    Compose(line, turn, shellOnGun);
    Transform(shellOnGun, middle, at);
    const float to[3] = {gun.portAt[0] - kTurned * out, gun.portAt[1], gun.portAt[2] - kTurned * out};
    for (int i = 0; i < 3; ++i)
        shellOnGun[i * 4 + 3] = to[i] - at[i];
}

void PortRound(const Gun& gun, int side, float c, float* shellOnGun, float& squeeze, bool& belly) {
    auto ease = [](float from, float to, float now) { return Smooth((now - from) / (to - from)); };
    constexpr float kFar = 0.16f, kAway = 0.12f, kPast = 0.003f;  // m along its line: where that begins, how far it's drawn back, how far past the port's taking it
    const float stop = gun.portReach - kPast;
    const float out = c < 2.0f ? kFar : c < 3.1f ? kFar + (stop - kFar) * ease(2.0f, 2.8f, c) : stop + (kAway - stop) * ease(3.1f, 3.6f, c);
    ShellToPort(gun, side, out, shellOnGun);
    const float low = c < 1.0f ? 1.0f : 1.0f - ease(1.0f, 2.0f, c);  // (from the belly: forced there, wherever the hand is)
    shellOnGun[3] -= 0.04f * low, shellOnGun[7] -= 0.30f * low, shellOnGun[11] -= 0.12f * low;
    belly = c < 1.0f;
    squeeze = c > 0.5f && c < 3.1f ? 1.0f : 0.0f;
}

bool Catches(const Gun& gun, const float* shellOnGun, bool portOpen, Near* near) {
    if (!HasPort(gun)) {
        if (near)
            *near = Near{};
        return false;
    }
    float base[3], nose[3], axis[3], u = 0.0f;
    ShellParts(gun, shellOnGun, base, nose, axis);
    return Takes(Where(gun, base, nose, axis, portOpen, u, near));
}

void GloveFor(int side, const float* shellView, float* glove) {
    float inverse[12];
    InvertRigid(g_inGloveGun[side & 1], inverse);
    if (const OwnHold* own = OwnNow()) {
        // (Rolled about the shell's line, through its base, as the game's hand is there.)
        const float* base = own->gun->baseOnBone;
        float twist[9];
        RollTurn(own->roll[side & 1], twist);
        const float rolled[12] = {twist[0], twist[1], 0, base[0] - twist[0] * base[0] - twist[1] * base[1],
                                  twist[3], twist[4], 0, base[1] - twist[3] * base[0] - twist[4] * base[1], 0, 0, 1, 0};
        float shell[12];
        Compose(shellView, rolled, shell);
        Compose(shell, inverse, glove);
        return;
    }
    Compose(shellView, inverse, glove);
}

bool TestGlove(const Gun& gun, bool port, float along, int side, float* gloveOnGun) {
    if (!g_haveHold || !std::isfinite(along))
        return false;
    float shell[12];
    if (port) {
        ShellToPort(gun, side, along, shell);
    } else {
        ShellOnPath(gun, along, shell);
        shell[7] += std::fmin(along, 0.0f);
    }
    GloveFor(side, shell, gloveOnGun);
    return true;
}

bool HandleGlove(const Gun& gun, int side, bool below, float* gloveOnGun, const float (**fingers)[12]) {
    const Gun::HandleHand& hand = gun.handleHand[side == 1 ? 1 : 0][below ? 1 : 0];
    if (!hand.hold || !hand.fingers)
        return false;
    float hold[12];
    std::memcpy(hold, hand.hold, sizeof(hold));
    if (side == 1)  // (a left hand's on the gun mirrored across its middle, mirrored back)
        Mirror(hand.hold, hold);
    InvertRigid(hold, gloveOnGun);
    if (fingers)
        *fingers = hand.fingers;
    return true;
}

void SetHold(const float* shellInGlove, const float (*fingers)[12]) {
    std::memcpy(g_inGlove[0], shellInGlove, sizeof(g_inGlove[0]));
    Mirror(g_inGlove[0], g_inGlove[1]);
    g_fingers = fingers;
    g_haveHold = true;
    // (Made again for the next gun Update has; till then as fitted.)
    std::memcpy(g_inGloveGun, g_inGlove, sizeof(g_inGloveGun));
    g_holdGun = nullptr;
}

void SetOwnHold(const OwnHold* hold, const OwnHold* other) {
    const auto whole = [](const OwnHold* h) { return h && h->gun && h->shellInGlove && h->fingers && h->loose; };
    g_ownTold = whole(hold) ? hold : nullptr;
    g_otherTold = g_ownTold && whole(other) && other != hold && other->gun == hold->gun ? other : nullptr;
}

void Clear() {
    g = State{};
    if (g_own != g_ownSet) {  // (nothing in the hand: its gun's own hold again, the next shell's)
        g_own = g_ownSet;
        MakeHold(g_holdGun);
    }
}

bool Holding() {
    return g.have || g.handle >= 0;
}

Result Update(const Frame& f) {
    Result r;
    const float dt = std::isfinite(f.dt) && f.dt > 0.0f ? std::min(f.dt, 0.1f) : 0.0f;
    const Gun* gun = f.gun;
    if (!g_haveHold) {  // (no hold given: the shell along the glove's own z, 10 cm out, so nothing is ever a number not finite)
        const float plain[12] = {1, 0, 0, kHandInGlove[0], 0, 1, 0, kHandInGlove[1], 0, 0, 1, kHandInGlove[2] + 0.1f};
        SetHold(plain, nullptr);
    }
    for (Hand& h : g.hand)
        h.sincePort += dt, h.pokeAge += dt;
    r.side = f.gunHand == 0 ? 1 : 0;
    // Out of use: kept a moment, then what the hand has falls and the handle is let go of.
    if (!f.active || !gun) {
        g.outFor += dt;
        if (g.outFor > kOutFor || !gun) {
            if (g.have && g.haveRoom) {
                float toView[12], view[12];
                InvertRigid(f.headPose, toView);
                Compose(toView, g.shellRoom, view);
                if (Finite(view, 12)) {
                    r.side = g.side;
                    DropFromHand(r, f, view, !g.onLine);
                }
            }
            g.have = false, g.onLine = false, g.caught = false, g.handle = -1, g.glove = 0.0f, g.fingers = 0.0f, g.rearm = false;
            g.handleShare = g.handleThumb = 0.0f, g.comingOff = false;
            g.bolt = 0.0f, g.boltWait = 0;
            g.forg = false, g.slide = false, g.waitOut = false, g.knockWait = false, g.ease = g.stay = g.leaving = false, g.haveStep = false;
            for (Hand& h : g.hand)
                h = Hand{};
        }
        r.state = "not in use";
        return r;
    }
    g.outFor = 0.0f;
    r.active = true;
    NoteGrip(f, dt);
    UseHold(gun);  // (its own shell held by its base: the 870's lies 6.7 mm further back on its bone than the M1014's the hold was fitted on)
    const int work = f.gunHand == 0 ? 1 : 0;
    const float length = PathLength(*gun);
    const Catch c = CatchOf(*gun, length);
    const bool forgive = f.forgiving && HasPort(*gun);  // (weapon.txt shellcatch: the forgiving catch, for a gun with its port given)
    float toGun[12] = {};
    const bool gunOk = f.gunTracked && Finite(f.gunPose, 12);
    if (gunOk)
        InvertRigid(f.gunPose, toGun);
    // Each hand's squeeze: pressed, let go, fresh.
    bool fresh[2] = {}, released[2] = {}, seen[2] = {};
    for (int s = 0; s < 2; ++s) {
        const HandIn& in = f.hand[s];
        Hand& h = g.hand[s];
        seen[s] = in.tracked && Finite(in.glove, 12) && Finite(in.gripRoom, 3);
        const float hold = std::fmax(std::isfinite(in.squeeze) ? in.squeeze : 0.0f, std::isfinite(in.trigger) ? in.trigger : 0.0f);
        const bool was = h.pressed;
        if (!seen[s]) {
            // (Unseen: neither pressed anew nor let go.)
        } else if (!h.known) {
            h.pressed = hold >= kPress;
            h.known = true;
        } else if (!h.pressed && hold >= kPress) {
            h.pressed = true;
            fresh[s] = true;
        } else if (h.pressed && hold < kLetGo) {
            h.pressed = false;
        }
        released[s] = was && !h.pressed;
    }
    // ---- A shell in the hand ----
    if (g.have && g.side == f.gunHand) {
        // The hand that carries it took the gun: it falls from where it was.
        float toView[12], view[12];
        InvertRigid(f.headPose, toView);
        Compose(toView, g.shellRoom, view);
        r.side = g.side;
        if (g.haveRoom && Finite(view, 12))
            DropFromHand(r, f, view, true);
        g.have = false, g.onLine = false, g.caught = false;
    }
    float shellView[12] = {}, shellGun[12] = {};
    bool shellSeen = false;
    if (g.have) {
        const int s = g.side;
        r.side = s;
        g.sinceTake += dt;
        if (seen[s]) {
            g.lostFor = 0.0f;
            InHand(s, f.hand[s].glove, shellView);
            shellSeen = Finite(shellView, 12);
        } else {
            g.lostFor += dt;
        }
        if (shellSeen && !g.onLine) {
            float room[12];
            Compose(f.headPose, shellView, room);
            const float at[3] = {room[3], room[7], room[11]};
            if (g.haveLast && dt > 1e-4f)
                for (int i = 0; i < 3; ++i)
                    g.velocity[i] = (at[i] - g.lastAt[i]) / dt;
            std::memcpy(g.lastAt, at, sizeof(at));
            g.haveLast = true;
            std::memcpy(g.shellRoom, room, sizeof(room));
            g.haveRoom = true;
        } else if (!shellSeen) {
            g.haveLast = false;
            if (g.haveRoom) {  // where it was in the room
                float toView[12];
                InvertRigid(f.headPose, toView);
                Compose(toView, g.shellRoom, shellView);
            }
        }
        if (g.lostFor > kLostFor) {
            // The hand unseen a second: it falls from where it was.
            g.velocity[0] = g.velocity[1] = g.velocity[2] = 0.0f;
            if (g.haveRoom && Finite(shellView, 12))
                DropFromHand(r, f, shellView, !g.onLine);
            g.have = false, g.onLine = false, g.caught = false;
        }
    }
    // On the way in: moved by the hand, or by itself past the latch.
    if (g.have && g.onLine) {
        const int s = g.side;
        if (g.forg)
            g.pullFor += dt, g.onWayFor += dt;
        if (!gunOk) {
            // (The gun unseen this frame: it stays where it is on it.)
        } else if (g.forg) {
            // The forgiving catch. Pushed by the hand's middle along the port's line (a turn of the hand about it pushes nothing), either way, while the
            // middle keeps within kDriftOut of its line up the way from where it went on (and, the ejection port taking a shell, not at that port's side);
            // out only after a clear pull back, the hand taken well away or turned far round, or the glove drawn on the shell too far from the hand,
            // kOutFrames frames and kStrayFor running; caught at port.catchAt: home by itself, counted now, the hand free at once. Let go of on the way
            // it slides in. Every release eases the glove back onto the hand (StartEase).
            if (shellSeen) {
                float tracked[12], bind[3], H[3], way[3], mouth[3], step[3], moved[3], across[3];
                Compose(toGun, shellView, g.handOnGun);
                Compose(toGun, f.hand[s].glove, tracked);
                MiddleBind(s, bind);
                Transform(tracked, bind, H);
                FirstWay(*gun, way);
                MouthNose(*gun, mouth);
                // (A let-go while the gun was unseen is a let-go now.)
                const bool letGo = released[s] || !g.hand[s].pressed;
                for (int i = 0; i < 3; ++i)
                    step[i] = H[i] - g.lastH[i];
                std::memcpy(g.lastH, H, sizeof(H));
                const bool jump = !(std::sqrt(Dot(step, step)) <= kJumpSpeed * std::fmax(dt, 1e-3f));
                if (!jump)
                    for (int i = 0; i < 3; ++i)
                        g.D[i] += step[i];
                const float a = Dot(g.D, way);
                g.aMost = std::fmax(g.aMost, a);
                for (int i = 0; i < 3; ++i)
                    moved[i] = g.N0[i] + g.D[i], across[i] = g.D[i] - a * way[i];
                const float drift = std::sqrt(Dot(across, across));
                if (g.pushOn && !(drift <= kDriftOut))
                    g.pushOn = false;
                else if (!g.pushOn && drift < kDriftIn)
                    g.pushOn = true;
                const bool portSide = f.portOpen && moved[0] < mouth[0] - kOwnPortSide && gun->port.y - moved[1] < kPortSideUnder;
                if (!jump && g.pushOn && !portSide && !letGo)
                    g.u += Dot(step, way);
                g.uMost = std::fmax(g.uMost, g.u);
                // Where it's drawn now, its glove there, and how far that is from the hand.
                float drawn[12], inverse[12], gloveDrawn[12], md[3], wayNow[12], hb[3], hn[3], ha[3];
                ForgDrawn(*gun, drawn);
                InvertRigid(g_inGloveGun[s], inverse);
                Compose(drawn, inverse, gloveDrawn);
                Transform(gloveDrawn, bind, md);
                ShellOnWay(*gun, g.u, wayNow);
                ShellParts(*gun, g.handOnGun, hb, hn, ha);
                const float hm[3] = {(hb[0] + hn[0]) * 0.5f, (hb[1] + hn[1]) * 0.5f, (hb[2] + hn[2]) * 0.5f};
                const float glue = Distance(md, H), back = g.aMost - a, away = FromPort(*gun, moved);
                const float turned = TurnBetween(g.entryOnGun, g.handOnGun), lineOff = LinesApart(g.handOnGun, wayNow);
                if (letGo) {
                    // Let go of on the way, not drawn back past kSlideBack (or with the shell in the hand where it would go on: the same place off the
                    // way slides in): it slides home by itself from where it's drawn, wherever the hand is (the out rules keep it near). Else (the tube
                    // can't take it, or drawn back further) it falls out of the port from there.
                    float u0 = 0.0f;
                    const At atHand = Where(*gun, hb, hn, ha, f.portOpen, u0, &r.at);
                    r.forgiving = true;
                    r.sinceTake = g.sinceTake, r.onWayFor = g.onWayFor, r.pushed = g.u;
                    r.awayFrom = away;
                    r.letGoNear = away <= kLetGoNear;
                    GripAtLetGo(r, f, s);
                    StartEase(s, gloveDrawn, tracked, r.gap, r.turn);
                    if (f.canLoad && !f.gameReload && (g.u >= -kSlideBack || atHand != At::kNo)) {
                        SlideIn(r, *gun, s, drawn, DrawnUp(g.u));
                    } else {
                        if (atHand != At::kNo || f.gameReload || !f.canLoad)
                            r.at.why = HeldBack(f, true);
                        float view[12];
                        Compose(f.gunPose, drawn, view);
                        g.velocity[0] = g.velocity[1] = g.velocity[2] = 0.0f;
                        DropFromHand(r, f, view, false);
                        g.forg = false;
                    }
                    g.rearm = false, g.waitOut = false;
                } else if (!f.canLoad || f.gameReload) {
                    // The tube filled meanwhile (the game's own reload), or that reload is asked for: back into the hand.
                    g.onLine = false;
                    g.rearm = true;
                    r.pulledOut = true;
                    r.note = f.gameReload ? "the game's own reload is asked for" : "the tube took no more";
                    r.forgiving = true;
                    r.sinceTake = g.sinceTake, r.onWayFor = g.onWayFor, r.pushed = g.uMost;
                    StartEase(s, gloveDrawn, tracked, r.gap, r.turn);
                    g.forg = false, g.waitOut = true, g.leftSince = false, g.sinceOut = 0.0f, g.haveNearest = false;
                } else if (f.portOpen && Distance(hm, gun->portAt) <= gun->portReach && ha[2] >= kPortCos) {
                    // The ejection port taking a shell, and this one brought there in the hand: it leaves the way for that port (its own top-up, as
                    // off the way).
                    r.portDrop = true;
                    r.fromWay = true;
                    r.forgiving = true;
                    r.sinceTake = g.sinceTake, r.onWayFor = g.onWayFor, r.pushed = g.u;
                    g.hand[s].sincePort = 0.0f;
                    StartEase(s, gloveDrawn, tracked, r.gap, r.turn);
                    g.have = false, g.onLine = false, g.forg = false, g.haveRoom = false, g.haveLast = false;
                } else {
                    const int why = !(back < kOutBack)                             ? 1
                                    : !(away < kOutNear)                           ? 2
                                    : !(turned <= kOutTurn && lineOff <= kOutAxis) ? 3
                                    : !(glue <= kGlueMost)                         ? 4
                                                                                   : 0;
                    const bool past = why != 0 || !std::isfinite(g.u);
                    g.outFrames = past ? g.outFrames + 1 : 0;
                    g.outTime = past ? g.outTime + dt : 0.0f;
                    if ((g.outFrames >= kOutFrames && g.outTime >= kStrayFor) || !std::isfinite(g.u)) {
                        float u0 = 0.0f;
                        Where(*gun, hb, hn, ha, f.portOpen, u0, &r.at);
                        r.pulledOut = true;
                        r.forgiving = true;
                        r.outWhy = why != 0 ? why : 2;
                        r.sinceTake = g.sinceTake, r.onWayFor = g.onWayFor, r.pushed = g.uMost, r.pulledBack = back, r.awayFrom = away;
                        r.outFrames = g.outFrames, r.turnedBy = std::fmax(turned, lineOff), r.glue = glue;
                        StartEase(s, gloveDrawn, tracked, r.gap, r.turn);
                        g.onLine = false, g.forg = false;
                        g.waitOut = true, g.leftSince = false, g.sinceOut = 0.0f, g.haveNearest = false;
                    } else if (g.u >= std::min(gun->port.catchAt, length) && g.pullFor >= g.pullT) {
                        // Caught (never part way through its pull): home by itself from where it's drawn, counted now; the hand free at once, its
                        // glove eased back onto it.
                        r.caught = r.loaded = true;
                        r.forgiving = true;
                        r.tries = g.tries, r.sinceTake = g.sinceTake, r.onWayFor = g.onWayFor, r.pushed = g.u, r.glue = glue;
                        StartEase(s, gloveDrawn, tracked, r.gap, r.turn);
                        SlideOn(*gun, s, drawn, DrawnUp(g.u), true);
                        g.have = false, g.onLine = false, g.caught = false, g.forg = false, g.haveRoom = false, g.haveLast = false;
                    }
                }
            }
        } else if (g.caught) {
            g.u += c.finish * dt;
            if (g.u >= length) {
                r.loaded = true;
                g.have = false, g.onLine = false, g.caught = false, g.haveRoom = false, g.haveLast = false;
            }
        } else if (released[s] && shellSeen) {
            // Let go of part way: it falls out of the port from where it was.
            float on[12], view[12];
            ShellOnWay(*gun, g.u, on);
            RollShell(*gun, g.roll, on);
            Compose(f.gunPose, on, view);
            g.velocity[0] = g.velocity[1] = g.velocity[2] = 0.0f;
            DropFromHand(r, f, view, false);
            g.rearm = false;
        } else if (!f.canLoad || f.gameReload) {
            // The tube filled meanwhile (the game's own reload), or that reload is asked for: back into the hand.
            g.onLine = false;
            g.rearm = true;
            r.pulledOut = true;
            r.note = f.gameReload ? "the game's own reload is asked for" : "the tube took no more";
        } else if (shellSeen) {
            Compose(toGun, shellView, shellGun);
            float base[3], off = 0.0f;
            Transform(shellGun, gun->baseOnBone, base);
            // Short of the mouth (it goes onto the way up to kEnterReach before it) the shell is where the hand has it down the port's line; kBackOut
            // back past the way's start its nose is clear. (A gun's own catch: pushed on from where it went on, by its nose: AlongFromEntry.)
            float along = 0.0f;
            if (c.own) {
                float nose[3];
                Transform(shellGun, gun->noseOnBone, nose);
                along = AlongFromEntry(*gun, nose, off);
            } else {
                along = AlongWay(*gun, base, g.u, length, off);
            }
            if (off > c.stray || along < -c.backOut || !std::isfinite(along)) {
                g.onLine = false;
                g.rearm = true;
                r.pulledOut = true;
            } else {
                g.u = along;
                if (g.u >= c.at) {
                    g.caught = true;
                    r.caught = true;
                }
            }
        }
    }
    // In the hand, off the gun: let go of, the ejection port, the loading port's mouth.
    if (g.have && !g.onLine) {
        const int s = g.side;
        if (shellSeen && released[s]) {
            // The forgiving catch: let go of where it would go onto the way (a pull-out's wait aside), it slides home by itself; at the ejection port,
            // that port's. Then the belly, then it falls. (From where it's drawn: its glove still easing back onto the hand after a pull-out, the
            // shell's with it.)
            bool done = false;
            const float* dropView = shellView;
            float drawnView[12];
            if (forgive && gunOk) {
                Compose(toGun, shellView, shellGun);
                float drawnGun[12];
                std::memcpy(drawnGun, shellGun, sizeof(drawnGun));
                if (g.ease && g.easeSide == s) {
                    float hand[12], eased[12];
                    Compose(toGun, f.hand[s].glove, hand);
                    Eased(s, hand, eased);
                    Compose(eased, g_inGloveGun[s], drawnGun);
                    Compose(f.gunPose, drawnGun, drawnView);
                    if (Finite(drawnView, 12))
                        dropView = drawnView;
                    else
                        std::memcpy(drawnGun, shellGun, sizeof(drawnGun));
                }
                float base[3], nose[3], axis[3], u0 = 0.0f;
                ShellParts(*gun, shellGun, base, nose, axis);
                const float middle[3] = {(base[0] + nose[0]) * 0.5f, (base[1] + nose[1]) * 0.5f, (base[2] + nose[2]) * 0.5f};
                const At at = Where(*gun, base, nose, axis, f.portOpen, u0, &r.at);
                r.forgiving = true;
                r.sinceTake = g.sinceTake;
                GripAtLetGo(r, f, s);
                if (f.portOpen && Distance(middle, gun->portAt) <= gun->portReach && axis[2] >= kPortCos) {
                    r.portDrop = true;
                    g.hand[s].sincePort = 0.0f;
                    g.have = false, g.haveRoom = false, g.haveLast = false;
                    done = true;
                } else if (at != At::kNo && f.canLoad && !f.gameReload) {
                    SlideIn(r, *gun, s, drawnGun, DrawnUp(u0));
                    done = true;
                } else {
                    if (at != At::kNo)
                        r.at.why = HeldBack(f, true);
                    r.letGoNear = FromPort(*gun, nose) <= kLetGoNear;
                    r.haveNearest = g.haveNearest;
                    r.nearest = g.nearest;
                    r.nearestAgo = g.sinceTake - g.nearestAt;
                }
            }
            if (!done) {
                float fromNeck[3];
                FromNeck(f, f.hand[s].gripRoom, fromNeck);
                if (f.haveBody && (f.hand[s].forceBelly || ammozone::Inside(fromNeck, ammozone::kPutBackMore))) {
                    r.putBack = true;
                    g.have = false, g.haveRoom = false, g.haveLast = false;
                } else {
                    DropFromHand(r, f, dropView, true);
                }
            }
            g.rearm = false, g.waitOut = false;
        } else if (shellSeen && gunOk && forgive) {
            Compose(toGun, shellView, shellGun);
            float base[3], nose[3], axis[3], mouth[3], u0 = 0.0f;
            ShellParts(*gun, shellGun, base, nose, axis);
            MouthNose(*gun, mouth);
            const float middle[3] = {(base[0] + nose[0]) * 0.5f, (base[1] + nose[1]) * 0.5f, (base[2] + nose[2]) * 0.5f};
            Near nr;
            const At at = Where(*gun, base, nose, axis, f.portOpen, u0, &nr);
            if (!g.haveNearest || nr.fromMouth < g.nearest.fromMouth)
                g.nearest = nr, g.nearestAt = g.sinceTake, g.haveNearest = true;
            if (g.waitOut) {
                g.sinceOut += dt;
                if (!PushPlace(*gun, nose))
                    g.leftSince = true;
            }
            if (g.knockWait && Distance(nose, mouth) > kKnockAway)
                g.knockWait = false;
            // (Never while its glove still eases back onto the hand: it would jump onto the way from where it's drawn.)
            const bool armed = (!g.waitOut || g.leftSince || (g.sinceOut >= kRearmFor && nr.fromOpening <= kRearmNear)) && !(g.ease && g.easeSide == s);
            if (nr.fromMouth <= kSearchNear) {
                g.searchFor += dt;
            } else if (nr.fromMouth > kSearchNear + 0.04f) {
                g.searchFor = 0.0f, g.searchSaid = false;
            }
            if (g.searchFor >= kSearchFor && !g.searchSaid) {
                g.searchSaid = true;
                r.searching = true, r.forgiving = true;
                r.at = nr, r.sinceTake = g.sinceTake;
                if (Takes(at))
                    r.at.why = HeldBack(f, armed);
                r.haveNearest = true, r.nearest = g.nearest, r.nearestAgo = g.sinceTake - g.nearestAt;
            }
            if (f.portOpen && Distance(middle, gun->portAt) <= gun->portReach && axis[2] >= kPortCos) {
                r.portDrop = true;
                g.hand[s].sincePort = 0.0f;
                g.have = false, g.haveRoom = false, g.haveLast = false;
            } else if (Takes(at) && armed && !f.gameReload) {
                if (f.canLoad) {
                    g.onLine = true, g.caught = false, g.forg = true;
                    g.u = g.uMost = u0;
                    ++g.tries;
                    std::memcpy(g.handOnGun, shellGun, sizeof(g.handOnGun));
                    std::memcpy(g.entryOnGun, shellGun, sizeof(g.entryOnGun));
                    MiddleOnGun(s, f.hand[s].glove, toGun, g.lastH);
                    g.D[0] = g.D[1] = g.D[2] = 0.0f, g.aMost = 0.0f, g.pushOn = true;
                    std::memcpy(g.N0, nose, sizeof(g.N0));
                    float twist[9], to[12];
                    TwistOf(*gun, u0, shellGun, twist);
                    HoldRoll(s, twist);
                    OnWayTwisted(*gun, u0, twist, to);
                    g.pullT = PullTime(*gun, shellGun, to, s, OwnNow() ? &g.turnT : nullptr), g.pullFor = 0.0f, g.rising = false;
                    std::memset(g.turnTo, 0, sizeof(g.turnTo));
                    g.outFrames = 0, g.outTime = 0.0f, g.onWayFor = 0.0f;
                    g.waitOut = false, g.searchFor = 0.0f, g.searchSaid = false;
                    r.entered = true;
                    r.forgiving = true;
                    r.tries = g.tries, r.sinceTake = g.sinceTake, r.at = nr, r.pullIn = g.pullT;
                    r.handSpeed = std::sqrt(g.velocity[0] * g.velocity[0] + g.velocity[1] * g.velocity[1] + g.velocity[2] * g.velocity[2]);
                } else if (f.tubeFull && !g.knockWait) {
                    g.knockWait = true;
                    r.fullKnock = true;
                    r.note = "the tube is full";
                    r.forgiving = true, r.at = nr;
                }
            }
        } else if (shellSeen && gunOk) {
            Compose(toGun, shellView, shellGun);
            float base[3], nose[3];
            Transform(shellGun, gun->baseOnBone, base);
            Transform(shellGun, gun->noseOnBone, nose);
            const float span = Distance(base, nose);
            const float axis[3] = {(nose[0] - base[0]) / std::fmax(span, 1e-6f), (nose[1] - base[1]) / std::fmax(span, 1e-6f), (nose[2] - base[2]) / std::fmax(span, 1e-6f)};
            const float middle[3] = {(base[0] + nose[0]) * 0.5f, (base[1] + nose[1]) * 0.5f, (base[2] + nose[2]) * 0.5f};
            // The mouth: the nose's place at the way's start.
            float startBase[3], startTilt = 0.0f, startYaw = 0.0f, startLine[3], startNose[3];
            PathAt(*gun, 0.0f, startBase, startTilt, startYaw);
            ShellLine(startTilt, startYaw, startLine);
            for (int i = 0; i < 3; ++i)
                startNose[i] = startBase[i] + span * startLine[i];
            if (g.rearm && Distance(nose, startNose) > c.rearm)
                g.rearm = false;
            if (f.portOpen && Distance(middle, gun->portAt) <= gun->portReach && axis[2] >= kPortCos) {
                r.portDrop = true;
                g.hand[s].sincePort = 0.0f;
                g.have = false, g.haveRoom = false, g.haveLast = false;
            } else if (!g.rearm && !f.gameReload) {
                // The nose near the way's first stretch, the shell turned about as it lies there (a gun's own catch: never from over it; past the
                // mouth only with the nose in the port; never from the ejection port's side while that port takes a shell).
                float bestOff = 1e9f, bestU = 0.0f;
                for (int n = 0; n <= 6; ++n) {
                    const float u = kEnterAlong * static_cast<float>(n) / 6.0f;
                    float b[3], tilt = 0.0f, yaw = 0.0f, way[3];
                    PathAt(*gun, u, b, tilt, yaw);
                    ShellLine(tilt, yaw, way);
                    const float at[3] = {b[0] + span * way[0], b[1] + span * way[1], b[2] + span * way[2]};
                    const float turned = axis[0] * way[0] + axis[1] * way[1] + axis[2] * way[2];
                    if (c.own && (nose[1] > at[1] + kOverWay || std::fabs(axis[0]) > kOwnSide))
                        continue;
                    if (c.own && n > 0 && Distance(nose, at) > kOwnIn)
                        continue;
                    if (c.own && f.portOpen && gun->portReach > 0.0f && nose[0] < startNose[0] - kOwnPortSide)
                        continue;
                    if (const float d = Distance(nose, at); turned >= c.cosine && d < bestOff)
                        bestOff = d, bestU = u;
                }
                if (bestOff <= c.reach) {
                    if (f.canLoad) {
                        g.onLine = true;
                        g.caught = false;
                        // (Where the hand has it: on the way, or short of the mouth down the port's line. A gun's own catch: at the mouth, or where its
                        // nose already is in the port, never within kOwnShort of the catch, and pushed on from there: AlongFromEntry.)
                        if (c.own) {
                            g.u = g.entryU = std::min(bestU, std::max(c.at - kOwnShort, 0.0f));
                            std::memcpy(g.entryNose, nose, sizeof(g.entryNose));
                        } else {
                            float off = 0.0f;
                            g.u = std::max(AlongWay(*gun, base, bestU, length, off), -kEnterReach);
                        }
                        g.roll = 0.0f;
                        if (gun->keepRoll) {
                            // (The hand's shell seen from the way's: its turn about z, whatever its lean.)
                            float on[12], back[12], lean[12];
                            ShellOnWay(*gun, g.u, on);
                            InvertRigid(on, back);
                            Compose(back, shellGun, lean);
                            g.roll = std::atan2(lean[4] - lean[1], lean[0] + lean[5]);
                        }
                        r.entered = true;
                    } else if (f.tubeFull) {
                        g.rearm = true;
                        r.fullKnock = true;
                        r.note = "the tube is full";
                    }
                }
            }
        }
    }
    // ---- A fresh squeeze of the hand at work: a shell from the belly, or the bolt handle ----
    if (fresh[work] && !g.have && g.handle < 0 && !f.hand[work].busy) {
        const HandIn& in = f.hand[work];
        float fromNeck[3];
        FromNeck(f, in.gripRoom, fromNeck);
        const bool atBelly = f.haveBody && (in.forceBelly || ammozone::Inside(fromNeck));
        bool tookHandle = false;
        if (gunOk && !atBelly) {
            float middle[3], onGun[3];
            Transform(in.glove, kHandInGlove, middle);
            if (work == 1) {  // (the right glove's bind space is the left's mirrored)
                const float mirrored[3] = {-kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
                Transform(in.glove, mirrored, middle);
            }
            Transform(toGun, middle, onGun);
            const float knob[3] = {gun->handle[0], gun->handle[1], gun->handle[2] - g.bolt};
            // Its gun's own hand on it there, over the top or from below by the palm: within reach of the knob, or near where that hand is drawn. (None on
            // a pump: the 870's slide is pump.h's.)
            float gloveGun[12], fitted[12];
            const float (*fingers)[12] = nullptr;
            Compose(toGun, in.glove, gloveGun);
            const bool below = PalmUp(work, gloveGun);
            const bool own = gun->handleReach > 0.0f && HandleGlove(*gun, work, below, fitted, &fingers);
            bool taken = gun->handleReach > 0.0f && Distance(onGun, knob) <= gun->handleReach;
            if (own && !taken) {
                float bind[3], there[3];
                MiddleBind(work, bind);
                Transform(fitted, bind, there);
                there[2] -= g.bolt;
                taken = Distance(onGun, there) <= kHandleHandNear;
            }
            if (taken) {
                g.handle = work;
                g.fromLocked = f.locked;
                g.grabZ = onGun[2];
                g.pull0 = g.bolt;
                g.pull = g.bolt, g.pullMost = g.bolt;
                g.handleLost = 0.0f;
                g.handleFingers = fingers;  // (none: a fist, the glove as it took the knob)
                gloveGun[11] += g.bolt;     // (as on the knob at home)
                std::memcpy(g.gloveOnKnob, own ? fitted : gloveGun, sizeof(g.gloveOnKnob));
                r.handleTaken = true;
                r.handleBelow = below;
                r.spentSqueeze = true;
                tookHandle = true;
            }
        }
        if (!tookHandle && atBelly) {
            r.spentSqueeze = true;
            if (f.take == Take::kYes) {
                TakeHold(gun);  // (shell by shell: the gun's own hand or, by turns, the other's: SetOwnHold)
                g.have = true;
                g.side = work;
                g.onLine = false, g.caught = false, g.rearm = false;
                g.forg = false, g.tries = 0, g.sinceTake = 0.0f, g.haveNearest = false, g.waitOut = false, g.leftSince = false, g.knockWait = false;
                g.searchFor = 0.0f, g.searchSaid = false;
                g.lostFor = 0.0f;
                g.haveLast = false;
                g.velocity[0] = g.velocity[1] = g.velocity[2] = 0.0f;
                InHand(work, in.glove, shellView);
                Compose(f.headPose, shellView, g.shellRoom);
                g.haveRoom = Finite(g.shellRoom, 12);
                shellSeen = g.haveRoom;
                r.took = true;
            } else {
                r.squeezed = true;
                std::memcpy(r.fromNeck, fromNeck, sizeof(fromNeck));
                r.note = f.take == Take::kNoShells ? "no shells left" : "the tube is full";
            }
        }
    }
    // ---- The bolt handle held ----
    if (g.handle >= 0) {
        const int s = g.handle;
        const HandIn& in = f.hand[s];
        bool let = released[s] || s == f.gunHand;
        if (!seen[s]) {
            g.handleLost += dt;
            let = let || g.handleLost > kHandleCoast;
        } else {
            g.handleLost = 0.0f;
            if (gunOk && !let) {
                float middle[3], onGun[3];
                const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
                Transform(in.glove, bind, middle);
                Transform(toGun, middle, onGun);
                g.pull = std::clamp(g.pull0 + (g.grabZ - onGun[2]), 0.0f, gun->travel + kOverTravel);
                g.pullMost = std::max(g.pullMost, g.pull);
            }
        }
        if (let) {
            r.handleLet = true;
            r.handlePulled = g.pullMost;
            if (g.fromLocked)
                r.tugged = g.pullMost - g.pull0 >= kTug;
            else
                r.racked = g.pullMost >= kRackShare * gun->travel;
            g.bolt = std::min(g.pull, gun->travel);
            g.boltWait = r.tugged || r.racked ? 2 : 0;  // (the count's answer comes next frame: held open, or home)
            g.handle = -1;
            g.comingOff = g.handleFingers != nullptr;
        }
    }
    // ---- The bolt release ----
    for (int s = 0; s < 2 && gunOk; ++s) {
        Hand& h = g.hand[s];
        if (s == f.gunHand || !seen[s] || g.handle == s) {
            h.onRelease = false, h.haveTouch = false;
            continue;
        }
        const HandIn& in = f.hand[s];
        float nearest[3] = {}, best = 1e9f;
        const int count = std::clamp(in.touches, 0, 4);
        for (int k = 0; k < std::max(count, 1); ++k) {
            float view[3], onGun[3];
            if (count > 0) {
                std::memcpy(view, in.touch[k], sizeof(view));
            } else {
                const float bind[3] = {s == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
                Transform(in.glove, bind, view);
            }
            if (!Finite(view, 3))
                continue;
            Transform(toGun, view, onGun);
            if (const float d = Distance(onGun, gun->release); d < best)
                best = d, std::memcpy(nearest, onGun, sizeof(nearest));
        }
        if (best > 1e8f) {
            h.onRelease = false, h.haveTouch = false;
            continue;
        }
        if (h.haveTouch && dt > 1e-4f) {
            if (const float speed = Distance(nearest, h.lastTouch) / dt; speed >= kPokeSpeed)
                h.poke = speed, h.pokeAge = 0.0f;
        }
        std::memcpy(h.lastTouch, nearest, sizeof(nearest));
        h.haveTouch = true;
        const bool on = gun->releaseReach > 0.0f && best <= gun->releaseReach;  // (none on a pump)
        const bool poked = h.pokeAge <= kPokeMemory;
        // Arriving on it with some speed, or poking it while on it; once a visit (off it and on again, or still and poked again).
        if (!on)
            h.onRelease = false;
        if (on && poked && !h.onRelease && f.locked && h.sincePort >= kPortHold && !(g.have && g.side == s && g.onLine)) {
            h.onRelease = true;
            r.released = true;
            r.side = s;
        }
    }
    // ---- The bolt as drawn ----
    if (g.handle >= 0) {
        g.bolt = std::min(g.pull, gun->travel + 0.004f);
    } else if (g.boltWait > 0) {
        --g.boltWait;
    } else if (f.locked) {
        g.bolt = gun->travel;
    } else if (g.bolt > 0.0f) {
        g.bolt = std::max(0.0f, g.bolt - gun->travel / kBoltHome * dt);
    }
    r.boltBack = g.bolt;
    r.handleHeld = g.handle >= 0 && (g.fromLocked || g.pull > 0.005f);
    // ---- A shell going home by itself ----
    // Going home by itself, let go of at the port or caught (drawn only, in a place of its own: counted as it was let go of or caught).
    if (g.slide) {
        if (!g.slideNext)
            g.slideFor += dt;
        g.slideNext = false;
        if (g.slideFor >= g.slideT)
            g.slideU += gun->port.finish * dt;  // (from where it was let go of onto the way first, then up it: never faster than the pull)
        if (!g.slideSaid && g.slideFor >= g.slideT && g.slideU >= std::min(gun->port.catchAt, length)) {
            g.slideSaid = true;
            r.caught = true;  // (its click as it passes the catch)
            r.forgiving = true;
        }
        if (g.slideU >= length && g.slideFor >= g.slideT) {
            g.slide = false;
        } else {
            float to[12], on[12];
            OnWayTwisted(*gun, std::min(g.slideU, length), g.slideTwist, to);
            SlidePlace(*gun, to, on);
            if (Finite(on, 12)) {
                r.slideShell = true;
                std::memcpy(r.slideOnGun, on, sizeof(on));
            }
        }
    }
    // ---- The hand at work as drawn ----
    const bool riding = g.have && g.onLine;
    if (g.handle >= 0) {
        // (Its own hand on the handle, or the glove as it took the knob: going back with the bolt either way.)
        r.side = g.handle;
        std::memcpy(g.gloveOnGun, g.gloveOnKnob, sizeof(g.gloveOnGun));
        g.gloveOnGun[11] -= g.bolt;
        g.glove = std::min(1.0f, g.glove + dt / 0.06f);
        r.fist = !g.handleFingers;
    } else if (riding) {
        r.side = g.side;
        float on[12], inverse[12], held[12];
        const OwnHold* own = OwnNow();
        if (g.forg) {
            ForgDrawn(*gun, on);  // (pulled onto the way from the hand's, the glove on it from the first frame: nothing jumps)
        } else if (own) {
            // (The catch before the forgiving one, a gun's own hand on its shell: as the game's lies there, no further up than it may be drawn.)
            float twist[9];
            RollTurn(own->roll[g.side & 1], twist);
            OnWayTwisted(*gun, g.u, twist, on);
            OnWayTwisted(*gun, DrawnUp(g.u), twist, held);
        } else {
            ShellOnWay(*gun, g.u, on);
            RollShell(*gun, g.roll, on);
        }
        InvertRigid(g_inGloveGun[g.side], inverse);
        Compose(own && !g.forg ? held : on, inverse, g.gloveOnGun);
        g.glove = g.forg ? 1.0f : std::min(1.0f, g.glove + dt / 0.08f);
        r.lineShell = true;
        std::memcpy(r.shellOnGun, on, sizeof(on));
        if (g.forg && gunOk) {
            // (Where it's drawn is where it falls from: the hand unseen a second, the gun put away.)
            float view[12], room[12];
            Compose(f.gunPose, on, view);
            Compose(f.headPose, view, room);
            if (Finite(room, 12)) {
                std::memcpy(g.shellRoom, room, sizeof(room));
                g.haveRoom = true;
            }
        }
    } else if (g.ease) {
        // A release easing: the glove back onto the hand by the pull's own law (a hand unseen, or now on the gun: at once). A hand busy with something
        // else meanwhile (a fresh squeeze on the fore-end right after a shell: hands.cpp draws the glove onto that hold from its next frame): from where
        // it's drawn onto that by the old blend below. (Eased on to the hand instead, it was drawn at the hand till the ease's end, then on the fore-end
        // in one frame: up to 25 cm, kLauncherReach.)
        const int s = g.easeSide;
        float hand[12];
        const OwnHold* own = OwnNow();
        const bool here = gunOk && seen[s] && s != f.gunHand && !f.hand[s].busy;
        bool stays = false;
        if (here)
            Compose(toGun, f.hand[s].glove, hand);
        if (here && g.stay && own && !g.have) {
            // (A gun's own hand on its shell: on it still, riding it as far up the way as it may be drawn, till the shell has gone out of its fingers: opened
            // round it, they would go through it. A hand pushed on up past there, into the gun, waits there for it to come back down: it went in with it,
            // up to 11 mm. Then it eases back onto the hand from there, its fingers opening once it's away: leaving, below. The next shell taken
            // meanwhile: at once, with that.)
            float held[12], inverse[12], on[12];
            if (r.slideShell && g.slideU <= own->upTo)
                std::memcpy(held, r.slideOnGun, sizeof(held));
            else
                OnWayTwisted(*gun, own->upTo, g.slideTwist, held);
            InvertRigid(g_inGloveGun[s], inverse);
            Compose(held, inverse, on);
            stays = (r.slideShell && !(g.slideFor >= g.slideT && g.slideU >= own->upTo + own->clear)) || PushedPast(*gun, s, on, hand);
            if (stays)
                std::memcpy(g.gloveOnGun, on, sizeof(on));
        }
        if (stays) {
            r.side = s;
            g.glove = 1.0f;
        } else if (here) {
            if (g.stay) {
                float gap = 0.0f, turn = 0.0f, bind[3];
                g.stay = false, g.leaving = true, g.leftFor = 0.0f;
                MiddleBind(s, bind);
                Transform(g.gloveOnGun, bind, g.leftAt);
                StartEase(s, g.gloveOnGun, hand, gap, turn);
                g.ease = true;  // (none left: done below)
            }
            g.easeFor += dt;
            Eased(s, hand, g.gloveOnGun);
            r.side = s;
            g.glove = 1.0f;
            if (g.easeFor >= g.easeT)
                g.ease = false, g.glove = 0.0f;  // (eased all the way: the hand's own glove, the same drawn either way)
        } else if (gunOk && seen[s] && s != f.gunHand) {
            g.ease = g.stay = false;
            r.side = s;
            g.glove = std::max(0.0f, g.glove - dt / 0.12f);
        } else {
            g.ease = g.stay = false;
            g.glove = 0.0f;
        }
    } else {
        g.glove = std::max(0.0f, g.glove - dt / 0.12f);
    }
    r.gloveBlend = g.glove;
    std::memcpy(r.gloveOnGun, g.gloveOnGun, sizeof(r.gloveOnGun));
    if (g.have && !g.onLine) {
        r.side = g.side;
        r.handShell = Finite(shellView, 12) && (shellSeen || g.haveRoom);
        std::memcpy(r.shellView, shellView, sizeof(r.shellView));
        std::memcpy(r.shellInGlove, g_inGloveGun[g.side], sizeof(r.shellInGlove));
    }
    if (g.leaving) {
        // (A gun's own hand, off the shell it let go of: opened at the port's mouth, its fingers would go into the receiver.)
        const int s = g.easeSide;
        float hand[12], bind[3], middle[3];
        bool near = false;
        if (gunOk && seen[s] && s != f.gunHand && !f.hand[s].busy && !g.have) {
            Compose(toGun, f.hand[s].glove, hand);
            MiddleBind(s, bind);
            Transform(g.glove >= 1.0f ? g.gloveOnGun : hand, bind, middle);
            near = Distance(middle, g.leftAt) < kLeaveGap;
        }
        g.leftFor += dt;
        g.leaving = near && g.leftFor < kLeaveMost;
    }
    g.fingers += ((g.have || g.stay || g.leaving ? 1.0f : 0.0f) - g.fingers) * std::min(1.0f, dt / 0.05f);
    if (r.took)
        g.fingers = 1.0f;  // (taken: the pinch at once, the shell is drawn in it)
    const OwnHold* own = OwnNow();
    r.fingers = !own ? (g_holdGun && g_holdGun->fingers ? g_holdGun->fingers : g_fingers) : g.have ? own->fingers : own->loose;  // (no shell in it: the last one on its way out of them, then the hand away from it)
    r.hold = own;
    r.fingersShare = r.fingers ? g.fingers : 0.0f;
    // (The handle's hand's fingers are closed by the time the glove is on it, 0.7 of the way a frame at 72 Hz: at the rifles' levers' 0.35 the bar went
    // through the finger coming round it for 0.1 s. Let go of, they open at that 0.35, the bar free at once; its thumb stays as it lies there till the
    // glove is the hand's again: the hand's own lay in the receiver, 15 mm, all that way, the left's from below and the right's over the top.)
    const bool onHandle = g.handle >= 0 && g.handleFingers;
    g.comingOff = g.comingOff && g.handle < 0 && !g.have && !g.ease && !f.hand[r.side & 1].busy && g.glove > 0.0f;
    const float rate = std::min(1.0f, dt / (onHandle ? 0.02f : 0.04f));
    g.handleShare += ((onHandle ? 1.0f : 0.0f) - g.handleShare) * rate;
    if (!g.comingOff)
        g.handleThumb += ((onHandle ? 1.0f : 0.0f) - g.handleThumb) * rate;
    r.handleFingers = std::max(g.handleShare, g.handleThumb) > 0.001f ? g.handleFingers : nullptr;
    r.handleShare = r.handleFingers ? g.handleShare : 0.0f;
    r.handleThumb = r.handleFingers ? g.handleThumb : 0.0f;
    r.holding = g.have || g.handle >= 0;
    // The forgiving catch's glove as drawn against the hand, frame to frame, on the gun: how much further its middle moved than the hand's own, and how
    // much more it turned (a glove held still on the way while the hand wobbles moves nothing; all the drawn paths are held to a centimetre and 13
    // degrees a frame at 72 Hz beyond the hand's: shellloadtest T13, T14; hands.cpp says a shelltest round's most).
    if (forgive && gunOk && seen[r.side] && r.side != f.gunHand && (r.gloveBlend <= 0.0f || r.gloveBlend >= 1.0f)) {
        const int s = r.side;
        float hand[12], drawnG[12], bind[3], mdNow[3], mdWas[3], mhNow[3], mhWas[3];
        Compose(toGun, f.hand[s].glove, hand);
        std::memcpy(drawnG, r.gloveBlend >= 1.0f ? r.gloveOnGun : hand, sizeof(drawnG));
        if (g.haveStep && g.stepSide == s && Finite(drawnG, 12) && Finite(hand, 12)) {
            MiddleBind(s, bind);
            Transform(drawnG, bind, mdNow), Transform(g.stepDrawn, bind, mdWas);
            Transform(hand, bind, mhNow), Transform(g.stepHand, bind, mhWas);
            r.gloveStep = std::fmax(0.0f, Distance(mdNow, mdWas) - Distance(mhNow, mhWas));
            r.gloveStepTurn = std::fmax(0.0f, TurnBetween(drawnG, g.stepDrawn) - TurnBetween(hand, g.stepHand));
        }
        std::memcpy(g.stepDrawn, drawnG, sizeof(drawnG));
        std::memcpy(g.stepHand, hand, sizeof(hand));
        g.stepSide = s;
        g.haveStep = Finite(drawnG, 12) && Finite(hand, 12);
    } else {
        g.haveStep = false;
    }
    r.state = g.handle >= 0 ? (g.fromLocked ? "the handle held, the bolt held open" : "the handle held")
              : g.caught   ? "a shell going home in the tube"
              : riding && g.forg && g.pullFor < g.pullT ? "a shell drawn onto the way up the loading port"
              : riding     ? "a shell on its way up the loading port"
              : g.have     ? "a shell in the hand"
              : g.slide    ? "a shell going home in the tube by itself"
              : f.locked   ? "the bolt held open"
                           : "nothing in the hand";
    return r;
}

}  // namespace shellload
