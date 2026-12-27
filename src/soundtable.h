#pragma once

// Which clip is cut out of which of the game's waves, for the mod itself: the table stands in tools/gamesounds.cpp (g_cuts and g_modClips, where each
// cut's reasons are written beside it, and where the tests that hold the table read it), and src/soundtable.cpp takes that part of the file in as it stands.
// Pure.

#include <string>

namespace soundtable {

struct Row {
    const char* part = "";
    const char* shape = "";
    std::string name;  // the clip as it's played (sounds::Play): "bolt_an94", or its part alone for a cut that is no gun's own ("take")
    std::string wave;  // the game's wave, its whole name in lower case
    double from = 0.0, to = 0.0, pitch = 1.0, gainDb = 0.0;
    int take = 0;
    bool borrowed = false;  // another gun's sound, the gun having none of its own
};
// Every clip the mod plays, each name once, in the tool's order (gamesounds --list); of two cuts by one name the one the tool cuts.
int Count();
const Row& At(int i);
int Find(const char* name);  // its row, -1 when no cut is played by that name

}  // namespace soundtable
