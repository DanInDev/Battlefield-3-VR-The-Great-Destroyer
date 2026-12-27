#pragma once
// The Abrams' roof .50 with both hands (Fear No Evil's last stand: Levels/SP_Tank_b, vehicles/m1a2/m1abrams_sp007_Mesh, entry 1; Thunder Run's end:
// Levels/SP_Tank, vehicles/m1a2/m1abrams_sp_rail_Mesh, entry 2). docs/research/roof-gun.md has the seat, the numbers and where each comes from.
//
// The seat is the Humvee's .50 (mountgun.h) on another vehicle: a ring the mouse's X turns, a gun on it the mouse's Y tilts, the game's camera riding the
// gun, the rounds along the barrel, the left mouse button. What differs is what stands still. The Humvee is parked: its eye and its body were taken once,
// in the world. The tank drives (Thunder Run's on rails), tilts, and turns under the gun, its main turret (which carries the ring) stands wherever it was
// left, and the seat is entered from another seat of the same tank, from a scripted climb, or by loading a save, with no climb-in to wait for. So here:
//   - everything is worked out about the ring's axis, a point fixed to the tank's turret: from the tank's own transform and the ring's place in it (the
//     game's files), the turret's turn found from where the game's camera stands (FitAxis: that camera leans up to 11 cm with the gun's own turning, and
//     an eye taken from it would sway with it);
//   - the player's body faces a heading of the WORLD: the tank turning under him turns neither his picture nor, by the hands or by itself, his gun. The
//     stick turns the body. The eye goes with the ring, up the tank's own up;
//   - the gun is steered in the world too. The game's data asks its ring to keep its heading (WorldSpaceLockEfficiency 1), yet the main turret, with the
//     same data, was measured turning with the hull (2026-12-21): so how much of the hull's turn the ring takes is learned (Steer::share), taken out of
//     what the steering sees, and a gun nobody holds is brought back to where it was left once the tank has carried it off (never otherwise).
// The hands: a fresh squeeze of either grip within kReach of one of the gun's two spade grips takes it; one hand or both steer; the trigger of a hand that
// holds fires. Nothing moves or fires the gun without a hand on it. A trigger, a grip or the stick held as a seat or a scene begins does nothing till it
// has been let go. In the game's own scenes (the climb out, the hatch) its arms, its camera and its gun are left alone.
//
// Pure: no game, no Windows (tools/roofguntest.cpp and tools/mountguntest.cpp run it). src/roofrun.cpp has the game's side.

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "mountgun.h"
#include "seathands.h"
#include "seatmouse.h"
#include "turrethold.h"
#include "weaponwords.h"

