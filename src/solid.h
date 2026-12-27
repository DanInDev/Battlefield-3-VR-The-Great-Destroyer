#pragma once
// A solid world (the owner, 2026-11-05: "CERTIFIED YES but make sure it doesn't get stuck on any walls objects or cars while the player is moving either ...
// VERY VERY ANNOYING"): the gun in hand stops at walls and rests on cover, the free hands stop on walls and parked cars, a shot never starts on the far side
// of a wall. Pure, header only: floats in and out, no call of the game's or the mod's (ground.h alone, for its numbers). src/solidrun.cpp runs it in the
// game, tools/solidtest.cpp in a made-up world.
//
// NOTHING HERE MAY CARRY A DRAWN PLACE FROM ONE FRAME TO THE NEXT. What's drawn is where the hand or the gun really is this frame, plus a push worked out
// from that and the newest answer of the game's rays alone. The only things kept are whether a contact has let go (a latch), how far one is eased in after
// that, and the rays' answers. So the frame the real hand is free of the wall, the drawn one is where it is, to the bit; there's nothing to get stuck.
//
//   - Only what's drawn is moved: never the soldier, never an input, never a tracked hand. The push is a place, never a turn: the aim is as the hands have it.
//   - THE GUN HOLDS WHILE THE SOLDIER MOVES TOO (weapon.txt "solidwalk 1", the default since 2026-12-23): gunslide.h, with its own rules. Two things of it are
//     carried over a picture: the places in the world of the faces it met (a tenth of a second after the last ray that met them) and, going from one way out to
//     another, how far it has come (a fifth of a second at the most). The rest of this list is the hands' and, with "solidwalk 0", the gun's.
//   - While the soldier moves (walks, turns with the stick, crouches, is carried), nothing else holds: moving is told by the room's own way into the world, not by
//     the game's eye (that steps 30 times a second and stands 7.7 cm ahead of the soldier along the look: swinging the gun moves it).
//   - Pushed further than a little (the gun 22 cm, 10 of them sideways), it lets go the same frame, and holds again only once the real one has been out of
//     the wall. A hand that came in through the wall's own face is held as deep as an arm goes in (0.50); one that came some other way (put under a desk,
//     round a pillar) only while it's no more than 10 cm in.
//   - A wall counts only where the newest ray found it: no wall is remembered, so there's none on a doorway's air or past a wall's end.
//
// The owner, 2026-12-21: "so that it doesn't look like the gun or hands sinking into a wall, floor, character models, or even desks, cars, all of it pretty
// much". So a floor, a desk, a sill hold a free hand as a wall does, and carry the gun wherever it comes lowest (its muzzle, its handguard, its magazine,
// its stock), and a soldier who stands is solid too: all by the same rules, for the same few centimetres.
//
// The owner, 2026-12-22: "does the collision now work for every single level especially when I'm prone?" Lying, his eyes are 0.3 m over the game's ground and
// his real hands, in his chair, 10 to 60 cm under it, for minutes. So THE FLOOR HE'S ON is a case of its own (StepFloor; weapon.txt "solidfloor"): what's
// drawn in the hands is lifted straight up onto it, however deep the real hands are, moving or not, and never let go of. That's no way to get stuck: a lift
// straight up holds nothing back, and it's worked out afresh each frame too (kept is only what's known of the floor: its height and slope under each part).
// The gun and a hand that works at it are lifted alike, so a reload fits as the real hands have it, and what judges the hands reads their real places.

#include <cfloat>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "ground.h"
#include "guntops.h"

