// The M67's film rounds (src/freetest.h tests 16 to 19: build\freehands.txt "test N") without the game, at 72, 90 and 120 Hz. Every frame as hands.cpp
// has it: the round's steps made places by freeplaces.cpp (the hand that holds the M67 first, the finger at its ring by it), the hands given to
// grenade.h's Update as hands.cpp's grenades block gives them (what's drawn of each: pinhand.h), the hands it keeps busy given to grasp.h's, which says
// where the rifle is. A game that answers a throw as the films of 2026-12-16 timed it (its weapon the grenade 0.069 to 0.538 s after the key, its count
// down at 0.376 s), with grenade.h's own driver over it, each throw a dud as a round's are. Every round runs with two line-ups of the gloves on their
// controllers (hands.cpp's built-in, the owner's grip.txt of 2026-12) and with both gloves (the Marines', Dima's), in which the finger's ring sits its
// own way, the head level and looking 10 degrees up (weapon.txt "standin 1 10", as the films have it): 24 runs a round, the rates together.
//   a16-a19  the M67's: every take, finger in the ring, bite, pin out, put-back, throw and drop by its hand, in order, within 2 frames of the times in
//            freetest.h's head, and nothing else; no squeeze refused
//   b16-b19  the rifle's: let go of, taken, given back, each within 2 frames, by the hand that should; held meanwhile as the round says; nothing
//            missed or lost; in the right by its pistol grip at the end
//   c16-c19  the throws as the round says (2.5 m/s the way kAlong says, of its side), a drop still; the grenades used as Grenades says; each take after a
//            throw more than a second after the dud's is put back
//   d16-d19  every squeeze and every trigger pulled where nothing else takes it: the takes inside the left chest alone (no holster, the belly, the knife's
//            rib cage, the rifle's magazine or its charging handle) and the chest's own a frame before (so no prompt's use); the rifle let go of at no holster
//   e16-e19  the hands' places: each made and finite, no hand faster than 3.2 m/s or 12 rad/s between two frames (no jump)
//   f16 f17  the finger in the ring of the M67 the other hand holds while it's hooked; the ring drawn going with it as it's pulled
//   g16-g19  what's shown in view of both eyes: the M67 held before them, the ring on the finger, the M67 as it leaves the hand
//   r16-r19  the hands where the mod's arm reaches (armik.h's bones, from the shoulder as hands.cpp has it): the wrist 5 cm past it at most, so the shoulder
//            hardly brought along and the sleeve on (the thrown hand's, its swing's end: 17 cm past as first filmed)
//   v16 v17  looking 55 degrees down ("standin 1 -55"), the way to film the hand at the chest, till 5.45 s: everything as before (the M67 at the chest not in
//            the teeth: it was, grenadetest n17), and in view there
//   w16 w17  looking 40 degrees down ("standin 1 -40"), the way to film the drop down to the ground, till 25.3 s: everything as before, and the M67 in view of
//            both eyes from the hand that lets it fall to the ground
//   h1       each round once: nothing before it, its last step kept from its end on; the other rounds over and over as before
//   p1-p4    the pictures ("burst s n", burstcount.h as depth3d.cpp runs it): the first is the one with the hands of the round's first frame at or past s,
//            each next n frames on; armed in that very frame, or twice before it; a second burst asked while the first is being taken waits for it; a
//            time already past in a round that runs once takes none
//   l1       a round's M67 a dud whoever lets go of it: each round whole, and cut short every 0.1 s its pin is out (the round off, a real controller woken there):
//            the hand the player's own from then on, seen and read, its grip open; with "live" in freehands.txt none
//   s1       the wiring the game alone runs, read from src (the tree this was built from): the hands placed before the pictures' step, the burst's and
//            the dud's lines
//   m16 m17  (with the meshes: build\m67 and the hands' dumps; SKIP without) the finger in the ring in the fuze, the pin drawn half out and the ring just
//            pulled, that hand's grip open to a fist: nothing of either hand more than 1.5 mm in the other, in the M67 or in the ring and its pin
//   m18      ... and that hand's fingers not folded into its own palm by the rule beside the ring (Dima's: past it only the player's own squeeze)
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/ammozone.h"
#include "../src/armik.h"
#include "../src/burstcount.h"
#include "../src/freeplaces.h"
#include "../src/freetest.h"
#include "../src/grasp.h"
#include "../src/grenade.h"
#include "../src/grenadedraw.h"
#include "../src/holster.h"
#include "../src/knifehip.h"
#include "../src/pinhand.h"
#include "../src/pouch.h"
#include "../src/reload.h"
#include "grenadefit.h"

namespace {

using freetest::Where;
using grasp::Holder;
using grenade::Event;

constexpr int L = 0, R = 1;
constexpr float kPi = 3.14159265f;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format = "", ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s  %s  %s%s%s\n", id, pass ? "PASS" : "FAIL", what, *numbers ? " | " : "", numbers);
    ++g_counted;
    g_failed += !pass;
}
void Skip(const char* id, const char* why) {
    std::printf("%-4s  SKIP  %s\n", id, why);
    ++g_skipped;
}

float Length(const float v[3]) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }
float Apart(const float a[3], const float b[3]) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return Length(d);
}
void PosOf(const float* m, float out[3]) { out[0] = m[3], out[1] = m[7], out[2] = m[11]; }
void Identity(float* m) { grenadedraw::Identity(m); }

// ---- The scene: a standing head (weapon.txt "forceheadless 1") looking that far up ("standin 1 10"), the stand-in as the films have it ----
// The left glove's line-ups (build\grip.txt's leftpose, the bind space into the grip's frame; the right's mirrored): the built-in, the owner's.
constexpr float kLineUps[2][12] = {{-0.65114f, -0.68371f, -0.32949f, 1.15898f, -0.54118f, 0.72265f, -0.43004f, -0.39106f, 0.53211f, -0.10169f, -0.84054f, 0.02741f},
                                   {-0.49005f, -0.83220f, -0.25941f, 1.23704f, -0.69263f, 0.55246f, -0.46376f, -0.14398f, 0.52923f, -0.04759f, -0.84714f, -0.03144f}};
constexpr const char* kLineUpName[2] = {"the built-in line-up", "the owner's"};
constexpr const char* kSkinName[2] = {"the Marines' gloves", "Dima's"};
constexpr float kRates[3] = {72.0f, 90.0f, 120.0f};
constexpr float kEyeHigh = 1.6f, kEyeOut = 0.032f;  // m: the eyes over the floor, each from the middle
// The pistol grip's point on the rifle for the right palm (src/gunbody.h; the left's mirrored), the rifle's box, and where a hand holds its front.
constexpr float kAnchor[3] = {-0.063f, -0.091f, 0.224f};
constexpr float kBoxMin[3] = {-0.030f, -0.180f, -0.230f}, kBoxMax[3] = {0.030f, 0.150f, 0.776f};
constexpr float kFront[3] = {0.0f, -0.03f, 0.55f};

freeplaces::Scene MakeScene(int lineUp, int skin, float look) {
    freeplaces::Scene s;
    const float up = look * kPi / 180.0f;
    const float q0[4] = {std::cos(up / 2.0f), std::sin(up / 2.0f), 0.0f, 0.0f};
    grenadedraw::FromQuat(q0, s.headPose);
    s.headPose[7] = kEyeHigh;
    // The stand-in (weapon.txt "standin 1"): its aim 8 cm right, 25 down and 45 ahead of the eyes, the grip behind it as the owner's controller has it.
    const float q[4] = {0.931027f, 0.364951f, 0.0f, 0.0f};
    grenadedraw::FromQuat(q, s.standInHead);
    s.standInHead[3] = 0.08f + 0.015811f, s.standInHead[7] = -0.25f - 0.034618f, s.standInHead[11] = -0.45f + 0.073837f;
    std::memcpy(s.lineUp, kLineUps[lineUp], sizeof(s.lineUp));
    s.leftAnchor[0] = 0.502f, s.leftAnchor[1] = 1.146f, s.leftAnchor[2] = 0.144f;
    s.haveBody = true;
    const float neck[3] = {0.0f, -0.075f, 0.08f};  // (pouch::BodyFrame's neck point, in the head's axes from the eyes)
    grenadedraw::Transform(s.headPose, neck, s.neck);
    s.yaw = 0.0f;
    s.gloves = skin;
    s.leftInverted = true;
    return s;
}

// ---- One round ----
struct Moment {
    double t;
    Event event;
    int side;
    bool byTeeth;
    float speed, velocity[3], apart, finger;  // (velocity: the head's axes)
};
struct RifleMoment {
    double t;
    char what;  // 'g' let go, 'r' it falls, 'b' held by the other's front alone, 'p' picked up, 'R' regripped, 'a' arrived, 'x' anything else
    int side;
};
struct Shown {
    float at[3];  // head space: right, up, back
    const char* what;
    double t;
};
struct Played {
    std::vector<Moment> grenades;
    std::vector<RifleMoment> rifle;
    std::vector<float> into;       // each frame's s into the round (the pictures' rows)
    std::string refused, missed, squeezes, badly, held;
    int places = 0, presses = 0, used = 0;
    int lets = 0, duds = 0, ownLets = 0, ownDuds = 0;  // the M67s let go of with the pin out, those that never go off; ... by the player's own hand (cut)
    float fastest = 0.0f, turned = 0.0f, hookedOff = 0.0f, pulledOff = 0.0f, clearOfDud = 1e9f, widest = 0.0f, nearest = 1e9f, farthest = 0.0f;
    double fastestAt = 0.0, pastAt = 0.0;
    float past = -1.0f;  // the wrist past the arm's reach, straight from its shoulder (m; under 0: within it)
    float chest = 0.0f, chestBest = 0.0f, chestFar = 0.0f;  // the M67 as it's taken and as it's put back: the furthest from either eye's middle, from the nearer eye's (degrees), and from it (m)
    float fall = 0.0f;  // the M67 let fall, from the hand down to the ground: the furthest from either eye's middle (degrees)
    Holder endHolder = Holder::kLoose;
    int endTrigger = -1, endBarrel = -1;
};

