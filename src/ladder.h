#pragma once
// Ladders climbed hand over hand, or with the stick (weapon.txt "ladderhands 0/1", on with no line since its check in the game: docs/research/ladders.md).
//
// The owner's wish: "make it both. Like I do like the ladders hand over hand, but in case people don't want to do that and you just want to like click
// the analog stick forward to climb up, that's fine too."
//
// The game's own ladder (bf3.exe 1.6.0.0, read in build\bf3_mem.exe 2026-12-21; every offset the same in the update of 2026-12-10, whose routines are
// the old ones moved whole). The soldier's CharacterPhysicsEntity (poseread.h's physics) keeps its character context at +0x64, whose +0x10 is the
// character's state (CharacterStateType: 0 OnGround, 1 Jumping, 2 InAir, 3 Climbing, 4 Falling, ...; the getter 0x00587420 -> 0x015FC4D0) and +0xE4 the
// physics it belongs to. In the Climbing state (its update 0x0060AF50) the context has:
//   +0xA0 the ladder's foot (world), +0xB0 the way it faces, +0xC0 its height (m), +0xC8 how far up the soldier is (0-1 of the height, each tick),
//   +0xCC the phase (0 just on, 1 climbing, 2 climbing off at the top, 3 another transition, 4 getting on from the top), +0xD0 a byte: got on from the
//   top. In the physics: +0x15C the look's pitch the climb goes by (radians, up positive), +0x160 the forward throttle it took, and at [+0x118]+0 what
//   stands under the soldier (2: the ground).
// What it does with the throttle: the soldier goes along the ladder at throttle x 1.32 m/s, forward up, but DOWN with the look below -35 degrees (then
// back is up), and down too with +0xD0 set (got on from the top) till the throttle was at rest or back once. Throttle back on the ground leaves the
// ladder; near the top it climbs off by itself; no throttle stays on. In VR the stick is turned by the head's angle from the game's facing and the look
// is the gun hand's (or the head's), so the same push climbed, stopped or went back down as the head and the hand turned. Here, on a ladder:
//   - the stick: forward is up and back is down, whatever way the head looks and the gun points, the head walking nothing (Throttle, below). Got on from
//     the top with the stick held forward, forward stays down till it's let go, as the game has it (the game forgets that by itself once the look has
//     gone below -35 degrees: this doesn't). At the ladder's foot with the look below -35 degrees nothing climbs (forward is down there and back steps
//     off), so the look written to the game is kept above -30 degrees on a ladder (HeldLook): the head and the gun as drawn go where they like.
//   - the hands: a squeeze of an empty hand held out from the body takes a rung; pulled down the soldier goes up, pushed up he goes down, as far as the
//     hand went, never faster than the game climbs. The last hand to squeeze leads; both let go, he stays where he is. The stick the same way adds its own,
//     the other way it wins (laddermix.h).
//     All of it through the game's own throttle: nothing of the game's is written.
//     A squeeze in a holster's place, at the head, on the gun the other hand holds or turned away from the ladder is no rung's.
//   - the gun: let go of on a ladder it goes to its holster (never falls), and is back in the hand that had its pistol grip once the ladder is left and
//     that hand has opened (a hand still squeezed from its last rung would drop it as it opened) and holds nothing else.
//
// Pure, header only (tools/laddertest.cpp); src/ladder.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "laddermix.h"
#include "laddertop.h"
#include "weaponwords.h"

