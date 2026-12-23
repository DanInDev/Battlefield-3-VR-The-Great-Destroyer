// The Type 88's rows (Weapons/Type88/Type88: the support's belt-fed 5.8 mm, a DLC gun; dumped and recorded live on our server, build\type88live: its
// meshes with it in hand, "allrec" over the game's own reload after the last round, t88_empty.bin), in one place: skin.cpp holds and works the gun by
// them (its kHeldKinds row, together mode only: the campaign never hands it over) and tools/type88test.cpp holds these rows to its dump and its
// recording, skipping without them.
//
// Its buffer: the body 20703/0 (0 the frame; 1 the charging handle, out of the right side; 2 the trigger; 3 the box, across under the gun, 29 cm; 4 the
// feed cover), the belt TWICE, 5202/20703 and 2040/25905 (its rounds' tips, a material of its own), each on the same five bones, numbered from the feed
// as the M240's (0 across the tray, 4 into the box); its depth pass 27945/27945 has them all: 0-4 the body's, 5-9 the belt's (the other belt guns' have
// the belt first). Places are on the frame bone (0): x to its left, y up, z to the muzzle, metres.
//
// Its reload, the game's (t88_empty.bin): the handle drawn 12.9 cm and home 4.28 to 4.7 s; the left hand lifts the cover at its rear 5.78 to 6.1 s (open
// 81.7 degrees); slides the box 3 cm to the left off its rail and drops it 6.55 to 7.2 s; brings a new one in from the left, home at 8.61 s; lays the
// belt 9.19 to 9.98 s (the count 1 to 101 at 9.9 s); slaps the cover shut 10.15 to 10.31 s. The right hand draws the handle, else it stays on the grip.

#pragma once

#include <cstddef>
#include <iterator>

#include "handmag.h"
#include "handpose.h"
#include "magposes.h"  // (the belt pinch's fingers, every belt gun's)

namespace magposes {
#include "magposes/type88.h"
#include "magposes/type88_belt.h"
#include "magposes/type88_lever_over.h"
#include "magposes/type88_lever_under.h"
#include "magposes/type88_lid.h"
#include "magposes/type88_way.h"
}  // namespace magposes

namespace type88rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 20703, kBodyStart = 0, kDepth = 27945, kDepthStart = 27945;
inline constexpr unsigned kBeltCount = 5202, kBeltStart = 20703, kTipsCount = 2040, kTipsStart = 25905;  // the belt, and its rounds' tips
inline constexpr int kFrameBone = 0, kHandleBone = 1, kTriggerBone = 2, kBoxBone = 3, kCoverBone = 4;
inline constexpr int kDepthBeltBones = 5, kDepthBeltFirst = 5;  // (the body's bones first there, in the same order)
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23: standing 5, moving 6, jumping 7, sprinting 7, 0.1 a shot; its recoil 10,
// 0.36 a shot, -0.3 to 0.3 sideways, 10, 12; zoomed 0.5 and 1.5; crouched 4 and 5; prone 3 and 4; its vaults not read, taken as its base), at 600 m/s
// (the M16's speed too).
inline constexpr size_t kSpreadRow = 36;  // after the SV-98's (35): skin.cpp asserts it is the table's last
inline constexpr float kSpeed = 600.0f;
inline constexpr const char* kShape = "type88";

