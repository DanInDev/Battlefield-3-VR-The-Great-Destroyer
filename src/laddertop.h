#pragma once
// Onto a ladder from the floor above it: what the game asks of a man there, and the mod's walk to it (weapon.txt "ladderhands"; laddergrab.h's take).
//
// The game's own rule (bf3.exe 1.6.0.0: 0x005910C0, asked for every body his own touches that is a ladder, each tick of its 30; the update of 2026-12-10 has
// the same code 0x550 on; the numbers from characters/soldiers/spsoldierphysics). Behind the ladder's line, or no more than half his radius (17.5 cm) past
// it, it takes him when all of these hold in one tick:
//   - he touches the ladder's own shape within 1.25 m of its top (0x00587130). It stands a hand's breadth deep about the line, up to the floor's height, so
//     from the floor he touches it from some 35 cm before the line on, and it carries him till some 40 cm past it;
//   - the throttle is forward;
//   - he looks along the way out within 90 degrees (LadderAcceptAngle);
//   - HE LOOKS DOWN 10 DEGREES OR MORE (LadderAcceptAnglePitch -10, against the look's pitch in his input, +0xF4).
// Then it sets him on its climber's side itself, half a metre under its top: the 9.18 m the log says as the ladder begins (the shape is 9.68 m high, from
// 21 cm under its foot) are that and no fall. On 2026-12-22 at 22:06:03 the rifle pointed 17 degrees down, and it took him. On 2026-12-23 the rifle lay level,
// and it took nobody, by the hand's push nor by the stick: walked on over the ladder's top, he dropped off its far side.
//
// So while a hand takes a ladder from above the look written to the game is held down (Look), whatever the head and the gun do: the aim alone, as on the
// ladder (ladder.h HeldLook). The push out ends at kStop, 13 cm past the line; he runs on a little after it (to 24 cm in the test's model, at 2 m/s and a tick
// late), and there the ladder still carries him, some 17 cm short of where he'd fall. Not taken by then, or sunk by kSank before, he's walked back onto the
// floor; so he is whatever else ends it while he's out there.
//
// That holds only on the ladder's own top. Beside it there's nothing past the floor's edge: he's brought in front of it first, along the floor, and only then
// out. And it was read on one kind of ladder, Night Shift's long ones: at the others (laddergrab.h Kind::carries) the push ends 10 cm before the line, as it
// always had; the game's touch begins well before that.
//
// Ladder space (laddergrab.h). Pure, header only (tools/laddergrabtest.cpp).

#include <cmath>
#include <cstdint>
#include <cstdio>

#include "weaponwords.h"

