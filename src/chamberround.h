#pragma once
// The chamber check (weapon.txt "chambercheck 1"; the owner's list, mechanic 16: the handle eased back a little shows the round in the chamber, and lets
// it go forward again without throwing it out). Pure, header only (tools/gundetailtest.cpp); gundetail.cpp steps it once a frame with the handle as
// hands.cpp has it, skin.cpp draws the round.
//
// Eased back, nothing in the counts changes by this word (drawn all the way to its end, a loaded gun's handle throws the round out: leverfeel.h,
// "racklive"). What it adds is something to SEE: the handle past kShowFrom, a cartridge in the port, drawn back with it and gone home with it. None if
// the chamber is empty: the handle back on a gun run dry shows none.
//
// The cartridge is the gun's own: the two rounds at its magazine's top are a draw of their own ("rounds"), and each is one run of its indices, in the
// colour pass and in the depth pass. The upper one's run alone, its bone put in the port, is one cartridge with the gun's own material. Its middle in
// that bone's space and its runs are from the game's meshes (build\mesh_*, 2026-12-21). A gun with no such draw (the G3A3, the P90, the belts), or whose
// draw has its cartridges in one piece (the UMP-45, the MP7, the Saiga 12K, the M9), has no row; its check is only a line in the log.
//
// The same cartridge is the one the handle throws out (leverfeel.h).
//
// Where it lies: on the bore's line, which is the middle of the barrel's front end in each gun's mesh (2026-12-22), 33 mm in front of the port's middle.
// Not every gun's port is a hole: on eight of the fifteen the game's mesh has the shut bolt or the cover modelled across it, part of the body, and a round
// on the bore is hidden from the right and from above with the handle back, all of it or all but a sliver (rays through the depth pass's triangles). Those rows say open = false and
// draw none: a round moved out to where it would be seen would lie on the outside of a shut bolt. "chamberplace" moves the round, and shows it on those too.

#include <cmath>
#include <cstring>