namespace roofgun {

using mountgun::kDeg;
using mountgun::V3;

// ------------------------------------------------------------------ the seat ------------------------------------------------------------------

enum class Kind : uint8_t {
    kNone,
    kGun,    // at the roof gun
    kQuiet,  // Fear No Evil's entry 2 (the dark box with the screen): no gun of the player's, but the game leaves jump, stance, knife and reload allowed
             // there, so nothing of the mod's may press them
};

// Where the ring hangs in its vehicle (the vehicle's space: x to the left, y up, z ahead; metres), from the component transforms at rest: the main
// turret's axis and, on it, the ring's (vehicles_m1a2_m1abrams_sp007 and _sp_rail: ChildComponentData -> ChildComponentData).
struct Mount {
    const char* vehicle;  // its mesh's name (mountgun::kRoofGuns' row has the same: the gun's own numbers are there)
    int gun, quiet;       // the entries (-1 none)
    V3 turret, ring;
    bool keeps = true;    // its ring keeps its heading while the vehicle turns (its data's world lock; measured on the Abrams 2026-12-22), else it rides it
};
inline constexpr Mount kMounts[] = {
    {"vehicles/m1a2/m1abrams_sp007_Mesh", 1, 2, {-0.0279f, 1.5595f, 0.1415f}, {-0.5529f, 2.7257f, -0.5831f}},
    {"vehicles/m1a2/m1abrams_sp_rail_Mesh", 2, -1, {-0.0279f, 1.5595f, 0.1415f}, {-0.5529f, 2.7256f, -0.5831f}},
    // (the guns whose ring is on the vehicle itself, no turret under it: Uprising's staging area, Swordbreaker's end; "turretall")
    {"vehicles/humveearmored/spec/humveearmored_hmg_Mesh", 1, -1, {-0.0010f, 1.9152f, -0.1139f}, {-0.0010f, 1.9152f, -0.1139f}, false},
    {"vehicles/technicaltruck/technicaltruck_restricted_Mesh", 1, -1, {0.0084f, 1.8506f, -1.4143f}, {0.0084f, 1.8506f, -1.4143f}, true},
};
constexpr int kMountCount = static_cast<int>(sizeof(kMounts) / sizeof(kMounts[0]));
constexpr int kTankMounts = 2;  // (the first two: the Abrams')

// Which of these seats a read of the seat is (mount: which vehicle's, if asked). Only a seat whose vehicle the player controls.
inline Kind Tell(const mountgun::SeatRead& r, int* mount = nullptr) {
    if (mount)
        *mount = -1;
    if (!r.known || !r.vehicle || !r.controls || !r.name)
        return Kind::kNone;
    for (int i = 0; i < kMountCount; ++i)
        if (mountgun::SameText(kMounts[i].vehicle, r.name)) {
            const Kind k = r.entry >= 0 && r.entry == kMounts[i].gun ? Kind::kGun : r.entry >= 0 && r.entry == kMounts[i].quiet ? Kind::kQuiet : Kind::kNone;
            if (mount && k != Kind::kNone)
                *mount = i;
            return k;
        }
    return Kind::kNone;
}
// The mount's state as every gate reads it (mountgun::Quiet) with these seats in it: the roof gun a gun's seat; the quiet seat as a gun's climb-in is
// (everything quiet, the picture the game's camera's); any other seat's as it is.
inline mountgun::State StateWith(Kind k, mountgun::State other) {
    return k == Kind::kGun ? mountgun::State::kGun : k == Kind::kQuiet ? mountgun::State::kClimbIn : other;
}
// Is he at the roof gun? (For the other features: one read of the seat, nothing else asked.)
inline bool AtRoofGun(const mountgun::SeatRead& r) { return Tell(r) == Kind::kGun; }

// Whether a read tells the seat for sure: on foot, or in a vehicle with its entry and its name. One that doesn't (a hitch, the moment a seat changes) holds
// the last answer for kUnread.
inline bool Known(const mountgun::SeatRead& r) { return r.known && (!r.vehicle || (r.entry >= 0 && r.name)); }
constexpr double kUnread = 0.25;  // s
struct Told {
    Kind kind = Kind::kNone;
    int mount = -1;
    double knownAt = -1e30;
};
inline void TellStep(Told& t, const mountgun::SeatRead& r, bool on, double now) {
    if (Known(r) || !on) {
        t.kind = on ? Tell(r, &t.mount) : Kind::kNone;
        if (t.kind == Kind::kNone)
            t.mount = -1;
        t.knownAt = now;
    } else if (!(now - t.knownAt <= kUnread)) {
        t.kind = Kind::kNone;
        t.mount = -1;
    }
}
// What makes a seat another one: everything of it starts afresh (a seat changed, another tank, a new life or a checkpoint's load: the soldier's serial).
struct Key {
    Kind kind = Kind::kNone;
    int mount = -1;
    uint32_t vehicle = 0;
    unsigned soldier = 0;
};
inline bool SameKey(const Key& a, const Key& b) { return a.kind == b.kind && a.mount == b.mount && a.vehicle == b.vehicle && a.soldier == b.soldier; }

// ------------------------------------------------------------------ the tank and the ring ------------------------------------------------------------------

// The tank's frame in the world: its axes (x left, y up, z ahead) and its place.
struct Hull {
    V3 x, y, z, at;
};
inline V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
constexpr float kHullFar = 12.0f;  // the tank's place within this of the game's camera (m), else it isn't this tank's transform
constexpr float kHullUp = 0.5f;    // its up within 60 degrees of the world's: past that nothing here holds
// The hull from its transform as read (16 floats: x axis, up, ahead, place): false unless each axis is a unit, square to the others, and the tank's by the
// eye's own. (The x axis is made from the other two: which way a transform's first row points is read nowhere.)
inline bool HullOf(const float* m16, V3 eye, Hull& out) {
    for (int i = 0; i < 16; ++i)
        if (i % 4 != 3 && !std::isfinite(m16[i]))
            return false;
    const V3 first{m16[0], m16[1], m16[2]};
    Hull h;
    h.y = {m16[4], m16[5], m16[6]};
    h.z = {m16[8], m16[9], m16[10]};
    h.at = {m16[12], m16[13], m16[14]};
    using mountgun::Dot;
    using mountgun::Length;
    if (!(std::fabs(Length(first) - 1.0f) < 0.02f) || !(std::fabs(Length(h.y) - 1.0f) < 0.02f) || !(std::fabs(Length(h.z) - 1.0f) < 0.02f) ||
        !(std::fabs(Dot(h.y, h.z)) < 0.02f) || !(std::fabs(Dot(first, h.y)) < 0.02f) || !(std::fabs(Dot(first, h.z)) < 0.02f))
        return false;
    if (!(h.y.y >= kHullUp) || !mountgun::Finite(eye) || !(Length(h.at - eye) <= kHullFar))
        return false;
    h.x = Cross(h.y, h.z);
    out = h;
    return true;
}
inline V3 OutOfHull(const Hull& h, V3 p) { return h.at + h.x * p.x + h.y * p.y + h.z * p.z; }
inline V3 IntoHull(const Hull& h, V3 w) {
    const V3 d = w - h.at;
    return {mountgun::Dot(d, h.x), mountgun::Dot(d, h.y), mountgun::Dot(d, h.z)};
}

// The ring's plane against the ground: the smallest turn that takes the world's up to the tank's. mountgun.h's laws (a yaw about the vertical, a pitch) hold
// in the frame it makes, whose headings are the world's.
inline V3 Tip(V3 up, V3 v, bool back) {
    // Rodrigues about (world up x up): c the cos of the tilt, w its axis times its sin.
    const float c = up.y;
    V3 w{up.z, 0.0f, -up.x};
    if (back)
        w = w * -1.0f;
    const V3 a = Cross(w, v), b = Cross(w, a);
    const float k = 1.0f / (1.0f + c);
    return v + a + b * k;
}
inline V3 Level(V3 up, V3 world) { return Tip(up, world, true); }     // the world's into the ring's level frame
inline V3 Unlevel(V3 up, V3 level) { return Tip(up, level, false); }  // and back

// The gun's yaw and pitch in the ring's level frame from the game's camera's rows (right, up, back).
inline void GunAngles(V3 up, const float* rows9, float& yaw, float& pitch) {
    const V3 ahead = Level(up, {-rows9[6], -rows9[7], -rows9[8]});
    yaw = mountgun::YawOf(ahead);
    pitch = mountgun::PitchOf(ahead);
}

// The camera from the ring's axis with the gun at a yaw and pitch (the level frame's, or the hull's own with the yaw taken from it).
inline V3 CameraFromAxis(const mountgun::Geometry& g, float yaw, float pitch) { return mountgun::CameraAt(g, V3{}, yaw, pitch); }

// Where the ring's axis stands in the tank: on its circle about the main turret's axis (0.895 m), the turret turned by nobody knows how much. The camera
// tells: it stands at its own place on the gun, but for a lean along its right (the Humvee's same camera leaned up to 0.114 m with the gun's turning and
// held it). Turn and lean are two unknowns and the camera's place across the ground gives two numbers: solved together, but where the camera's right
// lies along the circle (within 20 degrees) the two can't be told apart; there the turret's turn stays as it was known and the rest is the lean.
constexpr float kLeanMost = 0.14f;  // m
struct AxisFit {
    bool have = false;
    float turret = 0.0f;  // the main turret's turn from straight ahead (radians, right positive)
    float lean = 0.0f;    // the camera's along its own right (m), the last build's
    float off = 0.0f;     // what neither explains (m): the last build's, to the circle
    float tall = 0.0f;    // ... and up from where the ring's axis point stands
    // A turret that stands somewhere else from one build to the next (kJumped of its circle) is a scene's camera: taken only once it has stood there for
    // kStood, or at once after a scripted scene (anew), during which it may have been turned.
    bool anew = true;
    float jumpTo = 0.0f, stood = 0.0f;
};
constexpr float kJumped = 0.35f, kStood = 1.0f;  // m, s
constexpr float kAway = 0.25f;  // m: past this (across, or up) the camera isn't the gunner's on this ring: a scene's, or numbers that don't hold
inline bool Away(const AxisFit& f) { return !(std::fabs(f.off) <= kAway) || !(std::fabs(f.tall) <= kAway); }
// The ring's axis point in the tank's frame as the fit has the main turret turned.
inline V3 RingAt(const AxisFit& f, const Mount& m) { return m.turret + mountgun::Turn(f.turret, m.ring - m.turret); }
// Whether a place read for the ring's axis (the tank's frame) is one it can have: on its circle, at its height.
inline bool OnCircle(const Mount& m, V3 at) {
    const V3 arm = m.ring - m.turret, d = at - m.turret;
    return mountgun::Finite(at) && std::fabs(std::sqrt(d.x * d.x + d.z * d.z) - std::sqrt(arm.x * arm.x + arm.z * arm.z)) < 0.05f && std::fabs(d.y - arm.y) < 0.05f;
}
// One view build: camera, the game camera's place in the tank's frame; gunYaw and pitch the gun's in that frame. Returns the axis's place in that frame.
// Away of the fit afterwards: the camera isn't the ring's (nothing learned from it). known: the axis's place as the game has it ("turretring", ringread.h; null: not read).
inline V3 FitAxis(AxisFit& f, const Mount& m, const mountgun::Geometry& g, V3 camera, float gunYaw, float pitch, float dt, const V3* known = nullptr) {
    const V3 arm = m.ring - m.turret;
    const float r = std::sqrt(arm.x * arm.x + arm.z * arm.z), home = mountgun::YawOf(arm);
    const V3 from = camera - CameraFromAxis(g, gunYaw, pitch) - m.turret;  // (the axis from the turret's, were there no lean)
    if (r < 0.01f || known) {
        // The ring on the vehicle itself, or its place read: it stands where it stands, and the camera only says whether this is the gunner's (its lean, and what that leaves).
        const V3 right = mountgun::Turn(gunYaw, {-1.0f, 0.0f, 0.0f}), at = known ? *known : m.ring, is = at - m.turret, left{from.x - is.x, 0.0f, from.z - is.z};
        f.stood = 0.0f;
        f.turret = r < 0.01f ? 0.0f : mountgun::Wrap(mountgun::YawOf(is) - home);  // (the fit goes on from here should the reading fail)
        f.lean = mountgun::Clamp(mountgun::Dot(left, right), -kLeanMost, kLeanMost);
        f.off = mountgun::Length(left - right * f.lean);
        f.tall = from.y - is.y;
        if (!Away(f))
            f.have = true, f.anew = false;
        return at;
    }
    const V3 d{from.x, 0.0f, from.z}, right = mountgun::Turn(gunYaw, {-1.0f, 0.0f, 0.0f});
    const float b = mountgun::Dot(d, right), c = mountgun::Dot(d, d) - r * r, disc = b * b - c;
    float lean = 0.0f, turret = f.turret;
    const float root = disc > 0.0f ? std::sqrt(disc) : 0.0f;
    const bool told = root > 0.35f * r;  // (the camera's right crosses the circle steeply enough to tell the two apart)
    if (told) {
        const float s1 = b - root, s2 = b + root;
        lean = std::fabs(s1) <= std::fabs(s2) ? s1 : s2;
    } else if (f.have) {
        const V3 was = mountgun::Turn(f.turret, {arm.x, 0.0f, arm.z});
        lean = mountgun::Dot(d - was, right);
    }
    lean = mountgun::Clamp(lean, -kLeanMost, kLeanMost);
    const V3 axis = d - right * lean;
    f.lean = lean;
    f.off = mountgun::Length(axis) - r;
    f.tall = from.y - arm.y;
    if (Away(f))
        return RingAt(f, m);
    if (told || !f.have || std::fabs(lean) >= kLeanMost)
        turret = mountgun::Wrap(mountgun::YawOf(axis) - home);
    const float moved = std::fabs(mountgun::Wrap(turret - f.turret)) * r;
    if (f.have && !f.anew && moved > kJumped) {
        f.stood = std::fabs(mountgun::Wrap(turret - f.jumpTo)) * r < 0.1f ? f.stood + dt : 0.0f;
        f.jumpTo = turret;
        if (f.stood < kStood) {
            f.off = moved;  // (Away)
            return RingAt(f, m);
        }
    }
    f.stood = 0.0f;
    if (!f.have || moved > kJumped) {
        f.turret = turret;
        f.have = true;
    } else {
        // Steady while the turret stands (the camera's shake and the place's own noise eased away), at once with it when it turns.
        const float gap = mountgun::Wrap(turret - f.turret), wide = std::fabs(gap) * r;
        const float share = mountgun::Clamp((wide - 0.01f) / 0.04f, 0.0f, 1.0f), tau = 0.25f + (0.01f - 0.25f) * share;
        f.turret = mountgun::Wrap(f.turret + gap * (dt > 0.0f ? 1.0f - std::exp(-dt / tau) : 0.0f));
    }
    f.anew = false;
    return RingAt(f, m);
}

// The eye: the gunner's place on the ring with the ring facing the body, up the tank's own up. axis: the ring's axis point in the world.
inline V3 EyeAt(V3 axis, V3 up, float bodyYaw, V3 eye) { return axis + Unlevel(up, mountgun::Turn(bodyYaw, eye)); }

// One view build as the seat has it (src/roofrun.cpp's BuildEye), for the frame's step.
struct Build {
    bool have = false;
    V3 camera;            // the game's camera's place, exactly as built (its key)
    V3 up{0.0f, 1.0f, 0.0f};
    V3 axis, eye;         // the ring's axis point and the picture's eye (the head's move not in it), the world
    float bodyYaw = 0.0f;
    bool hull = false;    // the tank read
    float hullYaw = 0.0f;
    bool gun = false;     // the gun's angles read
    bool late = false;    // ... by its own part alone, the game's camera too old for this build (a hitch): for the picture's arms, nothing steered or learned by it
    float gunYaw = 0.0f, gunPitch = 0.0f;  // the level frame's (radians)
};
// A point from the ring's axis (the world's axes) in the gun's own frame, from its pivot (the rows' frame: x left, y up, z along the barrel).
inline V3 InGun(const Build& b, const mountgun::Geometry& g, V3 fromAxis) {
    return mountgun::Tilt(-b.gunPitch, mountgun::Turn(-b.gunYaw, Level(b.up, fromAxis)) - g.pivot);
}
// ... and that frame in a head's own space (3x4 rows). rows: the head's right, up and back, eye: its place, both the world's.
inline void GunInHead(const Build& b, const mountgun::Geometry& g, const float* rows, const float* eye, float* out) {
    const V3 from = V3{eye[0], eye[1], eye[2]} - b.axis, at = InGun(b, g, from);
    for (int k = 0; k < 3; ++k) {  // (rigid: the head's axes in the gun's frame are the gun's in the head's, turned over)
        const V3 axis = InGun(b, g, from + V3{rows[k * 3], rows[k * 3 + 1], rows[k * 3 + 2]}) - at;
        float* row = out + 4 * k;
        row[0] = axis.x, row[1] = axis.y, row[2] = axis.z, row[3] = -mountgun::Dot(axis, at);
    }
}

// One view build of the game's worked out: what the builder's thread reads (src/roofrun.cpp's BuildEye), and what it makes of it.
struct BuildIn {
    V3 camera;             // the game's main camera's place
    bool scripted = false;  // ... one of its scripted cameras
    float bodyYaw = 0.0f;  // the body's yaw the picture is turned by
    bool gun = false;      // the weapon camera's rows (right, up, back) as the game wrote them, fresh
    float rows[9] = {};
    bool tank = false;     // the tank's transform read
    float m16[16] = {};
    bool ring = false;     // the ring's axis point as the game has it, the world's ("turretring", ringread.h)
    V3 ringAt;
    bool part = false;     // ... and which way the gun itself points (the world's), out of the same list: a blast shakes the camera on it, never the gun
    V3 ahead;
    double now = 0.0;
    float apart = 0.0f;    // his place on the ring: the gunner's, this much further round than the body, and moved by shift (the body's frame; turrethold.h)
    V3 shift;
};
constexpr double kAwayMost = 8.0;  // s: the camera off the ring this long with no scripted camera: the numbers don't hold here, the camera's own place taken
// The game's camera is rigid on its gun, and the picture's arms are told by it. A blast right by the tank shakes it alone, by up to 8 degrees: this far (degrees) off the way the gun's
// own part points, and further than so many builds' turning of it (the camera's rows are the build's before), and it's the gun's own part that is believed, till the camera has been back
// on it so long (s). After a hitch too, whose picture comes with the camera's rows too old to be believed.
constexpr float kShaken = 0.6f, kShakenBy = 1.5f;
constexpr double kShakenFor = 0.3;
struct Builder {
    AxisFit fit;
    AxisFit guess;  // (with the ring read: what the camera alone would have said, for the log)
    double partAt = -1.0;  // the gun's own part last read ...
    V3 partWas;            // ... pointing this way, ...
    float partStep = 0.0f;  // ... turned by so much since the build before (degrees)
    double shakenAt = -1e30;  // the camera last seen off it
    double lastAt = -1.0;
    double awayAt = -1.0;  // off the ring since
    bool cameraOnly = false;
};
struct Seen {
    Build b;
    bool scripted = false;
    bool away = false;      // the player's camera, but not at the gunner's place on the ring: a scene with an ordinary camera
    bool cameraOnly = false;
    float turret = 0.0f, lean = 0.0f, off = 0.0f, tall = 0.0f;  // the fit's
    bool ringRead = false;     // the ring's place the game's own ...
    float guessOff = 0.0f;     // ... and how far from it the camera's guess has it (m)
    float shaken = 0.0f;       // the game's camera turned away from the gun it stands on (degrees; "turretring" with the gun's own part read) ...
    bool part = false;         // ... so far that the way the gun points was taken from its own part
};
inline Seen BuildStep(Builder& s, const Mount& mount, const mountgun::Geometry& g, const BuildIn& in) {
    Seen out;
    Build& r = out.b;
    const float dt = s.lastAt >= 0.0 && in.now > s.lastAt ? static_cast<float>(in.now - s.lastAt < 0.1 ? in.now - s.lastAt : 0.1) : 0.0f;
    s.lastAt = in.now;
    r.camera = in.camera;
    r.bodyYaw = in.bodyYaw;
    out.scripted = in.scripted;
    s.fit.anew = s.fit.anew || in.scripted, s.guess.anew = s.guess.anew || in.scripted;
    if (!in.scripted && mountgun::Finite(in.camera)) {
        Hull h;
        const bool part = in.part && std::fabs(mountgun::Length(in.ahead) - 1.0f) < 0.01f;
        r.gun = in.gun || part, r.late = part && !in.gun;
        r.hull = in.tank && HullOf(in.m16, in.camera, h);
        if (r.hull) {
            r.up = h.y;
            r.hullYaw = mountgun::YawOf(Level(h.y, h.z));  // (in the frame the gun's yaw is in)
        }
        V3 ahead{-in.rows[6], -in.rows[7], -in.rows[8]};
        if (in.gun)
            GunAngles(r.up, in.rows, r.gunYaw, r.gunPitch);
        if (part) {
            const auto apart = [](V3 a, V3 b) { return 2.0f * std::asin(mountgun::Clamp(0.5f * mountgun::Length(a - b), 0.0f, 1.0f)) / kDeg; };
            if (s.partAt < 0.0 || in.now - s.partAt > 0.004)  // (once a build)
                s.partStep = s.partAt < 0.0 ? 0.0f : apart(in.ahead, s.partWas), s.partWas = in.ahead, s.partAt = in.now;
            out.shaken = in.gun ? apart(in.ahead, ahead) : 0.0f;
            if (out.shaken > kShaken + kShakenBy * s.partStep)
                s.shakenAt = in.now;
            if (!in.gun || in.now - s.shakenAt < kShakenFor) {
                ahead = in.ahead, out.part = true;
                const V3 level = Level(r.up, ahead);
                r.gunYaw = mountgun::YawOf(level), r.gunPitch = mountgun::PitchOf(level);
            }
        }
        if (r.gun && r.hull) {
            const V3 inHull{mountgun::Dot(ahead, h.x), mountgun::Dot(ahead, h.y), mountgun::Dot(ahead, h.z)};
            const V3 read = in.ring ? IntoHull(h, in.ringAt) : V3{};
            out.ringRead = in.ring && OnCircle(mount, read);
            const V3 ring = FitAxis(s.fit, mount, g, IntoHull(h, in.camera), mountgun::YawOf(inHull), mountgun::PitchOf(inHull), dt, out.ringRead ? &read : nullptr);
            if (out.ringRead)
                out.guessOff = mountgun::Length(FitAxis(s.guess, mount, g, IntoHull(h, in.camera), mountgun::YawOf(inHull), mountgun::PitchOf(inHull), dt) - read);
            out.away = Away(s.fit) && !s.cameraOnly;
            if (!out.away) {
                s.awayAt = -1.0;
                if (!s.cameraOnly) {
                    r.axis = OutOfHull(h, ring);
                    r.have = true;
                }
            } else if (s.awayAt < 0.0) {
                s.awayAt = in.now;
            } else if (in.now - s.awayAt >= kAwayMost) {
                s.cameraOnly = true;
                out.away = false;
            }
            out.turret = s.fit.turret, out.lean = s.fit.lean, out.off = s.fit.off, out.tall = s.fit.tall;
        } else if (r.hull && s.fit.have && !s.cameraOnly) {
            r.axis = OutOfHull(h, RingAt(s.fit, mount));  // (the gun not read this build: the ring stands where it was on the tank)
            r.have = true;
        }
        if (!r.have && !out.away && r.gun) {
            r.axis = in.camera - Unlevel(r.up, CameraFromAxis(g, r.gunYaw, r.gunPitch));
            r.have = true;
        }
        out.cameraOnly = s.cameraOnly;
    }
    if (r.have)
        r.eye = EyeAt(r.axis, r.up, r.bodyYaw + in.apart, g.eye) + Unlevel(r.up, mountgun::Turn(r.bodyYaw, in.shift));
    r.have = r.have && mountgun::Finite(r.eye) && mountgun::Finite(r.axis);
    return out;
}

// ------------------------------------------------------------------ weapon.txt ------------------------------------------------------------------

// "roofgun 0/1" (1, the default: the seat as here; 0: as before it), "rooflog 1" (a line a second in the seat), and "roofplace a b c [d e f]": metres added
// to the grips' place (a outward, b up, c ahead, both alike) and to the eye's (d to the left, e up, f ahead), live.
struct Words {
    bool on = true;
    bool log = false;
    float grips[3] = {};
    float eye[3] = {};
    turrethold::Way way;  // (turretwords.h's, put in by the caller)
    bool all = true;      // ... "turretall": every gun of kMounts, not the tank's alone
};
inline bool SameWords(const Words& a, const Words& b) {
    return a.on == b.on && a.log == b.log && std::memcmp(a.grips, b.grips, sizeof(a.grips)) == 0 && std::memcmp(a.eye, b.eye, sizeof(a.eye)) == 0;
}
// Read from weapon.txt's whole text (null: no file) before its reader goes line by line; the lines are blanked out, so no other word finds itself in them.
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        bool own = true;
        int v = 1;
        if (const char* at = weaponwords::WordAt(line, "roofgun")) {
            std::sscanf(at + 7, "%d", &v);
            w.on = v != 0;
        } else if (const char* log = weaponwords::WordAt(line, "rooflog")) {
            std::sscanf(log + 7, "%d", &v);
            w.log = v != 0;
        } else if (const char* place = weaponwords::WordAt(line, "roofplace")) {
            float f[6] = {};
            const int got = std::sscanf(place + 9, "%f %f %f %f %f %f", &f[0], &f[1], &f[2], &f[3], &f[4], &f[5]);
            for (int i = 0; i < 6; ++i)
                if (i < got && std::isfinite(f[i]))
                    (i < 3 ? w.grips[i] : w.eye[i - 3]) = mountgun::Clamp(f[i], -0.5f, 0.5f);
        } else {
            own = false;
        }
        if (own)
            std::memset(line, ' ', n);
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return w;
}

