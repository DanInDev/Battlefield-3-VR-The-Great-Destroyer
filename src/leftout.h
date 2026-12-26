#pragma once
// Which of the game's own draws the mod leaves out, and in which eye (weapon.txt "leftout 1", a test's word: off without its line, and then nothing here is asked for but one flag a draw).
//
// The owner's solid rule of 2026-12-22: every effect the game has is there, in both eyes, and nothing of the mod takes one away. A rule of the mod's that hides one thing (a man the game
// has placed but not posed, his arms after a scene, a piece of the HUD) had taken the corridor's smoke with it, in one eye, for single pictures (docs/research/eye-effects.md, "The smoke
// that blinks"). This looks at every draw the game asks for: was anything drawn for it before the mod was done with it? What wasn't is kept by its mesh and its pixel shader, with the place
// in the mod it was at, and counted for each eye; one left out in one eye and drawn in the other in the same picture is said at once. docs/research/left-out.md.
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <mutex>

namespace leftout {

inline std::atomic<bool> g_on{false};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

inline bool Taken(const char* line) {
    return !std::strncmp(line, "leftout", 7) && (line[7] == ' ' || line[7] == '\t' || line[7] == '\r' || line[7] == '\n' || !line[7]);
}
// The word in weapon.txt's text: the last line of it wins; none: off.
inline bool Asked(const char* text) {
    bool on = false;
    for (const char* line = text; line && *line;) {
        if (Taken(line))
            on = std::atoi(line + 7) != 0;
        const char* next = std::strchr(line, '\n');
        line = next ? next + 1 : nullptr;
    }
    return on;
}

// ---- One draw, on the thread that asks for it ----
inline thread_local uint32_t t_sent = 0;          // draws gone out to the graphics card since the game asked for this one (of the mod's own, for it, too)
inline thread_local const char* t_at = nullptr;  // the place in the mod it's at
inline void Sent() { ++t_sent; }
inline void At(const char* place) { t_at = place; }

// ---- What was left out ----
constexpr int kMost = 512;       // kinds of draw kept
constexpr int kSlots = 2048;     // the quick look: which draws have ever been left out, by their indexes and their first
constexpr int kAloneSaid = 4;    // lines about one eye alone, for each kind
enum Eye { kLeft = 0, kRight = 1, kAfter = 2 };  // kAfter: onto the window, once both eyes' pictures are there

struct Kind {
    char type = 0;  // i DrawIndexed, I DrawIndexedInstanced, d Draw, D DrawInstanced
    uint32_t count = 0, start = 0;
    uint64_t ps = 0;
    const char* at = "";               // where it was the first time
    uint32_t asked[3] = {}, out[3] = {};  // in this picture
    uint64_t askedAll[3] = {}, outAll[3] = {};
    uint32_t alone = 0, aloneLast = 0;    // pictures in which it was left out in one eye and drawn in the other
    bool told = false;
};

struct Event {  // one eye alone, as a picture ends
    Kind kind;
    bool left = false;  // the eye without it
};

class Book {
public:
    // Has a draw of these indexes ever been left out? (No lock: read by every draw while the word is on.)
    bool Known(uint32_t count, uint32_t start) const { return slots_[Slot(count, start)].load(std::memory_order_relaxed) != 0; }
    // A draw that was left out, or one of a kind that has been. False: the book is full.
    bool Note(char type, uint32_t count, uint32_t start, uint64_t ps, int eye, bool out, const char* at) {
        eye = eye == kLeft || eye == kRight ? eye : kAfter;
        std::lock_guard lock(mutex_);
        Kind* k = nullptr;
        for (int i = 0; i < n_ && !k; ++i)
            if (kinds_[i].count == count && kinds_[i].start == start && kinds_[i].ps == ps && kinds_[i].type == type)
                k = &kinds_[i];
        if (!k) {
            if (!out)
                return true;  // (its indexes are another's that was left out: this one never)
            if (n_ >= kMost)
                return false;
            k = &kinds_[n_++];
            *k = Kind{};
            k->type = type, k->count = count, k->start = start, k->ps = ps, k->at = at ? at : "?";
            slots_[Slot(count, start)].store(1, std::memory_order_relaxed);
        }
        ++k->asked[eye], ++k->askedAll[eye];
        if (out)
            ++k->out[eye], ++k->outAll[eye];
        return true;
    }
    // A picture ended: which kinds were asked for alike in both eyes and left out in one of them more than in the other. Returns how many; the first `most` in `events`.
    int Picture(uint32_t serial, Event* events, int most) {
        std::lock_guard lock(mutex_);
        int found = 0;
        for (int i = 0; i < n_; ++i) {
            Kind& k = kinds_[i];
            const bool alone = k.asked[kLeft] == k.asked[kRight] && k.out[kLeft] != k.out[kRight];
            if (alone) {
                ++k.alone, k.aloneLast = serial;
                if (static_cast<int>(k.alone) <= kAloneSaid && found < most)
                    events[found].kind = k, events[found].left = k.out[kLeft] > k.out[kRight], ++found;
            }
            for (int e = 0; e < 3; ++e)
                k.asked[e] = k.out[e] = 0;
        }
        return found;
    }
    int Count() {
        std::lock_guard lock(mutex_);
        return n_;
    }
    bool Get(int i, Kind& out) {
        std::lock_guard lock(mutex_);
        if (i < 0 || i >= n_)
            return false;
        out = kinds_[i];
        return true;
    }
    // Those not told of yet, one after another.
    bool NextNew(Kind& out) {
        std::lock_guard lock(mutex_);
        for (int i = 0; i < n_; ++i)
            if (!kinds_[i].told) {
                kinds_[i].told = true;
                out = kinds_[i];
                return true;
            }
        return false;
    }
    void Clear() {
        std::lock_guard lock(mutex_);
        for (int i = 0; i < n_; ++i)
            kinds_[i] = Kind{};
        n_ = 0;
        for (auto& s : slots_)
            s.store(0, std::memory_order_relaxed);
    }

private:
    static uint32_t Slot(uint32_t count, uint32_t start) { return (count * 2654435761u ^ (start * 40503u + (start >> 11))) % kSlots; }
    std::mutex mutex_;
    Kind kinds_[kMost];
    int n_ = 0;
    std::atomic<uint8_t> slots_[kSlots] = {};
};
inline Book g_book;

}  // namespace leftout
