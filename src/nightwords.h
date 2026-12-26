#pragma once
// weapon.txt's three words of Night Shift (docs/research/night-shift.md), read by skin.cpp's ReadWeaponSelection in one line (Take) and handed over at its
// end (Apply), and with no weapon.txt (a fresh Words applied): each on without its line, off with a 0 after it, on again with the line taken away.
//   "snipezoom 0"  the M40A5's zoom as before it (snipezoom.h): the left trigger zooms nothing with free hands, and nothing is done for the infrared signal; "snipezoom 2": on, a test's eye always at
//                  the scope of an M40A5 in a hand (signalscope.h)
//   "mp7x 0"       the MP7's extended magazine never worked by hand (mp7xrows.h): X held is the game's reload with it
//   "scriptgun 0"  the MP7 the level selects with every gun put away stays at its holster (scriptgun.h)
// Taken before the chain's "zoom", which would find itself in "snipezoom". Pure (tools/snipezoomtest.cpp).

#include <atomic>
#include <cstring>

#include "scriptgun.h"
#include "snipezoom.h"
#include "weaponwords.h"

namespace nightwords {

inline std::atomic<bool> g_mp7x{true};
inline bool Mp7x() { return g_mp7x.load(std::memory_order_relaxed); }

struct Words {
    bool snipeZoom = true, mp7x = true, scriptGun = true;
    bool snipeTest = false;  // ("snipezoom 2")
    static bool Word(const char* line, const char* word, bool& to) {
        const char* at = weaponwords::WordAt(line, word);
        if (!at)
            return false;
        for (at += std::strlen(word); *at == ' ' || *at == '\t';)
            ++at;
        to = *at != '0';  // (the word alone: on)
        return true;
    }
    static bool Two(const char* line) {
        const char* at = weaponwords::WordAt(line, "snipezoom") + std::strlen("snipezoom");
        while (*at == ' ' || *at == '\t')
            ++at;
        return *at == '2';
    }
    // The line is one of these words': taken.
    bool Take(const char* line) { return (Word(line, "snipezoom", snipeZoom) && (snipeTest = Two(line), true)) || Word(line, "mp7x", mp7x) || Word(line, "scriptgun", scriptGun); }
    // In force from now on; what each says of its change goes to say (the caller's log), nothing unchanged said.
    template <typename Say>
    void Apply(Say say) const {
        if (snipezoom::g_test.exchange(snipeTest, std::memory_order_relaxed) != snipeTest)
            say(snipeTest ? "Input: the M40A5 in a hand taken as with an eye at its scope (weapon.txt snipezoom 2: a test)" : "Input: the M40A5's scope test over");
        if (snipezoom::g_on.exchange(snipeZoom, std::memory_order_relaxed) != snipeZoom)
            say(snipeZoom ? "Input: the game's own M40A5 zooms by the other hand's trigger; the mod's shows its scope's own picture and has the game's zoom pressed for the infrared signal alone, if it must (weapon.txt snipezoom 1, or no line: the default)"
                          : "Input: the M40A5's zoom as before (weapon.txt snipezoom 0): the left trigger zooms nothing with free hands");
        if (g_mp7x.exchange(mp7x, std::memory_order_relaxed) != mp7x)
            say(mp7x ? "Held gun: the MP7's extended magazine by hand (weapon.txt mp7x 1, or no line: the default)"
                     : "Held gun: the MP7's extended magazine not by hand (weapon.txt mp7x 0): X held reloads it");
        if (scriptgun::g_on.exchange(scriptGun, std::memory_order_relaxed) != scriptGun)
            say(scriptGun ? "Holster: Night Shift's MP7, as the level selects it, into the hand he holds his guns with (weapon.txt scriptgun 1, or no line: the default)"
                          : "Holster: Night Shift's MP7, as the level selects it with every gun put away, at its holster (weapon.txt scriptgun 0)");
    }
};

}  // namespace nightwords
