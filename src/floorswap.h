#pragma once
// A gun taken off the floor with all three of the game's slots full (weapon.txt "floorswap 0/1"; on without a line: kOnByDefault).
//
// The owner's wish: a gun off the floor in the hand as fast as his own dropped one, whatever he carries. Into an empty slot it was so since "floorgrab 2":
// the gun taken is shown in the hand by its own body off the floor till the game draws it there. With every slot full a gun goes for it: the one that lies
// on the floor, let go of (twoholsters.h's kLying). The game's take puts that one into the very pickup the taken one lay in, at once (seen in the game
// 2026-12-22, build 43, an F2000 for an AK-74M): the taken gun's body was gone from the first moment, his hand empty for 0.55 s, and the one given up lay
// there twice for up to 0.9 s, where he let go of it and where the taken one had lain, then only there.
//
// So a swap's pickup keeps the taken gun's body till that gun is the game's own in the hand, and only then gets the one given up, and is put where that one
// lies (pickups.h's Put::swap; docs/research/floor-guns.md, section 7). The mod's copy of it lies there till the game's own body of it is drawn there: never
// none, never in two places. That body is drawn where the copy lies from its first picture on (HeldShare), however long the client takes to have it there.
//
// "floorswap 0": the game's own swap, as before. So too with any of the game's code for it not as read (pickups::SwapReady), the level's own pickups, a
// launcher (its own slot), and the game's own take (X held).
//
// Pure and header only: tools/twoholsterstest.cpp runs it, tools/pickruntest.cpp with the pickups' own code.

#include <atomic>
#include <cstdio>

#include "weaponwords.h"

