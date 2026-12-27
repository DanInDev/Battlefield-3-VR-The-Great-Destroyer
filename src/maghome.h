#pragma once
// The fingers on a fresh magazine going home by itself, for a gun whose hand changes on the way (handmag.h's Gun::homeHold and homeFingers: the train's
// M9, whose carrying hand has its index up the magazine's front, where the grip is): from the carrying fingers to the ones that bring it home, as far as
// the hold itself has gone over (Result::home), each bone about its own joint. No game calls; hands.cpp draws them, tools/trainpistoltest.cpp looks at them.

#include "handmag.h"
#include "handpose.h"

namespace maghome {

// Whether this frame's fingers are on their way over.
inline bool Goes(const handmag::Gun& gun, const handmag::Result& r) { return gun.homeFingers && r.home > 0.0f; }

// The fingers now. blend: hands.cpp's BlendAbout (a bone from one place to another by a share, about a point). The table stays after the last of it, for
// the hand easing off it (handmag::EaseFingers keeps its address).
template <typename Blend>
const float (*Fingers(const handmag::Gun& gun, const handmag::Result& r, Blend blend))[12] {
    static float s_table[2][handpose::kBones][12];
    float (*const table)[12] = s_table[r.side == 1 ? 1 : 0];
    for (int b = 0; b < handpose::kBones; ++b) {
        float pivot[3];
        handpose::Pivot(b, pivot);
        blend(gun.fingers[b], gun.homeFingers[b], r.home, pivot, table[b]);
    }
    return table;
}

}  // namespace maghome
