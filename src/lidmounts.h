#pragma once
// What the game hangs on a belt fed gun's feed cover, by its own files (weapon.txt "lidrides", on by default): the PKP's rear sight's leaf, a mesh of its own
// (pecheneg_ironsight, 3666/0, its depth pass 3666/3666), stood in the air over the open tray with the cover up (2026-12-22), and a sight on the PKP or
// the M240 would have. Each gun's blueprint has a socket for each such part: the bone it hangs on (Wep_Extra1, the cover's) and its place there. So a part's
// bone on the gun's frame is the cover's own bone there (as the body's draw has it: the cover's vertices' way out of their bind) moved by where that bone
// stands in its bind (kCoverBind) and by the part's place on it, along the cover's axes. kCoverBind is one for the three guns (one skeleton): each one's own
// reload, recorded, turns its cover about that point to 0.01 mm. The bridge M249's ACOG, measured in the game on 2026-11-19 (m249rows::kSightMount), is within
// 0.04 mm of what this says of it.
//
// A part on one of these is turned up with the cover as what rides its bone is (lidride.h); the gun's own bones, its magazine, and what hangs on its body (a
// silencer, a light, a laser: Wep_Root) never are. With "lidrides 0" as before: the M249's cover's bone and its one mount, the PKP's cover's bone, the
// M240's none. Pure, no game: tools/lidmountstest.cpp. docs/research/pkp.md.

#include <cmath>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace lidmounts {

constexpr bool kOnByDefault = true;

struct Mount {
    const char* what;     // the parts the game hangs there (its meshes' names)
    float at[3];          // on the cover's bone, as its blueprint has it
    bool turned = false;  // a quarter turn about z: the part's x up the cover's y, its y to the cover's -x (the side rail)
};
struct Gun {
    unsigned body;        // its body's draw's indices (pkprows::kBody ...)
    const char* name;
    const Mount* mounts;
    int count;
};

// Where the cover's bone stands in its bind, off its vertices' own middle.
constexpr float kCoverBind[3] = {0.0f, 0.14631f, 0.19084f};

inline constexpr Mount kPkpMounts[] = {
    {"the rear sight's leaf", {-0.0021738f, 0.0310288f, -0.2070810f}},
    {"an ACOG, a ballistic scope or a PSO-1", {0.0f, 0.0288859f, -0.0991090f}},
    {"an EoTech", {0.0f, 0.0288859f, -0.0844488f}},
    {"an IRNV", {0.0f, 0.0288859f, -0.1211210f}},
    {"a Kobra", {0.0f, 0.0288859f, -0.1039490f}},
    {"an M145", {0.0f, 0.0288859f, -0.1147080f}},
    {"a PKA", {0.0f, 0.0288859f, -0.0876435f}},
    {"a PKA-S", {0.0f, 0.0288859f, -0.1073330f}},
    {"a PKS-07", {0.0f, 0.0288859f, -0.0895615f}},
    {"a rifle scope", {0.0f, 0.0288859f, -0.0863694f}},
    {"an RX01", {0.0f, 0.0288859f, -0.1061550f}},
    {"a sight's marks", {0.0f, 0.0288859f, 0.1149500f}},
    {"the side rail", {0.0f, 0.0288859f, -0.1009430f}, true},
};
inline constexpr Mount kM249Mounts[] = {
    {"a sight (the ACOG, the EoTech, the IRNV, the Kobra, the M145, the PKA, the PKS-07, the PSO-1, the ballistic scope)", {0.0f, 0.0173797f, -0.1146150f}},
    {"a PKA-S", {0.0f, 0.0173000f, -0.1264790f}},
    {"a rifle scope", {0.0f, 0.0173797f, -0.1160390f}},
    {"an RX01", {0.0f, 0.0173797f, -0.1339290f}},
    {"the EoTech's marks", {0.0f, 0.0159000f, -0.0020761f}},
    {"the IRNV's or the RX01's marks", {0.0f, 0.0163000f, -0.0020761f}},
    {"the Kobra's marks", {0.0f, 0.0168000f, -0.0020761f}},
    {"the PKA-S's marks", {0.0f, 0.0160000f, -0.0020761f}},
};
inline constexpr Mount kM240Mounts[] = {
    {"an ACOG", {0.0f, 0.0115920f, -0.0988383f}},
    {"a ballistic scope", {0.0f, 0.0115920f, -0.1787990f}},
    {"an EoTech", {0.0f, 0.0115920f, -0.1047640f}},
    {"an IRNV", {0.0f, 0.0115920f, -0.1264490f}},
    {"a Kobra", {0.0f, 0.0115920f, -0.1174270f}},
    {"an M145", {0.0f, 0.0115920f, -0.0995868f}},
    {"a PKA", {0.0f, 0.0115920f, -0.1104430f}},
    {"a PKA-S", {0.0f, 0.0115920f, -0.1327030f}},
    {"a PKS-07", {0.0f, 0.0115920f, -0.1007640f}},
    {"a PSO-1", {0.0f, 0.0115920f, -0.1042530f}},
    {"a rifle scope", {0.0f, 0.0115920f, -0.1426310f}},
    {"an RX01", {0.0f, 0.0115920f, -0.1250090f}},
    {"the EoTech's marks", {0.0f, 0.0100000f, 0.1969780f}},
    {"the IRNV's marks", {0.0f, 0.0100000f, 0.1872730f}},
    {"the Kobra's marks", {0.0f, 0.0100000f, 0.1962950f}},
    {"the PKA-S's marks", {0.0f, 0.0100000f, 0.1810180f}},
    {"the RX01's marks", {0.0f, 0.0100000f, 0.1887120f}},
    {"the side rail", {0.0f, 0.0113685f, -0.0878535f}, true},
};
template <int N>
constexpr Gun Of(unsigned body, const char* name, const Mount (&mounts)[N]) { return {body, name, mounts, N}; }
// Every belt fed gun with a lid the mod has.
inline constexpr Gun kGuns[] = {Of(23298, "PKP", kPkpMounts), Of(24291, "M249", kM249Mounts), Of(27588, "M240", kM240Mounts)};
inline const Gun* GunOf(unsigned body) {
    for (const Gun& g : kGuns)
        if (g.body == body)
            return &g;
    return nullptr;
}