const char* Name(Event e) {
    static const char* const kName[] = {"nothing", "taken", "the ring hooked", "the ring let go", "the pin bitten", "the pin out", "put back", "thrown", "dropped"};
    return kName[static_cast<int>(e)];
}
void Say(std::string& to, const char* format, ...) {
    if (to.size() > 900)
        return;
    char b[300];
    va_list args;
    va_start(args, format);
    std::vsnprintf(b, sizeof(b), format, args);
    va_end(args);
    if (!to.empty())
        to += "; ";
    to += b;
}

// What the game's own throw does after the key (2026-12-16's films; grenade.h's timings with both delays 0).
constexpr float kGameWeaponFrom = 0.069f, kGameWeaponTo = 0.538f, kGameOut = 0.376f;

// At a place something else takes a squeeze at (the point from the neck point, the body's axes): its name, null for none. chest: the left chest too.
const char* TakenElsewhere(const float p[3], bool chest) {
    if (!chest && grenade::AtChest(p, grenade::Settings{}.chestMore))
        return "the left chest";
    if (holster::PlaceAt(p, holster::Settings{}, nullptr, 0.03f) != holster::Place::kNone)
        return "a gun's holster";
    if (ammozone::Inside(p, ammozone::kPutBackMore))
        return "the belly";
    if (holster::Size(knifehip::kRib, p, knifehip::kNearMore) <= 1.0f)
        return "the knife's rib cage";
    return nullptr;
}

// How far a hand's wrist is past the mod's arm held straight at it (m; under 0: within its reach): the arm's bones as armik.h has them, its shoulder from the
// neck point as hands.cpp has it (g_shoulder: out, down, back).
float PastTheArm(const freeplaces::Scene& scene, const float* grip, int side) {
    constexpr float kShoulderAt[3] = {0.164f, 0.16f, 0.02f};
    const float x = side == L ? 1.0f : -1.0f, joint[3] = {armik::kWrist[0] * x, armik::kWrist[1], armik::kWrist[2]};
    const float shoulder[3] = {scene.neck[0] - kShoulderAt[0] * x, scene.neck[1] - kShoulderAt[1], scene.neck[2] + kShoulderAt[2]};  // (the body's heading 0)
    float glove[12], wrist[3];
    pinhand::Glove(grip, scene.lineUp, side, glove);
    grenadedraw::Transform(glove, joint, wrist);
    return Apart(wrist, shoulder) - (armik::kUpper + armik::kFore);
}

