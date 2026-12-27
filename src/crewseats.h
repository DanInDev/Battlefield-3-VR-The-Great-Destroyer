#pragma once
// The tank missions' other seats, and every change between them (docs/research/tank.md, "The other seats"). The rules alone, without a call of the game's:
// tools/crewseatstest.cpp runs them; src/crewrun.cpp keeps their state in the game.
//
//   the drone      Thunder Run moves the player into Levels/SP_Tank/Prefabs/Dummy_UAV, entry 1: a camera that flies by itself, 35 degrees (15 zoomed, by the
//                  level), looking 55 degrees each way. Its picture goes on the pod's flat screen (podscreen.h), the right stick turns it through the pad's
//                  right stick, and the right trigger or either grip presses the use key: its "LASER DESIGNATE THE TARGET" is the game's Interact, waits for
//                  ever and takes no trigger (the level has Fire off there). Nothing else does anything.
//   the inside     Fear No Evil's entry 2 of the player's tank, in the turret before its screen (a rocket hits, then he climbs out): nothing of the hands or
//                  the weapons, though the level leaves the jump, the stance, the knife and the reload allowed; the level picture and the hidden box as the
//                  driver's (tankseat.h).
//   the changes    The levels move him by themselves, often in a scripted scene that goes on in the new seat. What was held through a change does nothing till
//                  it's let go; in the driver's seat nothing does anything while a scene plays there.
//   any other      A seat no rule knows plays as the game has it, said once with its vehicle, mesh and entry.

#include <cmath>
#include <cstdint>

#include "mountgun.h"
#include "tankseat.h"

