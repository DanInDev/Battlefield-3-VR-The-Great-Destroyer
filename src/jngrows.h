// The JNG-90's rows (Weapons/XP2_JNG90/JNG90: a bolt action; its magazine almost flush, 1.3 cm under the stock; dumped and recorded live on our server 2026-12-23, build\jnglive: its meshes with
// it in hand, "allrec" over the game's own two reloads, jng_empty.bin and jng_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/jng.h"
}  // namespace magposes

namespace jngrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 17481, kBodyStart = 0, kDepth = 17481, kDepthStart = 17481;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 2, kMagBone = 1, kDepthMag = 1, kDepthRound = -1, kDepthFrame = 3;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 560 m/s. Its two vaults aren't in it: 5, read in the client's memory.
inline constexpr size_t kSpreadRow = 54;
inline constexpr float kSpeed = 560.0f;
inline constexpr const char* kShape = "jng";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1046f, 1.0586f};
inline constexpr float kMuzzle[3] = {0.0007f, 0.0518f, 1.0586f};
inline constexpr float kPort[3] = {-0.0120f, 0.0500f, 0.4000f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0431f, -0.0764f, 0.1811f}, kLeftPalm[3] = {0.0140f, -0.0126f, 0.5967f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: straight, 8 degrees at most.
inline constexpr float kSeat[3] = {0.0000f, 0.0995f, 0.3225f};
inline constexpr float kBoxMin[3] = {-0.0133f, -0.1337f, 0.0402f}, kBoxMax[3] = {0.0148f, -0.0927f, 0.1099f};
inline constexpr float kTop[3] = {0.0000f, 0.0069f, 0.3958f};
inline constexpr float kGrab[3] = {0.0000f, -0.0276f, 0.3976f};
inline constexpr float kHook[3] = {0.0000f, 0.0069f, 0.4289f};
inline constexpr float kLowestLip = -0.0210f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a catch behind the well: B does nothing on it. Its bolt is worked by hand after every shot and after an empty magazine (turnboltrows.h): the chamber stays as it was.
inline constexpr float kRelease[3] = {0.0000f, -0.0300f, 0.3500f};
// Its charging handle: its bolt's, turnbolt's to work (turnboltrows.h), not handmag's: the ball's middle at rest; how far the bolt comes back (jng_shot.bin, jng_empty.bin).
inline constexpr float kKnob[3] = {-0.0440f, 0.0055f, 0.3090f};
inline constexpr float kHandleTravel = 0.1029f;

// The hand on the magazine FITTED from its own reload (magfit grip, jng_partial.bin 4.200 to 4.260 s, the fresh one coming up: held by its base, the palm 10 mm off it); no handle of handmag's.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {0.0f, 0.0f, 0.0f},
                                   .leverTravel = 0.0f, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kJngHold, .fingers = magposes::kJngFingers, .button = false, .noKnock = true,
                                   .boltCatch = false};

}  // namespace jngrows