namespace floorswap {

constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// weapon.txt's reader: a "floorswap N" line is this file's (true). value starts at the default each read (no line: the default).
inline bool ParseWord(const char* line, int& value) {
    const char* at = weaponwords::WordAt(line, "floorswap");
    if (!at)
        return false;
    int n = 1;
    value = sscanf_s(at + 9, "%d", &n) == 1 ? n > 0 : 1;
    return true;
}

// Whether a take is such a swap, and whether its pickup is kept for its body (pickups::Put's swap and keep).
struct AskIn {
    bool ready = false;      // the word on, two holsters on, the game's code for it as read
    bool lying = false;      // the plan: a gun on no shoulder gives its slot
    bool drop = false;       // a soldier's drop, all of it read
    bool restEmpty = false;  // ... whose other entries go into empty slots
    bool carry = false;      // its body can be carried, or put out of sight ("floorgrab 2", floorcarry's hook in)
};
struct Ask {
    bool swap = false, keep = false;
};
inline Ask Of(const AskIn& in) {
    Ask a;
    a.swap = in.ready && in.lying && in.drop && in.restEmpty;
    a.keep = a.swap && in.carry;
    return a;
}

// ---- The gun given up, from its swap till the game's own body of it is drawn where it lies (ms: GetTickCount64's) ----
constexpr unsigned long long kFallMs = 1200;     // the hand done with the taken one's body, its copy falling or sliding still: waited for this long
constexpr unsigned long long kMostMs = 2500;     // ... and this long since the swap (before pickups.cpp's own 3 s)
constexpr unsigned kDraws = 2;                   // its own body drawn there this often ...
constexpr unsigned long long kSeenMs = 60;       // ... and since this long: the copy goes (both at one place that long: never a blink of none)
constexpr unsigned long long kUnseenMs = 10000;  // ... or this long on, nobody having looked there
constexpr unsigned long long kBlindMs = 300;     // the client has its pickup's new gun by then, seen or not
constexpr float kNearRest = 0.25f, kNearFalling = 1.5f;  // m: a draw of its kind this near where it lies is its own body's (at rest; falling on)

// How much of its own body's picture is still the copy's place, once the copy has gone (1 all of it, 0 the game's own from now on). The client doesn't jump
// with a pickup that is put elsewhere: it keeps the places it's told of and draws it on its way from the one to the next (00841700). Seen in the game
// 2026-12-22, build 51: the gun given up first drawn where the taken one had lain, then half way and turning, for 0.08 to 0.17 s, its copy lying there
// all the while. metres, degrees: how far the client's own pose of it is from the copy's.
// A gun at rest: its pickup is put this far over where it lies, awake, so its body comes down onto what the game's physics have there and never begins inside it. (On the street outside
// Comrades' lobby those stand 2 cm higher than the mod's rays find the ground: put where it lay, asleep, the body went out of sight in the road for 0.2 s and took a second to come up:
// build 54, 2026-12-22 12:08:11.)
constexpr float kUp = 0.03f;  // m
constexpr float kThere = 0.004f, kThereDegrees = 1.0f;       // it's there by itself: no jump to be seen
constexpr unsigned long long kGlideMs = 300, kHandMs = 200;  // waited for that this long; else (it fell on, was kicked) handed over in so long
inline float HeldShare(unsigned long long sinceGone, float metres, float degrees) {
    if (metres <= kThere && degrees <= kThereDegrees)
        return 0.0f;
    if (sinceGone <= kGlideMs)
        return 1.0f;
    return sinceGone >= kGlideMs + kHandMs ? 0.0f : 1.0f - static_cast<float>(sinceGone - kGlideMs) / static_cast<float>(kHandMs);
}

struct State {
    unsigned long long at = 0;         // the swap was told
    unsigned long long freeAt = 0;     // the hand was done with the taken one's body (0 not yet)
    unsigned long long settledAt = 0;  // it was in its pickup, or in none (0 not yet)
    unsigned long long seenAt = 0;     // its own body was drawn there first (0 not yet)
};
struct Now {
    unsigned long long now = 0;
    bool shown = false;  // the taken one is shown in the hand by the mod still
    bool copy = false;   // the given-up one's copy lies there ...
    bool rests = false;  // ... at rest
    bool games = false;  // ... and is the game's own drawn gun still, lying (never taken out by this: the gun taken comes, or the game's own switch)
    int settled = 0;     // pickups::SwapSettled: 0 not yet, 1 in its pickup where it lies, 2 in it where the taken one lay, -1 in none
    bool counted = false;  // the draws of its own body there are counted (floorcarry's hook in) ...
    unsigned drawn = 0;  // ... so many since
};
struct Next {
    bool ask = false;   // its pickup may have it now (pickups::FinishTake)
    bool bare = false;  // its copy off the ground, if it's there ...
    bool over = false;  // ... and all done: nothing of its pickup is out of sight any more (floorcarry::Done)
    const char* why = "";
};
inline Next Step(State& s, const Now& n) {
    Next r;
    if (!n.settled) {
        if (!n.shown && !s.freeAt)
            s.freeAt = n.now ? n.now : 1;
        r.ask = (s.freeAt && (!n.copy || n.rests || n.now - s.freeAt >= kFallMs)) || n.now - s.at >= kMostMs;
        return r;
    }
    if (!s.settledAt)
        s.settledAt = n.now ? n.now : 1;
    if (n.drawn && !s.seenAt)
        s.seenAt = n.now ? n.now : 1;
    if (n.copy && n.games)
        return r;
    const unsigned long long since = n.now - s.settledAt;
    if (n.settled == 1) {
        const bool seen = n.drawn >= kDraws && n.now - s.seenAt >= kSeenMs;
        r.over = r.bare = seen || since >= (n.copy && n.counted ? kUnseenMs : kBlindMs);
        r.why = seen ? "the game's own pickup of it is drawn there now" : "the game's own pickup of it lies there now";
    } else {
        r.bare = true, r.over = since >= kBlindMs;
        r.why = n.settled == 2 ? "it's in the pickup the gun taken for it lay in, there" : "the game has it in no pickup";
    }
    return r;
}

}  // namespace floorswap
