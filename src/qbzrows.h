// The QBZ-95B's rows (Weapons/XP1_QBZ-95B/QBZ-95B: a bullpup, its magazine behind its grip; dumped and recorded live on our server 2026-12-23, build\qbzlive: its meshes with
// it in hand, "allrec" over the game's own two reloads, qbz_empty.bin and qbz_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (4): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/qbz.h"
#include "magposes/qbz_lever.h"
}  // namespace magposes

namespace qbzrows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 15351, kBodyStart = 0, kDepth = 16077, kDepthStart = 16077;
inline constexpr int kFrameBone = 4, kTriggerBone = 1, kHandleBone = 0, kMagBone = 2, kDepthMag = 2, kDepthRound = 5, kDepthFrame = 4;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 312, kRoundsStart = 15351;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 490 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 46;
inline constexpr float kSpeed = 490.0f;
inline constexpr const char* kShape = "qbz";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0567f, 0.5718f};
inline constexpr float kMuzzle[3] = {0.0000f, -0.0046f, 0.5718f};
inline constexpr float kPort[3] = {-0.0200f, 0.0200f, 0.1850f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0379f, -0.0996f, 0.2540f}, kLeftPalm[3] = {0.0307f, -0.0837f, 0.4407f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung back, 24 degrees, both ways.
inline constexpr float kSeat[3] = {0.0000f, 0.0703f, 0.0894f};
inline constexpr float kBoxMin[3] = {-0.0163f, -0.2727f, 0.0503f}, kBoxMax[3] = {0.0163f, -0.0795f, 0.1759f};
inline constexpr float kTop[3] = {0.0000f, -0.0092f, 0.1570f};
inline constexpr float kGrab[3] = {0.0000f, -0.1310f, 0.2050f};
inline constexpr float kHook[3] = {0.0000f, -0.0092f, 0.2124f};
inline constexpr float kLowestLip = -0.0600f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a paddle behind the well: B does nothing on it. No hold-open (gunfacts.h): the handle drawn after every empty magazine.
inline constexpr float kRelease[3] = {0.0000f, -0.0450f, 0.1320f};
// MEASURED: the fresh one comes in turned 24 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 24.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{-0.0092f, 0.1424f}, {-0.1020f, 0.1464f}, {-0.1980f, 0.1980f}};
// Its charging handle: on top under the carry handle; its own reload draws it 10.75 cm straight back (qbz_empty.bin 4.63 to 4.89 s).
inline constexpr float kKnob[3] = {0.0000f, 0.0420f, 0.3920f};
inline constexpr float kHandleTravel = 0.1075f;

// The hand on the magazine FITTED from its own reload (magfit grip, qbz_empty.bin 3.750 to 3.810 s, the fresh one coming up: the palm on it, every finger within 2 mm); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kQbzHold, .fingers = magposes::kQbzFingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kQbzLeverHold, .leverFingers = magposes::kQbzLeverFingers, .boltCatch = false};

}  // namespace qbzrows
