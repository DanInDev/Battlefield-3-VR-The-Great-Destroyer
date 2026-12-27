#pragma once
// The brass of the M40A5's bolt worked by hand (bolt40.h): the fired case drawn out of the chamber on the bolt's face and thrown out of the port at its stop, a
// live round in its place where one is chambered or on its way in, and the magazine's next round under the bolt. All of it is in the gun's own mesh: its rounds'
// draw and its depth pass have an empty case on a bone of its own (the one the game's cycle throws) and, on the magazine's rounds' bone, the top round.
// Pure, header only: src/hands.cpp says what there is, src/boltdraw.h draws it (skin.cpp). tools/bolt40test.cpp holds the runs to the mesh.

#include <cmath>
#include <cstring>

#include "bolt40.h"
#include "leverfeel.h"
#include "loose.h"

namespace boltbrass {

enum Brass : int { kNone = 0, kCase, kLive };
constexpr int kLooseFirst = 150;  // loose's kinds: the case, the live round (past leverfeel.h's rounds)
constexpr bool Is(int kind) { return kind == kLooseFirst + kCase || kind == kLooseFirst + kLive; }

struct Run {
    unsigned first, count;
};
struct Part {
    Run run[2];         // its indices from the draw's start (count 0: none)
    int bone;           // on this bone of the draw's
    float base[3];      // its base's middle in that bone's space, its mouth or its nose along +z
};
inline constexpr unsigned kColourCount = 552, kColourStart = 14127, kDepthCount = 16011, kDepthStart = 16011;
inline constexpr Part kColour[2] = {{{{0, 210}, {492, 30}}, 1, {0.0f, 0.1135f, -0.0022f}}, {{{336, 156}, {522, 30}}, 0, {-0.0021f, -0.1325f, 0.0711f}}};
inline constexpr Part kDepth[2] = {{{{7203, 240}, {0, 0}}, 5, {0.0f, 0.1135f, -0.0022f}}, {{{1833, 186}, {0, 0}}, 4, {-0.0021f, -0.1325f, 0.0711f}}};
// That case's bone at rest on the gun: the case under the bolt, where the magazine's next round waits. (The game's own cycle throws it from there.)
inline constexpr float kNextRest[3] = {0.00018f, -0.09464f, 0.45755f};

inline const Part* PartOf(int brass, unsigned count, unsigned start) {
    if (brass != kCase && brass != kLive)
        return nullptr;
    if (count == kColourCount && start == kColourStart)
        return &kColour[brass - 1];
    return count == kDepthCount && start == kDepthStart ? &kDepth[brass - 1] : nullptr;
}
// The next round's bone in this draw, -1 none.
inline int NextBone(unsigned count, unsigned start) {
    const Part* p = PartOf(kCase, count, start);
    return p ? p->bone : -1;
}

// Where its base's middle is on the gun with the bolt this far back: on the bolt's face, in the bore's line.
inline constexpr float kFace = 0.5312f, kBore[2] = {0.0f, 0.0427f};
inline void OnFace(float back, float* out) {
    const float at[3] = {kBore[0], kBore[1], kFace - back};
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = j == 3 ? at[i] : i == j ? 1.0f : 0.0f;
}
// Its speed out of the port on the gun (m/s): to the gun's right, up, a little back, a hand's draw's (leverfeel.h's ThrownAt).
inline constexpr float kThrown[3] = {-1.5f, 0.9f, -0.3f};

// What's drawn on the bolt's face: nothing while it's home.
inline int OnBolt(const turnbolt::Result& now) {
    if (now.back <= 0.0f)
        return kNone;
    if (now.chamber == turnbolt::Chamber::kFired)
        return kCase;
    return now.chamber == turnbolt::Chamber::kLive || now.roundUp ? kLive : kNone;
}

inline const loose::Spec* SpecOf(int brass) {
    static const loose::Spec s_live = leverfeel::RoundSpec("scarh");  // (a 7.62x51, live)
    return brass == kLive ? &s_live : brass == kCase ? loose::SpecFor("762") : nullptr;
}

}  // namespace boltbrass
