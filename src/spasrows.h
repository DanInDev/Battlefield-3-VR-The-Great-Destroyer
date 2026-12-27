// The SPAS-12's rows (Weapons/XP2_SPAS12/SPAS12; dumped and recorded live on our server 2026-12-23, build\spaslive: its mesh with it in hand, "allrec" over
// its shots and the game's own two reloads, spas_shots.bin, spas_empty.bin, spas_partial.bin), in one place: skin.cpp holds and works the gun by them (its
// kHeldKinds and kHeldTubes rows, together mode only). It is the 870's twin in the game: the same hands' clips, the slide's rest and stroke, the shell's
// mesh and tube to 0.1 mm (r870rows.h has the measuring in full). tools/pumptest.cpp holds these rows to its own mesh and
// the 870's; the strokes were measured once in the recordings.
//
// Places are on its frame bone (3): x to its left, y up, z to the muzzle, metres. Its body 19782/486: bone 0 the bolt, seen in the ejection port, 1 the
// fore-end, 2 the trigger, 3 the frame. Its shell a draw of its own (450/36), its front bead another (36/0), its rear sight an accessory's (1257/6, on the
// frame). Its depth pass 20268/20268 has them in another order: 0 the frame, 1 the shell, 2 the bolt, 3 the fore-end, 4 the trigger.

#pragma once

#include <cstddef>

#include "magposes/spas_shell.h"
#include "pump.h"
#include "shellload.h"

namespace spasrows {

inline constexpr unsigned kBody = 19782, kBodyStart = 486, kDepth = 20268, kDepthStart = 20268;
inline constexpr unsigned kShellCount = 450, kShellStart = 36, kBeadCount = 36, kBeadStart = 0;
inline constexpr int kBoltBone = 0, kSlideBone = 1, kTriggerBone = 2, kFrameBone = 3;
inline constexpr int kDepthFrame = 0, kDepthShell = 1, kDepthBolt = 2, kDepthSlide = 3;
inline constexpr float kSlideRest[3] = {0.0f, 0.0f, 0.2656f}, kBoltRest[3] = {0.0f, -0.0408f, 0.2140f}, kShellRest[3] = {0.0f, 0.1782f, 0.3795f};
// Its scatter row: its own GunSwayData read live (bfvr.sync gundata, 2026-12-23), at 300 m/s. Its two vaults aren't in it: 4, read in the client's memory.
inline constexpr size_t kSpreadRow = 60;
inline constexpr float kSpeed = 300.0f;
inline constexpr const char* kShape = "spas";

// Its sights as drawn: the rear ring's hole (y 0.1353 to 0.1442 at z 0.510) by its middle, to the front post's top (y 0.1355, z 0.902): 0.63 degrees below z.
// (The game's own zoomed eye goes level, through the ring 1.7 mm over its middle and 6.4 mm over the post: it hides the difference in its picture; a hand
// aiming by the sights can't.)
inline constexpr float kRearSight[3] = {0.0f, 0.1398f, 0.5100f}, kFrontSight[3] = {0.0f, 0.1355f, 0.9020f};
inline constexpr float kUp = 0.63f;
inline constexpr float kSights[3] = {0.0f, 0.1349f, 0.9604f};
// The barrel's end, its middle. The ejection port in the right wall, the bolt's own place in it (z 0.409 to 0.475).
inline constexpr float kMuzzle[3] = {0.0f, 0.1074f, 0.9604f};
inline constexpr float kPort[3] = {-0.0180f, 0.1040f, 0.4420f};
// The game's palms on it (the learner's, 2026-12-23): the pistol grip and the fore-end.
inline constexpr float kRightPalm[3] = {-0.0455f, -0.0144f, 0.2223f}, kLeftPalm[3] = {-0.0098f, 0.0266f, 0.6565f};

// Its slide by hand (pump.h). The game's own pump (spas_shots.bin): drawn 7.38 cm, home, 6.6 mm past it; its empty reload holds it open at 7.54 (its stop).
// The stroke is made at the 870's 7.06 cm: the fore-end, the shell on the carrier and the port are where the 870's are. The bolt rides the slide 1.17 times
// as far, 8.84 cm at its stop (spas_empty.bin), its front from z 0.4745 to 0.386: behind the shell laid in the port. (After a shot the game leaves the bolt
// home while the fore-end moves; ours goes with it, as the real gun's does.) What the stroke throws out flies as the 870's.
inline constexpr float kGameStroke = 0.0738f, kGameOpen = 0.0754f, kBoltRide = 0.0884f / 0.0754f;
inline constexpr pump::Gun kSlide{kGameOpen, 0.0706f, 0.012f, 0.045f, {0.0f, 0.1027f, 0.4222f}, 0.48f, {-1.2f, 0.94f, 0.22f}};

// Its shells by hand (shellload.h). The loading port: the opening in the receiver's underside between z 0.405 and 0.465, y 0.060. The way in is the game's own
// (its five shells, all within 2 mm): from the gun's left and below, the nose on the port's middle with the shell 21 degrees up, levelling out as it is
// pushed, level on the tube's line from base z 0.478, hidden at 0.489. (The game's hand comes in turned 20 degrees from the left; the way here is the
// gun's middle line.) With the action open and nothing on the carrier a shell is laid in the ejection port, as the game's empty reload does first.
// Its catch the 870's (the owner's own tuning of it, 2026-12-03).
inline constexpr shellload::Gun kShells = {
    {-0.0013f, -0.1026f, 0.0427f},
    {-0.0013f, -0.1026f, 0.1065f},
    8,
    {{0.0000f, 0.0367f, 0.3941f}, {0.0000f, 0.0415f, 0.4020f}, {-0.0005f, 0.0462f, 0.4133f}, {-0.0010f, 0.0514f, 0.4334f}, {-0.0018f, 0.0580f, 0.4533f},
     {-0.0018f, 0.0652f, 0.4654f}, {-0.0019f, 0.0723f, 0.4784f}, {-0.0018f, 0.0724f, 0.4890f}},
    {21.0f, 20.0f, 18.5f, 18.0f, 15.0f, 7.5f, 0.0f, 0.0f},
    0.015f,
    {-0.0017f, 0.1027f, 0.4221f},
    {-0.010f, 0.102f, 0.454f},
    0.045f,
    {0.0f, 0.0f, 0.0f},
    0.0f,
    {0.0f, 0.0f, 0.0f},
    0.0f,
    0.0f,
    0.05f,
    0.26f,
    0.02f,
    0.66f,
    {},
    {},
    magposes::kSpasShellInGlove,
    magposes::kSpasShellFingers,
};

}  // namespace spasrows
