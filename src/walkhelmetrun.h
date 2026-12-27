#pragma once
// skin.cpp's switches of the pilot's helmet on her walk (walkhelmet.h, weapon.txt "walkhelmet"): the word, and which of the game's bone uploads are to be kept whole
// for it. Header only; the drawing is walkhelmetdraw.inl.

#include <windows.h>

#include <atomic>
#include <cstdint>

#include "log.h"
#include "walkhelmet.h"

namespace walkhelmetrun {

inline std::atomic<bool> g_on{walkhelmet::kDefault}, g_collar{walkhelmet::kDefault};
inline std::atomic<uint64_t> g_armsAt{0};   // GetTickCount64 her own arms were last drawn
inline std::atomic<bool> g_all{true};       // ... everyone's bones whole meanwhile, not only those near the arms' space's origin (her own not told yet, or a look still wanted)

inline bool On() { return g_on.load(std::memory_order_relaxed); }
inline bool CollarOn() { return g_collar.load(std::memory_order_relaxed); }
// Asked for every bone upload of the game's (some 600 a picture): nothing but the word's look till her arms are drawn.
inline bool WantsWhole(bool mayBeOwn) {
    const uint64_t at = g_armsAt.load(std::memory_order_relaxed);
    return at && On() && GetTickCount64() - at < 2000 && (mayBeOwn || g_all.load(std::memory_order_relaxed));
}
// weapon.txt's reader (null: no file): "walkhelmet 0/1" and "hercollar 0/1", their lines taken out of the text.
inline void ReadWord(char* text) {
    const bool on = walkhelmet::TakeLines(text), was = g_on.exchange(on, std::memory_order_relaxed);
    if (on != was)
        Log("Walk helmet: %s", on ? "on: her helmet in her arm on the way to the jet" : "off (\"walkhelmet 0\"): her arm empty till the game shows its own, as the game has it");
    const bool collar = walkhelmet::TakeLines(text, "hercollar");
    if (g_collar.exchange(collar, std::memory_order_relaxed) != collar)
        Log("Her collar: %s", collar ? "on: her throat closed in the game's own scenes" : "off (\"hercollar 0\"): open at the throat from above, as the game has it");
}

}  // namespace walkhelmetrun
