// The PP-19's rows (Weapons/XP1_PP-19/PP-19: its magazine a tube under its barrel, 24 cm long, which is its front grip too; dumped and recorded live on our server 2026-12-23, build\pp19live: its meshes with
// it in hand, "allrec" over the game's own two reloads, pp19_empty.bin and pp19_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (2): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/pp19.h"
#include "magposes/pp19_lever.h"
}  // namespace magposes

namespace pp19rows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top round.
inline constexpr unsigned kBody = 14952, kBodyStart = 0, kDepth = 15936, kDepthStart = 15936;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1, kMagBone = 3, kDepthMag = 3, kDepthRound = -1, kDepthFrame = 2;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 320 m/s. Its two vaults aren't in it: 2.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 50;
inline constexpr float kSpeed = 320.0f;
inline constexpr const char* kShape = "pp19";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0661f, 0.6733f};
inline constexpr float kMuzzle[3] = {-0.0002f, 0.0206f, 0.6733f};
inline constexpr float kPort[3] = {-0.0200f, 0.0320f, 0.3600f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0312f, -0.0797f, 0.1934f}, kLeftPalm[3] = {0.0043f, -0.0677f, 0.5018f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung up, 32 degrees.
inline constexpr float kSeat[3] = {0.0000f, 0.1461f, 0.5040f};
inline constexpr float kBoxMin[3] = {-0.0277f, -0.2009f, -0.1333f}, kBoxMax[3] = {0.0273f, -0.1288f, 0.1121f};
inline constexpr float kTop[3] = {0.0000f, 0.0173f, 0.4980f};
// (By the tube's back end, where its reload's hand has it: its front half is the gun's front grip, the game's palm at z 0.502, and stays it. Its reload's hand takes it
// from below, the palm up, its middle 3.7 cm under this.)
inline constexpr float kGrab[3] = {0.0000f, -0.0320f, 0.4100f};
inline constexpr float kHook[3] = {0.0000f, 0.0173f, 0.6128f};
inline constexpr float kLowestLip = -0.0090f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a lever behind the tube: B does nothing on it. No hold-open (nothing in the recordings holds it back): the handle drawn after every empty magazine.
inline constexpr float kRelease[3] = {0.0000f, -0.0300f, 0.3600f};
// MEASURED: the fresh one comes in turned 32 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 32.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{0.0173f, 0.3833f}, {-0.0200f, 0.3707f}, {-0.0500f, 0.3832f}};
// Its charging handle: on its right; its own reload draws it only 2.62 cm (pp19_empty.bin 5.36 to 5.63 s), so this one too.
inline constexpr float kKnob[3] = {-0.0250f, 0.0317f, 0.4140f};
inline constexpr float kHandleTravel = 0.0262f;

// The hand on the magazine its own reload's (magfit vanilla, pp19_empty.bin 2.780 to 2.840 s, 6 mm lower: the palm under the tube, the fingers closed onto it; magfit's
// grip found only a hand with its thumb folded across); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kPp19Hold, .fingers = magposes::kPp19Fingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kPp19LeverHold, .leverFingers = magposes::kPp19LeverFingers, .boltCatch = false, .nearer = true, .leverUnderFist = true};

}  // namespace pp19rows
