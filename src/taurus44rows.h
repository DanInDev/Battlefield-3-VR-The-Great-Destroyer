// The .44 Magnum's rows (multiplayer: a revolver of the Raging Bull's kind; measured live 2026-12-18/20 from its dump, build\taurus44live: weapon.txt
// "dumpown 7032 0" with it in hand on our server, and from the game's own reload recorded on the bench, weapon.txt "allrec 14" with R pressed,
// build reloadrec.bin), in one place: skin.cpp holds the gun by them (its kHeldKinds row, together mode only) and cylinder.h works its cylinder by
// hand on its places. tools/cylindertest.cpp holds these rows to the dump and the recording's numbers.
//
// Places are on its frame bone (6): x to its left, y up, z to the muzzle, metres. Its body 7032/0: bone 0 the trigger, 1 the hammer, 2 the crane's
// front, 3 the ejector rod, 4 the speedloader with its six rounds (parked 1 m behind the gun, under it, till the game's reload brings it), 5 the
// cylinder, 6 the frame, barrel and grip. Its depth pass is a draw of its own: 8454 from 8568.
//
// The game's own reload, as recorded (2026-12-20): the crane, the rod and the cylinder swing out to the gun's left together in 0.2 s, 97.9 degrees about
// an axis along the bore at (0.0032 -0.0195), the cylinder turning a chamber (60 degrees) more about its own axis; the rod is pushed 2.5 cm back and
// comes home (the cases out); the speedloader comes up on the cylinder's axis, its middle 4.5 cm behind the cylinder's, is pushed 1.5 cm on (the rounds
// let go into the chambers) and taken away; the crane swings home in 0.2 s. Every bone's rest on the frame is a plain move (no turn).

#pragma once

#include <cstddef>

#include "m1911rows.h"

namespace taurus44rows {

inline constexpr unsigned kBody = 7032, kBodyStart = 0, kDepth = 8454, kDepthStart = 8568;
inline constexpr int kFrameBone = 6, kTriggerBone = 0, kHammerBone = 1, kCraneBone = 2, kRodBone = 3, kLoaderBone = 4, kCylinderBone = 5;
// Its scatter row the M1911's (its own GunSwayData not read yet); its name in gunprofile.h kNames, its loose body in gunbodies.h (gunbodyfit's).
inline constexpr size_t kSpreadRow = m1911rows::kSpreadRow;
inline constexpr const char* kShape = "taurus44";

// Its sights: the rear notch on the top strap (y 0.0436 at z 0.04-0.06) and the front blade (0.0443 at the muzzle): a level line.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0443f, 0.2610f};
// The bore at the muzzle's face: the face's vertices on its middle leave a gap from y 0.0172 to 0.0271 (10 mm: a .44's 10.9).
inline constexpr float kMuzzle[3] = {0.0f, 0.0222f, 0.2610f};
// No port: a revolver keeps its cases. The cylinder's gap at the barrel's back, on its top, where the flash of each shot comes out sideways.
inline constexpr float kPort[3] = {0.0f, 0.0300f, 0.1063f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt, 2026-12-18): its long grip lower than the pistols'.
inline constexpr float kRightPalm[3] = {-0.0491f, -0.0865f, -0.0761f}, kLeftPalm[3] = {0.0422f, -0.1025f, -0.0026f};

// ---- Its cylinder (cylinder.h) ----
// Each moving bone's rest on the frame: a move alone (its skinning matrix is the frame's times this).
inline constexpr float kCraneRest[3] = {0.0032f, -0.1334f, 0.1002f}, kRodRest[3] = {0.0000f, -0.1388f, -0.1226f};
inline constexpr float kLoaderRest[3] = {0.0001f, -0.2468f, -1.0019f}, kCylinderRest[3] = {0.0001f, -0.0698f, -0.3192f};
// The hinge: an axis along z through this (x y); the swing out turns about -z (the cylinder to the gun's left, +x), at most kOpen radians.
inline constexpr float kHinge[2] = {0.0032f, -0.0195f};
inline constexpr float kOpen = 97.9f * 3.14159265f / 180.0f;
// The cylinder: its axis (x y) closed, its rear and front faces' z, its outer radius; its six chambers on a circle round the axis, the top one on the
// bore (0.0222 - 0.0070).
inline constexpr float kAxis[2] = {0.0000f, 0.0070f};
inline constexpr float kRear = 0.0604f, kFront = 0.1063f, kRadius = 0.0225f;
inline constexpr int kChambers = 6;
inline constexpr float kChamberCircle = 0.0152f;
// The ejector rod's tip (closed), its way back along the crane, and how far of it throws the cases clear.
inline constexpr float kRodTip[3] = {0.0000f, 0.0070f, 0.1550f};
inline constexpr float kRodTravel = 0.025f, kRodEject = 0.018f;
// The speedloader's middle when its rounds sit in the chambers: on the cylinder's axis, this far behind its middle (the game's 4.5 cm), and how much
// further on it goes to let them go (1.5 cm); its middle at rest on its bone's own (parked) place, from the dump.
inline constexpr float kLoaderSeat = 0.0453f, kLoaderPush = 0.0151f;
inline constexpr float kLoaderParked[3] = {0.0000f, -0.3798f, -0.8795f};
// The cylinder's middle along its axis.
inline constexpr float kMiddleZ = 0.0830f;

}  // namespace taurus44rows
