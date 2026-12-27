#pragma once
// The toy dinosaur in either hand (docs/research/loosegrab.md): its place on the hand's palm bone (the right's 32, the left's 1: the mesh into the hand's bind
// space, as chargerows.h's kHold) and the fingers on it (the left glove's layout), by its stand: the index under it, the thumb on its rim, the others curled
// below, the dinosaur upright over the hand, its head turned to him. (Held over its back, as it was till 2026-12-24, the fist hid all of it but the stand's
// black underside.) Fitted and measured on the game's own meshes by tools/toyfit.cpp. Deepest anything is in the toy or in another finger, by its own --check,
// 0.5 mm steps: the right's 0.78 mm (the Marines' gloves) and 1.10 (Dima's), the left's 0.85 and 1.03; thumb and index on it in each.

#include "handpose.h"

namespace toyrows {

enum Skin { kMarines, kDima, kSkins };

inline constexpr float kHold[2][12] = {
    {-0.434901f, -0.678796f, -0.591689f, 0.452275f, -0.611642f, 0.704924f, -0.359134f, 1.072885f, 0.660875f, 0.205714f, -0.721752f, 0.263333f},
    {-0.366176f, 0.758889f, 0.538519f, -0.455684f, 0.729134f, 0.593559f, -0.340664f, 1.062419f, -0.578169f, 0.267909f, -0.770679f, 0.265123f},
};
inline constexpr handpose::JointPose kFingers[2][kSkins] = {
    {
        {{{36.7f, 52.7f, 33.5f}, {68.9f, 51.3f, 28.8f}, {53.1f, 57.8f, 38.9f}, {69.3f, 67.2f, 44.3f}}, {1.4f, 10.2f, -4.4f, -10.8f}, -9.4f, 45.3f, 0.6f, 13.1f, 13.0f, 16.2f},
        {{{37.9f, 54.1f, 29.2f}, {72.3f, 65.2f, 38.8f}, {50.3f, 65.4f, 43.4f}, {71.5f, 74.7f, 46.8f}}, {5.2f, 2.1f, -8.8f, -21.7f}, 17.2f, 44.8f, 12.6f, 9.6f, 16.8f, 10.2f},
    },
    {
        {{{28.2f, 50.3f, 30.8f}, {63.9f, 40.0f, 29.4f}, {54.2f, 57.5f, 38.8f}, {60.1f, 66.3f, 43.9f}}, {-0.7f, 4.6f, -4.3f, -12.7f}, -8.8f, 34.0f, 0.5f, 4.4f, 18.8f, -0.2f},
        {{{27.4f, 52.4f, 33.1f}, {61.7f, 73.3f, 43.1f}, {65.2f, 66.5f, 43.8f}, {61.7f, 67.3f, 45.1f}}, {0.8f, 10.4f, -5.9f, -20.0f}, 0.2f, 41.0f, 13.7f, 3.1f, 19.4f, 14.7f},
    },
};

}  // namespace toyrows
