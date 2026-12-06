// The M1911's rows (multiplayer: every US kit's default sidearm, "M1911 Tact."; measured live 2026-12-06, docs/research/m1911.md), in one place:
// skin.cpp holds the gun by them (its kHeldKinds row and its row in ClearRifleSpread's table) and tools/m1911test.cpp holds these very rows to the
// dumps they were read from (build\m1911live), so an edit here is an edit the test sees.
//
// Places are on the gun's frame bone (1): x to its left, y up, z to the muzzle, metres. Its body 9828/0 (0 the magazine, 1 the frame and grip, 2 the
// trigger, 3 the hammer, 4 the slide) and its depth pass 10380/10380 (the same five in the same order, and 5 for the magazine's top round 468/9912)
// share one index and one vertex buffer. The same skeleton as the campaign's train M9 (skin.cpp kPistolSeat, kPistolSlideHome): one rig for both.

#pragma once

#include <cstddef>

namespace m1911rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 9828, kBodyStart = 0, kDepth = 10380;
inline constexpr int kFrameBone = 1, kMagBone = 0, kTriggerBone = 2, kHammerBone = 3, kSlideBone = 4;
// Its row in ClearRifleSpread's table (its own GunSwayData in Weapons/M1911/M1911, c3918bf9), and its collision shape's name (shaperecipes.h).
inline constexpr size_t kSpreadRow = 17;
inline constexpr const char* kShape = "m1911";
inline constexpr float kSpeed = 300.0f;  // its bullets' InitialSpeed (m/s), the same file

// Its iron sights: the rear blade at z 0.040 to 0.041 with its notch 2.7 mm wide (x -0.0015 to 0.0012), its floor at y 0.0650; the front post 1 mm
// wide at z 0.219 to 0.221, its top at y 0.0646. The line drops 0.4 mm over 17.8 cm: 0.14 degrees below z, y 0.0646 at the muzzle's z. No zoomed
// sample (the bench aims down no sights without a headset).
inline constexpr float kUp = 0.14f;
inline constexpr float kSights[3] = {0.0f, 0.0646f, 0.2284f};
// The barrel's crown, on the frame bone, 1.6 mm ahead of the slide's face: a ring round (0 0.052) at z 0.2284, 5.7 mm inside (an 11.4 mm bore: the
// .45's) and 7.5 mm outside. (The ring lower on the slide's face, round y 0.0316, is the recoil spring's plug in the bushing, not the bore.)
inline constexpr float kMuzzle[3] = {0.0f, 0.052f, 0.2284f};
// Its port where its shell effect is in its data (FX_ShellEjection_45cal at (-0.0072 0.0562 0.1083), turned 45 degrees about y): on the slide's right.
inline constexpr float kPort[3] = {-0.0072f, 0.0562f, 0.1083f};
// The game's palms at rest on it (the gloves 13755/15051 in the mod's convention, tools\allrec.ps1 -Palm's points; still to 1 mm over all 32 samples
// of the recording): its two-handed hold, the left hand cupped under the right at the grip.
inline constexpr float kRightPalm[3] = {-0.052f, -0.052f, -0.025f}, kLeftPalm[3] = {0.025f, -0.072f, 0.027f};
// Where its moving bones' origins rest on the frame (the trigger, the hammer cocked, the slide home: z -0.2996, the train M9's kPistolSlideHome).
inline constexpr float kTriggerAt[3] = {0.0f, 0.0840f, -0.0738f}, kSlideAt[3] = {0.0f, -0.0238f, -0.2996f};
// The magazine's seat: bone 0 on the frame, 16.0 degrees about x (the train M9's kPistolSeat: 0.96137, 0.27524), 15.3 cm up its origin's line.
inline constexpr float kMagAt[3] = {0.0f, 0.1534f, -0.0022f};
inline constexpr float kMagRake = 16.0f;  // degrees

}  // namespace m1911rows
