// The QBB-95's rows (Weapons/XP1_QBB-95/QBB-95: the QBZ-95B's machine gun, a drum behind its grip, off to its left; dumped and recorded live on our server 2026-12-23, build\qbblive: its meshes with
// it in hand, "allrec" over the game's own two reloads, qbb_empty.bin and qbb_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/qbb.h"
#include "magposes/qbb_lever.h"
}  // namespace magposes

namespace qbbrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 20373, kBodyStart = 0, kDepth = 21213, kDepthStart = 21213;
inline constexpr int kFrameBone = 3, kTriggerBone = 1, kHandleBone = 2, kMagBone = 0, kDepthMag = 0, kDepthRound = 4, kDepthFrame = 3;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 312, kRoundsStart = 20373;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 670 m/s. Its two vaults aren't in it: 3.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 51;
inline constexpr float kSpeed = 670.0f;
inline constexpr const char* kShape = "qbb";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1157f, 0.7695f};
inline constexpr float kMuzzle[3] = {-0.0002f, 0.0160f, 0.7695f};
inline constexpr float kPort[3] = {-0.0200f, 0.0200f, 0.1850f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0215f, -0.0860f, 0.2285f}, kLeftPalm[3] = {0.0019f, -0.0462f, 0.4540f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung back, 15 degrees.
inline constexpr float kSeat[3] = {0.0000f, 0.0813f, 0.0575f};
inline constexpr float kBoxMin[3] = {-0.0375f, -0.2495f, 0.0337f}, kBoxMax[3] = {0.1036f, -0.0883f, 0.1215f};
inline constexpr float kTop[3] = {0.0000f, -0.0069f, 0.1310f};
// (Taken anywhere across the drum, from its left side to its right: handmag::Gun wide. The right hand holds it as it took it, the drum being off to the left.)
inline constexpr float kGrab[3] = {0.0600f, -0.1040f, 0.1100f};
inline constexpr float kGrabTo = -0.0300f;
inline constexpr float kHook[3] = {0.0000f, -0.0069f, 0.1640f};
inline constexpr float kLowestLip = -0.0400f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a paddle behind the well: B does nothing on it. No hold-open (nothing in the recordings holds it back, the QBZ-95B's action): the handle drawn after every empty drum.
inline constexpr float kRelease[3] = {0.0000f, -0.0450f, 0.0850f};
// MEASURED: the fresh one comes in turned 15 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 15.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{-0.0069f, 0.0984f}, {-0.0900f, 0.1000f}, {-0.1600f, 0.1120f}};
// Its charging handle: on top under the carry handle; its own reload draws it 11.63 cm straight back (qbb_empty.bin 6.45 to 6.59 s).
inline constexpr float kKnob[3] = {0.0000f, 0.0600f, 0.3500f};
inline constexpr float kHandleTravel = 0.1163f;

// The hand on the magazine FITTED from its own reload (magfit grip, qbb_empty.bin 3.700 to 3.760 s, the old one in the hand: the palm 18 mm off the drum's side, the fingers within 3 mm, the index 12); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kQbbHold, .fingers = magposes::kQbbFingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kQbbLeverHold, .leverFingers = magposes::kQbbLeverFingers, .boltCatch = false, .wide = true, .grabTo = kGrabTo};

}  // namespace qbbrows
