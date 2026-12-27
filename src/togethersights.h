// The multiplayer's sights in together mode, beside the campaign's table (skin.cpp's kHeldSights): which lens a sight has there and where its mark lies.
// Engine-free (tools/togethersightstest.cpp). The campaign asks none of this: its sights stay as the original has them.
//
//   - The RX01 (the Reflex). Unzoomed the game draws no dot, and the campaign's rows refuse the mod's own on every gun whose zoomed eye isn't measured, so on
//     our server no gun with a Reflex had anything to aim by (the weapon run, 2026-12-20: 0 of 26 guns). A real reflex sight's dot is its own, the same on any
//     gun: a collimated point on the sight's line, as wide as its maker made it. So one dot for every gun: the G3A3's, the one measured (rx01.h).
//   - The IRNV: a night sight. Zoomed on our server's M16A4 (2026-12-24) the game draws a red dot (60/0, constant 1 0 0) over a green picture: the
//     Reflex's dot, and the picture through its glass amplified and green (gunshaders.h's night view).
//   - The ballistic scope (the menu's 10x and 12x: the game zooms both to FOV 5.8): on any gun, its reticle baked from the zoomed eye measured on the SVD and
//     the M40A5 (togethermarks.h). In the campaign only the M98B carries it, refused there till measured on that gun.
//   - Every sight's mark on the line the bullets fly (the gun's sights' line, HeldKind::up), not along the gun's z: on the AKS-74u the two part by 0.42
//     degrees, 37 cm at 50 m.
#pragma once

#include "rx01.h"
#include "scopemarks.h"
#include "togethermarks.h"

namespace togethersights {

enum class Sight { kOther, kRx01, kBallistic, kIrnv };

// The IRNV (weapons/accessories/irnv/irnv_1p_mesh, 2026-12-24): its body, depth pass and glass (count, start); its glass a flat disc of 8 at z -0.0828, 12.4 mm
// round (-0.0004 0.0390) in its bone; the game zooms it to FOV 40, the irons' own: power 1.
inline constexpr unsigned kIrnvBody[2] = {6441, 24}, kIrnvDepth[2] = {6441, 6465}, kIrnvGlass[2] = {24, 0};
inline constexpr float kIrnvEyepiece[3] = {-0.0004f, 0.0390f, -0.0828f};
inline constexpr float kIrnvRadius = 0.0124f;

// The dot every Reflex and IRNV has: the RX01's as measured on the G3A3 (rx01::kOnGuns' first row), baked on its line.
static_assert(rx01::kOnGuns[0].known == rx01::Known::kMeasured && rx01::kColourMeasured);
inline constexpr const scopemarks::Marks* kDot = &rx01::kMarks[0];

// Its marks in together mode, on any gun; nullptr: its row's own, as in the campaign.
constexpr const scopemarks::Marks* Marks(Sight s) {
    return s == Sight::kRx01 || s == Sight::kIrnv ? kDot : s == Sight::kBallistic ? &togethermarks::kBallistic : nullptr;
}
// Its picture amplified and green.
constexpr bool Night(Sight s) {
    return s == Sight::kIrnv;
}

}  // namespace togethersights
