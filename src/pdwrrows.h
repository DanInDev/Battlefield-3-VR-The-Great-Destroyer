// The PDW-R's rows (Weapons/MagpulPDR/MagpulPDR: Magpul's bullpup; dumped and recorded live on our server 2026-12-23, build\pdwrlive: its meshes with it in
// hand, "allrec" over the game's own two reloads, pdwr_empty.bin and pdwr_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds row, together mode only) and tools/ownmagtest.cpp holds these rows to its dump and its recording, skipping without them.
//
// Its body 12336/0 (0 the trigger; 1 the charging handle, across its front, out of both sides; 2 the frame) and its depth pass 12336/12336 (the same
// bones) have no magazine: that is a mesh of its own, there only while the gun carries a secondary accessory (NoSecondaryAccessory the plain one): the
// rounds 312/0 FIRST, the magazine 612/312, each on its own bone 0, their depth pass 924/924 (both on its bone 0). Without its magazine drawn
// it isn't worked by hand (HeldMagBones' partRequired). Places are on the frame bone (2): x to its left, y up, z to the muzzle.
//
// Its reload, the game's (pdwr_empty.bin): the magazine dropped 3.03 s; the fresh one from behind and below 3.45 to 3.97 s, in the well from 4.25, home by
// 4.33; the handle drawn 9.07 cm straight back 5.05 to 5.11 s, held to 5.22, home by 5.34. It rests home after the last shot: no hold-open.

#pragma once

#include <cstddef>

#include "handmag.h"
#include "handpose.h"

namespace magposes {
#include "magposes/pdwr.h"
#include "magposes/pdwr_lever.h"
}  // namespace magposes

namespace pdwrrows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 12336, kBodyStart = 0, kDepth = 12336, kDepthStart = 12336;
inline constexpr int kFrameBone = 2, kTriggerBone = 0, kHandleBone = 1;
// The magazine's own draws and their bones in their own palettes.
inline constexpr unsigned kMagCount = 612, kMagStart = 312, kRoundsCount = 312, kRoundsStart = 0, kMagDepthCount = 924, kMagDepthStart = 924;
inline constexpr int kMagBone = 0, kRoundsBone = 0, kDepthMagBone = 0, kDepthRoundsBone = -1;  // (its depth pass has both on one bone)
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23: standing 1.5, moving 2, jumping 7, sprinting 3, 0.1 a shot; its recoil 10, 0.2 a
// shot, -0.4 to 0.2 sideways, 10, 18; its vaults not read, taken as its base), at 430 m/s.
inline constexpr size_t kSpreadRow = 38;  // after the USAS-12's (37)
inline constexpr float kSpeed = 430.0f;
inline constexpr const char* kShape = "pdwr";

// Its sights: the game's zoomed eye over its folding irons (NoOptics; FOV 40, the bench) at (0.000 0.097 0.216), a level line: the front post's top is 2.4 cm
// over the rail's 0.0736, the same height. Its muzzle the frame's furthest vertices' middle (z 0.5815). Its port DERIVED (the receiver's right).
inline constexpr float kSights[3] = {0.0f, 0.0970f, 0.5815f};
inline constexpr float kMuzzle[3] = {0.0f, 0.0197f, 0.5815f};
inline constexpr float kPort[3] = {-0.015f, 0.045f, 0.300f};
inline constexpr float kUp = 0.0f;
// The game's palms at rest on it (its own hands, the first quarter second of pdwr_partial.bin).
inline constexpr float kRightPalm[3] = {-0.037f, -0.064f, 0.362f}, kLeftPalm[3] = {0.018f, -0.052f, 0.518f};

