// The LSAT's rows (Weapons/XP2_LSAT/LSAT: the light machine gun of cased telescoped rounds; dumped and recorded live on our server 2026-12-23,
// build\lsatlive: its meshes with it in hand, "allrec" over the game's own two reloads, lsat_empty.bin, lsat_partial.bin, and its shots, lsat_shots.bin), in
// one place: skin.cpp holds and works the gun by them (its kHeldKinds row, together mode only) and tools/lsattest.cpp holds these rows to its dump and its
// recording, skipping without them.
//
// Its body 23280/0 has it all, the belt too: 0 the charging handle (out of the right side), 1 the box, 2 the feed cover, 3 the frame, 4 the trigger, 5 to 9
// the belt, 5 the piece in the box and 9 the one in the feed. Its depth pass 23280/23280 has them in the same order. Its sights are draws of their own
// (3303/0 the rear, 936/0 the front, each on its palette's bone). Places are on the frame bone (3): x to its left, y up, z to the muzzle, metres.
//
// Its reload, the game's (lsat_empty.bin): the handle drawn 9.9 cm at 3.2 s and let home at 3.6; the cover opened from its back 4.7 to 4.9 s, about its front
// edge, resting at 103 degrees; the box off to the left and down 5.4 to 5.8 s, a fresh one on 5.85 to 6.6 s; the belt out of it and up into the tray 6.75 to
// 7.1 s; the cover shut 7.7 to 7.8 s.

#pragma once

#include <cstddef>
#include <iterator>

#include "handmag.h"
#include "handpose.h"
#include "magposes.h"  // (the belt pinch's fingers, every belt gun's)

namespace magposes {
#include "magposes/lsat.h"
#include "magposes/lsat_belt.h"
#include "magposes/lsat_lever_over.h"
#include "magposes/lsat_lever_under.h"
#include "magposes/lsat_lid.h"
#include "magposes/lsat_way.h"
}  // namespace magposes

namespace lsatrows {

inline constexpr unsigned kBody = 23280, kBodyStart = 0, kDepth = 23280, kDepthStart = 23280;
inline constexpr unsigned kRearCount = 3303, kRearStart = 0, kFrontCount = 936, kFrontStart = 0;
inline constexpr int kFrameBone = 3, kHandleBone = 0, kBoxBone = 1, kCoverBone = 2, kTriggerBone = 4, kBeltFirst = 5, kBeltBones = 5, kDepthFrame = 3;
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 620 m/s. Its two vaults aren't in it: 5, read in the client's memory.
inline constexpr size_t kSpreadRow = 59;
inline constexpr float kSpeed = 620.0f;
inline constexpr const char* kShape = "lsat";

// Its sights as drawn: the rear ring's hole's middle (y 0.0879, z 0.2614) to the front post's tip (y 0.0861, z 0.6776): 0.25 degrees below z. (The game's own
// zoomed eye: y 0.0878 at z 0, 0.23 degrees up: through the ring, 4 mm over the post's tip.)
inline constexpr float kRearSight[3] = {0.0f, 0.0879f, 0.2614f}, kFrontSight[3] = {0.0f, 0.0861f, 0.6776f};
inline constexpr float kUp = 0.25f;
inline constexpr float kSights[3] = {0.0f, 0.0852f, 0.8926f};
// The barrel's end, its bore the learner's. Its port DERIVED (the receiver's right, at its box; the gun's own effect not read).
inline constexpr float kMuzzle[3] = {0.0f, 0.0254f, 0.8926f};
inline constexpr float kPort[3] = {-0.0290f, 0.0250f, 0.4000f};
// The game's palms on it (the learner's, 2026-12-23): the pistol grip and the fore-end.
inline constexpr float kRightPalm[3] = {-0.0225f, -0.1097f, 0.2236f}, kLeftPalm[3] = {0.0325f, -0.0593f, 0.5357f};
// The box in its own bone's space (its bone rests on the frame moved by kBoxAt, unturned): on the frame x -0.041 to 0.059, y -0.144 to -0.020, z 0.369 to
// 0.433, hanging under the receiver.
inline constexpr float kBoxAt[3] = {-0.0115f, 0.0722f, 0.2941f};
inline constexpr float kBoxMin[3] = {-0.0293f, -0.2165f, 0.0750f}, kBoxMax[3] = {0.0709f, -0.0926f, 0.1386f};

// Its belt by hand, as the PKP's (numbered from the box: reversed). The cover's hinge (y 0.0500, z 0.4243: the fixed line of its move in the recording, to
// 0.1 mm) and 103.1 degrees (where it rests, 5.8 to 7.7 s). The pieces' ends: where each meets the next in every frame of the recording (each joint within
// 0.06 mm), and the two free ones the outer links'.
inline constexpr handmag::BeltGun kBelt{{0.0500f, 0.4243f}, 103.1f * 3.14159265f / 180.0f, {0.0432f, 0.0762f, 0.3802f}, magposes::kLsatLidHold, magposes::kLsatLidFingers,
                                        magposes::kLsatBeltHanging, magposes::kLsatBeltLaid, {0.4884f, 1.0245f, 0.2538f}, magposes::kBeltPinchFingers, {0.0028f, 0.0323f, 0.4005f},
                                        {0.0399f, -0.0494f, 0.4005f},
                                        {{0.0f, -0.0885f, 0.0f, -0.1205f}, {0.0f, -0.0785f, -0.0006f, -0.0999f}, {0.0f, -0.0685f, 0.0f, -0.0899f},
                                         {0.0f, -0.0586f, 0.0173f, -0.0731f}, {0.0023f, -0.0442f, 0.0227f, -0.0367f}},
                                        0.2948f, {}, false, nullptr, true};
inline constexpr handmag::BoxWay kWay{magposes::kLsatWayOff, static_cast<int>(std::size(magposes::kLsatWayOff)), magposes::kLsatWayFree, magposes::kLsatWayOn,
                                      static_cast<int>(std::size(magposes::kLsatWayOn))};
// Its handle's travel, the game's own pull (9.91 cm).
inline constexpr float kHandleTravel = 0.0991f;
// Its box by hand: no button, nothing knocks it out; taken from its outer end (the fitted hold's middle) to its own middle, off and on along its way.
inline constexpr handmag::Gun kMag{.top = {0.0092f, -0.0204f, 0.4009f}, .grab = {0.0890f, -0.0535f, 0.3956f}, .paddle = {0.0092f, -0.0820f, 0.3691f}, .hook = {0.0092f, -0.0204f, 0.4327f},
                                   .mouth = -0.05f, .lever = {-0.0720f, 0.0177f, 0.3360f}, .leverTravel = kHandleTravel, .rockIn = 0.0f, .handOffset = {0.0f, 0.0f, 0.0f},
                                   .hold = magposes::kLsatHold, .fingers = magposes::kLsatFingers, .button = false, .noKnock = true,
                                   .leverHold = magposes::kLsatLeverOverHold, .leverFingers = magposes::kLsatLeverOverFingers, .belt = &kBelt,
                                   .leverUnderHold = magposes::kLsatLeverUnderHold, .leverUnderFingers = magposes::kLsatLeverUnderFingers, .way = &kWay, .wide = true,
                                   .grabTo = 0.009f};

}  // namespace lsatrows
