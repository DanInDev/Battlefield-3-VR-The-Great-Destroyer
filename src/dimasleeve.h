#pragma once
// Dima's sleeves closed at the shoulder (Comrades, Kaffarov's start: dimaarms.h's arms1p_rus_mesh), weapon.txt "dimasleeve".
//
// What was wrong (2026-12-16 in the game, build\survey\dima_sleeve_1216). His sleeves' draw (3882 indices from 27372) ends at each shoulder in an open ring
// of 7 points: nothing of his mesh closes it, the game's own camera never sees that end. In the headset it comes into view: looked down at 45 degrees or
// more at a gun held as ever, and with a hand held far ahead at any pitch. Back faces aren't drawn, so into the ring the road or the floor shows through a
// hole, and the near half of the cloth is missing. What was done about it (hands.cpp PlaceForearms, the Marines' rule): with the shoulder brought 12 to
// 26 cm along, the collar bone's cloth drawn in on the shoulder's joint. His ring hangs on two bones, the collar's (the top and the back) and the upper
// arm's (the front and the underside): drawn in, half of it goes to a point and the other half stays, the two long ragged points of m1014_shell.
// (The Marines' and Blackburn's sleeves end in their chest's own cloth, which barehold.h's SleeveStays and armik.h's CapFrame deal with: not touched here.)
//
// What is done with "dimasleeve 1", both of them drawn from his own mesh:
//   The end. Ten triangles over the two rings, five a side, of the rings' own points (kColourEnd), drawn after the sleeves with the same bones and the same
//   state: cloth as the cloth round them (its places on the texture its own: kEndPoints), closed in any pose whatever the bones do, so there is no limit to
//   change at. The game draws a
//   depth pass first (the body's depth pass has the left sleeve and 14 triangles of the right, the hands' the right's rest), and the colour only where its
//   depth is: each pass gets the same triangles, of its own copies of the same points (kBodyDepthEnd, kHandsDepthEnd; the left's five and three of the
//   right's in the body's, where its copies of those points are, the right's other two in the hands'). They are drawn after his draws the mod places
//   (skin.cpp DrawDimaArms) and after those the game does (the wire cut, the machete cut: its bones are not touched there, only the hole is closed; but for
//   "dimasleeve 2", below).
//   The collar. In the draws the mod places, the collar's cloth goes with the upper arm (CollarsWithArm), as one piece from the elbow to the end, not with
//   the chest's axes: a chest's collar on an arm raised or held far forward turns the end across the arm, a slab, and folds it through the sleeve (with the
//   ring closed and the collar as before, 142 of the grid's 95,877 views still see into it). Brought far along, it's drawn in as before, but to 0.3 of its
//   size and together with the ring: a rounded end. Only vertices of the collar's bones move (44, 80, 117, and 9, the chest's, on one vertex of the left
//   ring): in every one of his draws those are the shoulder's cloth alone, the sleeve from 14 cm below the joint (the elbow is at 30) to the hand stays to
//   the bit.
// The grid (tools/dimasleevetest.cpp "grid": his real mesh, each arm, the hand from the chest to 27 cm beyond the arm's reach all round, the head level to 85
// degrees down, both eyes): 24,544 of 95,877 views see into a sleeve as before, none with the fix.
//
// "dimasleeve 2": the collar so in the draws the game poses too (its scripted scenes, the hands off), seen in the railing fight of 2026-12-16 13:19:54: the game's
// camera stands behind his shoulder there, and the right sleeve's end, closed, lay across the arm, a dark slab with corners, the collar being the chest's. In its
// recorded poses (dimasleevetest z12) the end lies up to 90 degrees off square to the arm, as the mesh has it 57 and 62, and the ring's points 0.4 to 1.2 of their
// distance from the joint; with the arm, as the mesh has both. Only the bones of the mod's copy for that draw change (ScenePalette), the game's buffer never.
//
// The points' numbers are the game's files' (gamesounds --mesh, build\gamemesh\arms1p_rus_mesh). The same reading of the Marines' arms is, bit for bit, what was
// captured from the running game (their index and vertex buffers, offsets and base vertex: build\mesh_13755_15051_*, 8529_0, 21189_28806, 7617_49995).
//
// Off by default ("dimasleeve 0", or no line): not a triangle more, not a bone changed. 1 as it was filmed on 2026-12-16; 2 not seen in the game yet. Pure: no
// game, no Windows.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "armik.h"
#include "dimaarms.h"

