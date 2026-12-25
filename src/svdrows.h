// The SVD's rows (Weapons/SVD/SVD: the recon's Dragunov; measured live 2026-12-20 on our server, build\svdlive: weapon.txt "dumpown 17529 0" and
// "dumpown 17907 17907" with it in hand, "allrec" over the game's own reloads: svd_partial.bin, a reload with a round left, and svd_empty.bin, the last
// round fired), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only: the campaign never draws it) and
// tools/svdtest.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Places are on the gun's frame bone (2, in both passes): x to its left, y up, z to the muzzle, metres. Its body 17529/0: 0 the charging handle with
// its carrier (the knob out of the right side, x to -0.032 at z 0.56 to 0.578), 1 the trigger, 2 the frame, 3 the magazine (a short straight 10-round
// box, x -0.015 to 0.011, y -0.083 to 0.023, z 0.464 to 0.542). Its depth pass 17907/17907 has the same four, then 4 the top round.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/svd.h"
#include "magposes/svd_lever.h"
}  // namespace magposes

namespace svdrows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 17529, kBodyStart = 0, kDepth = 17907, kDepthStart = 17907;
inline constexpr int kFrameBone = 2, kTriggerBone = 1, kHandleBone = 0, kMagBone = 3, kDepthRound = 4;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: standing 3.5, moving 4.5, jumping 7, sprinting 5, 0.8 a shot; its vaults its
// base 3.5, read in the client's memory with its recoil 10, 1.5 a shot, -0.3 to -0.1 sideways, 10, 6), at its bullets' 530 m/s: no other gun's, so
// IsBulletSpeed has it by this row. Its name in the held guns' (gunprofile.h kNames "svd"); its collision shape made on the player's PC once it's held
// (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\svdlive).
inline constexpr size_t kSpreadRow = 31;  // after the A-91's (30): skin.cpp asserts it is the table's last
inline constexpr float kSpeed = 530.0f;
inline constexpr const char* kShape = "svd";

// Its sights: the learner's line along its top (y 0.0879) at the muzzle's z, level.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0879f, 1.2598f};
// Its muzzle: the frame's furthest vertices (z 1.2598), the bore's middle (the learner's: y 0.0372).
inline constexpr float kMuzzle[3] = {0.0f, 0.0372f, 1.2598f};
// Its ejection port: DERIVED, on the receiver's right over the magazine, the carrier's front (the real SVD throws its cases out to the right).
inline constexpr float kPort[3] = {-0.017f, 0.040f, 0.500f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt's row for body 17529).
inline constexpr float kRightPalm[3] = {-0.0291f, -0.0792f, 0.1988f}, kLeftPalm[3] = {0.0101f, -0.0112f, 0.6322f};

// ---- Its magazine and handle by hand (handmag; #72, #77) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.1147 0.4356), unturned. Seated on the frame it is
// x -0.0151 to 0.0107, y -0.0831 to 0.0232 (its lips' top), z 0.4643 to 0.5417; in its own vertices' space (its seat taken off) below.
inline constexpr float kSeat[3] = {0.0f, 0.1147f, 0.4356f};
inline constexpr float kBoxMin[3] = {-0.0151f, -0.1978f, 0.0287f}, kBoxMax[3] = {0.0107f, -0.0915f, 0.1061f};
// Its top's middle (its lips', z 0.4685 to 0.5163), the middle of what hangs below the well (magfit's: y -0.040, z 0.495), its top's front corner: the
// hook it rocks about (svdtest 3 measures it).
inline constexpr float kTop[3] = {0.0f, 0.0232f, 0.492f};
inline constexpr float kGrab[3] = {0.0f, -0.040f, 0.503f};
inline constexpr float kHook[3] = {0.0f, 0.0232f, 0.5163f};
// Its back edge, seated, {y, z} on the frame at its top, its middle and its bottom (the magazine's vertices within 4 mm of each height): what a fresh one
// knocks it out by, as the AKs'.
inline constexpr float kBack[3][2] = {{0.015f, 0.4643f}, {-0.005f, 0.4771f}, {-0.080f, 0.4643f}};
// The well's lowest lip round it, -0.0189 (the frame's walls beside the magazine, within 1 cm of its back and front: svdtest 3): its top leaves the
// well 4.2 cm down (the mouth).
inline constexpr float kLowestLip = -0.0189f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// MEASURED, the way the game's own reloads take it: rocked out forward about its front, turned up to 18.6 degrees (svd_partial.bin 4.22 to 4.41 s); the
// fresh one brought up hooked at its front, turned 28.1 degrees bottom forward (5.20 to 5.30 s), rocked home by 5.50: an AK's rock.
inline constexpr float kRockIn = 28.1f * 3.14159265f / 180.0f;
// DERIVED from the real gun (the AK's: a paddle behind the magazine, in front of the trigger guard): no button (gunfacts.h "SVD": rocked in, a paddle).
inline constexpr float kRelease[3] = {0.0f, -0.005f, 0.455f};
// Its charging handle: the knob out of the carrier's right side (x -0.0167 to -0.0319, y 0.039 to 0.062, z 0.56 to 0.578), drawn straight back.
// MEASURED, every frame (svd_empty.bin): the last shot's cycle drove it 11.31 cm back and it STAYED there (3.55 to 4.05 s): the SVD's bolt held open on
// the empty magazine. After the fresh one went in, the game's hand drew it 2.23 cm further, 13.54 cm in all, and let it go home (6.25 to 6.59 s). The
// tactical reload never moves it. No release to press: the handle is the only way home (handmag::HasRelease false; gunfacts.h byHandle).
inline constexpr float kKnob[3] = {-0.028f, 0.050f, 0.569f};
inline constexpr float kHandleTravel = 0.1354f;
inline constexpr float kHeldOpen = 0.1131f;

// Every place above. The hand on the magazine FITTED on the game's own take (magposes/svd.h: the palm 1.5 mm in it, every finger within 1.5 mm); on the
// handle a fitted hand (svd_lever.h). A paddle gun rocked 28 degrees; its bolt held open dry with the handle at kHeldOpen (leverLock: the
// handle is the carrier's, as a pistol's slide is its slide), sent home only by the handle drawn and let go (no release place).
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kSvdHold, .fingers = magposes::kSvdFingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kSvdLeverHold, .leverFingers = magposes::kSvdLeverFingers, .boltCatch = true, .release = {0.0f, 0.0f, 0.0f}, .leverLock = kHeldOpen, .leverUnderFist = true};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kSvdLeverHold && kMag.way == nullptr && !kMag.button && kMag.rockIn > 0.0f &&
                  kMag.boltCatch && !handmag::HasRelease(kMag) && kMag.leverLock > 0.0f && kMag.leverLock < kMag.leverTravel,
              "the SVD: its magazine's hand fitted, a fitted hand on its handle, rocked in by a paddle, held open dry, home only by its handle");

}  // namespace svdrows
