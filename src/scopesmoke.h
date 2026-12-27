#pragma once
// Smoke inside a magnified scope drawn whole (weapon.txt "scopesmoke 1"; docs/research/small-fixes.md, 4).
//
// The scope's picture is a second copy of the game's world renderer with settings of its own (scopeview.cpp's OwnSettings). One of them, HalfResEnable
// (+197 of the world render settings, by the game's own field table), has the smoke, dust and fire drawn into a buffer half the picture's size each way
// and laid over the picture after. The eyes' picture is 2160 pixels and more; the scope's is 720 and stretched over the whole glass, so its smoke is
// 360 pixels wide there, each a square 3 to 5 of the headset's own. Off, it's drawn into the scope's picture itself. Only in the scope's own settings: the
// eyes' smoke stays as it was. Read in the game's code (its build before the update of 2026-12-10): the dispatch reads the field from the live settings
// each time it runs (017C230B), and its pass "worldHalfRes" (017C9C79) draws at the picture's width and height each shifted right by one (017C9CA8,
// 017C9CBA): exactly half.
//
// Pure: tools/smallfixestest.cpp runs it.

#include <cstdint>

namespace scopesmoke {

constexpr uint32_t kHalfRes = 0x197;  // HalfResEnable, a byte

struct State {
    uint32_t settings = 0;  // the settings object written ...
    uint8_t was = 0;        // ... and what the game had there
    uint32_t refused = 0;   // the one that couldn't be written: not tried again
    uint32_t said = 0;      // the one told of in the log: once each way, whatever sets the byte back
};
struct Step {
    bool write = false;
    uint8_t value = 0;
};
// own: the scope's own settings object now (0 none), now: its byte. Off the game's own byte back, once. A new object (each level's) begins afresh.
// The caller writes, then says how it went (Wrote).
inline Step StepHalf(State& s, bool on, uint32_t own, uint8_t now) {
    if (own != s.settings)
        s.settings = 0;
    if (on && own && now && own != s.refused)
        return {true, 0};
    if (!on && s.settings)
        return {true, s.was};
    return {};
}
// The step's write done (worked) or refused, now the byte before it. True: say so in the log.
inline bool Wrote(State& s, const Step& step, uint32_t own, uint8_t now, bool worked) {
    if (step.value) {  // (put back, the word off: over either way)
        s = State{};
        return true;
    }
    if (worked)
        s.settings = own, s.was = now;
    else
        s.refused = own;
    const bool say = s.said != own;
    s.said = own;
    return say;
}

}  // namespace scopesmoke
