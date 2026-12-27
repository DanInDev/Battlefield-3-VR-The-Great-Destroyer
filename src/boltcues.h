#pragma once

#include "leverfeel.h"
#include "turnbolt.h"

// A turn bolt's sounds and knocks at the moments of the hand's way (boltrun.h plays them; docs/research/m40a5-bolt.md 6). Each of its four clips has one hit
// in it, some 50 to 80 ms in: what's before it starts as the bolt sets out that way, the hit and the rest come where the bolt strikes (handlesound.h cuts it),
// so a slow hand and a quick one both hear the stop at the stop. Each said once a pass: said again only once the bolt has clearly left that edge, so a hand
// trembling on one gives no rattle. Pure (tools/bolt40test.cpp).
namespace boltcues {

struct Cues {
    bool turnsUp = false, up = false;       // the handle on its way up; all the way
    bool goesBack = false, stop = false;    // the bolt on its way back; at its stop
    bool goesForward = false, home = false;
    bool turnsDown = false, down = false;
};

struct Play {
    bool turnsUp = false, up = false, goesBack = false, stop = false, goesForward = false, home = false, turnsDown = false, down = false;  // still to be said
};

inline constexpr float kEdge = 0.0873f;   // radians (5 degrees): turnbolt.cpp's own of up and of down
inline constexpr float kClear = 0.2618f;  // radians (15 degrees): clearly turned up
inline constexpr float kSetsOut = 0.35f;  // of its whole turn: it's on its way
inline constexpr float kBackAt = 0.15f, kForwardAt = 0.4f;  // of its travel: on its way back, and forward again

// Which are still to be said with the bolt so (the hand's just taken it: whatever happened to the bolt since, nothing of it is played).
inline void Arm(Play& p, const turnbolt::Gun& g, float lift, float back) {
    p.turnsUp = lift <= kEdge, p.up = lift < 0.5f * g.lift;
    p.goesBack = back <= 0.0f, p.stop = back < 0.6f * g.travel;
    p.goesForward = back >= kForwardAt * g.travel, p.home = back > 0.0f;
    p.turnsDown = lift > (1.0f - kSetsOut) * g.lift, p.down = lift > kEdge;
}

// Once a frame with the hand on it.
inline Cues Step(Play& p, const turnbolt::Gun& g, float lift, float back) {
    Cues c;
    const auto say = [](bool& armed, bool there, bool away) {
        const bool said = armed && there;
        armed = said ? false : armed || away;
        return said;
    };
    c.turnsUp = say(p.turnsUp, lift >= kSetsOut * g.lift, lift <= kEdge);
    c.up = say(p.up, lift >= g.lift - kEdge, lift < 0.5f * g.lift);
    c.goesBack = say(p.goesBack, back > kBackAt * g.travel, back <= 0.0f);
    c.stop = say(p.stop, back >= leverfeel::EndAt(g.travel), back < 0.6f * g.travel);
    c.goesForward = say(p.goesForward, back < kForwardAt * g.travel, back > 0.6f * g.travel);
    c.home = say(p.home, back <= 0.0f, back > 0.1f * g.travel);
    c.turnsDown = say(p.turnsDown, lift <= (1.0f - kSetsOut) * g.lift, lift >= g.lift - kEdge);
    c.down = say(p.down, back <= 0.0f && lift <= kEdge, lift > kClear);
    return c;
}

}  // namespace boltcues