namespace chamberround {

constexpr bool kOnByDefault = false;   // off till its place has been looked at on each gun
constexpr float kShowFrom = 0.005f;    // the handle back this far (m): the round's shown
constexpr float kHome = 0.002f;        // ... and home again at this
constexpr float kMostBack = 0.045f;    // the round goes no further back than this: its nose stays in the port, never through the receiver's back

struct Row {
    const char* shape;       // the gun's (skin.cpp's HeldKind::shape; "m416")
    float middle[3];         // the upper cartridge's middle, in its bone's space (its nose along +z)
    unsigned roundsStart, roundsCount;  // the colour pass's draw of the two rounds
    unsigned first, count;   // ... the upper one's indices in it
    int bone;                // ... on this bone
    unsigned depthStart, depthCount;    // the depth pass's draw of the gun
    unsigned depthFirst;     // ... the same cartridge's indices in it (as many)
    int depthBone;           // ... on this bone
    float port[3];           // the port on the gun's frame (x left, y up, z forward), as skin.cpp's kinds have it
    float place[3];          // the round's middle from the port's, the handle home
    bool open = true;        // the port a hole in the mesh: a round on the bore is seen through it
};
// The port, and from it the round's place: x and y its middle on the gun's frame (the bore's line), z that far in front of the port's middle.
#define BF3VR_PORT_AND_BORE(portX, portY, portZ, x, y, ahead) {portX, portY, portZ}, {(x) - (portX), (y) - (portY), ahead}
inline constexpr Row kRows[] = {
    {"m416", {-0.0032f, -0.1331f, 0.1067f}, 12768, 312, 126, 186, 0, 13080, 13080, 3411, 5, BF3VR_PORT_AND_BORE(-0.017f, 0.043f, 0.41f, 0.0f, 0.0418f, 0.033f)},
    {"m16a4", {-0.0033f, -0.0988f, 0.1128f}, 0, 312, 126, 186, 0, 18675, 18675, 13473, 1, BF3VR_PORT_AND_BORE(-0.018f, 0.02f, 0.43f, 0.0f, 0.0283f, 0.033f), false},
    {"m4a1", {-0.0033f, -0.0988f, 0.1128f}, 0, 312, 126, 186, 0, 22506, 22506, 17694, 4, BF3VR_PORT_AND_BORE(-0.018f, 0.02f, 0.43f, 0.0f, 0.0267f, 0.033f), false},
    {"mk11", {-0.0031f, -0.0967f, 0.0641f}, 1902, 312, 126, 186, 0, 14670, 14670, 11340, 2, BF3VR_PORT_AND_BORE(-0.020f, 0.023f, 0.446f, -0.0009f, 0.0256f, 0.033f)},
    {"an94", {-0.0033f, -0.1302f, 0.1073f}, 16278, 312, 126, 186, 0, 16590, 16590, 354, 6, BF3VR_PORT_AND_BORE(-0.017f, 0.06f, 0.33f, 0.0f, 0.0320f, 0.033f), false},
    {"ak74", {-0.0032f, -0.1373f, 0.1364f}, 21723, 312, 126, 186, 0, 22995, 22995, 8826, 4, BF3VR_PORT_AND_BORE(-0.017f, 0.045f, 0.40f, 0.0f, 0.0225f, 0.033f), false},
    {"aks74u", {-0.0040f, -0.1356f, 0.1145f}, 18957, 312, 126, 186, 0, 19269, 19269, 4446, 4, BF3VR_PORT_AND_BORE(-0.014f, 0.039f, 0.411f, 0.0f, 0.0177f, 0.045f)},
    {"rpk", {-0.0032f, -0.1315f, 0.1077f}, 24492, 312, 126, 186, 0, 24840, 24840, 168, 4, BF3VR_PORT_AND_BORE(-0.015f, 0.05f, 0.30f, 0.0f, 0.0330f, 0.033f), false},
    // (Its upper one's run comes first.)
    {"aek971", {-0.0032f, -0.0929f, 0.1058f}, 21615, 318, 0, 192, 0, 21933, 21933, 3, 5, BF3VR_PORT_AND_BORE(-0.017f, 0.05f, 0.36f, 0.0f, 0.0335f, 0.033f), false},
    // (Its port and the SCAR-H's are narrow: 4 mm out of the bore's line, toward the port, is where the round is seen.)
    {"kh2002", {-0.0024f, -0.1365f, 0.1309f}, 15237, 312, 126, 186, 0, 15549, 15549, 234, 4, BF3VR_PORT_AND_BORE(-0.027f, 0.012f, 0.15f, -0.004f, 0.0045f, 0.033f)},
    {"asval", {-0.0033f, -0.0915f, 0.0715f}, 15012, 312, 126, 186, 0, 15450, 15450, 2046, 4, BF3VR_PORT_AND_BORE(-0.008f, 0.028f, 0.40f, 0.0f, 0.0240f, 0.033f)},
    {"scarh", {-0.0033f, -0.1193f, 0.1057f}, 15030, 312, 126, 186, 0, 15342, 15342, 1266, 4, BF3VR_PORT_AND_BORE(-0.0175f, 0.0283f, 0.4445f, -0.004f, 0.0263f, 0.045f)},
    {"sg553", {-0.0055f, -0.0880f, 0.0901f}, 17937, 312, 126, 186, 0, 18249, 18249, 2577, 4, BF3VR_PORT_AND_BORE(-0.0151f, 0.0289f, 0.4712f, -0.0024f, 0.0024f, 0.033f), false},
    {"g36c", {-0.0032f, -0.0975f, 0.0802f}, 21213, 312, 126, 186, 0, 21525, 21525, 294, 5, BF3VR_PORT_AND_BORE(-0.0127f, 0.0256f, 0.4105f, 0.0001f, 0.0320f, 0.033f)},
    {"f2000", {-0.0040f, -0.1226f, 0.1039f}, 18720, 312, 126, 186, 0, 19032, 19032, 126, 5, BF3VR_PORT_AND_BORE(-0.010f, 0.055f, 0.560f, 0.0f, 0.0391f, 0.033f), false},
};
#undef BF3VR_PORT_AND_BORE

inline const Row* Of(const char* shape) {
    if (shape)
        for (const Row& r : kRows)
            if (std::strcmp(r.shape, shape) == 0)
                return &r;
    return nullptr;
}

// This draw of the gun's (its count and start), if it has the cartridge in it: which indices, on which bone. count 0: it hasn't.
struct Part {
    unsigned start = 0, count = 0;
    int bone = 0;
};
constexpr Part PartOf(const Row& r, unsigned count, unsigned start) {
    if (count == r.roundsCount && start == r.roundsStart)
        return {r.roundsStart + r.first, r.count, r.bone};
    if (count == r.depthCount && start == r.depthStart)
        return {r.depthStart + r.depthFirst, r.count, r.depthBone};
    return {};
}

// Drawn on this gun: its port is a hole, or the test's own offset asks for it.
constexpr bool Seen(const Row& r, const float* moved) {
    return r.open || (moved && (moved[0] != 0.0f || moved[1] != 0.0f || moved[2] != 0.0f));
}

// The cartridge's bone: gun the gun's frame as drawn (three rows, rotation | translation), back how far the bolt has it, moved the test's own offset.
inline void Bone(const Row& r, const float* gun, float back, const float* moved, float* out) {
    const float b = std::fmin(std::fmax(back, 0.0f), kMostBack);
    float at[3];
    for (int i = 0; i < 3; ++i)
        at[i] = r.port[i] + r.place[i] - r.middle[i] + (moved ? moved[i] : 0.0f);
    at[2] -= b;
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = gun[i * 4 + j];
        out[i * 4 + 3] = gun[i * 4] * at[0] + gun[i * 4 + 1] * at[1] + gun[i * 4 + 2] * at[2] + gun[i * 4 + 3];
    }
}

// A round in the chamber, by the mod's count: the one the gun keeps with its magazine out counts, and a gun run dry (its handle not drawn since, or its
// bolt locked back) has none.
inline bool Chambered(int loaded, bool dry) {
    return loaded >= 1 && !dry;
}

struct Ease {
    bool open = false;  // the handle off its rest
    bool was = false;   // ... a round in the chamber as it left it
    float most = 0.0f;  // ... the furthest it has been
};
struct Eased {
    bool shown = false;  // a round to draw
    float back = 0.0f;   // ... this far back
    bool let = false;    // the handle home again this frame, never far enough to charge the gun: a check
    bool was = false;    // ... with a round there
    float most = 0.0f;   // ... drawn this far
};
inline Eased Step(Ease& s, float back, float toCharge, bool chambered, bool on) {
    Eased e;
    if (!on) {
        s = Ease{};
        return e;
    }
    if (!s.open && back >= kShowFrom) {
        s.open = true;
        s.was = chambered;
        s.most = 0.0f;
    }
    if (!s.open)
        return e;
    s.most = std::fmax(s.most, back);
    e.shown = chambered && back > kHome;
    e.back = back;
    if (back <= kHome) {
        e.let = s.most < toCharge;
        e.was = s.was;
        e.most = s.most;
        s = Ease{};
    }
    return e;
}

}  // namespace chamberround
