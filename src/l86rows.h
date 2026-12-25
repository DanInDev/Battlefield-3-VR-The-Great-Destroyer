// The L86A2's rows (Weapons/XP2_L86/L86: the L85A2's long brother, a bullpup; dumped and recorded live on our server 2026-12-23, build\l86live: its meshes with
// it in hand, "allrec" over the game's own two reloads, l86_empty.bin and l86_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (2): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/l86.h"
#include "magposes/l86_lever.h"
}  // namespace magposes

namespace l86rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 16785, kBodyStart = 0, kDepth = 16785, kDepthStart = 16785;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 3, kMagBone = 1, kDepthMag = 1, kDepthRound = -1, kDepthFrame = 2;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 640 m/s. Its two vaults aren't in it: 3.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 47;
inline constexpr float kSpeed = 640.0f;
inline constexpr const char* kShape = "l86";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.1192f, 0.8234f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0368f, 0.8234f};
inline constexpr float kPort[3] = {-0.0180f, 0.0350f, 0.1900f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0397f, -0.0641f, 0.2050f}, kLeftPalm[3] = {0.0016f, -0.0387f, 0.4153f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: 3 degrees at most over its last 6 cm.
inline constexpr float kSeat[3] = {0.0000f, 0.1125f, 0.0637f};
inline constexpr float kBoxMin[3] = {-0.0110f, -0.2573f, 0.0455f}, kBoxMax[3] = {0.0110f, -0.0880f, 0.1320f};
inline constexpr float kTop[3] = {0.0000f, 0.0246f, 0.1400f};
inline constexpr float kGrab[3] = {0.0000f, -0.0950f, 0.1530f};
inline constexpr float kHook[3] = {0.0000f, 0.0246f, 0.1700f};
inline constexpr float kLowestLip = -0.0412f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, the L85A2's, a button on the left over the magazine's front. Its bolt holds open on an empty magazine (gunfacts.h, the L85A2's catch).
inline constexpr float kRelease[3] = {0.0180f, 0.0040f, 0.1810f};
inline constexpr float kBoltRelease[3] = {0.0190f, 0.0340f, 0.1840f};
// A bullpup's take (the L85A2's, handmag::Gun grabForward): the fitted hand's middle is well forward of the grab.
inline constexpr float kGrabForward = 0.080f;
// Its charging handle: on the receiver's right over the magazine. Neither its reloads nor its shots move it: its travel the L85A2's, the same action.
inline constexpr float kKnob[3] = {-0.0230f, 0.0410f, 0.1640f};
inline constexpr float kHandleTravel = 0.0930f;

// The hand on the magazine FITTED from its own reload (magfit grip, l86_empty.bin 2.890 to 2.950 s, taking the seated one from in front: the palm 2 mm off it, every finger within 5 mm); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kL86Hold, .fingers = magposes::kL86Fingers, .button = true, .noKnock = true,
                                   .leverHold = magposes::kL86LeverHold, .leverFingers = magposes::kL86LeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}, .grabForward = kGrabForward, .leverUnderFist = true};

}  // namespace l86rows