namespace crewseats {

enum class Seat : int { kNone = 0, kDriver = 1, kInside = 2, kDrone = 3 };
inline const char* SeatName(Seat s) {
    return s == Seat::kDriver ? "the tank's driver's seat" : s == Seat::kInside ? "the seat inside the tank's turret" : s == Seat::kDrone ? "the drone's seat" : "no such seat";
}

// ------------------------------------------------------------------ the words ------------------------------------------------------------------

struct Words {
    bool drone = true;  // "droneseat": 0 the drone's seat as before
    bool quiet = true;  // "quietseat": 0 the seat inside the turret as before
    bool log = false;   // "tanklog", the tank's own word: a line a second in these seats too
};
// A line of weapon.txt: true when it's one of these words'. ("tanklog" is only looked at: it stays the tank's.)
inline bool ReadWord(const char* line, Words& w) {
    if (!line)
        return false;
    if (tankseat::ReadOn(line, "droneseat", 9, w.drone) || tankseat::ReadOn(line, "quietseat", 9, w.quiet))
        return true;
    tankseat::ReadOn(line, "tanklog", 7, w.log);
    return false;
}

// ------------------------------------------------------------------ the seats told ------------------------------------------------------------------

// The game's files (gamesounds --dump, 2026-12-21): the mesh "levels/sp_tank/prefabs/dummy_uav_Mesh", in Thunder Run's own folder, so it tells the level too;
// its seats are 0 (its flight's) and 1 (the camera's, the player's). A name a little off, or another entry, is still it, and said.
constexpr char kDroneMesh[] = "dummy_uav_mesh", kDroneAny[] = "uav";
constexpr int kDroneEntry = 1;
constexpr int kInsideEntry = 2;
// (tankrun's kind for the seat inside: one of the tank's, so every gate that asks tankrun::Driving() holds there, and its box and picture are the driver's.)
constexpr tankseat::Kind kInsideKind = static_cast<tankseat::Kind>(2);

inline bool TellDrone(const mountgun::SeatRead& r, bool on) { return on && r.known && r.vehicle && tankseat::Has(r.name, kDroneAny); }
inline bool DroneAsExpected(const mountgun::SeatRead& r) { return tankseat::Has(r.name, kDroneMesh) && r.entry == kDroneEntry && r.controls; }
// (Whoever he controls there: nothing of the soldier's is to work inside the turret either way.)
inline bool TellInside(const mountgun::SeatRead& r, bool on) {
    return on && r.known && r.vehicle && r.entry == kInsideEntry && tankseat::Has(r.name, tankseat::kFamily);
}
// The Abrams' roof .50, a gun's seat with rules of its own (the player's tank's entry 1; Thunder Run's second tank's entry 2): never "a seat not known".
inline bool RoofGun(const mountgun::SeatRead& r) {
    return r.known && r.vehicle && ((r.entry == 1 && tankseat::Has(r.name, tankseat::kFamily)) || (r.entry == 2 && tankseat::Has(r.name, "m1abrams_sp_rail")));
}
inline tankseat::Kind HoldInside(tankseat::Hold& h, bool told, bool known, double now) {
    return tankseat::HoldStep(h, told ? kInsideKind : tankseat::Kind::kNone, known, now);
}
inline Seat SeatOf(tankseat::Kind tank, bool drone) {
    return tank == tankseat::Kind::kDriver ? Seat::kDriver : tank == kInsideKind ? Seat::kInside : drone ? Seat::kDrone : Seat::kNone;
}

// A vehicle's seat he controls that nothing told: once a seat. kUnnamed: its mesh or entry not read for a second.
enum class Stranger { kNo, kNamed, kUnnamed };
constexpr double kNameWait = 1.0;
struct Strangers {
    uint32_t vehicle = 0;
    int entry = -2;
    double since = 0.0;
    bool done = false;
};
inline Stranger StrangerStep(Strangers& s, const mountgun::SeatRead& r, uint32_t vehicle, bool handled, double now) {
    if (!r.known)
        return Stranger::kNo;
    if (!r.vehicle) {
        s = Strangers{};
        return Stranger::kNo;
    }
    if (s.vehicle != vehicle || s.entry != r.entry) {
        s.vehicle = vehicle;
        s.entry = r.entry;
        s.since = now;
        s.done = false;
    }
    if (s.done || !r.controls)
        return Stranger::kNo;
    if (handled) {
        s.done = true;
        return Stranger::kNo;
    }
    const bool named = r.name && *r.name && r.entry >= 0;
    if (!named && now - s.since < kNameWait)
        return Stranger::kNo;
    s.done = true;
    return named ? Stranger::kNamed : Stranger::kUnnamed;
}

// ------------------------------------------------------------------ the changes ------------------------------------------------------------------

// Whether the seat's controls wait. For kSettle after any change (the drone's screen gives the picture back 0.1 s after its seat is left, and a scene is told
// by its third picture: without it a pull in that moment fired into the scene that follows); while that screen is still up; and as long as a scripted scene
// plays in the driver's seat or inside. The buttons and sticks start afresh at each wait's end (tankseat::RouteButtons from no seat, Drive's and Turret's
// ready): one held then waits to be let go.
constexpr double kSettle = 0.2;
struct GateIn {
    Seat seat = Seat::kNone;
    bool scene = false;   // the game draws from a scripted camera now (never told while the drone's one view is asked for)
    bool screen = false;  // the flat screen is still up, or being switched
    double now = 0.0;
};
struct Gate {
    Seat seat = Seat::kNone;
    double since = 0.0;
    bool scene = false;
    double sceneAt = 0.0;
    bool left = false;  // out of a seat of these lately (Between)
};
struct GateOut {
    bool waits = false;
    bool changed = false;
    Seat from = Seat::kNone;
    double sat = 0.0;                          // seconds in the seat left
    bool sceneBegan = false, sceneOver = false;
    double played = 0.0;                       // seconds the scene over played in the seat
};
inline GateOut GateStep(Gate& g, const GateIn& in) {
    GateOut o;
    if (in.seat != g.seat) {
        o.changed = true;
        o.from = g.seat;
        o.sat = in.now - g.since;
        g.left = in.seat == Seat::kNone;
        g.seat = in.seat;
        g.since = in.now;
        g.scene = false;
    }
    const bool scene = in.scene && (g.seat == Seat::kDriver || g.seat == Seat::kInside);
    if (scene != g.scene) {
        o.sceneBegan = scene;
        o.sceneOver = !scene;
        o.played = scene ? 0.0 : in.now - g.sceneAt;
        g.scene = scene;
        g.sceneAt = in.now;
    }
    o.waits = g.seat != Seat::kNone && (in.now - g.since < kSettle || scene || (in.screen && g.seat != Seat::kDrone));
    return o;
}
// Out of one of these seats with no vehicle under him and no scene yet: the levels take him out of the tank a moment before the scene that carries him on, his
// place still inside the turret. The hands, the holsters and the pouches rest till that scene has begun (its own rules hold then) or kBetween is over.
constexpr double kBetween = 0.3;
inline bool Between(const Gate& g, bool scene, double now) { return g.left && g.seat == Seat::kNone && !scene && now - g.since < kBetween; }

// What was held as he came out of a seat (or since, through the scene that carries him out) does nothing on foot till it's let go: each trigger, each stick.
// Not the grips: one held as the hands come back holds the gun, as after any scene.
enum Held { kRightTrigger, kLeftTrigger, kLeftStick, kRightStick, kHeldCount };
struct HeldOver {
    bool on[kHeldCount] = {};
    bool Any() const { return on[0] || on[1] || on[2] || on[3]; }
};
inline void HeldStep(HeldOver& h, bool seated, float rightTrigger, float leftTrigger, float leftStick, float rightStick) {
    const bool now[kHeldCount] = {rightTrigger > tankseat::kLetGo, leftTrigger > tankseat::kLetGo, leftStick > tankseat::kRest, rightStick > tankseat::kRest};
    for (int i = 0; i < kHeldCount; ++i)
        h.on[i] = now[i] && (seated || h.on[i]);
}

// What of play is quiet for these rules (mountgun::What), beyond the driver's own list: the drone's grips are its use key's, not a quick-time event's; on foot
// the held-over sticks, and everything of the hands between a seat and its scene.
inline bool Quiet(Seat seat, bool between, bool leftHeld, bool rightHeld, mountgun::What w) {
    if (seat == Seat::kDrone)
        return w == mountgun::kQuickTimeGrips || tankseat::Quiet(tankseat::Kind::kDriver, w);
    if (seat != Seat::kNone)
        return false;  // (the tank's: tankseat::Quiet)
    if (between && w != mountgun::kLookWrites && w != mountgun::kLookSearch && w != mountgun::kMouseAim && tankseat::Quiet(tankseat::Kind::kDriver, w))
        return true;  // (the look is his at once)
    return (leftHeld && w == mountgun::kWalk) || (rightHeld && w == mountgun::kStance);
}

// ------------------------------------------------------------------ the drone's controls ------------------------------------------------------------------

// The use key for a fresh pull of the right trigger or squeeze of either grip; held, again every kAgain seconds, kMostAgain times (a prompt that wants holding
// adds the presses up; a grip held out of habit doesn't press for ever). True: press it now; Pressed once it took (the key may be down still: asked again, then).
constexpr double kAgain = 0.35, kAskFor = 0.5;
constexpr int kMostAgain = 10;
struct UseTaps {
    tankseat::Button by[3];
    bool asked = false;
    double askedAt = 0.0, at = -1000.0;
    int again = 0;
};
inline bool UseStep(UseTaps& u, bool waits, float rightTrigger, float leftGrip, float rightGrip, double now) {
    if (waits) {
        u = UseTaps{};
        return false;
    }
    const float value[3] = {rightTrigger, leftGrip, rightGrip};
    bool held = false;
    for (int i = 0; i < 3; ++i) {
        tankseat::Button& b = u.by[i];
        if (b.Step(value[i] > (b.down || b.wait ? tankseat::kLetGo : tankseat::kPress))) {
            u.asked = true;
            u.askedAt = now;
            u.again = 0;
        }
        held = held || b.down;
    }
    if (u.asked && now - u.askedAt > kAskFor)
        u.asked = false;
    if (!u.asked && held && u.again < kMostAgain && now - u.at >= kAgain) {
        u.asked = true;
        u.askedAt = now;
        ++u.again;
    }
    return u.asked;
}
inline void Pressed(UseTaps& u, double now) {
    u.asked = false;
    u.at = now;
}

// The drone's camera by the right stick. The game takes its dead zone off the pad's stick first (round, GstInput's 0.30: the pod and the turret both begin to
// turn where that leaves their own curves' first step, measured 2026-12-21), then this seat's own curve (Vehicles/common/PadInputCurve_RemoteGunner_Roll and
// _Pitch: 0.2 of the rest 0.006, 0.5 0.018, 0.85 0.045, 1 0.085: slow at first, no dead part, so not the pod's map, which steps over one). So the pad's value
// goes from that dead zone's edge to its whole as the stick goes from its rest to its edge, the stick's own way kept.
constexpr float kPadDead = 0.30f;
inline void DroneStick(float x, float y, short& sx, short& sy) {
    sx = sy = 0;
    if (!tankseat::Finite2(x, y))
        return;
    const float length = std::sqrt(x * x + y * y);
    if (!(length > tankseat::kRest))
        return;
    const float push = mountgun::Clamp((length - tankseat::kRest) / (1.0f - tankseat::kRest), 0.0f, 1.0f);
    const float scale = (kPadDead + (1.0f - kPadDead) * push) / length * 32767.0f;
    sx = static_cast<short>(mountgun::Clamp(x * scale, -32767.0f, 32767.0f));
    sy = static_cast<short>(mountgun::Clamp(y * scale, -32767.0f, 32767.0f));
}
// At rest till the stick has been at its middle once since the seat (or a wait) began. True: x and y are to go in.
struct Look {
    bool ready = false;
};
inline bool LookStep(Look& l, bool waits, float x, float y) {
    if (waits)
        l.ready = false;
    if (waits || !tankseat::Finite2(x, y))
        return false;
    l.ready = l.ready || std::sqrt(x * x + y * y) <= tankseat::kRest;
    return l.ready;
}

}  // namespace crewseats
