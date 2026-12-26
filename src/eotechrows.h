// The EoTech's marks at each gun's own size, on six of the guns whose EoTech the game zooms with its small reticle: the UMP-45, the G36C, the SG 553, the
// P90 and the F2000 (all carried in Comrades, by its police and the men in its street) and the MP7 (Night Shift's, its kit's EoTech on it from the start).
// The game draws the EoTech's reticle only zoomed, so in VR every mark in its glass is the mod's, and until now those were the M4A1's on every gun
// (scopemarks::kEotech: the big reticle, eotech_reticule_1p_mesh, from the M4A1's own zoomed eye, measured on Operation Swordbreaker): on these six 1.12 to
// 1.45 times what the game shows there. With weapon.txt "eotechline 1" (0, the default, as before: not filmed yet) each of the six has its own, baked
// below: the small reticle's own triangles (sightmodels::kEotechSmall: its ring is 0.61 of the big one's and its dot 0.90, so it's not the big one made
// smaller) from that gun's own zoomed eye at its own projection, with the lens along the gun's own sights' line, the one its bullets fly (HeldKind::up), as
// the ACOG's and the RX01's rows have it: along the gun's z, as the EoTech's row has it without the word, the P90's reticle stands 0.80 degrees (70 cm at 50
// m) off its bullets (the SG 553's lens is on its line with the word or without: skin.cpp's DrawHeldPart).
//
// Every other gun's EoTech, the M4A1's above all, is as before with the word or without: no row here. The game's unlocks put an EoTech on 39 guns
// (tools/recoil/unlocks.tsv; every one's blueprint read, gamesounds --dump weapons/<gun>/<gun>). The small reticle is on fourteen: these six, the M249, the
// Mk11, the PDW-R, the DAO-12, the A-91, the KH2002, the M98B and the PP-2000. The big one, the M4A1's, is on the other 25, each gun with an eye of its own:
// the AK-74M's and the AEK-971's, worked out, 62 and 63 cm behind their marks against the M4A1's 41.45, half again too big with the M4A1's. Which of them the
// campaign has, and so what is left out here: docs/research/g3a3-sights.md.
//
// Every row was worked out from the game's own data first, as the RX01's on the police's guns (src/rx01.h's head says how; docs/research/g3a3-sights.md,
// "The zoomed eye worked out from the game's data"): the gun's irons' zoomed eye, measured, moved by the EoTech's own WeaponZoomedOffsetZ in the gun's
// blueprint (6.20 cm toward the stock a unit above 0, 7.62 cm toward the muzzle a unit below); the marks' socket and their ZoomRenderFov (the first
// person's zoomed projection) from the same blueprint. Then all but the MP7's were READ IN THE GAME (Comrades, 2026-12-16, glassdump's "Glass 324/0: the
// view in its bone 0" with the EoTech zoomed on that gun), as far behind the marks to 0.3 mm, at the same projection. A row takes that distance alone, so
// the marks' size; their middle is on the gun's line (the game's own view, 0.46, 0.05, 0.16 and 0.50 degrees down and the F2000's 0.18 up, goes through it
// too, within 0.1 mm). Pure, no game: tools/sightrowstest.cpp s4 holds every row to the sum and those read to their recordings, and the triangles to the
// game's mesh.

#pragma once

#include <array>
#include <cstddef>
#include <iterator>

#include "rx01.h"
#include "scopemarks.h"
#include "sightmodels.h"

