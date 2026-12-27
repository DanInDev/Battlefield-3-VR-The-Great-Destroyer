#pragma once
// The solid world's fan of rays (ground.cpp's AskFan): what it does with its time and its faults. Pure, header only; tools/solidtest.cpp has its rows.

#include "ground.h"

namespace fanrules {

// A fan's casts have kFanMicros on the game's thread at most: what's left of it then is lost. Cast in the asker's order each time, that was always the same
// rays, the last asked for: the right hand's (the review of 2026-12-22). So the next one begins with the first the newest answer lost, by its tag, and goes
// round from there: the loss is shared out, and every ray is answered every other fan at the least while half of them fit. None lost: the asker's order.
inline int First(const ground::FanAnswer& back, const ground::Segment* next, int n) {
    for (int i = 0; i < back.n && i < ground::kFanMost; ++i)
        for (int k = 0; back.lost[i] && k < n; ++k)
            if (next[k].tag == back.asked[i].tag)
                return k;
    return 0;
}

// Its own faults, apart from the other rays': every frame it casts more than all of them together, and three faults of ITS would have left the knife, the
// feet and the loose things without rays for the session. After so many of its own no fan is asked for again this session; the others go on. (Each still
// rests every cast 5 s, and a stack whose guard page is lost still ends them all.)
inline constexpr int kMostFaults = 3;

}  // namespace fanrules
