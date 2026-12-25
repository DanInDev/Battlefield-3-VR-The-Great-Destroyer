// The SCAR-L's rows (Weapons/XP2_SCAR-L/SCAR-L; dumped and recorded live on our server 2026-12-23, build\scarllive: its meshes with
// it in hand, "allrec" over the game's own two reloads, scarl_empty.bin and scarl_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (4): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/scarl.h"
#include "magposes/scarl_lever.h"
}  // namespace magposes

namespace scarlrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 17826, kBodyStart = 0, kDepth = 18285, kDepthStart = 18285;
inline constexpr int kFrameBone = 4, kTriggerBone = 0, kHandleBone = 3, kMagBone = 2, kDepthMag = 2, kDepthRound = 1, kDepthFrame = 4;
// Its top round, a second bone of the body's draw that goes with the magazine.
inline constexpr int kRoundBone = 1;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 580 m/s. Its vaults aren't in it: 2.5, right, as the game's data matches (the log finds it).
inline constexpr size_t kSpreadRow = 41;
inline constexpr float kSpeed = 580.0f;
inline constexpr const char* kShape = "scarl";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1033f, 0.8789f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0256f, 0.8789f};
inline constexpr float kPort[3] = {-0.0180f, 0.0290f, 0.4450f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0541f, -0.1057f, 0.2608f}, kLeftPalm[3] = {0.0049f, -0.0353f, 0.5905f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: 9 degrees at most, straight down once its top is out.
inline constexpr float kSeat[3] = {0.0000f, 0.0839f, 0.3588f};
inline constexpr float kBoxMin[3] = {-0.0167f, -0.2974f, 0.0642f}, kBoxMax[3] = {0.0169f, -0.0677f, 0.1603f};
inline constexpr float kTop[3] = {0.0000f, 0.0161f, 0.4600f};
inline constexpr float kGrab[3] = {0.0000f, -0.1340f, 0.4700f};
inline constexpr float kHook[3] = {0.0000f, 0.0161f, 0.4950f};
inline constexpr float kLowestLip = -0.0683f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, on the right behind the well. Its bolt holds open on an empty magazine (gunfacts.h, a catch).
inline constexpr float kRelease[3] = {-0.0190f, -0.0200f, 0.4100f};
inline constexpr float kBoltRelease[3] = {0.0200f, 0.0000f, 0.4050f};
// Its charging handle: on its left, its other piece the bolt seen in the port; its own reload draws it 14.13 cm straight back (scarl_empty.bin 2.41 to 4.83 s).
inline constexpr float kKnob[3] = {0.0240f, 0.0580f, 0.5550f};
inline constexpr float kHandleTravel = 0.1413f;

// The hand on the magazine FITTED from its own reload (magfit grip, scarl_empty.bin 2.740 to 2.815 s, the seated one taken: every finger within 4 mm, the palm 5 mm off); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kScarlHold, .fingers = magposes::kScarlFingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kScarlLeverHold, .leverFingers = magposes::kScarlLeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}, .leverUnderFist = true};

}  // namespace scarlrows