// The seat's geometry: the gun's rows with the words' moves on them. False while a row isn't there.
inline int GunOf(int mount) {
    if (mount < 0 || mount >= kMountCount)
        return -1;
    for (int i = 0; i < mountgun::kRoofGunCount; ++i)
        if (mountgun::SameText(mountgun::kRoofGuns[i].m[mountgun::kRowVehicle].text, kMounts[mount].vehicle))
            return i;
    return -1;
}
inline bool GeometryOf(int mount, const Words& w, mountgun::Geometry& out) {
    const int gun = GunOf(mount);
    if (gun < 0 || !mountgun::GeometryOf(mountgun::kRoofGuns[gun], out))
        return false;
    out.handle[0] = out.handle[0] + V3{w.grips[0], w.grips[1], w.grips[2]};
    out.handle[1] = out.handle[1] + V3{-w.grips[0], w.grips[1], w.grips[2]};
    out.eye = out.eye + V3{w.eye[0], w.eye[1], w.eye[2]};
    return true;
}

// ------------------------------------------------------------------ the steering ------------------------------------------------------------------

// The mouse's rows: the Humvee's (R5, 2026-12-02), whose two rotation bodies are this gun's in every number (mass, inertia, momentum, damping, force) but
// the limits and the world lock. Learned on from what the gun does (AngleStep), and each axis's way turned round if it answers the other way (a player's
// inverted vehicle mouse).
constexpr float kPerCount[2] = {0.1083f, 0.1085f};  // degrees a count (the pitch's 2026-12-23: 48 counts 5.20 degrees, 144 15.6)
constexpr float kPitchBefore = 0.105f;              // ... and before that day ("turrethold 0")
constexpr float kMouseDelay = 0.045f;              // s
constexpr float kMouseSign[2] = {1.0f, -1.0f};

