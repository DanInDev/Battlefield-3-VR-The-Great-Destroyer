#include "filmrun.h"

#include <windows.h>

#include <atomic>
#include <cstring>

#include "camera.h"
#include "gamebuild.h"
#include "log.h"

namespace {

std::atomic<bool> g_maySkip{false}, g_onScreen{false};

enum class Checked { kNotYet, kGood, kBad };
Checked g_checked = Checked::kNotYet;
ULONGLONG g_lookAt = 0;
int g_looks = 0;

// The code at its places, once the build is known (the game decrypts its code as it starts: looked at again for a minute before it's given up).
bool CodeAsRead() {
    if (g_checked != Checked::kNotYet)
        return g_checked == Checked::kGood;
    const ULONGLONG now = GetTickCount64();
    if (!gamebuild::Known() || now < g_lookAt)
        return false;
    g_lookAt = now + 5000;
    const bool update = gamebuild::Current() == gamebuild::kUpdate1210;
    const uint32_t pointer = update ? filmsign::kInterface.now : filmsign::kInterface.old;
    const char* wrong = nullptr;
    uint32_t wrongAt = 0;
    for (const filmsign::Code& c : filmsign::kCodes) {
        const uint32_t at = update ? c.at.now : c.at.old;
        uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes], is[gamebuild::kMostBytes];
        const size_t n = gamebuild::ParseHex(c.bytes, want, mask, sizeof(want));
        bool same = n && camera::SafeRead(at, is, n);
        for (size_t i = 0; same && i < n; ++i)
            same = (is[i] & mask[i]) == want[i];
        if (same && &c == &filmsign::kCodes[0])
            same = std::memcmp(is + filmsign::kInterfaceIn, &pointer, 4) == 0;
        if (!same) {
            wrong = c.what, wrongAt = at;
            break;
        }
    }
    if (!wrong) {
        g_checked = Checked::kGood;
        Log("Film: the game's own word for a film found (its interface's object by %08X, +50 plays, +52 may be skipped)", pointer);
        return true;
    }
    if (++g_looks >= 12) {
        g_checked = Checked::kBad;
        Log("Film: the game's own word for a film can't be read (%s at %08X isn't as read): told by the pictures alone, 0.3 s in, with the soldier there", wrong, wrongAt);
    }
    return false;
}

}  // namespace

namespace filmrun {

filmsign::Game Read() {
    uint32_t object = 0;
    uint8_t b[4] = {};
    if (!CodeAsRead() ||
        !camera::SafeRead(gamebuild::Current() == gamebuild::kUpdate1210 ? filmsign::kInterface.now : filmsign::kInterface.old, &object, sizeof(object)) ||
        !object || !camera::SafeRead(object + filmsign::kPlays, b, sizeof(b))) {
        g_maySkip.store(false, std::memory_order_relaxed);
        return filmsign::Game::kUnknown;
    }
    const filmsign::Game told = filmsign::Told(b);
    g_maySkip.store(told == filmsign::Game::kPlays && b[filmsign::kMaySkip - filmsign::kPlays] != 0, std::memory_order_relaxed);
    return told;
}

bool MaySkip() { return g_maySkip.load(std::memory_order_relaxed); }

void SetOnScreen(bool on) { g_onScreen.store(on, std::memory_order_relaxed); }

bool Skippable() { return g_onScreen.load(std::memory_order_relaxed) && MaySkip(); }

}  // namespace filmrun
