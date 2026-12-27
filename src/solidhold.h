#pragma once
// Which hand is on the gun in hand, which is beside it with nothing to do, and what the solid world (solid.h) makes of each. hands.cpp says who holds what,
// solidrun.cpp gives it on; pure, header only, so tools/solidtest.cpp goes the same way from the hands to the push.
//
// The review of 2026-12-22: "the trigger hand" was the right whenever the left wasn't it, a gun in hand or none. So a right hand with the knife, a grenade
// or a magazine in it and no gun about counted as ON the gun, no way from it, and stopped at no wall; and with the gun held by its handguard in the left
// hand alone, lying, the free right hand was lifted with the gun and the gun with it, however far apart. A hand is on the gun only when it is.

#include <cfloat>
#include <cmath>

#include "solid.h"

namespace solidhold {

// Who holds the gun, by the grasp (grasp.h) as hands.cpp has it this frame.
struct Held {
    bool inHand = false;  // a gun's in a hand: not lying, flying or put away, nor the knife's or the empty hands' frame
    bool awake = false;   // free hands awake: trigger and barrel are the grasp's; asleep, the right has its pistol grip, as the game has it
    int trigger = -1;     // the hand on its pistol grip, -1 none
    int barrel = -1;      // the one that holds it by its front alone
    bool front[2] = {};   // on its handguard, or a launcher's front grip
};
struct Who {
    int trigger = -1;     // -1: nobody's
    int holder = -1;      // the hand it hangs from: the trigger's, else its front's
    bool on[2] = {};
};
inline Who AtGun(const Held& h) {
    Who w;
    if (!h.inHand)
        return w;
    w.trigger = !h.awake ? 1 : h.trigger == 0 || h.trigger == 1 ? h.trigger : -1;
    for (int s = 0; s < 2; ++s)
        w.on[s] = s == w.trigger || (h.awake && s == h.barrel) || h.front[s];
    w.holder = w.trigger >= 0 ? w.trigger : w.on[0] ? 0 : w.on[1] ? 1 : -1;
    return w;
}

// How far each hand is from it, and what the gun may do with that hand there. A hand at work by it: the gun is where the hands hold it (the reloads go by
// that place). One with nothing to do beside it, a seated player's as a rule (the rifle in one hand, the other resting by it, or just off its handguard):
// the gun stops all the same and that hand goes with it, so the two are to each other as the real ones are, and what it takes hold of next is where it
// sees it; the gun then goes no further than a hand may be drawn off the real one.
struct Beside {
    float away[2] = {-1.0f, -1.0f};  // metres; below 0: on it, or not the player's own
    float goes[2] = {};              // how much of the gun's push that hand takes (0 to 1)
    float most = 0.0f;               // ... the most of one that isn't on it
    bool shut = false;               // one at work is by it
};
inline float GoesWith(float away) {
    return 1.0f - solid::Smooth(solid::kNearHand, solid::kJoinGun, away);
}
// gun: the solid world knows the gun in hand (else no hand is near one). pose: its space -> the hands', lo and hi its box there. palm: each tracked hand's
// that isn't on it, or null; on: that's on it; idle: with nothing in it and nothing it works at; busy: a hand works on the gun, wherever it is.
inline Beside Near(bool gun, const float* pose, const float* lo, const float* hi, const float* const palm[2], const bool on[2], const bool idle[2], bool busy) {
    Beside b;
    b.shut = busy;
    for (int s = 0; s < 2; ++s) {
        b.away[s] = palm[s] ? FLT_MAX : -1.0f;
        b.goes[s] = gun && on[s] ? 1.0f : 0.0f;
        if (!gun || on[s] || !palm[s] || !solid::Fine(palm[s], 3) || !solid::Fine(pose, 12))
            continue;
        const float from[3] = {palm[s][0] - pose[3], palm[s][1] - pose[7], palm[s][2] - pose[11]};
        float p[3], d[3];
        solid::TurnBack(pose, from, p);
        for (int i = 0; i < 3; ++i)
            d[i] = p[i] - solid::Within(p[i], lo[i], hi[i]);
        b.away[s] = solid::Length(d);
        if (idle[s])
            b.goes[s] = GoesWith(b.away[s]), b.most = std::fmax(b.most, b.goes[s]);
        else
            b.shut = b.shut || b.away[s] < solid::kNearHand;
    }
    return b;
}

// One hand for solid.h from what hands.cpp says of it (solidrun::HandIn has the same names). other: the other one; apart: their palms, metres; flyingTo: the
// hand a gun flies into (-1 none).
struct Glove {
    bool free = false, holds = false, knife = false, onGun = false;
    bool drawn = false;  // its glove's place and fingers are known
    float onto = 0.0f;   // how far that glove is eased onto the gun already (0 where the hand is, 1 on it: the gun's own push is in that)
};
inline void Give(const Glove& h, const Glove& other, bool gun, int flyingTo, const Beside& b, int side, float apart, solid::HandIn& q) {
    q.drawn = h.drawn && !(h.onGun && !gun && flyingTo < 0);
    if (h.holds && !h.free) {
        // (A gun the solid world doesn't know: what's at it stays as it is.)
        q.share = other.onGun && !gun ? 0.0f : solid::HoldShare(std::fmax(b.away[side], 0.0f), apart);
        q.soldiers = !h.knife;
    }
    q.free = (h.free || (h.holds && q.share > 0.0f)) && q.drawn;
    q.on = b.away[side] < 0.0f;
    q.away = b.away[side];
    q.goes = q.drawn ? b.goes[side] * (1.0f - solid::Within(h.onto, 0.0f, 1.0f)) : 0.0f;
}

}  // namespace solidhold