namespace ladder {

constexpr bool kOnByDefault = true;  // weapon.txt "ladderhands" with no line

// weapon.txt's "ladderhands 0/1" ("ladderhands" alone: 1). True when the line is this word's.
inline bool ReadWord(const char* line, bool& on) {
    const char* at = weaponwords::WordAt(line, "ladderhands");
    if (!at)
        return false;
    int v = 1;
    if (sscanf_s(at + 11, "%d", &v) != 1)
        v = 1;
    on = v != 0;
    return true;
}

// ---------------------------------------------------------- the game's ladder, read ----------------------------------------------------------

constexpr uint32_t kContext = 0x64;       // CharacterPhysicsEntity -> its character context
constexpr uint32_t kSupport = 0x118;      // ... -> what stands under it (+0: 2 the ground)
constexpr uint32_t kInput = 0x15C;        // ... the look's pitch, the throttle, the strafe (three floats)
constexpr uint32_t kStates = 0x08;        // the context: the state before, its states' manager, the state now
constexpr uint32_t kLadder = 0xA0;        // ... the climb's own, 0xA0 to 0xD4
constexpr uint32_t kOwner = 0xE4;         // ... the physics it belongs to
constexpr int kClimbing = 3, kStateCount = 9;
constexpr int kGround = 2;                // the support: on the ground
enum Phase : int { kStart = 0, kClimb = 1, kOffAtTop = 2, kOther = 3, kOnFromTop = 4 };
constexpr float kSpeed = 1.32f;           // m/s at a whole throttle (the SP soldier's Climbing pose)
constexpr float kDownPitch = -0.6109f;    // the look below this (35 degrees down) turns the throttle round
constexpr float kLeastLook = -0.5236f;    // the look the mod writes goes no lower than this on a ladder (30 degrees down)

enum class Miss : uint8_t { kNone, kNoPhysics, kContext, kOwner, kValues };
inline const char* MissName(Miss m) {
    switch (m) {
    case Miss::kNone: return "read";
    case Miss::kNoPhysics: return "no soldier on foot";
    case Miss::kContext: return "the physics' character context at +0x64 not readable";
    case Miss::kOwner: return "the context's +0xE4 isn't the physics it came from";
    case Miss::kValues: return "a number not as a ladder's";
    }
    return "?";
}

struct Read {
    bool ok = false;        // the state read (climbing or not)
    Miss miss = Miss::kNoPhysics;
    int state = -1;
    bool climbing = false;  // ... on a ladder, and all below read
    float foot[3] = {}, faces[3] = {};
    float height = 0.0f, up = 0.0f;  // the ladder's height and how far up it the soldier is (m)
    int phase = 0;
    bool fromTop = false;   // got on from the top, the throttle not at rest since
    float pitch = 0.0f, throttle = 0.0f;
    bool ground = false;
    float at[3] = {};       // where he stands (his feet, the world), on a ladder or off it, when read (laddertop.h)
    bool haveAt = false;
};

// read(address, out, size): the caller's guarded reader.
template <class Reader>
Read ReadNow(const Reader& read, uint32_t physics) {
    Read r;
    if (!physics)
        return r;
    uint32_t context = 0, owner = 0, states[3] = {};
    r.miss = Miss::kContext;
    if (!read(physics + kContext, &context, 4) || !context || !read(context + kStates, states, sizeof(states)) || !read(context + kOwner, &owner, 4))
        return r;
    r.miss = Miss::kOwner;
    if (owner != physics)
        return r;
    r.miss = Miss::kValues;
    r.haveAt = laddertop::PlaceOf(read, physics, r.at);
    r.state = static_cast<int>(states[2]);
    if (r.state < 0 || r.state >= kStateCount)
        return r;
    if (r.state != kClimbing) {
        r.ok = true;
        r.miss = Miss::kNone;
        if (!read(physics + kInput, &r.pitch, 4))
            r.pitch = NAN;  // (for the lines alone)
        return r;
    }
    float v[11];  // +0xA0 to +0xC8
    uint32_t tail[2] = {}, support = 0, under = 0;
    float in[3];
    if (!read(context + kLadder, v, sizeof(v)) || !read(context + 0xCC, tail, sizeof(tail)) || !read(physics + kInput, in, sizeof(in)))
        return r;
    for (float f : v)
        if (!std::isfinite(f))
            return r;
    if (!std::isfinite(in[0]) || !std::isfinite(in[1]) || std::fabs(in[0]) > 1.7f || std::fabs(in[1]) > 1.5f || !(v[8] > 0.3f && v[8] < 200.0f) ||
        std::fabs(v[10]) > 3.0f || tail[0] > 4)
        return r;
    std::memcpy(r.foot, v, sizeof(r.foot));
    std::memcpy(r.faces, v + 4, sizeof(r.faces));
    r.height = v[8];
    r.up = v[10] * v[8];
    // (The game's own number stops at the ladder's foot, some 75 cm over the ground on Night Shift's, and tells the last ladder's in its first tick: a small pull
    // on the ground lifted him all of that. By where he stands, when it's the same place.)
    if (const float own = r.at[1] - r.foot[1]; r.haveAt && own > -2.0f && own < r.height + 1.0f && (tail[0] == 0 || std::fabs(std::clamp(own, 0.0f, r.height) - r.up) < 0.25f))
        r.up = own;
    r.phase = static_cast<int>(tail[0]);
    r.fromTop = (tail[1] & 0xFF) != 0;
    r.pitch = in[0];
    r.throttle = in[1];
    r.ground = read(physics + kSupport, &support, 4) && support && read(support, &under, 4) && under == static_cast<uint32_t>(kGround);
    r.climbing = r.ok = true;
    r.miss = Miss::kNone;
    return r;
}

// ------------------------------------------------------------- the throttle to give -------------------------------------------------------------

// The look's pitch to write to the game (radians, up positive; not a number: as it is).
inline float HeldLook(bool climbing, float pitch) {
    return climbing && pitch < kLeastLook ? kLeastLook : pitch;
}

// The game's throttle (-1..1) for a wanted climb v (-1..1, up positive). stick: v is the player's stick (only the stick, pulled back, steps off the
// ladder at its foot). turned: the answers seen so far went the wrong way (Watch): the throttle the other way round.
inline float Throttle(const Read& r, float v, bool stick, bool turned) {
    if (!std::isfinite(v) || v == 0.0f)
        return 0.0f;
    v = std::clamp(v, -1.0f, 1.0f);
    if (r.ground && v < 0.0f)
        return stick ? v : 0.0f;
    const bool down = (r.pitch < kDownPitch) != turned;
    if (down)
        return r.ground ? 0.0f : -v;  // (back on the ground steps off: nothing till the look comes up)
    if (r.fromTop && v > 0.0f && !turned)
        return 0.0f;  // (got on from the top: at rest a tick, and forward is up again)
    return v;
}

// ------------------------------------------------------------------- the hands -------------------------------------------------------------------

constexpr float kTake = 0.6f, kArm = 0.4f, kLetGo = 0.35f;  // the squeeze: takes a rung, arms the next take, lets go (grasp.h's)
constexpr int kLetGoFrames = 3;
constexpr float kOut = 0.30f;       // m level from the neck's line: held out from the body (nearer are the shoulders, the chest and the belly)
constexpr float kOutAbove = 0.15f;  // ... with the hand over the neck
constexpr float kOnGun = 0.08f;     // m from the box of the gun the other hand holds: that squeeze is the gun's (its handguard, magazine, handle)
constexpr float kFurther = 0.15f;   // m level further from the ladder's line than the neck is: reached away from the ladder, no rung there ...
constexpr float kNearLine = 1.5f;   // ... asked only with the neck this near the line (further: the ladder's place isn't read as thought)
constexpr float kAhead = 0.35f;     // m the hand's pull may run ahead of the soldier: more is let slip (the hand faster than the game climbs)
constexpr float kOwed = 0.50f;      // ... on a ladder, his hand on its bar: a quick pull is all climbed, the soldier a moment later
constexpr float kCatch = 0.15f;     // s: what is left to climb is made up in
constexpr float kStill = 0.012f;    // m: a hand no steadier than this stays
constexpr float kSmooth = 0.05f;    // s: the pull's own speed averaged

struct HandIn {
    bool tracked = false, read = false;
    bool free = false;      // nothing in it, its squeeze nobody else's
    bool openGun = false;   // the gun in it with its grip never squeezed (as at a spawn): its squeeze takes a rung, the gun to its holster
    bool atHolster = false; // in a holster's place, or at the head (the headset held)
    bool atGun = false;     // on the gun the other hand holds (kOnGun)
    bool atAmmo = false;    // at the belly with a gun in the other hand: that squeeze is its fresh magazine's (ammozone.h; asked of a take from the floor)
    float fromGun = 9.0f;   // m from that gun's box: nearer it than a ladder's bar, a squeeze from the floor is the gun's (laddergrab.h)
    bool away = false;      // reached away from the ladder (Away)
    float at[3] = {};       // its grip in the room (y up)
    float squeeze = 0.0f;
};
enum class No : uint8_t { kNone, kBody, kHolster, kGun, kAway };  // a squeeze that could have been a rung's and isn't
inline const char* NoName(No n) {
    switch (n) {
    case No::kBody: return "not held out from the body";
    case No::kHolster: return "in a holster's place or at the head";
    case No::kGun: return "on the gun the other hand holds";
    case No::kAway: return "reached away from the ladder";
    default: return "";
    }
}
struct HandsIn {
    float dt = 0.0f;
    HandIn hand[2];
    float neck[3] = {};
    float eye[3] = {}, look[2] = {0.0f, -1.0f};  // the head's middle in the room, and the way it looks, level (x, z): laddergrab.h's
    bool still = true;       // no scene and no fight: a squeeze may take a ladder from the floor
    bool haveAim = false, haveBody = false;
    float aim[2] = {}, body[3] = {};  // the way the game itself has him face, level (x, z), and its own eye, his lean not in it: both in the world
};
struct Hold {
    bool on = false, armed = false;
    int low = 0;
    float lastY = 0.0f;
};
struct Hands {
    Hold hold[2];
    int lead = -1;
    bool aim = false;       // target below holds
    float target = 0.0f;    // how far up the ladder the hands want the soldier (m)
    float speed = 0.0f;     // the pull's own speed (m/s, up positive)
    float pulled = 0.0f;    // m the hands asked for since the ladder began, either way
    int rungs = 0;
    float ahead = kAhead;   // m the pull may run ahead of the soldier (on a ladder kOwed: ladder.cpp)
    laddermix::Mix mix;     // ... and the stick beside it
    float early = 0.0f;     // m pulled in the ladder's first tick, while his height on it isn't told yet
};
struct HandsOut {
    bool any = false;            // a hand on a rung
    float climb = 0.0f;          // -1..1 of the game's speed, up positive
    int took = -1, let = -1;     // this frame's (one each; the right's last)
    bool letUnseen = false;
    int sling = -1;              // the gun in this hand goes to its holster now (its squeeze took a rung)
    int no = -1;                 // a free hand's fresh squeeze that took none, and why
    No why = No::kNone;
};

inline bool HeldOut(const float at[3], const float neck[3]) {
    const float x = at[0] - neck[0], z = at[2] - neck[2];
    const float level = std::sqrt(x * x + z * z);
    return std::isfinite(level) && std::isfinite(at[1]) && level >= (at[1] > neck[1] ? kOutAbove : kOut);
}

// A hand reached away from the ladder: level further from its line than the neck, all in the world's axes from the ladder's foot.
inline bool Away(const float hand[3], const float neck[3]) {
    const float h = std::sqrt(hand[0] * hand[0] + hand[2] * hand[2]), n = std::sqrt(neck[0] * neck[0] + neck[2] * neck[2]);
    return n < kNearLine && h > n + kFurther;
}

inline HandsOut StepHands(Hands& s, const HandsIn& in, const Read& r) {
    HandsOut o;
    const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.0f, 0.1f) : 0.0f;
    float moved = 0.0f;  // the leading hand's pull this frame (m, up for the soldier)
    for (int i = 0; i < 2; ++i) {
        const HandIn& h = in.hand[i];
        Hold& k = s.hold[i];
        const float squeeze = h.read && std::isfinite(h.squeeze) ? h.squeeze : -1.0f;
        const bool seen = h.tracked && std::isfinite(h.at[0]) && std::isfinite(h.at[1]) && std::isfinite(h.at[2]);
        if (k.on) {
            k.low = squeeze >= 0.0f && squeeze < kLetGo ? k.low + 1 : 0;
            if (!seen || !r.climbing || k.low >= kLetGoFrames) {
                k = Hold{};
                k.armed = squeeze >= 0.0f && squeeze < kArm;
                o.let = i;
                o.letUnseen = !seen;
                if (s.lead == i)
                    s.lead = s.hold[1 - i].on ? 1 - i : -1;  // (the other hand has it from where it is; what is left to climb stays)
                continue;
            }
            if (s.lead == i)
                moved = k.lastY - h.at[1];
            k.lastY = h.at[1];
            continue;
        }
        if (squeeze >= 0.0f && squeeze < kArm)
            k.armed = true;
        if (squeeze < kTake || !k.armed)
            continue;
        k.armed = false;  // (this squeeze has had its say)
        if (!seen || !r.climbing || !(h.free || h.openGun))
            continue;
        const No why = h.atGun ? No::kGun : h.atHolster ? No::kHolster : !HeldOut(h.at, in.neck) ? No::kBody : h.away ? No::kAway : No::kNone;
        if (why != No::kNone) {
            o.no = i, o.why = why;
            continue;
        }
        k.on = true;
        k.low = 0;
        k.lastY = h.at[1];
        s.lead = i;
        moved = 0.0f;
        ++s.rungs;
        o.took = i;
        if (h.openGun)
            o.sling = i;
    }
    o.any = s.hold[0].on || s.hold[1].on;
    if (!o.any || !r.climbing || r.phase > kClimb) {  // (none on a rung; or the game moves him on or off the ladder by itself)
        s.aim = s.mix.known = false;
        s.speed = s.early = 0.0f;
        return o;
    }
    s.pulled += std::fabs(moved);
    if (r.phase == kStart) {  // (the height there is still the ladder's before: 9.47 m at a foot in the night of 2026-12-22. The pull is kept till it's his own)
        s.early += moved;
        return o;
    }
    if (!s.aim)
        s.aim = true, s.target = r.up + s.early, s.early = 0.0f;
    s.target = laddermix::Carry(s.mix, s.target, r.up, dt, kSpeed) + moved;
    const float ahead = s.mix.on ? laddermix::kOwed : s.ahead;
    s.target = std::clamp(s.target, r.up - ahead, r.up + ahead);
    if (dt > 0.0f)
        s.speed += (std::clamp(moved / dt, -3.0f, 3.0f) - s.speed) * (dt / (dt + kSmooth));
    const float left = s.target - r.up;
    if (std::fabs(left) > kStill)
        o.climb = std::clamp((left / kCatch + s.speed) / kSpeed, -1.0f, 1.0f);
    if (o.climb * left < 0.0f)
        o.climb = 0.0f;  // (the hand turned back: never on past it)
    s.mix.hand = o.climb;
    return o;
}

