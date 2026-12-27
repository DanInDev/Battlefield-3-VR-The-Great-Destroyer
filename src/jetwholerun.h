#pragma once
// The pilot's whole body in the player's own pictures in the jet's back seat (src/jetwhole.h; docs/research/jet-hands.md 10): the game's side. weapon.txt "jetwhole 0/1" (1 without a line; 0: her
// arms alone, as before).

#include <atomic>
#include <cstdint>

#include "jetwhole.h"

namespace jetwholerun {

inline std::atomic<bool> g_on{jetwhole::kDefault};
inline std::atomic<uint32_t> g_drawn{0};  // her draws with her body in them so far (jethands.cpp)

void ReadWords(char* text);  // the whole file's text, its own line taken out (null: no file)
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// Once a picture (hands.cpp's JetHands), with the seat's hands (null: not in that seat, or none there) and the head in the room (its turn, rows; its place): her body and those arms on it, null
// with none to be had (the word, no place of the room in the jet known yet, an eye too near). Says as she's first drawn so, with the numbers, and why she isn't.
const jetwhole::Worn* Step(const seathands::Hands* hands, const float* turn, const float* at);

}  // namespace jetwholerun
