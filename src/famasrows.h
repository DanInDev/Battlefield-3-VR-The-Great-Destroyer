// The FAMAS's rows (Weapons/XP1_FAMAS/FAMAS: a bullpup, its magazine behind its grip; dumped and recorded live on our server 2026-12-23, build\famaslive: its meshes with
// it in hand, "allrec" over the game's own two reloads, famas_empty.bin and famas_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/famas.h"
#include "magposes/famas_lever.h"
}  // namespace magposes

namespace famasrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 16065, kBodyStart = 0, kDepth = 16401, kDepthStart = 16401;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 1, kMagBone = 2, kDepthMag = 2, kDepthRound = 4, kDepthFrame = 3;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 312, kRoundsStart = 16065;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 630 m/s. Its vaults aren't in it: 2.5, right, as the game's data matches (the log finds it).
inline constexpr size_t kSpreadRow = 40;
inline constexpr float kSpeed = 630.0f;
inline constexpr const char* kShape = "famas";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0723f, 0.7144f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0093f, 0.7144f};
inline constexpr float kPort[3] = {-0.0200f, 0.0300f, 0.1700f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0258f, -0.0997f, 0.2295f}, kLeftPalm[3] = {0.0201f, -0.0695f, 0.4621f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: tipped up to 12 degrees by its own hand on the way out and 8 on the way in; here straight, as the real one goes.
inline constexpr float kSeat[3] = {0.0000f, 0.0682f, 0.0736f};
inline constexpr float kBoxMin[3] = {-0.0134f, -0.2413f, 0.0553f}, kBoxMax[3] = {0.0134f, -0.0922f, 0.1180f};
inline constexpr float kTop[3] = {0.0000f, -0.0241f, 0.1600f};
inline constexpr float kGrab[3] = {0.0000f, -0.1230f, 0.1610f};
inline constexpr float kHook[3] = {0.0000f, -0.0241f, 0.1917f};
inline constexpr float kLowestLip = -0.0721f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, in front of the well. No hold-open (gunfacts.h): the handle drawn after every empty magazine.
inline constexpr float kRelease[3] = {0.0000f, -0.0600f, 0.2050f};
// Its charging handle: across the top under its carry handle, out to both sides; its own reload draws it 7.34 cm straight back (famas_empty.bin 5.69 to 6.06 s).
inline constexpr float kKnob[3] = {0.0220f, 0.0505f, 0.4330f};
inline constexpr float kHandleTravel = 0.0734f;

// The hand on the magazine FITTED from its own reload (magfit grip, famas_partial.bin 4.700 to 4.830 s: every finger within 2 mm, the palm 22 mm off); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kFamasHold, .fingers = magposes::kFamasFingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kFamasLeverHold, .leverFingers = magposes::kFamasLeverFingers, .boltCatch = false};

}  // namespace famasrows
