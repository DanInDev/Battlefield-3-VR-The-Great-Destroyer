// The suns' and the lamps' flares as in the flat game: the words, the lock, the lines. flareshape.h has the why and the rule, ownglowrun.cpp the hook.
#include "flareshape.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdlib>
#include <mutex>

#include "lensfitrun.h"
#include "log.h"
#include "scopeview.h"
#include "weaponwords.h"

namespace flareshape {
namespace {

std::atomic<int> g_shape{kShape};
std::atomic<float> g_white{kWhite}, g_lamp{kLamp};
std::mutex g_mutex;
Done g_done;            // under g_mutex, as all to the empty line
bool g_broken = false;  // the table wasn't as read, or a fault: the game's own way from then on
bool g_said = false, g_saidSun = false, g_saidAhead = false;

std::atomic<uint64_t> g_seenAt{0};  // when a view's flares were last gone through (0: never)
std::atomic<bool> g_canAhead{false};

bool Guarded(uint8_t* drawer, const uint8_t* view, uint32_t kind, const Words& words) {
    __try {
        return Before(drawer, view, kind, words, g_done);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void GuardedAfter() {
    __try {
        After(g_done);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        g_done.parts.clear();
    }
}

// The number after a word that has a line of its own, the line taken out; none: byDefault, a word alone: alone.
float TakeNumber(char* text, const char* word, float byDefault, float alone) {
    float v = byDefault;
    for (char* line = text; line && *line;) {
        char* end = line + std::strcspn(line, "\r\n");
        const char kept = *end;
        *end = 0;
        if (const char* at = weaponwords::WordAt(line, word)) {
            const char* number = at + std::strlen(word);
            char* after = nullptr;
            const float n = std::strtof(number, &after);
            v = after == number || !(n >= 0.0f) ? alone : n;
            std::memset(line, ' ', static_cast<size_t>(end - line));
        }
        *end = kept;
        line = end + std::strspn(end, "\r\n");
    }
    return v;
}

}  // namespace

void ReadWords(char* text) {
    const int shape = std::clamp(static_cast<int>(TakeNumber(text, "flareshape", static_cast<float>(kShape), static_cast<float>(kShape))), 0, 2);
    const float white = std::min(TakeNumber(text, "whiteglare", kWhite, 1.0f), 1.0f), lamp = std::min(TakeNumber(text, "lampglare", kLamp, 1.0f), 1.0f);
    if (g_shape.exchange(shape, std::memory_order_relaxed) != shape)
        Log("Flares: %s (weapon.txt flareshape)", shape == 1   ? "as big and as round as in the flat game"
                                                  : shape == 2 ? "as big and as round as in the flat game, changing toward the edge as in its picture (2)"
                                                               : "as the game sizes them by its window (0)");
    if (g_white.exchange(white, std::memory_order_relaxed) != white)
        Log(white < 0.999f ? "Flares: the sun's own glow as small as it takes to add no more than %.2f of white 10 degrees beside the sun (weapon.txt whiteglare)"
                           : "Flares: the sun's own glow as big as the level has it (weapon.txt whiteglare %.0f)",
            white);
    if (g_lamp.exchange(lamp, std::memory_order_relaxed) != lamp)
        Log("Flares: a lamp's big glow at %.0f%% of its light (weapon.txt lampglare)", lamp * 100.0f);
}

bool Wanted() { return g_shape.load(std::memory_order_relaxed) != 0 || g_white.load(std::memory_order_relaxed) < 0.999f || g_lamp.load(std::memory_order_relaxed) < 0.999f; }

float White() {
    if (g_white.load(std::memory_order_relaxed) >= 0.999f || scopeview::Drawing())
        return 1.0f;
    // (Its size is seen to, round the game's making of it; where that isn't hooked, or its table wasn't as read: a fixed share.)
    const uint64_t seen = g_seenAt.load(std::memory_order_relaxed);
    return seen && GetTickCount64() - seen <= 1000 ? 1.0f : kNoHook;
}

void SetAhead(bool can) { g_canAhead.store(can, std::memory_order_relaxed); }

const float* Round::Ahead() const { return mine_ && (g_done.ahead[0] != 0.0f || g_done.ahead[1] != 0.0f) ? g_done.ahead : nullptr; }

Round::Round(uint8_t* drawer, void* view, uint32_t kind) {
    const bool ahead = g_canAhead.load(std::memory_order_relaxed) && lensfitrun::WholeAhead();
    if ((!Wanted() && !ahead) || !view || scopeview::Drawing())  // (the scope's own picture has the flat game's shape: its flares are right)
        return;
    g_mutex.lock();
    mine_ = true;
    g_done.ahead[0] = g_done.ahead[1] = 0.0f;
    if (g_broken)
        return;
    const Words words{g_shape.load(std::memory_order_relaxed), g_lamp.load(std::memory_order_relaxed), g_white.load(std::memory_order_relaxed), ahead};
    if (!Guarded(drawer, static_cast<const uint8_t*>(view), kind, words)) {
        g_broken = true;
        GuardedAfter();
        g_done.ahead[0] = g_done.ahead[1] = 0.0f;
        Log("Flares: the game's table of its lamps isn't as read: their sizes and light as the game has them from here on (flareshape)");
        return;
    }
    g_seenAt.store(GetTickCount64(), std::memory_order_relaxed);
    if (!g_saidSun && g_done.sun.there && g_done.sun.light > 0.2f) {
        g_saidSun = true;
        Log("Flares: the sun's own glow (the %s one) is %.0f degrees from its middle to its edge, %.1f times white in its middle; drawn %.0f degrees, so 10 degrees beside the sun it adds %.2f at the most "
            "(whiteglare)",
            g_done.sun.yellow ? "yellow" : "white", std::atan(g_done.sun.half) * 57.29578f, g_done.sun.light, std::atan(g_done.sun.half * g_done.sun.size) * 57.29578f, words.sun);
    }
    if (!g_saidAhead && g_done.lamps && Ahead()) {
        g_saidAhead = true;
        Log("Flares: a light's ghosts and halos laid through straight ahead, one direction for both eyes, not through the middle of a picture made for its own lens (this view's straight ahead: "
            "%.4f across and %.4f up from its middle, its half being 1)",
            g_done.ahead[0], g_done.ahead[1]);
    }
    if (!g_said && g_done.lamps) {
        g_said = true;
        Log("Flares: each part drawn %.3f as wide and %.3f as high as the game sized it for its window: round, and as big as in the flat game (%u lights in this view, %zu parts changed, %u dimmed; "
            "flareshape %d, lampglare %.2f)",
            words.shape ? g_done.width : 1.0f, words.shape ? g_done.height : 1.0f, g_done.lamps, g_done.parts.size(), g_done.dimmed, words.shape, words.lamp);
    }
}

Round::~Round() {
    if (!mine_)
        return;
    GuardedAfter();
    g_mutex.unlock();
}

}  // namespace flareshape
