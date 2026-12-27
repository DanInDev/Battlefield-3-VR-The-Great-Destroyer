#pragma once
// The trigger finger off the trigger (weapon.txt "triggerfinger"; fingerrules.h says when, fingeroff.h where to on each gun): the index of the game's own
// right hand on a gun's pistol grip, bent at each of its joints and swung sideways at its knuckle, from round the trigger to straight along the gun's
// side. Pure (handpose.h's numbers alone): the DLL draws with it (skin.cpp's three passes, each by its map; hands.cpp's left glove, that same hand mirrored),
// tools/fingerofftool.cpp fits and pictures with it, tools/fingerrulestest.cpp checks it.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>

#include "handpose.h"

namespace fingerpose {

// The index bent from where the game's own hand has it: degrees towards the palm at its knuckle, middle and last joint (negative opens), and its turn
// sideways at the knuckle (positive: towards the thumb, up along the gun), both hands alike.
struct Off {
    float bend[3] = {};
    float swing = 0.0f;
};

// The index's way off a gun's trigger: where it lies off it, and what its way there is drawn towards first and after (a curve's two control points), so
// it comes out of the guard at the gun's side and never through it (tools/fingerofftool.cpp finds them). kFirst, kAfter: a gun's not looked for.
constexpr Off kFirst{{-14.0f, -22.0f, -10.0f}, 0.0f}, kAfter{{-52.0f, -30.0f, -28.0f}, 4.0f};
struct Way {
    Off off;
    Off first = kFirst, after = kAfter;
};

// One finger of the right glove swung sideways at its knuckle, handpose::SwingFinger's mirror image (degrees: positive towards the thumb on either hand).
// palette, map and count as handpose::BendRight's.
inline void SwingRight(float palette[][12], int finger, float degrees, const int8_t* map = nullptr, size_t count = 0) {
    using namespace handpose;
    if (finger < 0 || finger > 4 || degrees == 0.0f || !std::isfinite(degrees))
        return;
    float* at[4] = {};
    const size_t entries = map ? count : static_cast<size_t>(kRightFirst + kRightBones);
    for (size_t k = 0; k < entries; ++k) {
        const int b = (map ? map[k] : static_cast<int>(k)) - kRightFirst;
        if (b >= 0 && b < kRightBones && kRightFinger[b] == finger && kRightDepth[b] >= 1)
            at[kRightDepth[b]] = palette[k];
    }
    if (!at[1])
        return;
    float palm[3], joints[5][4][3], axis[3], knuckle[3];
    PalmNormal(palm);
    palm[0] = -palm[0];  // (the right's bind space is the left's mirrored)
    RightJoints(joints);
    const float* m = at[1];
    for (int i = 0; i < 3; ++i) {
        axis[i] = m[i * 4] * palm[0] + m[i * 4 + 1] * palm[1] + m[i * 4 + 2] * palm[2];
        knuckle[i] = m[i * 4] * joints[finger][0][0] + m[i * 4 + 1] * joints[finger][0][1] + m[i * 4 + 2] * joints[finger][0][2] + m[i * 4 + 3];
    }
    const float n = std::sqrt(axis[0] * axis[0] + axis[1] * axis[1] + axis[2] * axis[2]);
    if (!(n > 1e-6f))
        return;
    const float x = axis[0] / n, y = axis[1] / n, z = axis[2] / n;
    const float a = -degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a), t = 1.0f - c;  // (mirrored: the other way about it)
    const float r[9] = {t * x * x + c, t * x * y - s * z, t * x * z + s * y, t * x * y + s * z, t * y * y + c, t * y * z - s * x, t * x * z - s * y, t * y * z + s * x, t * z * z + c};
    for (int d = 1; d <= 3; ++d) {
        if (!at[d])
            continue;
        float out[12];
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 4; ++j)
                out[i * 4 + j] = r[i * 3] * at[d][j] + r[i * 3 + 1] * at[d][4 + j] + r[i * 3 + 2] * at[d][8 + j];
            out[i * 4 + 3] += knuckle[i] - (r[i * 3] * knuckle[0] + r[i * 3 + 1] * knuckle[1] + r[i * 3 + 2] * knuckle[2]);
        }
        std::memcpy(at[d], out, sizeof(out));
    }
}

// The right glove's index bent at its joints, then swung (palette, map and count as handpose::BendRight's).
inline void RightIndex(float palette[][12], const Off& by, const int8_t* map = nullptr, size_t count = 0) {
    handpose::BendRightJoints(palette, 1, by.bend, map, count);
    SwingRight(palette, 1, by.swing, map, count);
}

// The right hand's own table alone (bones 23-44, [bone - 23]: g_gameRightGrip's layout).
inline void RightIndexTable(float right[handpose::kRightBones][12], const Off& by) {
    static constexpr int8_t kOwn[handpose::kRightBones] = {23, 24, 25, 26, 27, 28, 29, 30, 31, 32, 33, 34, 35, 36, 37, 38, 39, 40, 41, 42, 43, 44};
    RightIndex(right, by, kOwn, static_cast<size_t>(handpose::kRightBones));
}

// The left glove's index alike, on the game's right hand mirrored onto it: bent in the right's own layout, about the axes the game's own finger turns
// about, and mirrored back, so the two hands' fingers are each other's mirror image exactly. Only its index's bones change.
inline void LeftIndexTable(float left[handpose::kBones][12], const Off& by) {
    float right[handpose::kRightBones][12];
    handpose::LeftToRight(left, right);
    RightIndexTable(right, by);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == 1 && handpose::DepthOf(b) >= 1)
            handpose::Mirror(right[handpose::kRightOfLeft[b] - handpose::kRightFirst], left[b]);
}

// How far the trigger's pull curls the index past the game's own grip (degrees over its three joints: skin.cpp's kTriggerBend and hands.cpp's
// kPistolTriggerBend), and handpose::BendFurther's share of it at each joint.
constexpr float kPull = 22.0f;
constexpr float kPullShare[3] = {0.35f, 0.4f, 0.25f};

inline float Ease(float t) {
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return t * t * (3.0f - 2.0f * t);
}

// The finger on its way: share 0 round the trigger (curled on by pull, 0-1), 1 all the way off.
inline Off At(const Way& way, float share, float pull) {
    const float t = Ease(share), p = pull < 0.0f ? 0.0f : pull > 1.0f ? 1.0f : pull, u = 1.0f - t;
    const float a = 3.0f * t * u * u, b = 3.0f * t * t * u, c = t * t * t;
    Off now;
    for (int j = 0; j < 3; ++j)
        now.bend[j] = a * way.first.bend[j] + b * way.after.bend[j] + c * way.off.bend[j] + kPull * kPullShare[j] * p * u;
    now.swing = a * way.first.swing + b * way.after.swing + c * way.off.swing;
    return now;
}

}  // namespace fingerpose
