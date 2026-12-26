#pragma once
// The claymore in either hand (docs/research/charges.md): its place on the hand's palm bone (the right's 32, the left's 1: the mesh into the hand's bind
// space, as grenaderows.h's kHold) and the fingers on it (the left glove's layout, as grenaderows.h's kFingers), fitted and measured on the game's own meshes
// by tools/chargefit.cpp: held by its end, the fingers across its front and the thumb across its back, its front away from the player.

#include "handpose.h"

namespace chargerows {

enum Skin { kMarines, kDima, kSkins };

// Whether each charge has a hold (chargerules.h Item): one that hasn't is never taken in a hand, and the game's own way stays for it. Both have the game's
// own (chargeposes.h); the rows here are the claymore's fitted before that, weapon.txt "chargehold fit".
inline constexpr bool kFitted[2] = {true, true};

// Measured (chargefit --fit, 2026-12-21; 0.5 mm steps): the deepest anything is in the claymore or in another finger 1.0 mm (the Marines' left), 1.2 (Dima's left),
// 0.9 (the Marines' right), 1.0 (Dima's right); all five fingers' last parts on it in each.
inline constexpr float kHold[2][12] = {
    {0.784203f, -0.518668f, 0.340601f, 0.461199f, 0.562975f, 0.363904f, -0.742046f, 0.988677f, 0.260929f, 0.773665f, 0.577372f, 0.188352f},
    {0.798910f, 0.554355f, -0.233309f, -0.453820f, -0.444729f, 0.283322f, -0.849674f, 1.002592f, -0.404919f, 0.782572f, 0.472887f, 0.177131f},
};
inline constexpr handpose::JointPose kFingers[2][kSkins] = {
    {
        {{{26.2f, 40.7f, 26.9f}, {39.8f, 40.2f, 10.5f}, {34.0f, 49.7f, 9.0f}, {20.9f, 35.1f, 12.0f}}, {12.7f, -0.1f, -3.2f, -15.2f}, -2.1f, 11.7f, 7.3f, 1.7f, 13.2f, 12.2f},
        {{{27.0f, 40.0f, 23.0f}, {38.4f, 48.5f, 0.3f}, {31.3f, 54.8f, 7.0f}, {16.9f, 34.6f, 12.2f}}, {18.4f, 4.9f, -1.2f, -24.3f}, 6.3f, 12.2f, 16.3f, 7.5f, 13.5f, 11.2f},
    },
    {
        {{{33.6f, 30.5f, 24.5f}, {45.8f, 36.7f, 16.5f}, {44.1f, 41.3f, 11.5f}, {22.3f, 44.5f, 12.7f}}, {14.8f, 0.0f, -5.9f, -10.8f}, 4.9f, 4.7f, 3.7f, 9.9f, 10.6f, 12.2f},
        {{{42.2f, 33.7f, 20.8f}, {41.6f, 50.5f, 1.7f}, {40.0f, 44.3f, 23.0f}, {17.9f, 45.3f, 23.5f}}, {8.0f, -5.1f, -13.9f, -20.0f}, 0.8f, 15.0f, -11.9f, 2.2f, 19.1f, 9.5f},
    },
};

}  // namespace chargerows
