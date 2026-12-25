// The MTAR-21's rows (Weapons/XP2_MTAR/MTAR: a bullpup, its magazine behind its grip; dumped and recorded live on our server 2026-12-23, build\mtar21live: its meshes with
// it in hand, "allrec" over the game's own two reloads, mtar21_empty.bin and mtar21_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/mtar21.h"
#include "magposes/mtar21_lever.h"
}  // namespace magposes

namespace mtar21rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 20511, kBodyStart = 186, kDepth = 20697, kDepthStart = 20697;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 1, kMagBone = 2, kDepthMag = 3, kDepthRound = 0, kDepthFrame = 4;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 186, kRoundsStart = 0;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 570 m/s. Its vaults aren't in it: 2.5, right, as the game's data matches (the log finds it).
inline constexpr size_t kSpreadRow = 42;
inline constexpr float kSpeed = 570.0f;
inline constexpr const char* kShape = "mtar21";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1136f, 0.5449f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0278f, 0.5449f};
inline constexpr float kPort[3] = {-0.0220f, 0.0350f, 0.1400f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0316f, -0.0676f, 0.1984f}, kLeftPalm[3] = {0.0156f, -0.0432f, 0.4032f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: straight, 4 degrees at most.
inline constexpr float kSeat[3] = {0.0000f, 0.0669f, 0.0618f};
inline constexpr float kBoxMin[3] = {-0.0117f, -0.2141f, 0.0532f}, kBoxMax[3] = {0.0117f, -0.0891f, 0.1235f};
inline constexpr float kTop[3] = {0.0000f, -0.0221f, 0.1420f};
inline constexpr float kGrab[3] = {0.0000f, -0.0990f, 0.1490f};
inline constexpr float kHook[3] = {0.0000f, -0.0221f, 0.1683f};
inline constexpr float kLowestLip = -0.0503f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, behind the well, a paddle: B does nothing on it. Its bolt holds open on an empty magazine (gunfacts.h, a catch behind the well).
inline constexpr float kRelease[3] = {0.0000f, -0.0450f, 0.1080f};
inline constexpr float kBoltRelease[3] = {0.0000f, -0.0450f, 0.0980f};
// Its charging handle: on its left; its own reload draws it 11.16 cm straight back (mtar21_empty.bin 2.53 to 5.14 s).
inline constexpr float kKnob[3] = {0.0340f, 0.0450f, 0.3900f};
inline constexpr float kHandleTravel = 0.1116f;

// The hand on the magazine FITTED from its own reload (magfit grip, mtar21_empty.bin 4.203 to 4.250 s, the fresh one under the well: every finger within 4 mm, the palm 12 mm off); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kMtar21Hold, .fingers = magposes::kMtar21Fingers, .button = false, .noKnock = true,
                                   .leverHold = magposes::kMtar21LeverHold, .leverFingers = magposes::kMtar21LeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}, .leverUnderFist = true};

}  // namespace mtar21rows