struct Steer {
    mountgun::AngleRows rows[2];
    mountgun::AngleAxis axis[2];
    int turned[2] = {};              // times each axis's way was turned round
    double waitUntil[2] = {-1e30, -1e30};
    double stopAt[2] = {-1.0, -1.0};  // when each axis last found a stop ("turrethold")
    float shown[2] = {};             // of all that was asked of each axis, what the gun should have made by now (degrees)
    // The hull's turn as the ring takes it: share (0 none, the ring's heading the world's; 1 all of it) of every turn of the hull summed up (carried,
    // radians), taken off the gun's yaw and its target alike before the steering's law, so a turning tank is neither an answer nor a fault.
    float share = 1.0f;
    float carried = 0.0f;
    bool haveHull = false, haveGun = false;
    float lastHull = 0.0f, lastGun = 0.0f;
    // Learned by windows: the gun's turn less the turn asked of it (its answer's time ago) against the hull's.
    double windowAt = 0.0;
    float windowGun = 0.0f, windowHull = 0.0f, windowAsked = 0.0f;
    bool haveAsked = false;
    double sumAA = 0.0, sumAH = 0.0, sumHH = 0.0, sumAG = 0.0, sumHG = 0.0;  // (asked, hull, gun: degrees, the older windows fading)
    int judged = 0;                  // windows with a turn of the hull in them
    float hullRate = 0.0f;           // degrees a second, smoothed: the target led by what the hull will have turned when a count shows
    bool shareKnown = false;
    double lastAt = -1.0, turnedAt = -1e30;  // the last step; the hull last seen turning
    bool mixed = false;              // the hull turned since the yaw last rested: its answer can't be told from the hull's part in it
    float tipSeen = 0.0f, tipWent = 0.0f;  // the vehicle's tipping the gun's way as last seen (radians), and all of it since the pitch last rested, there and back (degrees)
    float lastPitch = 0.0f;                // ("turrethold": the gun's as last believed, with lastGun)
    double oddAt = -1.0, firedAt = -1e30;  // readings that aren't believed yet, since when; the gun last seen firing
    int odd = 0, begun = 0;                // ... how many of them; how often the gun had been moved by something else (for the log)
    turrethold::Sweeps sweeps;             // ("turrethold": what a count is worth, told by whole sweeps)
};
// What a seat learned of the mouse's answer, kept for the next (a life, a seat change): only the first push ever has to be a probe.
struct Answer {
    bool known[2] = {};
    float gain[2] = {1.0f, 1.0f}, sign[2] = {kMouseSign[0], kMouseSign[1]};
    float share = 1.0f;
    bool shareKnown = false;
};
inline void Learned(Answer& a, const Steer& s) {
    for (int i = 0; i < 2; ++i)
        if (s.axis[i].confirmed) {
            a.known[i] = true;
            a.gain[i] = s.axis[i].gain;
            a.sign[i] = s.rows[i].sign;
        }
    if (s.shareKnown)
        a.share = s.share, a.shareKnown = true;
}
inline void StartSteer(Steer& s, const mountgun::Geometry& g, const Answer& a) {
    s = Steer{};
    for (int i = 0; i < 2; ++i) {
        s.rows[i].perCount = kPerCount[i] * static_cast<float>(seatmouse::Start());  // (a player's very slow mouse for vehicles: seatmouse.h)
        s.rows[i].delay = kMouseDelay;
        s.rows[i].sign = a.sign[i];
        s.axis[i].gain = a.gain[i];
        s.axis[i].confirmed = a.known[i];
    }
    s.share = a.share, s.shareKnown = a.shareKnown;
    s.rows[1].lo = g.pitchMin / kDeg;
    s.rows[1].hi = g.pitchMax / kDeg;
}

// What "turrethold" itself says of the steering, as a seat begins and as the word changes in it: the count's angle, and the ring's share of its vehicle's turning
// by the ring's own data.
inline void SteerWay(Steer& s, bool keeps, bool word) {
    s.rows[1].perCount = (word ? kPerCount[1] : kPitchBefore) * static_cast<float>(seatmouse::Start());
    if (word)
        s.share = keeps ? 0.0f : 1.0f, s.shareKnown = true;
}

