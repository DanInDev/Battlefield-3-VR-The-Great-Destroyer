#pragma once
// A real thumbs up starts the jet's takeoff (Going Hunting's back seat, 2026-12-23): after the checks the game waits for its "PRESS [E]" and the pilot gives the
// deck crew her own thumbs up; the player's thumbs up (thumbsup.h) in his view presses that E once, as Y does. Pure: tools/jetgripstest.cpp (t1, t2).
//
// Which E: the level's checks before it are input triggers on actions of the jet's own weapons (0x10 and 0x11, the gun and the missile chosen; 0x0A, the flares:
// the run of 2026-12-22, 19:24:30, 19:25:06, 19:25:22), and its Interact trigger is the takeoff's (19:25:36, gone with the scene's start). The E before them (the
// look round at 19:24:10) is Y's alone. Once a sitting: another seat, another jet, a checkpoint loaded or the level begun again is another (SitAgain).
//
// The fist it needs pulls that hand's trigger, which fires there (the left one's: flares). So while the takeoff's E is awaited a closed hand's trigger rests, and
// goes on resting till it's let go of (Trigger); a hand on the stick fires as ever.

#include <cmath>
#include <cstdint>

namespace takeoff {

inline constexpr bool kDefault = true;    // weapon.txt "takeoffthumb" without its line
inline constexpr float kHeld = 0.30f;     // seconds the thumbs up is held
inline constexpr float kShown = 0.95f;    // of the pose's way in
inline constexpr float kUp = 0.819f;      // the thumb's side within 35 degrees of up
inline constexpr float kSeen = 0.643f;    // the palm within 50 degrees of where the head looks
inline constexpr uint32_t kInteract = 0x23;
inline constexpr float kFist = 0.25f;     // the grip closed this far: that hand is making its fist
inline constexpr bool Check(uint32_t action) { return action == 0x10 || action == 0x11 || action == 0x0A; }

struct Wait {
    bool checks = false;   // one of the checks has been live since he sat down
    bool open = false;     // the takeoff's own E is awaited now
    bool over = false;     // ... has been, and no more
};
// A look at the live triggers (at(i): the action of each of n). Returns whether the takeoff's E is awaited.
template <class At>
bool StepWait(Wait& w, bool seated, bool read, int n, const At& at) {
    if (!seated) {
        w = {};
        return false;
    }
    if (!read)
        return w.open;  // (a picture's read missed: as it was)
    bool interact = false;
    for (int i = 0; i < n; ++i) {
        const uint32_t action = at(i);
        w.checks = w.checks || Check(action);
        interact = interact || action == kInteract;
    }
    if (w.open && !interact)
        w.over = true;
    w.open = interact && w.checks && !w.over;
    return w.open;
}

// serial: one more each time the seat, the jet or the player's life is another (mountseat::JetSerial). True: all of it from the start.
inline bool SitAgain(Wait& w, uint32_t& was, uint32_t serial) {
    if (serial == was)
        return false;
    was = serial;
    w = {};
    return true;
}

// The trigger's pull as the seat may use it. fist: the takeoff's E is awaited, and this hand is closed with nothing in it.
struct Rest {
    bool on = false;
};
inline float Trigger(Rest& r, bool fist, float pull) {
    r.on = fist || (r.on && pull >= 0.4f);
    return r.on ? 0.0f : pull;
}

// After that E, a thumbs up's or the button's, the game's own shot has her give a thumbs up as well: her right hand comes into view 0.35 s after it and is gone at 1.65 s; at 2.45 s she salutes, then
// both her hands take the handles (the film of 2026-12-23, 15:58:05.7). The owner that day: "make sure the vanilla scripted thumbs up animation doesnt show and play, im ok with her salute though". So the
// hands stay the player's own till hers is over (jethands.cpp); from there on they're the game's, as in all of its shots.
inline constexpr uint64_t kOwnHands = 2200;  // ms
// at: when the game had its E (0: not yet).
inline constexpr bool HandsStay(uint64_t now, uint64_t at) { return at != 0 && now < at + kOwnHands; }

struct Hand {
    float held = 0.0f;
    bool done = false;  // it pressed: not again till it's been taken down
};
// One hand, one picture. shown: the thumbs up's way in; up: its thumb's side; ahead: the cosine of the palm off where the head looks. True: press E now.
inline bool Step(Hand& h, bool awaited, float shown, float up, float ahead, float seconds) {
    const bool good = shown >= kShown && up >= kUp && ahead >= kSeen;  // (a number not finite is none of them)
    if (!good) {
        h.held = 0.0f;
        h.done = h.done && shown > 0.5f;
        return false;
    }
    h.held = awaited && !h.done ? h.held + (seconds > 0.0f ? std::fmin(seconds, 0.1f) : 0.0f) : 0.0f;
    if (h.held < kHeld)
        return false;
    h.held = 0.0f;
    h.done = true;
    return true;
}

}  // namespace takeoff