// cut: from so many s in on the round's hands are gone, as hands.cpp has them with the round off or a real controller woken: each the player's own, where the
// round's was, seen and read, its grip and trigger open (under 0: never). live: freehands.txt's word.
Played Play(int test, int lineUp, int skin, float hz, float look, float until, float cut = -1.0f, bool live = false) {
    Played out;
    const float dt = 1.0f / hz;
    freeplaces::Scene scene = MakeScene(lineUp, skin, look);
    float toHead[12];
    grenadedraw::Invert(scene.headPose, toHead);
    // How far a place in the room is from the middle of either eye's view (degrees, the wider of across and up; best: the eye's that sees it best), and from
    // the eye (m, the nearest and the furthest of the two).
    const auto inView = [&](const float at[3], float& wide, float& near2, float& far2, float* best = nullptr) {
        float p[3], least = 1e9f;
        grenadedraw::Transform(toHead, at, p);
        wide = 0.0f, near2 = 1e9f, far2 = 0.0f;
        for (const float eye : {-kEyeOut, kEyeOut}) {
            const float d[3] = {p[0] - eye, p[1], p[2]};
            const float off = std::max(std::atan2(std::fabs(d[0]), -d[2]), std::atan2(std::fabs(d[1]), -d[2])) * 180.0f / kPi;
            wide = std::max(wide, off), least = std::min(least, off);
            near2 = std::min(near2, Length(d)), far2 = std::max(far2, Length(d));
        }
        if (best)
            *best = least;
    };
    grenade::Settings set;  // (the owner's grenades.txt: "grenades 1 / steer 1 / strength 4 / teeth 1 / show 1")
    set.on = set.steer = set.teeth = set.show = true;
    set.strength = 4.0f;
    grenade::State st;
    grenade::Driver driver;
    grasp::State hold;
    grasp::Clear(hold);
    grasp::Result last;  // (the spawn: in the right hand by its pistol grip)
    const float neck[3] = {scene.neck[0], scene.neck[1], scene.neck[2]};

    float standIn[2][12], hand[2][12], was[2][12] = {};
    for (int s = 0; s < 2; ++s) {
        float in[12];
        std::memcpy(in, scene.standInHead, sizeof(in));
        if (s == L)
            handpose::Mirror(in, in);
        grenadedraw::Compose(scene.headPose, in, standIn[s]);
        std::memcpy(hand[s], standIn[s], sizeof(hand[s]));
    }
    const auto gripPoint = [](int side, float o[3]) { o[0] = side == L ? -kAnchor[0] : kAnchor[0], o[1] = kAnchor[1], o[2] = kAnchor[2]; };
    // The rifle by that hand's pistol grip, along the controller's aim: level, its muzzle ahead, in the stand-in's hand (its model's x left, y up, z to the
    // muzzle: half a turn from the room's).
    float carried[12];
    {
        float back[12];
        const float ahead[12] = {-1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f};
        grenadedraw::Invert(scene.standInHead, back);
        back[3] = back[7] = back[11] = 0.0f;
        grenadedraw::Compose(back, ahead, carried);
    }
    const auto inHand = [&](int side, float* gun) {
        float point[3], at[3];
        gripPoint(side, point);
        grenadedraw::Compose(hand[side], carried, gun);
        grenadedraw::Turn(gun, point, at);
        for (int i = 0; i < 3; ++i)
            gun[i * 4 + 3] = hand[side][i * 4 + 3] - at[i];
    };
    // The rifle lying flat at the feet.
    const float floor[12] = {0.0f, -1.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.03f, 0.0f, 0.0f, 1.0f, -0.45f};
    float gun[12], onFront[12], glideFrom[12];
    inHand(R, gun);
    Identity(onFront);
    Identity(glideFrom);
    bool lying = false, on[2] = {}, wasOn[2] = {}, atChestBefore[2] = {};
    Where heldWhere[2] = {Where::kNone, Where::kNone};
    float squeezed[2] = {}, pulledTrigger[2] = {};
    int count = 3;
    float sinceKey = -1.0f, idleAt = -1.0f;
    const int frames = until > 0.0f ? static_cast<int>(until * hz) : static_cast<int>(std::ceil(freetest::kRound[test] * hz)) + static_cast<int>(hz / 2);  // (half a second past its end)
    float clock = 0.0f;
    for (int n = 1; n <= frames; ++n) {
        clock += dt;
        const double t = clock;
        const float into = freetest::Into(test, clock);
        out.into.push_back(into);
        // ---- The game (grenades.cpp OnFrame: the driver over it) ----
        if (sinceKey >= 0.0f) {
            sinceKey += dt;
            if (sinceKey >= kGameOut && sinceKey - dt < kGameOut)
                --count, ++out.used;
        }
        grenade::DriverIn di;
        di.dt = dt;
        di.count = count;
        di.grenadeSlot = 6;
        di.rawSlot = sinceKey >= kGameWeaponFrom && sinceKey < kGameWeaponTo ? 6 : 0;
        const bool idleWas = driver.phase == grenade::Phase::kIdle;
        grenade::Step(set, di, driver);
        if (!idleWas && driver.phase == grenade::Phase::kIdle)
            idleAt = clock;
        // ---- The round's hands (hands.cpp RunFreeTest) ----
        freetest::Step step[2];
        freetest::At(test, into, step);
        const bool own = cut >= 0.0f && clock >= cut;
        if (own)
            step[L] = step[R] = freetest::Step{};
        const int first = freeplaces::PlacedFirst(step);
        scene.haveGun = last.holder != Holder::kLoose || lying;
        std::memcpy(scene.gunRoom, gun, sizeof(gun));
        scene.haveGrip[0] = scene.haveGrip[1] = false;
        for (int k = 0; k < 2; ++k) {
            const int s = k == 0 ? first : 1 - first;
            const freetest::Step& p = step[s];
            on[s] = p.where != Where::kNone;
            if (!on[s]) {
                heldWhere[s] = Where::kNone;
                continue;
            }
            float point[3], at[3], grip[12];
            if (freeplaces::Handles(p.where) || p.from != Where::kNone) {
                if (freeplaces::Grip(scene, p, s, grip) && grenadedraw::Finite(grip, 12)) {
                    std::memcpy(hand[s], grip, sizeof(grip));
                    ++out.places;
                    if (const float past = PastTheArm(scene, hand[s], s); past > out.past)
                        out.past = past, out.pastAt = t;
                } else {
                    Say(out.badly, "%.3f s: the %s hand's place not made", t, s ? "right" : "left");
                }
            } else if (p.where == Where::kStandIn) {
                std::memcpy(hand[s], standIn[s], sizeof(hand[s]));
            } else if ((p.where == Where::kGuard || p.where == Where::kGrip) && heldWhere[s] != p.where) {
                if (p.where == Where::kGuard) {  // (the game's own hold there isn't known offline: the hand by its grip point on the rifle's front)
                    std::memcpy(hand[s], standIn[s], sizeof(hand[s]));
                    std::memcpy(point, kFront, sizeof(point));
                } else {
                    gripPoint(s, point);
                }
                grenadedraw::Transform(gun, point, at);
                hand[s][3] = at[0], hand[s][7] = at[1], hand[s][11] = at[2];
            }
            heldWhere[s] = p.where == Where::kGuard || p.where == Where::kGrip ? p.where : Where::kNone;
            std::memcpy(scene.grip[s], hand[s], sizeof(hand[s]));
            scene.haveGrip[s] = true;
            // How fast it went there (a hand not moved by the round the frame before has no way to say; a take of the rifle's grip or front is worked out
            // where the rifle is: 19's, its hand there from its own place over the steps before).
            if (wasOn[s] && p.where != Where::kGuard && p.where != Where::kGrip) {
                float a[3], b[3];
                PosOf(hand[s], a), PosOf(was[s], b);
                const float speed = Apart(a, b) / dt;
                if (speed > out.fastest)
                    out.fastest = speed, out.fastestAt = t;
                float trace = 0.0f;
                for (int i = 0; i < 3; ++i)
                    for (int j = 0; j < 3; ++j)
                        trace += hand[s][i * 4 + j] * was[s][i * 4 + j];
                out.turned = std::max(out.turned, std::acos(std::min(1.0f, std::max(-1.0f, (trace - 1.0f) / 2.0f))) / dt);
            }
        }
        // ---- The grasp's frame, the hands as hands.cpp reads them ----
        const bool heldNow = last.holder == Holder::kHeld || last.holder == Holder::kBarrel || (last.holder == Holder::kGlide && !last.glideFromWorld);
        grasp::Frame f;
        f.dt = dt;
        f.enabled = true;
        f.magnet = true;  // (freehands.txt's default)
        for (int s = 0; s < 2; ++s) {
            grasp::HandIn& h = f.hand[s];
            h.tracked = h.own = h.read = h.settled = on[s] || own;
            std::memcpy(h.pose, hand[s], sizeof(h.pose));
            h.squeeze = step[s].squeeze, h.trigger = step[s].trigger;
            h.forceTake = step[s].forceTake;
            h.onSupport = step[s].where == Where::kGuard && step[s].squeeze >= grasp::kTake && heldNow;
            float at[3];
            PosOf(hand[s], at);
            h.reachDown = on[s] && grasp::ReachesDown(at, neck, scene.yaw, 0.5f);
        }
        // ---- The M67 (hands.cpp's grenades block, grenades.cpp Hands) ----
        grenade::Frame g;
        g.dt = dt;
        g.awake = true;
        g.body = g.head = true;
        std::memcpy(g.neck, neck, sizeof(g.neck));
        g.yaw = scene.yaw;
        std::memcpy(g.headPose, scene.headPose, sizeof(g.headPose));
        g.count = count;
        g.throwPending = driver.phase != grenade::Phase::kIdle;
        g.sinceThrow = driver.sinceDone;
        for (int s = 0; s < 2; ++s) {
            const grasp::HandIn& h = f.hand[s];
            grenade::Hand& d = g.hand[s];
            d.tracked = h.tracked, d.read = h.read, d.own = h.own;
            d.dud = on[s] && !live;
            const bool holdsGun = ((last.holder == Holder::kHeld || last.holder == Holder::kGlide) && last.trigger == s) ||
                                  ((last.holder == Holder::kBarrel || last.holder == Holder::kGlide) && last.barrel == s);
            d.empty = !holdsGun && !h.onSupport && last.pending != s;
            std::memcpy(d.pose, h.pose, sizeof(d.pose));
            d.squeeze = h.squeeze, d.trigger = h.trigger;
            d.sensed = h.tracked && step[s].sensed;
            grenadedraw::Turn(scene.headPose, step[s].velocity, d.velocity);
            grenadedraw::Turn(scene.headPose, step[s].spin, d.spin);
            if (!h.tracked)
                continue;
            float glove[12], m67[12];
            pinhand::Glove(h.pose, scene.lineUp, s, glove);
            pinhand::Held(glove, s, scene.leftInverted, m67);
            pinhand::RingOf(m67, d.ring);
            d.haveRing = true;
            if (!holdsGun && !h.onSupport) {
                pinhand::FingerAt(glove, s, skin, false, d.finger[0]);
                pinhand::FingerAt(glove, s, skin, true, d.finger[1]);
                d.haveFinger = true;
            }
        }
        const grenade::Result r = grenade::Update(set, g, st);
        if (r.refusedSide >= 0)
            Say(out.refused, "%.3f s the %s: %s", t, r.refusedSide ? "right" : "left", grenade::WhyWords(r.refused));
        if (r.event != Event::kNone) {
            Moment m{t, r.event, r.side, r.byTeeth, r.speed, {}, r.apart, r.fingerApart};
            grenadedraw::Turn(toHead, r.velocity, m.velocity);
            out.grenades.push_back(m);
            if (r.event == Event::kTaken || r.event == Event::kPutBack) {
                float glove[12], m67[12], at[3], wide, near2, far2, best;
                pinhand::Glove(hand[r.side], scene.lineUp, r.side, glove);
                pinhand::Held(glove, r.side, scene.leftInverted, m67);
                grenadedraw::Transform(m67, grenaderows::kMesh.centre, at);
                inView(at, wide, near2, far2, &best);
                out.chest = std::max(out.chest, wide), out.chestBest = std::max(out.chestBest, best), out.chestFar = std::max(out.chestFar, far2);
            }
            if (r.event == Event::kDropped) {
                float glove[12], m67[12], at[3], wide, near2, far2;
                pinhand::Glove(hand[r.side], scene.lineUp, r.side, glove);
                pinhand::Held(glove, r.side, scene.leftInverted, m67);
                grenadedraw::Transform(m67, grenaderows::kMesh.centre, at);
                for (;; at[1] = std::max(grenaderows::kMesh.radius, at[1] - 0.02f)) {
                    inView(at, wide, near2, far2);
                    out.fall = std::max(out.fall, wide);
                    if (at[1] <= grenaderows::kMesh.radius)
                        break;
                }
            }
            if (r.event == Event::kTaken && idleAt >= 0.0f)
                out.clearOfDud = std::min(out.clearOfDud, clock - idleAt), idleAt = -1.0f;
            if (r.event == Event::kThrown || r.event == Event::kDropped) {
                ++out.lets, out.duds += r.dud;
                if (own)
                    ++out.ownLets, out.ownDuds += r.dud;
                if (grenade::Begin(driver, count, true, true))
                    sinceKey = 0.0f;
                else
                    Say(out.refused, "%.3f s: the throw not made, the last still with the game", t);
            }
        }
        // The finger in the ring, and the ring as it's drawn while it's pulled.
        if (r.holding && r.hooked && r.pinSide >= 0) {
            float glove[12], m67[12], on2[12], ringAt[3], fingerAt[3], drawn[12];
            pinhand::Glove(hand[r.side], scene.lineUp, r.side, glove);
            pinhand::Held(glove, r.side, scene.leftInverted, m67);
            grenadedraw::RingIn in;
            in.mode = grenadedraw::Ring::kHooked;
            in.body = m67;
            in.slide = r.pulled / set.pinPull;
            in.slideMost = set.pinPull;
            std::memcpy(in.pinAxis, grenaderows::kMesh.pinAxis, sizeof(in.pinAxis));
            grenadedraw::RingPose(in, drawn);
            pinhand::RingOf(drawn, ringAt);
            pinhand::Glove(hand[r.pinSide], scene.lineUp, r.pinSide, glove);
            pinhand::RingOnGlove(r.pinSide, skin, true, on2);
            grenadedraw::Compose(glove, on2, on2);
            pinhand::RingOf(on2, fingerAt);
            float& worst = step[r.pinSide].from == Where::kNone ? (r.pulled > 0.0f ? out.pulledOff : out.hookedOff) : out.hookedOff;
            if (step[r.pinSide].from == Where::kNone)  // (once it's there: hooked on its way in, up to 2.5 cm off)
                worst = std::max(worst, Apart(ringAt, fingerAt));
        }
        // ---- What every press is taken by ----
        for (int s = 0; s < 2; ++s) {
            const float sq = on[s] ? step[s].squeeze : 0.0f, tr = on[s] ? step[s].trigger : 0.0f;
            const bool closes = sq >= grasp::kTake && squeezed[s] < grasp::kArm, pulls = tr >= grenade::kTrigOn && pulledTrigger[s] < grenade::kTrigOn;
            const bool opens = sq < grasp::kLetGo && squeezed[s] >= grasp::kTake;
            const bool rifles = step[s].where == Where::kStandIn || step[s].where == Where::kGrip || step[s].where == Where::kGuard;
            float at[3], from[3];
            PosOf(hand[s], at);
            grenade::FromNeck(at, neck, scene.yaw, from);
            if (closes && n > 1) {
                ++out.presses;
                if (rifles) {  // (the rifle's own: at its grip or its front, or the round's forced take)
                    if (TakenElsewhere(from, false))
                        Say(out.squeezes, "%.3f s: the %s hand's squeeze for the rifle at %s too", t, s ? "right" : "left", TakenElsewhere(from, false));
                } else if (!grenade::AtChest(from, set.chestMore) || r.event != Event::kTaken || r.side != s || !r.busy[s]) {
                    Say(out.squeezes, "%.3f s: the %s hand's squeeze takes no grenade", t, s ? "right" : "left");
                } else if (const char* other = TakenElsewhere(from, true)) {
                    Say(out.squeezes, "%.3f s: the %s hand's take at %s too", t, s ? "right" : "left", other);
                } else if (!atChestBefore[s]) {
                    Say(out.squeezes, "%.3f s: the chest not the %s hand's the frame before (a prompt's use could have it)", t, s ? "right" : "left");
                }
            }
            if (closes || pulls) {  // The rifle's own parts, in either hand or held by its front alone: nothing of it within reach of the press.
                float glove[12];
                pinhand::Glove(hand[s], scene.lineUp, s, glove);
                if (heldNow && !rifles && pouch::OnSeated(gun, glove, s))
                    Say(out.squeezes, "%.3f s: the %s hand on the rifle's magazine", t, s ? "right" : "left");
                float anchor[3] = {s == R ? -scene.leftAnchor[0] : scene.leftAnchor[0], scene.leftAnchor[1], scene.leftAnchor[2]}, palm[3], back[12], onGun[3];
                grenadedraw::Transform(glove, anchor, palm);
                if (heldNow && !rifles && grenadedraw::Invert(gun, back)) {
                    grenadedraw::Transform(back, palm, onGun);
                    if (Apart(onGun, reload::kHandleGripOnGun[s]) < 0.09f)
                        Say(out.squeezes, "%.3f s: the %s hand at the charging handle", t, s ? "right" : "left");
                }
            }
            if (pulls) {
                ++out.presses;
                if (!r.triggerTaken[s] || r.pinSide != s)
                    Say(out.squeezes, "%.3f s: the %s hand's trigger isn't the ring's", t, s ? "right" : "left");
            }
            if (opens && rifles && step[s].where != Where::kGuard && holster::PlaceAt(from, holster::Settings{}, nullptr, 0.03f) != holster::Place::kNone)
                Say(out.squeezes, "%.3f s: the rifle let go of at a holster", t);
            squeezed[s] = sq, pulledTrigger[s] = tr;
            atChestBefore[s] = r.atChest[s];
        }
        // ---- What's shown, from each eye ----
        {
            float shown[3] = {};
            bool some = false;
            // (Held still before them, and as it's let go of. Not at the mouth, nor drawn back beside the jaw for the throw, where it's out of sight as a
            // player's is.)
            const uint8_t turn = r.side >= 0 ? step[r.side].turn : freetest::round16::kBite;
            if (r.event == Event::kThrown || r.event == Event::kDropped ||
                (r.holding && step[r.side].where == Where::kHeldAt && step[r.side].from == Where::kNone &&
                 (turn == freetest::round16::kShown || turn == freetest::round16::kDrop))) {
                float glove[12], m67[12];
                pinhand::Glove(hand[r.side], scene.lineUp, r.side, glove);
                pinhand::Held(glove, r.side, scene.leftInverted, m67);
                grenadedraw::Transform(m67, grenaderows::kMesh.centre, shown);
                some = true;
            }
            for (int pass = 0; pass < 2; ++pass) {
                if (pass == 1) {  // the ring on the finger, shown
                    some = false;
                    for (int s = 0; s < 2; ++s)
                        if (on[s] && step[s].where == Where::kHeldAt && step[s].turn == freetest::round16::kRingUp && step[s].from == Where::kNone) {
                            float glove[12];
                            pinhand::Glove(hand[s], scene.lineUp, s, glove);
                            pinhand::FingerAt(glove, s, skin, true, shown);
                            some = true;
                        }
                }
                if (!some)
                    continue;
                float wide, near2, far2;
                inView(shown, wide, near2, far2);
                out.widest = std::max(out.widest, wide), out.nearest = std::min(out.nearest, near2), out.farthest = std::max(out.farthest, far2);
            }
        }
        // ---- The rifle (grasp.h), and where it's drawn ----
        for (int s = 0; s < 2; ++s)
            f.hand[s].busy = r.busy[s];
        f.haveGun = last.holder != Holder::kLoose || lying;
        std::memcpy(f.gunRoom, gun, sizeof(gun));
        f.lying = f.lyingResting = lying;
        std::memcpy(f.lyingRoom, floor, sizeof(floor));
        for (int s = 0; s < 2; ++s)
            gripPoint(s, f.gripPoint[s]);
        std::memcpy(f.boxMin, kBoxMin, sizeof(kBoxMin)), std::memcpy(f.boxMax, kBoxMax, sizeof(kBoxMax));
        const grasp::Result q = grasp::Update(f, hold);
        if (q.letGo >= 0)
            out.rifle.push_back({t, 'g', q.letGo});
        if (q.released >= 0)
            out.rifle.push_back({t, 'r', q.released});
        if (q.toBarrel >= 0)
            out.rifle.push_back({t, 'b', q.toBarrel});
        if (q.pickedUp >= 0)
            out.rifle.push_back({t, 'p', q.pickedUp});
        if (q.regrip >= 0)
            out.rifle.push_back({t, 'R', q.regrip});
        if (q.arrived >= 0)
            out.rifle.push_back({t, 'a', q.arrived});
        if (q.returned || q.reachedFor >= 0 || q.gameGave >= 0 || q.stowed >= 0 || q.drawn >= 0 || q.handedOver >= 0)
            out.rifle.push_back({t, 'x', -1});
        if (q.missed >= 0)
            Say(out.missed, "%.3f s the %s reached for the rifle and missed", t, q.missed ? "right" : "left");
        // Who has it, by what the round says: 16's and 17's right till it opens, then nobody till it takes it up; 18's right throughout; 19's the right,
        // then the left by the front alone, then the right.
        const double lets = test == 16 ? 5.5 : test == 17 ? 0.5 : 1.5, takes = test == 19 ? 8.5 : 25.5;
        const double slack = 4.0 / hz + 1e-3;
        if (test == 18 || t < lets || t > takes + 0.12 + slack) {
            if (q.holder != Holder::kHeld || q.trigger != R)
                Say(out.held, "%.3f s not in the right hand by its pistol grip", t);
        } else if (t > lets + slack && t < takes - slack) {
            if (test == 19 ? q.holder != Holder::kBarrel || q.barrel != L : q.holder != Holder::kLoose)
                Say(out.held, test == 19 ? "%.3f s not held by the left on its front alone" : "%.3f s held by someone", t);
        }
        if (q.toBarrel >= 0) {
            float back[12];
            grenadedraw::Invert(hand[q.toBarrel], back);
            grenadedraw::Compose(back, gun, onFront);
        }
        if (q.released >= 0 || q.pickedUp >= 0)
            lying = false;
        if (q.pickedUp >= 0)
            std::memcpy(glideFrom, floor, sizeof(floor));
        if (q.regrip >= 0)
            std::memcpy(glideFrom, gun, sizeof(gun));
        switch (q.holder) {
        case Holder::kHeld:
            inHand(q.trigger, gun);
            break;
        case Holder::kBarrel:
            grenadedraw::Compose(hand[q.barrel], onFront, gun);
            break;
        case Holder::kGlide: {
            float to[12];
            inHand(q.trigger, to);
            grenadedraw::Blend(glideFrom, to, q.glide, gun);
            break;
        }
        default:
            lying = true;
            std::memcpy(gun, floor, sizeof(gun));
            break;
        }
        last = q;
        std::memcpy(was, hand, sizeof(was));
        wasOn[0] = on[0], wasOn[1] = on[1];
    }
    out.endHolder = last.holder, out.endTrigger = last.trigger, out.endBarrel = last.barrel;
    return out;
}

