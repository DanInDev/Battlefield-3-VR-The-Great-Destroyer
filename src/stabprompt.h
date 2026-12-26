#pragma once
// A stab answers a prompt on the game's Fire with the knife up with no word of weapon.txt asking for swings (2026-12-21): Night Shift's guard on the stairs has his
// prompt up for three seconds, with the knife put into the hand by the game half a second into them, and a stab, the first thing a hand does with it,
// pressed nothing by default. A "knifeswing 0" written there is off, here too (g_off). Only at such a prompt (knifeprompt::OnFire: that guard, Uprising's door), as "knifeswing 1" has it: in
// play a swing presses nothing more than before. "knifeprompt 0" is still the trigger alone. Pure: input.cpp's KnifeStep and tools/knifetest.cpp (S9).

#include <atomic>

#include "knifeprompt.h"

namespace stabprompt {

// weapon.txt has a "knifeswing 0" of its own (skin.cpp's reader): a stab answers nothing. Without the line: false.
inline std::atomic<bool> g_off{false};

// This frame's In, before its swing is taken: swings asked for at the prompts where no word asked for any.
inline void At(knifeprompt::In& in) {
    if (!g_off.load(std::memory_order_relaxed) && in.swingMode < knifeprompt::kSwingPrompts && knifeprompt::OnFire(in.prompt) && in.front)
        in.swingMode = knifeprompt::kSwingPrompts;
}

}  // namespace stabprompt