// Its sights: the front post's tip (0 0.0663 1.1045), a level line (the learner's too, y 0.0663); its z here
// the muzzle's, as the M60E4's row has it (on a level line it changes nothing).
inline constexpr float kUp = 0.0f;
inline constexpr float kSights[3] = {0.0f, 0.0663f, 1.1719f};
// Its muzzle: the frame's furthest vertices (z 1.1719), their middle (y 0.0021 to 0.0270).
inline constexpr float kMuzzle[3] = {0.0f, 0.0146f, 1.1719f};
// Its ejection port: the learner's (the receiver's right), not read from its data.
inline constexpr float kPort[3] = {-0.017f, 0.050f, 0.250f};
// The game's palms on it, as the learner read them on the bench (heldguns.txt).
inline constexpr float kRightPalm[3] = {-0.0275f, -0.1178f, 0.1907f}, kLeftPalm[3] = {0.0096f, -0.0737f, 0.6312f};
// The box in its own vertices' space (its bone 3 rests on the frame moved by (0 0.0610 0.3463), unturned: on the frame x -0.127 to 0.162, y -0.235 to
// -0.032, z 0.389 to 0.461).
inline constexpr float kBoxSeat[3] = {0.0f, 0.0610f, 0.3463f};
inline constexpr float kBoxMin[3] = {-0.1274f, -0.2957f, 0.0423f}, kBoxMax[3] = {0.1616f, -0.0926f, 0.1143f};

// Its belt by hand, as the M240's: the feed cover's hinge (y 0.0368, z 0.4754: the fixed line of the cover's move in the recording, about x) and 81.7
// degrees (where it rests open, 7.2 to 10.1 s), the hand on its rear (the fitted hold's middle), the belt hanging and laid as its own reload has them,
// the feed (piece 0's feed end, laid), where it comes out of the box (piece 4's box end, laid), the pieces in their own bones' space, joined where they
// meet laid, their rounds' middle along z. Nothing rides its cover here.
inline constexpr handmag::BeltGun kBelt{{0.0368f, 0.4754f}, 81.7f * 3.14159265f / 180.0f, {0.0534f, 0.0784f, 0.2056f}, magposes::kType88LidHold, magposes::kType88LidFingers,
                                        magposes::kType88BeltHanging, magposes::kType88BeltLaid, {0.4884f, 1.0245f, 0.2538f}, magposes::kBeltPinchFingers, {-0.0072f, 0.0137f, 0.4262f},
                                        {0.1065f, -0.0796f, 0.4246f},
                                        {{-0.0014f, -0.0481f, 0.0194f, -0.0376f}, {-0.0026f, -0.0576f, 0.0240f, -0.0562f}, {-0.0003f, -0.0669f, 0.0195f, -0.0931f},
                                         {-0.0013f, -0.0760f, 0.0320f, -0.0993f}, {0.0040f, -0.0864f, 0.0171f, -0.1422f}},
                                        0.3030f};
// Its box's way off and on (src/magposes/type88_way.h, tools/boxway.cpp on the game's own reload).
inline constexpr handmag::BoxWay kWay{magposes::kType88WayOff, static_cast<int>(std::size(magposes::kType88WayOff)), magposes::kType88WayFree, magposes::kType88WayOn,
                                      static_cast<int>(std::size(magposes::kType88WayOn))};
// Its box by hand: no button, nothing knocks it out; taken anywhere along it (from the fitted hold at its left end, grab, to its right end, grabTo), off
// and on along its rail. The handle's knob on the right; its travel the game's own 12.9 cm. (top: the box's top's middle over its rail; hook: its front
// face's top; paddle: its back face's.)
inline constexpr handmag::Gun kMag{.top = {0.017f, -0.0316f, 0.4247f}, .grab = {0.126f, -0.190f, 0.428f}, .paddle = {0.017f, -0.130f, 0.3886f}, .hook = {0.017f, -0.0316f, 0.4606f},
                                   .mouth = -0.05f, .lever = {-0.0629f, 0.0088f, 0.3652f}, .leverTravel = 0.129f, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kType88Hold, .fingers = magposes::kType88Fingers, .button = false, .noKnock = true,
                                   .leverHold = magposes::kType88LeverOverHold, .leverFingers = magposes::kType88LeverOverFingers, .belt = &kBelt,
                                   .leverUnderHold = magposes::kType88LeverUnderHold, .leverUnderFingers = magposes::kType88LeverUnderFingers, .way = &kWay, .wide = true,
                                   .grabTo = -0.127f};

}  // namespace type88rows