// ---- What each round does, and when (freetest.h's head) ----
struct Want {
    double at;
    int frames;  // ... and so many frames after (a let-go is seen as its second open frame)
    Event event;
    int side;
    bool teeth = false;
};
struct RifleWant {
    double at;
    int frames;
    char what;
    int side;
};
std::vector<Want> WantOf(int test) {
    if (test == 16 || test == 17) {
        const int s = test == 16 ? L : R;
        return {{2.0, 0, Event::kTaken, s},        {4.7, 1, Event::kPutBack, s},    {5.3, 0, Event::kTaken, s},       {7.3, 0, Event::kHooked, s},
                {8.025, 0, Event::kPinPulled, s}, {10.2, 1, Event::kThrown, s},    {19.0, 0, Event::kTaken, s},      {20.0, 0, Event::kHooked, s},
                {20.425, 0, Event::kPinPulled, s}, {22.5, 1, Event::kDropped, s}};
    }
    if (test == 18)
        return {{1.5, 0, Event::kTaken, L}, {2.335, 0, Event::kBitten, L}, {3.2, 0, Event::kPinPulled, L, true}, {5.5, 1, Event::kThrown, L}};
    return {{2.7, 0, Event::kTaken, R}, {3.545, 0, Event::kBitten, R}, {4.41, 0, Event::kPinPulled, R, true}, {6.7, 1, Event::kThrown, R}};
}
std::vector<RifleWant> RifleWantOf(int test) {
    switch (test) {
    case 16:
        return {{5.5, 2, 'g', R}, {5.5, 2, 'r', R}, {25.5, 0, 'p', R}, {25.62, 0, 'a', R}};
    case 17:
        return {{0.5, 2, 'g', R}, {0.5, 2, 'r', R}, {25.5, 0, 'p', R}, {25.62, 0, 'a', R}};
    case 19:
        return {{1.5, 2, 'g', R}, {1.5, 2, 'b', L}, {8.5, 0, 'R', R}, {8.62, 0, 'a', R}};
    default:
        return {};
    }
}