// ---- Its magazine and handle by hand (handmag; #77) ----
// MEASURED: the magazine's seat, its bone on the frame in the recordings' still frames, turned: its y on the frame is (0 0.9946 -0.1041), its bottom 6
// degrees forward of its top, so every place below but the seat is on the well's frame (handmag wellTurn, as the M39 EMR's). The box is the magazine's own vertices, on its bone.
inline constexpr float kSeat[3] = {0.0f, 0.0802f, 0.1160f};
inline constexpr float kWellTurn = -0.1043f;
inline constexpr float kBoxMin[3] = {-0.0121f, -0.1560f, 0.0425f}, kBoxMax[3] = {0.0117f, -0.0592f, 0.1111f};
// Its top's middle; where the fitted hand has it (by its base: only 2.7 cm hangs below the stock); its top's front corner; its back edge under its lips, at
// its middle and at its bottom. The stock's underside round it is y -0.0600 to -0.0625: its top leaves the well 7.1 cm down. The button DERIVED: in front
// of the well.
inline constexpr float kTop[3] = {0.0f, 0.0085f, 0.1985f};
inline constexpr float kGrab[3] = {0.0f, -0.1300f, 0.1900f};
inline constexpr float kHook[3] = {0.0f, 0.0085f, 0.2278f};
inline constexpr float kBack[3][2] = {{0.0045f, 0.1694f}, {-0.0399f, 0.1724f}, {-0.0763f, 0.1736f}};
inline constexpr float kLowestLip = -0.0625f;
inline constexpr float kRelease[3] = {-0.0150f, -0.0560f, 0.2600f};
// Its handle's left end (its vertices on the frame x -0.0305 to 0.0301, y 0.0191 to 0.0361, z 0.5086 to 0.5281; on the well's frame here) and its travel
// in the game's own pull.
inline constexpr float kKnob[3] = {0.0260f, -0.0265f, 0.5184f};
inline constexpr float kHandleTravel = 0.0907f;
inline constexpr float kMouth = kLowestLip - kTop[1];

// Every place above. A button's magazine, straight out and in; its hands fitted from the game's own reload; no hold-open: the handle drawn after every
// empty magazine.
inline constexpr handmag::Gun kMag{.top = {kTop[0], kTop[1], kTop[2]}, .grab = {kGrab[0], kGrab[1], kGrab[2]}, .paddle = {kRelease[0], kRelease[1], kRelease[2]},
                                   .hook = {kHook[0], kHook[1], kHook[2]}, .mouth = kMouth, .lever = {kKnob[0], kKnob[1], kKnob[2]},
                                   .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kPdwrHold, .fingers = magposes::kPdwrFingers, .button = true, .noKnock = true,
                                   .back = {{kBack[0][0], kBack[0][1]}, {kBack[1][0], kBack[1][1]}, {kBack[2][0], kBack[2][1]}},
                                   .leverHold = magposes::kPdwrLeverHold, .leverFingers = magposes::kPdwrLeverFingers, .boltCatch = false, .wellTurn = kWellTurn, .grabLow = 0.005f};
static_assert(kMag.hold != nullptr && kMag.fingers != nullptr && kMag.leverHold != nullptr && kMag.button && !kMag.boltCatch && kMag.rockIn == 0.0f &&
                  kMag.way == nullptr && kMag.wellTurn == kWellTurn,
              "the PDW-R: its magazine's and handle's hands fitted, a button, straight in, no hold-open");

// ---- Its Extended Mag's (#78, 2026-12-25; build\extlive, "dumpown" with it on the gun on our server) ----
// Thirty rounds: the same top, 8.5 cm longer, bent forward. The same hand holds it, round its middle.
inline constexpr unsigned kExtMagCount = 1080, kExtMagStart = 312, kExtDepthCount = 1392, kExtDepthStart = 1392;  // (its rounds 312/0, the regular one's)
inline constexpr int kExtDepthMagBone = 0, kExtDepthRoundsBone = -1;
inline constexpr float kExtBoxMin[3] = {-0.0121f, -0.2405f, 0.0425f}, kExtBoxMax[3] = {0.0117f, -0.0592f, 0.1412f};
inline constexpr handmag::Gun kExtMag = [] {
    handmag::Gun g = kMag;
    g.longer = kBoxMin[1] - kExtBoxMin[1];
    return g;
}();

}  // namespace pdwrrows
