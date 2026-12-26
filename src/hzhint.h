#pragma once
// A headset set to more pictures a second than the game makes (weapon.txt "hzhint 1", playerfix.h): at 90 Hz the game made about 70 (a Quest Pro through
// Virtual Desktop, 2026-12-03), every other picture or so shown twice, and nothing told the player that 72 Hz is the rate to set. Once a run, after a
// minute of play in which the game fell short, the launch report says it with the numbers. Pure: tools/playerfixtest.cpp checks it.

namespace hzhint {

constexpr int kSeconds = 60;         // whole seconds of play with the headset on
constexpr double kFast = 78.0;       // Hz: above 72 and its neighbours, the Index's lowest (80) in it
constexpr double kLowest = 84.0;     // Hz: at 80, the Index has nothing lower to set (a Quest has 72)
constexpr double kShort = 0.93;      // of the headset's rate: under this the game doesn't keep up
constexpr int kSecondsShort = 36;    // ... in so many of them

struct State {
    int seconds = 0, fell = 0;
    double pictures = 0.0, time = 0.0, hz = 0.0;
    bool told = false;
};
struct Hint {
    bool say = false;
    double hz = 0.0, made = 0.0;  // the headset's rate and the game's pictures a second
};

// A whole second of play (in a level, the headset on): its pictures over ms, and the headset's rate as the runtime gives it (its frame's period). A runtime
// that halves the rate for a game that can't keep up says the half: the most it said in the minute is the headset's.
inline Hint Second(State& s, int pictures, double ms, double periodMs) {
    Hint h;
    if (s.told || pictures <= 0 || ms <= 0.0 || periodMs < 2.0 || periodMs > 100.0)
        return h;
    const double hz = 1000.0 / periodMs, made = pictures * 1000.0 / ms;
    if (hz > s.hz)
        s.hz = hz;
    ++s.seconds;
    s.fell += made < s.hz * kShort;
    s.pictures += pictures;
    s.time += ms;
    if (s.seconds < kSeconds)
        return h;
    if (s.hz >= kFast && s.fell >= kSecondsShort) {
        h.say = s.told = true;
        h.hz = s.hz;
        h.made = s.pictures * 1000.0 / s.time;
    } else {
        s = State{};
    }
    return h;
}

// The one thing to do about it.
inline const char* Advice(double hz) {
    return hz < kLowest ? "Set the headset's refresh rate to 72 Hz if it has that (its own settings, SteamVR's or Virtual Desktop's); an Index has nothing lower "
                          "than 80: make [window] size in build\\bf3vr.ini smaller instead"
                        : "Set the headset's refresh rate to 72 Hz (80 on an Index) in its own settings, SteamVR's or Virtual Desktop's";
}

}  // namespace hzhint
