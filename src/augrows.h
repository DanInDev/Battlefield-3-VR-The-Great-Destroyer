// The AUG A3's rows (Weapons/XP2_SteyrAug/SteyrAug: a bullpup, its magazine behind its grip; dumped and recorded live on our server 2026-12-23, build\auglive: its meshes with
// it in hand, "allrec" over the game's own two reloads, aug_empty.bin and aug_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (1): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/aug.h"
#include "magposes/aug_lever.h"
}  // namespace magposes

namespace augrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 15414, kBodyStart = 0, kDepth = 15723, kDepthStart = 15723;
inline constexpr int kFrameBone = 1, kTriggerBone = 0, kHandleBone = 2, kMagBone = 3, kDepthMag = 3, kDepthRound = 4, kDepthFrame = 1;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 309, kRoundsStart = 15414;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 670 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 45;
inline constexpr float kSpeed = 670.0f;
inline constexpr const char* kShape = "aug";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1029f, 0.6841f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0306f, 0.6841f};
inline constexpr float kPort[3] = {-0.0190f, 0.0330f, 0.1950f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0251f, -0.0684f, 0.2347f}, kLeftPalm[3] = {0.0091f, -0.0446f, 0.4786f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: turned 10 degrees at most over its last 6 cm; here straight.
inline constexpr float kSeat[3] = {0.0000f, 0.0973f, 0.1051f};
inline constexpr float kBoxMin[3] = {-0.0129f, -0.2421f, 0.0499f}, kBoxMax[3] = {0.0129f, -0.0855f, 0.1329f};
inline constexpr float kTop[3] = {0.0000f, 0.0118f, 0.1840f};
inline constexpr float kGrab[3] = {0.0000f, -0.0920f, 0.1980f};
inline constexpr float kHook[3] = {0.0000f, 0.0118f, 0.2120f};
inline constexpr float kLowestLip = -0.0371f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, behind the well. Its bolt holds open on an empty magazine (gunfacts.h, a catch behind the well).
inline constexpr float kRelease[3] = {0.0000f, -0.0300f, 0.1480f};
inline constexpr float kBoltRelease[3] = {0.0200f, -0.0250f, 0.1430f};
// Its charging handle: the knob of a long rod on its left, forward by the front grip. Neither its reloads nor its shots move it: its travel DERIVED.
inline constexpr float kKnob[3] = {0.0290f, 0.0350f, 0.4600f};
inline constexpr float kHandleTravel = 0.1000f;

// The hand on the magazine FITTED from its own reload (magfit grip, aug_partial.bin 3.015 to 3.075 s: every finger within 3 mm, the palm 12 mm off); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kAugHold, .fingers = magposes::kAugFingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kAugLeverHold, .leverFingers = magposes::kAugLeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}, .leverUnderFist = true};

}  // namespace augrows
