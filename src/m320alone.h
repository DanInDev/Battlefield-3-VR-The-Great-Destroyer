#pragma once
// The standalone M320 (Operation Guillotine's pickup past the first wall, Weapons/Gadgets/M320/M320 with its HE unlock, 8 rounds: slot 0, else 1; the
// mod's M320 under the M416 is another mesh on another rifle's slot 2) held in the hands, from the game's own files: its mesh (gamesounds --mesh
// weapons/gadgets/m320/m320_1p_mesh), its MeshSet's section bone lists, and its blueprint's skeleton at rest (Venice-EBX's Mesh3pTransforms, which
// for the M1014 matched its palette in play to 0.1 mm). Its pose in play and the hands on it: its recordings (below). docs/research/javelin.md's M320 section says what the
// Guillotine run measures first. Pure, header only: skin.cpp's row, tools/m320alonetest.cpp (and its --rest, which writes the dumps' palettes at rest
// for gunbodyfit and bodytest, as pumptest --rest does the 870's).
//
// Its mesh (first LOD): the body 12450/0 on four skeleton bones {1, 4, 7, 9}, the round 1440/12450 on {8} (the very mesh of the underbarrel's round,
// 1440/7848: 441 vertices each), the depth pass 13890/13890 on {1, 4, 7, 9, 8}. Each bone's vertices are in its own space: drawn at rest, each goes
// where its skeleton bone's rest puts it (kRest). Posed so, on the frame (palette 0, skeleton 1, the identity at rest: x to its left, y up, z forward):
//   - palette 0, the frame: the receiver, the pistol grip, the trigger guard, the folding stock's rod and butt (back to z -0.014), the sight's bracket
//     on the receiver's LEFT (up to y 0.168);
//   - palette 1 (skeleton 4): the piece under the barrel's front half (z 0.369 to 0.487, y -0.031 to 0.003), where a support hand holds it;
//   - palette 2 (skeleton 7): the barrel, 6.6 cm across, from z 0.257 (its breech) to 0.537 (its muzzle); its bore's line at x 0.0153, y 0.0389 along
//     z (least-squares rings at z 0.26, 0.30 and the muzzle's within 0.1 mm of it), 4 cm across: it lies 1.5 cm LEFT of the grip's middle (x 0);
//   - palette 3 (skeleton 9): the leaf sight, folded flat on the left (x 0.028 to 0.051, y 0.131 to 0.143, z 0.322 to 0.447): the game raises it
//     only zoomed (its ZoomRenderFov 35);
//   - the round (skeleton 8): in the chamber on the bore's line, its base at z 0.273, its nose at 0.392.
// Its data (Venice-EBX, M320 and 40mm_HE_Firing): one round, ReloadTime 2.9 s, AlwaysAutoReload (the game reloads it by itself after each round),
// RateOfFire 250; its shot from the game's eye (-0.1 -0.3 0.86) at (0 1.5 45) m/s (ForceSpawnToCamera, not rewritten: as the underbarrel's, the
// grenade starts there along the aim the held gun's line gives); its sway 40mm_GunSway (the launchers' one entry, ClearLauncherSpread's).
// IN PLAY the game holds it another way than its files' rest (its recordings of 2026-12-02, M320ALONE_reload.bin and _fire.bin, every still frame the
// same to 0.1 mm): the piece under the barrel is swung a quarter turn down, an upright grip at its front (z 0.467 to 0.501, down to y -0.116) with the
// left hand round it, and the leaf sight stands up (y 0.129 to 0.254, z 0.324 to 0.336), at the hip too; the barrel, the round and the frame as at
// rest (kLatchInPlay, kSightInPlay). Its collision shape's recipe (shaperecipes.h) and its hands go by these; the dumps' palettes by kRest.
//   - its palms at rest: the game's own hands on it in both recordings (spread 0.2 mm), kRightPalm and kLeftPalm: the hands take it at once.
// UNMEASURED (only the game in play gives them; refused, never guessed):
//   - its zoomed eye and the leaf sight's raise: no kHeldEyes row, the sights' line the bore's (eyeUnmeasured);
//   - (its own reload's way was recorded on 2026-12-02: the underbarrel's barrel, pin and round, so its break-open by hand is m320open.h's, with
//     launchers.h's word; without it the reload is the game's own, by itself after each round, and X held;)
//   - its kick in the hands: its own recoil row's (kick.tsv's "M320", by its body and shape), a placeholder: design 6's own for it, 4 cm and 6
//     degrees (the game's own in its fire recording: 0.36 cm back and 1.4 degrees up; which one is the owner's to say); the M320 under the M416 has its
//     own row by name ("M320 (under the M416)", its recording, as before), so this one never changes Rock and a Hard Place's.
#include <cstdint>