namespace laddertop {

constexpr float kTakesAt = -0.17453f;  // the look's pitch the game asks for, radians (10 degrees down) ...
constexpr float kLook = -0.34907f;     // ... and the one it's given (20: clear of it, and not yet the 35 that turn a ladder's throttle round)
constexpr float kPastMost = 0.175f;    // m past the ladder's line: from there on the game takes nobody who looks out
constexpr float kStop = 0.13f;         // ... and the push ends here
constexpr float kBackFrom = -0.05f;    // stood this far out already as a hand takes it: first back to ...
constexpr float kBackTo = -0.13f;      // ... here, so the game has some ticks of him on the ladder's top with the look down
constexpr float kStopShort = -0.10f;   // the same three at a ladder whose top nobody has stood on yet
constexpr float kBackFromShort = -0.20f;
constexpr float kBackToShort = -0.28f;
constexpr float kFloor = -0.35f;       // his round foot (35 cm) whole on the floor before the line: from here back he may go sideways
constexpr float kBefore = 0.10f;       // m beside the ladder's middle: he's in front of it ...
constexpr float kBeside = 0.25f;       // ... and further than this he isn't any more
constexpr float kHome = -0.20f;        // not taken: back to here
constexpr float kSank = 0.12f;         // m he may sink on the way (a lip in the floor; the ladder's top lets him down as far 30 cm past it)
constexpr float kGoFor = 3.5f;         // s the walk may last (from as far as he may stand, 1.4 m, first beside and then out)
constexpr float kHomeFor = 1.0f;       // s the way back may

// The look's pitch to write to the game while a hand takes a ladder from above (up positive, radians; not a number: as it is).
inline float Look(float pitch) { return pitch > kLook ? kLook : pitch; }

// Where the soldier's body itself is, his feet in the world (the game's own getter, 0x00587290): a rigid body in his character's place, else its Havok proxy.
template <class Reader>
bool PlaceOf(const Reader& read, uint32_t physics, float at[3]) {
    uint32_t body = 0, p = 0;
    if (!read(physics + 0xE0, &body, 4))
        return false;
    if (body)
        body += 0x120;
    else if (!read(physics + 0x60, &p, 4) || !p || !read(p + 0x60, &p, 4) || !p || !read(p + 0x18, &p, 4) || !p)
        return false;
    else
        body = p + 0x30;
    float v[3];
    if (!read(body, v, sizeof(v)))
        return false;
    for (int i = 0; i < 3; ++i)
        if (!std::isfinite(v[i]) || std::fabs(v[i]) > 20000.0f)
            return false;
    at[0] = v[0], at[1] = v[1], at[2] = v[2];
    return true;
}

// The stick alone, no hand at the ladder: pushed out over it from the floor above, he's as good as asking for it, and with the gun level he'd be walked over its
// top and off. The look is held down for him too, where he's about to touch it. stick: his push as a level way (x, z); out: the look along the way out.
inline bool StickOut(const float body[3], const float stick[2], float out) {
    return std::fabs(body[0]) < 0.45f && body[2] > -0.60f && body[2] < kPastMost && out > 0.5f && stick[1] > 0.3f && std::fabs(stick[0]) < 0.6f * stick[1];
}

// ... and for how long: a push held against something, or where the game doesn't take him, isn't to keep his aim down; nor is it ever while he fires.
constexpr float kOverFor = 0.6f;  // s a push of the stick
struct Over {
    float held = 0.0f;  // s of this push
};
inline bool StepOver(Over& o, bool wants, bool resting, bool fires, float dt) {
    if (resting)
        o.held = 0.0f;
    if (!wants || fires || o.held >= kOverFor)
        return false;
    o.held += dt > 0.0f ? dt : 0.0f;
    return true;
}

// weapon.txt's "ladderstick 0/1" (with "ladderhands 1"): that, for the stick alone. Off with no line: the stick with no hand near is the game's own.
constexpr bool kStickByDefault = false;
inline bool ReadStick(const char* line, bool& on) {
    const char* at = weaponwords::WordAt(line, "ladderstick");
    if (!at)
        return false;
    int v = 1;
    if (sscanf_s(at + 11, "%d", &v) != 1)
        v = 1;
    on = v != 0;
    return true;
}

struct Walk {
    bool carries = false;  // the ladder's top is known to carry him
    bool before = false;   // he's in front of it
    bool back = false;   // stepping back first
    float y = 0.0f;      // how high he stood
    bool feet = false;   // ... by his feet (else by his eyes)
};
inline void Begin(Walk& w, const float body[3], bool feet, bool carries) {
    w = Walk{};
    w.carries = carries;
    w.before = std::fabs(body[0]) < kBefore;
    w.back = body[2] > (carries ? kBackFrom : kBackFromShort);
    w.y = body[1], w.feet = feet;
}
enum class Go : unsigned char { kOut, kAside, kBack, kEnd };
// Each frame of the way: body, where he stands (ladder space).
inline Go Step(Walk& w, const float body[3], bool feet) {
    if (feet != w.feet)
        w.y = body[1], w.feet = feet;  // (read the other way now)
    if (!(body[1] > w.y - kSank))
        return Go::kEnd;
    // (Not in front of it, or no longer: back onto the floor, along it, and only then out.)
    w.before = std::fabs(body[0]) < (w.before ? kBeside : kBefore);
    if (!w.before)
        return body[2] > kFloor ? Go::kBack : Go::kAside;
    if (w.back && body[2] < (w.carries ? kBackTo : kBackToShort))
        w.back = false;
    if (w.back)
        return Go::kBack;
    return body[2] > (w.carries ? kStop : kStopShort) ? Go::kEnd : Go::kOut;
}

}  // namespace laddertop