// The rounds' own rows with both the films' looks (level and 10 degrees up); else (lookDown) the first s of it in one row: kChestShot (v16, v17), and the M67 at
// the chest in view; kFallShot (w16, w17), and the M67 in view down to the ground.
constexpr float kChestShot = 5.45f, kFallShot = 25.3f;  // (the last: before the rifle's taken up again, at the belly with the head looking so far down)
void RowsRound(int test, float lookDown = 0.0f, float until = 0.0f) {
    char id[8], what[700];
    std::vector<Want> want = WantOf(test);
    std::vector<RifleWant> rifle = RifleWantOf(test);
    if (lookDown != 0.0f) {
        while (!want.empty() && want.back().at > until)
            want.pop_back();
        while (!rifle.empty() && rifle.back().at > until)
            rifle.pop_back();
    }
    const int thrower = test == 16 || test == 18 ? L : R;
    const char* const hand = thrower == L ? "left" : "right";
    std::string off, rifleOff, spoiled, squeezes, places, seen, throws, holds;
    float worst = 0.0f, rifleWorst = 0.0f, slowest = 1e9f, quickest = 0.0f, wayOff = 0.0f, dropSpeed = 0.0f, fastest = 0.0f, turned = 0.0f, dud = 1e9f, widest = 0.0f,
          nearest = 1e9f, farthest = 0.0f, hookedOff = 0.0f, pulledOff = 0.0f, handsLeast = 1e9f, handsMost = 0.0f, chest = 0.0f, chestBest = 0.0f, chestFar = 0.0f, fall = 0.0f;
    double fastestAt = 0.0, pastAt = 0.0;
    float past = -1.0f;
    int runs = 0, presses = 0, used = -1, made = 0;
    bool usedRight = true, home = true;
    for (int look = 0; look < (lookDown != 0.0f ? 1 : 2); ++look)
    for (int rate = 0; rate < 3; ++rate)
        for (int lineUp = 0; lineUp < 2; ++lineUp)
            for (int skin = 0; skin < 2; ++skin) {
                const float hz = kRates[rate], up = lookDown != 0.0f ? lookDown : look ? 10.0f : 0.0f;
                const Played p = Play(test, lineUp, skin, hz, up, until);
                ++runs;
                char where[128];
                std::snprintf(where, sizeof(where), "%.0f Hz, %s, %s, %+.0f degrees: ", hz, kLineUpName[lineUp], kSkinName[skin], up);
                chest = std::max(chest, p.chest), chestBest = std::max(chestBest, p.chestBest), chestFar = std::max(chestFar, p.chestFar);
                fall = std::max(fall, p.fall);
                // The M67's events.
                if (p.grenades.size() != want.size())
                    Say(off, "%s%d events, %d due", where, static_cast<int>(p.grenades.size()), static_cast<int>(want.size()));
                for (size_t i = 0; i < std::min(p.grenades.size(), want.size()); ++i) {
                    const Moment& m = p.grenades[i];
                    const double due = want[i].at + want[i].frames / hz;
                    const float by = static_cast<float>(std::fabs(m.t - due) * hz);
                    if (m.event != want[i].event || m.side != want[i].side || m.byTeeth != want[i].teeth) {
                        Say(off, "%s%s by the %s at %.3f s, %s due", where, Name(m.event), m.side ? "right" : "left", m.t, Name(want[i].event));
                        break;
                    }
                    worst = std::max(worst, by);
                    if (by > 2.01f)
                        Say(off, "%s%s at %.3f s, due at %.3f (%.1f frames)", where, Name(m.event), m.t, due, by);
                    if (m.event == Event::kHooked)
                        handsLeast = std::min(handsLeast, m.apart), handsMost = std::max(handsMost, m.apart);
                    if (m.event == Event::kThrown) {
                        using namespace freetest::round16;
                        const float x = thrower == L ? 1.0f : -1.0f;
                        const float way[3] = {kAlong[0] * x, kAlong[1], -kAlong[2]};
                        const float cos = (m.velocity[0] * way[0] + m.velocity[1] * way[1] + m.velocity[2] * way[2]) / std::max(1e-6f, Length(m.velocity) * Length(way));
                        slowest = std::min(slowest, m.speed), quickest = std::max(quickest, m.speed);
                        wayOff = std::max(wayOff, std::acos(std::min(1.0f, cos)) * 180.0f / kPi);
                    }
                    if (m.event == Event::kDropped)
                        dropSpeed = std::max(dropSpeed, m.speed);
                }
                if (!p.refused.empty())
                    Say(off, "%srefused: %s", where, p.refused.c_str());
                // The rifle's.
                if (p.rifle.size() != rifle.size())
                    Say(rifleOff, "%s%d events, %d due", where, static_cast<int>(p.rifle.size()), static_cast<int>(rifle.size()));
                for (size_t i = 0; i < std::min(p.rifle.size(), rifle.size()); ++i) {
                    const RifleMoment& m = p.rifle[i];
                    const float by = static_cast<float>(std::fabs(m.t - (rifle[i].at + rifle[i].frames / hz)) * hz);
                    rifleWorst = std::max(rifleWorst, by);
                    if (m.what != rifle[i].what || m.side != rifle[i].side || by > 2.01f)
                        Say(rifleOff, "%s'%c' by %d at %.3f s, '%c' by %d due at %.3f", where, m.what, m.side, m.t, rifle[i].what, rifle[i].side, rifle[i].at);
                }
                if (!p.held.empty())
                    Say(holds, "%s%s", where, p.held.c_str());
                if (!p.missed.empty())
                    Say(holds, "%s%s", where, p.missed.c_str());
                home = home && p.endHolder == Holder::kHeld && p.endTrigger == R;
                // The rest.
                usedRight = usedRight && p.used == freetest::Grenades(test);
                used = p.used;
                dud = std::min(dud, p.clearOfDud);
                if (!p.squeezes.empty())
                    Say(squeezes, "%s%s", where, p.squeezes.c_str());
                presses += p.presses;
                if (!p.badly.empty())
                    Say(places, "%s%s", where, p.badly.c_str());
                made += p.places;
                if (p.fastest > fastest)
                    fastest = p.fastest, fastestAt = p.fastestAt;
                turned = std::max(turned, p.turned);
                if (p.past > past)
                    past = p.past, pastAt = p.pastAt;
                widest = std::max(widest, p.widest), nearest = std::min(nearest, p.nearest), farthest = std::max(farthest, p.farthest);
                hookedOff = std::max(hookedOff, p.hookedOff), pulledOff = std::max(pulledOff, p.pulledOff);
            }
    const bool rings = test == 16 || test == 17;
    const bool right = off.empty() && rifleOff.empty() && holds.empty() && squeezes.empty() && places.empty() && fastest < 3.2f && turned < 12.0f;
    if (lookDown != 0.0f && until > kChestShot) {
        std::snprintf(id, sizeof(id), "w%d", test);
        std::snprintf(what, sizeof(what),
                      "test %d looking %.0f degrees down (weapon.txt \"standin 1 %.0f\": the fall in the picture), its first %.1f s: every take, pull, throw and the drop each within 2 "
                      "frames, the rifle's too, every press where nothing else takes it, every place made, no jump; the M67 in view of both eyes from the hand that lets it fall to the "
                      "ground",
                      test, -lookDown, lookDown, until);
        Report(id, what, right && fall > 0.0f && fall < 47.0f && want.size() == WantOf(test).size(),
               "%d runs, at most %.1f frames off; the M67 let fall at most %.0f degrees off either eye's middle; dropped at %.3f m/s%s%s%s%s%s%s%s%s%s%s", runs, worst, fall, dropSpeed,
               off.empty() ? "" : "; OFF: ", off.c_str(), rifleOff.empty() ? "" : "; RIFLE: ", rifleOff.c_str(), holds.empty() ? "" : "; HELD: ", holds.c_str(),
               squeezes.empty() ? "" : "; NOT: ", squeezes.c_str(), places.empty() ? "" : "; PLACES: ", places.c_str());
        return;
    }
    if (lookDown != 0.0f) {
        std::snprintf(id, sizeof(id), "v%d", test);
        std::snprintf(what, sizeof(what),
                      "test %d looking %.0f degrees down (weapon.txt \"standin 1 %.0f\": the hand at the chest in the picture), its first %.2f s: taken, put back, taken again, "
                      "each within 2 frames, its pin never in the teeth; the rifle's too, every press where nothing else takes it, every place made, no jump; the M67 in view as it's "
                      "taken and as it's put back",
                      test, -lookDown, lookDown, until);
        // (The picture's edge is 49.8 degrees from its middle, "forceheadless 1".)
        Report(id, what, right && chestBest < 42.0f && want.size() == 3,
               "%d runs, at most %.1f frames off; the M67 at the chest at most %.0f degrees off the middle of the eye that sees it best (%.0f the other's), %.0f cm from it; at most %.2f m/s "
               "and %.1f rad/s%s%s%s%s%s%s%s%s%s%s", runs,
               worst, chestBest, chest, chestFar * 100.0f, fastest, turned, off.empty() ? "" : "; OFF: ", off.c_str(), rifleOff.empty() ? "" : "; RIFLE: ", rifleOff.c_str(),
               holds.empty() ? "" : "; HELD: ", holds.c_str(), squeezes.empty() ? "" : "; NOT: ", squeezes.c_str(), places.empty() ? "" : "; PLACES: ", places.c_str());
        return;
    }
    std::snprintf(id, sizeof(id), "a%d", test);
    std::snprintf(what, sizeof(what),
                  rings ? "test %d, the %s hand's: taken at the left chest, put back there with the pin in, taken again, the pin hooked and pulled by the other hand's finger, "
                          "thrown; taken, the pin pulled, dropped: in order, each within 2 frames of its time, nothing refused"
                        : "test %d, the %s hand's with the rifle in the other: taken at the left chest, the pin bitten, yanked out, thrown: in order, each within 2 frames "
                          "of its time, nothing refused",
                  test, hand);
    std::string times;
    for (const Want& w : want)
        Say(times, "%.2f %s", w.at, Name(w.event));
    Report(id, what, off.empty(), "%d runs, at most %.1f frames off; due: %s%s%s", runs, worst, times.c_str(), off.empty() ? "" : "; OFF: ", off.c_str());
    std::snprintf(id, sizeof(id), "b%d", test);
    static const char* const kRifle[4] = {
        "the rifle in the right hand till it lets go of it at 5.5 s (it falls), taken up by the right at 25.5, in the hand 0.12 s later",
        "let go of by the right at 0.5 s (it falls), taken up by the right at 25.5, in the hand 0.12 s later",
        "the rifle in the right hand by its pistol grip from the first frame to the last",
        "the rifle held by the left on its front alone from the right's let-go at 1.5 s till the right takes its grip back at 8.5, in the hand 0.12 s later"};
    std::snprintf(what, sizeof(what), "test %d: %s: each within 2 frames, nobody else's meanwhile, nothing missed; in the right hand by its pistol grip at the end", test,
                  kRifle[test - 16]);
    Report(id, what, rifleOff.empty() && holds.empty() && home, "at most %.1f frames off%s%s%s%s", rifleWorst, rifleOff.empty() ? "" : "; OFF: ", rifleOff.c_str(),
           holds.empty() ? "" : "; HELD: ", holds.c_str());
    std::snprintf(id, sizeof(id), "c%d", test);
    std::snprintf(what, sizeof(what),
                  rings ? "test %d: the throw at the round's 2.5 m/s along its way, the drop still; %d of the grenades carried; the next taken more than a second after the dud's "
                          "put back"
                        : "test %d: the throw at the round's 2.5 m/s along its way; %d of the grenades carried",
                  test, freetest::Grenades(test));
    Report(id, what,
           slowest > 2.45f && quickest < 2.55f && wayOff < 1.0f && usedRight && (!rings || (dropSpeed < 0.05f && dud > 1.0f && dud < 1e8f)),
           "thrown at %.2f to %.2f m/s, at most %.2f degrees off its way; dropped at %.3f; %d used; the take %.2f s after the dud's", slowest, quickest, wayOff, dropSpeed, used,
           dud < 1e8f ? dud : -1.0f);
    std::snprintf(id, sizeof(id), "d%d", test);
    std::snprintf(what, sizeof(what),
                  "test %d: every squeeze and every trigger pulled where nothing else takes it: the grenades' inside the left chest and nowhere else (no holster, the belly, the "
                  "knife's rib cage, the rifle's magazine, its charging handle), the chest the hand's a frame before (no prompt's); a trigger at the ring only; the rifle let go of at "
                  "no holster",
                  test);
    Report(id, what, squeezes.empty() && presses >= runs * (rings ? 5 : test == 19 ? 2 : 1), "%d presses%s%s", presses, squeezes.empty() ? "" : "; NOT: ", squeezes.c_str());
    std::snprintf(id, sizeof(id), "e%d", test);
    std::snprintf(what, sizeof(what), "test %d: every place made and finite; no hand jumps: none faster than 3.2 m/s or 12 rad/s", test);
    Report(id, what, places.empty() && made > 1000 && fastest < 3.2f && turned < 12.0f, "%d places; at most %.2f m/s (at %.2f s) and %.1f rad/s%s%s", made, fastest, fastestAt, turned,
           places.empty() ? "" : "; NOT: ", places.c_str());
    if (rings) {
        std::snprintf(id, sizeof(id), "f%d", test);
        std::snprintf(what, sizeof(what),
                      "test %d: hooked with the hands' grip points %.1f to %.1f cm from the grenade (past pinReach's 12 with the owner's line-up: by the finger); once there the "
                      "finger drawn in the ring drawn, and the ring going with it as it's pulled",
                      test, handsLeast * 100.0f, handsMost * 100.0f);
        Report(id, what, hookedOff < 0.002f && pulledOff < 0.002f && handsMost > 0.12f, "%.2f mm off in the fuze, %.2f mm on its way out", hookedOff * 1000.0f, pulledOff * 1000.0f);
    }
    std::snprintf(id, sizeof(id), "g%d", test);
    std::snprintf(what, sizeof(what),
                  rings ? "test %d: the M67 held before the eyes, the ring shown on the finger, the M67 as it's thrown and as it's dropped: in view of both eyes, 25 to 50 cm off"
                        : "test %d: the M67 held beside the rifle and as it's thrown: in view of both eyes, 25 to 50 cm off",
                  test);
    Report(id, what, widest < 40.0f && nearest > 0.25f && farthest < 0.50f && widest > 0.0f, "at most %.0f degrees off either eye's middle; %.0f to %.0f cm from it", widest,
           nearest * 100.0f, farthest * 100.0f);
    std::snprintf(id, sizeof(id), "r%d", test);
    std::snprintf(what, sizeof(what),
                  "test %d: the round's hands where the mod's arm reaches (armik.h's bones, from the shoulder as hands.cpp has it): the wrist 5 cm past it at most, the sleeve on", test);
    Report(id, what, past < 0.05f && past > -0.3f, "at most %.1f cm past it (at %.2f s)", past * 100.0f, pastAt);
}

