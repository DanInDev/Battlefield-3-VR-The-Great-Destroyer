// The L96's rows (Weapons/XP1_L96/L96: a bolt action; its magazine almost flush, 1.2 cm under the stock; dumped and recorded live on our server 2026-12-23, build\l96live: its meshes with
// it in hand, "allrec" over the game's own two reloads, l96_empty.bin and l96_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/l96.h"
}  // namespace magposes

namespace l96rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 13311, kBodyStart = 0, kDepth = 14895, kDepthStart = 14895;
inline constexpr int kFrameBone = 3, kTriggerBone = 0, kHandleBone = 1, kMagBone = 2, kDepthMag = 2, kDepthRound = -1, kDepthFrame = 3;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 540 m/s. Its two vaults aren't in it: 5, read in the client's memory.
inline constexpr size_t kSpreadRow = 53;
inline constexpr float kSpeed = 540.0f;
inline constexpr const char* kShape = "l96";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1104f, 1.3125f};
inline constexpr float kMuzzle[3] = {-0.0001f, 0.0641f, 1.3125f};
inline constexpr float kPort[3] = {-0.0120f, 0.0640f, 0.5000f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0530f, -0.0567f, 0.2732f}, kLeftPalm[3] = {0.0053f, -0.0190f, 0.6425f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: straight, 8 degrees at most.
inline constexpr float kSeat[3] = {0.0000f, 0.1412f, 0.4484f};
inline constexpr float kBoxMin[3] = {-0.0119f, -0.1929f, 0.0104f}, kBoxMax[3] = {0.0119f, -0.0830f, 0.1065f};
inline constexpr float kTop[3] = {0.0000f, 0.0582f, 0.4962f};
inline constexpr float kGrab[3] = {0.0000f, -0.0458f, 0.5068f};
inline constexpr float kHook[3] = {0.0000f, 0.0582f, 0.5520f};
inline constexpr float kLowestLip = -0.0398f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a catch behind the well: B does nothing on it. Its bolt is worked by hand after every shot and after an empty magazine (turnboltrows.h): the chamber stays as it was.
inline constexpr float kRelease[3] = {0.0000f, -0.0380f, 0.4500f};
// Its charging handle: its bolt's, turnbolt's to work (turnboltrows.h), not handmag's: the ball's middle at rest; how far the bolt comes back (l96_shot.bin, l96_empty.bin).
inline constexpr float kKnob[3] = {-0.0580f, 0.0225f, 0.4030f};
inline constexpr float kHandleTravel = 0.1029f;

// The hand on the magazine FITTED from its own reload (magfit grip, l96_partial.bin 4.200 to 4.260 s, the fresh one coming up: held by its base, the palm 6 mm off it); no handle of handmag's.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {0.0f, 0.0f, 0.0f},
                                   .leverTravel = 0.0f, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kL96Hold, .fingers = magposes::kL96Fingers, .button = false, .noKnock = true,
                                   .boltCatch = false};

}  // namespace l96rows