struct SteerIn {
    double now = 0.0;
    bool gun = false;  // the gun read this frame
    float gunYaw = 0.0f, gunPitch = 0.0f;        // radians, the level frame's
    bool hull = false;
    float hullYaw = 0.0f;
    float targetYaw = 0.0f, targetPitch = 0.0f;  // where it's wanted
    bool yaw = false, pitch = false;             // which axes may be asked anything
    bool held = false;                           // a hand on the gun (else: brought back where it was left)
    bool keep = false;                           // "turrethold": its own rules (turrethold.h)
    bool fires = false;                          // the gun fires: its kicks are no answer to the mouse
    float tip = 0.0f;                            // how far the vehicle tips the gun's way (radians), for them
};
struct SteerOut {
    int counts[2] = {};
    float gap[2] = {};  // degrees
    mountgun::SteerStop stopped[2] = {mountgun::SteerStop::kNone, mountgun::SteerStop::kNone};  // an axis that began again this frame, and why
};
constexpr double kStopWait = 1.0;     // s: an axis that didn't answer asks nothing for this long, then begins again
constexpr double kShareWindow = 0.25;  // s
constexpr float kMeanLate = 0.025f;    // s past the count's delay: when, on the whole, a turn asked is made (R5: 85% within 0.05 s, so eased in like this)
constexpr float kFollow = 0.2f;        // s: where the gun will stand is drawn to what it shows in this time, on the move as at rest
constexpr float kHullTurns = 1.5f;     // degrees a second: under it the tank stands or drives straight
constexpr double kHullClear = 0.3;     // s after its turning till the gun's answer is the mouse's alone again
constexpr float kSweepHull = 6.0f;     // degrees a second: a sharper turn of the vehicle's, and a sweep says nothing of the mouse's
constexpr float kTipStill = 0.05f;     // degrees: the vehicle's tipping under this is none
constexpr float kFrameLate = 0.012f;   // s: from the build that read the gun to the count's sending
// A reading further from the last than any count of ours explains isn't the gun's (a hitch, another camera's rows for a picture) or not our doing (a blow): for a moment it isn't believed,
// and if it stays so the steering begins again from there, with nothing judged by it. (2026-12-23, Thunder Run: one such picture had turned both axes' way round, and for two seconds
// the gun ran away from the hands.)
constexpr float kOddTurn = 1.2f, kOddFires = 2.0f;  // degrees
constexpr double kOddFor = 0.10, kKickFor = 0.3;    // s
// The gun's yaw answers two things at once, the mouse (degrees a count, not known before the first push) and the tank's turning (the share). Each is learned
// only where the other can't be mistaken for it: the share from what the gun did with nothing asked, or with the mouse's answer known, or both at once where
// the hand's own moves and the tank's differ enough to tell them apart; the mouse's answer by the law's own judgments while the tank doesn't turn, or once the
// share is known. Till then the row's numbers are taken, and whatever they miss is made good from what the gun shows (kFollow).
inline SteerOut SteerStep(Steer& s, const SteerIn& in, const mountgun::AngleRules& rules = mountgun::AngleRules{}) {
    SteerOut out;
    if (!in.gun) {
        for (mountgun::AngleAxis& x : s.axis) {
            x.haveCommand = false;  // (no reading: begun again where the gun stands at the next, as mountgun::SeatAngleSteer)
            x.carry = 0.0f;
            x.lows = 0;
        }
        s.haveGun = s.haveHull = false;
        s.haveAsked = false;
        s.oddAt = -1.0;
        return out;
    }
    const float turned = in.hull && s.haveHull ? mountgun::Wrap(in.hullYaw - s.lastHull) : 0.0f;
    if (in.fires)
        s.firedAt = in.now;
    const bool kicks = in.now - s.firedAt < kKickFor;
    if (in.keep && s.haveGun && s.axis[0].haveCommand && s.axis[1].haveCommand) {
        const float went[2] = {std::fabs(mountgun::Wrap(in.gunYaw - s.lastGun)) / kDeg, std::fabs(in.gunPitch - s.lastPitch) / kDeg};
        const float others[2] = {std::fabs(turned) / kDeg, std::fabs(in.tip - s.tipSeen) / kDeg};
        bool odd = false;
        for (int i = 0; i < 2; ++i) {
            const mountgun::AngleAxis& x = s.axis[i];
            float then = x.restAsked;
            mountgun::AskedThen(x, s.lastAt - s.rows[i].delay - 0.15, then);
            odd = odd || went[i] > (kicks ? kOddFires : kOddTurn) + 1.5f * std::fabs(x.asked - then) + others[i];
        }
        if (odd) {
            s.oddAt = s.oddAt < 0.0 ? in.now : s.oddAt;
            ++s.odd;
            if (in.now - s.oddAt < kOddFor)
                return out;
            ++s.begun;
            for (mountgun::AngleAxis& x : s.axis)
                x.haveCommand = false, x.window = false, x.carry = 0.0f, x.lows = 0;
            s.haveAsked = false;
        }
        s.oddAt = -1.0;
    }
    s.lastPitch = in.gunPitch;
    const float dt = s.lastAt >= 0.0 && in.now > s.lastAt ? static_cast<float>(in.now - s.lastAt) : 0.0f;
    s.lastAt = in.now;
    if (dt > 0.0f && std::fabs(turned) > kHullTurns * kDeg * dt)
        s.turnedAt = in.now;
    s.hullRate = dt > 0.0f && dt < 0.25f ? s.hullRate + (turned / kDeg / dt - s.hullRate) * (1.0f - std::exp(-dt / 0.05f)) : 0.0f;
    s.mixed = in.now - s.turnedAt < kHullClear || (s.mixed && !s.axis[0].rested);
    // The vehicle's tipping (a slope, a bump) moves the gun up and down with no count sent, all of it or a part: so much of the pitch's turn since it last rested
    // may be none of the mouse's. The whole way of it, there and back: over a bump it ends where it began, the gun does not (2026-12-23: twice a count's worth learned).
    if (const float went = std::fabs(in.tip - s.tipSeen) / kDeg; went > kTipStill)
        s.tipSeen = in.tip, s.tipWent += went;
    if (!s.axis[1].haveCommand || s.axis[1].rested)
        s.tipWent = 0.0f;
    const float tipped = in.keep ? s.tipWent : 0.0f;
    // One mouse, one measure: with the heading's answer known a count up and down is worth what it is sideways, whatever the ground made of the pitch's own.
    if (in.keep && s.axis[0].confirmed && s.axis[1].rested)
        s.axis[1].gain = s.axis[0].gain;
    // The share: what the hull's turns did to the gun beside what it was asked.
    if (s.haveGun && in.hull && s.haveHull) {
        s.windowGun += mountgun::Wrap(in.gunYaw - s.lastGun);
        s.windowHull += turned;
        if (in.now - s.windowAt >= kShareWindow) {
            float asked = 0.0f;
            const bool known = mountgun::AskedThen(s.axis[0], in.now - s.rows[0].delay - kMeanLate, asked);
            if (known && s.haveAsked && std::fabs(s.windowHull) > 0.3f * kDeg) {
                const double a = asked - s.windowAsked, h = s.windowHull / kDeg, g = s.windowGun / kDeg;
                s.sumAA = 0.85 * s.sumAA + a * a, s.sumAH = 0.85 * s.sumAH + a * h, s.sumHH = 0.85 * s.sumHH + h * h;
                s.sumAG = 0.85 * s.sumAG + a * g, s.sumHG = 0.85 * s.sumHG + h * g;
                ++s.judged;
                if (s.sumHH > 1.0 && !in.keep) {  // ("turrethold": the ring's own data says what it takes: Sitting's answer)
                    mountgun::AngleAxis& x = s.axis[0];
                    double share = (s.sumHG - s.sumAH) / s.sumHH;  // (the mouse's answer as known)
                    const double det = s.sumAA * s.sumHH - s.sumAH * s.sumAH;
                    if (x.confirmed || s.sumAA < 0.02) {
                        s.shareKnown = true;
                    } else if (s.judged >= 4 && s.sumAA > 4.0 && det > 0.2 * s.sumAA * s.sumHH) {
                        // (gun = gain * asked + share * hull, both unknown)
                        const double gain = (s.sumAG * s.sumHH - s.sumHG * s.sumAH) / det;
                        if (gain > 0.2 && gain < 5.0) {
                            share = (s.sumHG * s.sumAA - s.sumAG * s.sumAH) / det;
                            x.gain = mountgun::Clamp(x.gain * static_cast<float>(gain), rules.gainLow, rules.gainHigh);
                            x.confirmed = s.shareKnown = true;
                            s.sumAA = s.sumAH = s.sumHH = s.sumAG = s.sumHG = 0.0;
                        }
                    } else if (s.judged >= 3 && share > 1.2) {
                        // (more than all of the tank's turning asked to stand still: a count turns less than taken)
                        x.gain = mountgun::Clamp(x.gain / static_cast<float>(share), rules.gainLow, rules.gainHigh);
                        s.sumAA = s.sumAH = s.sumHH = s.sumAG = s.sumHG = 0.0;
                    }
                    s.share = share < 0.15 ? 0.0f : share > 0.85 ? 1.0f : static_cast<float>(share);
                }
            }
            s.windowAsked = asked;
            s.haveAsked = known;
            s.windowAt = in.now;
            s.windowGun = s.windowHull = 0.0f;
        }
    } else {
        s.windowAt = in.now;
        s.windowGun = s.windowHull = 0.0f;
        s.haveAsked = false;
    }
    s.carried += s.share * turned;
    s.haveHull = in.hull, s.lastHull = in.hullYaw;
    s.haveGun = true, s.lastGun = in.gunYaw;
    const float lead = s.share * s.hullRate * (s.rows[0].delay + kMeanLate + kFrameLate);  // (what the hull will have carried it by when a count shows)
    const float games[2] = {(in.gunYaw - s.carried) / kDeg, in.gunPitch / kDeg};
    const float targets[2] = {(in.targetYaw - s.carried) / kDeg - lead, in.targetPitch / kDeg};
    const bool may[2] = {in.yaw, in.pitch};
    for (int i = 0; i < 2; ++i) {
        mountgun::AngleAxis& x = s.axis[i];
        mountgun::AngleRules way = rules;
        if (i == 0 && s.mixed && (x.confirmed || !s.shareKnown)) {
            way.guards = false;  // (nothing judged of the mouse while the tank turns)
            x.window = false;
        }
        if (in.keep && kicks && x.confirmed)
            way.guards = false, x.window = false;  // (nor while it fires: each shot pushes the gun, and what we send against that shows as no turn at all)
        const float slack = i == 1 ? tipped : 0.0f;
        way.probeAnswer += slack, way.judgeTurn = std::fmax(way.judgeTurn, 10.0f * slack);
        if (!in.held)
            way.probeMost = 1.0f, way.judgeTurn = std::fmax(0.8f, 10.0f * slack);  // (nobody's hand on it: half the first push)
        if (in.keep)  // (never less than half a count: under it a still gun goes one there and one back for ever, on a faster mouse or a count taken for more than it is)
            way.deadband = std::fmax(way.deadband, 0.55f * s.rows[i].perCount * x.gain);
        if (in.keep && x.confirmed)
            x.window = false;  // (a mouse's count doesn't change on the way: judged at rest alone, what is missed meanwhile made good all the same)
        if (in.keep) {
            const float asked = x.restAsked, worth = turrethold::TellOnTheMove(x, s.rows[i].delay, games[i], in.now, i == 0, way, slack);
            s.shown[i] = worth == 1.0f ? s.shown[i] : asked + (s.shown[i] - asked) * worth;
            turrethold::ForgetStop(x, s.stopAt[i], in.now);
        }
        if (x.haveCommand && x.rested) {
            // At rest it stands where it stands (the tank's turning carries it on).
            x.angle += i == 0 ? mountgun::WrapDegrees(games[i] - x.angle) : games[i] - x.angle;
            x.command = x.restAngle = x.angle;
            x.restAsked = s.shown[i] = x.asked;
        } else if (!x.haveCommand) {
            s.shown[i] = x.asked;
        }
        const mountgun::AngleOut o = mountgun::AngleStep(x, s.rows[i], targets[i], games[i], in.now, i == 0, may[i] && in.now >= s.waitUntil[i], way);
        out.counts[i] = o.counts;
        out.gap[i] = o.gap;
        // On the move: where it will stand drawn to what it shows (all but what's asked and not made yet), so nothing that moves it stays unseen till a rest.
        // What the answer's own lag may explain is left (a hundredth of a second of the move), or a clean sweep would end beside its place.
        float then = 0.0f;
        if (dt > 0.0f && mountgun::AskedThen(x, in.now - s.rows[i].delay, then)) {
            s.shown[i] += (then - s.shown[i]) * (1.0f - std::exp(-dt / kMeanLate));
            const float missed = x.angle - (x.command - (x.asked - s.shown[i])), allowed = 0.1f + 0.4f * std::fabs(then - s.shown[i]);
            if ((x.confirmed || !way.guards || (in.keep && i == 1)) && !x.rested && std::fabs(missed) > allowed)
                x.command += (missed - std::copysign(allowed, missed)) * mountgun::Clamp(dt / kFollow, 0.0f, 1.0f);
        }
        // (a ring that keeps its heading, or whose vehicle's turning is taken off, can be told while it drives through a bend; not in a sharp turn, whose last pictures aren't taken off yet)
        if (in.keep && i == 0)
            turrethold::TellBySweeps(s.sweeps, x, s.rows[i].delay, in.now, dt > 0.0f && !kicks && std::fabs(s.hullRate) < kSweepHull, way);
        if (s.axis[i].stop != mountgun::SteerStop::kNone) {
            // Never the end of the seat's steering here: a wrong way is the player's own inverted mouse (turned round and begun again), no answer a moment
            // the game took no input in (begun again after kStopWait).
            out.stopped[i] = s.axis[i].stop;
            out.counts[i] = 0;
            mountgun::AngleAxis fresh;
            if (s.axis[i].stop == mountgun::SteerStop::kWrongWay) {
                s.rows[i].sign = -s.rows[i].sign;
                ++s.turned[i];
                // (What was sent the wrong way still shows for a moment: begun again once it has, or its end would be taken for the new way's.)
                s.waitUntil[i] = in.now + (s.turned[i] > 2 ? kStopWait : static_cast<double>(s.rows[i].delay + rules.shownAfter));
            } else {
                s.waitUntil[i] = in.now + (in.keep ? turrethold::kStopWait : kStopWait);
                fresh.gain = s.axis[i].gain;  // (what was learned stands)
                fresh.confirmed = s.axis[i].confirmed;
            }
            s.axis[i] = fresh;
            s.shown[i] = 0.0f;
            s.haveAsked = false;
        }
    }
    return out;
}