namespace m320alone {

constexpr uint32_t kBody = 12450, kBodyStart = 0;    // the colour pass
constexpr uint32_t kRoundCount = 1440, kRoundStart = 12450;  // the round (on its own palette)
constexpr uint32_t kDepth = 13890;                   // the depth pass (from 13890)
constexpr int kFrameBone = 0;                        // palette 0: skeleton bone 1, the frame
constexpr int kLatchBone = 1, kBarrelBone = 2, kSightBone = 3;  // palettes 1-3 of the colour pass (skeleton 4, 7, 9)
constexpr int kDepthRoundBone = 4;                   // the round in the depth pass (skeleton 8)
constexpr const char* kShape = "m320alone";
constexpr const char* kBlueprint = "Weapons/Gadgets/M320/M320";
constexpr const char* kMesh = "weapons/gadgets/m320/m320_1p_mesh";

// The sections' skeleton bones (the MeshSet's bone lists), and each skeleton bone's place at rest on the frame (Mesh3pTransforms: all unturned).
constexpr int kBodyBones[4] = {1, 4, 7, 9};
constexpr int kRoundBones[1] = {8};
constexpr int kDepthBones[5] = {1, 4, 7, 9, 8};
struct Rest {
    int skeleton;
    float at[3];
};
constexpr Rest kRest[] = {
    {1, {0.0f, 0.0f, 0.0f}},                                     // the frame
    {4, {-0.009287253022193909f, -0.08481103926897049f, 0.07473340630531311f}},  // the piece under the barrel
    {7, {-0.019366221502423286f, 0.13173384964466095f, 0.4062463939189911f}},    // the barrel
    {9, {0.04252536594867706f, 0.023526199162006378f, 0.31021440029144287f}},    // the leaf sight
    {8, {0.015293652191758156f, 0.17595672607421875f, 0.3658575117588043f}},     // the round
};
inline const float* RestOf(int skeleton) {
    for (const Rest& r : kRest)
        if (r.skeleton == skeleton)
            return r.at;
    return nullptr;
}

// Posed at rest on the frame (from the mesh: m320alonetest a2 holds them to the dump).
constexpr float kBore[2] = {0.0153f, 0.0389f};     // x, y of the bore's line, along z
constexpr float kBoreRadius = 0.020f;
constexpr float kBreechZ = 0.257f, kMuzzleZ = 0.537f;
constexpr float kMuzzle[3] = {0.0153f, 0.0389f, 0.537f};
constexpr float kRoundBase = 0.273f, kRoundNose = 0.392f;  // z, on the bore's line
constexpr float kSights[3] = {0.0153f, 0.0389f, 0.537f};   // the bore's line at its muzzle: the sights' line (the leaf's unmeasured)
constexpr float kUp = 0.0f;
constexpr float kPort[3] = {0.0153f, 0.0389f, 0.257f};     // nothing ejects: its breech's middle
// Where the game's own palms rest on it (its recordings' still frames, on its frame): the right on the pistol grip, the left round the upright front grip.
constexpr float kRightPalm[3] = {-0.0232f, -0.0735f, 0.1944f};
constexpr float kLeftPalm[3] = {0.0276f, -0.0640f, 0.4787f};
constexpr bool kPalmsMeasured = true;
// The two pieces the game holds turned in play (3x4, rows, on the frame; its recordings): the one under the barrel swung down, the leaf sight up.
constexpr float kLatchInPlay[12] = {1, 0, 0, -0.00929f, 0, 0, 1, -0.41088f, 0, -1, 0, 0.55460f};
constexpr float kSightInPlay[12] = {1, 0, 0, 0.04253f, 0, 0, 1, 0.11739f, 0, -1, 0, 0.44335f};
constexpr bool kEyeMeasured = false;
constexpr bool kReloadMeasured = true;   // its own reload's way: recorded 2026-12-02, the underbarrel's own (m320open.h: its break-open by hand)

// A palette at rest for a section (bones: its skeleton bone list), into 12-float rows (rotation | translation), row-major, each the identity turn at
// its rest place: what tools/m320alonetest --rest writes into the mesh dumps' _bones.bin (gamesounds --mesh writes every bone the identity). False when
// a bone has no rest.
inline bool PaletteAtRest(const int* bones, int count, float* out) {
    for (int i = 0; i < count; ++i) {
        const float* at = RestOf(bones[i]);
        if (!at)
            return false;
        float* m = out + i * 12;
        for (int k = 0; k < 12; ++k)
            m[k] = 0.0f;
        m[0] = m[5] = m[10] = 1.0f;
        m[3] = at[0], m[7] = at[1], m[11] = at[2];
    }
    return true;
}

}  // namespace m320alone