// The PKP's leaf's own draws, colour and depth.
constexpr unsigned kLeafIndices = 3666, kLeafDepthStart = 3666;
inline bool Leaf(unsigned body, unsigned count, unsigned start) { return body == 23298 && count == kLeafIndices && (start == 0 || start == kLeafDepthStart); }

// Where a part on that mount has its bone on the gun's frame, by the cover's there.
inline void PlaceOf(const Mount& m, const float* lidOnFrame, float* out) {
    const float p[3] = {kCoverBind[0] + m.at[0], kCoverBind[1] + m.at[1], kCoverBind[2] + m.at[2]};
    for (int i = 0; i < 3; ++i) {
        const float* l = lidOnFrame + i * 4;
        out[i * 4] = m.turned ? l[1] : l[0];
        out[i * 4 + 1] = m.turned ? -l[0] : l[1];
        out[i * 4 + 2] = l[2];
        out[i * 4 + 3] = l[0] * p[0] + l[1] * p[1] + l[2] * p[2] + l[3];
    }
}
// How far a bone stands from it, m; more than any distance if it is turned otherwise (or isn't a number).
constexpr float kSamePlace = 0.0005f, kSameAxis = 0.002f, kNotTurnedSo = 1e9f;
inline float OffOf(const Mount& m, const float* lidOnFrame, const float* boneOnFrame) {
    float want[12], d = 0.0f;
    PlaceOf(m, lidOnFrame, want);
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            if (!(std::fabs(boneOnFrame[i * 4 + j] - want[i * 4 + j]) <= kSameAxis))
                return kNotTurnedSo;
        const float a = boneOnFrame[i * 4 + 3] - want[i * 4 + 3];
        d += a * a;
    }
    return std::isfinite(d) ? std::sqrt(d) : kNotTurnedSo;
}
// The mount a draw's bone is on (both on the gun's frame as the game draws them, the same moment), or none: the first whose OffOf is within kSamePlace.
// (Asked for every bone of every small draw while the cover is up: how the bone is turned is looked at once, which leaves nearly all of them out; its place
// is brought onto the cover's axes once and held against each mount's three numbers.)
inline const Mount* On(unsigned body, const float* lidOnFrame, const float* boneOnFrame) {
    const Gun* const g = GunOf(body);
    if (!g)
        return nullptr;
    bool plain = true, quarter = true;
    for (int i = 0; i < 3 && (plain || quarter); ++i) {
        const float *l = lidOnFrame + i * 4, *b = boneOnFrame + i * 4;
        if (!(std::fabs(b[2] - l[2]) <= kSameAxis))
            return nullptr;
        plain = plain && std::fabs(b[0] - l[0]) <= kSameAxis && std::fabs(b[1] - l[1]) <= kSameAxis;
        quarter = quarter && std::fabs(b[0] - l[1]) <= kSameAxis && std::fabs(b[1] + l[0]) <= kSameAxis;
    }
    if (!plain && !quarter)
        return nullptr;
    const float d[3] = {boneOnFrame[3] - lidOnFrame[3], boneOnFrame[7] - lidOnFrame[7], boneOnFrame[11] - lidOnFrame[11]};
    float at[3];
    for (int k = 0; k < 3; ++k)
        at[k] = lidOnFrame[k] * d[0] + lidOnFrame[4 + k] * d[1] + lidOnFrame[8 + k] * d[2] - kCoverBind[k];
    for (int i = 0; i < g->count; ++i) {
        const Mount& m = g->mounts[i];
        const float a = at[0] - m.at[0], b = at[1] - m.at[1], c = at[2] - m.at[2];
        if ((m.turned ? quarter : plain) && a * a + b * b + c * c <= kSamePlace * kSamePlace)
            return &m;
    }
    return nullptr;
}

// weapon.txt "lidrides 0/1". A line that isn't it: false.
inline bool Line(const char* line, bool& on) {
    const char* const at = weaponwords::WordAt(line, "lidrides");
    if (!at)
        return false;
    int v = 1;
    on = std::sscanf(at + std::strlen("lidrides"), "%d", &v) != 1 || v != 0;
    return true;
}

}  // namespace lidmounts
