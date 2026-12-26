#pragma once
// A gun the level itself puts into the player's hands, come while every gun was put away (2026-12-21). By the holsters' rule the game's own switch leaves
// the new gun at its place till a hand takes it out (holsters "gameswitch stay"); Night Shift selects the MP7 for the sewer and again about 17 m before the
// car, which is in reach of a shot for 2.13 s: there it comes into his gun hand at once (Side), as with a gun held (holstertest KN2k) or "gameswitch hand".
// Only that kit's MP7 (its M40A5 carried too), only the game's own switch: never a pick, a draw, the knife's put-back, a gun the game gives back or a new
// life. weapon.txt "scriptgun 0": at its place, as before. Pure: hands.cpp's arrival asks it, tools/snipezoomtest.cpp S1.

#include <atomic>
#include <cstring>

#include "holster.h"

namespace scriptgun {

inline std::atomic<bool> g_on{true};

// The arrival as the holsters have it, whether the gun before was put away, the new gun's name and whether the kit has the M40A5.
inline bool IntoHand(const holster::ArriveOut& out, const holster::ArriveIn& in, const char* gun, bool m40) {
    return g_on.load(std::memory_order_relaxed) && out.arrival == holster::Arrival::kAtPlace && in.stowed && !in.lying && !in.take && !in.newLife && m40 && gun &&
           !std::strcmp(gun, "MP7") && out.event.what == holster::What::kCameAway && out.event.why == holster::Why::kNone;
}

// Whose hand: the one he last held a gun with (the holsters' KitSide), the other if that one isn't seen or has something in it.
inline int Side(const holster::Settings& s, const holster::ArriveIn& in, const holster::State& st) { return holster::KitSide(s, in, st); }

}  // namespace scriptgun
