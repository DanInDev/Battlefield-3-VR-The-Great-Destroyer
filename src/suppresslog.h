#pragma once
// How much enemy fire the game has gathered on the player's own soldier, for the log in together mode (#126: VU's event says "suppressed" hundreds of times a
// fight while the factor the guns read hardly ever leaves 0; Lua can't see what lies between the two).
//
// Read in build\vu_mem.exe, 2027-01-01 (docs/research/suppression.md). The server adds each near miss to a count of at most 65535 and sends it; the client keeps
// it in its soldier's suppression component. The weapons component is handed the address of that component's part at +0x18 (007B0277):
//   soldier    +0x35C  its weapons component (aimback.h; +0xB8 of it the soldier again)
//   component  +0xDC   what the guns ask (01045FE0)
//   asked      +0x38   the suppression's part: its table 020AED34, whose one entry (007A7980) gives the guns their number
//   part       +4 its data, +8 the count, +0xC seconds since a near miss last came, +0x10 a byte: past the high mark and not yet under the low one
//   data       +0x60 the high mark, +0x64 the low one (shares of 65535)
// Only read, never written. Header only, memory through the caller's reader: suppresslog.cpp runs it, tools/suppresslogtest.cpp checks it.
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

namespace suppresslog {

constexpr uint32_t kComponent = 0x35C, kOwner = 0xB8, kAsked = 0xDC, kPart = 0x38;
constexpr uint32_t kPartTable = 0x020AED34, kPartEntry = 0x007A7980;
constexpr uint32_t kFull = 65535;

struct Live {
    float gathered = 0.0f;  // the count as a share of its most
    float since = 0.0f;     // seconds since the last near miss
    float high = 0.0f, low = 0.0f;
    bool on = false;
};

// read(address, out, size): false where nothing can be read. False where any link isn't as read.
template <typename Read>
bool Take(Read&& read, uint32_t soldier, Live& out) {
    const auto word = [&](uint32_t at) {
        uint32_t v = 0;
        return at >= 0x10000 && !(at & 3) && read(at, &v, sizeof(v)) ? v : 0u;
    };
    const uint32_t component = soldier ? word(soldier + kComponent) : 0;
    if (!component || word(component + kOwner) != soldier)
        return false;
    const uint32_t asked = word(component + kAsked), part = asked ? word(asked + kPart) : 0;
    if (!part || word(part) != kPartTable)
        return false;
    const uint32_t data = word(part + 4);
    uint32_t count = 0;
    uint8_t on = 0;
    Live l;
    if (!data || !read(part + 8, &count, sizeof(count)) || !read(part + 0xC, &l.since, sizeof(l.since)) || !read(part + 0x10, &on, sizeof(on)) ||
        !read(data + 0x60, &l.high, sizeof(l.high)) || !read(data + 0x64, &l.low, sizeof(l.low)))
        return false;
    const auto share = [](float v) { return std::isfinite(v) && v >= 0.0f && v <= 1.0f; };
    if (count > kFull || on > 1 || !std::isfinite(l.since) || l.since < 0.0f || !share(l.high) || !share(l.low))
        return false;
    l.gathered = static_cast<float>(count) / static_cast<float>(kFull);
    l.on = on != 0;
    out = l;
    return true;
}

constexpr uint64_t kEvery = 10000;  // ms between two lines at the least

// What came since the last line: a line every ten seconds while fire comes near, none while none does (one more for suppression left over).
struct Tally {
    bool seen = false, open = false;
    float since = 0.0f, most = 0.0f;
    int came = 0;
    uint64_t at = 0, from = 0, onMs = 0;
};

// Once a frame with what was read (now in ms). True: words holds the line to log.
inline bool Step(Tally& t, const Live& live, uint64_t now, char* words, size_t size) {
    const uint64_t passed = t.seen && now > t.at ? now - t.at : 0;
    // (the count's word comes again with each near miss the server sends, several in one of its steps as one, and its seconds start over.
    // An explosion close by adds too.)
    const bool came = live.gathered > 0.0f && (!t.seen || live.since < t.since);
    if (!t.open && (came || live.on))  // (still suppressed from before the last line: its seconds belong in the next)
        t.open = true, t.from = now;
    t.came += came;
    if (t.open) {
        t.most = live.gathered > t.most ? live.gathered : t.most;
        t.onMs += live.on ? passed : 0;
    }
    t.seen = true, t.since = live.since, t.at = now;
    if (!t.open || now - t.from < kEvery)
        return false;
    std::snprintf(words, size, "near misses came %d times in %.0f s, %.0f%% gathered at the most; the game's mark is %.1f%%, till %.1f%%: %s%.1f s suppressed", t.came,
                  static_cast<double>(now - t.from) / 1000.0, 100.0 * t.most, 100.0 * live.high, 100.0 * live.low, t.onMs ? "" : "never past it, ",
                  static_cast<double>(t.onMs) / 1000.0);
    t.open = false, t.came = 0, t.most = 0.0f, t.onMs = 0;
    return true;
}

void Frame();  // once a frame, together mode only (suppresslog.cpp)

}  // namespace suppresslog