// ------------------------------------------------------------------ the frame's stick ------------------------------------------------------------------

// The wanted climb and the answer watched: a throttle of a third or more kept one way for kWrongFor while the soldier goes the other way by kWrong turns
// the throttle round (a build or a ladder that takes it otherwise than read above). At most twice a ladder.
constexpr float kWrongFor = 0.35f, kWrong = 0.10f;
struct Watch {
    int way = 0;
    float held = 0.0f, from = 0.0f;
    bool turned = false;
    int turns = 0;
};
inline bool StepWatch(Watch& w, const Read& r, float wanted, float given, float dt) {
    const int way = r.phase == kClimb && std::fabs(given) >= 0.3f ? (wanted > 0.0f ? 1 : -1) : 0;
    if (way != w.way || !way) {
        w.way = way;
        w.held = 0.0f;
        w.from = r.up;
        return false;
    }
    w.held += std::clamp(dt, 0.0f, 0.1f);
    if (w.held < kWrongFor)
        return false;
    const bool wrong = (r.up - w.from) * static_cast<float>(way) < -kWrong && w.turns < 2;
    w.held = 0.0f;
    w.from = r.up;
    if (wrong)
        w.turned = !w.turned, ++w.turns;
    return wrong;
}

constexpr float kOverFoot = 0.2f;  // m
struct Climb {
    Watch watch;
    bool letDown = false;  // got on from the top with the stick forward: forward is down till it's let go
    bool begun = false;
};
struct ClimbOut {
    float y = 0.0f;       // the game's throttle
    bool stick = false;   // the player's stick gave it
    float mine = 0.0f;    // the climb his stick asked for, up positive (0: at rest)
    bool turned = false;  // the watch turned it round this frame
};
// stickY: the stick's own forward past its dead zone (GameMove's gameY unturned). hands: StepHands' climb.
inline ClimbOut StepClimb(Climb& c, const Read& r, float stickY, float hands, float dt) {
    ClimbOut o;
    if (!std::isfinite(stickY))
        stickY = 0.0f;
    if (!c.begun && r.phase != kStart) {  // (the game says "from the top" only a tick after the ladder began)
        c.begun = true;
        c.letDown = (r.fromTop || r.phase == kOnFromTop) && stickY > 0.0f;
    }
    if (!(stickY > 0.0f))
        c.letDown = false;
    o.stick = stickY != 0.0f;
    if (r.phase != kClimb) {
        o.y = o.stick ? stickY : 0.0f;  // (the game's own move on or off the ladder)
        StepWatch(c.watch, r, 0.0f, 0.0f, dt);
        return o;
    }
    o.mine = !o.stick ? 0.0f : c.letDown ? -stickY : stickY;
    if (o.stick && c.letDown && !(hands != 0.0f)) {
        // Down from the top, forward still held: as the game has it while its byte stands or the look is low, else its back, but not within kOverFoot of
        // the foot (the throttle is taken a tick or two late, and back on the ground steps off, to get on again with the stick still forward).
        o.y = r.fromTop || r.pitch < kDownPitch ? stickY : r.ground || r.up < kOverFoot ? 0.0f : -stickY;
        StepWatch(c.watch, r, 0.0f, 0.0f, dt);
        return o;
    }
    if (c.letDown && (r.ground || r.up < kOverFoot))
        o.mine = 0.0f;
    const float wanted = laddermix::Both(o.mine, hands);
    o.y = Throttle(r, wanted, o.stick && !c.letDown, c.watch.turned);
    o.turned = StepWatch(c.watch, r, wanted, o.y, dt);
    return o;
}

