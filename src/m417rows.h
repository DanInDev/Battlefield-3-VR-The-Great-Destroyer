// The M417's rows (Weapons/XP2_HK417/HK417: the M27 IAR's sibling: the same seat, port cover and T; dumped and recorded live on our server 2026-12-23, build\m417live: its meshes with
// it in hand, "allrec" over the game's own two reloads, m417_empty.bin and m417_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (4): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/m417.h"
#include "magposes/m417_lever.h"
}  // namespace magposes

namespace m417rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 12630, kBodyStart = 312, kDepth = 12942, kDepthStart = 12942;
inline constexpr int kFrameBone = 4, kTriggerBone = 1, kHandleBone = 0, kMagBone = 3, kDepthMag = 4, kDepthRound = 0, kDepthFrame = 5;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 312, kRoundsStart = 0;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 450 m/s. Its vaults aren't in it: 3.5,
// the second's decrease 8, read in the client's memory.
inline constexpr size_t kSpreadRow = 43;
inline constexpr float kSpeed = 450.0f;
inline constexpr const char* kShape = "m417";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1036f, 0.9614f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0416f, 0.9614f};
inline constexpr float kPort[3] = {-0.0200f, 0.0430f, 0.4100f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0633f, -0.0910f, 0.2236f}, kLeftPalm[3] = {0.0087f, -0.0220f, 0.6084f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: straight, 2 degrees on the way out.
inline constexpr float kSeat[3] = {0.0000f, 0.1312f, 0.3429f};
inline constexpr float kBoxMin[3] = {-0.0169f, -0.2668f, 0.0381f}, kBoxMax[3] = {0.0169f, -0.0899f, 0.1246f};
inline constexpr float kTop[3] = {0.0000f, 0.0413f, 0.4150f};
inline constexpr float kGrab[3] = {0.0000f, -0.0900f, 0.4230f};
inline constexpr float kHook[3] = {0.0000f, 0.0413f, 0.4490f};
inline constexpr float kLowestLip = -0.0489f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, the M27's place. Its bolt holds open on an empty magazine (gunfacts.h, a catch).
inline constexpr float kRelease[3] = {-0.0190f, -0.0200f, 0.3700f};
inline constexpr float kBoltRelease[3] = {0.0200f, 0.0000f, 0.3760f};
// Its charging handle: the T at the receiver's back top. Neither reload moves it, and its bone carries small pieces at the stock too, so it is worked without being drawn moving (HeldMagBones lever -1); its travel DERIVED, the M27's.
inline constexpr float kKnob[3] = {0.0000f, 0.0610f, 0.2650f};
inline constexpr float kHandleTravel = 0.0950f;

// The hand on the magazine FITTED from its own reload (magfit grip, m417_partial.bin 3.750 to 3.797 s, the fresh one coming up: every finger within 5 mm, the palm on it); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM417Hold, .fingers = magposes::kM417Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kM417LeverHold, .leverFingers = magposes::kM417LeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}};

}  // namespace m417rows