namespace solid {

// ---- The defaults: the gun and the hands on for everyone (the owner, 2026-12-22: every object, "man ALL OF IT"), shots round corners off; a word's 0 takes
// each off (weapon.txt "solidgun", "solidhands", "cornershots", "solidlog") ----
inline constexpr bool kGunByDefault = true, kHandsByDefault = true, kCornersByDefault = false;
inline constexpr bool kWalkByDefault = true;   // weapon.txt "solidwalk": the gun stays outside of what it meets while he moves too, pushed aside past an edge (gunslide.h)
inline constexpr bool kFloorByDefault = true;  // weapon.txt "solidfloor": with either of the first two on, the floor he's on by its own rule
// "cornershots 1" turning the bullets' own way past the aim's limit (30 degrees from the head): only once the game has been seen flying a rifle's bullets
// along that way (weapon.txt "cornertest": docs/research/solid-world.md). Off, cornershots reaches round corners with the start alone.
inline constexpr bool kCornerWay = false;

inline constexpr float kGunMost = 0.22f;    // the gun pushed at most, in all (metres)
inline constexpr float kGunSide = 0.10f;    // ... and sideways of its barrel
// "It's got to collide with the wall all the way. No matter what ... I don't want any sink-ins at all" (the owner, 2026-12-22, seeing a rifle 58 cm in one): what the gun or
// a hand went into holds it however hard it's pushed. No limit: these are further than an arm is long, against numbers that can't be.
inline constexpr float kGunHeld = 2.0f;     // ... the gun at a wall, any thing that goes on all round where the barrel meets it, him standing there: any way out of it. (An edge the
                                            //     barrel only crosses, a cover's, a post's, lets it go past kGunMost as before.)
inline constexpr float kRoundFrom = 0.30f, kRoundPast = 0.10f, kRound = 0.133f;  // ... "goes on": something in the way 10 cm to each side along the face too: a ray from so far before
                                            //     where the barrel meets it, to so far past it and aside (into a corner's other wall as well)
inline constexpr float kRoundHeld = 0.7f;   // ... so much of that once held: no flicker at an edge
inline constexpr unsigned long long kRoundFor = 150;  // milliseconds: ... known so long
inline constexpr float kGunHeldAgain = 0.05f;  // ... let go of past its limit, held again so much under it
inline constexpr float kGunDrop = 0.16f;    // ... with no room before the eye along its sights (there's only wall to aim at): down past the eye by so much, and back as far as it must
inline constexpr float kGunOut = 0.10f;     // ... let go of from deeper than its own limit (his first step from the wall): back into his hands over this (seconds)
inline constexpr float kHandMost = 0.25f;   // a hand (at 0.10 it popped into a van's side in the middle of a push: seen in the game 2026-12-22, and cured with 0.25)
inline constexpr float kHandHeld = 2.0f;    // ... at what it went into through its face, a wall, a desk's top: no limit either (0.50 till the owner's rule of 2026-12-22, kGunHeld's)
inline constexpr unsigned long long kCameFor = 1000;  // milliseconds: ... in the last so long, by its way kept in steps of kCameStep (walked in too: he stands, and it's held)
inline constexpr float kCameStep = 0.015f, kCameLeap = 1.0f;
inline constexpr float kHandBegin = 0.10f;  // ... a hold begins no deeper than this, whatever the limit: a hand put under a desk isn't thrown up onto it
inline constexpr float kRestMost = 0.10f;   // the gun lifted onto a floor, a desk, cover
inline constexpr float kRestEye = 0.06f;    // ... with an eye along its sights
inline constexpr float kDeeper = 2.0f;      // once a hand or the gun lies on a top (a table, a bonnet), it stays on it so many times as deep: nothing under a
                                            // seated player's real hand holds it up. (A hold only begins within the first limit: a hand put under a table isn't
                                            // thrown up onto it. Walls: never deeper.)
inline constexpr int kSoldiersByDefault = 1;  // weapon.txt "solidsoldiers": soldiers stop the gun and the hands (with their own words on): 0 never, 1 standing
                                              // ones, 2 bodies on the ground too (not by default: whether the player's own is met so isn't known)
inline constexpr float kSkin = 0.015f;      // the gap kept between the muzzle and the wall
inline constexpr float kHandSkin = 0.002f;  // ... between a hand and it
inline constexpr float kPatchGun = 0.06f;   // a hit counts for a line passing within this of it: the barrel
inline constexpr float kPatchHand = 0.12f;  // ... a hand's
inline constexpr float kPatchTop = 0.20f;   // ... on a floor or a top (they're wide), a hand's and the gun's parts'
inline constexpr float kPatchShot = 0.15f;  // ... a shot's start
inline constexpr float kAgeMost = 0.10f;    // an answer older than this is none (seconds)
inline constexpr float kMoveWindow = 0.07f, kMoved = 0.02f, kTurned = 2.0f;  // moving: the room more than this far, or turned so many degrees, in that time
inline constexpr float kCalm = 0.25f;       // so long without, and things are solid again
inline constexpr float kEaseIn = 0.10f;     // a contact taken up again after a let-go comes in over this
inline constexpr float kClear = 0.01f;      // "out of the wall": less than this in it
inline constexpr float kNearHand = 0.25f;   // a hand at work this near the gun: the gun is where the hands hold it (the reloads)
inline constexpr float kBesideBack = 0.02f; // the gun let go of for a hand beside it (further than that hand may be moved): held again this much under that
inline constexpr float kEyeRoom = 0.03f;    // the gun's rear sight kept this far off an eye by a push
inline constexpr float kEyeLine = 0.08f, kEyeLineOff = 0.12f;  // an eye this near the sights' line looks along it; this far off, not
inline constexpr float kHandPast = 0.04f;   // a hand's rays go this far past its furthest finger
inline constexpr float kArmMost = 0.55f;    // a hand never pushed further than this from its shoulder
inline constexpr float kStartBack = 0.03f;  // a shot starts this far before the wall
inline constexpr float kStartNear = 0.13f;  // the wall nearer the game's eye than this: the shot starts at the eye itself
inline constexpr float kStartGrip = 0.05f;  // ... pulled back along the barrel no nearer the grip than this
inline constexpr float kBodyBefore = 0.10f;  // the gun's ray at soldiers begins so far before the hand while he moves
inline constexpr int kFanSpent = 150;       // ms: a fan had no time for all its rays: so long fewer are asked for (gunslide.h)
inline constexpr float kReachPast = 0.08f;  // the gun's rays go this far past the muzzle (a slanted wall's face is met well before its gap is)
inline constexpr float kLeadFrames = 3.0f, kLeadMost = 0.10f;  // ... and as far as it moves in so many frames (an answer is one to three frames late)
inline constexpr float kMovingSpeed = 0.7f;  // a car's or a door's face moving faster than this isn't one to stop at (m/s)
inline constexpr float kFaceUp = 0.7f;       // a normal's y over this: a floor or a top
inline constexpr float kUnderUp = 0.35f, kUnderDown = 0.10f;  // the rays down at what's under the gun: from so far over its lowest part to so far under it
inline constexpr float kBodyBack = 0.20f;    // a hand's ray at soldiers begins this far before its palm (the player's own body is behind that)
// The floor he's on: a top within so far of the plane of the floor under him (a kerb, a step, a slope's rise); that one looked for so far under his eye; the
// lift at most; how fast what's known of its height goes to what a ray says now (a kerb come to is a quick rise, not a jump); kept so long without a word;
// a face as steep as this no more; how soon its slope is believed.
inline constexpr float kFloorBand = 0.35f, kFeetFar = 2.6f, kFloorMost = 1.0f, kFloorRate = 2.5f, kFloorKept = 1.0f, kFloorFace = 0.3f, kFloorSlope = 0.12f;
inline constexpr float kFloorSkin = 0.005f;  // the gun this far over it (a hand: kHandSkin)
inline constexpr float kFloorEye = 0.10f;    // with an eye at its sights the gun stays with the eye, so far into the floor at most
inline constexpr float kFloorNear = 0.15f;   // its rays asked from this far over the band
inline constexpr float kProneEye = 0.3f;     // the game's eye over its ground, lying: a floor the rays don't see (stood.h) is this far under it
inline constexpr float kJoinGun = 0.35f;     // ... and from here on not at all (kNearHand's other end: HoldShare, solidhold.h)
// A gun pushed far back out of a wall takes a free hand beside it that far only from right by it (all the way to the first, no further than kGunMost past the second), and never
// nearer that hand's shoulder than this (in the game, 2026-12-22, with no limit on the gun: 72 cm back, the hand 30 cm beside it behind his own eyes).
inline constexpr float kByHand = 0.08f, kByHandOff = 0.18f, kHandRoom = 0.30f;
// On the floor he lies on: a hand this near the gun goes up with it alike; from the second to the third the gun with the hand. (0.25, 0.35 and 0.50 till 2026-12-22:
// the left hand down at his belly for a magazine, 40 cm under the ground as a seated player's is, took the rifle in the still right hand up before his eyes.)
inline constexpr float kWithGun = 0.15f, kUpGun = 0.20f, kByGun = 0.35f;
// A hand at a reload far back out of a wall: from kNearHand on it goes with the gun, none of it from kCarryOff on, and it's never drawn over there or back faster than this (m/s, over its own way).
inline constexpr float kCarryOff = 0.55f, kCarryFast = 3.5f;
inline constexpr float kWithEase = 0.15f;    // ... each coming on and off over this at the least
inline constexpr float kPi = 3.14159265f;

enum Tag : uint8_t {
    kBarrel,        // the trigger hand's place on the bore -> the muzzle and a little on: what stops the gun
    kEye,           // the game's eye -> where the shot starts
    kEyeGrip,       // the game's eye -> the trigger hand
    kEyeHead,       // the game's eye -> the player's own head
    kHeadMuzzle,    // the player's own head -> where the shot starts
    kShoulderGrip,  // the shoulder -> the trigger hand
    kPalm0,         // the left shoulder -> its palm and a little on; the right's
    kPalm1,
    kAhead0,        // the left palm -> where it's going, or along its fingers; the right's
    kAhead1,
    kBarrelBody,    // as the barrel's, at soldiers
    kBody0,         // just before the left palm -> as far as its own: at soldiers; the right's
    kBody1,
    kUnder,         // down through the gun's parts, one ray each (kProbes): what it rests on
    kUnderLast = kUnder + 3,
    kFeet,          // the game's eye -> down: the floor he's on
    kFloor0,        // down through the left palm; the right's
    kFloor1,
    kKeep0,         // straight at the face that holds the left hand, through its palm; the right's
    kKeep1,
    kArmIn,         // the trigger hand's shoulder -> that hand and a little on, at a wall or just walked: the wall the hand itself is in
    kRound0,        // round where the barrel meets something: whether that goes on, left, right, up and down along its face (two a frame)
    kRoundLast = kRound0 + 3,
    kSweep,         // the barrel some pictures on (gunslide.h)
    kEdge0,         // from outside, just behind a face the gun met, back toward where it met it: its edges (four)
    kEdgeLast = kEdge0 + 3,
    kTried0,        // the barrel where it's drawn instead, or was to be: what's in the way there (three)
    kTriedLast = kTried0 + 2,
    kArmHome,       // the trigger hand -> its shoulder, something being between: whether the hand's in it or beyond it
    kBehind,        // from the hand back along the barrel, something being in its way: what it can't be drawn back into
    kLow,           // the hand -> the place of the gun's magazine, stock or handguard that's in something, or goes first: what it's in
    kLowNext,       // ... and each of the others in turn
    kSide,          // from the bore out to the gun's left and right, in turn
    kStay,          // along under the gun on a top, just below that, from before it and from behind it in turn: where the top ends (gunstay.h)
    kMen0,          // a man has the gun off the hand (solidmen.h): from its place that goes first out past where he has it; from each other place in turn; and back at a face known there
    kMenLast = kMen0 + 2,
    kTop0,          // down through the gun and a little ahead of it, where the least is known (guntops.h)
    kTopLast = kTop0 + guntops::kAsks - 1,
    kTags
};
inline constexpr int kProbes = kUnderLast - kUnder + 1;
inline constexpr int kFloors = kProbes + 2;  // what the floor is looked for under: the gun's parts, the hands
inline bool AtSoldiers(int tag) {
    return tag == kBarrelBody || tag == kBody0 || tag == kBody1;
}

enum class Why : uint8_t { kHolds, kOff, kMoving, kNoMap, kNoAnswer, kTooDeep, kEyeNear, kReload, kScene, kSeat, kNoGun, kArm, kHandBusy, kBeside, kWhys };
inline const char* WhyText(Why w) {
    static constexpr const char* kText[] = {"holds",       "off",     "moving",     "the room's way into the world isn't known", "no answer",
                                            "too deep",    "the eye", "a reload",   "a scene",                                    "a seat",
                                            "no gun of its own in hand", "the arm's length", "the hand is busy", "further than the hand beside it may go"};
    return kText[static_cast<int>(w) < static_cast<int>(Why::kWhys) ? static_cast<int>(w) : 0];
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// Small sums.

inline float Dot(const float* a, const float* b) {
    return a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
}
inline float Length(const float* a) {
    return std::sqrt(Dot(a, a));
}
inline float Apart(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return Length(d);
}
inline bool Fine(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!(std::fabs(v[i]) <= FLT_MAX))
            return false;
    return true;
}
inline float Within(float v, float low, float high) {
    return v < low ? low : v > high ? high : v;
}
// (A frame's seconds: none for a number that isn't one, a tenth at most.)
inline float Seconds(float dt) {
    return dt > 0.0f ? std::fmin(dt, 0.1f) : 0.0f;
}
inline float Smooth(float low, float high, float v) {
    const float t = Within((v - low) / (high - low), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}
// (Row-major 3x4: a rotation and a place, as the mod's own.)
inline void Place(const float* m, const float* p, float* out) {
    const float x = p[0], y = p[1], z = p[2];
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * x + m[i * 4 + 1] * y + m[i * 4 + 2] * z + m[i * 4 + 3];
}
inline void Turn(const float* m, const float* v, float* out) {
    const float x = v[0], y = v[1], z = v[2];
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * x + m[i * 4 + 1] * y + m[i * 4 + 2] * z;
}
inline void TurnBack(const float* m, const float* v, float* out) {
    const float x = v[0], y = v[1], z = v[2];
    for (int i = 0; i < 3; ++i)
        out[i] = m[i] * x + m[4 + i] * y + m[8 + i] * z;
}
inline void Then(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
inline float Wrap(float radians) {
    return std::remainder(radians, 2.0f * kPi);
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// What counts as solid.

// Whether what a ray met stops things, by its kind alone: the terrain, the level's meshes, what breaks; a thing that moves (a car, a door) only once it has
// been seen standing (Things). Never a soldier, a body, water, a trigger's volume, nor what isn't known. Nor a face seen from behind: the ray began inside it.
inline bool Stops(ground::What what, const float* normal, const float* way) {
    if (what != ground::kTerrain && what != ground::kStatic && what != ground::kGroup && what != ground::kBreakable && what != ground::kMoving)
        return false;
    return Fine(normal, 3) && Fine(way, 3) && Dot(normal, way) < -1e-4f;
}
// ... and what a ray at soldiers met: a soldier but the player's own (self, 0 not known: then nobody), or a body; nothing else (the walls have their own rays).
inline bool StopsAsSoldier(ground::What what, uint32_t entity, uint32_t self, const float* normal, const float* way) {
    if (what != ground::kBody && !(what == ground::kCharacter && self && entity != self))
        return false;
    return Fine(normal, 3) && Fine(way, 3) && Dot(normal, way) < -1e-4f;
}

// A car or a door: solid from its second answer in a row whose face hasn't gone anywhere (kMovingSpeed), by the ray that met it. The faces compared by how
// far each one's point lies off the other's plane, the less of the two: sliding round a parked car's edge isn't the car moving. A soldier isn't told so where his own speed is known: a ray
// that slides from his arm to his back as one walks up to him would have him moving all the while (2026-12-23: 23 cm of rifle in a man who knelt, out again in one picture).
struct Things {
    struct One {
        uint32_t entity = 0;
        float point[3] = {}, normal[3] = {};
        int agreed = 0;
    };
    One of[kTags];
};
inline bool Standing(Things::One& t, uint32_t entity, const float* point, const float* normal, float seconds) {
    if (t.entity == entity && t.agreed > 0) {
        const float d[3] = {point[0] - t.point[0], point[1] - t.point[1], point[2] - t.point[2]};
        const float off = std::fmin(std::fabs(Dot(d, t.normal)), std::fabs(Dot(d, normal)));
        t.agreed = off <= kMovingSpeed * Within(seconds, 0.002f, 0.1f) ? t.agreed + 1 : 1;
    } else {
        t.agreed = 1;
    }
    t.entity = entity;
    std::memcpy(t.point, point, sizeof(t.point));
    std::memcpy(t.normal, normal, sizeof(t.normal));
    return t.agreed >= 2;
}

// One ray's newest answer, in the world less the arms' space's origin (so its floats are fine).
struct Ray {
    bool have = false;      // answered, and lately
    bool hit = false;       // something solid met: it stops things
    bool shot = false;      // ... or a thing that moves not seen standing yet: a shot never starts beyond that either
    float point[3] = {}, normal[3] = {}, from[3] = {};  // (from: where the ray began)
    float to[3] = {};       // ... and where it went
    ground::What what = ground::kUnknown;
    int material = -1;
    bool coarse = false;    // the face of a coarse shape with no detail one there (ground.h's SweepHit says so)
    unsigned long long at = 0;
};

// Whether the line from a (in front of the face) to b goes into it near where the ray met it: depth, how far b is past the face (from -skin: within the gap
// before it); against, how squarely the line meets it (1 head on, 0 along it). within: the ray's point no further than this from the line.
struct Across {
    float depth = 0.0f, against = 0.0f;
};
inline bool Crosses(const float* point, const float* normal, const float* a, const float* b, float within, float skin, Across& out) {
    out = Across{};
    if (!Fine(point, 3) || !Fine(normal, 3) || !Fine(a, 3) || !Fine(b, 3))
        return false;
    float way[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
    const float length = Length(way);
    if (!(length > 0.005f))
        return false;
    for (float& w : way)
        w /= length;
    const float toA[3] = {a[0] - point[0], a[1] - point[1], a[2] - point[2]}, toB[3] = {b[0] - point[0], b[1] - point[1], b[2] - point[2]};
    const float front = Dot(toA, normal), depth = -Dot(toB, normal), against = -Dot(way, normal);
    if (!(front > 0.0f) || !(depth > -skin) || !(against > 1e-4f))
        return false;
    const float along = -Dot(toA, way);  // (from a to the ray's point's foot on the line)
    const float off[3] = {-toA[0] - along * way[0], -toA[1] - along * way[1], -toA[2] - along * way[2]};
    if (!(Length(off) <= within))
        return false;
    out.depth = depth;
    out.against = against;
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The room in the world: how what the hands do in the room lies in the game's world, and whether the soldier moves.

// The last picture's head -> the world (skin::LatestSeenFrom) and the head it was built with give the room -> the world: the head's of the Update before, as
// a rule (hands::Update is given the head the next picture will be built with). In play that way is a turn about the up and a place, nothing else: any tilt
// in it is a wrong pair, so another of the last heads is taken only where it's the better one by that (or, with the tilts alike, by how little it turns).
struct Room {
    static constexpr int kHeads = 5, kSamples = 32;
    float heads[kHeads][12] = {};  // the room -> the head, the newest first
    int headCount = 0;
    float toWorld[12] = {};  // the room -> the world, less origin
    int origin[3] = {};
    bool have = false;      // this frame's is good
    bool everHad = false;
    int which = 0;          // which head it was built with (1: the Update before's)
    float tilt = 0.0f;      // degrees
    struct Sample {
        float m[12];
        int origin[3];
        double at;
    };
    Sample samples[kSamples] = {};
    int next = 0, count = 0;
    double time = 0.0;
    float calm = 0.0f;
    bool moving = true;
    float moved = 0.0f, turned = 0.0f;  // over the window (metres, degrees), for the log
    bool jumped = false;                // put somewhere else, this frame
};

inline float YawOf(const float* m) {
    return std::atan2(m[2], m[10]);
}

inline void StepRoom(Room& r, const float* seenFrom, const float* seenOrigin, const float* fromHead, const float* headPose, float dt) {
    r.time += dt > 0.0f && dt <= 10.0f ? dt : 0.0f;
    r.jumped = false;
    if (!fromHead || !headPose || !Fine(fromHead, 12) || !Fine(headPose, 12)) {
        r.have = false;
        r.headCount = 0;
        r.count = 0;
        r.moving = true, r.calm = 0.0f;
        return;
    }
    for (int i = Room::kHeads - 1; i > 0; --i)
        std::memcpy(r.heads[i], r.heads[i - 1], sizeof(r.heads[i]));
    std::memcpy(r.heads[0], fromHead, sizeof(r.heads[0]));
    r.headCount = r.headCount < Room::kHeads ? r.headCount + 1 : Room::kHeads;
    r.have = false;
    float map[12];
    const float head[3] = {headPose[3], headPose[7], headPose[11]};
    if (seenFrom && seenOrigin && Fine(seenFrom, 12) && Fine(seenOrigin, 3) && std::fabs(seenOrigin[0]) < 1e6f && std::fabs(seenOrigin[1]) < 1e6f &&
        std::fabs(seenOrigin[2]) < 1e6f && r.headCount > 1) {
        const auto tiltOf = [](const float* m) { return std::acos(Within(m[5], -1.0f, 1.0f)) * 180.0f / kPi; };
        const auto turnOf = [&](const float* m) { return r.everHad ? std::fabs(Wrap(YawOf(m) - YawOf(r.toWorld))) * 180.0f / kPi : 0.0f; };
        int best = 1;
        Then(seenFrom, r.heads[1], map);
        float tilt = tiltOf(map), turn = turnOf(map);
        for (int k = 0; k < r.headCount; ++k) {
            if (k == 1)
                continue;
            float m[12];
            Then(seenFrom, r.heads[k], m);
            const float t = tiltOf(m), y = turnOf(m);
            if (t < tilt - 0.3f || (t < tilt + 0.3f && y < turn - 0.3f)) {
                best = k, tilt = t, turn = y;
                std::memcpy(map, m, sizeof(map));
            }
        }
        r.which = best;
        r.tilt = tilt;
        const int origin[3] = {static_cast<int>(std::lround(seenOrigin[0])), static_cast<int>(std::lround(seenOrigin[1])), static_cast<int>(std::lround(seenOrigin[2]))};
        bool good = tilt <= 5.0f && Fine(map, 12);
        if (good && r.everHad) {
            // (Put somewhere else, or a scene's camera: everything lets go.)
            float now[3], before[3];
            Place(map, head, now);
            Place(r.toWorld, head, before);
            float d[3];
            for (int i = 0; i < 3; ++i)
                d[i] = (now[i] - before[i]) + static_cast<float>(origin[i] - r.origin[i]);
            if (!(Length(d) <= 0.5f)) {
                good = false;
                r.jumped = true;
                r.count = 0;
            }
        }
        if (Fine(map, 12)) {
            std::memcpy(r.toWorld, map, sizeof(map));
            std::memcpy(r.origin, origin, sizeof(origin));
            r.everHad = true;
        }
        r.have = good;
    }
    if (!r.have) {
        r.count = 0;
        r.moving = true, r.calm = 0.0f;
        r.moved = r.turned = 0.0f;
        return;
    }
    // Moving: how far the room has gone at the head's own place, that place held still (so neither a lean nor a turn of the head counts), and turned, since
    // the sample of kMoveWindow ago. At once; and not again till kCalm without.
    float now[3];
    Place(r.toWorld, head, now);
    const Room::Sample* then = nullptr;
    for (int k = 1; k <= r.count; ++k) {
        const Room::Sample& s = r.samples[(r.next - k + Room::kSamples) % Room::kSamples];
        then = &s;
        if (r.time - s.at >= kMoveWindow)
            break;
    }
    r.moved = r.turned = 0.0f;
    if (then) {
        float was[3], d[3];
        Place(then->m, head, was);
        for (int i = 0; i < 3; ++i)
            d[i] = (now[i] - was[i]) + static_cast<float>(r.origin[i] - then->origin[i]);
        r.moved = Length(d);
        r.turned = std::fabs(Wrap(YawOf(r.toWorld) - YawOf(then->m))) * 180.0f / kPi;
    }
    Room::Sample& s = r.samples[r.next];
    std::memcpy(s.m, r.toWorld, sizeof(s.m));
    std::memcpy(s.origin, r.origin, sizeof(s.origin));
    s.at = r.time;
    r.next = (r.next + 1) % Room::kSamples;
    r.count = r.count < Room::kSamples ? r.count + 1 : Room::kSamples;
    if (!(r.moved <= kMoved) || !(r.turned <= kTurned)) {
        r.moving = true;
        r.calm = 0.0f;
    } else {
        r.calm += Seconds(dt);
        if (r.moving && r.calm >= kCalm)
            r.moving = false;
    }
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// One contact's own memory: whether it has let go, and how far it's eased in. No place.

struct Contact {
    bool latched = false;  // let go of too deep: not again till it's been out of the wall
    float ease = 1.0f;     // (1 all of the push; from 0 after a let-go)
    float pushed = 0.0f;   // last frame's push (metres): for the log and the ease alone, never drawn from
    Why why = Why::kOff;
};

// A gate shut, or no answer: free this frame, and eased in when it's back.
inline void LetGo(Contact& c, Why why) {
    c.ease = 0.0f;
    c.pushed = 0.0f;
    c.why = why;
}

// The contact's share of a push this frame (0 to 1), a push being worked out.
inline float EaseIn(Contact& c, float dt) {
    c.ease = Within(c.ease + Seconds(dt) / kEaseIn, 0.0f, 1.0f);
    return c.ease;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The gun at a wall.

// The way out for a muzzle depth past a face (the gap in it): met squarely, back along the barrel (the sights stay on their line, the shot goes where it
// did); met at a slant, out along the face's normal; between the two, over a smooth blend. Either takes the muzzle out by the whole depth.
inline void WayOut(const float* forward, const float* normal, float depth, float against, float* push) {
    const float w = Smooth(0.35f, 0.70f, against);
    const float back = w > 0.0f ? depth / against * w : 0.0f;
    for (int i = 0; i < 3; ++i)
        push[i] = normal[i] * depth * (1.0f - w) - forward[i] * back;
}

// How far back the gun may come toward the eyes (metres): its nearest part on the sights' line kept kEyeRoom off an eye that looks along that line. eyes in
// the gun's space; line, a point on the sights' line there, slope how far it falls a metre forward; rearZ, its nearest part along z. A little room is none,
// growing smoothly from 2 to 4 cm, and an eye off the line (kEyeLine to kEyeLineOff) leaves it all.
inline float RoomToEyes(const float eyes[2][3], const float* line, float slope, float rearZ, float most) {
    float room = most;
    for (int e = 0; e < 2; ++e) {
        const float* p = eyes[e];
        if (!Fine(p, 3) || p[2] >= rearZ)
            continue;
        const float y = line[1] - slope * (p[2] - line[2]);
        const float off = std::sqrt((p[0] - line[0]) * (p[0] - line[0]) + (p[1] - y) * (p[1] - y));
        float free = rearZ - p[2] - kEyeRoom;
        free = free <= 0.02f ? 0.0f : free >= 0.04f ? free : (free - 0.02f) * 2.0f;
        free = std::fmin(free, most);
        room = std::fmin(room, free + (most - free) * Smooth(kEyeLine, kEyeLineOff, off));
    }
    return room;
}

// How much an eye looks along the sights (1: on their line, behind them; 0: neither eye near it), in RoomToEyes' terms: the gun isn't lifted off that eye.
inline float Aligned(const float eyes[2][3], const float* line, float slope, float rearZ) {
    float most = 0.0f;
    for (int e = 0; e < 2; ++e) {
        const float* p = eyes[e];
        if (!Fine(p, 3) || p[2] >= rearZ)
            continue;
        const float y = line[1] - slope * (p[2] - line[2]);
        most = std::fmax(most, 1.0f - Smooth(kEyeLine, kEyeLineOff, std::sqrt((p[0] - line[0]) * (p[0] - line[0]) + (p[1] - y) * (p[1] - y))));
    }
    return most;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The shot's start.

enum class Start : uint8_t {
    kAsToday,  // nothing known: at the muzzle, as before this
    kClear,    // the game's eye sees the muzzle: at it
    kSeen,     // the player leaned out and sees it: at it
    kBlind,    // the hand reached round a corner: at it (and a hip shot's scatter: Blind)
    kShort,    // back along the barrel, before the wall it's through
    kBefore,   // before the wall between the eye and the muzzle
    kCamera,   // ... that's right at the eye: from the eye
    kStarts
};
inline const char* StartText(Start s) {
    static constexpr const char* kText[] = {"as before", "clear", "seen by the player", "round a corner", "back along the barrel", "before the wall", "at the game's eye"};
    return kText[static_cast<int>(s) < static_cast<int>(Start::kStarts) ? static_cast<int>(s) : 0];
}

// Every place in one space (the world less an origin); eye the game's, head the player's. The rays: have false, nothing known of that one.
struct ShotIn {
    float eye[3] = {}, grip[3] = {}, muzzle[3] = {}, forward[3] = {}, head[3] = {}, shoulder[3] = {};
    Ray rays[kTags];
};
struct ShotOut {
    Start how = Start::kAsToday;
    float start[3] = {};    // (the muzzle to the bit where it's the muzzle)
    float shortBy = 0.0f;   // how far off the muzzle (metres)
};

// What a ray says of the line a -> b now: 1 something's in it, 0 clear, -1 not known.
inline int Between(const Ray& r, const float* a, const float* b, Across& across) {
    if (!r.have)
        return -1;
    return r.shot && Crosses(r.point, r.normal, a, b, kPatchShot, 0.0f, across) ? 1 : 0;
}

inline ShotOut ShotStart(const ShotIn& in) {
    ShotOut out;
    std::memcpy(out.start, in.muzzle, sizeof(out.start));
    if (!Fine(in.eye, 3) || !Fine(in.muzzle, 3) || !Fine(in.grip, 3) || !Fine(in.forward, 3))
        return out;
    Across em, other, gm;
    const int eye = Between(in.rays[kEye], in.eye, in.muzzle, em);
    if (eye < 0)
        return out;
    if (eye == 0) {
        out.how = Start::kClear;
        return out;
    }
    // (He leaned out: his own head sees the muzzle, and nothing stands between it and the soldier's.)
    if (Fine(in.head, 3) && Between(in.rays[kEyeHead], in.eye, in.head, other) == 0 && Between(in.rays[kHeadMuzzle], in.head, in.muzzle, other) == 0) {
        out.how = Start::kSeen;
        return out;
    }
    const int barrel = Between(in.rays[kBarrel], in.grip, in.muzzle, gm), grip = Between(in.rays[kEyeGrip], in.eye, in.grip, other);
    const int arm = Fine(in.shoulder, 3) ? Between(in.rays[kShoulderGrip], in.shoulder, in.grip, other) : -1;
    if (barrel == 0 && (grip == 0 || arm == 0)) {
        out.how = Start::kBlind;
        return out;
    }
    if (barrel == 0 && grip < 0)
        return out;  // (the arm's own ray not back yet: a frame or two as before)
    // Through the wall with the hand on this side of it: back along the barrel, so it stays on the sights' line.
    if (barrel == 1 && grip != 1) {
        // (How squarely the barrel itself meets it: the sights' line is above the hand, so the line from the hand to it isn't quite the barrel's.)
        const float against = std::fmax(-Dot(in.forward, in.rays[kBarrel].normal), 0.02f);
        const float back = std::fmax(gm.depth / against + kStartBack, (gm.depth + 0.01f) / against);
        const float toMuzzle[3] = {in.muzzle[0] - in.grip[0], in.muzzle[1] - in.grip[1], in.muzzle[2] - in.grip[2]};
        if (Dot(toMuzzle, in.forward) - back >= kStartGrip) {
            for (int i = 0; i < 3; ++i)
                out.start[i] = in.muzzle[i] - in.forward[i] * back;
            out.how = Start::kShort;
            out.shortBy = back;
            return out;
        }
    }
    // The arm itself through it: on the eye's side of what's between.
    float way[3] = {in.muzzle[0] - in.eye[0], in.muzzle[1] - in.eye[1], in.muzzle[2] - in.eye[2]};
    const float length = Length(way);
    const float to = length - em.depth / em.against;
    if (!(to >= kStartNear)) {
        std::memcpy(out.start, in.eye, sizeof(out.start));
        out.how = Start::kCamera;
        out.shortBy = length;
        return out;
    }
    const float at = to - std::fmin(std::fmax(kStartBack, 0.01f / em.against), to);
    for (int i = 0; i < 3; ++i)
        out.start[i] = in.eye[i] + way[i] / length * at;
    out.how = Start::kBefore;
    out.shortBy = length - at;
    return out;
}

// A thing settled on and off (blind fire's scatter: on after 0.1 s, off after 0.3).
struct Settled {
    bool on = false;
    float wanted = 0.0f;
};
inline bool Settle(Settled& s, bool want, float dt, float onAfter = 0.1f, float offAfter = 0.3f) {
    s.wanted = want == s.on ? 0.0f : s.wanted + Seconds(dt);
    if (want != s.on && s.wanted >= (want ? onAfter : offAfter))
        s.on = want, s.wanted = 0.0f;
    return s.on;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The whole of it, a frame at a time.

struct Switches {
    bool gun = kGunByDefault, hands = kHandsByDefault, corners = kCornersByDefault, log = false;
    int soldiers = kSoldiersByDefault;  // (nothing by itself; nor the floor's own rule)
    bool floor = kFloorByDefault;
    bool walk = kWalkByDefault;  // (nor this)
    bool whole = guntops::kOnByDefault;  // weapon.txt "solidtops": the whole gun on tops of every kind (guntops.h)
    float gunMost = kGunMost, gunHeld = kGunHeld, restMost = kRestMost, handMost = kHandMost, handHeld = kHandHeld;
    bool Any() const {
        return gun || hands || corners || log;
    }
};

inline constexpr int kSpheresMost = 40;

// One part of the gun that may come to lie on something: a ray down through at finds what's under it, and none of its points goes into that. The gun's space.
struct Probe {
    static constexpr int kMost = 12;
    float at[3] = {};
    int n = 0;
    float points[kMost][3] = {};
};

struct FrameIn {
    float dt = 0.0f;
    unsigned long long now = 0;                   // milliseconds
    bool gap = false;                             // frames went by without this: everything afresh
    float fromHead[12] = {}, headPose[12] = {};   // the room -> the head this Update, and back
    const float* seenFrom = nullptr;              // the last picture's head -> the world less seenOrigin (null: none)
    const float* seenOrigin = nullptr;
    Why shut = Why::kHolds;                       // anything but kHolds: nothing holds, and why (a scene, a seat)
    // The gun in hand as the hands hold it.
    bool gun = false;
    uint32_t gunId = 0;
    Why gunShut = Why::kHolds;                    // ... the gun alone (a reload)
    float gunPose[12] = {};                       // its space -> the head's
    float tip[3] = {}, grip[3] = {};              // its muzzle, and the trigger hand's place along its bore (x and y the muzzle's), its space
    float shotAt[3] = {};                         // where its shot starts on it (its sights' line at the muzzle)
    float roomToEyes = FLT_MAX;                   // how far back it may come (RoomToEyes)
    int probes = 0;                               // its handguard's underside, its muzzle's end, its magazine, its stock
    Probe probe[kProbes];
    const float (*low)[3] = nullptr;              // ... how low it is along all its length, its space (guntops.h; none: its parts' points)
    int lows = 0;
    uint32_t self = 0;                            // the player's own character, as the rays name it (0 not known)
    bool haveShotEye = false;
    float shotEye[3] = {};                        // the game's eye (the world)
    bool haveShoulder = false;
    float shoulder[3] = {};                       // the trigger hand's shoulder (the head's space)
    bool prone = false;                           // the soldier lies (the game's own pose, settled)
    float aligned = 0.0f;                         // an eye looks along the gun's sights (1; 0 none): they stay with it
    float propped = 0.0f;                         // how far proneaim.h has the gun out of the ground he lies on already, by every place of it (0 to 1): so much less of what the one ray a part says
    float eyeSinks = 1.0f;                        // ... and how much of kFloorEye there still is meanwhile
    bool turned = false;                          // ... gunPose is as that has it, and before it was this: how the hands bring it to the ground (gunknock.h)
    float unturned[12] = {};
    float beside = 0.0f;                          // how much of the gun's push a hand beside it goes with (solidhold.h; 0 none is): never past kHandMost for that hand
    int flyingTo = -1;                            // no gun in a hand, one flying into this one
    bool together = false;                        // what's in the hands is in both (a pistol, a mortar)
};

struct HandIn {
    bool free = false;                            // its own tracked glove, holding nothing, on nothing, working nothing
    bool drawn = false;                           // where its glove is drawn is known (palm and spheres), whatever it holds
    bool on = false;                              // on the gun in hand
    float away = FLT_MAX;                         // else how far from that gun (metres)
    bool haveShoulder = false;
    float shoulder[3] = {}, palm[3] = {}, wrist[3] = {};  // the head's space
    float velocity[3] = {};                       // its controller's own (the room's, m/s)
    int spheres = 0;
    float centre[kSpheresMost][3] = {}, radius[kSpheresMost] = {};  // the glove's (the head's space)
    float share = 1.0f;                           // of its push (HoldShare: a hand with something in it)
    bool soldiers = true;                         // stopped by them (never the knife's)
    float goes = 0.0f;                            // how much of the gun's own push from a wall it's drawn with: beside it, or easing onto or off it (solidhold.h)
};
// A hand with a magazine, a round, a grenade or the knife in it stops at walls and desks as a free one does, but where that thing meets another: at the gun
// (a reload) and at the other hand (a grenade's pin) it's drawn where it really is, and over the ten centimetres before that the push goes smoothly.
inline float HoldShare(float toGun, float toOther) {
    return Smooth(kNearHand, kJoinGun, toGun) * Smooth(kNearHand, kJoinGun, toOther);  // (no number: none)
}

// What the gun still comes up for his floor: not what the eye at its sights lets it sink, nor what proneaim.h has seen to.
inline float StillUp(const FrameIn& in, float need) {
    return std::fmax(need - kFloorEye * Within(in.aligned, 0.0f, 1.0f) * in.eyeSinks, 0.0f) * (1.0f - Within(in.propped, 0.0f, 1.0f));
}

struct Tally {  // since it was last taken (the log's)
    uint32_t frames = 0, fans = 0, rays = 0, lost = 0, hits = 0, stale = 0, notAsked = 0, self = 0;
    float micros = 0.0f, worstRay = 0.0f, worstFan = 0.0f;
    uint32_t kinds[10] = {}, coarse = 0;  // (coarse: of the hits, on what only the coarse shapes have)
    int materials[12] = {};
    uint32_t materialHits[12] = {};
    int materialCount = 0;
    float movedStill = 0.0f, turnedStill = 0.0f, tilt = 0.0f, age = 0.0f;
    uint32_t whichOther = 0, moving = 0;
    uint32_t spent = 0;    // fans whose time was spent before all their rays were cast
    float deepest = 0.0f;  // the muzzle in a wall (real, metres)
    float lifted[3] = {};  // onto the floor he's on, the most: the gun, the hands
    uint32_t letGo[static_cast<int>(Why::kWhys)] = {};
};

// What's known of the floor he's on: its height in the world and its slope (a metre along x, along z), under one part as it is now.
struct Floor {
    bool have = false;
    float y = 0.0f, slope[2] = {};
    unsigned long long seen = 0;
};
struct Feet {  // ... and under his own eye
    bool have = false;
    bool guessed = false;  // no ray sees it: by his eye, lying
    float at[3] = {}, slope[2] = {};
    unsigned long long seen = 0;
};

// A face the gun meets, or is about to, as the newest rays have it (gunslide.h): a tenth of a second after the last that met it, no longer.
struct Patch {
    bool have = false, soldier = false;
    unsigned long long seen = 0, since = 0, used = 0;
    int hits = 0, tag = -1;                            // the rays that met it after the first; the one that did last
    float at[3] = {}, normal[3] = {}, dir[2][3] = {};  // its middle (the world), out of it, level and up along it
    float met[2] = {}, span[4] = {};                   // where along it the newest ray met it; how far to each side any did
    struct Side {
        int known = 0;                                 // 0 not, 1 it goes on so far, 2 an edge there
        float to = 0.0f, corner[3] = {}, normal[3] = {};
    } side[4];
    int by = -1;                                       // the way out taken last: 0 back, 1 to 4 aside past that side's edge
};
// The gun on a top (gunstay.h): what's under each of its parts, where the top ends under it, where it was drawn the last picture.
struct Stay {
    struct Plane {
        bool have = false;
        float at[3] = {}, slope[2] = {};  // (the world)
        unsigned long long seen = 0;
    };
    Plane under[kProbes], top, end[2];  // (end: the top's end met from before the muzzle, from behind the stock)
    bool have = false, was = false, near_ = false, all = false, beside = false;  // (beside: a part of it hangs by the side of what another lies on)
    float up = 0.0f, along = 0.0f, ends[2][3] = {};  // so much over the hands; the place on it, from the hand (0) to the muzzle (1), and those two then (the world, not lifted)
    int by = -1, turn = 0;              // the part that lies on it
    float low[kProbes][3] = {}, drawn[kProbes][3] = {}, line[2][3] = {}, ask[2][3] = {};  // each part's lowest place, as the hands have it and as it was drawn; its barrel; the ray along
    int origin[3] = {};                 // what drawn and line are less: the room's own then, a whole metre further on in the picture he crosses one
    unsigned long long since = 0, off = 0, fell = 0;
    const char* why = "";               // come off it: why
    float doubt = 0.0f;                 // how long it's been on its top by the four places' rule alone (seconds)
    float held[2] = {}, floored = 0.0f; // the hand's and the muzzle's heights the last picture, and the floor's lift then
    bool whole = false;                 // ... its outline known: what it lies on goes by all of it alone
    guntops::Tops tops;                 // what's known under the whole of it
    float by_[3] = {};                  // ... how far off the hands it's drawn, for their rays
    Plane lay;                          // the top it lay on last by what was known; when that was
    unsigned long long sure = 0;
    bool free = false;                  // ... and that there's nothing after it is known
    float firm[4] = {};                 // ... how high it lay these last pictures (the world): a place met for one picture alone holds nothing up after it
};
struct Slide {
    static constexpr int kPatches = 6, kTries = 3;
    Stay stay;
    Patch patch[kPatches];
    int at = -1, next = -1, armAt = -1, held = -1, asked = -1, turn = 0, first = 0;
    bool have = false;                                 // drawn by it the last picture
    float drawn[3] = {}, goal[3] = {}, left = 0.0f;    // ... so far off the hands; what's left (seconds) of the way over to another place
    float men[3] = {};                                 // ... and so much further by a man (solidmen.h, the last picture's): what's there has to be known too
    unsigned long long since = 0;                      // ... and when that began
    bool haveEnds = false, waits = false;
    bool idle = false;                                 // nothing met this last tenth of a second, the gun in his hands: fewer rays, by turns
    unsigned pictures = 0;
    float tries[kTries][3] = {};                       // where it'd be after each thing it was moved out of
    int tried = 0;
    float deepest[kPatches] = {};                      // how deep in each face the deepest of the gun's own places is, as the hands have it (-: before it)
    int part = 0, placeAt = -1;                        // whose turn it is of the gun's own places; the one that was in something
    float ends[2][3] = {}, speed[2][3] = {};           // the hand's and the muzzle's places in the room, and their speeds there
    float gone = 0.0f;
    bool far_ = false;                                 // on its way back into his hands from further off than kStepMost gets it there in kHome
    float spent = 0.0f;                                // how far it went on its tops this picture already (guntops.h's kStepMost)
    float yaw = 0.0f;                                  // the room's, the last picture; when it last snapped round
    bool haveYaw = false;
    unsigned long long snapAt = 0;
};

struct World {
    Room room;
    Slide slide;
    unsigned long long spentTill = 0;   // a fan's time was spent before all its rays were cast: fewer of them till then (gunslide.h's)
    bool byFaces[2] = {};               // a free hand goes by the faces round it, not by rays (glidewhole.h): no room of the fan is kept for it
    Feet feet;
    Floor floors[kFloors];
    float gunNeed = 0.0f;               // how far the gun is to go up onto the floor for its own parts
    float held = 0.0f, with[2] = {}, joins[2] = {};  // a gun in hand; each hand going with it, it with each hand (0 to 1, eased)
    unsigned long long mapAt = 0;       // when the room's way into the world was last known
    unsigned long long nowWas = 0;      // the frame before's time (Stalled)
    unsigned long long stalled = 0, stalledAt = 0;  // how long the last stall was, and when it began
    bool waits = false;                 // it isn't this frame, for a moment: the lifts as they are
    float lift[3] = {};                 // this frame's lifts onto the floor (straight up, metres): the gun and the hands on it, the left hand, the right
    Things things;
    Ray rays[kTags];
    unsigned long long answeredAt = 0;  // the newest answer's cast (ms)
    Contact gun, rest, hands[2];
    bool handOnTop[2] = {};                    // ... held by a floor's or a top's face: only from there is it held twice as deep, or lifted far
    int gunBy = kBarrel, restBy = kUnder, handBy[2] = {kPalm0, kPalm1};  // the ray that found what each is at: the log's
    uint32_t self = 0;
    uint32_t gunId = 0;
    bool haveTip = false;
    float tipWas[3] = {};               // the real muzzle last frame (the world less tipOrigin): its speed, for how far ahead the rays look; never drawn from
    int tipOrigin[3] = {};
    unsigned long long blockedAt = 0;   // when something last stood between the game's eye and the muzzle (0 never)
    unsigned long long roundAt[4] = {}; // when what the barrel is in was last seen to go on, by kRound0's order (0 it doesn't)
    int roundNext = 0;                  // ... which two are asked next
    unsigned long long walkedAt = 0;    // when he last moved
    float gunWall[4] = {};              // the face that holds the gun, or its hand is in: the normal, and how far along it (the world)
    bool gripIn = false;                // the trigger hand went in through it
    float outFrom[3] = {}, outLeft = 0.0f;  // the gun held deep in a wall and let go of: from where (the world's axes), how much of the way is left
    float toWorld[12] = {};             // the head's space -> the world less room.origin, this frame's
    ShotIn shot;                        // this frame's, for the shot's start (shotHave), its places less room.origin
    bool shotHave = false;
    ground::Segment ask[ground::kFanMost] = {};
    int asks = 0;
    float gunDepth = 0.0f;              // the real muzzle past the face (metres; 0 none): the log
    float carriedHand[2][3] = {}, carriedWas[3] = {}, wentBy[2][3] = {};  // ... each hand's own of it (StepCarried); the gun's the picture before; how far each hand went with the gun's own push then
    float carried[3] = {};              // a hand at work on it (a reload), gunslide.h: this frame's push of the gun, the hands at it and what's in them alike, in the draws alone (the world's axes)
    float push[3] = {};                 // this frame's push of the drawn gun (the world's axes, the floor's lift not in it): what a hand beside it goes with
    bool besideOff[2] = {};             // let go of for that hand: off a wall, off what it rests on
    struct Came {                       // a hand's way in the world, a point every kCameStep: did it go in through a face?
        static constexpr int kMost = 40;
        float at[kMost][3] = {};
        int origin[kMost][3] = {};
        unsigned long long when[kMost] = {};
        int newest = -1, count = 0;
    } came[3];  // (the left's, the right's, the trigger hand's with the gun in it)
    struct Face {                       // the wall's face a hand is held at (the world less room.origin)
        float point[3] = {}, normal[3] = {};
    } handWall[2];
    bool handIn[2] = {};                // a hand went in through a face and hasn't been seen free since: whatever is between it and its shoulder holds it
    Tally tally;
};

inline void Reset(World& w) {
    const Tally t = w.tally;
    w = World{};
    w.tally = t;
}

// A frame that took far longer than one (the game loading a part of the level, a picture written): no time has gone by for what's known, or the gun would
// drop into the ground it lies on, or into the wall, and come out of it again. What's known, and an answer from before it that's only back now, is as old
// as it was when that began and a frame or two more; the next answers are its judges. So a frame counts for kFrameMost at the most of what an answer may be
// old (kAgeMost): one of 100 to 150 ms alone had thrown everything known away (the review of 2026-12-22).
inline constexpr unsigned long long kFrameMost = 50;  // milliseconds
inline unsigned long long Renewed(const World& w, unsigned long long at) {
    if (!at || !w.stalled || at > w.stalledAt)
        return at;
    const unsigned long long to = at + w.stalled - kFrameMost, most = w.stalledAt + w.stalled - kFrameMost;
    return to < most ? to : most;
}
inline void Stalled(World& w, unsigned long long now) {
    const unsigned long long gap = w.nowWas && now > w.nowWas ? now - w.nowWas : 0, was = w.nowWas;
    w.nowWas = now;
    if (gap <= kFrameMost || gap > 5000)  // (longer: a load; known anew)
        return;
    w.stalled = gap, w.stalledAt = was;
    for (Ray& r : w.rays)
        r.at = Renewed(w, r.at);
    for (Floor& f : w.floors)
        f.seen = Renewed(w, f.seen);
    w.feet.seen = Renewed(w, w.feet.seen);
    w.mapAt = Renewed(w, w.mapAt);
}

// The rays back: each one's newest answer in place of the one before; one lost keeps the one it had (till it's too old); one not asked is none. seconds:
// since the answer before.
inline void Answered(World& w, const ground::FanAnswer& a) {
    const float seconds = w.answeredAt && a.at > w.answeredAt ? static_cast<float>(a.at - w.answeredAt) / 1000.0f : 0.016f;
    bool asked[kTags] = {};
    float micros = 0.0f;
    int lost = 0;
    ++w.tally.fans;
    for (int i = 0; i < a.n && i < ground::kFanMost; ++i) {
        const ground::Segment& s = a.asked[i];
        if (s.tag >= kTags)
            continue;
        asked[s.tag] = true;
        ++w.tally.rays;
        if (a.lost[i]) {
            ++w.tally.lost;
            ++lost;
            continue;
        }
        const ground::SweepHit& h = a.hit[i];
        micros += h.micros;
        w.tally.worstRay = std::fmax(w.tally.worstRay, h.micros);
        Ray r;
        r.have = true;
        r.at = Renewed(w, a.at);
        std::memcpy(r.from, s.from, sizeof(r.from)), std::memcpy(r.to, s.to, sizeof(r.to));
        // (A ray at soldiers says soldiers alone: what else it met is the other rays'; the player's own is nobody.)
        const bool soldiers = AtSoldiers(s.tag);
        const float way[3] = {s.to[0] - s.from[0], s.to[1] - s.from[1], s.to[2] - s.from[2]};
        const bool soldier = soldiers && h.hit && StopsAsSoldier(h.what, h.entity, w.self, h.normal, way);
        w.tally.self += soldiers && h.hit && h.what == ground::kCharacter && h.entity == w.self;
        if (h.hit && (!soldiers || soldier)) {
            ++w.tally.hits;
            if (h.what < 10)
                ++w.tally.kinds[h.what];
            w.tally.coarse += h.coarse;
            const int most = static_cast<int>(sizeof(w.tally.materials) / sizeof(w.tally.materials[0]));
            int m = 0;
            while (m < w.tally.materialCount && w.tally.materials[m] != h.material)
                ++m;
            if (m == w.tally.materialCount && m < most)
                w.tally.materials[m] = h.material, w.tally.materialHits[m] = 0, ++w.tally.materialCount;
            if (m < most)
                ++w.tally.materialHits[m];
            if (Fine(h.point, 3) && (soldier || Stops(h.what, h.normal, way))) {
                r.shot = true;
                const bool stands = (h.what != ground::kMoving && !soldier) || Standing(w.things.of[s.tag], h.entity, h.point, h.normal, seconds);
                r.hit = soldier && h.speed >= 0.0f ? h.speed <= kMovingSpeed : stands;
                std::memcpy(r.point, h.point, sizeof(r.point));
                std::memcpy(r.normal, h.normal, sizeof(r.normal));
                r.what = h.what;
                r.material = h.material;
                r.coarse = h.coarse;
            }
        }
        if (!h.hit || (h.what != ground::kMoving && !soldier))
            w.things.of[s.tag].agreed = 0;
        w.rays[s.tag] = r;
    }
    for (int t = 0; t < kTags; ++t)
        if (!asked[t])
            w.rays[t] = Ray{}, w.things.of[t].agreed = 0;
    w.answeredAt = a.at;
    if (a.spent)
        w.spentTill = a.at + kFanSpent, ++w.tally.spent;
    w.tally.micros += micros;
    w.tally.worstFan = std::fmax(w.tally.worstFan, micros);
}

// A ray asked for (the world less room.origin in, the world out). Too short or no number: not asked.
inline constexpr uint32_t kWorldFlags = 0xB5;  // the detail meshes; not water, bodies, characters nor triggers (ground.cpp)
inline uint32_t SoldierFlags(const Switches& s) {
    return s.soldiers >= 2 ? 0x85u : 0x95u;  // (characters too, as the knife's: knifestrike::kFlags; the bodies)
}
inline bool Ask(World& w, int tag, const float* from, const float* to, uint32_t flags = kWorldFlags) {
    if (w.asks >= ground::kFanMost || !Fine(from, 3) || !Fine(to, 3) || !(Apart(from, to) >= 0.02f) || !(Apart(from, to) <= 5.0f))
        return false;
    ground::Segment& s = w.ask[w.asks++];
    for (int i = 0; i < 3; ++i) {
        s.from[i] = from[i] + static_cast<float>(w.room.origin[i]);
        s.to[i] = to[i] + static_cast<float>(w.room.origin[i]);
    }
    s.flags = flags;
    s.tag = static_cast<uint8_t>(tag);
    return true;
}

// A ray's answer in this frame's space, only while it's fresh.
inline void KeepWay(World& w, int side, const float* palm, unsigned long long now);
inline bool CameThrough(const World& w, int side, const Ray& r, float on, const float* palm, unsigned long long now);
inline Ray Now(const World& w, int tag, unsigned long long now) {
    Ray r = w.rays[tag];
    if (!r.have || now > r.at + static_cast<unsigned long long>(kAgeMost * 1000.0f))
        return Ray{};
    for (int i = 0; i < 3; ++i)
        r.point[i] -= static_cast<float>(w.room.origin[i]), r.from[i] -= static_cast<float>(w.room.origin[i]), r.to[i] -= static_cast<float>(w.room.origin[i]);
    return r;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The floor he's on.

// The height of his floor's plane (the world less room.origin) at a place across.
inline float FeetPlane(const World& w, float x, float z) {
    const Feet& f = w.feet;
    const float dx = Within(x + static_cast<float>(w.room.origin[0]) - f.at[0], -2.5f, 2.5f), dz = Within(z + static_cast<float>(w.room.origin[2]) - f.at[2], -2.5f, 2.5f);
    return f.at[1] + f.slope[0] * dx + f.slope[1] * dz - static_cast<float>(w.room.origin[1]);
}
inline void SlopeOf(const float* normal, float* slope) {
    slope[0] = Within(-normal[0] / normal[1], -1.0f, 1.0f);
    slope[1] = Within(-normal[2] / normal[1], -1.0f, 1.0f);
}
// Whether what a ray met (the world less room.origin) is that floor.
inline bool OnFloor(const World& w, const float* point, const float* normal) {
    return w.feet.have && normal[1] > kFloorFace && std::fabs(point[1] - FeetPlane(w, point[0], point[2])) <= kFloorBand;
}

// The floor under him from its own ray, and that asked again.
inline void StepFeet(World& w, const FrameIn& in) {
    Feet& f = w.feet;
    const Ray r = Now(w, kFeet, in.now);
    const bool eye = in.haveShotEye && Fine(in.shotEye, 3);
    if (r.have && r.shot && r.normal[1] > 0.5f) {
        f.have = true, f.guessed = false;
        for (int i = 0; i < 3; ++i)
            f.at[i] = r.point[i] + static_cast<float>(w.room.origin[i]);
        SlopeOf(r.normal, f.slope);
        f.seen = in.now;
    } else if (r.have && eye && in.prone) {
        f = Feet{true, true, {in.shotEye[0], in.shotEye[1] - kProneEye, in.shotEye[2]}, {}, in.now};
    } else if ((r.have && !r.shot) || !eye || in.now > f.seen + static_cast<unsigned long long>(kFloorKept * 1000.0f)) {
        f = Feet{};
    }
    if (!eye)
        return;
    float from[3], to[3];
    for (int i = 0; i < 3; ++i)
        from[i] = to[i] = in.shotEye[i] - static_cast<float>(w.room.origin[i]);
    to[1] -= kFeetFar;
    Ask(w, kFeet, from, to);
}

// The floor under a part at (the world less room.origin; low its lowest point's height) from its own ray's newest answer: nothing known there, false.
inline bool StepUnder(World& w, int which, int tag, const float* at, float low, const FrameIn& in) {
    Floor& f = w.floors[which];
    const float y0 = static_cast<float>(w.room.origin[1]);
    const Ray r = Now(w, tag, in.now);
    const bool fresh = r.have, floor = fresh && r.shot && OnFloor(w, r.point, r.normal);
    float target = -FLT_MAX;
    if (!w.feet.have || in.now > f.seen + static_cast<unsigned long long>(2000.0f * kFloorKept))
        f = Floor{};
    if (!w.feet.have)
        return false;
    if (floor) {
        float slope[2];
        SlopeOf(r.normal, slope);
        const float share = f.have ? Within(Seconds(in.dt) / kFloorSlope, 0.0f, 1.0f) : 1.0f;
        for (int k = 0; k < 2; ++k)
            f.slope[k] += (slope[k] - f.slope[k]) * share;
        target = r.point[1] + y0 + f.slope[0] * Within(at[0] - r.point[0], -0.6f, 0.6f) + f.slope[1] * Within(at[2] - r.point[2], -0.6f, 0.6f);
        f.seen = in.now;
    } else if (fresh && !r.shot && w.feet.guessed) {
        f.slope[0] = f.slope[1] = 0.0f;
        target = w.feet.at[1];
        f.seen = in.now;
    } else if (!fresh && f.have && in.now <= f.seen + static_cast<unsigned long long>(kFloorKept * 1000.0f)) {
        target = f.y;
    }
    const bool known = target > -FLT_MAX;
    if (!f.have && !known)
        return false;
    // (New under it: up from where it is, at the floor's own pace. Gone from under it, an edge: down at that pace.)
    if (!f.have)
        f.have = true, f.y = std::fmin(target, low + y0);
    const float most = kFloorRate * Seconds(in.dt);
    f.y += known ? Within(target - f.y, -most, most) : -most;
    if (!known && f.y <= low + y0)
        f = Floor{};
    return f.have;
}
// How far that floor is over a point near it.
inline float Under(const World& w, int which, const float* at, const float* point) {
    const Floor& f = w.floors[which];
    return f.y - static_cast<float>(w.room.origin[1]) + f.slope[0] * (point[0] - at[0]) + f.slope[1] * (point[2] - at[2]) - point[1];
}
// The ray down for it: false, too high over his floor to matter. from and to: what the ray would be without it; taken further where it's needed.
inline bool FloorRay(const World& w, const float* at, float low, float* from, float* to) {
    if (!w.feet.have)
        return false;
    const float plane = FeetPlane(w, at[0], at[2]);
    if (!(low < plane + kFloorBand + kFloorNear))
        return false;
    from[1] = std::fmax(from[1], plane + kFloorBand);
    to[1] = std::fmin(to[1], plane - kFloorBand);
    return true;
}

inline void Clamped(float* v, float most) {
    const float l = Length(v);
    if (l > most)
        for (int i = 0; i < 3; ++i)
            v[i] *= most / l;
}

// gunslide.h's: the gun at what it meets, him moving or not ("solidwalk"). Moving: its two ends' speeds and the head's space -> the world as the next picture will have it. Out: how far it's
// moved. Asks: its rays.
struct Moving {
    float toWorld[12] = {}, speed[2][3] = {};  // (the hand's and the muzzle's: the world's, m/s)
    float grip[3] = {}, tip[3] = {}, forward[3] = {}, shoulder[3] = {};
    bool arm = false, floor = false, soldiers = false, tops = false, loose = false;  // (loose: gunslide.h's Bare)
    static constexpr int kPlaces = 5 * (kProbes - 1) + 1;
    float place[kPlaces][3] = {};  // the gun's own places: its undersides', its sides', its parts' ends
    int places = 0;
    bool end[kPlaces] = {};        // ... its muzzle's end: the barrel's own rays are for that
};
inline void SlideMoving(World& w, const FrameIn& in, Moving& m);
inline void SlideGun(World& w, const Switches& s, const FrameIn& in, Moving& m, Why shut, const float* pose, float* push);
inline void SlideAsks(World& w, const FrameIn& in, const Moving& m);
// gunstay.h's: how much higher the gun is for the top it's on, however deep the hand is under that; where it's drawn in the end, and its ray.
inline float StayOn(World& w, const FrameIn& in, const Moving& m, bool onFloor, const float* pose, const float* grip, const float* tip, float lift, float (*down)[3][3], float* low);
inline void TopsKnown(World& w, const Switches& s, const FrameIn& in, bool onFloor, const float* pose, const float* grip, const float* tip);
inline void StayDrawn(World& w, const FrameIn& in, const float* push, const float* pose, float lift);
inline void TopsAsks(World& w, const FrameIn& in);
// Whether a ray is the one that last met a face the gun is held by, or was this last tenth of a second: with too little time for all, never the one left out.
inline bool HoldsIt(const World& w, int tag) {
    for (const Patch& p : w.slide.patch)
        if (p.have && p.tag == tag && p.used && p.used + 100 >= w.nowWas)
            return true;
    return false;
}

inline constexpr unsigned long long kMapWaits = 200;  // milliseconds: the room's way into the world not known for so long, all stays as it was

// The frame's start and the gun: how far the drawn gun is moved from where the hands hold it (move, the head's space; false: not at all), and the gun's rays
// asked. s.gun off (or only solidlog): everything's worked out and asked, nothing moved.
inline bool StepGun(World& w, const Switches& s, const FrameIn& in, const ground::FanAnswer* answer, float* move) {
    move[0] = move[1] = move[2] = 0.0f;
    ++w.tally.frames;
    if (in.gap)
        Reset(w);
    const float pushWas[3] = {w.push[0], w.push[1], w.push[2]}, carriedWas[3] = {w.carried[0], w.carried[1], w.carried[2]};
    w.push[0] = w.push[1] = w.push[2] = 0.0f;
    w.carried[0] = w.carried[1] = w.carried[2] = 0.0f;
    StepRoom(w.room, in.seenFrom, in.seenOrigin, in.fromHead, in.headPose, in.dt);
    w.self = in.self;
    Stalled(w, in.now);
    if (answer && !in.gap)  // (one asked from before a gap: from somewhere else, maybe)
        Answered(w, *answer);
    if (w.room.jumped) {  // (the floor of the place he was at)
        w.feet = Feet{};
        for (Floor& f : w.floors)
            f = Floor{};
    }
    const int asksWas = w.asks;
    w.asks = 0;
    w.shotHave = false;
    w.gunDepth = 0.0f;
    if (w.room.have) {
        w.tally.tilt = std::fmax(w.tally.tilt, w.room.tilt);
        w.tally.whichOther += w.room.which != 1;
        if (w.room.moving)
            ++w.tally.moving;
        else
            w.tally.movedStill = std::fmax(w.tally.movedStill, w.room.moved), w.tally.turnedStill = std::fmax(w.tally.turnedStill, w.room.turned);
        Then(w.room.toWorld, in.headPose, w.toWorld);
    }
    Why shut = in.shut != Why::kHolds ? in.shut : !w.room.have || !Fine(w.toWorld, 12) ? Why::kNoMap : Why::kHolds;
    // (The way into the world not known for a moment, a wrong pair of a picture and a head: what lies on the floor stays as far up as it is.)
    if (shut == Why::kHolds)
        w.mapAt = in.now;
    w.waits = s.floor && in.shut == Why::kHolds && shut == Why::kNoMap && w.mapAt && in.now - w.mapAt <= kMapWaits;
    if (w.waits) {
    } else if (shut != Why::kHolds || !s.floor || !(s.gun || s.hands || s.log)) {
        w.feet = Feet{};
        for (Floor& f : w.floors)
            f = Floor{};
        w.gunNeed = w.held = 0.0f;
    } else {
        StepFeet(w, in);
    }
    const bool numbers = Fine(in.gunPose, 12) && Fine(in.tip, 3) && Fine(in.grip, 3) && in.tip[2] > in.grip[2] + 0.02f && in.dt >= 0.0f && in.dt <= FLT_MAX;
    // (The same picture or two, the gun on a top, or held out of a wall: it stays drawn as it was, and what's known of them with it. Let go of, it was under the desk, and stayed there.)
    if (shut == Why::kNoMap && in.shut == Why::kHolds && s.walk && s.gunHeld > s.gunMost && in.gun && numbers && in.gunId == w.gunId && !w.room.jumped && w.mapAt && in.now - w.mapAt <= kMapWaits &&
        Fine(w.toWorld, 12) && Fine(in.fromHead, 12) && Fine(in.headPose, 12) && (!in.seenFrom || !in.seenOrigin || (Fine(in.seenFrom, 12) && Fine(in.seenOrigin, 3)))) {
        std::memcpy(w.push, pushWas, sizeof(w.push)), std::memcpy(w.carried, carriedWas, sizeof(w.carried));
        TurnBack(w.toWorld, w.push, move);
        for (int i = 0; i < asksWas; ++i)  // (the last picture's rays once more, they're the world's own: none of them too old when it's known again. Not those that others sent with them.)
            if (w.ask[i].tag < kTags)
                w.ask[w.asks++] = w.ask[i];
        return (move[0] != 0.0f || move[1] != 0.0f || move[2] != 0.0f) && Fine(move, 3);
    }
    if (shut != Why::kHolds || !in.gun || !numbers) {
        LetGo(w.gun, shut != Why::kHolds ? shut : Why::kNoGun);
        LetGo(w.rest, w.gun.why);
        w.gun.latched = w.rest.latched = false;
        w.slide = Slide{};
        w.haveTip = false;
        w.blockedAt = 0;
        w.outLeft = 0.0f;
        w.gunId = 0;
        w.gripIn = false;
        w.came[2] = World::Came{};
        return false;  // (what's known of the floor under its parts: kept a moment, it may be back in the hand)
    }
    if (in.gunId != w.gunId) {  // (another gun: nothing of the last one's)
        w.gun = Contact{};
        w.rest = Contact{};
        w.gun.ease = w.rest.ease = 0.0f;
        w.gunId = in.gunId;
        w.slide = Slide{};
        w.haveTip = false;
        w.blockedAt = 0;
        w.outLeft = 0.0f;
    }
    // The gun in the world, as the hands hold it.
    float pose[12], tip[3], grip[3], shotAt[3], forward[3] = {};
    const bool slides = s.walk && s.gunHeld > s.gunMost, tops = slides && s.restMost > 0.0f && !(in.aligned > 0.5f);
    Moving m;
    if (slides)
        SlideMoving(w, in, m);
    const float* const toWorld = slides ? m.toWorld : w.toWorld;
    Then(toWorld, in.gunPose, pose);
    Place(pose, in.tip, tip);
    Place(pose, in.grip, grip);
    Place(pose, Fine(in.shotAt, 3) ? in.shotAt : in.tip, shotAt);
    const float ahead[3] = {0.0f, 0.0f, 1.0f};
    Turn(pose, ahead, forward);
    const float unit = Length(forward);
    if (!(unit > 0.5f && unit < 2.0f)) {
        LetGo(w.gun, Why::kNoGun);
        LetGo(w.rest, Why::kNoGun);
        return false;
    }
    for (float& f : forward)
        f /= unit;
    // How far ahead the rays look: as far as the muzzle goes in kLeadFrames.
    float lead[3] = {};
    if (w.haveTip && in.dt > 1e-4f) {
        for (int i = 0; i < 3; ++i)
            lead[i] = ((tip[i] - w.tipWas[i]) + static_cast<float>(w.room.origin[i] - w.tipOrigin[i])) * kLeadFrames;
        Clamped(lead, kLeadMost);
    }
    std::memcpy(w.tipWas, tip, sizeof(tip));
    std::memcpy(w.tipOrigin, w.room.origin, sizeof(w.tipOrigin));
    w.haveTip = true;

    // ---- Onto the floor he's on, straight up by as much as its deepest part is under it: all the rest goes by the gun as that has it ----
    const bool parts = in.probes > 0 && in.probes <= kProbes, onFloor = s.floor && parts && (s.gun || s.log);
    float down[kProbes][3][3];              // each part's place, and its ray down: from, to
    float low[kProbes];                     // ... its lowest point's height
    w.gunNeed = 0.0f;
    for (int k = 0; parts && k < in.probes; ++k) {
        const Probe& p = in.probe[k];
        const int n = p.n < 0 ? 0 : p.n > Probe::kMost ? Probe::kMost : p.n;
        float points[Probe::kMost][3];
        Place(pose, p.at, down[k][0]);
        down[k][2][1] = FLT_MAX;  // (gunstay.h's: its ray at least as far down as this)
        low[k] = down[k][0][1];
        for (int i = 0; i < n; ++i)
            Place(pose, p.points[i], points[i]), low[k] = std::fmin(low[k], points[i][1]);
        if (onFloor && StepUnder(w, k, kUnder + k, down[k][0], low[k], in))
            for (int i = 0; i < n; ++i)
                w.gunNeed = std::fmax(w.gunNeed, Under(w, k, down[k][0], points[i]) + kFloorSkin);
    }
    if (slides && parts && s.restMost > 0.0f)
        TopsKnown(w, s, in, onFloor, pose, grip, tip);
    w.gunNeed = StillUp(in, std::fmin(w.gunNeed, kFloorMost));
    const float lift = w.gunNeed;
    tip[1] += lift, grip[1] += lift, shotAt[1] += s.gun ? lift : 0.0f;
    // (On a top, a desk's: that much higher too, all of it, whatever the hand's depth under it.)
    const bool stays = slides && parts && s.restMost > 0.0f;
    if (!stays && w.slide.stay.was)
        w.slide.stay = Stay{};
    const float stay = stays ? StayOn(w, in, m, onFloor, pose, grip, tip, lift, down, low) : 0.0f;
    tip[1] += stay, grip[1] += stay;

    // ---- The push: from where the gun really is and the newest answer ----
    // (As it lies on something already: that thing's own front is under the barrel then, a wall past it before the barrel still.)
    const float rests = w.rest.pushed;
    tip[1] += rests, grip[1] += rests;
    float push[3] = {};
    Ray barrel = Now(w, kBarrel, in.now);
    if (w.rays[kBarrel].have && !barrel.have)
        ++w.tally.stale;
    if (onFloor && barrel.hit && OnFloor(w, barrel.point, barrel.normal))
        barrel.hit = false;  // (his floor: the lift's)
    Across at;
    // Out of what a ray met: it clear, or its face ahead of the muzzle. (A face the muzzle is past, but met where the barrel no longer goes, says nothing
    // either way: not held, nor taken for free. The next answer will.)
    const auto outOf = [&](const Ray& r) {
        const float toFace[3] = {tip[0] - r.point[0], tip[1] - r.point[1], tip[2] - r.point[2]};
        return !r.hit || -Dot(toFace, r.normal) < kClear;
    };
    // (A line a gap past the muzzle: the gap is kept before the face too.)
    bool into = barrel.have && barrel.hit && Crosses(barrel.point, barrel.normal, grip, tip, kPatchGun, kSkin, at);
    bool clear = barrel.have && outOf(barrel);
    w.gunBy = kBarrel;
    if (const Ray soldier = s.soldiers ? Now(w, kBarrelBody, in.now) : Ray{}; barrel.have && soldier.have) {
        Across his;
        clear = clear && outOf(soldier);
        if (soldier.hit && Crosses(soldier.point, soldier.normal, grip, tip, kPatchGun, kSkin, his) && (!into || his.depth > at.depth))
            into = true, at = his, barrel = soldier, w.gunBy = kBarrelBody;
    }
    w.gunDepth = into ? std::fmax(at.depth, 0.0f) : 0.0f;
    w.tally.deepest = std::fmax(w.tally.deepest, w.gunDepth);
    // Deeper than the gun's own limit a wall still has it: he pushes it in, or walked up to the wall with the gun out. A wall is whatever goes on all round where the
    // barrel meets it. An edge the barrel only crosses, a cover's, a post's, lets it go: back out of that would be half a metre for a finger's breadth.
    if (w.room.moving)
        w.walkedAt = in.now;
    for (int k = 0; k < 4; ++k)
        if (const Ray r = Now(w, kRound0 + k, in.now); r.have)
            w.roundAt[k] = r.shot ? in.now : 0;
    bool wall = into && w.gunBy == kBarrel;
    for (int k = 0; k < 4; ++k)
        wall = wall && w.roundAt[k] && in.now - w.roundAt[k] <= kRoundFor;
    // ... and the one the trigger hand itself is in, its arm stretched out at it or walked up to: the barrel's own ray begins past that. (Not a hand that reached round
    // a corner: it never went in through that face; nor one put down through a desk's top.)
    const auto farOf = [&](const Ray& r) { return Dot(r.normal, r.point) + r.normal[0] * w.room.origin[0] + r.normal[1] * w.room.origin[1] + r.normal[2] * w.room.origin[2]; };
    const auto sameWall = [&](const Ray& r) { return Dot(r.normal, w.gunWall) > 0.94f && std::fabs(farOf(r) - w.gunWall[3]) < 0.06f; };
    float shoulder[3] = {};
    const bool arms = in.haveShoulder && Fine(in.shoulder, 3) && s.gunHeld > s.gunMost;
    KeepWay(w, 2, grip, in.now);
    if (arms)
        Place(toWorld, in.shoulder, shoulder);
    if (arms && !slides) {
        const Ray arm = Now(w, kArmIn, in.now);
        if (Across a; arm.have && arm.hit && !(arm.normal[1] > kFaceUp) && !(onFloor && OnFloor(w, arm.point, arm.normal)) &&
                      Crosses(arm.point, arm.normal, shoulder, grip, kPatchGun, 0.0f, a)) {
            w.gripIn = ((w.gripIn || w.gun.pushed > 0.0f) && sameWall(arm)) || CameThrough(w, 2, arm, 0.0f, grip, in.now);
            if (w.gripIn) {
                const float past[3] = {tip[0] - arm.point[0], tip[1] - arm.point[1], tip[2] - arm.point[2]};
                into = wall = true, clear = false, barrel = arm, w.gunBy = kArmIn;
                at.depth = std::fmax(-Dot(past, arm.normal), a.depth);
                at.against = Within(-Dot(forward, arm.normal), 0.0f, 1.0f);
                w.gunDepth = at.depth;
                w.tally.deepest = std::fmax(w.tally.deepest, w.gunDepth);
            }
        } else if (arm.have) {
            w.gripIn = false;
        }
    }
    const bool deep = slides || (wall && s.gunHeld > s.gunMost);
    const float limit = deep ? s.gunHeld : s.gunMost, aside = deep ? limit : std::fmin(kGunSide, s.gunMost);
    if (w.gun.latched && (clear || (deep && at.depth < limit - kGunHeldAgain)))
        w.gun.latched = false;
    // (A hand beside it would go further than a hand may: the gun is where the hands hold it, till it's that much less or the hand's away. Not from a wall that has it deep.)
    const auto tooFar = [&](const float* by, bool& off) { return off = Length(by) * in.beside > (deep ? s.gunHeld + kGunDrop : s.handMost) - (off ? kBesideBack : 0.0f); };
    // (A hand at work on it: what judges the reload goes by where the hands hold it, so it isn't moved for them; what's drawn is, all of it: CarriedBy.)
    const bool carries = slides && in.gunShut == Why::kReload;
    shut = in.gunShut != Why::kHolds && !carries ? in.gunShut : w.room.moving && !slides ? Why::kMoving : !barrel.have ? Why::kNoAnswer : Why::kHolds;
    if (slides) {
        for (int i = 0; i < 3; ++i)
            m.grip[i] = grip[i], m.tip[i] = tip[i], m.forward[i] = forward[i], m.shoulder[i] = shoulder[i];
        m.arm = arms, m.floor = onFloor, m.soldiers = s.soldiers != 0, m.tops = tops;
        SlideGun(w, s, in, m, shut, pose, push);
    } else if (shut != Why::kHolds) {
        LetGo(w.gun, shut);
    } else if (!into && !clear) {
        LetGo(w.gun, Why::kNoAnswer);
    } else if (!into) {
        w.gun.ease = 1.0f;  // (free: a wall come to from here stops it at once)
        w.gun.pushed = 0.0f;
        w.gun.why = Why::kHolds;
    } else if (w.gun.latched) {
        LetGo(w.gun, Why::kTooDeep);
    } else {
        float out[3];
        WayOut(forward, barrel.normal, at.depth + kSkin, at.against, out);
        float back = -Dot(out, forward);
        const float side[3] = {out[0] + forward[0] * back, out[1] + forward[1] * back, out[2] + forward[2] * back};
        if (!Fine(out, 3) || Length(out) > limit || Length(side) > aside) {
            LetGo(w.gun, Why::kTooDeep);
            w.gun.latched = true;
        } else if (tooFar(out, w.besideOff[0])) {
            LetGo(w.gun, Why::kBeside);
        } else {
            // (Never the sights into the eye: only as far back as there's room.)
            const float room = in.roomToEyes >= 0.0f ? in.roomToEyes : 0.0f;
            const bool held = back > room;
            if (const float under[3] = {0.0f, -1.0f, 0.0f}; held && deep) {
                // (Down past the eye with as little of it as gets there, before a wall with nothing else to aim at.)
                float low_[3];
                Turn(pose, under, low_);
                const float by = std::fmin((back - room) * 2.0f, kGunDrop) / std::fmax(Length(low_), 0.5f);
                for (int i = 0; i < 3; ++i)
                    out[i] += low_[i] * by;
            } else if (held) {
                for (int i = 0; i < 3; ++i)
                    out[i] += forward[i] * (back - room);
            }
            const float share = EaseIn(w.gun, in.dt);
            for (int i = 0; i < 3; ++i)
                push[i] = out[i] * share;
            w.gun.pushed = Length(push);
            w.gun.why = held && room <= 0.0f && !deep ? Why::kEyeNear : Why::kHolds;
            std::memcpy(w.gunWall, barrel.normal, sizeof(barrel.normal)), w.gunWall[3] = farOf(barrel);
        }
    }
    if (w.gun.pushed > 0.0f) {
        w.outLeft = w.gun.pushed > s.gunMost ? 1.0f : 0.0f;
        std::memcpy(w.outFrom, push, sizeof(push));
    } else if (w.outLeft > 0.0f) {  // (nothing's held any more: what's left of it runs out)
        w.outLeft = std::fmax(w.outLeft - Seconds(in.dt) / kGunOut, 0.0f);
        const float k = Smooth(0.0f, 1.0f, w.outLeft);
        for (int i = 0; i < 3; ++i)
            push[i] = w.outFrom[i] * k;
    }
    // ---- Resting on what's under it, a floor, a desk, a sill: lifted straight up till no part of it is in (after the push from the wall) ----
    // (What slides has its parts' places out of a top itself, whatever the depth; but with an eye at its sights, which stay with the eye.)
    const bool mayRest = parts && s.restMost > 0.0f && !tops;
    float raw = -FLT_MAX, over = -FLT_MAX;  // how deep its deepest part is: as the hands hold it, and as the push leaves it
    int answered = 0;
    bool nearFloor[kProbes] = {};
    for (int k = 0; parts && k < in.probes; ++k) {
        const Probe& p = in.probe[k];
        float (&d)[3][3] = down[k];
        const int n = p.n < 0 ? 0 : p.n > Probe::kMost ? Probe::kMost : p.n;
        const Ray top = Now(w, kUnder + k, in.now);
        answered += top.have && mayRest;
        const bool level = mayRest && top.have && top.hit && top.normal[1] > kFaceUp && std::hypot(top.point[0] - d[0][0], top.point[2] - d[0][2]) <= kPatchTop &&
                           !(onFloor && OnFloor(w, top.point, top.normal));
        for (int i = 0; i < n; ++i) {
            float at_[3];
            Place(pose, p.points[i], at_);
            at_[1] += lift + stay;
            // (The top's height right under it, its slope carried over the few centimetres.)
            const float dx = at_[0] - top.point[0], dz = at_[2] - top.point[2];
            if (!level || !(std::hypot(dx, dz) <= kPatchTop))
                continue;
            const float in_ = top.point[1] - (top.normal[0] * dx + top.normal[2] * dz) / top.normal[1] - at_[1];
            if (in_ > raw)
                raw = in_, w.restBy = kUnder + k;
            over = std::fmax(over, in_ - push[1] - (top.normal[0] * push[0] + top.normal[2] * push[2]) / top.normal[1]);
        }
        const float atLeast = d[2][1];
        std::memcpy(d[1], d[0], sizeof(d[1]));
        std::memcpy(d[2], d[0], sizeof(d[2]));
        d[1][1] = std::fmax(d[0][1], low[k]) + lift + kUnderUp;
        d[2][1] = low[k] + lift - kUnderDown + std::fmin(lead[1], 0.0f);
        d[2][1] = std::fmin(d[2][1], atLeast);
        nearFloor[k] = onFloor && FloorRay(w, d[0], low[k], d[1], d[2]);
    }
    const bool allBack = mayRest && answered == in.probes;
    if (w.rest.latched && allBack && !(raw >= kClear))
        w.rest.latched = false;
    if (shut != Why::kHolds || !answered) {
        LetGo(w.rest, shut != Why::kHolds ? shut : Why::kNoAnswer);
    } else if (!(raw > 0.0f)) {
        w.rest.ease = 1.0f;
        w.rest.pushed = 0.0f;
        w.rest.why = Why::kHolds;
    } else {
        over = std::fmax(over, 0.0f);
        const float lifted[3] = {push[0], push[1] + over, push[2]};
        const float most = in.roomToEyes < s.gunMost ? std::fmin(s.restMost, kRestEye) : s.restMost * (w.rest.pushed > 0.0f ? kDeeper : 1.0f);
        if (w.rest.latched || over > most || raw > kUnderUp - 0.05f || Length(lifted) > (deep ? limit + kGunDrop + most : s.gunMost)) {
            LetGo(w.rest, Why::kTooDeep);
            w.rest.latched = true;
        } else if (tooFar(lifted, w.besideOff[1])) {
            LetGo(w.rest, Why::kBeside);
        } else {
            w.rest.pushed = over * EaseIn(w.rest, in.dt);
            push[1] += w.rest.pushed;
            w.rest.why = Why::kHolds;
        }
    }
    push[1] += stay;
    if (stays)
        StayDrawn(w, in, push, pose, lift);
    const bool moves = s.gun && Fine(push, 3) && (push[0] != 0.0f || push[1] != 0.0f || push[2] != 0.0f);
    if (!moves)
        push[0] = push[1] = push[2] = 0.0f;
    std::memcpy(w.push, push, sizeof(w.push));

    // ---- The rays for the next answers, from where the gun really is ----
    if (!s.gun && !s.corners && !s.log)
        return false;  // (the hands alone)
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = tip[i] + forward[i] * kReachPast + lead[i];
    if (slides)
        SlideAsks(w, in, m);
    else
        Ask(w, kBarrel, grip, to);
    if (float way[3] = {grip[0] - shoulder[0], grip[1] - shoulder[1], grip[2] - shoulder[2]};
        arms && !slides && (w.gripIn || (barrel.have && barrel.hit) || (w.walkedAt && in.now - w.walkedAt <= kCameFor)) && Length(way) > 0.05f) {
        const float length = Length(way);
        float past[3];  // (its own end: the ray at soldiers below goes to the barrel's)
        for (int i = 0; i < 3; ++i)
            past[i] = grip[i] + way[i] / length * kReachPast + lead[i];
        Ask(w, kArmIn, shoulder, past);
    }
    if (!slides && s.gunHeld > s.gunMost && barrel.have && barrel.hit && w.gunBy == kBarrel && !w.room.moving) {
        // (From the first of it before the muzzle: a wall is known as one before the gun is in it, a punch at it too.)
        const float* const n = barrel.normal;
        float across[3] = {n[2], 0.0f, -n[0]};  // (level along the face; under a floor's or a ceiling's any)
        if (float size = std::sqrt(across[0] * across[0] + across[2] * across[2]); size > 0.2f)
            across[0] /= size, across[2] /= size;
        else
            across[0] = 1.0f, across[2] = 0.0f;
        const float up[3] = {n[1] * across[2], n[2] * across[0] - n[0] * across[2], -n[1] * across[0]};
        const float* const along = w.roundNext == 0 ? across : up;
        const float aside_ = kRound * (w.gun.pushed > s.gunMost ? kRoundHeld : 1.0f);
        for (int k = 0; k < 2; ++k) {
            float before[3], past[3];
            for (int i = 0; i < 3; ++i)
                before[i] = barrel.point[i] + n[i] * kRoundFrom, past[i] = barrel.point[i] - n[i] * kRoundPast + along[i] * (k == 0 ? aside_ : -aside_);
            Ask(w, kRound0 + w.roundNext * 2 + k, before, past);
        }
        w.roundNext = 1 - w.roundNext;
    }
    if (s.gun || s.log) {
        const bool idle = slides && w.slide.idle;
        if (s.soldiers && (!w.room.moving || slides)) {
            // (Walked right up to him the hand's in him for a picture, and from in there nothing's met: from a little before it. No further: his own body is behind it.)
            float from[3];
            for (int i = 0; i < 3; ++i)
                from[i] = grip[i] - (slides && w.room.moving ? forward[i] * kBodyBefore : 0.0f);
            Ask(w, kBarrelBody, from, to, SoldierFlags(s));
        }
        // (On his way with no top under any of it: half of them a picture; nothing near at all: one.)
        bool top = !w.room.moving || mayRest;
        for (int k = 0; k < in.probes && !top; ++k)
            top = w.rays[kUnder + k].have && w.rays[kUnder + k].hit && w.rays[kUnder + k].normal[1] > kFaceUp && !(onFloor && OnFloor(w, Now(w, kUnder + k, in.now).point, w.rays[kUnder + k].normal));
        const unsigned every = w.slide.stay.tops.on && in.low ? static_cast<unsigned>(in.probes) : w.slide.stay.near_ ? 1u : idle && !mayRest ? static_cast<unsigned>(in.probes) : top ? 1u : 2u;
        for (int k = 0; parts && k < in.probes; ++k)
            if (nearFloor[k] || ((mayRest || tops) && (!w.room.moving || (slides && (in.now >= w.spentTill || w.slide.stay.have || HoldsIt(w, kUnder + k)))) && (w.slide.pictures + static_cast<unsigned>(k)) % every == 0))
                Ask(w, kUnder + k, down[k][1], down[k][2]);
    }
    // The shot's: from where the gun is drawn. What's asked round it only while something was between the game's eye and the muzzle half a second ago.
    if (in.haveShotEye && Fine(in.shotEye, 3)) {
        ShotIn& q = w.shot;
        for (int i = 0; i < 3; ++i) {
            q.eye[i] = in.shotEye[i] - static_cast<float>(w.room.origin[i]);
            q.grip[i] = grip[i] + push[i] - (i == 1 ? stay + (s.gun ? 0.0f : lift) : 0.0f);
            q.muzzle[i] = shotAt[i] + push[i];
            q.forward[i] = forward[i];
            q.head[i] = toWorld[i * 4 + 3];
            q.shoulder[i] = NAN;
        }
        if (in.haveShoulder && s.corners && Fine(in.shoulder, 3))
            Place(toWorld, in.shoulder, q.shoulder);
        for (int t = 0; t < kTags; ++t)
            q.rays[t] = Now(w, t, in.now);
        w.shotHave = true;
        float way[3] = {q.muzzle[0] - q.eye[0], q.muzzle[1] - q.eye[1], q.muzzle[2] - q.eye[2]};
        const float length = Length(way);
        if (length > 0.05f && length < 3.0f) {
            for (int i = 0; i < 3; ++i)
                to[i] = q.muzzle[i] + way[i] / length * kReachPast + lead[i];
            Ask(w, kEye, q.eye, to);
            if (Across a; Between(q.rays[kEye], q.eye, q.muzzle, a) == 1)
                w.blockedAt = in.now;
            if (w.blockedAt && in.now - w.blockedAt <= 500) {
                Ask(w, kEyeGrip, q.eye, q.grip);
                Ask(w, kEyeHead, q.eye, q.head);
                Ask(w, kHeadMuzzle, q.head, q.muzzle);
                if (s.corners)
                    Ask(w, kShoulderGrip, q.shoulder, q.grip);
            }
        }
    }
    if (stays)
        TopsAsks(w, in);
    if (stay > 0.005f)  // (less is a hair's breadth on it: nothing held, nothing to be heard)
        w.gun.pushed = Length(push), w.gunBy = kUnder + w.slide.stay.by, w.slide.held = -1;
    if (!moves)
        return false;
    if (carries) {
        float own[3];
        TurnBack(toWorld, push, own);
        Turn(w.toWorld, own, w.carried);
        w.push[0] = w.push[1] = w.push[2] = 0.0f;
        return false;
    }
    TurnBack(toWorld, push, move);
    if (slides)
        Turn(w.toWorld, move, w.push);  // (the hands' share of it is turned back by the last picture's way: the same to the bit)
    return Fine(move, 3);
}

// After StepGun, the same frame, for both hands at once: how far straight up the gun and each hand go onto the floor he's on (w.lift, metres; the drawn gun's
// own push from a wall comes to it). A hand at the gun goes up exactly as the gun does, and the gun as far as that hand needs: what they do to each other
// stays as the real hands have it. Its rays asked.
inline void StepFloor(World& w, const Switches& s, const FrameIn& in, const HandIn hands[2]) {
    if (w.waits)
        return;
    w.lift[0] = w.lift[1] = w.lift[2] = 0.0f;
    if (!s.floor || in.shut != Why::kHolds || !w.room.have || !Fine(w.toWorld, 12)) {
        for (int side = 0; side < 2; ++side)
            w.floors[kProbes + side] = Floor{}, w.with[side] = w.joins[side] = 0.0f;
        w.held = 0.0f;
        return;
    }
    const float step = Seconds(in.dt) / kWithEase;
    const auto to = [&](float& v, float target) { v += Within(target - v, -step, step); };
    float need[2] = {};
    for (int side = 0; side < 2; ++side) {
        const HandIn& h = hands[side];
        const int which = kProbes + side;
        if ((s.hands || s.log) && h.drawn && Fine(h.palm, 3) && h.spheres > 0 && h.spheres <= kSpheresMost && Fine(&h.centre[0][0], h.spheres * 3) && Fine(h.radius, h.spheres)) {
            float palm[3], at[kSpheresMost][3], low = FLT_MAX;
            Place(w.toWorld, h.palm, palm);
            for (int i = 0; i < h.spheres; ++i)
                Place(w.toWorld, h.centre[i], at[i]), low = std::fmin(low, at[i][1] - h.radius[i]);
            if (StepUnder(w, which, kFloor0 + side, palm, low, in))
                for (int i = 0; i < h.spheres; ++i)
                    need[side] = std::fmax(need[side], Under(w, which, palm, at[i]) + h.radius[i] + kHandSkin);
            need[side] = std::fmin(need[side], kFloorMost);
            float from[3] = {palm[0], std::fmax(palm[1], low), palm[2]}, down[3] = {palm[0], low, palm[2]};
            if (FloorRay(w, palm, low, from, down))
                Ask(w, kFloor0 + side, from, down);
        } else {
            w.floors[which] = Floor{};
        }
        const float free = h.on ? 1.0f : 1.0f - Within(in.propped, 0.0f, 1.0f);  // (turned at the eye, the gun goes nowhere with a hand that isn't on it)
        to(w.with[side], !in.gun ? 0.0f : h.on ? 1.0f : (1.0f - Smooth(kWithGun, kUpGun, h.away)) * free);
        const float joins = !in.gun ? 0.0f : h.on ? 1.0f : (1.0f - Smooth(kUpGun, kByGun, h.away)) * free;
        if (joins > w.joins[side])
            w.joins[side] = joins;
        else
            to(w.joins[side], joins);
        if (!s.hands)
            need[side] = 0.0f;
    }
    if (in.together)
        need[0] = need[1] = std::fmax(need[0], need[1]);
    to(w.held, in.gun ? 1.0f : 0.0f);  // (let go of, or caught: from the hand's own over to the gun's and back, never in one jump)
    const float common = !s.gun ? 0.0f : std::fmax(0.0f, std::fmax(in.gun || w.held > 0.0f ? w.gunNeed : 0.0f, StillUp(in, std::fmax(w.joins[0] * need[0], w.joins[1] * need[1]))));
    for (int side = 0; side < 2; ++side)
        w.lift[1 + side] = need[side] + (common - need[side]) * w.with[side];
    const int by = in.gun ? (hands[1].on ? 1 : hands[0].on ? 0 : -1) : in.flyingTo;
    w.lift[0] = !s.gun ? 0.0f : by != 0 && by != 1 ? common : in.gun ? need[by] + (common - need[by]) * w.held : w.lift[1 + by];
    for (int k = 0; k < 3; ++k)
        w.tally.lifted[k] = std::fmax(w.tally.lifted[k], w.lift[k]);
}

// The hand's way kept (palm: the world less room.origin). A leap (another place, a load) begins it anew.
inline void KeepWay(World& w, int side, const float* palm, unsigned long long now) {
    World::Came& c = w.came[side];
    if (c.newest >= 0) {
        float d[3];
        for (int i = 0; i < 3; ++i)
            d[i] = palm[i] - (c.at[c.newest][i] + static_cast<float>(c.origin[c.newest][i] - w.room.origin[i]));
        const float far_ = Length(d);
        if (!(far_ < kCameLeap))
            c = World::Came{};
        else if (far_ < kCameStep)
            return;
    }
    c.newest = (c.newest + 1) % World::Came::kMost;
    c.count = c.count < World::Came::kMost ? c.count + 1 : c.count;
    for (int i = 0; i < 3; ++i)
        c.at[c.newest][i] = palm[i], c.origin[c.newest][i] = w.room.origin[i];
    c.when[c.newest] = now;
}
// Whether the hand went in through this face near where the ray met it (on: how far the glove goes on from the palm toward it), by the newest time it crossed
// it: a push, a punch faster than the rays' answers, a wall walked up to. Not one put under a desk's top or round a pillar: its way never crossed that face there.
inline bool CameThrough(const World& w, int side, const Ray& r, float on, const float* palm, unsigned long long now) {
    const World::Came& c = w.came[side];
    const float face[3] = {r.point[0] + r.normal[0] * on, r.point[1] + r.normal[1] * on, r.point[2] + r.normal[2] * on};
    float later[3] = {palm[0], palm[1], palm[2]};
    for (int n = 0, k = c.newest; n < c.count; ++n, k = (k + World::Came::kMost - 1) % World::Came::kMost) {
        if (now - c.when[k] > kCameFor)
            return false;
        float at[3], a[3], b[3];
        for (int i = 0; i < 3; ++i)
            at[i] = c.at[k][i] + static_cast<float>(c.origin[k][i] - w.room.origin[i]), a[i] = at[i] - face[i], b[i] = later[i] - face[i];
        const float before = Dot(a, r.normal), after = Dot(b, r.normal);
        if (before > 0.0f && after <= 0.0f) {
            const float share = before / (before - after);
            float off[3];
            for (int i = 0; i < 3; ++i)
                off[i] = a[i] + (b[i] - a[i]) * share;
            return Length(off) <= kPatchHand;
        }
        if (before <= 0.0f && after > 0.0f)
            return false;  // (out of it, that way or another, and not in since)
        for (int i = 0; i < 3; ++i)
            later[i] = at[i];
    }
    return false;
}

// ... and never nearer its shoulder than kHandRoom, going back past it.
inline void HandRoom(const World& w, const HandIn& h, float* with) {
    const float level = std::sqrt(with[0] * with[0] + with[2] * with[2]);
    if (!(level > 0.0f) || !h.haveShoulder || !Fine(h.shoulder, 3) || !Fine(h.palm, 3))
        return;
    const float own[3] = {h.shoulder[0] - h.palm[0], h.shoulder[1] - h.palm[1], h.shoulder[2] - h.palm[2]};
    float back[3];
    Turn(w.toWorld, own, back);
    const float room = std::fmax((back[0] * with[0] + back[2] * with[2]) / level - kHandRoom, 0.0f), part = std::fmin(room / level, 1.0f);
    with[0] *= part, with[2] *= part;
}
// As much of the gun's own push from a wall as this hand goes with (the world's axes): on it all of it; beside it HandIn::goes, of a long push only so far.
inline void GoesBy(const World& w, const HandIn& h, float* with) {
    const float goes = Within(h.goes, 0.0f, 1.0f), length = Length(w.push);
    const float all = std::fmin(length, kGunMost) + (1.0f - Smooth(kByHand, kByHandOff, h.away)) * std::fmax(length - kGunMost, 0.0f);
    const float share = h.on || !(length > 0.0f) ? goes : goes * std::fmin(all / length, 1.0f);
    for (int i = 0; i < 3; ++i)
        with[i] = share * w.push[i];
    if (!h.on)
        HandRoom(w, h, with);
}

// A free hand: how far its drawn glove is moved from where the hand is (move, the head's space; false: not at all), its rays asked. After StepGun, the same
// frame. The deepest of its glove's spheres out along the face's normal, so it slides along the wall, the desk or the floor with the hand.
inline bool StepHand(World& w, const Switches& s, const FrameIn& in, int side, const HandIn& h, float* move) {
    move[0] = move[1] = move[2] = 0.0f;
    Contact& c = w.hands[side];
    const bool numbers = h.free && h.haveShoulder && Fine(h.shoulder, 3) && Fine(h.palm, 3) && Fine(h.wrist, 3) && h.spheres > 0 && h.spheres <= kSpheresMost &&
                         Fine(&h.centre[0][0], h.spheres * 3) && Fine(h.radius, h.spheres);
    const Why shut = in.shut != Why::kHolds ? in.shut : !w.room.have || !Fine(w.toWorld, 12) ? Why::kNoMap : !numbers ? Why::kHandBusy : Why::kHolds;
    if (shut != Why::kHolds) {
        LetGo(c, shut);
        c.latched = false;
        w.came[side] = World::Came{};
        w.handIn[side] = false;
        return false;
    }
    float shoulder[3], palm[3], wrist[3];
    Place(w.toWorld, h.shoulder, shoulder);
    Place(w.toWorld, h.palm, palm);
    KeepWay(w, side, palm, in.now);
    const float real[3] = {palm[0], palm[1], palm[2]};
    Place(w.toWorld, h.wrist, wrist);
    const float lift = w.lift[1 + side];  // (as the floor has it already; a shoulder no lower than that floor: the rays begin over it)
    float with[3];  // (... and as it goes with the gun it's beside)
    GoesBy(w, h, with);
    for (int i = 0; i < 3; ++i)
        with[i] += w.carriedHand[side][i];
    const float base[3] = {with[0], with[1] + lift, with[2]};
    for (int i = 0; i < 3; ++i)
        palm[i] += base[i], wrist[i] += base[i];
    if (lift > 0.0f && w.feet.have)
        shoulder[1] = std::fmax(shoulder[1], FeetPlane(w, palm[0], palm[2]) + 0.10f);
    const int tags[4] = {side == 0 ? kPalm0 : kPalm1, side == 0 ? kAhead0 : kAhead1, side == 0 ? kBody0 : kBody1, side == 0 ? kKeep0 : kKeep1};
    float push[3] = {}, deepest = 0.0f;
    bool top = false;                 // what it's deepest in is a floor, a table, a bonnet
    bool have = false, past = false;  // (past: a sphere past a face met where the hand no longer goes: nothing known either way)
    bool near_ = false;               // a ray of the hand's own met a face it isn't deep in
    const bool held = c.pushed > 0.0f, onTop = held && w.handOnTop[side];
    bool through = false;             // ... and it went in through that face, or is held at it
    World::Face wall{};
    // (A car's side pushed at far: never thrown up onto its bonnet. Another face than the one that holds it, a roof's edge under the arm: no deeper than ever.)
    const auto handMost = [&](bool face, bool came) {
        const float else_ = face ? (onTop ? s.handMost * kDeeper : std::fmin(s.handMost, kHandBegin)) : held ? s.handMost : std::fmin(s.handMost, kHandBegin);
        return came ? std::fmax(s.handHeld, else_) : else_;
    };
    const auto heldAt = [&](const Ray& r) {
        const World::Face& f = w.handWall[side];
        const float off[3] = {r.point[0] - f.point[0], r.point[1] - f.point[1], r.point[2] - f.point[2]};
        return held && Dot(r.normal, f.normal) > 0.94f && std::fabs(Dot(off, f.normal)) < 0.06f;
    };
    for (const int tag : {tags[3], tags[1], tags[2], tags[0]}) {
        const Ray r = Now(w, tag, in.now);
        have = have || (r.have && !AtSoldiers(tag));
        if (!r.hit || (AtSoldiers(tag) && !(s.soldiers && h.soldiers)) || (s.floor && OnFloor(w, r.point, r.normal)))
            continue;
        const float patch = r.normal[1] > kFaceUp ? kPatchTop : kPatchHand;
        // (From the shoulder; one that's behind the face itself, under a car's roof or a shelf's upper board, says nothing: then from where the ray began.)
        const float ofIt[3] = {shoulder[0] - r.point[0], shoulder[1] - r.point[1], shoulder[2] - r.point[2]};
        const bool facing = Dot(ofIt, r.normal) > 0.0f;
        if (!facing && held && w.handIn[side])  // (nor the far side of what it's held out of: pulled back out of a thin wall, its own ray met that and threw it out there)
            continue;
        const float* const start = facing ? shoulder : r.from;
        float most = 0.0f;
        bool beyond = false;
        for (int i = 0; i < h.spheres; ++i) {
            float at[3];
            Place(w.toWorld, h.centre[i], at);
            for (int k = 0; k < 3; ++k)
                at[k] += base[k] + push[k] - r.normal[k] * (h.radius[i] + kHandSkin);  // (its side nearest the wall, the gap in it)
            if (Across a; Crosses(r.point, r.normal, start, at, patch, 0.0f, a)) {
                most = std::fmax(most, a.depth);
            } else {
                const float toFace[3] = {at[0] - r.point[0], at[1] - r.point[1], at[2] - r.point[2]};
                beyond = beyond || -Dot(toFace, r.normal) >= kClear;
            }
        }
        // (The arm's line from the shoulder may pass through the edge of what the hand is over, a car's roof: too deep by that, but not by the hand's own rays.)
        const float toPalm[3] = {real[0] - r.point[0], real[1] - r.point[1], real[2] - r.point[2]};
        const bool knows = most > kHandBegin && !AtSoldiers(tag) &&
                           (heldAt(r) || CameThrough(w, side, r, std::fmin(std::fmax(most + Dot(toPalm, r.normal), 0.0f), 0.30f), real, in.now));
        const bool came = knows || (most > kHandBegin && !AtSoldiers(tag) && w.handIn[side]);
        const bool much = most > handMost(r.normal[1] > kFaceUp, came);
        if (tag == tags[0] && near_ && (much || beyond || (came && !knows)))
            continue;
        near_ = near_ || (tag != tags[2] && !much && !beyond);
        past = past || beyond;
        for (int k = 0; k < 3; ++k)
            push[k] += r.normal[k] * most;
        if (most > deepest)
            deepest = most, w.handBy[side] = tag, top = r.normal[1] > kFaceUp, through = came,
            std::memcpy(wall.point, r.point, sizeof(wall.point)), std::memcpy(wall.normal, r.normal, sizeof(wall.normal));
    }
    if (through)
        w.handIn[side] = true;
    else if (have && !past && !(deepest > 0.0f))
        w.handIn[side] = false;
    if (c.latched && ((have && deepest < kClear && !past) || (through && s.handHeld > s.handMost * kDeeper)))
        c.latched = false;
    if (w.room.moving) {
        LetGo(c, Why::kMoving);
    } else if (!have) {
        LetGo(c, Why::kNoAnswer);
    } else if (!(deepest > 0.0f) && past) {
        LetGo(c, Why::kNoAnswer);
    } else if (!(deepest > 0.0f)) {
        c.ease = 1.0f;
        c.pushed = 0.0f;
        c.why = Why::kHolds;
    } else {
        const float pushed[3] = {wrist[0] + push[0], wrist[1] + push[1], wrist[2] + push[2]}, all[3] = {push[0] + with[0], push[1] + with[1], push[2] + with[2]};
        const bool stretches = Apart(pushed, shoulder) > kArmMost && Apart(pushed, shoulder) > Apart(wrist, shoulder);
        // (With no limit of its own its own way out alone counts: beside a gun far back in the wall it was let go of 3 cm in, for the 22 it went with the gun.)
        const float whole = s.handHeld > s.handMost * kDeeper ? Length(push) : Length(all);
        if (c.latched || !Fine(push, 3) || whole > handMost(top, through) || stretches) {
            LetGo(c, stretches ? Why::kArm : Why::kTooDeep);
            c.latched = true;
        } else {
            const float share = EaseIn(c, in.dt);
            for (float& p : push)
                p *= share;
            c.pushed = Length(push);
            c.why = Why::kHolds;
            w.handOnTop[side] = top;
            w.handWall[side] = wall;
        }
    }
    // Its rays: from the shoulder through the palm to as far on as the glove itself reaches (its fingertips, 10 cm and more past the palm) and a little;
    // and where it's going.
    if (s.hands || s.log) {
        float way[3] = {palm[0] - shoulder[0], palm[1] - shoulder[1], palm[2] - shoulder[2]}, to[3];
        const float length = Length(way);
        // How far the glove goes on from the palm along a line of this length, and kHandPast.
        const auto gloveOn = [&](const float* line, float n) {
            float on = 0.0f;
            for (int i = 0; i < h.spheres && n > 0.0f; ++i) {
                float at[3];
                Place(w.toWorld, h.centre[i], at);
                const float d[3] = {at[0] + base[0] - palm[0], at[1] + base[1] - palm[1], at[2] + base[2] - palm[2]};
                on = std::fmax(on, Dot(d, line) / n + h.radius[i]);
            }
            return std::fmin(on + kHandPast, 0.30f);
        };
        if (length > 0.05f) {
            const float onward = gloveOn(way, length);
            for (int i = 0; i < 3; ++i)
                to[i] = palm[i] + way[i] / length * onward;
            Ask(w, tags[0], shoulder, to);
            if (s.soldiers && h.soldiers && !w.room.moving) {
                const float back = std::fmin(kBodyBack, length), from[3] = {palm[0] - way[0] / length * back, palm[1] - way[1] / length * back, palm[2] - way[2] / length * back};
                Ask(w, tags[2], from, to, SoldierFlags(s));
            }
        }
        // (Slow: along its fingers. A low hand's ray from the shoulder comes down steeply and meets a wall well under them: too far off to say anything of them.)
        float v[3];
        Turn(w.room.toWorld, h.velocity, v);
        float speed = Length(v);
        if (!(Fine(v, 3) && speed > 0.1f)) {
            for (int i = 0; i < 3; ++i)
                v[i] = palm[i] - wrist[i];
            speed = Length(v);
        }
        const bool goes = speed > 0.01f && Fine(v, 3);
        if (goes) {
            const float reach = (Length(h.velocity) > 0.1f ? std::fmin(Length(h.velocity) * in.dt * kLeadFrames, 2.0f * kLeadMost) : 0.0f) + gloveOn(v, speed);
            for (int i = 0; i < 3; ++i)
                to[i] = palm[i] + v[i] / speed * reach;
            Ask(w, tags[1], palm, to);
        }
        // (Held: straight at the face that holds it, so it's kept wherever the hand goes along it.)
        const Ray& by = w.rays[w.handBy[side]];
        if (c.pushed > 0.0f && by.hit && !AtSoldiers(w.handBy[side])) {
            const float into[3] = {-by.normal[0], -by.normal[1], -by.normal[2]}, on = std::fmax(gloveOn(into, 1.0f), 2.0f * kHandPast);
            float from[3];
            for (int i = 0; i < 3; ++i)
                from[i] = palm[i] - into[i] * (std::fmin(std::fmax(s.handMost * kDeeper, s.handHeld), c.pushed + 0.20f) + 0.04f), to[i] = palm[i] + into[i] * on;
            Ask(w, tags[3], from, to);
        }
    }
    if (!s.hands || !(c.pushed > 0.0f) || !(h.share > 0.0f))
        return false;
    for (float& p : push)
        p *= std::fmin(h.share, 1.0f);
    TurnBack(w.toWorld, push, move);
    return Fine(move, 3);
}

// How far each hand, and what's in it, goes with the gun drawn out of a wall while a hand works on it (w.carriedHand, the world's axes; before StepHand, which has its walls from there). On it or
// right by it all the way: a magazine meets the gun where that's drawn. None of it once it's away, and none that would put it behind his shoulder: at the pouch it's where it is. As the reload
// begins and ends, and on its way between the two, no faster than kCarryFast; what the gun itself moves it's moved at once.
inline void StepCarried(World& w, const FrameIn& in, const HandIn hands[2]) {
    const bool carries = Length(w.carried) > 0.0f, did = Length(w.carriedWas) > 0.0f;
    for (int side = 0; side < 2; ++side) {
        const HandIn& h = hands[side];
        float* const x = w.carriedHand[side];
        float goes[3] = {}, to[3] = {};
        if (!h.drawn) {
            for (int i = 0; i < 3; ++i)
                x[i] = w.wentBy[side][i] = 0.0f;
            continue;
        }
        if (h.on)
            std::memcpy(goes, w.push, sizeof(goes));
        else
            GoesBy(w, h, goes);
        const float share = !carries ? 0.0f : h.on ? 1.0f : 1.0f - Smooth(kNearHand, kCarryOff, h.away);
        for (int i = 0; i < 3; ++i) {
            to[i] = w.carried[i] * share;
            x[i] += carries != did ? w.wentBy[side][i] - goes[i] : carries ? (w.carried[i] - w.carriedWas[i]) * share : 0.0f;
            w.wentBy[side][i] = goes[i];
        }
        if (!h.on && share > 0.0f) {
            float room[3] = {to[0], to[1], to[2]};
            HandRoom(w, h, room);
            if (const float level = std::hypot(to[0], to[2]); level > 0.0f)
                room[1] *= std::hypot(room[0], room[2]) / level;
            const float all = 1.0f - Smooth(kByHandOff, kJoinGun, h.away);
            for (int i = 0; i < 3; ++i)
                to[i] = room[i] + (to[i] - room[i]) * all;
        }
        const float left = Apart(x, to), step = kCarryFast * Seconds(in.dt);
        for (int i = 0; i < 3; ++i)
            x[i] = left > step ? x[i] + (to[i] - x[i]) * step / left : to[i];
        if (!Fine(x, 3))
            x[0] = x[1] = x[2] = 0.0f;
    }
    std::memcpy(w.carriedWas, w.carried, sizeof(w.carriedWas));
}
// That for what's drawn (move, the head's space): the gun's own (0), the left hand's, the right's. False: not at all.
inline bool CarriedBy(const World& w, int which, float* move) {
    const float* const by = which == 0 ? w.carried : w.carriedHand[which - 1];
    TurnBack(w.toWorld, by, move);
    return (by[0] != 0.0f || by[1] != 0.0f || by[2] != 0.0f) && Fine(move, 3);
}

// ... and after that, for any hand: the gun's own push from a wall, as much of it as the hand goes with (HandIn::goes), added to move. True: there's some.
inline bool GoWithGun(const World& w, const HandIn& h, float* move) {
    if (!h.drawn)
        return false;
    float own[3], push[3];
    GoesBy(w, h, push);
    TurnBack(w.toWorld, push, own);
    if ((push[0] == 0.0f && push[1] == 0.0f && push[2] == 0.0f) || !Fine(own, 3))
        return false;
    for (int i = 0; i < 3; ++i)
        move[i] += own[i];
    return true;
}

// ---------------------------------------------------------------------------------------------------------------------------------------------------
// The shot's way: past the aim's limit (30 degrees from the head) the game's aim, and with it a shot's way, stands at the limit while the gun points on.
// The gun's data has each shot's way in the game's eye's own axes (left, up, forward): (0 0 1), along the aim. Written, it's meant to fly along the gun.
// Proven in the game for the AT4's rocket and the grenade alone (at4shot.h, whose sums these are, less the rocket's own lift).

// That way for a flight along line (the world's axes), the game's eye looking at yaw and pitch with its up (null or not a good one: the level eye's). A
// line that is the aim's own to a hundredth of a degree gives exactly (0 0 1). False: no line, or looking straight up or down.
inline bool WayOf(const float* line, float yaw, float pitch, const float* up, float* way) {
    if (!line || !Fine(line, 3) || !(std::fabs(yaw) <= FLT_MAX) || !(std::fabs(pitch) <= FLT_MAX))
        return false;
    const float cp = std::cos(pitch);
    const float f[3] = {-std::sin(yaw) * cp, std::sin(pitch), std::cos(yaw) * cp};
    float level[3] = {f[2], 0.0f, -f[0]};
    const float across = Length(level), length = Length(line);
    if (!(across > 1e-4f) || !(length > 1e-6f))
        return false;
    for (float& l : level)
        l /= across;
    float u[3] = {f[1] * level[2] - f[2] * level[1], f[2] * level[0] - f[0] * level[2], f[0] * level[1] - f[1] * level[0]};
    if (up && Fine(up, 3)) {
        const float along = Dot(up, f);
        float square[3] = {up[0] - along * f[0], up[1] - along * f[1], up[2] - along * f[2]};
        const float n = Length(square);
        if (n > 1e-4f) {
            const float turn = Dot(square, u) < 0.0f ? -1.0f / n : 1.0f / n;
            for (float& q : square)
                q *= turn;
            if (Dot(square, u) >= 0.5f)
                std::memcpy(u, square, sizeof(u));
        }
    }
    const float left[3] = {u[1] * f[2] - u[2] * f[1], u[2] * f[0] - u[0] * f[2], u[0] * f[1] - u[1] * f[0]};
    way[0] = Dot(line, left) / length;
    way[1] = Dot(line, u) / length;
    way[2] = Dot(line, f) / length;
    if (way[2] > 0.0f && std::hypot(way[0], way[1]) < 0.00017f)
        way[0] = way[1] = 0.0f, way[2] = 1.0f;
    return Fine(way, 3);
}

// The other way to turn it, should a rifle's bullets not follow that one (a test alone: "cornertest right up speed"): the shot's speed is three numbers in the
// same axes, (0 0 v) for a gun, and the game flies the thrown grenade by all three of its own (grenade-hand.md). So the two across are set and the third
// left as it is: everything that knows a gun by its speed (recoil, the bullets' speed, the scatter's scan) reads that one. False: too far off for it.
inline constexpr float kAcrossMost = 60.0f;  // degrees off the aim
inline bool AcrossOf(const float* way, float speed, float* across) {
    across[0] = across[1] = 0.0f;
    if (!Fine(way, 3) || !(speed > 0.0f && speed <= 4096.0f) || !(way[2] >= std::cos(kAcrossMost * kPi / 180.0f)))
        return false;
    across[0] = way[0] / way[2] * speed, across[1] = way[1] / way[2] * speed;
    return true;
}

// The ways written, by their places: so the places still read as the game's own to who looks for (0 0 1) there (Straighten), and each is put back over
// exactly what was written, never over anything else.
struct Ways {
    static constexpr int kMost = 40;
    struct One {
        uintptr_t place = 0;  // the shot's data's start (its way 16 bytes on, its speed 32)
        float way[3] = {};
        float across[2] = {};  // its speed's first two (the game's own 0 and 0)
        unsigned frame = 0;
    };
    One of[kMost];
};
inline bool Straight(const float* way) {
    return way[0] == 0.0f && way[1] == 0.0f && way[2] == 1.0f;
}
inline Ways::One* WayAt(Ways& w, uintptr_t place) {
    for (Ways::One& o : w.of)
        if (place && o.place == place)
            return &o;
    return nullptr;
}
inline bool NoAcross(const float* across) {
    return across[0] == 0.0f && across[1] == 0.0f;
}
// A copy of a shot's data (its floats 4 to 6 the way, 8 and 9 its speed's first two) as the game's own again where it holds exactly what was last written
// there. True where it did.
inline bool Straighten(Ways& w, uintptr_t place, float* there) {
    const Ways::One* o = WayAt(w, place);
    if (!o)
        return false;
    bool ours = false;
    if (!Straight(o->way) && std::memcmp(there + 4, o->way, sizeof(o->way)) == 0)
        there[4] = 0.0f, there[5] = 0.0f, there[6] = 1.0f, ours = true;
    if (!NoAcross(o->across) && std::memcmp(there + 8, o->across, sizeof(o->across)) == 0)
        there[8] = 0.0f, there[9] = 0.0f, ours = true;
    return ours;
}
// Noted as written. False: no room (then it isn't to be written).
inline bool NoteWay(Ways& w, uintptr_t place, const float* way, unsigned frame, const float* across = nullptr) {
    Ways::One* o = WayAt(w, place);
    for (Ways::One& free : w.of)
        if (!o && !free.place)
            o = &free;
    if (!o || !place)
        return false;
    o->place = place;
    std::memcpy(o->way, way, sizeof(o->way));
    o->across[0] = across ? across[0] : 0.0f, o->across[1] = across ? across[1] : 0.0f;
    o->frame = frame;
    return true;
}

}  // namespace solid

#include "gunslide.h"
#include "gunstay.h"
