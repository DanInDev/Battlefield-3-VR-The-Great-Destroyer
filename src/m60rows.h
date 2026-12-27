// The M60E4's rows (Weapons/M60/M60: the support's belt-fed 7.62; dumped and recorded live on our server, build\m60live: its mesh with it in hand,
// "allrec" over the game's own reload after the last round, m60_empty.bin, the same as build\survey\M60_empty.bin), in one place: skin.cpp holds and
// works the gun by them (its kHeldKinds row, together mode only: the campaign never hands it over) and tools/m60test.cpp holds these rows to its dump and
// its recording, skipping without them.
//
// Its buffer: the belt 2832/0 (FOUR bones, numbered from the feed as the M240's: 0 across the tray, 3 into the box), the body 25248/2832 (0 the charging
// handle, out of the right side; 1 the belt's spout on the box's top, which goes with the box and flexes as the belt is handled; 2 the box, a steel box on
// the gun's LEFT, 14.5 cm across, 11.5 deep; 3 the feed cover; 4 the carrying handle; 5 the frame); its depth pass 28080/28080 has them all: 0-3 the belt,
// then the body's bones 0-5 as 4-9. Places are on the frame bone (5; 9 in the depth pass): x to its left, y up, z to the muzzle, metres.
//
// Its reload, the game's (m60_empty.bin, 236 frames' worth): the left hand lifts the cover at its rear 1.25 to 1.58 s (it overshoots to 100.5 degrees and
// rests at 102.6 from 2.9 s); takes the box by its outer end and lifts it off 2.0 to 2.66 s; brings a new one on 3.25 to 4.0 s (the count 1 to 101 at
// 4.08 s); handles the belt 4.0 to 5.4 s; slaps the cover shut 5.42 to 5.59 s. The right hand stays on the grip; the charging handle never moves (an
// open bolt, as the PKP's). The real M60 feeds from its left, a 100-round belt from a box or a pouch; its handle on the right.

#pragma once

#include <cstddef>
#include <iterator>

#include "handmag.h"
#include "handpose.h"
#include "magposes.h"  // (the belt pinch's fingers, every belt gun's)

namespace magposes {
#include "magposes/m60.h"
#include "magposes/m60_belt.h"
#include "magposes/m60_lever_over.h"
#include "magposes/m60_lever_under.h"
#include "magposes/m60_lid.h"
#include "magposes/m60_way.h"
}  // namespace magposes

namespace m60rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 25248, kBodyStart = 2832, kDepth = 28080, kDepthStart = 28080;
inline constexpr unsigned kBeltCount = 2832, kBeltStart = 0;
inline constexpr int kFrameBone = 5, kHandleBone = 0, kSpoutBone = 1, kBoxBone = 2, kCoverBone = 3, kCarryBone = 4;
inline constexpr int kDepthBeltBones = 4, kDepthHandle = 4, kDepthSpout = 5, kDepthBox = 6, kDepthCover = 7, kDepthFrame = 9;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-22: standing 5, moving 6, jumping 7, sprinting 7, 0.12 a shot; its recoil 10,
// 0.6 a shot, -0.2 to 0.2 sideways, 10, 12; zoomed 0.5 and 1.5; crouched 4 and 5; prone 3 and 4; its vaults "?", taken as its base, as the ACR's and the
// M27's matched), at 560 m/s (the PKP's speed too). Its name in the held guns' (gunprofile.h kNames "m60"); its collision shape made on the player's PC
// once it's held (shapemake.h), its loose body in gunbodies.h (gunbodyfit, from build\m60live).
inline constexpr size_t kSpreadRow = 35;  // after the M39 EMR's (34): skin.cpp asserts it is the table's last
inline constexpr float kSpeed = 560.0f;
inline constexpr const char* kShape = "m60";