void RowOnce() {
    bool ok = true;
    for (int test = 16; test <= 19; ++test) {
        const float end = freetest::kRound[test];
        freetest::Step a[2], b[2], before[2];
        freetest::At(test, freetest::Into(test, end), a);
        freetest::At(test, freetest::Into(test, end + 40.0f), b);
        freetest::At(test, -0.01f, before);
        ok = ok && freetest::Once(test) && freetest::Into(test, end + 40.0f) == end && freetest::Into(test, 1.25f) == 1.25f && a[R].where == b[R].where &&
             a[R].squeeze == 1.0f && b[R].squeeze == 1.0f && a[L].where == Where::kNone && b[L].where == Where::kNone && before[L].where == Where::kNone &&
             before[R].where == Where::kNone;
    }
    bool others = true;
    for (int test = 1; test <= 15; ++test)
        others = others && !freetest::Once(test) && freetest::Grenades(test) == 0 &&
                 std::fabs(freetest::Into(test, freetest::kRound[test] * 2.0f + 0.5f) - 0.5f) < 1e-3f;
    Report("h1", "tests 16 to 19 once each (they throw the player's own grenades): nothing before one, at its end its last step kept, the rifle in the right hand, the left "
                 "let go of; tests 1 to 15 over and over, no grenades",
           ok && others, "%d %d", ok, others);
}

// Each round whole, with and without "live"; then cut short (Play's cut) every 0.1 s from its pin's out to its let-go.
void RowDuds() {
    int lets = 0, duds = 0, live = 0, liveDuds = 0, cuts = 0, own = 0, ownDuds = 0;
    for (int test = 16; test <= 19; ++test) {
        const Played whole = Play(test, 1, grenaderows::kDima, 72.0f, 10.0f, 0.0f), real = Play(test, 1, grenaderows::kDima, 72.0f, 10.0f, 0.0f, -1.0f, true);
        lets += whole.lets, duds += whole.duds, live += real.lets, liveDuds += real.duds;
        double out = 0.0;
        for (const Want& w : WantOf(test)) {
            if (w.event == Event::kPinPulled)
                out = w.at;
            if (w.event != Event::kThrown && w.event != Event::kDropped)
                continue;
            for (double cut = out + 0.1; cut < w.at; cut += 0.1) {
                const Played p = Play(test, 1, grenaderows::kDima, 72.0f, 10.0f, static_cast<float>(cut + 0.1), static_cast<float>(cut));
                ++cuts, own += p.ownLets, ownDuds += p.ownDuds;
            }
        }
    }
    Report("l1", "a round's M67 never goes off without freehands.txt's \"live\", whoever lets go of it: every one of the rounds' own a dud; and each round cut short every 0.1 s its pin "
                 "is out (the round off, a real controller woken there: the hand the player's own, seen and read, its grip open): let go of, and a dud; with \"live\" none of the rounds' "
                 "own is",
           lets == 6 && duds == 6 && live == 6 && liveDuds == 0 && cuts > 100 && own == cuts && ownDuds == cuts,
           "%d let go of, %d duds; live: %d, %d duds; cut %d times: %d let go of by the player's own hand, %d duds", lets, duds, live, liveDuds, cuts, own, ownDuds);
}