// ------------------------------------------------------------------ the seat's frame ------------------------------------------------------------------

constexpr float kLeftDrift = 0.5f;   // degrees: a gun nobody holds is brought back once the tank has carried it this far from where it was left ...
constexpr float kLeftClose = 0.12f;  // ... to within this
constexpr double kSettle = 0.2;      // s: the last counts' gap still closed after the hand is off
constexpr float kFacedAway = 30.0f;  // degrees: a scene that left the gun this far from where it began: the body faces it again
// The target's smoothing: a hand's shake on a 0.3 m lever is a degree or two of gun, but it must follow at once when the hands move.
inline constexpr mountgun::SmoothRules kSmooth{3.0f, 6.0f, 1.5f};

struct Hand {
    bool tracked = false;
    V3 at;                 // from the head's middle, in the room (OpenXR's: x right, y up, z back; metres)
    bool squeezed = false;
};
struct In {
    double now = 0.0;
    float dt = 0.0f;
    bool scripted = false;   // the game's own scripted camera, or its scene
    Build build;             // the newest view build (have false: none fresh)
    bool haveHead = false;   // where that build's picture had the head's middle, from the ring's axis, in the body's own frame (HeadInBody)
    V3 head;
    Hand hand[2];
    float stick = 0.0f;      // the stick's turn this frame (radians, left positive: as on foot)
    bool steer = false;      // the game takes the mouse: its window in front, its zoom off
    turrethold::Way way;     // (turrethold.h: all off, as before 2026-12-23)
    float pull[2] = {};      // each trigger
    bool recentred = false;  // the room moved under him this frame, and turned by roomTurned (left positive)
    bool jumped = false;     // his head is elsewhere in it from one frame to the next with no recenter (a hitch, the tracking's own jump): the hands' places alone
    float roomTurned = 0.0f;
};
struct Out {
    bool on = false;         // the picture the seat's: the body's yaw, the eye by the build
    int counts[2] = {};
    bool took[2] = {}, letGo[2] = {};
    turrethold::Why why[2] = {turrethold::Why::kNone, turrethold::Why::kNone};  // why it let go
    bool faced = false;      // the body took the gun's heading this frame (the seat's start, or a scene that turned the gun)
    bool sceneOver = false;
    float gap[2] = {};
    mountgun::SteerStop stopped[2] = {mountgun::SteerStop::kNone, mountgun::SteerStop::kNone};
    float apart = 0.0f;      // where he stands for the next builds (BuildIn's)
    V3 shift;
};
struct Seat {
    mountgun::Geometry geo;
    bool facing = false;     // the body's yaw known
    float bodyYaw = 0.0f;    // the world's heading
    mountgun::Holds holds;
    bool haveAnswer = false;
    float answerYaw = 0.0f, answerPitch = 0.0f;
    mountgun::Smooth smoothYaw, smoothPitch;
    Steer steer;
    float gunYaw = 0.0f, gunPitch = 0.0f;  // as last read
    bool haveGun = false;
    bool stickWaits = true;  // the stick held since before the seat or the scene: nothing till it's let go
    bool scene = false;
    bool sceneGun = false;
    float sceneYaw = 0.0f;   // the gun's heading as the scene began
    bool haveLeft = false;   // the gun as it was left, and the tank's heading then
    float leftYaw = 0.0f, leftHull = 0.0f;
    float hullMoved = 0.0f;  // radians: all of the tank's turning, either way, since the gun was last where it was left
    bool bringing = false;
    double settleUntil = -1.0;
    turrethold::State hands;
};
// A seat begins: the grips squeezed and the stick held already count for nothing till let go (HoldStep takes a fresh squeeze alone).
inline void Start(Seat& s, const mountgun::Geometry& g, const Answer& a = Answer{}) {
    s = Seat{};
    s.geo = g;
    s.holds.was[0] = s.holds.was[1] = true;
    StartSteer(s.steer, g, a);
}
inline bool Holding(const Seat& s) { return s.holds.hold[0].on || s.holds.hold[1].on; }

// Where a build's picture had the head from the ring's axis, in the body's frame (so the stick's turn since carries it): headEye the middle of its two eyes.
inline V3 HeadInBody(const Build& b, V3 headEye) { return mountgun::Turn(-b.bodyYaw, Level(b.up, headEye - b.axis)); }
// A hand from the ring's axis in the level frame: the head's place there, and the hand from the head as the room has it (its straight ahead the body's).
inline V3 HandFromAxis(V3 head, V3 up, float bodyYaw, V3 fromHead) {
    return mountgun::Turn(bodyYaw, head) + Level(up, mountgun::Turn(bodyYaw, {-fromHead.x, fromHead.y, -fromHead.z}));
}
// A point from the ring's axis in the level frame as the room has it from the head (HandFromAxis undone): where a player finds the grips (the log's).
inline V3 RoomFromHead(V3 head, V3 up, float bodyYaw, V3 fromAxis) {
    const V3 v = mountgun::Turn(-bodyYaw, Unlevel(up, fromAxis - mountgun::Turn(bodyYaw, head)));
    return {-v.x, v.y, -v.z};
}

