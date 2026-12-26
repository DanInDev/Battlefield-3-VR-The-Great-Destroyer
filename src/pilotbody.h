#pragma once
// The pilot's own body in Going Hunting's scripted cockpit shots (the takeoff, the second dogfight's start, the way home), and an eye right at it. There the game's own arms and body are
// drawn, sitting where she sits, and the player's head needn't be where hers is: 10 cm to the side and 14 down, a look at the stick, and the near cut (6 cm) goes through her vest and her
// shoulders, grey sheets across both eyes (2026-12-23, twice of twice). In all the rest of the flight no body of hers is drawn, only her arms, on the player's hands (seathands.h).
//
// So here as well, while an eye is that near: her body on one line from shoulder to shoulder (no triangle of it has an area), her sleeves closed there, her arms and hands as the game has them.
// All five of her draws alike and for both eyes, decided once a picture at the first of them (her body's depth, which has every bone needed): the depth and the colour are the same to the bit.
// Pure; src/jethands.cpp asks it (weapon.txt "jetbody", on without a line), tools/pilotarmstest.cpp checks it on her mesh. docs/research/jet-hands.md, chapter 9.

#include <cmath>
#include <cstdint>
#include <cstring>

#include "pilotarms.h"
#include "seathands.h"

namespace pilotbody {

constexpr int kBodyDepth = 3, kHarness = 2;  // of pilotarms::kDraws

// Her outside in the bind pose (metres; x her left, y up, z ahead), read from the body's depth draw: rings, each its height, its middle's x, its half width, its back and its front, by the
// bone that carries it (the whole trunk goes with the hips' 6; 15 and 14, 30 and 29 the left and the right thigh).
struct Ring {
    uint8_t bone;
    float y, x, half, back, front;
};
inline constexpr Ring kRings[] = {
    {6, 1.595f, 0.0f, 0.095f, -0.130f, -0.018f}, {6, 1.555f, 0.0f, 0.110f, -0.135f, 0.045f}, {6, 1.510f, 0.0f, 0.170f, -0.137f, 0.097f}, {6, 1.470f, 0.0f, 0.180f, -0.165f, 0.129f},
    {6, 1.400f, 0.0f, 0.178f, -0.165f, 0.161f},  {6, 1.340f, 0.0f, 0.184f, -0.163f, 0.179f}, {6, 1.270f, 0.0f, 0.197f, -0.160f, 0.165f}, {6, 1.190f, 0.0f, 0.197f, -0.160f, 0.168f},
    {6, 1.110f, 0.0f, 0.198f, -0.156f, 0.175f},  {6, 1.030f, 0.0f, 0.214f, -0.149f, 0.138f}, {6, 0.950f, 0.0f, 0.205f, -0.150f, 0.135f}, {15, 0.880f, 0.11f, 0.095f, -0.130f, 0.120f},
    {15, 0.800f, 0.11f, 0.095f, -0.120f, 0.110f}, {14, 0.700f, 0.11f, 0.090f, -0.110f, 0.100f}, {14, 0.600f, 0.11f, 0.080f, -0.110f, 0.095f}, {30, 0.880f, -0.11f, 0.095f, -0.130f, 0.120f},
    {30, 0.800f, -0.11f, 0.095f, -0.120f, 0.110f}, {29, 0.700f, -0.11f, 0.090f, -0.110f, 0.100f}, {29, 0.600f, -0.11f, 0.080f, -0.110f, 0.095f},
};
constexpr int kRingCount = static_cast<int>(sizeof(kRings) / sizeof(kRings[0])), kTrunk = 11, kAround = 20;
// ... and the tops of her sleeves, that go with her collar's bones: the left one's, the right's their mirror (44, 117).
inline constexpr float kTops[][3] = {{0.155f, 1.500f, -0.050f}, {0.185f, 1.525f, -0.030f}, {0.200f, 1.490f, 0.020f}, {0.165f, 1.400f, 0.025f}, {0.200f, 1.460f, -0.120f}};
constexpr int kTopCount = static_cast<int>(sizeof(kTops) / sizeof(kTops[0]));

inline int EntryOf(const uint8_t* bones, int count, int bone) {
    for (int i = 0; i < count; ++i)
        if (bones[i] == bone)
            return i;
    return -1;
}

constexpr float kFar = 1e9f;
constexpr float kBeside = 0.015f;  // this far past the picture's edges a point still counts: the rings' points stand some 4 cm apart
constexpr float kBehind = -0.01f;  // ... and this far behind the eye
constexpr int kOpenRings = 2;      // the collar's two: open at the throat
constexpr float kEyes = 0.032f;    // each eye from the middle: a view stands at an eye or in the middle, so both sides of it are asked

// How far ahead of the eyes the nearest of her outside in the picture is, along the look (what the near cut goes by): metres, 0 with an eye inside her, kFar with none in the picture. palette: her
// body's depth draw's, eye and rows (right, up, back) its view's, tans half its field's.
inline float Nearest(const float* palette, const uint8_t* bones, int count, const double* eye, const float* rows, float tanX, float tanY) {
    float least = kFar;
    const auto note = [&](const float* m, float x, float y, float z) {
        const float p[3] = {x, y, z};
        float q[3], v[3];
        seathands::At(m, p, q);
        for (int i = 0; i < 3; ++i)
            q[i] -= static_cast<float>(eye[i]);
        for (int r = 0; r < 3; ++r)
            v[r] = rows[3 * r] * q[0] + rows[3 * r + 1] * q[1] + rows[3 * r + 2] * q[2];
        const float ahead = -v[2], reach = std::fmax(ahead, 0.0f);
        if (!(ahead > kBehind && ahead < least && std::fabs(v[1]) <= reach * tanY + kBeside))
            return;
        for (float along : {-kEyes, 0.0f, kEyes})
            if (std::fabs(v[0] - along) <= reach * tanX + kBeside)
                least = std::fmax(ahead, 0.0f);
    };
    for (int k = 0; k < kRingCount; ++k) {
        const Ring& g = kRings[k];
        const int e = EntryOf(bones, count, g.bone);
        if (e < 0)
            continue;
        const float* m = palette + 12 * e;
        const float mid = 0.5f * (g.back + g.front), deep = 0.5f * (g.front - g.back);
        for (int a = 0; a < kAround; ++a) {
            const float t = 6.2831853f * static_cast<float>(a) / kAround, c = std::cos(t), s = std::sin(t);
            if (k < kOpenRings && s > 0.7f)
                continue;
            // (squarer than an ellipse, as a trunk is)
            note(m, g.x + g.half * std::copysign(std::pow(std::fabs(c), 0.75f), c), g.y, mid + deep * std::copysign(std::pow(std::fabs(s), 0.75f), s));
        }
    }
    for (int side = 0; side < 2; ++side)
        if (const int e = EntryOf(bones, count, side == 0 ? 44 : 117); e >= 0)
            for (const auto& p : kTops)
                note(palette + 12 * e, side == 0 ? p[0] : -p[0], p[1], p[2]);
    // An eye inside her trunk: past the cut, nothing of it near ahead, and what is seen of it is its inside.
    if (const int e = EntryOf(bones, count, 6); e >= 0)
        for (float along : {-kEyes, kEyes}) {
            const float* m = palette + 12 * e;
            float d[3], q[3];
            for (int i = 0; i < 3; ++i)
                d[i] = static_cast<float>(eye[i]) + rows[i] * along - m[4 * i + 3];
            for (int c = 0; c < 3; ++c)
                q[c] = m[c] * d[0] + m[4 + c] * d[1] + m[8 + c] * d[2];
            for (int k = 0; k + 1 < kTrunk; ++k) {
                const Ring &hi = kRings[k], &lo = kRings[k + 1];
                if (q[1] > hi.y || q[1] < lo.y)
                    continue;
                const float s = (q[1] - lo.y) / (hi.y - lo.y), half = lo.half + (hi.half - lo.half) * s, back = lo.back + (hi.back - lo.back) * s, front = lo.front + (hi.front - lo.front) * s;
                const float x = q[0] / half, z = (q[2] - 0.5f * (front + back)) / (0.5f * (front - back));
                if (x * x + z * z < 1.0f)
                    return 0.0f;
            }
        }
    return least;
}

constexpr float kCut = 0.085f;      // nearer than this ahead of an eye she'd be cut open (the near cut 6 cm, and the rings' own coarseness)
constexpr float kClear = 0.12f;     // farther than this ...
constexpr double kClearFor = 0.4;   // ... for this long, seconds: her body again
struct State {
    bool out = false;
    double cutAt = -1.0;
    bool Step(float nearest, double now) {
        if (nearest < kCut)
            out = true;
        if (nearest < kClear)
            cutAt = now;
        else if (out && (cutAt < 0.0 || now - cutAt >= kClearFor || now < cutAt))
            out = false;
        return out;
    }
};

// Where her sleeves end then: the middle of each shoulder, as its upper arm has it (46 the left's, 119 the right's).
constexpr float kShoulder[3] = {0.175f, 1.430f, -0.045f};
struct Ends {
    float at[2][3] = {};
};
inline bool EndsOf(const float* palette, const uint8_t* bones, int count, Ends& e) {
    for (int side = 0; side < 2; ++side) {
        const int k = EntryOf(bones, count, side == 0 ? 46 : 119);
        if (k < 0)
            return false;
        const float p[3] = {side == 0 ? kShoulder[0] : -kShoulder[0], kShoulder[1], kShoulder[2]};
        seathands::At(palette + 12 * k, p, e.at[side]);
        if (!seathands::Finite(e.at[side], 3))
            return false;
    }
    return true;
}
constexpr float kChestSide = 0.15f;  // where the chest's bone holds a sleeve's inner edge, to either side: on its shoulder's end exactly
// A draw's palette with her body so: the collar's bones on their shoulder's end, the body's on the line between the two ends. Returns how many entries were changed.
inline int Fold(const Ends& e, const uint8_t* bones, int count, float* palette) {
    int changed = 0;
    for (int k = 0; k < count; ++k) {
        float* m = palette + 12 * k;
        const seathands::Part part = seathands::PartOf(bones[k]);
        if (bones[k] == 44 || bones[k] == 117) {
            seathands::Collapse(m, e.at[bones[k] == 44 ? 0 : 1]);
        } else if (part.kind == seathands::Kind::kBody) {
            for (int r = 0; r < 3; ++r) {
                m[4 * r] = (e.at[0][r] - e.at[1][r]) / (2.0f * kChestSide);
                m[4 * r + 1] = m[4 * r + 2] = 0.0f;
                m[4 * r + 3] = 0.5f * (e.at[0][r] + e.at[1][r]);
            }
        } else {
            continue;
        }
        ++changed;
    }
    return changed;
}

}  // namespace pilotbody
