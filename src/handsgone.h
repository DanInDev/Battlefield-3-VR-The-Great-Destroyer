#pragma once

// The hands gone while the player lives (#102: after a suicide from the menu, "draws placed for the left eye 0, the right eye 0" second after second, no
// hands and no gun, never seen on the bench). What the mod needs to find why is only there while it lasts, so it is taken by itself: a few frames of
// drawscan and two seconds of owntrace, into the log. A few times a launch: a seat with no hands of its own looks the same.

namespace handsgone {

constexpr int kSeconds = 4;    // once a second counted: this many in a row (a spawn's or a switch's own gap is 1-2)
constexpr int kTimes = 4;      // a launch
constexpr int kScanFrames = 2;
constexpr unsigned long long kTraceMs = 2000;

struct State {
    int gone = 0, taken = 0;
    bool said = false;  // this spell's taken already
};

// Once a second: the player lives, in the headset's view; the hands' draws placed in that second. True: take it now.
inline bool Step(State& s, bool livesInView, unsigned placed) {
    if (!livesInView || placed) {
        s.gone = 0;
        s.said = false;
        return false;
    }
    ++s.gone;
    if (s.said || s.gone < kSeconds || s.taken >= kTimes)
        return false;
    s.said = true;
    ++s.taken;
    return true;
}

}  // namespace handsgone
