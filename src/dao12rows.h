// The DAO-12's rows (Weapons/DAO-12/DAO-12: the Armsel Striker, a revolving-drum 12 gauge loaded shell by shell; dumped and recorded live on our server
// 2026-12-23, build\dao12live: its meshes with it in hand, "allrec" over the game's own two reloads, dao12_empty.bin and dao12_partial.bin), in one place:
// skin.cpp holds and works the gun by them (its kHeldKinds and kHeldTubes rows, together mode only) and tools/dao12test.cpp holds these rows to its dump and
// its recording, skipping without them.
//
// Its body 14559/0 (0 the trigger, 1 a thin piece on top, 2 the frame with the drum: neither 0 nor 1 moved in the recordings, nor does the drum turn) and its
// depth pass 15009/15009 (the same three and 3 the shell), its shell a draw of its own (450/14559, on its bone 0). Its iron sights are meshes of their own
// (NoOptics: 3198/0 the rear, 576/0 the front). Places are on the frame bone (2): x to its left, y up, z to the muzzle, metres.
//
// Its reload, the game's (dao12_empty.bin): the LEFT hand winds the drum's key first and goes back to the front grip by 4.2 s; the RIGHT leaves the pistol grip
// and loads every shell, one each 0.70 s, through the gate at the drum's right rear. By hand here: either hand, the one that isn't holding the gun; the
// drum isn't wound (the game's own reload by X still winds it). The left hand comes from under the gun: it keeps its turn about the shell (Gun::keepRoll).

#pragma once

#include <cstddef>

#include "magposes/dao12_shell.h"
#include "shellload.h"

namespace dao12rows {

// Its draws (index count, start) and their bones.
inline constexpr unsigned kBody = 14559, kBodyStart = 0, kDepth = 15009, kDepthStart = 15009;
inline constexpr unsigned kShellCount = 450, kShellStart = 14559;
inline constexpr int kTriggerBone = 0, kFrameBone = 2, kDepthShell = 3;
// Its scatter row: the M1014's. Their GunSwayData are the same to the bit (tools/recoil/stances.tsv, and read live, bfvr.sync gundata), and so is their
// buckshot's speed. (swayown.h: together mode only here, where the scan takes both.)
inline constexpr size_t kSpreadRow = 12;
inline constexpr float kSpeed = 300.0f;
inline constexpr const char* kShape = "dao12";

// Its sights: the game's zoomed eye (FOV 40, the bench) at (0.000 0.111 0.219), looking 0.17 degrees down: 3 to 4 mm under its rear sight's and its front sight's tops
// (y 0.1146 at z 0.375, 0.114 at z 0.454: between the ears round them). Its muzzle the frame's furthest vertices' middle. Its port DERIVED (the
// receiver's right; its hulls stay the game's own effect, as the Saiga 12K's).
inline constexpr float kSights[3] = {-0.0005f, 0.1095f, 0.7524f};
inline constexpr float kMuzzle[3] = {0.0f, 0.0444f, 0.7524f};
inline constexpr float kPort[3] = {-0.026f, 0.050f, 0.300f};
inline constexpr float kUp = 0.17f;
// The game's palms at rest on it (its own hands, dao12_partial.bin's first frame): the right on the pistol grip, the left on the front grip.
inline constexpr float kRightPalm[3] = {-0.0523f, -0.0748f, 0.2389f}, kLeftPalm[3] = {0.0351f, -0.0206f, 0.6030f};

// ---- Its shells by hand (shellload.h) ----
// The shell on its bone: its line at (0.0117 -0.0923), its base at z 0.0561, its nose at 0.1199.
// The way in, the game's own (its shells' base's middle in all nine loads, within 1 mm): the nose at the gate in the drum's back (z 0.375, behind it to the
// right), the shell turned 30 degrees in from the gun's right; it straightens as it goes and is level along the chamber by base z 0.376. The game hides it
// 1 cm further, at 0.386 (its base flush with the drum's back). No ejection port to lay one in (portReach 0), no release, no handle, no bolt.
// Its catch the 870's (a nose within 5 cm, the shell within 75 degrees of the way, 2 cm pushed and it goes home), at the game's own pace: 7.5 cm in 0.094 s.
inline constexpr shellload::Gun kShells = {
    {0.0117f, -0.0923f, 0.0561f},
    {0.0117f, -0.0923f, 0.1199f},
    8,
    {{-0.0470f, 0.0430f, 0.3200f}, {-0.0420f, 0.0420f, 0.3310f}, {-0.0350f, 0.0410f, 0.3440f}, {-0.0290f, 0.0400f, 0.3570f}, {-0.0240f, 0.0390f, 0.3660f}, {-0.0200f, 0.0380f, 0.3760f}, {-0.0170f, 0.0400f, 0.3810f}, {-0.0140f, 0.0420f, 0.3860f}},
    {0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0.0f},
    0.015f,
    {0.0f, 0.0f, 0.0f},
    {0.0f, 0.0f, 0.0f},
    0.0f,
    {0.0f, 0.0f, 0.0f},
    0.0f,
    {0.0f, 0.0f, 0.0f},
    0.0f,
    0.0f,
    0.05f,
    0.26f,
    0.02f,
    0.8f,
    {},
    {},
    magposes::kDao12ShellInGlove,
    magposes::kDao12ShellFingers,
    {30.0f, 24.0f, 16.0f, 10.4f, 5.0f, 0.5f, 0.0f, 0.0f},
    true,
};

}  // namespace dao12rows
