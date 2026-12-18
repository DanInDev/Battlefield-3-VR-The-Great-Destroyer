// The M9's rows (multiplayer: the Recon's and others' sidearm; measured live 2026-12-18 from its dump, build\m9live: weapon.txt "dumpown 11970 0" with
// it in hand on our server), in one place: skin.cpp holds the gun by them (its kHeldKinds row, together mode only: the campaign's train scene draws the
// same mesh with Blackburn's bare arms and has its own pistol code, skin.cpp kBarePistol) and tools/m9test.cpp holds these rows to the M1911's rig.
//
// Places are on the gun's frame bone (3): x to its left, y up, z to the muzzle, metres. Its body 11970/0 (0 the magazine, 1 the hammer, 2 the trigger,
// 3 the frame and grip, 4 the slide) and its depth pass 11970/11970. The M1911's rig (m1911rows.h): its trigger at (0 0.0841 -0.0738), its hammer at
// (0 -0.0493 0.1017) cocked 53 degrees, its slide home at (0 -0.0238 -0.2996), all the M1911's to 0.6 mm; only its magazine sits elsewhere, 1.6 cm
// lower and 2.3 cm further back (its seat (0 0.1377 -0.0247), the same 16 degrees: the train M9's kPistolSeat exactly).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "m1911rows.h"
#include "magposes.h"
#include "pistolposes.h"

namespace m9rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 11970, kBodyStart = 0, kDepth = 11970;
inline constexpr int kFrameBone = 3, kMagBone = 0, kHammerBone = 1, kTriggerBone = 2, kSlideBone = 4;
// Its scatter row: the M1911's (its own GunSwayData not read yet). Its name in the held guns' (gunprofile.h kNames "m9"); its loose body in gunbodies.h
// (gunbodyfit's, from build\m9live: 22 hull points, 0.95 kg, 15 rounds); its collision shape made on the player's PC once it's held (shapemake.h).
inline constexpr size_t kSpreadRow = m1911rows::kSpreadRow;
inline constexpr const char* kShape = "m9";

// Its iron sights: the front post's top at y 0.0705 (z 0.22 to 0.23), the rear sight's at y 0.0703 (z 0.03): a level line, at the muzzle's z.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0703f, 0.2424f};
// The barrel's crown ahead of the slide's open top, on the frame bone: x +-0.0078, y 0.050 to 0.065 at z 0.2349 to 0.2424 (a 15 mm ring: the 9 mm's).
// The ring below it (y 0.031 to 0.038) is the recoil spring's guide.
inline constexpr float kMuzzle[3] = {0.0f, 0.0575f, 0.2424f};
// Its port: the slide's open top over the chamber (its top drops to y 0.0521 at z 0.06 to 0.08), on its right: its shell effect's place in its data
// not read yet.
inline constexpr float kPort[3] = {-0.0072f, 0.0560f, 0.0800f};
// The game's palms on it, as the learner read them on the bench (2026-12-18: "11970's palms learned from the game's hands on it").
inline constexpr float kRightPalm[3] = {-0.060f, -0.052f, -0.031f}, kLeftPalm[3] = {0.015f, -0.063f, 0.027f};
inline constexpr float kMagAt[3] = {0.0f, 0.1377f, -0.0247f};

// ---- Its magazine and slide by hand: the M1911's way (handmag; #79) on its own places ----
// The well's frame: the frame turned 16 degrees about x, as the M1911's (the same seat turn), so the same kWellTurn.
inline constexpr float kWellTurn = m1911rows::kWellTurn;
// The seated magazine on the well's frame (its 104 vertices put through the seat): x -0.0132 to 0.0130 (a double stack, twice the M1911's), y -0.0786 to
// 0.0330 (11.2 cm), z 0.0127 to 0.0681. The grip's bottom over the well at y -0.0696 (the M1911's measure, 0.8 cm above the grip's lowest vertex,
// -0.0778 here): 0.9 cm of it out of the grip, so its top leaves the well 10.3 cm down.
inline constexpr float kMagTop[3] = {0.0f, 0.0330f, 0.0404f}, kMagHook[3] = {0.0f, 0.0330f, 0.0582f};
inline constexpr float kMagMiddle[3] = {0.0f, -0.0228f, 0.0404f};
// The hand on the seated magazine: under the grip's bottom, where the M1911's is from its floorplate (1.9 cm under it, 1.3 cm back).
inline constexpr float kMagTake[3] = {0.0f, -0.0980f, 0.0273f};
inline constexpr float kMagBase[3] = {0.0f, -0.0786f, 0.0404f};
inline constexpr float kMagMouth = -0.1026f;
// The magazine button behind the trigger guard on the frame's left (its side at x 0.0201 here, the M1911's 0.0155), the slide stop above the trigger, the
// slide's rear serrations (its last 2 cm: z 0.004 to 0.024, y to 0.0661): the M1911's places on the M9's frame and slide.
inline constexpr float kMagButton[3] = {0.0195f, 0.0062f, 0.0398f}, kSlideStop[3] = {0.0185f, 0.0509f, 0.0687f}, kSlideRear[3] = {0.0015f, 0.0572f, -0.0019f};
// Its slide's travel and lock: the rig's (the M1911's measured 45.6 mm, the train M9's 4.7 mm short of it held open).
inline constexpr float kSlideTravel = m1911rows::kSlideTravel, kSlideLock = m1911rows::kSlideLock;
// The magazine in its own vertices' space (bone 0): the train M9's kPistolMagMin/Max, which its dump gives to 0.1 mm. No draw of its top round (the
// depth pass's bones the body's: 0 the magazine).
inline constexpr float kMagBoxMin[3] = {-0.0132f, -0.2041f, 0.0743f}, kMagBoxMax[3] = {0.0130f, -0.0926f, 0.1298f};
inline constexpr int kDepthMag = 0;
// Its magazine by hand as the M1911's: a button, nothing knocks it out, the slide the lever racked from its rear, the slide stop its catch. The hands the
// M1911's, which are the train M9's own (pistolposes.h; magposes/m1911.h opened them a little round the M1911's deeper magazine).
inline constexpr handmag::Gun kMag{.top = {kMagTop[0], kMagTop[1], kMagTop[2]}, .grab = {kMagTake[0], kMagTake[1], kMagTake[2]},
                                   .paddle = {kMagButton[0], kMagButton[1], kMagButton[2]}, .hook = {kMagHook[0], kMagHook[1], kMagHook[2]}, .mouth = kMagMouth,
                                   .lever = {kSlideRear[0], kSlideRear[1], kSlideRear[2]}, .leverTravel = kSlideTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM1911Hold, .fingers = magposes::kM1911Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM1911SlideHold, .leverFingers = pistolposes::kSlide, .boltCatch = true, .release = {kSlideStop[0], kSlideStop[1], kSlideStop[2]},
                                   .wellTurn = kWellTurn, .leverLock = kSlideLock, .seatedHold = magposes::kM1911PinchHold, .seatedFingers = magposes::kM1911PinchFingers,
                                   .flatHold = magposes::kM1911FlatHold, .flatFingers = pistolposes::kFlat, .pushHold = magposes::kM1911PushHold,
                                   .pushFingers = pistolposes::kSeated, .base = {kMagBase[0], kMagBase[1], kMagBase[2]}};

}  // namespace m9rows