// ---- The pictures: depth3d.cpp's burst, one Present after another (its own lines: row s1) ----
struct Pictures {
    bool made = false, go = false;
    int frames = 0, every = 1, after = 0, wait = 0, taken = 0;
    std::vector<int> hands;       // each picture's: the Present its hands were placed at
    std::vector<int> writtenAt;   // the Presents a burst's pictures were written at
    void Arm(int f, int n, int a) { wait = 0, after = a, every = n, frames = f; }
    void Start() { go = frames > 0; }
    bool Taking() const { return frames > 0 && go; }
    // Present k's step, after its hands were placed: the picture the game drew before it, whose hands are Present k - 1's.
    void Step(int k) {
        if (!frames)
            return;
        made = true;
        if (const int a = taken ? 0 : after; a > 0)
            wait = a, after = 0;
        if (!burstcount::Takes(go, every, wait))
            return;
        hands.push_back(k - 1);
        if (++taken >= frames)
            frames = 0, go = made = false, taken = 0, writtenAt.push_back(k);
    }
};
// The file's burst line as it's read at a frame: freehands.txt written again at each.
struct Line {
    int frame;
    bool asked;
    float at;
    int every;
};
// A round's Presents with those lines: the pictures taken, and each frame's s into the round (from 1).
Pictures Film(int test, float hz, const std::vector<Line>& lines, std::vector<float>& into) {
    Pictures p;
    freetest::Burst burst;
    float clock = 0.0f, was = -1.0f;
    unsigned reads = 0;
    Line now{0, false, 0.0f, 1};
    into.assign(1, -1.0f);
    const int frames = static_cast<int>(freetest::kRound[test] * hz) + 40;
    for (int k = 1; k <= frames; ++k) {
        for (const Line& l : lines)
            if (l.frame == k)
                now = l, ++reads;
        clock += 1.0f / hz;
        const float t = freetest::Into(test, clock);
        into.push_back(t);
        const freetest::Burst::Out o = burst.Step(reads, now.asked, now.at, t, t >= was ? was : -1.0f, p.Taking());
        if (o.arm)
            p.Arm(16, now.every, 1);
        if (o.start)
            p.Start();
        was = t;
        p.Step(k);
    }
    return p;
}
void RowsPictures() {
    {
        int asked = 0, right = 0;
        std::string off;
        for (const float hz : kRates)
            for (const int test : {16, 17, 18, 19})
                for (const float at : {0.0f, 1.9f, 4.55f, 5.45f, 6.65f, 7.2f, 10.15f, 10.17f, 22.45f})
                    for (const int every : {1, 2, 3, 5}) {
                        if (at + 16.0f * static_cast<float>(every) / hz >= freetest::kRound[test])
                            continue;
                        ++asked;
                        std::vector<float> into;
                        const Pictures p = Film(test, hz, {{1, true, at, every}}, into);
                        int due = 1;
                        while (due < static_cast<int>(into.size()) && into[static_cast<size_t>(due)] < at)
                            ++due;
                        bool ok = p.hands.size() == 16;
                        for (size_t i = 0; ok && i < 16; ++i)
                            ok = p.hands[i] == due + static_cast<int>(i) * every;
                        right += ok;
                        if (!ok)
                            Say(off, "test %d at %.0f Hz, burst %.2f %d: %d pictures, the first with frame %d's hands, %d due", test, hz, at, every,
                                static_cast<int>(p.hands.size()), p.hands.empty() ? -1 : p.hands[0], due);
                    }
        Report("p1", "\"burst s n\" in the file as the round begins: 16 pictures, the first the one with the hands of the round's first frame at s or past it, each next n frames "
                     "on, whatever the rate",
               asked > 300 && right == asked, "%d of %d%s%s", right, asked, off.empty() ? "" : "; ", off.c_str());
    }
    {
        // Read in the very frame it asks for (its textures made in that Present), and read twice before it (armed again, its textures made already).
        bool same = true, twice = true;
        for (const float hz : kRates) {
            const int due = static_cast<int>(std::ceil(10.17f * hz - 1e-3f));
            std::vector<float> into;
            Film(16, hz, {}, into);
            int first = 1;
            while (into[static_cast<size_t>(first)] < 10.17f)
                ++first;
            const Pictures now = Film(16, hz, {{1, false, 0.0f, 1}, {first, true, 10.17f, 2}}, into);
            same = same && now.hands.size() == 16 && now.hands[0] == first && now.hands[1] == first + 2 && std::abs(first - due) <= 1;
            const Pictures again = Film(16, hz, {{1, true, 10.17f, 1}, {200, true, 10.17f, 3}}, into);
            twice = twice && again.hands.size() == 16 && again.hands[0] == first && again.hands[1] == first + 3;
        }
        Report("p2", "the line read in the very frame it asks for: that frame's picture all the same; read twice before it: still that frame's (armed a second time before its start, "
                     "its wait was kept back till the next textures: the first picture came a frame early)",
               same && twice, "%d %d", same, twice);
    }
    {
        // Two bursts in one round: the second written while the first is being taken waits for it; a time past already takes none in a round that runs once.
        std::vector<float> into;
        const Pictures two = Film(16, 72.0f, {{1, true, 7.2f, 4}, {560, true, 10.15f, 3}}, into);
        int second = 1;
        while (into[static_cast<size_t>(second)] < 10.15f)
            ++second;
        const bool both = two.hands.size() == 32 && two.hands[16] == second && two.hands[31] == second + 45 && two.writtenAt.size() == 2 && two.writtenAt[0] > 560;
        const Pictures late = Film(18, 72.0f, {{1, false, 0.0f, 1}, {400, true, 2.0f, 1}}, into);
        const Pictures none = Film(18, 72.0f, {{1, false, 0.0f, 1}}, into);
        Report("p3", "a second burst written while the first is being taken: the first whole, then the second at its own time; a time past already in a round that runs once, "
                     "or no burst asked: no picture",
               both && late.hands.empty() && none.hands.empty(), "%d pictures, the second's from frame %d (%d due), its first written at %d; %d and %d", static_cast<int>(two.hands.size()),
               two.hands.size() > 16 ? two.hands[16] : -1, second, two.writtenAt.empty() ? -1 : two.writtenAt[0], static_cast<int>(late.hands.size()),
               static_cast<int>(none.hands.size()));
    }
    {
        // What a burst must outlast: writing the pictures stops the game for a second, which puts the throw's key, its data and its count off if it comes
        // while they're under way. The game's data goes back 0.69 s after the let-go at the latest: the runbook's own bursts.
        const struct {
            int test;
            float at;
            int every;
            double letGo;
        } kThrows[] = {{16, 10.15f, 4, 10.215}, {17, 10.15f, 4, 10.215}, {16, 22.45f, 4, 22.515}, {17, 22.45f, 4, 22.515}, {18, 5.45f, 4, 5.515}, {19, 6.65f, 4, 6.715}};
        float least = 1e9f;
        bool ends = true;
        for (const auto& b : kThrows) {
            std::vector<float> into;
            const Pictures p = Film(b.test, 72.0f, {{1, true, b.at, b.every}}, into);
            ends = ends && p.hands.size() == 16;
            if (p.hands.size() == 16)
                least = std::min(least, static_cast<float>(into[static_cast<size_t>(p.hands[15])] - b.letGo));
        }
        Report("p4", "a burst of a throw, one picture every 4 frames from 0.05 s before the grip opens: its last picture after the game's data is back (0.69 s after the let-go at the "
                     "latest, 2026-12-16), so writing them stops nothing of the throw",
               ends && least > 0.69f, "the last %.2f s after the let-go at the least", least);
    }
}

