// The USAS-12's rows (Weapons/USAS-12/USAS-12: the box-fed automatic 12 gauge; dumped and recorded live on our server 2026-12-23, build\usas12live: its
// meshes with it in hand, "allrec" over the game's own two reloads, usas12_empty.bin and usas12_partial.bin), in one place: skin.cpp holds and works the
// gun by them (its kHeldKinds row, together mode only) and tools/ownmagtest.cpp holds these rows to its dump and its recording, skipping without them.
//
// Its body 14136/0 (0 the charging handle, on the left near the front; 1 a cover on the left, never seen to move; 2 the trigger; 3 the frame) and its
// depth pass 14136/14136 (the same bones) have no magazine: that is a mesh of its own, there only while the gun carries a primary accessory
// (NoPrimaryAccessory the plain one), as the Saiga 12K's: 696/0 on its bone 0, its shells 450/696 on theirs, their depth pass 1146/1146 (0 the
// magazine, 1 the shells). A gun given bare has none, and isn't worked by hand (HeldMagBones' partRequired);
// the extended magazine is another mesh (840/0), worked by its own rows below. Its iron sights are a mesh of their own too (2628/0, NoOptics). Places are on the frame bone (3): x to its left, y up, z to the muzzle.
//
// Its reload, the game's (usas12_empty.bin): the magazine straight down from 2.92 s; the fresh one from the left and below 3.67 to 3.94 s, seated by 4.2;
// the handle drawn 14.35 cm straight back 4.92 to 5.05 s, held to 5.28, home by 5.56. It rests home after the last shot: no hold-open.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/usas12.h"
#include "magposes/usas12_lever.h"
#include "magposes/usas12_lever_under.h"
}  // namespace magposes

namespace usas12rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 14136, kBodyStart = 0, kDepth = 14136, kDepthStart = 14136;
inline constexpr int kFrameBone = 3, kTriggerBone = 2, kHandleBone = 0;
// The magazine's own draws and their bones in their own palettes.
inline constexpr unsigned kMagCount = 696, kMagStart = 0, kRoundsCount = 450, kRoundsStart = 696, kMagDepthCount = 1146, kMagDepthStart = 1146;
inline constexpr int kMagBone = 0, kRoundsBone = 0, kDepthMagBone = 0, kDepthRoundsBone = 1;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23: standing 1.5, moving 2, jumping 7, sprinting 4, 0.6 a shot; its recoil 10, 1.5 a
// shot, -0.4 to 0.4 sideways, 10, 6; its vaults not read, taken as its base), at 300 m/s.
inline constexpr size_t kSpreadRow = 37;  // after the Type 88's (36)
inline constexpr float kSpeed = 300.0f;
inline constexpr const char* kShape = "usas12";

// Its sights: its irons' front post's top (their mesh's vertices are on the frame: y 0.1037, z 0.775), a level line; the game's zoomed eye (FOV 40, the
// bench) at (0.000 0.103 0.126), looking 0.15 degrees up: on it. Its muzzle the frame's furthest vertices' middle (z 0.9834). Its port DERIVED (the
// receiver's right over the magazine; its hulls stay the game's own effect, as the Saiga 12K's).
inline constexpr float kSights[3] = {0.0f, 0.1037f, 0.9834f};
inline constexpr float kMuzzle[3] = {0.0003f, 0.0120f, 0.9834f};
inline constexpr float kPort[3] = {-0.020f, 0.045f, 0.450f};
inline constexpr float kUp = 0.0f;
// The game's palms at rest on it (its own hands, the first quarter second of usas12_partial.bin).
inline constexpr float kRightPalm[3] = {-0.041f, -0.084f, 0.312f}, kLeftPalm[3] = {-0.006f, -0.048f, 0.637f};

// ---- Its magazine and handle by hand (handmag; #77) ----
// MEASURED: the magazine's seat, its bone on the frame in the recordings' still frames, unturned: its well is straight up. The box is the magazine's own vertices, on its bone.
inline constexpr float kSeat[3] = {0.0f, 0.1007f, 0.4068f};
inline constexpr float kWellTurn = 0.0f;
inline constexpr float kBoxMin[3] = {-0.0143f, -0.2683f, 0.0344f}, kBoxMax[3] = {0.0140f, -0.0925f, 0.1243f};
// Its top's middle; the middle of what hangs below the receiver (the fitted hand's middle 5 cm to its left); its top's front corner; its back edge
// under its lips, at its middle and at its bottom. The well's lowest lip round it is y -0.054 (behind it, the trigger guard's front): its top leaves the
// well 6.2 cm down. The button DERIVED: the receiver's right, behind the well.
inline constexpr float kTop[3] = {0.0f, 0.0082f, 0.4780f};
inline constexpr float kGrab[3] = {0.0f, -0.1060f, 0.4760f};
inline constexpr float kHook[3] = {0.0f, 0.0082f, 0.5130f};
inline constexpr float kBack[3][2] = {{-0.0218f, 0.4416f}, {-0.0797f, 0.4460f}, {-0.1556f, 0.4575f}};
inline constexpr float kLowestLip = -0.0540f;
inline constexpr float kRelease[3] = {-0.0200f, -0.0300f, 0.4300f};
// Its handle's knob (its vertices x 0.0043 to 0.0536, y 0.0278 to 0.0425, z 0.7339 to 0.7479) and its travel in the game's own pull.
inline constexpr float kKnob[3] = {0.0450f, 0.0350f, 0.7410f};
inline constexpr float kHandleTravel = 0.1435f;
inline constexpr float kMouth = kLowestLip - kTop[1];

// Every place above. A button's magazine, straight out and in; its hands fitted from the game's own reload; no hold-open: the handle drawn after every
// empty magazine.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kUsas12Hold, .fingers = magposes::kUsas12Fingers, .button = true, .noKnock = true,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kUsas12LeverHold, .leverFingers = magposes::kUsas12LeverFingers, .boltCatch = false,
                                   .leverUnderHold = magposes::kUsas12LeverUnderHold, .leverUnderFingers = magposes::kUsas12LeverUnderFingers};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold != nullptr && kMag.button && !kMag.boltCatch && kMag.rockIn == 0.0f &&
                  kMag.way == nullptr && kMag.wellTurn == kWellTurn,
              "the USAS-12: its magazine's and handle's hands fitted, a button, straight in, no hold-open");

// ---- Its Extended Mag's (#78, 2026-12-25; build\extlive, "dumpown" with it on the gun on our server) ----
// Ten shells: the same top and sides as the regular one's (within 0.2 mm down to its foot), 6.1 cm longer. The same hand holds it.
inline constexpr unsigned kExtMagCount = 840, kExtMagStart = 0, kExtRoundsCount = 450, kExtRoundsStart = 840, kExtDepthCount = 1290, kExtDepthStart = 1290;
inline constexpr int kExtDepthMagBone = 0, kExtDepthRoundsBone = 1;
inline constexpr float kExtBoxMin[3] = {-0.0142f, -0.3296f, 0.0344f}, kExtBoxMax[3] = {0.0140f, -0.0925f, 0.1371f};
inline constexpr handmag::Gun kExtMag = [] {
    handmag::Gun g = kMag;
    g.longer = kBoxMin[1] - kExtBoxMin[1];
    return g;
}();

}  // namespace usas12rows