// Its sights: the learner's line along its top (y 0.1024) at the muzzle's z, level (heldguns.txt's row for body 25248, read on the bench 2026-12-22).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.1024f, 1.0322f};
// Its muzzle: the frame's furthest vertices (z 1.0322), the bore's middle (the learner's: y 0.0356).
inline constexpr float kMuzzle[3] = {0.0f, 0.0356f, 1.0322f};
// Its ejection port: the learner's (the receiver's right; the real M60 throws its cases down and its links right), not read from its data.
inline constexpr float kPort[3] = {-0.017f, 0.050f, 0.250f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt).
inline constexpr float kRightPalm[3] = {-0.0256f, -0.1180f, 0.1833f}, kLeftPalm[3] = {0.0287f, -0.0841f, 0.5829f};
// The box in its own vertices' space (for the box dropped: its bounds; its bone 2 rests on the frame moved by (0.0796 0.1307 0.2805), unturned: on the
// frame x 0.065 to 0.210, y -0.106 to 0.039, z 0.279 to 0.394).
inline constexpr float kBoxMin[3] = {-0.0148f, -0.2368f, -0.0015f}, kBoxMax[3] = {0.1307f, -0.0920f, 0.1130f};

// Its belt by hand, as the M240's: the feed cover's hinge (y 0.0792, z 0.392: the fixed line of the cover's move in the recording, about x) and 102.6
// degrees (where it rests open, 2.9 to 5.4 s), the hand on its rear where the game's own left hand lifts it (the fitted hold's middle), the belt hanging
// and laid as its own reload has them, the feed (piece 0's feed end, laid), where it comes out of the box (piece 3's box end, laid), the pieces in their
// own bones' space (each piece's ends along its length, the feed's end first), their rounds' middle along z. Four pieces (pieceCount). Nothing rides its
// cover here (carries false: no film of a sight on it in together mode yet).
inline constexpr handmag::BeltGun kBelt{{0.0792f, 0.392f}, 102.6f * 3.14159265f / 180.0f, {0.0689f, 0.0993f, 0.0684f}, magposes::kM60LidHold, magposes::kM60LidFingers,
                                        magposes::kM60BeltHanging, magposes::kM60BeltLaid, {0.4884f, 1.0245f, 0.2538f}, magposes::kBeltPinchFingers, {0.0164f, 0.0649f, 0.3217f},
                                        {0.0988f, 0.0154f, 0.3209f},
                                        {{-0.0032f, -0.0497f, 0.0368f, -0.0506f}, {-0.0002f, -0.0581f, 0.0255f, -0.0688f}, {0.0014f, -0.0672f, 0.0159f, -0.0899f},
                                         {-0.0005f, -0.0779f, 0.0034f, -0.0915f}, {}},
                                        0.2984f, {}, false, nullptr, false, 0.0f, 4};
// Its box's way off and on (src/magposes/m60_way.h, tools/boxway.cpp on the game's own reload).
inline constexpr handmag::BoxWay kWay{magposes::kM60WayOff, static_cast<int>(std::size(magposes::kM60WayOff)), magposes::kM60WayFree, magposes::kM60WayOn,
                                      static_cast<int>(std::size(magposes::kM60WayOn))};
// Its box by hand: no button, nothing knocks it out; taken anywhere along it (from the fitted hold at its outer end, grab, to its inner end, grabTo),
// off and on along its way. The handle's knob on the right (its outermost 1.5 cm); its travel the M240's 12.9 cm (the game never draws the M60E4's: no
// recording of it). (top: the box's top's middle; hook: its front face's top; paddle: its back face's.)
inline constexpr handmag::Gun kMag{.top = {0.1375f, 0.039f, 0.3365f}, .grab = {0.2537f, -0.0333f, 0.3364f}, .paddle = {0.1375f, -0.030f, 0.279f}, .hook = {0.1375f, 0.039f, 0.394f},
                                   .mouth = -0.05f, .lever = {-0.0753f, -0.0015f, 0.3899f}, .leverTravel = 0.129f, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kM60Hold, .fingers = magposes::kM60Fingers, .button = false, .noKnock = true,
                                   .leverHold = magposes::kM60LeverOverHold, .leverFingers = magposes::kM60LeverOverFingers, .belt = &kBelt,
                                   .leverUnderHold = magposes::kM60LeverUnderHold, .leverUnderFingers = magposes::kM60LeverUnderFingers, .way = &kWay, .wide = true,
                                   .grabTo = 0.065f};

}  // namespace m60rows
