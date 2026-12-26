#pragma once
// The shine on a gun to pick up, in both eyes at once. The game lights such a gun for a quarter of a second every two. What draws the pickups keeps the clock of
// that, there's one of those for each view, and each steps its own by the frame's seconds. Our two eyes are two views, and whatever time only one was drawn (a
// load, a film) stayed between the two for good: a gun flashed white in one eye and 0.6 s later in the other, every two seconds, for every player (filmed and
// measured 2026-12-22: docs/research/eye-effects.md, "Wrong 3").
//
// Now the first of them stepped in a frame has its own number, and every other in that frame is given the same. The period, the shape and the pauses stay the
// game's, and nothing else of the shine changes: it's the only sign that a gun can be taken. On without a line; weapon.txt "pickupshine 0": each view's own
// clock, as the game has it. The hook is src/pickupshinerun.cpp's, the test tools/pickupshinetest.cpp.

#include <algorithm>
#include <cstddef>
#include <cstdint>

#include "gamebuild.h"

namespace pickupshine {

inline constexpr bool kOnByDefault = true;

// A view's step of its clock, the whole of it: void __thiscall (the drawer; what's drawn, the frame's seconds), +0xB4 = fmod(+0xB4 + seconds * 0.5, 300). It is
// slot 7 of the pickups' drawer (020AE1FC) and called by nothing else.
inline constexpr gamebuild::Va kStepAt = 0x0078A290;
inline constexpr uint8_t kStep[] = {0xD9, 0x44, 0x24, 0x08, 0x56, 0xDC, 0x0D, 0x08, 0xEC, 0x06, 0x02, 0x8B, 0xF1, 0xD8, 0x86, 0xB4, 0x00, 0x00, 0x00,
                                    0xD9, 0x5C, 0x24, 0x0C, 0xD9, 0x44, 0x24, 0x0C, 0xDD, 0x05, 0x88, 0x0B, 0x08, 0x02, 0xE8, 0xB0, 0x3F, 0xAF, 0x00,
                                    0xD9, 0x5C, 0x24, 0x0C, 0xD9, 0x44, 0x24, 0x0C, 0xD9, 0x9E, 0xB4, 0x00, 0x00, 0x00, 0x5E, 0xC2, 0x08, 0x00};
inline constexpr size_t kClockAt = 0xB4;

// One clock for all the drawers stepped in a frame: the first has its own number, the others are given that. The next frame has begun when one comes again, or half
// a frame (4 ms at the least) after the number was taken: with one view missing from the last frame, by the other's step. A step of no seconds (a pause; a scope's
// own picture, drawn before the eyes' with the first view's drawer) begins none and has the number there is. At the worst, in frames that follow one another at once
// (a hitch) right after one view was drawn alone, the two are a frame's step apart till the first frame of the usual length.
struct Clock {
    static constexpr int kMost = 8;
    const void* had[kMost] = {};
    int count = 0;
    float now = 0.0f;
    double taken = 0.0;
    float Give(const void* drawer, float own, float seconds, double at) {  // (seconds: the frame's; at: the time now, in seconds)
        if (!(seconds > 0.0f))
            return count ? now : own;
        bool next = count == 0 || count == kMost || at - taken > std::max(0.5 * seconds, 0.004);
        for (int i = 0; i < count; ++i)
            next |= had[i] == drawer;
        if (next)
            count = 0, now = own, taken = at;
        had[count++] = drawer;
        return now;
    }
};

// weapon.txt's text, "pickupshine"'s line taken out of it (null: no file).
void ReadWord(char* text);
// Once a frame on the render thread (xr_runtime.cpp): the hook put in, once, when the game's build is known.
void OnFrame();

}  // namespace pickupshine
