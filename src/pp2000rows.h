// The PP-2000's rows (Weapons/PP2000/PP2000: its magazine up its grip; dumped and recorded live on our server 2026-12-23, build\pp2000live: its meshes with
// it in hand, "allrec" over the game's own two reloads, pp2000_empty.bin and pp2000_partial.bin), in one place: skin.cpp holds and works the gun by them
// (its kHeldKinds row, together mode only) and tools/ownmagtest.cpp holds these rows to its dump and its recording, skipping without them.
//
// Its body 12819/0 (0 the folding stock; 1 the trigger; 2 a collar on the handle's rod, never seen to move; 3 the frame; 4 the bolt with its cocking
// handle, on its top), its sights' dots 54/12819, and its depth pass 12873/12873 (the same bones) have no magazine: that is a mesh of its own, there only
// while the gun carries a secondary accessory (NoSecondaryAccessory the plain one): 870/0 on its bone 0, its rounds 468/870 on theirs, their depth pass
// 1338/1338 (0 the magazine, 1 the rounds). Without its magazine drawn it isn't worked by hand (HeldMagBones' partRequired). Places are on the frame
// bone (3): x to its left, y up, z to the muzzle.
//
// Its reload, the game's (pp2000_empty.bin): the magazine down out of the grip from 2.97 s; the fresh one from below 3.45 to 3.73 s, held under the grip
// to 3.98, home by 4.05; the handle drawn 4.34 cm straight back 4.98 to 5.03 s, held to 5.19, home by 5.27. It rests home after the last shot.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/pp2000.h"
#include "magposes/pp2000_lever.h"
}  // namespace magposes

namespace pp2000rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 12819, kBodyStart = 0, kDepth = 12873, kDepthStart = 12873;
inline constexpr int kFrameBone = 3, kTriggerBone = 1, kHandleBone = 4, kStockBone = 0;
// The magazine's own draws and their bones in their own palettes.
inline constexpr unsigned kMagCount = 870, kMagStart = 0, kRoundsCount = 468, kRoundsStart = 870, kMagDepthCount = 1338, kMagDepthStart = 1338;
inline constexpr int kMagBone = 0, kRoundsBone = 0, kDepthMagBone = 0, kDepthRoundsBone = 1;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23: standing 1, moving 1.5, jumping 7, sprinting 3, 0.06 a shot; its recoil 10, 0.18 a
// shot, -0.2 to 0.3 sideways, 10, 20; its vaults not read, taken as its base), at 360 m/s.
inline constexpr size_t kSpreadRow = 39;  // after the PDW-R's (38)
inline constexpr float kSpeed = 360.0f;
inline constexpr const char* kShape = "pp2000";

// Its sights: its own irons, the notch (y 0.0465, z 0.288) and the front post (y 0.046, z 0.550), a level line; the game's zoomed eye (FOV 40, the bench) at
// (0.000 0.048 0.145), looking 0.4 degrees down: on it. Its muzzle the frame's furthest vertices' middle (z 0.5947). Its port where its bolt's face is
// (bone 4's plate, the right side, z 0.344 to 0.411).
inline constexpr float kSights[3] = {0.0f, 0.0465f, 0.5947f};
inline constexpr float kMuzzle[3] = {0.0f, 0.0169f, 0.5947f};
inline constexpr float kPort[3] = {-0.013f, 0.026f, 0.378f};
inline constexpr float kUp = 0.0f;
// The game's palms at rest on it (its own hands, the first quarter second of pp2000_partial.bin).
inline constexpr float kRightPalm[3] = {-0.039f, -0.069f, 0.380f}, kLeftPalm[3] = {0.046f, -0.043f, 0.510f};

// ---- Its magazine and handle by hand (handmag; #77) ----
// MEASURED: the magazine's seat, its bone on the frame in the recordings' still frames, turned: its y on the frame is (0 0.9946 -0.1041), its bottom 6
// degrees forward of its top, so every place below but the seat is on the well's frame (handmag wellTurn, as the M39 EMR's). The box is the magazine's own vertices, on its bone.
inline constexpr float kSeat[3] = {0.0f, 0.0690f, 0.2622f};
inline constexpr float kWellTurn = -0.1043f;
inline constexpr float kBoxMin[3] = {-0.0141f, -0.1989f, 0.0895f}, kBoxMax[3] = {0.0138f, -0.0625f, 0.1243f};
// Its top's middle; where the fitted hand has it (by its base: only 2 cm hangs below the grip); its top's front corner; its back edge under its lips, at its
// middle and at its bottom. The grip's bottom round it is y -0.137: its top leaves the well 11.6 cm down. The button DERIVED: behind the trigger.
inline constexpr float kTop[3] = {0.0f, -0.0212f, 0.3775f};
inline constexpr float kGrab[3] = {0.0f, -0.1750f, 0.3820f};
inline constexpr float kHook[3] = {0.0f, -0.0212f, 0.3922f};
inline constexpr float kBack[3][2] = {{-0.0252f, 0.3632f}, {-0.0893f, 0.3604f}, {-0.1455f, 0.3579f}};
inline constexpr float kLowestLip = -0.1370f;
inline constexpr float kRelease[3] = {0.0170f, -0.0700f, 0.4100f};
// Its cocking handle (bone 4's rod on the frame, y 0.025 to 0.034, z 0.452 to 0.533; on the well's frame here) and its travel in the game's own pull.
inline constexpr float kKnob[3] = {0.0f, -0.0218f, 0.5004f};
inline constexpr float kHandleTravel = 0.0434f;
inline constexpr float kMouth = kLowestLip - kTop[1];

// Every place above. A button's magazine, straight out and in; its hands fitted from the game's own reload; no hold-open: the handle drawn after every
// empty magazine.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kPp2000Hold, .fingers = magposes::kPp2000Fingers, .button = true, .noKnock = true,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kPp2000LeverHold, .leverFingers = magposes::kPp2000LeverFingers, .boltCatch = false, .wellTurn = kWellTurn, .inGrip = true, .grabLow = 0.005f};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold != nullptr && kMag.button && !kMag.boltCatch && kMag.rockIn == 0.0f &&
                  kMag.way == nullptr && kMag.wellTurn == kWellTurn,
              "the PP-2000: its magazine's and handle's hands fitted, a button, straight in, no hold-open");

}  // namespace pp2000rows
