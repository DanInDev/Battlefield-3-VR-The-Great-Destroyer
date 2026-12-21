#pragma once

// The multiplayer's knife (Weapons/XP2_Knife_RazorBlade, itemrows.h's 4182 from 1920) in the right hand as the game holds it, the fingers on its
// handle (#119, the owner 2026-12-21: "it sticks through your fingers like a claw"). Before, its handle lay along the controller's ray through a fist
// closed round nothing (itemrows::KnifeInHand), so it crossed the fingers.
//
// Measured on our server, 2026-12-21 (weapon.txt "knifehand 0", "itemgrip 4182 1920", "allrec 5": build\survey\Razor_idle.bin, 359 idle frames): the
// game holds it with the campaign knife's own animation: on the palm its rest is kniferows::kHold's within 0.07 mm, its fingers kHoldHand's. So the
// hold is that row's, the one the owner approved in the campaign ("the placement looks good"): the blade out past the little finger. Only the handle
// differs, so the fingers are closed on this knife's own mesh (weapon.txt "dump 4182 1920": build\razor) by the same tool: knifegrip --razor.

#include <cstring>

#include "handpose.h"
#include "knifehand.h"
#include "kniferows.h"

namespace razorhold {

// (Its depth pass, 5802 from 6102, draws the knife and its tags; its dog tags 1620 from 0, their chain 300 from 1620.)
inline constexpr kniferows::Mesh kMesh = {"weapons/xp2_knife_razorblade", "razor", 4182, 1920, 1198, 5802, 6102, 0,
                                          {-0.0235f, -0.260f, -0.0135f}, {0.0235f, 0.085f, 0.0135f}, true, 0, 0.0f, {0.0f, 0.0f}, {0.0f, 0.0f}};

inline constexpr kniferows::Grip kGrip = {
    {{0.00f, -8.75f, 60.00f}, {-4.75f, 1.25f, 28.75f}, {0.25f, 7.50f, -13.75f}, {1.00f, 12.50f, -8.75f}, {-5.00f, -4.25f, 59.75f}},
    {{-2.8f, 0.2f, 3.5f}, {-11.4f, -3.2f, 2.2f}, {-9.1f, 1.4f, 3.1f}, {-9.8f, 2.3f, 5.0f}, {-10.2f, -2.5f, 10.0f}},
    {{-2.8f, 1.4f, 0.4f}, {-9.3f, -0.9f, -0.1f}, {-9.2f, -0.5f, -0.0f}, {-10.3f, -0.7f, -0.0f}, {-10.2f, -1.0f, -0.0f}},
    "tools/knifegrip.cpp --razor, 2026-12-21: the right glove's dump, this knife's dump, the game's idle hold recorded on our server"};

// The right hand on it, each of the gloves' bones 23-44 on the palm (HandTargets::rightFingers): the game's idle hand closed by kGrip.
inline void Hand(float out[knifehand::kBones][12]) {
    float palette[handpose::kRightFirst + handpose::kRightBones][12] = {};
    std::memcpy(palette[handpose::kRightFirst], kniferows::kHoldHand, sizeof(kniferows::kHoldHand));
    for (int f = 0; f < 5; ++f)
        handpose::BendRightJoints(palette, f, kGrip.bend[f]);
    std::memcpy(out, palette[handpose::kRightFirst], sizeof(kniferows::kHoldHand));
}

// The knife's frame for a right glove at glove (the gloves' bind space into the view's).
inline void Place(const float* glove, float* out) {
    knifehand::Compose(glove, kniferows::kHold.rel, out);
}

}  // namespace razorhold
