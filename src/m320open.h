#pragma once
// The standalone M320 (m320alone.h: Operation Guillotine's pickup) broken open and loaded by hand, as the one under the M416 is (m320.h, approved by the
// owner). They are one launcher: its barrel and its round are the very same meshes in both (552 and 441 vertices, each within 0.2 mm of the other's once
// moved over: mesh_7848_0, mesh_12450_0, mesh_1440_7848, mesh_1440_12450), and its own recorded reload (build\survey\M320ALONE_reload.bin, 2026-12-02)
// swings the barrel 15.0 degrees to its left about the same pin. So m320.h's module runs as it is, in the M416's space, on the standalone: the gun it is
// given is the standalone's pose moved by kShift (the M416's launcher laid over the standalone), and what it gives back is moved over the same way:
//   - a glove's place on it: on that same moved pose (hands.cpp M320GunOf), nothing else changed;
//   - its barrel's bone and its round's (their vertices are in each mesh's own bone's space): BarrelBone, RoundBone below;
//   - the round in a hand: InHand.
// Only a hand that isn't on its grip works it, and its trigger (the hand on its grip, either one) is its release once it's fired, as the real one's is
// under the index finger. Its count is the hand slot's with the hidden round on top (ammo.cpp), so the game never reloads it by itself; X still asks for
// the game's own reload. Only with weapon.txt "m320alone 1" (the gun in the hands) and launchers.h's BreakOpen. Pure: tools/m320opentest.cpp.
#include "m320.h"
#include "m320alone.h"

namespace m320open {

// The M416's launcher laid over the standalone, metres on its frame (x left, y up, z to the muzzle): the two meshes' barrels' vertices apart, on average
// (0.0004 0.0757 -0.2377), their rounds' (0.0003 0.0760 -0.2376).
constexpr float kShift[3] = {0.0004f, 0.0758f, -0.2376f};
// The round's bone at rest: the M416's on its body, the standalone's on its frame.
constexpr float kRoundRest416[3] = {0.015f, 0.023f, 0.231f};
constexpr float kRoundRest[3] = {0.015293652f, 0.175956726f, 0.365857512f};
constexpr float kBarrelRest[3] = {-0.0193662215f, 0.1317338496f, 0.4062463939f};

// The gun m320.h is given: the standalone's pose (its frame's space into the view's) with the M416's launcher laid over it.
inline void Gun416(const float* standalone, float* out) {
    float moved[3];
    for (int i = 0; i < 3; ++i)
        moved[i] = standalone[i * 4] * kShift[0] + standalone[i * 4 + 1] * kShift[1] + standalone[i * 4 + 2] * kShift[2] + standalone[i * 4 + 3];
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 3; ++k)
            out[i * 4 + k] = standalone[i * 4 + k];
        out[i * 4 + 3] = moved[i];
    }
}

// A bone placed on something (rows: rotation | translation), its own space moved by at first: m times the shift.
inline void Before(const float* m, const float* at, float* out) {
    float moved[3];
    for (int i = 0; i < 3; ++i)
        moved[i] = m[i * 4] * at[0] + m[i * 4 + 1] * at[1] + m[i * 4 + 2] * at[2] + m[i * 4 + 3];
    for (int i = 0; i < 3; ++i) {
        out[i * 4] = m[i * 4], out[i * 4 + 1] = m[i * 4 + 1], out[i * 4 + 2] = m[i * 4 + 2];
        out[i * 4 + 3] = moved[i];
    }
}

// Its barrel's bone on its frame, swung open by angle (radians).
inline void BarrelBone(float angle, float* out) {
    float hinge[12];
    m320::HingeAt(angle, hinge);
    const float at[3] = {kBarrelRest[0] - kShift[0], kBarrelRest[1] - kShift[1], kBarrelRest[2] - kShift[2]};
    Before(hinge, at, out);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += kShift[i];
}

// The round's bone of the standalone's mesh where the module has the M416's round's (in any space: a glove's, the view's).
inline void InHand(const float* round416, float* out) {
    const float back[3] = {kRoundRest[0] - kRoundRest416[0] - kShift[0], kRoundRest[1] - kRoundRest416[1] - kShift[1], kRoundRest[2] - kRoundRest416[2] - kShift[2]};
    Before(round416, back, out);
}

// ... on its frame, from the module's on the M416's body.
inline void RoundBone(const float* onM416, float* out) {
    InHand(onM416, out);
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] += kShift[i];
}

// ---- Its count: the hand slot's game count with the hidden round on top (raw), what the mod counts loaded = raw - hidden. ----
// The game's own reload asked for (X, or R on the keyboard: down now), with nothing in it as the mod counts and rounds to take: the hidden round comes
// out, so the game finds it empty and reloads it. True: write its count 0.
inline bool LeaveEmpty(int raw, int hidden, int spare, bool reloadKeyDown) { return hidden > 0 && raw <= hidden && spare >= 1 && reloadKeyDown; }
// Its count met with no record of it (just taken up, a new life, a checkpoint): what it's to be with the hidden round in. It holds one, so two or more has
// the hidden round in it already.
inline int WithHidden(int raw) { return raw >= 1 ? 2 : 1; }
// The hand its latch and a pull that does nothing are felt in: the one on its grip. The standalone's only grip is the one the gun is held by (gunHand);
// under the rifle, the hand on the launcher's grip, the hand at work's own (side) when neither is.
inline int FeltIn(bool alone, int gunHand, int side, bool sideOnGrip, bool otherOnGrip) { return alone ? gunHand : sideOnGrip || !otherOnGrip ? side : 1 - side; }
// A round gone from its count while drawn is a shot, unless the mod itself wrote it down (a live round out by hand, the hidden round out).
inline bool Shot(int was, int now, bool sameGun, bool modWrote) { return sameGun && !modWrote && was >= 1 && now == was - 1; }

}  // namespace m320open
