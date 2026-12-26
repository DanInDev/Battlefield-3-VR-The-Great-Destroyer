#pragma once
// A player's very slow mouse in the vehicles (weapon.txt "seatmouse", on without a line; "seatmouse 0": as before).
//
// The mounted guns and the jet's camera are turned by counts of the mouse, and how far a count turns them goes by the game's own mouse sensitivity for vehicles
// (GstInput.MouseSensitivityVehicle in the player's settings file). Their steering begins with the degrees a count measured at 1.4826 and learns the player's
// own from there, down to a fifth and up to five times; what answers with less than a tenth it takes for a game that has no mouse now. So with a tenth of that
// setting and less the gun hardly followed the hands, nor the jet's camera the head, for as long as he sat there.
//
// With under a quarter of it the steering begins nearer to it now. Nobody has measured that far down. The setting most likely goes straight into a count's turn,
// so this is made to be right by that, and no harm if a count turned as far as ever: what it begins with is never further than the learning's five times from either.
// Header only, no game: tools/seatinputstest.cpp steers the jet's camera and the mounted guns by it; src/seatinputs.h reads the file and the word.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

namespace seatmouse {

constexpr bool kOnByDefault = true;
constexpr double kMeasured = 1.482558;  // the setting the degrees a count were measured at
constexpr double kFrom = 0.25;          // of it: from here on nothing is changed, the learning has it
constexpr double kLeast = 0.21;         // never begun with less of a count than this

inline std::atomic<bool> g_on{kOnByDefault};  // weapon.txt "seatmouse"
inline std::atomic<float> g_setting{-1.0f};   // the player's own, -1 not known

// The setting in the game's settings file; -1: no such line, or cut off in the middle of its number (the file is being written).
inline float Setting(const char* text, size_t size) {
    static constexpr char kKey[] = "GstInput.MouseSensitivityVehicle ";
    const std::string all(text ? text : "", text ? size : 0);
    const size_t at = all.find(kKey);
    if (at == std::string::npos || (at && all[at - 1] != '\n'))
        return -1.0f;
    const std::string rest = all.substr(at + sizeof(kKey) - 1, 24);
    float v = -1.0f;
    return rest.find_first_of("\r\n") != std::string::npos && sscanf_s(rest.c_str(), "%f", &v) == 1 && std::isfinite(v) && v >= 0.0f && v <= 100.0f ? v : -1.0f;
}

// What the steering begins with, as a part of the degrees a count measured: 1 with the setting not known or not slow.
inline double Share(double setting) {
    const double r = setting / kMeasured;
    return !(setting >= 0.0) || r >= kFrom ? 1.0 : std::clamp((std::min)(std::sqrt(r), 4.5 * r), kLeast, 1.0);
}
inline double Start() { return g_on.load(std::memory_order_relaxed) ? Share(g_setting.load(std::memory_order_relaxed)) : 1.0; }

}  // namespace seatmouse
