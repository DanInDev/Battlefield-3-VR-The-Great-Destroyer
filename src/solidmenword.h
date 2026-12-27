#pragma once
// weapon.txt "solidmen 0/1 [log]" (solidmen.h; log: a line a second for each hand near a man, how far it is from him and what holds it): alone here, so that who only reads the word doesn't take in the soldiers' tables.

#include <atomic>
#include <cstdio>
#include <cstring>

#include "log.h"
#include "weaponwords.h"

namespace solidmen {

// ---- Its word ----
constexpr int kDefault = 1;
inline std::atomic<int> g_mode{kDefault};
inline std::atomic<bool> g_log{false};
inline bool On() { return g_mode.load(std::memory_order_relaxed) != 0; }
struct Words {  // skin.cpp's ReadWeaponSelection: one call a line, one after the last; Words{}.Done() with no file
    int mode = kDefault;
    bool log = false;
    bool Read(const char* line) {
        const char* w = weaponwords::WordAt(line, "solidmen");
        if (!w)
            return false;
        int n = 1;
        sscanf_s(w + 8, "%d", &n);
        mode = n != 0, log = std::strstr(w, " log") != nullptr;
        return true;
    }
    void Done() const {
        g_log.store(log, std::memory_order_relaxed);
        if (g_mode.exchange(mode, std::memory_order_relaxed) != mode)
            Log("Solid men: %s (weapon.txt solidmen %d%s)", mode ? "the gun and the hands held at a man's body as he's drawn" : "the gun and the hands stopped by the physics' one upright body for a man",
                mode, mode == kDefault ? ", the default" : "");
    }
};

}  // namespace solidmen
