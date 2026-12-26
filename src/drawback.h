#pragma once
// The hands never left empty when the game refuses a draw from a holster (weapon.txt "drawback 1"; docs/research/small-fixes.md, 2 and 7).
//
// A draw of another gun than the game's own weapon presses that slot's key and waits for the game's slot to change. In a level's scripted walks the game
// allows no change of weapon at all (Swordbreaker's opening walk: its InputRestriction "StagingAreaSquadMovement"), and nothing says so: the slot just
// stays. The player had hung his rifle on its shoulder to take the other gun, so his hand stood empty 1.5 s and longer.
//
// Over 299 switches in the logs the slot changed 0.035 to 0.156 s after the key, and a refused one never did: by kRefusedAfter it's refused. The game's
// weapon is still the gun he hung up, so it comes back into the hand that reached, at once, while that hand still squeezes.
//
// Pure: holster.h asks it, tools/drawbacktest.cpp runs it through holster.h's own frames.

namespace drawback {

constexpr float kRefusedAfter = 0.35f;  // s after the key

// How long the key pressed last has gone unanswered. A moment in which the game takes its time (its reload, the launcher's shot, a take, a frozen scene) may
// have eaten the key or held it back: nothing counts through it, and after one the second key goes first (holster.h KeyAgain), its answer waited for as long.
struct Clock {
    float clear = 0.0f;   // s since the key pressed last, or since the last such moment
    bool harmed = false;  // there was one since the draw
    void Step(float dt, bool harm) {
        harmed = harmed || harm;
        clear = harm ? 0.0f : clear + dt;
    }
    void Pressed() { clear = 0.0f; }
    float Since(int presses) const { return harmed && presses < 2 ? 0.0f : clear; }
};

struct In {
    bool on = false;       // the word
    float since = 0.0f;    // s the key has gone unanswered (Clock::Since)
    int asked = -1;        // the slot asked for
    int slotNow = -1;      // the game's slot ...
    bool readNow = false;  // ... read this frame
    bool harm = false;     // a moment in which the game takes its time (its reload, the grenade launcher's shot, a take, a scene that froze the hands)
};
inline bool Refused(const In& in) {
    return in.on && in.readNow && !in.harm && in.slotNow >= 0 && in.slotNow != in.asked && in.since >= kRefusedAfter;
}

}  // namespace drawback