namespace dimasleeve {

inline constexpr int kDefault = 1;  // weapon.txt "dimasleeve" with no line: closed (on since 2026-12-22; filmed on 2026-12-16, on in the owner's own play of the 17th)
constexpr int kMost = 2;            // (a larger number is this)
constexpr bool CollarsInScenes(int word) { return word >= 2; }

// ---- The end: the two rings closed ----
// By the index each draw has for the ring's points, wound as the cloth round them (out of the sleeve). The left first (its ring 304, 305, 623, 624, 625,
// 314, 311, a fan from 311), then the right (2, 0, 17, 26, 37, 44, 49, from 17); 305 and 2 have a twin on the other side of the cloth's seam (622, 56):
// each triangle takes the one on its own side of the picture.
inline constexpr uint16_t kColourEnd[] = {311, 305, 304, 311, 623, 622, 311, 624, 623, 311, 625, 624, 311, 314, 625,
                                          17,  37,  26,  17,  44,  37,  17,  49,  44,  17,  56,  49,  17,  0,   2};
// The body's depth pass (22194 from 31254): the left's five, and the right's three whose points it has.
inline constexpr uint16_t kBodyDepthEnd[] = {1513, 1499, 1523, 1513, 1497, 1499, 1513, 1492, 1497, 1513, 1490, 1492, 1513, 1500, 1490,
                                             27,   20,   19,   27,   28,   20,   27,   30,   28};
// The hands' depth pass (9060 from 53448): the right's other two.
inline constexpr uint16_t kHandsDepthEnd[] = {276, 33, 39, 276, 34, 33};

struct End {
    const uint16_t* index;
    int count;
};
// What closes the rings in one of his draws (dimaarms::DrawOf's number), nothing for the others.
constexpr int kSleeves = 4, kBodyDepth = 5, kHandsDepth = 6;
constexpr End EndOf(int draw) {
    switch (draw) {
    case kSleeves:
        return {kColourEnd, static_cast<int>(sizeof(kColourEnd) / sizeof(kColourEnd[0]))};
    case kBodyDepth:
        return {kBodyDepthEnd, static_cast<int>(sizeof(kBodyDepthEnd) / sizeof(kBodyDepthEnd[0]))};
    case kHandsDepth:
        return {kHandsDepthEnd, static_cast<int>(sizeof(kHandsDepthEnd) / sizeof(kHandsDepthEnd[0]))};
    default:
        return {nullptr, 0};
    }
}
static_assert(dimaarms::kDraws[kSleeves].start == 27372 && dimaarms::kDraws[kBodyDepth].start == 31254 && dimaarms::kDraws[kHandsDepth].start == 53448);
static_assert(sizeof(kColourEnd) == sizeof(kBodyDepthEnd) + sizeof(kHandsDepthEnd));  // (the depth passes have the colour's triangles, each once)

// ---- The end's cloth ----
// What the colour's triangles are drawn from: the rings' points again, byte for byte the mesh's (place, bones, weights, normal, tangent: the depth passes' copies
// lie under them as under the cloth), but for their places on the texture. The mesh's own places run along the upper edge of the sleeve's piece of it, where the
// white rim of his watch and a black gap come a few texels over that edge: with those, ten triangles across 20 cm drew them out to a white and a black patch (a
// pale sliver and a black corner at the sleeve's lower end, in the game's own pictures of 2026-12-16 08:54, build\survey\dima_sleeve_fixed_1216), the weave to
// streaks, and no other choice of triangles is free of it. Here each end lies flat in the middle of the upper arm's panel, as large as cloth is there (0.85 of
// the texture a metre; the sleeve's own 1.0 round the arm, 0.8 along it), its upper edge toward the hand as the cloth goes over it; the second places (the
// mesh has two sets) where the sleeve has them there. dimasleevetest z10.
struct Point {
    uint16_t at[4];  // half floats, as all but the bones, the weights and the colour
    uint8_t bone[4], weight[4];
    uint32_t colour;
    uint16_t normal[4], tangent[4];
    uint16_t cloth[2][2];  // its places on the texture: u and v, the first set and the second
    uint32_t none;
};
static_assert(sizeof(Point) == 48);
// The left sleeve's own last centimetre has the same two things on it, the ring's edge being that edge of the texture: of its 1,294 triangles two show the white rim
// (4 square centimetres each) and one the black gap (7), a black corner on the end seen from above. So its 15 triangles at those points (kEdge) are drawn once
// more over themselves with the end: the same places, bones and order, so the same depth to the bit, and the same cloth, but the six points of the ring lie 6 to
// 24 texels (of 2048) further in on the texture: the cloth runs out a centimetre sooner there. The right sleeve shows neither. dimasleevetest z10, z11.
// clang-format off
inline constexpr Point kEndPoints[] = {
    {{0x3223, 0x3D84, 0xB09F, 0x3C00}, {2, 7, 6, 5}, {0, 43, 62, 150}, 0xFF0000FF, {0xA774, 0xB510, 0xBB96, 0x3C00}, {0x3634, 0x3AF7, 0xB4D7, 0x3C00}, {{0x3A9D, 0x31F2}, {0x3A96, 0x31CC}}, 0},  // 304
    {{0x30ED, 0x3DD3, 0xB1A7, 0x3C00}, {3, 2, 5, 6}, {0, 0, 118, 137}, 0xFF0000FF, {0x3678, 0x3087, 0xBB3B, 0x3C00}, {0x34E4, 0x3B48, 0x3478, 0x3C00}, {{0x3AD7, 0x341F}, {0x3ABD, 0x344C}}, 0},  // 305
    {{0x3010, 0x3E2A, 0xB057, 0x3C00}, {3, 2, 8, 6}, {0, 0, 0, 255}, 0xFF0000FF, {0x3780, 0x39F1, 0xB7A8, 0x3C00}, {0x3194, 0x3741, 0x3AFE, 0x3C00}, {{0x3A90, 0x3556}, {0x3A77, 0x35C8}}, 0},  // 623
    {{0x3025, 0x3E38, 0xAD53, 0x3C00}, {3, 2, 10, 6}, {0, 0, 7, 248}, 0xFF0000FF, {0x3709, 0x3B2F, 0x228A, 0x3C00}, {0x378C, 0xB3C6, 0x3AC8, 0x3C00}, {{0x3A35, 0x3582}, {0x3A27, 0x3600}}, 0},  // 624
    {{0x2FFA, 0x3E2D, 0xAAE6, 0x3C00}, {3, 2, 10, 6}, {0, 0, 19, 236}, 0xFF0000FF, {0x3181, 0x39C9, 0x395A, 0x3C00}, {0x3638, 0xB964, 0x3907, 0x3C00}, {{0x3A02, 0x3564}, {0x39FD, 0x35DB}}, 0},  // 625
    {{0x3208, 0x3D99, 0x2562, 0x3C00}, {3, 2, 6, 5}, {0, 0, 26, 229}, 0xFF0000FF, {0xB051, 0x2FF6, 0x3BDD, 0x3C00}, {0xB366, 0xBBC0, 0x2DD0, 0x3C00}, {{0x397D, 0x3289}, {0x399E, 0x328C}}, 0},  // 314
    {{0x3163, 0x3D6B, 0xAC19, 0x3C00}, {7, 11, 6, 5}, {10, 22, 81, 142}, 0xFF0000FF, {0xBA9D, 0xB87F, 0xA6A3, 0x3C00}, {0x24C0, 0x24D2, 0xBBFF, 0x3C00}, {{0x3A12, 0x317F}, {0x3A22, 0x3143}}, 0},  // 311
    {{0xB2BD, 0x3D7B, 0xB078, 0x3C00}, {2, 18, 17, 16}, {0, 39, 67, 149}, 0xFF0000FF, {0xA176, 0xB4DD, 0xBB9F, 0x3C00}, {0x376E, 0xBAC3, 0x343C, 0x3C00}, {{0x318A, 0x31EF}, {0x31BF, 0x31E3}}, 0},  // 0
    {{0xB185, 0x3DCB, 0xB179, 0x3C00}, {2, 17, 18, 16}, {0, 9, 103, 143}, 0xFF0000FF, {0xB6CC, 0x307D, 0xBB28, 0x3C00}, {0x359B, 0xBB15, 0xB4E3, 0x3C00}, {{0x30B2, 0x341C}, {0x3115, 0x3433}}, 0},  // 2
    {{0xB09D, 0x3E27, 0xB040, 0x3C00}, {2, 8, 17, 18}, {0, 0, 4, 251}, 0xFF0000FF, {0xB823, 0x39C5, 0xB75F, 0x3C00}, {0x317D, 0xB70A, 0xBB0D, 0x3C00}, {{0x31BF, 0x3561}, {0x3235, 0x3598}}, 0},  // 49
    {{0xB0B4, 0x3E34, 0xAD22, 0x3C00}, {2, 8, 17, 18}, {0, 0, 4, 251}, 0xFF0000FF, {0xB7D0, 0x3AFB, 0x24AF, 0x3C00}, {0x37C1, 0x349E, 0xBA9B, 0x3C00}, {{0x332D, 0x358A}, {0x3390, 0x35C4}}, 0},  // 44
    {{0xB0B6, 0x3E27, 0xAA8E, 0x3C00}, {3, 2, 8, 18}, {0, 0, 0, 255}, 0xFF0000FF, {0xB22F, 0x39BA, 0x395E, 0x3C00}, {0x35AF, 0x3982, 0xB90F, 0x3C00}, {{0x33F7, 0x355F}, {0x3424, 0x3594}}, 0},  // 37
    {{0xB24B, 0x3D8F, 0x26EA, 0x3C00}, {3, 2, 18, 16}, {0, 0, 11, 244}, 0xFF0000FF, {0x2E3C, 0x2C1D, 0x3BF2, 0x3C00}, {0xB4CA, 0x3BA1, 0xA824, 0x3C00}, {{0x350A, 0x3284}, {0x3504, 0x3281}}, 0},  // 26
    {{0xB134, 0x3D5F, 0xAC09, 0x3C00}, {2, 18, 17, 16}, {0, 22, 45, 188}, 0xFF0000FF, {0x39BD, 0xB992, 0x2805, 0x3C00}, {0xA63B, 0x2520, 0x3BFF, 0x3C00}, {{0x33A3, 0x3171}, {0x33B0, 0x3156}}, 0},  // 17
    // The left sleeve's edge (kEdge): the six points of the ring, so many texels from where the mesh has them, then the mesh's own thirteen round them.
    {{0x3223, 0x3D84, 0xB09F, 0x3C00}, {2, 7, 6, 5}, {0, 43, 62, 150}, 0xFF0000FF, {0xA774, 0xB510, 0xBB96, 0x3C00}, {0x3634, 0x3AF7, 0xB4D7, 0x3C00}, {{0x389B, 0x311B}, {0x38C5, 0x2ED0}}, 0},  // 304: 14 further down
    {{0x30ED, 0x3DD3, 0xB1A7, 0x3C00}, {3, 2, 5, 6}, {0, 0, 118, 137}, 0xFF0000FF, {0x3678, 0x3087, 0xBB3B, 0x3C00}, {0x34E4, 0x3B48, 0x3478, 0x3C00}, {{0x3843, 0x3057}, {0x3855, 0x2C06}}, 0},  // 305: 20 further down
    {{0x3163, 0x3D6B, 0xAC19, 0x3C00}, {7, 11, 6, 5}, {10, 22, 81, 142}, 0xFF0000FF, {0xBA9D, 0xB87F, 0xA6A3, 0x3C00}, {0x24C0, 0x24D2, 0xBBFF, 0x3C00}, {{0x3910, 0x307B}, {0x396D, 0x2EFC}}, 0},  // 311: 24 further down
    {{0x30ED, 0x3DD3, 0xB1A7, 0x3C00}, {3, 2, 5, 6}, {0, 0, 118, 137}, 0xFF0000FF, {0x3678, 0x3087, 0xBB3B, 0x3C00}, {0x3381, 0x3B83, 0x3408, 0x3C00}, {{0x3BDC, 0x3084}, {0x3B94, 0x2EEA}}, 0},  // 622: 10 further down and 13 to the left
    {{0x3010, 0x3E2A, 0xB057, 0x3C00}, {3, 2, 8, 6}, {0, 0, 0, 255}, 0xFF0000FF, {0x3780, 0x39F1, 0xB7A8, 0x3C00}, {0x3194, 0x3741, 0x3AFE, 0x3C00}, {{0x3B62, 0x3073}, {0x3B67, 0x2C2A}}, 0},  // 623: 10 further down
    {{0x3025, 0x3E38, 0xAD53, 0x3C00}, {3, 2, 10, 6}, {0, 0, 7, 248}, 0xFF0000FF, {0x3709, 0x3B2F, 0x228A, 0x3C00}, {0x378C, 0xB3C6, 0x3AC8, 0x3C00}, {{0x3B0A, 0x3049}, {0x3B2D, 0x2998}}, 0},  // 624: 6 further down
    {{0x3330, 0x3DC7, 0xB09D, 0x3C00}, {2, 7, 6, 5}, {0, 32, 45, 178}, 0xFF0000FF, {0x36E4, 0x30F7, 0xBB1D, 0x3C00}, {0x349E, 0x3B47, 0x34C7, 0x3C00}, {{0x382D, 0x30EC}, {0x384B, 0x2E7D}}, 0},  // 306
    {{0x3485, 0x3DAE, 0xAFE2, 0x3C00}, {3, 2, 7, 5}, {0, 0, 89, 166}, 0xFF0000FF, {0x38D5, 0x34F8, 0xB9DF, 0x3C00}, {0x3461, 0x3A46, 0x3874, 0x3C00}, {{0x3822, 0x31AF}, {0x3848, 0x30B2}}, 0},  // 307
    {{0x34C8, 0x3D78, 0xB067, 0x3C00}, {3, 2, 5, 7}, {0, 0, 107, 148}, 0xFF0000FF, {0x37F2, 0x3633, 0xBA36, 0x3C00}, {0x34C4, 0x3A1D, 0x3893, 0x3C00}, {{0x3848, 0x327B}, {0x3883, 0x3188}}, 0},  // 308
    {{0x33EE, 0x3D59, 0xB05B, 0x3C00}, {3, 2, 5, 7}, {0, 0, 125, 130}, 0xFF0000FF, {0xA955, 0xB7BE, 0xBAFE, 0x3C00}, {0x3759, 0x3A24, 0xB726, 0x3C00}, {{0x38A0, 0x31EE}, {0x38D3, 0x30E3}}, 0},  // 309
    {{0x332B, 0x3D53, 0xAF7F, 0x3C00}, {2, 6, 7, 5}, {0, 3, 104, 148}, 0xFF0000FF, {0xB78F, 0xB9EF, 0xB79F, 0x3C00}, {0x33D0, 0x368D, 0xBB08, 0x3C00}, {{0x38C8, 0x31A9}, {0x3900, 0x3096}}, 0},  // 310
    {{0x324A, 0x3D56, 0xA623, 0x3C00}, {3, 2, 7, 5}, {0, 0, 52, 203}, 0xFF0000FF, {0xBA28, 0xB916, 0x2B9C, 0x3C00}, {0x2B19, 0xB118, 0xBBE3, 0x3C00}, {{0x3965, 0x313F}, {0x39B3, 0x306C}}, 0},  // 312
    {{0x31D2, 0x3D7D, 0x2442, 0x3C00}, {3, 2, 8, 5}, {0, 0, 0, 255}, 0xFF0000FF, {0xB0CA, 0xB77C, 0x3AF8, 0x3C00}, {0xB5B3, 0xBA5F, 0xB7D2, 0x3C00}, {{0x39B2, 0x30AA}, {0x3A0C, 0x2F7E}}, 0},  // 313
    {{0x3208, 0x3D99, 0x2562, 0x3C00}, {3, 2, 6, 5}, {0, 0, 26, 229}, 0xFF0000FF, {0xB051, 0x2FF6, 0x3BDD, 0x3C00}, {0xB366, 0xBBC0, 0x2DD0, 0x3C00}, {{0x39C9, 0x303D}, {0x3A2A, 0x2E7C}}, 0},  // 314
    {{0x3330, 0x3DC7, 0xB09D, 0x3C00}, {2, 7, 6, 5}, {0, 32, 45, 178}, 0xFF0000FF, {0x36E4, 0x30F7, 0xBB1D, 0x3C00}, {0x3822, 0x3A20, 0x3624, 0x3C00}, {{0x3BB8, 0x310E}, {0x3B5C, 0x3014}}, 0},  // 615
    {{0x334E, 0x3DF0, 0xB002, 0x3C00}, {2, 7, 6, 5}, {0, 3, 81, 171}, 0xFF0000FF, {0x3860, 0x3922, 0xB84D, 0x3C00}, {0x3152, 0x385F, 0x3A91, 0x3C00}, {{0x3B6D, 0x30E5}, {0x3B3C, 0x2F20}}, 0},  // 616
    {{0x3329, 0x3E01, 0xADAD, 0x3C00}, {3, 2, 6, 5}, {0, 0, 97, 158}, 0xFF0000FF, {0x38B8, 0x3A56, 0xB109, 0x3C00}, {0x3152, 0x2C95, 0x3BDE, 0x3C00}, {{0x3B25, 0x30CA}, {0x3B18, 0x2E68}}, 0},  // 617
    {{0x332C, 0x3E06, 0xA9DC, 0x3C00}, {3, 2, 6, 5}, {0, 0, 94, 161}, 0xFF0000FF, {0x37C2, 0x3A6B, 0x3594, 0x3C00}, {0x32CC, 0xB7EB, 0x3ABE, 0x3C00}, {{0x3AD2, 0x30AC}, {0x3AE7, 0x2E28}}, 0},  // 618
    {{0x2FFA, 0x3E2D, 0xAAE6, 0x3C00}, {3, 2, 10, 6}, {0, 0, 19, 236}, 0xFF0000FF, {0x3181, 0x39C9, 0x395A, 0x3C00}, {0x3638, 0xB964, 0x3907, 0x3C00}, {{0x3AD1, 0x2FE0}, {0x3B06, 0x26BD}}, 0},  // 625
};
// clang-format on
// Each one's number in the sleeves' draw: the ends' (622 and 56 are 305 and 2 again, on the other side of the cloth's seam), then the edge's.
inline constexpr uint16_t kEndPointOf[] = {304, 305, 623, 624, 625, 314, 311, 0,   2,   49,  44,  37,  26,  17,  304, 305, 311,
                                           622, 623, 624, 306, 307, 308, 309, 310, 312, 313, 314, 615, 616, 617, 618, 625};
constexpr int kEndsOwn = 14;  // (the first so many)
static_assert(sizeof(kEndPoints) / sizeof(kEndPoints[0]) == sizeof(kEndPointOf) / sizeof(kEndPointOf[0]));
// The left sleeve's triangles at those points, as its draw has them: its 538th to 546th and 1083rd to 1088th (from 0).
inline constexpr uint16_t kEdge[] = {304, 305, 306, 307, 304, 306, 308, 304, 307, 304, 308, 309, 304, 309, 310, 310, 311, 304, 311, 310, 312, 313, 311,
                                     312, 314, 311, 313, 622, 616, 615, 616, 622, 623, 623, 617, 616, 624, 617, 623, 624, 618, 617, 625, 618, 624};
// kColourEnd and kEdge by these points.
constexpr int kColourEndCount = static_cast<int>(sizeof(kColourEnd) / sizeof(kColourEnd[0])), kEdgeCount = static_cast<int>(sizeof(kEdge) / sizeof(kEdge[0]));
struct OwnIndices {
    uint16_t index[kColourEndCount + kEdgeCount];
};
constexpr OwnIndices ByOwnPoints() {
    OwnIndices own{};
    const auto find = [](uint16_t of, int from) {  // (one that isn't there doesn't compile)
        while (kEndPointOf[from] != of)
            ++from;
        return static_cast<uint16_t>(from);
    };
    for (int i = 0; i < kColourEndCount; ++i)
        own.index[i] = find(kColourEnd[i] == 622 ? uint16_t{305} : kColourEnd[i] == 56 ? uint16_t{2} : kColourEnd[i], 0);
    for (int i = 0; i < kEdgeCount; ++i)
        own.index[kColourEndCount + i] = find(kEdge[i], kEndsOwn);
    return own;
}
inline constexpr OwnIndices kEndIndices = ByOwnPoints();
// What's drawn after one of his draws: the colour's from kEndPoints, the depth passes' from that draw's own vertices (the edge is in them already).
constexpr End DrawnAfter(int draw) { return draw == kSleeves ? End{kEndIndices.index, kColourEndCount + kEdgeCount} : EndOf(draw); }

// ---- The collar with the upper arm ----
// How big the collar's cloth is drawn at the shoulder's joint, from how far hands.cpp drew the collar in (its keep: 1 within 12 cm brought along, 0.03 from
// 26 cm): whole as long as that is, down to kLeast with it, as smoothly.
constexpr float kLeast = 0.3f;
inline float CollarSize(float keep) {
    const float t = std::clamp((keep - armik::kCollarKeep) / (1.0f - armik::kCollarKeep), 0.0f, 1.0f);
    return kLeast + (1.0f - kLeast) * t;
}
// The length of a 3x4 matrix's column: 1 for a bone only turned and moved.
inline float Column(const float* m, int c) { return std::sqrt(m[c] * m[c] + m[4 + c] * m[4 + c] + m[8 + c] * m[8 + c]); }

// One of his draws' palettes (its bones in the draw's order, 3x4 rows each, as dimaarms::FromRows leaves it): each shoulder's collar bones put with its upper
// arm, about the shoulder's joint. Nothing for a side with no whole arm there (folded away: its bones on one point) or no collar in the draw. Returns the
// sides done (1 the left, 2 the right).
inline int CollarsWithArm(const dimaarms::Draw& d, float* palette) {
    constexpr int kArm[2] = {46, 119}, kCollar[2] = {44, 117};
    constexpr int kWith[2][3] = {{44, 80, 9}, {117, -1, -1}};  // (80: two vertices of the left's ring; 9, the chest's bone: one)
    int done = 0;
    for (int side = 0; side < 2; ++side) {
        const int arm = dimaarms::IndexIn(d.bones, d.boneCount, kArm[side]), collar = dimaarms::IndexIn(d.bones, d.boneCount, kCollar[side]);
        if (arm < 0 || collar < 0)
            continue;
        const float* u = palette + arm * 12;
        const float keep = Column(palette + collar * 12, 0);
        if (!(Column(u, 0) > 0.9f && Column(u, 0) < 1.1f && Column(u, 1) > 0.9f && Column(u, 1) < 1.1f && Column(u, 2) > 0.9f && Column(u, 2) < 1.1f) ||
            !(keep > 0.5f * armik::kCollarKeep && keep < 1.1f))
            continue;
        const float size = CollarSize(keep);
        const float joint[3] = {side ? -armik::kShoulder[0] : armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
        float with[12];
        for (int r = 0; r < 3; ++r) {
            const float at = u[r * 4] * joint[0] + u[r * 4 + 1] * joint[1] + u[r * 4 + 2] * joint[2];
            for (int c = 0; c < 3; ++c)
                with[r * 4 + c] = u[r * 4 + c] * size;
            with[r * 4 + 3] = u[r * 4 + 3] + (1.0f - size) * at;
        }
        for (const int bone : kWith[side])
            if (const int k = bone < 0 ? -1 : dimaarms::IndexIn(d.bones, d.boneCount, bone); k >= 0)
                std::memcpy(palette + k * 12, with, sizeof(with));
        done |= 1 << side;
    }
    return done;
}
// "dimasleeve 2": the same in one of his draws the game poses, its bones as the game sent them for that very draw (the mod's copy of them), by dimaarms::DrawOf's
// number. False: nothing in it to change (no sleeves in that draw, no whole arm), drawn as sent. His three draws with the sleeves carry these bones alike to the
// bit (in all 5,582 recorded pictures), so the depth passes and the colour stay one.
inline bool ScenePalette(int draw, float* palette) { return EndOf(draw).count > 0 && CollarsWithArm(dimaarms::kDraws[draw], palette) != 0; }

}  // namespace dimasleeve
