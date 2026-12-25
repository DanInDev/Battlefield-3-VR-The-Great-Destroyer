// The M39 EMR's rows (Weapons/M39EBR/M39EBR: the recon's M14 marksman rifle; measured live 2026-12-20 on our server, build\m39live: weapon.txt
// "dumpown 25074 312" and "dumpown 25476 25476" with it in hand, "allrec" over the game's own reloads: m39_partial.bin, a reload with a round left, and
// m39_empty.bin, the last round fired), in one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only: the campaign
// never draws it) and tools/m39test.cpp holds these rows to its dump and its recordings, skipping without them.
//
// Its body 25074 from index 312: 0 the operating rod with its handle (out of the right side, x -0.050 to -0.020, its knob at z 0.49), 1 the magazine,
// 2 the trigger, 3 the frame. Its depth pass 25476/25476 is in another order: 0 the top round, 1 the handle, 2 the magazine, 3 the trigger, 4 the frame
// (kHeldKinds' depthFrame, HeldMagBones' leverDepth). Places are on the gun's frame bone (3; 4 in the depth pass): x to its left, y up, z to the
// muzzle, metres; the magazine's and the handle's on its well's frame (kWellTurn, below).

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/m39.h"
#include "magposes/m39_lever.h"
}  // namespace magposes

namespace m39rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 25074, kBodyStart = 312, kDepth = 25476, kDepthStart = 25476;
inline constexpr int kFrameBone = 3, kTriggerBone = 2, kHandleBone = 0, kMagBone = 1;
inline constexpr int kDepthFrame = 4, kDepthMag = 2, kDepthRound = 0, kDepthHandle = 1;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata: standing 3.5, moving 4.5, jumping 7, sprinting 5, 0.8 a shot, the SVD's; its
// vaults its base 3.5, read in the client's memory with its recoil 10, 1.2 a shot, -0.2 to 0.2 sideways, 10, 6), at its bullets' 570 m/s: no other
// gun's, so IsBulletSpeed has it by this row. Its name in the held guns' (gunprofile.h kNames "m39"); its collision shape made on the player's PC once
// it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\m39live).
inline constexpr size_t kSpreadRow = 32;  // after the SVD's (31): skin.cpp asserts it is the table's last
inline constexpr float kSpeed = 570.0f;
inline constexpr const char* kShape = "m39";

