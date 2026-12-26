#pragma once
// B held 1.5 s opens the game's pause menu (pausemenu.h); this keeps it from opening by accident, a hand clenched round the controller in a fight. In the
// owner's play up to 2026-12-17 it opened 17 times: the nearest pull of a trigger was 5.5 s before, his hand moved 8 cm at most in the hold, and thirteen
// went on to load a checkpoint or to leave: none looks like an accident, and none would have been refused here.
//
// Not opened, and why, said once a hold:
//   a trigger pulled in the last kPullMs;
//   the hand that holds B moving faster than kFast in the last kMovedMs;
//   both eyes' pictures blurred by the game in the last kHurtMs with no menu up (the game's own look of being shot at, or of a blast).
// Holding again always works: a second hold begun within kAgainMs of one refused here asks only that no trigger is pulled during it. A menu's up: nothing is
// asked (B held closes it). Nor of the hold that closes one the mod itself opened where menustate.h can't tell it (a seat, its word not read): the blur that
// came with it and hasn't gone since is that menu's own (Opened). weapon.txt "pauseguard 0", or "menustate 0" (no menu told, all as before): off. Header only: tools/menunavtest.cpp runs it.

#include <cstdint>

namespace pauseguard {

constexpr float kPull = 0.5f;                   // a trigger past this is pulled
constexpr unsigned long long kPullMs = 2000;
constexpr float kFast = 1.0f;                   // meters a second
constexpr unsigned long long kMovedMs = 1000;
constexpr unsigned long long kHurtMs = 1000;
constexpr unsigned long long kAgainMs = 8000;
constexpr unsigned long long kOursMs = 1000;    // the blur here this soon after the mod's Escape, and gone no longer than this: its menu still up

enum class No : uint8_t { kNone, kTrigger, kHand, kHurt };

struct In {
    unsigned long long nowMs = 0;
    bool on = true;
    bool menu = false;       // a menu of the game's is up
    bool b = false;
    float trigger = 0.0f;    // the further pulled of the two
    float speed = 0.0f;      // the right hand's, 0 not known
    bool blurred = false;    // both pictures from the game's blur
};
struct State {
    unsigned long long pulledAt = 0, fastAt = 0, hurtAt = 0;  // last seen (0 never)
    float fastest = 0.0f;                                     // ... how fast
    bool bWas = false, again = false;
    unsigned long long since = 0, refusedAt = 0;
    unsigned long long oursAt = 0;  // the mod's Escape, or the blur since it, last (0: no menu of its own known)
};
// Whether a hold that reaches its time now is let through: kNone.
inline No Step(State& s, const In& in) {
    if (s.oursAt && in.blurred)
        s.oursAt = in.nowMs;
    if (s.oursAt && in.nowMs - s.oursAt >= kOursMs)
        s.oursAt = 0;
    if (in.menu || s.oursAt) {
        // (What a menu was worked with is nobody's fight; the trigger is its click.)
        s.pulledAt = s.fastAt = s.hurtAt = s.refusedAt = 0;
        s.bWas = in.b;
        s.again = false;
        return No::kNone;
    }
    if (in.trigger > kPull)
        s.pulledAt = in.nowMs;
    if (in.speed > kFast) {
        s.fastest = !s.fastAt || in.nowMs - s.fastAt > kMovedMs || in.speed > s.fastest ? in.speed : s.fastest;
        s.fastAt = in.nowMs;
    }
    if (in.blurred)
        s.hurtAt = in.nowMs;
    if (in.b && !s.bWas) {
        s.since = in.nowMs;
        s.again = s.refusedAt && in.nowMs - s.refusedAt < kAgainMs;
    }
    s.bWas = in.b;
    if (!in.on || !in.b)
        return No::kNone;
    if (s.pulledAt && (s.again ? s.pulledAt >= s.since : in.nowMs - s.pulledAt < kPullMs))
        return No::kTrigger;
    if (s.again)
        return No::kNone;
    if (s.fastAt && in.nowMs - s.fastAt < kMovedMs)
        return No::kHand;
    return s.hurtAt && in.nowMs - s.hurtAt < kHurtMs ? No::kHurt : No::kNone;
}
// The mod's Escape has just gone (pausemenu.h's step pressed it).
inline void Opened(State& s, unsigned long long now) {
    s.oursAt = now;
}
// The hold was refused by one of these (pausemenu.h's step said so): the next one is asked less.
inline void Refused(State& s, unsigned long long now) {
    s.refusedAt = now;
}

}  // namespace pauseguard