// ------------------------------------------------------------- whose hands are drawn -------------------------------------------------------------

// A quarter of a second on a ladder the game draws from a scripted camera, its own arms on the rails: to the rest of the mod a scene, which takes no hand's
// squeeze and draws no hand of the player's (the owner's night of 2026-12-22: dozens of squeezes on ladders, one taken, 71 ms after getting on). It's no
// scene here: the hands stay the player's (HandsLive), and his own are drawn while one holds the ladder or he stands still on it. While the stick alone
// climbs, the game's own arms, hand over hand on its side rails, as he likes them (with a hand on the ladder his own, the stick or not); and while the
// game moves him on or off at the top.
constexpr float kStickOwns = 0.12f;  // s the stick pushed on before the arms are the game's (a brush of it isn't a climb)
constexpr float kRestOwn = 0.25f;    // s at rest before they are the player's again
struct Show {
    bool own = false;
    float pushed = 0.0f, rest = 0.0f;
};
inline bool StepShow(Show& s, bool live, bool holds, bool stick, float dt) {
    dt = std::isfinite(dt) ? std::clamp(dt, 0.0f, 0.1f) : 0.0f;
    if (!live) {
        s = Show{};
        return false;
    }
    s.pushed = stick ? s.pushed + dt : 0.0f;
    s.rest = stick ? 0.0f : s.rest + dt;
    if (stick && !holds ? s.pushed >= kStickOwns : false)
        s.own = false;
    else if (holds || s.rest >= kRestOwn)
        s.own = true;
    return s.own;
}

