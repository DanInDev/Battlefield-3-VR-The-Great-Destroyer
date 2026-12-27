#pragma once
// The use button in a vehicle's seat (weapon.txt "seatuse", on without a line; "seatuse 0": as before).
//
// The game has a key map of its own for each kind of vehicle, apart from the one on foot, and its use there is E till the player moves it on that vehicle's page
// of the controls (this PC's settings file holds no line of a vehicle's: they're written once changed). The mod presses the key the settings give for use on
// foot. With that one moved, to F say, a seat never had its E: the jet's canopy, its helmet display and its takeoff, the gunship camera's strike. The game waited
// there for good. So in a vehicle's seat E goes down and up with the player's own key.
// Header only, no game: tools/seatinputstest.cpp; src/input.cpp Press.

#include <atomic>

namespace seatuse {

constexpr bool kOnByDefault = true;
constexpr unsigned kE = 0x12;  // its scan code

inline std::atomic<bool> g_on{kOnByDefault};  // weapon.txt "seatuse"

// A press or a let-go of the use button (down): whether E goes the same way with it. key: the key it goes to (a scan code, 0 none); seat: he sits in a vehicle, or
// at the gunship's camera. held: E is down by this, and so comes up with the button wherever he is by then.
inline bool WithE(bool& held, bool down, unsigned key, bool seat) {
    if (down) {
        const bool goes = seat && key != kE && g_on.load(std::memory_order_relaxed);
        held = held || goes;
        return goes;
    }
    const bool was = held;
    held = false;
    return was;
}

// On foot, getting into a vehicle (a pickup with a gun on it, a tank) is an action of its own in the game's controls, ConceptChangeVehicle, on E as use is until the
// player moves one of them. With use alone moved, to the Up arrow, the mod pressed that beside Swordbreaker's pickup and the game never let him in (a player on
// 0.2.1, 2026-12-27). So on foot the key for vehicles goes down and up with use's where they differ. use, vehicle: the keys (0 none). alone: the vehicle's key is on
// another action on foot too, and this is a grip's squeeze: it would reload or walk each time, so there only the button itself presses it.
inline bool WithVehicle(bool& held, bool down, unsigned use, unsigned vehicle, bool seat, bool alone) {
    if (down) {
        const bool goes = !seat && !alone && vehicle && vehicle != use && g_on.load(std::memory_order_relaxed);
        held = held || goes;
        return goes;
    }
    const bool was = held;
    held = false;
    return was;
}
}  // namespace seatuse
