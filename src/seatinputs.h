#pragma once
// The two rules for a player's own settings in the vehicles' seats, in the game: seatuse.h (weapon.txt "seatuse"), seatmouse.h ("seatmouse"). Both on without a line.

#include <atomic>

#include "handleap.h"
#include "log.h"
#include "seatmouse.h"
#include "seatuse.h"

namespace seatinputs {

// skin.cpp's read: the whole file's text, their lines taken out (null: no file).
inline void ReadWords(char* text) {
    const bool use = handleap::TakeWord(text, "seatuse", seatuse::kOnByDefault), mouse = handleap::TakeWord(text, "seatmouse", seatmouse::kOnByDefault);
    if (seatuse::g_on.exchange(use, std::memory_order_relaxed) != use)
        Log("Input: in a vehicle's seat the use button %s", use ? "presses the vehicles' own E too, where yours on foot is another key (weapon.txt seatuse 1, the default)" : "presses your key on foot alone (weapon.txt seatuse 0)");
    if (seatmouse::g_on.exchange(mouse, std::memory_order_relaxed) != mouse)
        Log("Vehicles: a mounted gun's and the jet's steering %s", mouse ? "begins by the player's own mouse sensitivity for vehicles where that's very low (weapon.txt seatmouse 1, the default)" : "begins with the count measured, whatever his setting (weapon.txt seatmouse 0)");
}

// keybind.cpp's read of the game's settings file (null, 0: not read just now).
inline void ReadProfile(const char* text, size_t size) {
    const float setting = seatmouse::Setting(text, size);
    if (setting < 0.0f || seatmouse::g_setting.exchange(setting, std::memory_order_relaxed) == setting)
        return;  // (not in the text, or the file being written: as it was)
    if (const double share = seatmouse::Share(setting); share < 1.0)
        Log("Vehicles: the game's mouse sensitivity for vehicles is %.3f in its settings, %.2f of the one the mod was measured with: a mounted gun and the jet's camera begin with %.2f of a count's "
            "turn (weapon.txt seatmouse 0: with all of it). If they follow you slowly, raise it in the game's OPTIONS, CONTROLS",
            setting, setting / seatmouse::kMeasured, share);
}

// The first time E went with the use button (input.cpp Press).
inline void SayE() {
    static std::atomic<bool> s_said{false};
    if (!s_said.exchange(true))
        Log("Input: in this seat the vehicles' own E goes down and up with your use key, which on foot isn't E (weapon.txt seatuse 1, the default)");
}

}  // namespace seatinputs