// Its sights: the learner's line along its top (y 0.0996) at the muzzle's z, level.
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0996f, 1.2627f};
// Its muzzle: the frame's furthest vertices (z 1.2627), the bore's middle (the learner's: y 0.0546).
inline constexpr float kMuzzle[3] = {0.0f, 0.0546f, 1.2627f};
// Its ejection port: DERIVED, on the receiver's top right over the magazine (the M14 throws its cases up and to the right).
inline constexpr float kPort[3] = {-0.012f, 0.070f, 0.470f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt's row for body 25074).
inline constexpr float kRightPalm[3] = {-0.0318f, -0.0842f, 0.2192f}, kLeftPalm[3] = {0.0301f, -0.0285f, 0.6329f};

// ---- Its magazine and handle by hand (handmag; #72, #76) ----
// MEASURED: the magazine's seat, its bone on the frame in every still frame of both recordings: (0 0.1231 0.4059), TURNED: its y on the frame is
// (0 0.99624 -0.08663), its bottom 5 degrees forward of its top. So its well's frame is the frame turned that much about x (handmag wellTurn, as the
// M1911's raked grip), and every place below but the seat is on the well's frame (m39test 3 measures them there, wellmeasure's way). The box is the
// magazine's own vertices (on the well's frame: its seat there plus these).
inline constexpr float kSeat[3] = {0.0f, 0.1231f, 0.4059f};
inline constexpr float kWellTurn = -0.08674f;  // radians: asin(-0.08663)
inline constexpr float kBoxMin[3] = {-0.0171f, -0.2499f, 0.0135f}, kBoxMax[3] = {0.0200f, -0.0819f, 0.1065f};
// Its top's middle (its lips', z 0.4315 to 0.4778 on the well's frame), where the fitted hand holds it (low and back on what hangs below the well, as
// the game's hand holds the fresh one: at the middle of what hangs, y -0.116 z 0.475, the bench's heldtest 1 had the fitted hand's middle 9.15 cm from
// it, past handmag's 9 cm reach, and the squeeze went to the front grip), its top's front corner: the hook.
inline constexpr float kTop[3] = {0.0f, 0.0055f, 0.4546f};
inline constexpr float kGrab[3] = {0.0f, -0.140f, 0.455f};
inline constexpr float kHook[3] = {0.0f, 0.0055f, 0.4778f};
// Its back edge, seated, {y, z} on the well's frame at its top, just under it and at its bottom (it's straight: z 0.4289, 0.4307, 0.4285): what a
// fresh one knocks it out by, as the AKs'.
inline constexpr float kBack[3][2] = {{0.0015f, 0.4289f}, {-0.0085f, 0.4307f}, {-0.1585f, 0.4285f}};
// The well's lowest lip round it, -0.0701 on the well's frame (the stock's sides round the magazine, within 1 cm of its back and front): its top
// leaves the well 7.6 cm down (the mouth).
inline constexpr float kLowestLip = -0.0701f;
inline constexpr float kMouth = kLowestLip - kTop[1];
// MEASURED, the way the game's own reloads take it: rocked out forward about its front, turned up to 23.5 degrees from the frame (18.5 from its seat;
// m39_partial.bin 4.00 to 4.25 s); the fresh one brought up hooked at its front, turned 34.0 degrees from the frame, 29 from its seat (4.94 to 5.10 s),
// rocked home by 5.25: an AK's rock, on its raked well.
inline constexpr float kRockIn = 29.0f * 3.14159265f / 180.0f;
// DERIVED from the real gun (the M14's: a paddle behind the magazine, in front of the trigger guard): no button (gunfacts.h "M39 EMR": rocked, a paddle).
inline constexpr float kRelease[3] = {0.0f, -0.020f, 0.420f};
// Its operating rod's handle: the knob out of the right side (on the well's frame x -0.050 to -0.038, y 0.001 to 0.018, z 0.490 to 0.496), drawn
// straight back along the frame. MEASURED, every frame: the last shot drives it 14.7 cm back and home again (m39_empty.bin 3.66 to 3.86 s): the
// drawn gun does NOT hold open on its empty magazine as the real M14 does, so neither does this row (no catch: the game's model wins). In both reloads
// the game's hand draws it 7.0 cm back and holds it there through the magazine change (the tactical one 3.47 to 5.81 s); in the empty one it then draws
// it 9.56 cm and lets go (6.36 to 6.73 s): the charge, its travel here (along the well's z: 9.60).
inline constexpr float kKnob[3] = {-0.044f, 0.009f, 0.493f};
inline constexpr float kHandleTravel = 0.0960f;

// Every place above. The hand on the magazine FITTED on the game's own take of a fresh one (magposes/m39.h: the palm 5 mm off it, the fingers within
// 6.5 mm); on the handle a fitted hand (m39_lever.h). A paddle gun rocked 29 degrees in a well raked 5; no hold-open.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = kRockIn, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM39Hold, .fingers = magposes::kM39Fingers, .button = false, .noKnock = false,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kM39LeverHold, .leverFingers = magposes::kM39LeverFingers, .boltCatch = false, .wellTurn = kWellTurn, .leverUnderFist = true};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold == magposes::kM39LeverHold && kMag.way == nullptr && !kMag.button && kMag.rockIn > 0.0f &&
                  !kMag.boltCatch && kMag.wellTurn < 0.0f,
              "the M39 EMR: its magazine's hand fitted, a fitted hand on its handle, rocked in by a paddle on a raked well, no hold-open (the drawn gun's)");

}  // namespace m39rows
