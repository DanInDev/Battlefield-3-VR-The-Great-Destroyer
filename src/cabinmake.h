#pragma once

// The cabin's file made on the player's own PC from their own copy of the game (docs/research/tank-cabin.md): the tank's inside, the toy, the gloves and arms
// with their textures, turned into cabin space (cabinfile.h). Each piece is known by its SHA-1 as src/soundmake.h's are, read through src/gamefiles.h, never
// through another program. Offline test: cabinmaketest (its bytes against tools/cabindata.py's).

#include <cstdint>
#include <string>
#include <vector>

namespace cabinmake {

struct Setup {
    std::wstring game;                     // bf3.exe's folder
    std::wstring keep;                     // the mod's build folder: the file is kept in its "cabin" folder
    void (*log)(const char*) = nullptr;
    bool (*stop)() = nullptr;              // asked now and then: true gives up
};
// The file's bytes, looked at whole (cabinfile::Good): the kept one, or made now and kept. Empty: it couldn't be, and the log says why. Takes seconds the
// first time: on a thread of its own, below normal priority.
std::vector<uint8_t> Get(const Setup& setup);

}  // namespace cabinmake