// How far each hand is from the nearer handle as the gun is, with nothing taken off.
inline float FromHandle(const Seat& s, V3 fromAxis) {
    return std::fmin(mountgun::Length(fromAxis - mountgun::HandleAt(s.geo, V3{}, 0, s.gunYaw, s.gunPitch)),
                     mountgun::Length(fromAxis - mountgun::HandleAt(s.geo, V3{}, 1, s.gunYaw, s.gunPitch)));
}
// The hands on the grips by turrethold.h's rules. n: their places for the solve, about geo's axis (his own place on the ring with way.centre); head: the
// head from the ring's axis, in the body's frame. False: a recenter's pictures still under way, nothing to be solved from the hands yet.
inline bool HoldOn(Seat& s, const In& in, V3 up, V3& head, mountgun::HandsNow& n, mountgun::Geometry& geo, Out& out) {
    turrethold::State& h = s.hands;
    if (in.way.keep && (in.recentred || in.jumped) && Holding(s)) {
        // He, his hands and the gun turned in the room as one: his heading takes up the room's own turn, and nothing is lost. A hand not seen just now is where
        // it was, in the room as it is.
        if (in.recentred) {
            s.bodyYaw = mountgun::Wrap(s.bodyYaw - in.roomTurned);
            for (turrethold::Grip& grip : h.grip) {
                const V3 at = mountgun::Turn(in.roomTurned, {-grip.at.x, grip.at.y, -grip.at.z});
                grip.at = {-at.x, at.y, -at.z};
            }
        }
        h.settleAt = in.now + turrethold::kResettle;
    }
    const V3 fromAxis = head;
    if (in.way.centre) {
        // Everything about his own place on the ring, which goes round with the gun: the head from it is his own lean in the room.
        geo = turrethold::FromHisPlace(s.geo);
        head = in.haveHead && in.build.have ? head - mountgun::Turn(-in.build.bodyYaw, Level(in.build.up, in.build.eye - in.build.axis)) : V3{};
    }
    turrethold::HandIn g[2];
    bool on[2];
    for (int i = 0; i < 2; ++i) {
        turrethold::Grip& grip = h.grip[i];
        on[i] = s.holds.hold[i].on;
        g[i].tracked = in.hand[i].tracked && mountgun::Finite(in.hand[i].at);
        g[i].squeezed = in.hand[i].squeezed;
        g[i].pull = in.pull[i];
        if (g[i].tracked)
            grip.at = in.hand[i].at, grip.haveAt = true;
        n.tracked[i] = g[i].tracked || (in.way.keep && grip.haveAt);
        n.at[i] = HandFromAxis(head, up, s.bodyYaw, grip.at);
        if (g[i].tracked)
            g[i].apart = FromHandle(s, HandFromAxis(fromAxis, up, s.bodyYaw, grip.at));
    }
    const turrethold::GripOut o = turrethold::GripStep(h, g, on, s.holds.was, in.way, in.now);
    const bool ahead = in.way.keep && Holding(s) && s.haveAnswer;  // (the hands' own gun, which the game's is on its way to: a second hand moves nothing)
    const float yaw = ahead ? s.answerYaw : s.gunYaw, pitch = ahead ? s.answerPitch : s.gunPitch;
    bool settled = true;
    if (h.settleAt >= 0.0) {
        settled = in.now >= h.settleAt || !Holding(s);
        if (settled) {
            // Every hand's place taken for true again, the gun where it was.
            mountgun::Holds fresh;
            for (int i = 0; i < 2; ++i)
                if (on[i])
                    mountgun::Take(fresh.hold, i, n.at[i], geo, V3{}, yaw, pitch, s.bodyYaw, true);
            s.holds = fresh;
            h.settleAt = -1.0;
        }
    }
    for (int i = 0; i < 2; ++i)
        n.squeezed[i] = o.hold[i];
    mountgun::HoldRules rules;
    rules.letGo = in.way.keep ? 0.0f : mountgun::kLetGo;
    rules.own = in.way.keep;  // (each hand its own handle: the game's left hand is drawn on the left one)
    const mountgun::HoldEvents e = mountgun::HoldStep(s.holds, n, geo, V3{}, yaw, pitch, s.bodyYaw, rules);
    // One of two hands opens: the gun stays where the two had it, the other's hold taken afresh there. (Both on it, it follows the middle of them, whatever their spread has changed since they took it;
    // by the other's own old take it hopped by that as the one opened: 1 to 2 degrees for 2 cm, the truck's gun on 2026-12-23 14:34:12.)
    for (int i = 0; i < 2; ++i)
        if (ahead && on[0] && on[1] && settled && e.letGo[i] && s.holds.hold[i ^ 1].on) {
            mountgun::Hold& other = s.holds.hold[i ^ 1];
            other.offset = mountgun::Turn(-s.holds.heading, n.at[i ^ 1] - mountgun::HandleAt(geo, V3{}, other.handle, yaw, pitch));
        }
    for (int i = 0; i < 2; ++i) {
        out.took[i] = e.took[i], out.letGo[i] = e.letGo[i];
        out.why[i] = !e.letGo[i] ? turrethold::Why::kNone : o.why[i] != turrethold::Why::kNone ? o.why[i] : turrethold::Why::kTooFar;
        s.holds.was[i] = in.hand[i].squeezed;
    }
    return settled;
}