namespace eotechrows {

// The sight's body, its draw's count and start (skin.cpp's kHeldSights row's).
inline constexpr unsigned kSightBody[2] = {9384, 0};
// The marks' middle in their own bone (the mesh: the ring's, its ticks' and the dot's).
inline constexpr float kMiddle[2] = {0.0000248f, 0.0338058f};
// The world's zoomed projection, 1 / tan(FOV / 2): the FOV 32 the game zooms the EoTech to on all six, as on the M4A1.
inline constexpr float kWorld = 3.487414f;
// The EoTech on one gun.
struct OnGun {
    const char* gun;   // for the log
    unsigned body;     // the gun's colour draw's index count (skin.cpp's HeldKind::bodyIndices)
    float weapon;      // the first person's zoomed projection there: 1 / tan of half its ZoomRenderFov
    rx01::Known known;
    float eye[3];      // the eye its marks are baked from, in their bone: as far behind them as the game's zoomed one, as high as puts their middle on the line
                       // (its x moved onto their middle when it's baked, as the RX01's: rx01.h's decision)
    float forward[3];  // that line: the gun's own sights' (0 -tan(up) 1)
};
inline constexpr OnGun kOnGuns[] = {
    // The first five MEASURED (their distances) in Comrades on 2026-12-16, each zoomed by the right mouse button (FOV source 32.0, "c0: 1 0 0"), after they
    // had been worked out. With each, the eye and the mean forward as read, the marks' projection, then the sum: its irons' zoomed eye along its frame, the
    // EoTech's WeaponZoomedOffsetZ on it, the eye's z with it, its marks' socket on Wep_Root.
    // The UMP-45 (09:20; build\survey\ump45_EoTech_glass.txt): eye (0.0001 0.0365 -0.3405), forward (-0.0003 -0.0080 1), 5.671 (FOV 20). Worked out: irons
    // z 0.080, offset -0.223: z 0.0970; the socket (0 0.0810 0.4375): 34.05 cm. Up 0.05.
    {"UMP-45", 19314, 5.671282f, rx01::Known::kMeasured, {0.0f, 0.03410f, -0.3405f}, {0.0f, -0.000873f, 1.0f}},
    // The G36C (09:22; g36c_EoTech_glass.txt): eye (0.0000 0.0341 -0.3942), forward (0.0003 -0.0009 1), 7.596 (FOV 15). Worked out: irons z 0.101, offset
    // 1.0: z 0.0390; the socket (0 0.0927 0.4331): 39.41 cm. Up -0.06.
    {"G36C", 21105, 7.595754f, rx01::Known::kMeasured, {0.0f, 0.03339f, -0.3942f}, {0.0f, 0.001047f, 1.0f}},
    // The SG 553 (09:07; sg553_EoTech_glass.txt): eye (-0.0001 0.0349 -0.3685), forward (0.0002 -0.0028 1), 5.671 (FOV 20). Worked out: irons z 0.135,
    // offset -0.139: z 0.1456; the socket (-0.0023 0.0432 0.5140): 36.84 cm. Up 0.15.
    {"SG 553", 17937, 5.671282f, rx01::Known::kMeasured, {0.0f, 0.03477f, -0.3685f}, {0.0f, -0.002618f, 1.0f}},
    // The P90 (09:12; p90_EoTech_glass.txt): eye (0.0000 0.0365 -0.3059), forward (0.0003 -0.0088 1), 5.267 (FOV 21.5). Worked out: irons z 0.204, offset
    // 0.61: z 0.1662; the socket (0 0.0865 0.4723): 30.61 cm. Up 0.80.
    {"P90", 16398, 5.267152f, rx01::Known::kMeasured, {0.0f, 0.03808f, -0.3059f}, {0.0f, -0.013964f, 1.0f}},
    // The F2000 (09:15; f2000_EoTech_glass.txt): eye (0.0000 0.0326 -0.3544), forward (-0.0002 0.0031 1), 5.671 (FOV 20). Worked out: irons z 0.120, offset
    // 0.185: z 0.1085; the socket (0 0.0876 0.4626): 35.41 cm. Up 0.
    {"F2000", 18720, 5.671282f, rx01::Known::kMeasured, {0.0f, 0.03381f, -0.3544f}, {0.0f, 0.0f, 1.0f}},
    // The MP7: WORKED OUT, not read in the game yet (no recording has it with an EoTech on; Comrades' has no sight, Night Shift's kit and Kaffarov's drops
    // have this one). Irons z 0.074 (MP7_zoom.txt), offset -0.191: z 0.0886; the socket (0 0.0409 0.3471): 25.85 cm; its ZoomRenderFov 22: 5.145; the world's
    // FOV 32 by the UMP-45's own aiming controller (aim_fastmove_eotech). By the sum the eye is 3.41 cm over the marks' bone, their middle 3.38. Up 0. One
    // zoomed glassdump with it on the MP7 reads it: "Glass 324/0: the view in its bone 0" with its z there (docs/research/g3a3-sights.md).
    {"MP7", 24186, 5.144554f, rx01::Known::kWorkedOut, {0.0f, 0.03381f, -0.2585f}, {0.0f, 0.0f, 1.0f}},
};

// Its row on a gun (nullptr: none, the marks every gun's, as before).
constexpr const OnGun* On(unsigned gunBody) {
    for (const OnGun& g : kOnGuns)
        if (g.body == gunBody)
            return &g;
    return nullptr;
}
constexpr size_t IndexOf(const OnGun* g) {
    return static_cast<size_t>(g - kOnGuns);
}
// The eye its marks are baked from: the row's moved across (x only) until its line crosses their plane at their middle.
constexpr std::array<float, 3> BakeEye(const OnGun& g) {
    return {kMiddle[0] - (0.0f - g.eye[2]) * g.forward[0] / g.forward[2], g.eye[1], g.eye[2]};
}
// Its marks on each gun, baked along that line (rx01::BakedAlong), in their colour: red, as the M4A1's (the same part's shader, its constant 1 0 0).
using Baked = std::array<scopemarks::Vertex, std::size(sightmodels::kEotechSmall)>;
constexpr Baked Bake(const OnGun& g) {
    Baked out{};
    const std::array<float, 3> eye = BakeEye(g);
    for (size_t i = 0; i < out.size(); ++i)
        out[i] = rx01::BakedAlong(sightmodels::kEotechSmall[i], eye.data(), g.forward, g.weapon / kWorld);
    return out;
}
inline constexpr Baked kBaked[] = {Bake(kOnGuns[0]), Bake(kOnGuns[1]), Bake(kOnGuns[2]), Bake(kOnGuns[3]), Bake(kOnGuns[4]), Bake(kOnGuns[5])};
static_assert(std::size(kBaked) == std::size(kOnGuns), "each of the EoTech's rows baked");
constexpr float Reach(const Baked& b) {
    float most = 0.0f;
    for (const scopemarks::Vertex& v : b) {
        const float x = v.x < 0.0f ? -v.x : v.x, y = v.y < 0.0f ? -v.y : v.y;
        most = most > x ? most : x;
        most = most > y ? most : y;
    }
    return most;
}
constexpr std::array<scopemarks::Marks, std::size(kOnGuns)> MarksAll() {
    std::array<scopemarks::Marks, std::size(kOnGuns)> out{};
    for (size_t g = 0; g < out.size(); ++g)
        out[g] = scopemarks::Marks{nullptr, 0, kBaked[g].data(), static_cast<int>(kBaked[g].size()),
                                   {scopemarks::kEotech.color[0], scopemarks::kEotech.color[1], scopemarks::kEotech.color[2]}, Reach(kBaked[g])};
    return out;
}
inline constexpr std::array<scopemarks::Marks, std::size(kOnGuns)> kMarks = MarksAll();
constexpr const scopemarks::Marks* MarksOf(const OnGun* g) {
    return g ? &kMarks[IndexOf(g)] : nullptr;
}

constexpr bool RowsFit() {
    for (size_t i = 0; i < std::size(kOnGuns); ++i) {
        const OnGun& g = kOnGuns[i];
        if (g.known == rx01::Known::kNot || !(g.eye[2] < -0.1f) || !(g.forward[2] > 0.9f) || !(g.weapon > kWorld))
            return false;
        for (size_t j = i + 1; j < std::size(kOnGuns); ++j)
            if (kOnGuns[j].body == g.body)
                return false;
    }
    return true;
}
static_assert(RowsFit(), "a gun has one row of the EoTech's, its eye behind the marks and looking forward");

}  // namespace eotechrows
