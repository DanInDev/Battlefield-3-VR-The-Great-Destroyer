// The M27 IAR's rows (Weapons/M27IAR/M27IAR: the support class's automatic rifle, an HK416 with a heavy barrel; measured live 2026-12-20 on our server,
// build\m27live: weapon.txt "dumpown 13392 0" and "dumpown 13704 13704" with it in hand, "allrec" over the game's own reloads: m27_partial.bin, a reload
// with a round left, and m27_empty.bin, the last round fired), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode
// only: the campaign never draws it) and tools/m27test.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on the gun's frame bone (2, in both passes): x to its left, y up, z to the muzzle, metres. Its body 13392/0: 0 the charging handle (the T at
// the receiver's back top, z 0.261 to 0.27, its shaft forward to 0.423), 1 the trigger, 2 the frame, 3 the ejection port's cover (on the right, x -0.024
// to -0.010), 4 the magazine. Its depth pass 13704/13704 has the same five, then 5 the top round. A draw of its own lies after the body, 312/13392, on a
// palette of its own (the magazine's witness side: bones 2 and 4 only; nothing that moves apart from the magazine).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/m27.h"
#include "magposes/m27_lever.h"
}  // namespace magposes

namespace m27rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 13392, kBodyStart = 0, kDepth = 13704, kDepthStart = 13704;
inline constexpr int kFrameBone = 2, kHandleBone = 0, kTriggerBone = 1, kCoverBone = 3, kMagBone = 4, kDepthRound = 5;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: tools/recoil/stances.tsv, its jumping and sprinting 7; its vaults its base, as every
// census row's), at its bullets' 650 m/s (IsBulletSpeed has it). Its name in the held guns' (gunprofile.h kNames "m27"); its collision shape made on the
// player's PC once it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\m27live).
inline constexpr size_t kSpreadRow = 28;  // after the ACR's (27): skin.cpp asserts it is the table's last
inline constexpr const char* kShape = "m27";

// Its sights: the learner's line along the rail's top (y 0.0815) at the muzzle's z, level (its irons fold under its optics: attachments).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0815f, 0.9546f};
// Its muzzle: the frame's furthest vertices (z 0.9546), the bore's middle (the learner's: y 0.0416).
inline constexpr float kMuzzle[3] = {0.0f, 0.0416f, 0.9546f};
// Its ejection port: behind its cover (bone 3: x -0.0239 to -0.0104, y 0.030 to 0.056, z 0.364 to 0.456), on the receiver's right; its shell effect's
// place in its data not read yet.
inline constexpr float kPort[3] = {-0.020f, 0.043f, 0.410f};
// The game's palms on it, as the learner read them on the bench (2026-12-20, heldguns.txt's row for body 13392).
inline constexpr float kRightPalm[3] = {-0.0635f, -0.0911f, 0.2248f}, kLeftPalm[3] = {0.0102f, -0.0221f, 0.6113f};

// ---- Its magazine and handle by hand (handmag; #72, #75) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.1312 0.3429), unturned. Seated on the frame it is
// x -0.0113 to 0.0113, y -0.2147 to 0.0413 (its lips' top), z 0.3810 to 0.4920: a long box (the game counts 45) curved forward, its top's front at
// z 0.449; in its own vertices' space (its seat taken off) below. In the empty reload the fresh one waits about a second 9 mm short of its seat, turned
// 2.3 degrees (m27_empty.bin 4.9 to 6.0 s), then goes home: the game's hand slapping it in.
inline constexpr float kSeat[3] = {0.0f, 0.1312f, 0.3429f};
inline constexpr float kBoxMin[3] = {-0.0113f, -0.3459f, 0.0381f}, kBoxMax[3] = {0.0113f, -0.0899f, 0.1491f};
// Its top's middle (its lips', z 0.381 to 0.449), the middle of what hangs below the well (magfit's "middle below the well": y -0.129, z 0.432), its
// top's front corner.
inline constexpr float kTop[3] = {0.0f, 0.0413f, 0.415f};
inline constexpr float kGrab[3] = {0.0f, -0.129f, 0.432f};
inline constexpr float kHook[3] = {0.0f, 0.0413f, 0.449f};
// The well's lowest lip round it, -0.049 (the frame's walls beside the magazine, within 1 cm of its back and front: m27test 3): its top leaves the
// well 9.0 cm down (the mouth).
// MEASURED, the way the game's own reloads take it: straight down the well till its top is out (m27test 4), then away to the left and turned; the fresh
// one up the same way.
inline constexpr float kLowestLip = -0.049f;
inline constexpr float kMouth = kLowestLip - 0.0413f;
// DERIVED from the real gun (the AR family's: a button on the receiver's right over the trigger guard's front, at the well's back): its frame is 1.8 cm
// wide of the middle there (x -0.0177 at z 0.37), the trigger (bone 1) at z 0.333 to 0.347.
inline constexpr float kRelease[3] = {-0.019f, -0.020f, 0.370f};
inline constexpr bool kButton = true;
// Its bolt holds open on an empty magazine (the AR family's; gunfacts.h "M27 IAR", a catch). DERIVED: the AR's bolt catch on the receiver's left over
// the well's back, where the left thumb reaches from the magazine (the mesh has no part of its own for it).
inline constexpr float kBoltRelease[3] = {0.020f, 0.000f, 0.376f};
// Its charging handle: the T at the receiver's back top (the handle bone's T, x -0.0219 to 0.0233, y 0.056 to 0.066, z 0.261 to 0.270), drawn straight
// back. The game never moves it: neither of its reloads draws the handle (the bone still in both recordings), the bolt home by the catch. Its travel
// DERIVED as the ACR's: the 5.56 carrier's stroke of the AR family (9.5 cm), till a recording of its fire moves the bone.
inline constexpr float kKnob[3] = {0.0f, 0.061f, 0.265f};
inline constexpr float kHandleTravel = 0.095f;

// Every place above. The hand on the magazine FITTED from its own recorded reload (magposes/m27.h: the game's hand bringing the fresh one up the well,
// m27_partial.bin 4.600 to 4.950 s, magfit grip: the palm 2.0 mm off it, every finger within 4 mm); on the T a fitted hand (m27_lever.h)
//. A button gun: the magazine drops, the hand takes it straight down the well; nothing knocks it out (no back edge
// given, as the M4A1's).
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM27Hold, .fingers = magposes::kM27Fingers, .button = kButton, .noKnock = false,
                                   .leverHold = magposes::kM27LeverHold, .leverFingers = magposes::kM27LeverFingers, .boltCatch = true, .release = {kBoltRelease[0], kBoltRelease[1], kBoltRelease[2]}};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kM27LeverHold && kMag.way == nullptr && kMag.rockIn == 0.0f,
              "the M27: its magazine's hand fitted from its own reload, a fitted hand on its T, straight down the well");

}  // namespace m27rows
