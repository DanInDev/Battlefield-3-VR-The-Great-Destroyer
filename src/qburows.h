// The QBU-88's rows (Weapons/XP1_QBU-88/QBU-88: a bullpup, its magazine behind its grip; dumped and recorded live on our server 2026-12-23, build\qbulive: its meshes with
// it in hand, "allrec" over the game's own two reloads, qbu_empty.bin and qbu_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/boxmagtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on its frame bone (2): x to its left, y up, z to the muzzle, metres. docs/research/box-magazines.md has how each was measured.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/qbu.h"
#include "magposes/qbu_lever.h"
}  // namespace magposes

namespace qburows {

// Its draws (index count, start) and their bones; its depth pass's magazine and top rounds.
inline constexpr unsigned kBody = 13365, kBodyStart = 0, kDepth = 13656, kDepthStart = 13656;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1, kMagBone = 3, kDepthMag = 3, kDepthRound = 5, kDepthFrame = 2;
// Its rounds, drawn apart, on their own bone 0.
inline constexpr unsigned kRoundsCount = 291, kRoundsStart = 13365;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 550 m/s. Its two vaults aren't in it: 3.5, read in the client's memory.
inline constexpr size_t kSpreadRow = 48;
inline constexpr float kSpeed = 550.0f;
inline constexpr const char* kShape = "qbu";

// Its sights: the height of the game's zoomed eye over its irons (NoOptics; measured against the PDW-R's in one life, the USAS-12's found within 1 mm the
// same way), a level line. Its muzzle the frame's furthest vertices. Its port DERIVED.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0000f, 0.0999f, 0.9121f};
inline constexpr float kMuzzle[3] = {0.0000f, 0.0071f, 0.9121f};
inline constexpr float kPort[3] = {-0.0200f, 0.0250f, 0.1800f};
// The game's palms on it (the learner's, 2026-12-23).
inline constexpr float kRightPalm[3] = {-0.0398f, -0.0921f, 0.2328f}, kLeftPalm[3] = {-0.0041f, -0.0581f, 0.5139f};

// ---- Its magazine and handle by hand (handmag; #72) ----
// MEASURED: the magazine's seat, unturned; its own vertices' box; its top's middle and front corner; the middle of what hangs below the well (magfit's);
// the well's lowest lip. The game's reload: hooked in at the front and swung back, 24 degrees.
inline constexpr float kSeat[3] = {0.0000f, 0.0804f, 0.1022f};
inline constexpr float kBoxMin[3] = {-0.0124f, -0.1836f, 0.0391f}, kBoxMax[3] = {0.0124f, -0.0923f, 0.1094f};
inline constexpr float kTop[3] = {0.0000f, -0.0119f, 0.1760f};
inline constexpr float kGrab[3] = {0.0000f, -0.0840f, 0.1770f};
inline constexpr float kHook[3] = {0.0000f, -0.0119f, 0.2089f};
inline constexpr float kLowestLip = -0.0646f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// DERIVED: its magazine's release, a paddle behind the well: B does nothing on it. The game drops its handle home after the last shot, so no hold-open here (the real one holds open, with no catch): the handle is drawn after every empty magazine.
inline constexpr float kRelease[3] = {0.0000f, -0.0500f, 0.1320f};
// MEASURED: the fresh one comes in turned 24 degrees, bottom forward, about its front: its rock in.
inline constexpr float kRockIn = 24.0f * 3.14159265f / 180.0f;
// Its back edge, seated, {y, z} at its top, middle and bottom: what a fresh one knocks it out by.
inline constexpr float kBack[3][2] = {{-0.0119f, 0.1435f}, {-0.0550f, 0.1430f}, {-0.1000f, 0.1413f}};
// Its charging handle: on its right; its own reload draws it 12.89 cm straight back (qbu_empty.bin 5.14 to 5.48 s).
inline constexpr float kKnob[3] = {-0.0300f, 0.0280f, 0.3520f};
inline constexpr float kHandleTravel = 0.1289f;

// The hand on the magazine FITTED from its own reload (magfit grip, qbu_empty.bin 4.000 to 4.060 s, the fresh one under the well: the palm and every finger on it); a fitted hand on its handle.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kQbuHold, .fingers = magposes::kQbuFingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kQbuLeverHold, .leverFingers = magposes::kQbuLeverFingers, .boltCatch = false, .leverUnderFist = true};

}  // namespace qburows
