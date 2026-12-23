// The MP412 Rex's rows (Weapons/MP412Rex/MP412REX: a Russian .357 that breaks open at the top; dumped and recorded live on our server 2026-12-23,
// build\mp412live: its mesh with it in hand, "allrec" over the game's own two reloads, mp412_empty.bin and mp412_partial.bin), in one place: skin.cpp
// holds the gun by them (its kHeldKinds row, together mode only) and cylinder.h works it by hand on its places. tools/cylindertest.cpp holds these rows
// to the recording's numbers.
//
// Places are on its frame bone (0): x to its left, y up, z to the muzzle, metres. Its body 11847/2808: bone 0 the frame, grip and trigger, 1 the hammer,
// 2 the barrel with its top strap, 3 the speedloader (no size at all but in the game's reload), 4 the cylinder. Its cartridges are a draw of their own,
// 2808/0: bone 0 the six fresh ones, 1 to 5 the cases thrown out. Its depth pass 14655/14655 has both: 0 to 5 the cartridges', 6 to 10 the body's.
//
// The game's own reload, as recorded: the barrel and the cylinder tip down together in 0.09 s, 85.0 degrees about a pin across the gun at (y 0.0259,
// z 0.1367), and stand there; the cases go out as it opens; the speedloader comes down the cylinder's axis, its middle 5.2 cm behind the cylinder's, is
// pushed 1.64 cm on and taken away; the barrel comes up in 0.09 s. Every bone's rest on the frame is a plain move (no turn).

#pragma once

#include <cstddef>

namespace mp412rows {

inline constexpr unsigned kBody = 11847, kBodyStart = 2808, kDepth = 14655, kDepthStart = 14655;
inline constexpr unsigned kRoundsCount = 2808, kRoundsStart = 0;
inline constexpr int kFrameBone = 0, kHammerBone = 1, kBarrelBone = 2, kLoaderBone = 3, kCylinderBone = 4, kRoundsBone = 0, kCaseBones = 5;
inline constexpr int kDepthFrame = 6;  // its depth pass's bones: the body's from here on, the cartridges' under it
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 370 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 57;
inline constexpr float kSpeed = 370.0f;
inline constexpr const char* kShape = "mp412";

// Its sights: the rear's top on the strap (z 0.064) and the front blade's (z 0.222), both y 0.0700: a level line. (The game's zoomed eye, measured beside
// the PDW-R's twice, 3 mm over it and 0.10 degrees up.)
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0700f, 0.2295f};
// The bore's ring at the muzzle's face: its middle at y 0.0513.
inline constexpr float kMuzzle[3] = {0.0f, 0.0513f, 0.2295f};
// No port: a revolver keeps its cases. The cylinder's gap at the barrel's back, on its top.
inline constexpr float kPort[3] = {0.0f, 0.0600f, 0.1263f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0523f, -0.0633f, -0.0461f}, kLeftPalm[3] = {0.0296f, -0.0801f, 0.0261f};

// ---- Its break (cylinder.h, Gun::breaks) ----
// Each moving bone's rest on the frame: a move alone.
inline constexpr float kBarrelRest[3] = {0.0f, -0.0510f, -0.2663f}, kCylinderRest[3] = {0.0f, -0.0728f, 0.1068f};
// The pin: an axis along x through this (y z); open turns the muzzle down, at most kOpen radians.
inline constexpr float kHinge[2] = {0.0259f, 0.1367f};
inline constexpr float kOpen = 85.0f * 3.14159265f / 180.0f;
// What tips, about its middle (y z): the barrel, its strap and the cylinder. DERIVED (half its weight in the cylinder, half in the barrel).
inline constexpr float kWeight[2] = {0.0450f, 0.1550f};
// The cylinder: its axis (x y), its rear and front faces' z, its outer radius; its six chambers' circle, the top one on the bore. The barrel's end.
inline constexpr float kAxis[2] = {0.0000f, 0.0410f};
inline constexpr float kRear = 0.0800f, kFront = 0.1263f, kRadius = 0.0173f, kMiddleZ = 0.1031f, kBarrelEnd = 0.2295f;
inline constexpr int kChambers = 6;
inline constexpr float kChamberCircle = 0.0103f;
// The speedloader's middle when its rounds reach the chambers, this far behind the cylinder's, and how much further on it lets them go.
inline constexpr float kLoaderSeat = 0.0520f, kLoaderPush = 0.0164f;
// The speedloader on its own bone: its line (x y), its knob's end, its body's front; its middle. Its cartridges' bone on the loader's.
inline constexpr float kLoaderLine[2] = {0.0f, -0.0923f}, kLoaderKnob = 0.0955f, kLoaderFace = 0.1224f;
inline constexpr float kLoaderMiddle[3] = {0.0f, -0.0923f, 0.1090f};
inline constexpr float kRoundsOnLoader[3] = {0.0f, 0.0404f, 0.0034f};
// Let go of, they drop on into the chambers till their rims (their backs at z kRimZ on their own bone) are on the cylinder's rear face: the game hides them
// as the speedloader stops, 1.1 cm short of it; ours stay to be seen.
inline constexpr float kRimZ = 0.1066f, kRoundsHome = 0.0110f;
// The hand on it: the .44's knob pinch (loaderposes.h), that loader's bone's line at (0 -0.1330) and its knob's end at z 0.1058; this one's knob end is put
// where that one's is: this bone's place on that bone. Its knob is 14 mm across, that one's 17: the pads 1.5 mm off it.
inline constexpr float kOnTaurusLoader[3] = {0.0f, -0.1330f - kLoaderLine[1], 0.1058f - kLoaderKnob};

}  // namespace mp412rows