inline Out Step(Seat& s, const In& in) {
    Out out;
    const Build& b = in.build;
    const bool read = b.have && b.gun && !b.late;
    if (in.recentred)
        s.hands.shift = s.hands.shiftFrom = s.hands.shiftTo = V3{};  // (his head is at its own place again, whether a hand holds the gun, none does or a scene plays)
    if (in.scripted || (s.scene && !read)) {
        // The game's own scene in the seat (to the first build read after it): its camera, its arms, its gun. Nothing held, nothing steered.
        if (!s.scene) {
            s.scene = true;
            s.sceneGun = s.haveGun;
            s.sceneYaw = s.gunYaw;
        }
        // (A hand that held the gun as the scene began, or closed during it, takes it again the instant it's over, if it's at a grip then; one squeezed
        // since before the seat still waits. Its trigger waits to be let go whichever: mountgun::FireStep.)
        const bool was[2] = {s.holds.was[0] && !s.holds.hold[0].on, s.holds.was[1] && !s.holds.hold[1].on};
        for (int i = 0; i < 2; ++i) {
            out.letGo[i] = s.holds.hold[i].on;
            out.why[i] = out.letGo[i] ? turrethold::Why::kScene : turrethold::Why::kNone;
            turrethold::Grip& grip = s.hands.grip[i];
            grip.again = in.way.keep && in.hand[i].squeezed && (grip.again || out.letGo[i]);
            grip.stale = true, grip.byTrigger = false;
        }
        s.hands.settleAt = -1.0;
        s.hands.held = s.hands.both = false, s.hands.eased = 1.0f;  // (hands that have it again after the scene take it afresh: behind it in kEase)
        s.holds = mountgun::Holds{};
        s.holds.was[0] = was[0] && in.hand[0].squeezed, s.holds.was[1] = was[1] && in.hand[1].squeezed;
        s.haveAnswer = s.haveLeft = s.bringing = false;
        s.stickWaits = true;
        s.settleUntil = -1.0;
        SteerStep(s.steer, SteerIn{});
        return out;
    }
    if (read) {
        s.gunYaw = b.gunYaw, s.gunPitch = b.gunPitch;
        s.haveGun = true;
    }
    if (s.scene && read) {
        s.scene = false;
        out.sceneOver = true;
        if (s.facing && s.sceneGun && std::fabs(mountgun::Wrap(s.gunYaw - s.sceneYaw)) > kFacedAway * kDeg)
            s.facing = false;
    }
    if (!s.facing && read) {
        s.bodyYaw = s.gunYaw;
        s.facing = true;
        s.hands.have = false;
        out.faced = true;
    }
    if (!s.facing)
        return out;
    out.on = true;
    // The stick turns the body, never the gun of itself (the hands on it carry it round).
    if (in.stick == 0.0f)
        s.stickWaits = false;
    const float turn = s.stickWaits ? 0.0f : mountgun::SeatTurn(in.stick, in.dt, s.geo);
    s.bodyYaw = mountgun::Wrap(s.bodyYaw - turn);
    // The hands on the grips.
    const bool wasHolding = Holding(s);
    mountgun::HandsNow n;
    mountgun::Geometry geo = s.geo;
    bool settled = true;
    const V3 up = b.have ? b.up : V3{0.0f, 1.0f, 0.0f};
    V3 head = in.haveHead ? in.head : s.geo.eye;
    if (in.way.Any()) {
        settled = HoldOn(s, in, up, head, n, geo, out);
    } else {
        for (int i = 0; i < 2; ++i) {
            n.tracked[i] = in.hand[i].tracked && mountgun::Finite(in.hand[i].at);
            n.at[i] = HandFromAxis(head, up, s.bodyYaw, in.hand[i].at);
            n.squeezed[i] = in.hand[i].squeezed;
        }
        mountgun::HoldRules rules;
        rules.reach = mountgun::kReach;
        rules.letGo = mountgun::kLetGo;
        const mountgun::HoldEvents e = mountgun::HoldStep(s.holds, n, s.geo, V3{}, s.gunYaw, s.gunPitch, s.bodyYaw, rules);
        for (int i = 0; i < 2; ++i) {
            out.took[i] = e.took[i], out.letGo[i] = e.letGo[i];
            out.why[i] = !e.letGo[i] ? turrethold::Why::kNone : !n.tracked[i] ? turrethold::Why::kLost : !n.squeezed[i] ? turrethold::Why::kOpened : turrethold::Why::kTooFar;
        }
    }
    const bool holding = Holding(s);
    if (holding && (!wasHolding || !s.haveAnswer)) {
        // From the gun as the game has it: nothing jumps as a hand closes.
        s.answerYaw = s.gunYaw, s.answerPitch = s.gunPitch;
        s.smoothYaw = mountgun::Smooth{}, s.smoothPitch = mountgun::Smooth{};
        s.haveAnswer = true;
        s.haveLeft = s.bringing = false;
    }
    if (holding && settled)
        mountgun::Solve(geo, V3{}, s.holds, n.at, s.answerYaw, s.answerPitch);
    SteerIn si;
    si.now = in.now;
    si.gun = read;
    si.gunYaw = b.gunYaw, si.gunPitch = b.gunPitch;
    si.hull = b.hull, si.hullYaw = b.hullYaw;
    si.targetYaw = s.gunYaw, si.targetPitch = s.gunPitch;
    si.held = holding || in.now < s.settleUntil;
    si.keep = in.way.keep;
    si.fires = (s.holds.hold[0].on || s.holds.hold[1].on) && (in.pull[0] > 0.4f || in.pull[1] > 0.4f);
    si.tip = std::asin(mountgun::Clamp(-mountgun::Dot(up, mountgun::Forward(b.gunYaw, 0.0f)), -1.0f, 1.0f));
    if (holding) {
        si.targetYaw = mountgun::SmoothStep(s.smoothYaw, s.answerYaw, in.dt, true, kSmooth);
        si.targetPitch = mountgun::SmoothStep(s.smoothPitch, s.answerPitch, in.dt, false, kSmooth);
        si.yaw = si.pitch = true;
    } else if (in.way.keep) {
        // Nobody's hand on it: it stands where it is, and nothing is sent.
        s.haveAnswer = s.haveLeft = s.bringing = false;
        s.settleUntil = -1.0;
        si.held = false;
    } else {
        if (wasHolding && s.haveAnswer) {
            // Left where the hand had it.
            s.leftYaw = s.smoothYaw.have ? s.smoothYaw.value : s.answerYaw;
            s.leftHull = b.hullYaw;
            s.hullMoved = 0.0f;
            s.haveLeft = true;
            s.settleUntil = in.now + kSettle;
        } else if (!s.haveLeft && read) {
            s.leftYaw = s.gunYaw;  // (nobody has held it: where the seat found it)
            s.leftHull = b.hullYaw;
            s.haveLeft = true;
        }
        if (s.haveLeft && read) {
            const float off = std::fabs(mountgun::Wrap(s.leftYaw - s.gunYaw)) / kDeg, step = b.hull ? std::fabs(mountgun::Wrap(b.hullYaw - s.leftHull)) : 0.0f;
            s.hullMoved = off < 0.5f * kLeftDrift ? 0.0f : step > kHullTurns * kDeg * in.dt ? s.hullMoved + step : s.hullMoved;
            if (b.hull)
                s.leftHull = b.hullYaw;
            const float hull = s.hullMoved / kDeg;
            // Only what the tank's own turning since explains is brought back; whatever else of the game's moved the gun, it's left there (with the hull not
            // read nothing is brought back at all; just after a turn the last counts of its making good still come).
            if (in.now >= s.settleUntil && in.now - s.steer.turnedAt > 0.5 && !s.bringing && off > kLeftDrift && !(b.hull && off <= 1.2f * hull + 0.5f)) {
                s.leftYaw = s.gunYaw;
                s.hullMoved = 0.0f;
            }
            s.bringing = b.hull && std::fabs(mountgun::Wrap(s.leftYaw - s.gunYaw)) / kDeg > (s.bringing ? kLeftClose : kLeftDrift);
            si.targetYaw = s.leftYaw;
            si.yaw = (s.bringing && s.steer.shareKnown) || in.now < s.settleUntil;
        }
        if (in.now < s.settleUntil && s.smoothPitch.have) {
            si.targetPitch = s.smoothPitch.value;
            si.pitch = true;
        }
        if (in.now >= s.settleUntil)
            s.haveAnswer = false;
    }
    if (in.way.centre) {
        turrethold::CentreIn c;
        c.bodyYaw = s.bodyYaw, c.turned = -turn;
        c.holding = holding, c.both = s.holds.hold[0].on && s.holds.hold[1].on;
        c.wantedYaw = holding ? si.targetYaw : s.gunYaw, c.gunYaw = s.gunYaw;
        c.head = head;
        c.dt = in.dt;
        if (settled)
            turrethold::CentreStep(s.hands, c);
        out.apart = mountgun::Wrap(s.hands.yaw - s.bodyYaw), out.shift = s.hands.shift;
    } else {
        s.hands.have = false;
    }
    si.yaw = si.yaw && in.steer;
    si.pitch = si.pitch && in.steer;
    mountgun::AngleRules rules;
    if (in.way.keep)
        rules.probeMost = turrethold::kProbeMost, rules.probeAnswer = turrethold::kProbeAnswer, rules.sureTurn = turrethold::kSureTurn, rules.oneWay = turrethold::kOneWay;
    const SteerOut so = SteerStep(s.steer, si, rules);
    for (int i = 0; i < 2; ++i)
        out.counts[i] = so.counts[i], out.gap[i] = so.gap[i], out.stopped[i] = so.stopped[i];
    if (in.way.keep && holding && (so.stopped[0] == mountgun::SteerStop::kNoAnswer || so.stopped[1] == mountgun::SteerStop::kNoAnswer))
        // The game takes no mouse (the seat's first seconds, in the dark): what is wanted is the gun as it stands, from where his hands are now. Nothing is owed after it.
        s.hands.settleAt = in.now, s.haveAnswer = false;
    return out;
}

// The bones of one of the soldier's arms' draws there (bones: the skeleton's numbers in the palette's order, dimaarms::kMarineRows; palette: the game's own):
// a hand on the gun (grips) and its arm as the game has them; a free one and its arm the player's own (toDraw: the head's space into the draw's); one whose
// controller isn't seen, and the body, on one point between his shoulders (seathands::BodyFold: never the eye itself). False: a number not finite.
inline bool ArmBones(const seathands::Hands& h, const bool grips[2], const float* toDraw, const uint8_t* bones, int count, const float* palette, float (*out)[12]) {
    const seathands::Folds folds = seathands::FoldsOf(h);
    float at[3];
    seathands::BodyFold(h, toDraw, at);
    for (int k = 0; k < count; ++k) {
        const seathands::Part part = seathands::PartOf(bones[k]);
        if (part.side >= 0 && grips[part.side]) {
            std::memcpy(out[k], palette + 12 * k, 12 * sizeof(float));
        } else if (part.side < 0 || !h.seen[part.side]) {
            seathands::Collapse(out[k], at);
        } else {
            float bone[12];
            seathands::Place(h, folds, part, bone);
            seathands::Compose(toDraw, bone, out[k]);
        }
        if (!seathands::Finite(out[k], 12))
            return false;
    }
    return true;
}

// The fire as a seat or a scene begins: a trigger pulled already waits to be let go (mountgun::FireStep's own rule, told both were).
inline mountgun::Fire FreshFire() {
    mountgun::Fire f;
    f.last[0] = f.last[1] = 1.0f;
    f.pulled[0] = f.pulled[1] = true;
    return f;
}

// The seat as the frame tells it (src/roofrun.cpp's Frame): which it is, and everything of it afresh when it's another (Key). True then.
struct Sitting {
    Told told;
    Key key;
    uint32_t vehicle = 0;
    Seat seat;
    mountgun::Fire fire = FreshFire();
    Answer answer;  // the mouse's, kept from seat to seat
    turrethold::Way way;
};
inline bool SitStep(Sitting& s, const mountgun::SeatRead& read, uint32_t vehicle, unsigned soldier, const Words& words, double now) {
    int which = -1;
    TellStep(s.told, read, words.on && (words.all || Tell(read, &which) == Kind::kNone || which < kTankMounts), now);
    const bool keepWas = s.way.keep;
    s.way = words.way;
    if (s.told.kind != Kind::kNone && Known(read))
        s.vehicle = vehicle;
    mountgun::Geometry geo;
    if (s.told.kind == Kind::kGun && !GeometryOf(s.told.mount, words, geo))
        s.told.kind = Kind::kNone;
    Key key;
    key.kind = s.told.kind;
    if (key.kind != Kind::kNone) {
        key.mount = s.told.mount;
        key.vehicle = s.vehicle;
        key.soldier = soldier;
    }
    if (SameKey(key, s.key)) {
        s.seat.geo = geo;  // (weapon.txt's roofplace, live)
        if (key.kind == Kind::kGun && keepWas != s.way.keep)
            SteerWay(s.seat.steer, kMounts[key.mount].keeps, s.way.keep);
        return false;
    }
    if (s.key.kind == Kind::kGun)
        Learned(s.answer, s.seat.steer);
    const Told told = s.told;
    const uint32_t at = s.vehicle;
    const Answer answer = s.answer;
    s = Sitting{};
    s.told = told, s.vehicle = at, s.key = key, s.answer = answer, s.way = words.way;
    if (key.kind == Kind::kGun)
        Start(s.seat, geo, answer), SteerWay(s.seat.steer, kMounts[key.mount].keeps, words.way.keep);
    return true;
}
// The fire: the trigger of a hand that holds the gun (none in the quiet seat).
inline bool FireNow(Sitting& s, const float trigger[2]) {
    const bool gun = s.key.kind == Kind::kGun, holds[2] = {gun && s.seat.holds.hold[0].on, gun && s.seat.holds.hold[1].on};
    return s.way.trigger ? turrethold::FireStep(s.fire, trigger, holds, s.seat.hands) : mountgun::FireStep(s.fire, trigger, holds);
}

}  // namespace roofgun
