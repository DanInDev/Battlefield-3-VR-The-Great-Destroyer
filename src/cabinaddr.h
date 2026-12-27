#pragma once

// Written by tools/cabindata.py --table: not changed by hand. What src/cabinmake.cpp goes by to make the tank's cabin's file (src/cabinfile.h) on a player's PC:
// the keys of the pieces in the game's catalogue (cas.cat: the SHA-1 of a piece's bytes) with their sizes, where in them the vertices lie, which triangles are
// taken, the file's materials (docs/research/tank-cabin.md, "The file"), and what must come of it. No piece of the game's is in here. After a change of
// tools/cabindata.py, from the project's folder:
//   python -I -B tools\cabindata.py "<the game's folder>" <a file to write> --table src\cabinaddr.h

#include <cstdint>

namespace cabinaddr {

inline constexpr char kMade[] = "09ff05ac1d90f56f4683942595252e980b57fe43";  // the SHA-1 of the made file's bytes after its head
inline constexpr uint32_t kBytes = 33826576;

struct Piece {             // `stored` bytes in an archive of the game's, whose SHA-1 is the key, `bytes` when unpacked (as many: they lie there plain)
    const char* name;
    const char* key;
    uint32_t stored, bytes;
};
enum : int { kTankSet = 0, kTankChunk, kToyChunk, kArmsSet, kArmsChunk, kSkeleton };
inline constexpr Piece kPieces[] = {
    {"vehicles/m1a2/m1abrams_sp007_mesh", "ffe2f56698773edfe1150a7aeed2b39dfcbe09c6", 3009, 10272},
    {"vehicles/m1a2/m1abrams_sp007_mesh", "c22267815c145898660024c0c143cf25318dbfc2", 989789, 2931616},
    {"animations/characters/sp/sp_tankb/killingmiller/dinotoy_weapon_mesh", "08b85bcec0a8db283a661e7971d8a97b6e061d16", 128866, 293472},
    {"characters/arms/arms1p_bareglove03/arms1p_bareglove03_mesh", "5bb997f448d639f20919286dbab660bc2ebaefe4", 1181, 2436},
    {"characters/arms/arms1p_bareglove03/arms1p_bareglove03_mesh", "4215622fde3cf0cd425c5ebee780b4230f4216b2", 287856, 543280},
    {"animations/skeletons/venice1pske01", "1dac283a84b816e4d0ed452747b4a4d1a3455d22", 27680, 27680},
};

// Vertices are 48 bytes each: where in them the place, the bitangent's sign, the normal, the tangent, both places in the textures (all half floats), the four
// bones and their weights (bytes) lie; -1: they have none.
constexpr uint32_t kStride = 48;
struct Layout {
    int at, sign, normal, tangent, uv, uv2, bone, weight;
};
inline constexpr Layout kTankLayout = {0, 6, 8, 16, 24, 32, 28, -1}, kToyLayout = {0, 6, 16, 24, 32, -1, 8, 12}, kArmsLayout = {0, 6, 20, 28, 36, 40, 8, 12};
struct Section {           // of one of the game's meshes; all offsets count from its chunk's first byte, the bones' from its set's
    const char* material;  // the file's
    uint32_t vertexAt, vertices;
    uint32_t indexAt, triangles;   // three uint16_t each
    uint32_t boneAt, bones;        // its own list of the skeleton's bones, uint16_t; 0: none
};
inline constexpr Section kTank[] = {
    {"PeriscopeGlass_Mainq", 1039488, 87, 2597620, 72, 0, 0},
    {"Screen1_main", 1043664, 32, 2598052, 28, 0, 0},
    {"Screen2_Main", 1045200, 24, 2598220, 20, 0, 0},
    {"SreenButtons_Main", 1046352, 198, 2598340, 100, 0, 0},
    {"Interior_Main", 1055856, 12269, 2598940, 12055, 0, 0},  // the one with the stick
    {"Glows", 1644768, 1716, 2671270, 900, 0, 0},
    {"BottomScreen1_Main", 1804848, 16, 2685694, 14, 0, 0},
    {"BottomScreen2_Main", 1805616, 16, 2685778, 14, 0, 0},
    {"TopScreen1_Main", 1806384, 16, 2685862, 14, 0, 0},
    {"TopScreen2_Main", 1807152, 16, 2685946, 14, 0, 0},
    {"Glows2", 1807920, 112, 2686030, 91, 0, 0},
    {"BlueLight", 1813296, 20, 2686576, 16, 0, 0},
    {"ViewfinderGlass", 1814256, 25, 2686672, 24, 0, 0},
};
constexpr int kSteel = 4;  // the one with the stick
inline constexpr Section kOutside[] = {
    {"Turret_Main", 0, 8047, 2494720, 5972, 0, 0},
    {"Turret_Main", 1727136, 1619, 2676670, 1504, 0, 0},
};
inline constexpr Section kToy[] = {
    {"ToyDino_Base_Mat", 0, 186, 223504, 288, 736, 1},
    {"ToyDino_Mat", 8928, 3456, 225232, 5542, 738, 1},
};
inline constexpr Section kArms[] = {
    {"Gloves", 186288, 3304, 458150, 4585, 1282, 45},
    {"Forearms", 167568, 390, 454118, 672, 1246, 18},
    {"Sleeves", 0, 2418, 428048, 2843, 1184, 14},
};
// The tank's parts: each one's rest, 16 floats, in its set.
constexpr uint32_t kParts = 57, kPartAt = 5888;

// Triangles by their numbers in a section: from the first on, so many.
struct Run {
    uint16_t first, count;
};
// The moving stick's, and those of what carries it, in the section kSteel.
inline constexpr Run kStick[] = {{26, 1}, {3386, 40}, {7027, 163}, {10514, 20}};
inline constexpr Run kCarrier[] = {{1647, 20}, {4905, 20}, {7190, 248}, {9614, 10}, {11080, 10}, {11645, 72}};
// The undersides of the hatches: of kOutside[section], of the tank's part, the runs from `run` on.
inline constexpr Run kRoofRuns[] = {
    {4512, 12}, {4526, 28}, {4555, 6}, {4566, 1}, {4577, 5}, {4584, 4}, {4606, 2}, {4622, 24}, {4652, 124}, {4784, 64}, {4850, 4}, {5882, 90}, {4296, 94},
    {4476, 6}, {4484, 6}, {4496, 2}, {4500, 1}, {4502, 4}, {5768, 80}, {0, 3}, {5, 6}, {732, 19}, {753, 112}, {905, 2}, {912, 2}, {926, 4}, {1024, 4},
    {1036, 8}, {1050, 2}, {1110, 6}, {1128, 52}, {1217, 60}, {1337, 10}, {1351, 8}, {1363, 4}, {1371, 4}, {1379, 4}, {1387, 9}, {1402, 2}, {1410, 11},
    {1426, 4}, {1436, 4}, {1446, 2}, {1454, 4}, {1462, 12}, {4941, 70}, {5012, 6}, {5022, 6}, {5032, 6}, {5093, 7}, {5106, 3}, {5187, 39}, {5234, 7},
    {5265, 56}, {5329, 44}, {5423, 20}, {1499, 2}, {1503, 30}, {1535, 20}, {1556, 3}, {1560, 1}, {1563, 2}, {1567, 30}, {1599, 30}, {1631, 28}, {5547, 40},
    {1066, 25}, {1456, 6}, {1464, 9}, {1479, 5}, {1490, 1}, {1492, 8}, {1501, 3},
};
struct Roof {
    int section, part, run, runs;
};
inline constexpr Roof kRoof[] = {{0, 9, 0, 12}, {0, 10, 12, 7}, {0, 27, 19, 37}, {0, 53, 56, 10}, {1, 10, 66, 7}};
// The sleeves without the chest, in kArms' last section; the vertices round each open shoulder, in the way of the triangles' own edges.
inline constexpr Run kSleeves[] = {
    {46, 1}, {54, 4}, {74, 3}, {86, 4}, {96, 5}, {107, 6}, {119, 6}, {130, 6}, {143, 283}, {447, 6}, {456, 9}, {466, 218}, {688, 3}, {699, 3}, {716, 3},
    {736, 24},
};
inline constexpr uint16_t kRings[2][10] = {{523, 382, 375, 369, 368, 506, 507, 508, 516, 522}, {109, 115, 123, 128, 136, 142, 150, 157, 163, 108}};

// The skeleton of the player's arms: where in its piece the bones' names (uint32_t each, from kTextAt on), their parents (int32_t) and their rests (16
// floats) lie, and which bones the file has.
constexpr uint32_t kTextAt = 880, kNameAt = 3300, kParentAt = 4020, kRestAt = 16224, kSkeletonBones = 179;
inline constexpr uint16_t kBones[] = {
    0, 1, 6, 42, 43, 44, 45, 46, 47, 48, 49, 50, 52, 53, 54, 55, 57, 58, 59, 60, 62, 63, 64, 65, 67, 68, 69, 70, 72, 73, 74, 77, 116, 117, 118, 119, 120,
    121, 122, 123, 125, 126, 127, 128, 130, 131, 132, 133, 135, 136, 137, 138, 140, 141, 142, 143, 145, 146, 147, 150,
};
// The body's bone, and the collar bones that carry the sleeves' ends instead of it.
constexpr int kHips = 6, kCollar[2] = {44, 117};

struct Material {
    const char* name;
    int colour, normal, gloss, light;  // numbers in kTextures; -1: none
    double tint[4];
    const char* channels;
};
inline constexpr Material kMaterials[] = {
    {"PeriscopeGlass_Mainq", 0, -1, -1, -1, {0.001, 0.001, 0.001, 1.0}, "glass"},
    {"Screen1_main", -1, -1, -1, 1, {1.0, 0.212, 0.0, 1.0}, "light=rgb"},
    {"Screen2_Main", -1, -1, -1, 2, {0.3135, 1.0, 0.17, 1.0}, "light=rgb"},
    {"SreenButtons_Main", 0, -1, -1, -1, {1.0, 1.0, 1.0, 1.0}, ""},
    {"Interior_Main", 3, -1, 4, -1, {0.52, 0.612, 0.698, 1.0}, "s=r g=0.2"},
    {"Interior_Main+", 5, -1, 6, 7, {50.0, 30.0, 0.256, 0.298}, "uv2"},
    {"Glows", -1, -1, -1, -1, {0.016, 0.627, 1.0, 1.0}, "glows"},
    {"BottomScreen1_Main", -1, -1, -1, 8, {1.0, 1.0, 1.0, 1.0}, "light=rgb"},
    {"BottomScreen2_Main", -1, -1, -1, 9, {0.3135, 1.0, 0.17, 1.0}, "light=rgb"},
    {"TopScreen1_Main", -1, -1, -1, 10, {0.3135, 1.0, 0.17, 1.0}, "light=rgb"},
    {"TopScreen2_Main", -1, -1, -1, 9, {0.3135, 1.0, 0.17, 1.0}, "light=rgb"},
    {"Glows2", -1, -1, -1, -1, {0.016, 0.627, 1.0, 1.0}, "glows"},
    {"BlueLight", -1, -1, -1, -1, {0.2, 0.3, 1.0, 1.0}, "glows"},
    {"ViewfinderGlass", -1, -1, -1, -1, {0.01, 0.01, 0.01, 1.0}, "glass"},
    {"Turret_Main", 11, -1, -1, -1, {0.5, 0.5, 0.5, 1.0}, ""},
    {"Plate", -1, -1, -1, -1, {0.5, 0.51, 0.49, 1.0}, "own steel"},
    {"Shell", -1, -1, -1, -1, {0.004, 0.004, 0.005, 1.0}, "dark"},
    {"ToyDino_Base_Mat", 12, 13, 12, -1, {1.0, 1.0, 1.0, 1.0}, "s=r*.1 g=g*.5"},
    {"ToyDino_Mat", 14, 15, 15, -1, {1.0, 1.0, 1.0, 1.0}, "s=r*.15 g=g*.5"},
    {"Gloves", 16, 17, 18, -1, {1.0, 1.0, 1.0, 1.0}, "s=r g=+gloss.r"},
    {"Gloves+", -1, -1, 19, -1, {1.0, 1.0, 1.0, 1.0}, "g=r fresnel=g"},
    {"Forearms", 16, 17, 18, -1, {1.0, 1.0, 1.0, 1.0}, "s=r g=g*.5"},
    {"Sleeves", 20, 21, 22, -1, {0.92, 0.92, 0.92, 1.0}, "s=r*.125 g=r"},
    {"Sleeves+", 23, -1, 24, 25, {10.0, 0.2, 0.0, 0.0}, "camo mask ao"},
};

struct Texture {
    Piece piece;           // all its mips, the largest first; its name in the file is what stands behind the last /
    uint32_t format, width, height, mips, srgb;
};
inline constexpr Texture kTextures[] = {
    {{"vehicles/m1a2/m1a2_screen_details_d", "4756ca05978c2b2e7901e93b93628a02f3ca3a05", 28719, 43704}, 71, 256, 256, 9, 1},
    {{"vehicles/m1a2/m1a2_screen2_m", "5611a94d715a47c69323f0ba96c11a9e22245de5", 3547, 87400}, 71, 512, 256, 10, 1},
    {{"vehicles/m1a2/m1a2_interior_screen", "863927383ebffef6a0265290287400e15ed524f2", 5546, 10936}, 71, 128, 128, 8, 1},
    {{"vehicles/m1a2/m1a2interior_d", "3c57a7b224504c762906f35df3d2f7da001e66a3", 89423, 174776}, 71, 512, 512, 10, 1},
    {{"vehicles/m1a2/m1a2_interior_s", "aa0a30e5cee7a2b67b5c2c32af14abcf3c94dcd3", 1320972, 2796216}, 71, 2048, 2048, 12, 1},
    {{"textures/metal/brushedmetal", "94bc6c4f66956986e0c1c78b3ea4c0f02965af29", 96387, 174776}, 71, 512, 512, 10, 1},
    {{"textures/masks/1024/generic_t03_gm", "0916e374417531db54dfde6478ba78d6ab65299e", 490754, 699064}, 71, 1024, 1024, 11, 0},
    {{"vehicles/m1a2/m1a2_interior_lighting_d", "55089a5bc9817e3640577bdd1a97307ed10c2b37", 265659, 699064}, 71, 1024, 1024, 11, 1},
    {{"vehicles/m1a2/screen_map", "0a392513ed1d2e6cb04a6a9db3a4bd89a3463c44", 35269, 43704}, 71, 256, 256, 9, 1},
    {{"vehicles/m1a2/screen_connecting_m", "341c4205959df67eddf54db272f4d68d19bde009", 1556, 21864}, 71, 256, 128, 9, 1},
    {{"vehicles/m1a2/m1a2_crosshair_maingun_m", "020582535f5d94fcc7afcec34b55b119c27f0c5a", 2404, 43704}, 71, 256, 256, 9, 0},
    {{"vehicles/m1a2/m1a2_turret_d", "0a39300d0d22cb2c6051012b2de0ad0af8456652", 1534572, 2796216}, 71, 2048, 2048, 12, 1},
    {{"objects/toydino/toydino_base_d", "e65c1942aca4c4c6d098ca1ef8b6d83cda741298", 89126, 699064}, 71, 1024, 1024, 11, 1},
    {{"objects/toydino/toydino_base_n", "34e991b07c0958062165641544dcecfec840bb29", 427804, 699064}, 71, 1024, 1024, 11, 0},
    {{"objects/toydino/toydino_d", "2e8a0afdb8eff6a0000bed854444e3484d7bbce5", 834260, 1398120}, 71, 2048, 1024, 12, 1},
    {{"objects/toydino/toydino_n", "bb75dc3a9d3f7e78dd513ca6caed2b5cfbbdd3f4", 1102554, 1398120}, 71, 2048, 1024, 12, 0},
    {{"characters/arms/arms1p_bareglove03/textures/arms1p_bareglove03_miller_c", "72ee25ca1ecf8f202bd88bd7596a3dcd15234c23", 1870979, 2796216}, 71, 2048, 2048, 12, 1},
    {{"characters/arms/arms1p_bareglove03/textures/arms1p_bareglove03_n", "67fbde8c356a29468fd109ad8cd8f567b67ab2c0", 4444274, 5592432}, 83, 2048, 2048, 12, 0},
    {{"characters/arms/arms1p_bareglove03/textures/arms1p_bareglove03_s", "c35e066640220c127537e4b356d764ed71fe70ff", 1777341, 2796216}, 71, 2048, 2048, 12, 1},
    {{"characters/arms/arms1p_bareglove03/textures/arms1p_bareglove03_sf", "2e1db68e2699780439d218eb14d8ca4502710d7e", 29138, 174776}, 71, 512, 512, 10, 0},
    {{"characters/upperbody/us_upperbody01/texture/us_upperbody01_c", "6fe09bd00ee41849fdd04a91d0892fd628fde730", 1874925, 2796216}, 71, 2048, 2048, 12, 1},
    {{"characters/upperbody/us_upperbody01/texture/us_upperbody01_n", "9844c65333648ec7d117df54150d871caac760f6", 1864631, 2796216}, 71, 2048, 2048, 12, 0},
    {{"characters/upperbody/us_upperbody01/texture/us_upperbody01_s", "cb6b6c92c1c5aa5f501215159feaaf67faab443b", 1878452, 2796216}, 71, 2048, 2048, 12, 0},
    {{"characters/shared/clothcamo/us_marpat_desert2", "2a555e4f8e429921975e432bf2938c52b73f5173", 127598, 174776}, 71, 512, 512, 10, 1},
    {{"characters/upperbody/us_upperbody01/texture/us_upperbody01_m3", "cf59dd867c1a6077aea31f452dd579fc34de8cf9", 30784, 87408}, 77, 256, 256, 9, 0},
    {{"characters/upperbody/us_upperbody01/texture/us_upperbody01_ao", "9747d6b8df032d2e3f3f52e099ee1129f8c613fc", 24643, 43704}, 71, 256, 256, 9, 1},
};

}  // namespace cabinaddr
