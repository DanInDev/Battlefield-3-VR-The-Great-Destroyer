#pragma once
// The hands' skin points (palmskinread.h) read once a run out of the game's own vertex buffers: at a hand's first draw its buffer is noted, the vertices needed are
// copied on the card at that picture's end, and some pictures later, never waited for, made into points and held against what was measured. From then on they're the
// mod's own copy, through every load, death and change of character; the game's buffer is let go of. Only pointers here, so who asks for a skin has no more to link.

#include <atomic>
#include <cstdint>

#include "palmskinread.h"

struct ID3D11DeviceContext;

namespace palmskinrun {

inline std::atomic<const palmflat::Skin*> g_skin[palmskinread::kSkins]{};
inline std::atomic<uint32_t> g_asked[palmskinread::kSkins]{};                      // how often one was wanted before it was there
inline std::atomic<uint32_t> g_wants{(1u << palmskinread::kDraws) - 1u};           // bit d: palmskinread::kDraw's d is still to be read
inline std::atomic<bool> g_busy{false};                                            // one is on its way
inline std::atomic<const palmflat::Skin*> g_last[2]{};                             // the left's and the right's last read or handed out
inline std::atomic<bool> g_marines{false};                                         // the Marines' gloves were drawn in this run
constexpr uint32_t kLong = 720;                                                    // wanted so often and not there: the log says why

// A hand's skin (palmskinread::kName's order), null: not there yet, and that hand is laid on nothing till it is.
// The Marines' are also what's asked for where nobody knows whose arms are drawn (none for a moment, the game standing still; Dima's with "dimaarms 0"). Where no
// such glove was ever drawn it's the hand it was, or the one that was read: a hand flat on a wall isn't let go of for that.
inline const palmflat::Skin* Of(int which) {
    const palmflat::Skin* s = g_skin[which].load(std::memory_order_acquire);
    if (s) {
        g_last[which % 2].store(s, std::memory_order_release);
        return s;
    }
    if (which < 2 && !g_marines.load(std::memory_order_acquire))
        s = g_last[which % 2].load(std::memory_order_acquire);
    if (!s && (g_asked[which].fetch_add(1, std::memory_order_relaxed) + 1) % kLong == 0)
        g_busy.store(true, std::memory_order_release);  // (the next picture's Step says why)
    return s;
}

void Note(ID3D11DeviceContext* ctx, int draw);
// skin.cpp's: one of the game's draws, just before it's drawn (its own vertex buffer bound), whichever context that's on.
inline void Drawn(ID3D11DeviceContext* ctx, uint32_t count, uint32_t start, int32_t base) {
    if (const int d = palmskinread::DrawOf(count, start, base); d >= 0 && (g_wants.load(std::memory_order_relaxed) >> d & 1u))
        Note(ctx, d);
}
void Step();
// ... and each picture shown (the thread that has the immediate context).
inline void Present() {
    if (g_busy.load(std::memory_order_acquire))
        Step();
}

void Reset();  // a test's: all of it as at the start of a run

}  // namespace palmskinrun
