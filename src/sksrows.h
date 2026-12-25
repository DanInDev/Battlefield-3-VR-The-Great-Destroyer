// The SKS's rows (Weapons/SKS/SKS; dumped and recorded live on our server 2026-12-23, build\skslive: its meshes with
// it in hand, "allrec" over the game's own two reloads, sks_empty.bin and sks_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (2): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/sks.h"
#include "magposes/sks_lever.h"
}  // namespace magposes

namespace sksrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 21366, kBodyStart = 0, kDepth = 21690, kDepthStart = 21690;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1, kMagBone = 3, kDepthMag = 3, kDepthRound = -1, kDepthFrame = 2;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 440 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 49;
inline constexpr float kSpeed = 440.0f;
inline constexpr const char* kShape = "sks";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0700f, 1.0342f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0387f, 1.0342f};
inline constexpr float kPort[3] = {-0.0200f, 0.0480f, 0.4300f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0318f, -0.0806f, 0.2095f}, kLeftPalm[3] = {0.0081f, -0.0106f, 0.6305f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung back, 20 degrees.
inline constexpr float kSeat[3] = {0.0000f, 0.0912f, 0.3166f};
inline constexpr float kBoxMin[3] = {-0.0110f, -0.2234f, 0.1060f}, kBoxMax[3] = {0.0111f, -0.0887f, 0.2257f};
inline constexpr float kTop[3] = {0.0000f, 0.0026f, 0.4520f};
inline constexpr float kGrab[3] = {0.0000f, -0.0740f, 0.4860f};
inline constexpr float kHook[3] = {0.0000f, 0.0026f, 0.4925f};
inline constexpr float kLowestLip = -0.0147f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a paddle behind the well: B does nothing on it. The game drops its handle home after the last shot, so no hold-open here (the real one holds open, with no catch): the handle is drawn after every empty magazine.
inline constexpr float kRelease[3] = {0.0000f, -0.0150f, 0.4150f};
// MEASURED: the fresh one comes in turned 20 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 20.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{0.0026f, 0.4300f}, {-0.0520f, 0.4336f}, {-0.1300f, 0.4753f}};
// Its charging handle: on its right; its own reload draws it 8.41 cm straight back (sks_empty.bin 2.56 to 5.44 s).
inline constexpr float kKnob[3] = {-0.0220f, 0.0540f, 0.4785f};
inline constexpr float kHandleTravel = 0.0841f;

// The hand on the magazine FITTED from its own reload (magfit grip, sks_partial.bin 4.140 to 4.200 s, the fresh one going in: the palm and every finger on it); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kSksHold, .fingers = magposes::kSksFingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kSksLeverHold, .leverFingers = magposes::kSksLeverFingers, .boltCatch = false, .leverUnderFist = true};

}  // namespace sksrows