// ------------------------------------------------------------------ the gun's sling ------------------------------------------------------------------

constexpr float kBackAfter = 0.15f;  // s off the ladder before the gun comes back ...
constexpr float kLeftAway = 0.35f;   // s on a ladder before a gun in the left hand goes to its holster: the game puts its gun away on one and gives it back in the right
constexpr float kBackMost = 2.0f;    // ... given up this long after its hand opened (that hand full, or not seen)

struct Sling {
    bool stowedWas = false, ours = false;  // put away on this ladder
    int side = 1;                          // the hand that had it by its pistol grip last (its front alone only when no grip was ever seen)
    bool known = false;                    // ... seen by its pistol grip
    float off = 0.0f, waited = 0.0f;       // s off the ladder; ... since that hand opened
    bool opened = false;                   // that hand's grip read open since the ladder
    float onFor = 0.0f;                    // s on the ladder
};
struct SlingIn {
    float dt = 0.0f;
    bool on = false;        // on a ladder
    bool awake = true;      // free hands awake (the gun known): asleep, as while the game puts its gun away for a ladder, all waits as it is
    bool held = false, stowed = false;
    int trigger = -1, barrel = -1;  // held: the pistol grip's hand; the hand that has it by its front alone
    bool open[2] = {};      // that hand's grip read, and under kArm
    bool ready[2] = {};     // its own controller, seen, nothing in it
    int asked = -1;         // StepHands' sling
};
struct SlingOut {
    bool stows = false;  // a let-go by either hand puts it away
    bool keeps = false;  // put away for this ladder: it stays so (with "holsters 0" too, which gives a gun put away straight back)
    int stowSide = -1, drawSide = -1;
};
// Whose gun it is: the hand on its pistol grip, on the ladder or before it.
inline void NoteGrip(Sling& s, bool held, int trigger, int barrel) {
    if (held && (trigger == 0 || trigger == 1))
        s.side = trigger, s.known = true;
    else if (held && !s.known && (barrel == 0 || barrel == 1))
        s.side = barrel;
}
inline SlingOut StepSling(Sling& s, const SlingIn& in) {
    SlingOut o;
    if (!in.awake)
        return o;
    NoteGrip(s, in.held, in.trigger, in.barrel);
    if (in.on) {
        s.off = s.waited = 0.0f, s.opened = false;
        if (in.stowed && !s.stowedWas)
            s.ours = true;
        o.stows = true;
        s.onFor += std::isfinite(in.dt) ? std::clamp(in.dt, 0.0f, 0.1f) : 0.0f;
        if (in.held && in.asked >= 0)
            o.stowSide = in.asked;
        else if (in.held && in.trigger == 0 && s.onFor >= kLeftAway)
            o.stowSide = 0;
    } else {
        s.onFor = 0.0f;
    }
    if (!in.stowed)
        s.ours = false;  // (drawn again by the player, dropped, or another gun)
    s.stowedWas = in.stowed;
    if (!in.on && s.ours) {
        const float dt = std::isfinite(in.dt) ? std::clamp(in.dt, 0.0f, 0.1f) : 0.0f;
        s.off += dt;
        s.opened = s.opened || in.open[s.side];
        s.waited += s.opened ? dt : 0.0f;
        if (s.waited > kBackMost)
            s.ours = false;
        else if (s.off >= kBackAfter && s.opened && in.ready[s.side])
            o.drawSide = s.side;
    }
    o.keeps = s.ours;
    return o;
}