// ---- The sources ----
std::string ReadText(const std::string& path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") != 0 || !f)
        return text;
    char b[65536];
    size_t n = 0;
    while ((n = std::fread(b, 1, sizeof(b), f)) > 0)
        text.append(b, n);
    std::fclose(f);
    return text;
}
std::string Squash(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    for (const char c : s)
        if (c != ' ' && c != '\t' && c != '\r' && c != '\n')
            out += c;
    return out;
}
// The function's body from its first line: to the first line that is "}" alone.
std::string BodyOf(const std::string& code, const char* first) {
    const size_t at = code.find(first);
    if (at == std::string::npos)
        return {};
    const size_t end = code.find("\n}", at);
    return end == std::string::npos ? std::string() : Squash(code.substr(at, end - at));
}
void RowSources() {
    char exe[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string tree = exe;
    for (int up = 0; up < 2; ++up)
        tree.resize(tree.find_last_of("\\/") == std::string::npos ? 0 : tree.find_last_of("\\/"));
    const std::string hands = ReadText(tree + "\\src\\hands.cpp"), depth = ReadText(tree + "\\src\\depth3d.cpp"), run = ReadText(tree + "\\src\\xr_runtime.cpp"),
                      mine = ReadText(tree + "\\src\\grenades.cpp"), words = ReadText(tree + "\\src\\freetune.cpp");
    if (hands.empty() || depth.empty() || run.empty() || mine.empty() || words.empty()) {
        Report("s1", "the sources read (the tree this program was built from)", false, "%s", tree.c_str());
        return;
    }
    const auto has = [](const std::string& body, const char* code) { return !body.empty() && body.find(Squash(code)) != std::string::npos; };
    const std::string step = BodyOf(depth, "void BurstStep("), arm = BodyOf(depth, "void BurstArm("), round = BodyOf(hands, "void RoundBurst("), all = Squash(hands),
                      test = BodyOf(hands, "void RunFreeTest("), game = Squash(mine);
    const size_t placed = run.find("hands::Update(head);"), saved = run.find("depth3d::SaveIfAsked(g_device, back, L\"eye_both.bmp\");");
    const struct {
        const char* what;
        bool ok;
    } lines[] = {
        {"the hands placed before the pictures' step of the same Present", placed != std::string::npos && saved != std::string::npos && placed < saved},
        {"depth3d.cpp's step: the wait set at the step after the arming, then burstcount::Takes, then the copy",
         has(step, "if (const int after = g_burstTaken ? 0 : g_burstAfter.exchange(0); after > 0) {\ng_burstWait = after;") &&
             has(step, "if (!g_burstMade || !burstcount::Takes(g_burstGo.load(), g_burstEvery.load(), g_burstWait))\nreturn;") &&
             step.find("Takes(") < step.find("CopyResource(") && has(arm, "g_burstWait = 0;") && has(arm, "g_burstAfter = std::clamp(after, 0, 72 * 20);")},
        {"the round's burst by freetest::Burst, 16 pictures, one Present's wait",
         has(round, "s_burst.Step(freetune::Reads(), asked, at, into, was, depth3d::BurstTaking());") && has(round, "depth3d::BurstArm(16, every, 1);") &&
             has(round, "if (now.start) {\ndepth3d::BurstStart();")},
        {"the round's hands placed after its burst's frame is judged, by the same s into the round",
         has(test, "const float into = freetest::Into(test, s_clock);\nRoundBurst(test, into, into >= s_into ? s_into : -1.0f);") && has(test, "freetest::At(test, into, steps);")},
        {"a round's throw a dud unless freehands.txt says live, and only a round's", has(all, "g.dud = g_test[s].on && !freetune::Live();") && has(game, "d.dud = h.dud;") &&
                                                                                        has(game, "ThrowFromHand(r, r.event == Event::kThrown, r.dud, h.sensed ? h.spin : nullptr);")},
        {"freehands.txt's \"live 0\" no live one", has(Squash(words), "v.live = sscanf_s(line + 4, \"%d\", &n) != 1 || n != 0;")},
    };
    std::string missing;
    int right = 0;
    for (const auto& l : lines) {
        right += l.ok;
        if (!l.ok)
            Say(missing, "%s", l.what);
    }
    Report("s1", "read from src: the hands placed before the pictures' step, the burst's count and wait as p1-p4 run them, the round's frame judged once, the dud's word",
           missing.empty(), "%d of %d%s%s", right, static_cast<int>(std::size(lines)), missing.empty() ? "" : "; missing: ", missing.c_str());
}

// ---- The meshes ----
// The pin hand's fingers as hands.cpp poses them hooked. grip: how far that hand's own grip is squeezed (a player's may be wide open); its other fingers by
// grenaderows.h's PinHandCurl.
void PinHandFingers(float grip, float bones[handpose::kBones][12]) {
    float hook[handpose::kBones][12];
    handpose::Fingers f;
    f.curl[0] = 1.0f, f.curl[1] = f.curl[2] = f.curl[3] = grenaderows::PinHandCurl(grip, 1.0f), f.spread = 0.7f, f.slim = 1.0f;
    handpose::Pose(f, 1.0f, bones);
    handpose::PoseJoints(grenaderows::kPinHand, 1.0f, hook, 1.0f);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == 1)
            std::memcpy(bones[b], hook[b], sizeof(hook[b]));
}
// The pin hand at the ring as freeplaces puts it there, along m out: the deepest of either hand in the other, of the pin hand in the M67, and of it in the
// ring and its pin (in the fuze, the finger where freeplaces has it; out, the ring on the index).
float DeepestAt(const grenadefit::M67& m, const grenadefit::Hand hands[2], int skin, int holder, float along, float grip, std::string& said) {
    const int pin = 1 - holder;
    const freetest::round16::PinAt& there = freetest::round16::kPinAt[pin][skin];
    float glove[2][12], m67[12], back[12], shift[3];
    Identity(glove[holder]);
    pinhand::Held(glove[holder], holder, true, m67);
    for (int i = 0; i < 3; ++i)
        shift[i] = there.shift[i] + grenaderows::kMesh.pinAxis[i] * along;
    if (!pinhand::GloveAtRing(m67, pin, skin, there.turn, shift, glove[pin]) || !grenadedraw::Invert(m67, back))
        return 1e9f;
    float bones[2][handpose::kBones][12];
    handpose::PoseJoints(grenaderows::kFingers[grenaderows::GripOf(holder, true)][skin], 1.0f, bones[holder], 1.0f);
    PinHandFingers(grip, bones[pin]);
    grenadefit::Posed posed[2];
    for (int s = 0; s < 2; ++s) {  // (everything in the M67's mesh space; the right's bind space is the left's layout with x the other way)
        float place[12];
        std::memcpy(place, glove[s], sizeof(place));
        if (s == R)
            place[0] = -place[0], place[4] = -place[4], place[8] = -place[8];
        grenadedraw::Compose(back, place, place);
        grenadefit::PoseHand(hands[s], bones[s], place, posed[s]);
    }
    grenadefit::Measured in[4];
    grenadefit::Measure(posed[pin], posed[holder].all, posed[holder].bare, 0.0015f, in[0]);
    grenadefit::Measure(posed[holder], posed[pin].all, posed[pin].bare, 0.0015f, in[1]);
    grenadefit::Measure(posed[pin], m.body, m.bodyBare, 0.0015f, in[2]);
    if (along == 0.0f) {
        grenadefit::Surface pulled, bare;
        grenadefit::PulledSurface(m, grenaderows::kRingRest, pulled);
        grenadefit::Exposed(pulled, bare);
        grenadefit::Measure(posed[pin], pulled, bare, 0.0007f, in[3]);
    } else {
        grenadefit::RingCheck c;
        grenadefit::CheckRing(m, hands[pin], grenaderows::kRingOnIndex[pin][skin], bones[pin], grenaderows::kRingRest, 0.0007f, c);
        in[3] = c.pulled;
    }
    float most = 0.0f;
    static const char* const kIn[4] = {"the holding hand", "the pin hand", "the M67", "the ring and its pin"};
    for (int k = 0; k < 4; ++k)
        for (int s = 0; s < grenadefit::kSets; ++s)
            if (s != grenadefit::kCuff && in[k].Most(s) > most)
                most = in[k].Most(s), said = std::string(grenadefit::kSetName[s]) + " in " + kIn[k];
    return most;
}
// How deep the bare skin of a hand's fingers goes into its own glove (Dima's: cut off at the fingers' middle), beyond what it does as the hand is made: the
// middle part of the finger folded furthest, and its end (mm). The skin by the glove's hem goes a little way in on any bent finger and is hidden there;
// folded on into the palm, all that's left to see of a finger is a jagged stub.
void FoldedIn(const grenadefit::Hand& h, const float (*bones)[12], float most[2]) {
    struct Point {
        size_t corner[3];
        const float* weight;
        int part;
    };
    static const float kOn[7][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.5f, 0.5f, 0}, {0, 0.5f, 0.5f}, {0.5f, 0, 0.5f}, {0.334f, 0.333f, 0.333f}};
    grenadefit::Hand glove;
    glove.name = h.name, glove.side = h.side, glove.v = h.v;
    std::vector<Point> points;
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        const int* const c = &h.tris[t];
        const int set = h.triSet[t / 3], part = set == grenadefit::kCuff || set < 1 ? 0 : (set - 1) % 4;
        if (!h.bareSkin[static_cast<size_t>(c[0])])
            glove.tris.insert(glove.tris.end(), c, c + 3);
        else if (part >= 2)
            for (const auto& w : kOn)
                points.push_back({{static_cast<size_t>(c[0]), static_cast<size_t>(c[1]), static_cast<size_t>(c[2])}, w, part - 2});
    }
    grenadefit::detail::Finish(glove);
    float still[handpose::kBones][12], same[12];
    for (auto& b : still)
        Identity(b);
    Identity(same);
    std::vector<float> deep[2];
    for (int k = 0; k < 2; ++k) {
        grenadefit::Posed posed;
        grenadefit::PoseHand(glove, k ? bones : still, same, posed);
        deep[k].assign(points.size(), 0.0f);
        grenadefit::ParallelFor(points.size(), [&](size_t i) {
            float at[3] = {};
            for (int c = 0; c < 3; ++c) {
                float p[3];
                grenadefit::PoseVertex(h.v[points[i].corner[c]], k ? bones : still, p);
                for (int j = 0; j < 3; ++j)
                    at[j] += points[i].weight[c] * p[j];
            }
            int tri = -1;
            if (posed.all.Winding(at) > 0.5)
                deep[k][i] = posed.all.Nearest(at, 0.05f, &tri) * 1000.0f;
        });
    }
    most[0] = most[1] = 0.0f;
    for (size_t i = 0; i < points.size(); ++i)
        if (deep[0][i] < 0.3f)
            most[points[i].part] = std::max(most[points[i].part], deep[1][i]);
}
void RowsMeshes(const char* argv0) {
    const std::string dir = grenadefit::BuildFolder(argv0);
    grenadefit::M67 m;
    grenadefit::Hand hands[2][2];
    const bool haveM67 = grenadefit::LoadM67(dir + "\\m67", m);
    bool have[2] = {true, true};
    for (int s = 0; haveM67 && s < 2; ++s) {
        have[0] = grenadefit::LoadMarine(dir, s, hands[0][s]) && have[0];
        have[1] = grenadefit::LoadDima(dir + "\\gamemesh\\arms1p_rus_mesh", s, hands[1][s]) && have[1];
    }
    if (!haveM67 || !have[0] || !have[1]) {
        for (const char* id : {"m16", "m17", "m18"})
            Skip(id, haveM67 ? "the hands' meshes not here (build\\mesh_13755_15051_*, build\\gamemesh\\arms1p_rus_mesh)" : "the M67's mesh not here (build\\m67)");
        return;
    }
    for (const int test : {16, 17}) {
        const int holder = test == 16 ? L : R;
        float most[2] = {};
        std::string where[2] = {"nothing", "nothing"};
        for (int skin = 0; skin < 2; ++skin)
            for (const float along : {0.0f, 0.025f, 0.06f})
                for (const float grip : {0.0f, 0.85f, 1.0f}) {  // (a player's open one, the round's 0.45 the same by the rule; squeezed; a fist)
                    std::string said = "nothing";
                    const float d = DeepestAt(m, hands[skin], skin, holder, along, grip, said);
                    if (d > most[skin])
                        most[skin] = d, where[skin] = said;
                }
        char id[8], what[400];
        std::snprintf(id, sizeof(id), "m%d", test);
        std::snprintf(what, sizeof(what),
                      "test %d: the %s finger in the ring of the M67 in the %s hand, in the fuze, half out and just pulled, that hand's grip wide open, squeezed or a fist, "
                      "measured on the meshes: nothing more than 1.5 mm in another nor in the ring and its pin",
                      test, holder == L ? "right" : "left", holder == L ? "left" : "right");
        Report(id, what, most[1] <= 1.5f && most[0] <= 1.5f, "Dima's %.2f mm (%s); the Marines' gloves %.2f mm (%s)", most[1], where[1].c_str(), most[0], where[0].c_str());
    }
    float folded[2][2];
    for (int s = 0; s < 2; ++s) {
        float bones[handpose::kBones][12];
        PinHandFingers(0.0f, bones);
        FoldedIn(hands[1][s], bones, folded[s]);
    }
    Report("m18", "the hand with its finger in the ring, its grip let go, Dima's, measured on the meshes: its other fingers not folded into its own palm (4.5 mm of a middle part's bare "
                  "skin in the glove, 2 of an end's, at most; half closed the index's own end is 2.5 in the middle finger's)",
           std::max(folded[L][0], folded[R][0]) <= 4.5f && std::max(folded[L][1], folded[R][1]) <= 2.0f, "the left %.1f and %.1f mm, the right %.1f and %.1f", folded[L][0], folded[L][1], folded[R][0],
           folded[R][1]);
}

}  // namespace

int main(int, char** argv) {
    for (int test = 16; test <= 19; ++test)
        RowsRound(test);
    for (int test = 16; test <= 17; ++test)
        RowsRound(test, -55.0f, kChestShot);
    for (int test = 16; test <= 17; ++test)
        RowsRound(test, -40.0f, kFallShot);
    RowOnce();
    RowDuds();
    RowsPictures();
    RowSources();
    RowsMeshes(argv[0]);
    std::printf("%d of %d checks failed%s\n", g_failed, g_counted, g_skipped ? " (some skipped)" : "");
    return g_failed;
}
