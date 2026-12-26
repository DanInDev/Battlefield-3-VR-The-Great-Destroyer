// The revolver's own mesh (weapons/taurus44/taurus44_3p_mesh, the game's file), read by itself, not from src/revolver.h: for each draw with the speedloader in it
// its palette and one bone a triangle, in the draw's order (every corner of every triangle hangs on one bone, all of its weight): {how many triangles on, the bone}.
// Then every draw of any other mesh of the game's 4125 with the numbers of one of LOD 2's or 3's, and its buffers' sizes. (Numbers only, nothing of a shape.)
struct MeshRun {
    int triangles, bone;
};
struct MeshDraw {
    unsigned count, start;
    int lod;
    unsigned ib, vb;
    int palette[8], bones;
    MeshRun run[12];
    int runs;
};
inline constexpr MeshDraw kMesh[] = {
    {7032, 0, 0, 34044, 173616, {3, 2, 9, 22, 8, 4, 1}, 7, {{1376, 1}, {288, 4}, {151, 8}, {56, 22}, {74, 9}, {130, 2}, {82, 3}, {80, 1}, {107, 8}}, 9},
    {8454, 8568, 0, 34044, 173616, {3, 2, 9, 22, 8, 4, 1, 7}, 8, {{1462, 1}, {50, 8}, {20, 22}, {130, 2}, {82, 3}, {468, 7}, {288, 4}, {208, 8}, {36, 22}, {74, 9}}, 10},
    {3720, 0, 1, 17004, 97696, {3, 2, 9, 8, 4, 1}, 6, {{1, 9}, {822, 1}, {60, 4}, {106, 8}, {75, 9}, {94, 2}, {62, 3}, {20, 1}}, 8},
    {4224, 4278, 1, 17004, 97696, {3, 2, 9, 8, 4, 1, 7}, 7, {{842, 1}, {42, 8}, {10, 9}, {94, 2}, {62, 3}, {168, 7}, {60, 4}, {64, 8}, {66, 9}}, 9},
    {816, 0, 2, 3264, 20496, {2, 1, 4, 8}, 4, {{2, 8}, {1, 1}, {38, 8}, {28, 4}, {94, 1}, {22, 2}, {87, 1}}, 7},
    {816, 816, 2, 3264, 20496, {2, 1, 4, 8}, 4, {{8, 8}, {182, 1}, {22, 2}, {32, 8}, {28, 4}}, 5},
    {435, 0, 3, 1740, 12192, {2, 1, 4, 8}, 4, {{27, 8}, {4, 4}, {100, 1}, {14, 2}}, 4},
    {435, 435, 3, 1740, 12192, {2, 1, 4, 8}, 4, {{4, 4}, {3, 8}, {100, 1}, {14, 2}, {24, 8}}, 5},
};
struct OtherDraw {
    const char* mesh;
    unsigned count, start, ib, vb;
};
inline constexpr OtherDraw kOthers[] = {
    {"doorluxury_01_door224_mesh", 816, 816, 3264, 11168},
    {"eqpiecedouble_main_mesh", 435, 435, 1740, 4528},
    {"fenceparc_01_mesh", 435, 0, 1740, 7376},
    {"fenceparc_01_mesh", 435, 435, 1740, 7376},
    {"me_storefronts_rightopening_01_destruction_mesh", 816, 816, 3264, 23344},
    {"me_storeprops_doubledoors_01_mesh", 816, 0, 3264, 20800},
    {"me_storeprops_doubledoors_01_mesh", 816, 816, 3264, 20800},
    {"mp7_extendedmag_1p_mesh", 816, 0, 5136, 28384},
    {"mp7_extendedmag_3p_mesh", 816, 0, 5136, 28384},
    {"parabol_01_mesh", 816, 0, 3264, 14432},
    {"parabol_01_mesh", 816, 816, 3264, 14432},
    {"pecheneg_3p_mesh", 816, 816, 3264, 24128},
    {"picnictable_01_debris_mesh", 816, 0, 3264, 15744},
    {"picnictable_01_debris_mesh", 816, 816, 3264, 15744},
    {"propanetank_mesh", 435, 0, 1740, 8640},
    {"propanetank_mesh", 435, 435, 1740, 8640},
    {"quakehouses_g_8_distant_mesh", 816, 0, 16152, 102096},
    {"ricesacks_01_mesh", 816, 0, 3264, 21920},
    {"ricesacks_01_mesh", 816, 816, 3264, 21920},
    {"sign_5mph_01_mesh", 816, 816, 3264, 13216},
    {"sign_height_01_mesh", 816, 816, 3264, 13216},
    {"sign_noentry_01_mesh", 816, 816, 3264, 13216},
    {"sign_stophand_01_mesh", 816, 816, 3264, 13216},
    {"sign_thislane_01_mesh", 816, 816, 3264, 13216},
    {"signcinema_01_mesh", 816, 0, 5184, 25280},
    {"sniperhideout_01_mesh", 435, 0, 24012, 165776},
    {"streetlight_t_01_banger_mesh", 816, 0, 3264, 13152},
    {"streetlight_t_01_banger_mesh", 816, 816, 3264, 13152},
    {"tomahawk_missile_01_mesh", 816, 0, 3264, 23104},
    {"tomahawk_missile_01_mesh", 816, 816, 3264, 23104},
    {"trafficlight_01_mesh", 816, 0, 3264, 15120},
    {"trafficlight_01_mesh", 816, 816, 3264, 15120},
    {"treeaspen_l_01_mesh", 816, 0, 3264, 32480},
    {"treeaspen_l_01_mesh", 816, 816, 3264, 32480},
    {"us_helmet07_mesh", 816, 0, 13488, 57136},
    {"warehousebd_mesh", 816, 816, 3264, 16736},
    {"washingmachine_large_01_mesh", 816, 0, 3738, 12560},
    {"watchtower_01_debris_mesh", 816, 0, 4992, 27776},
};
