// The player's own hand on a held gun's front grip, fitted clear of the gun, a row a gun (skin.cpp's FittedFront; weapon.txt "fronthold"). The gloves on a gun
// are the game's own hands as they rest on it: its left hand's fingers and thumb are 5 to 23 mm in every gun there (measured by the skins themselves against
// the guns' triangles, 2026-12-16), which the flat game never shows (that side of the gun is away from its camera) and a headset does: the AK-74M's rail cut
// through the fingers, the M1014's fingertips ended inside its handguard. So the left hand there is a table of its own: the 870's, fitted over its fore-end's
// whole stroke (magposes/r870_front.h), put under the other guns' handguards and its fingers wrapped anew round each; the MP7's folding grip and the P90's
// thumbhole from the game's own hold of them, moved out of the gun. The right hand there is its mirror about the gun's middle. Nothing deeper than the glove's
// 1.5 mm on any of the four real hands (the Marines' gloves and Dima's hands, left and right), as fitted and with the fingers opened for a light grip
// (handpose::FittedBend).
// The gun is held where the hand is: its hold point with the table on is the fitted hand's own middle (leftPalm), 1 to 5 cm from where the game's palm rests.
// Pure, no game: tools/frontholdtest.cpp.

#pragma once

#include <cstddef>
#include <iterator>

#include "handpose.h"
#include "r870rows.h"  // (the 870's, kR870FrontHold and kR870FrontFingers, come with its own header)

// The others' fitted hands, included here as the street guns' are in theirs.
namespace magposes {
#include "magposes/aek971_front.h"
#include "magposes/ak74_front.h"
#include "magposes/aks74u_front.h"
#include "magposes/asval_front.h"
#include "magposes/f2000_front.h"
#include "magposes/g36c_front.h"
#include "magposes/m1014_front.h"
#include "magposes/m320_front.h"
#include "magposes/mp7_front.h"
#include "magposes/p90_front.h"
#include "magposes/pkp_front.h"
#include "magposes/sg553_front.h"
#include "magposes/ump45_front.h"
}  // namespace magposes

namespace fronthold {

// weapon.txt "fronthold" with no line: on since 2026-12-23, played by the owner since 2026-12-17 (the 870's goes by its own word, "pump870": r870rows::kFrontHoldFitted).
inline constexpr bool kOnByDefault = true;

struct Fitted {
    const char* gun;                // for the log
    unsigned gunBody;               // the gun's colour draw's index count (skin.cpp's HeldKind::bodyIndices)
    const float* hold;              // the gun's frame in the left glove's bind space (3x4)
    const float (*fingers)[12];     // each left glove bone, bind space -> glove space (handpose::kBones)
    float opens;                    // how far a light grip opens its fingers (handpose::FittedBend): 1 all of it, less where an opened one would go into the gun
    float leftPalm[3];              // the hand's middle on the gun's frame (m): where the player's own hand holds it
};

namespace detail {
// The left glove's middle in its bind space (skin.cpp's kLeftPalm).
inline constexpr float kMiddle[3] = {0.537f, 1.098f, 0.207f};
constexpr Fitted Row(const char* gun, unsigned gunBody, const float (&hold)[12], const float (&fingers)[handpose::kBones][12], float opens = 1.0f) {
    Fitted f{gun, gunBody, hold, fingers, opens, {}};
    for (int i = 0; i < 3; ++i)  // (the hold's a turn and a move: its inverse at the middle)
        f.leftPalm[i] = hold[i] * (kMiddle[0] - hold[3]) + hold[4 + i] * (kMiddle[1] - hold[7]) + hold[8 + i] * (kMiddle[2] - hold[11]);
    return f;
}
}  // namespace detail

// The 870's: on its slide, by "pump870". Its hold point stays its row's (the game's palm, 8.6 mm from this one's: its pump goes by it).
inline constexpr Fitted kR870 = detail::Row("870 MCS", r870rows::kBody, magposes::kR870FrontHold, magposes::kR870FrontFingers);

inline constexpr Fitted kFitted[] = {
    detail::Row("AS Val", 15012, magposes::kAsValFrontHold, magposes::kAsValFrontFingers),
    detail::Row("AKS-74u", 17991, magposes::kAks74uFrontHold, magposes::kAks74uFrontFingers),
    detail::Row("AK-74M", 21723, magposes::kAk74FrontHold, magposes::kAk74FrontFingers),  // (with no foregrip on it: skin.cpp's HeldForegrip)
    detail::Row("AEK-971", 21585, magposes::kAek971FrontHold, magposes::kAek971FrontFingers),
    detail::Row("MP7", 24186, magposes::kMp7FrontHold, magposes::kMp7FrontFingers, 0.0f),  // (its folding grip, unfolded as the game has it)
    detail::Row("UMP-45", 19314, magposes::kUmp45FrontHold, magposes::kUmp45FrontFingers, 0.0f),
    detail::Row("P90", 16398, magposes::kP90FrontHold, magposes::kP90FrontFingers, 0.0f),  // (the index in the notch before its thumbhole, the thumb through it)
    detail::Row("G36C", 21105, magposes::kG36cFrontHold, magposes::kG36cFrontFingers, 0.0f),  // (with no foregrip on it; the thumb behind its side rail)
    detail::Row("SG 553", 17937, magposes::kSg553FrontHold, magposes::kSg553FrontFingers),  // (with no foregrip on it)
    detail::Row("F2000", 18720, magposes::kF2000FrontHold, magposes::kF2000FrontFingers),
    detail::Row("PKP", 23298, magposes::kPkpFrontHold, magposes::kPkpFrontFingers),
    detail::Row("M1014", 13377, magposes::kM1014FrontHold, magposes::kM1014FrontFingers),
    detail::Row("M320", 12450, magposes::kM320FrontHold, magposes::kM320FrontFingers),  // (the standalone's upright front grip)
};

// Its row on a gun (nullptr: none, the 870's too).
constexpr const Fitted* On(unsigned gunBody) {
    for (const Fitted& f : kFitted)
        if (f.gunBody == gunBody)
            return &f;
    return nullptr;
}

constexpr bool RowsFit() {
    for (size_t i = 0; i < std::size(kFitted); ++i) {
        if (kFitted[i].gunBody == kR870.gunBody)
            return false;
        for (size_t j = i + 1; j < std::size(kFitted); ++j)
            if (kFitted[j].gunBody == kFitted[i].gunBody)
                return false;
    }
    return true;
}
static_assert(RowsFit(), "one front hand a gun, the 870's by its own word");

}  // namespace fronthold