// ------------------------------------------------------------------ the game's side ------------------------------------------------------------------
// (src/ladder.cpp; the render thread, but SetOn and On.)

void SetOn(bool on);  // weapon.txt "ladderhands" (said as it changes)
void SetStickOver(bool on);  // weapon.txt "ladderstick" (laddertop.h; likewise)
bool On();
// The ladder as read this frame (input::WatchPose, only with the word on; ok false: not read).
void Note(const Read& r);
// On a ladder now, the word on: the climb below is the player's.
bool Climbing();
// ... and the game isn't moving him on or off it at its top: the hands are the player's, whatever camera the game draws from (no scene).
bool HandsLive();
// ... and his own are the ones drawn (StepShow); false: the game's arms, as the stick climbs.
bool OwnHands();
// Something to do in the hands: the word on, a ladder, or a gun still to come back from one (the word turned off on it).
bool Working();
// xr_runtime.cpp: the look's pitch before it's written (HeldLook, on a ladder with the word on; laddertop::Look while a hand takes one from above).
float LookPitch(float pitch);
// hands.cpp, once a frame with each hand as it is (a hand's `free` last frame's holds counted): takes and lets go of the rungs. roomToWorld (the room to
// the world, null when not known): a hand reached away from the ladder, and for the log where it is on it.
struct GunIn {
    bool awake = false, held = false, stowed = false, newLife = false;
    int trigger = -1, barrel = -1;     // SlingIn's
    bool ready[2] = {};
};
void HandsFrame(const HandsIn& in, const GunIn& gun, const float* roomToArms, const int* origin);
bool OnRung(int side);  // this hand holds a rung, or takes a ladder he isn't on yet (laddergrab.h): its squeeze is nobody else's
bool AtBars(int side);  // ... or it's free and could take one there: no wall's stop and no palm on a wall moves it
// input.cpp: the left stick as he pushes it (x right, y ahead of his head). True: he's being put on the ladder a hand took, x and y the stick for it (only
// while the hands' step runs: HandsFrame within kStepFresh).
bool Approach(float x, float y, float& toX, float& toY);
// The hand's glove on the bar it holds, this frame: the bind space into the world, its fingers in the left glove's layout (mesh: laddergrips::Mesh). False: where its controller is.
bool GloveNow(int side, int mesh, float world[12], float (*bones)[12]);
// A ladder within his reach that he isn't on (the sign's: tutorial.h): its place from the head's middle, in the room's axes; and a hand has taken one.
bool SignAt(float* off);
bool HandTook();
bool AtOne();           // ... one of the campaign's ladders is beside him (laddergrab.h Near), the word on: the tip's
SlingOut SlingNow();    // this frame's, HandsFrame's
// input.cpp's stick: on a ladder the game's throttle for the stick's own forward past its dead zone; false (y untouched) off one.
bool Stick(float stickY, float& y);

}  // namespace ladder
