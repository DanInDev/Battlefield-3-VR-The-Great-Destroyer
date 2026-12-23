// The MG36's rows (Weapons/XP1_MG36/MG36: the G36C's machine gun, two drums side by side; dumped and recorded live on our server 2026-12-23, build\mg36live: its meshes with
// it in hand, "allrec" over the game's own two reloads, mg36_empty.bin and mg36_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (4): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"
#include "g36crows.h"

namespace magposes {
#include "magposes/mg36.h"
}  // namespace magposes

namespace mg36rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 22500, kBodyStart = 0, kDepth = 22812, kDepthStart = 22812;
inline constexpr int kFrameBone = 4, kTriggerBone = 1, kHandleBone = 3, kMagBone = 0, kDepthMag = 0, kDepthRound = 5, kDepthFrame = 4;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 312, kRoundsStart = 22500;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 550 m/s. Its two vaults aren't in it: 3.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 52;
inline constexpr float kSpeed = 550.0f;
inline constexpr const char* kShape = "mg36";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0904f, 0.8924f};
inline constexpr float kMuzzle[3] = {0.0001f, 0.0261f, 0.8924f};
inline constexpr float kPort[3] = {-0.0127f, 0.0220f, 0.4000f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0329f, -0.0788f, 0.2016f}, kLeftPalm[3] = {0.0053f, -0.0263f, 0.5528f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung back, 20 degrees.
inline constexpr float kSeat[3] = {0.0000f, 0.1114f, 0.3272f};
inline constexpr float kBoxMin[3] = {-0.1156f, -0.1881f, 0.0359f}, kBoxMax[3] = {0.1166f, -0.0839f, 0.1134f};
inline constexpr float kTop[3] = {0.0000f, 0.0274f, 0.3957f};
// (Taken anywhere across its two drums: handmag::Gun wide.)
inline constexpr float kGrab[3] = {0.0700f, -0.0480f, 0.4020f};
inline constexpr float kGrabTo = -0.0700f;
inline constexpr float kHook[3] = {0.0000f, 0.0274f, 0.4300f};
inline constexpr float kLowestLip = -0.0200f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, the G36C's paddle behind the well: B does nothing on it. No bolt held back, as the G36C: the handle drawn after every empty drum.
inline constexpr float kRelease[3] = {0.0000f, -0.0450f, 0.3500f};
// MEASURED: the fresh one comes in turned 20 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 20.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{0.0274f, 0.3651f}, {-0.0250f, 0.3640f}, {-0.0700f, 0.3710f}};
// Its charging handle: the G36C's, folded along its top under the carry handle: it swings out to the left as it's taken and draws the bolt carrier back with it, 10.5 cm (mg36_empty.bin 5.90 to 6.56 s).
inline constexpr float kKnob[3] = {0.0001f, 0.0540f, 0.5130f};
inline constexpr float kHandleTravel = 0.1050f;
// The bolt carrier, which its folding handle draws back; both bones' rests on the frame, the hinge {x, z} with the bolt home, and how far it swings out:
// MEASURED in its empty reload (the hinge from where the handle's bone goes: 19.1 cm across for 90 degrees). Its own two reloads begin with the carrier
// 9.4 cm back whatever is in the gun: the game's own look, not a hold-open.
inline constexpr int kCarrierBone = 2;
inline constexpr float kHandleRest[3] = {0.0f, -0.0927f, 0.2869f}, kCarrierRest[3] = {0.0f, -0.0216f, 0.0553f};
inline constexpr float kHandlePivot[2] = {0.0f, 0.4777f}, kHandleSwing = 1.5707963f;

// The hand on the magazine FITTED from its own reload (magfit grip, mg36_partial.bin 4.400 to 4.460 s, the fresh one coming up: the palm on the left drum, the fingers within 10 mm); a fist on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kMg36Hold, .fingers = magposes::kMg36Fingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kG36cLeverHold, .leverFingers = magposes::kG36cLeverFingers, .boltCatch = false,
                                   .leverSwing = kHandleSwing, .leverPivot = {kHandlePivot[0], kHandlePivot[1]}, .kickLever = 0.0f, .wide = true, .grabTo = kGrabTo};

}  // namespace mg36rows
