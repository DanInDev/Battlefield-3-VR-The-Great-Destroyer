#pragma once
// The launchers' lane (2026-12-21), one switch for its three parts, all OFF by default (kOnByDefault, the one constant to flip):
//   1. the M320 under the rifle fired from its own grip alone, by either hand (m320pull.h);
//   2. the standalone M320 (Operation Guillotine's) broken open and loaded by hand (m320open.h);
//   3. a tube launcher's kick struck once its rocket has left, the look held on the hands' own line through it (launchkick.h).
// weapon.txt, read again within a moment of a change:
//   "launchers 1"        all three on ("launchers 0", or no line: as kOnByDefault has it)
//   "m320breakopen 1|0"  the second alone, whatever "launchers" says
// The first and the third have their own words in the files their code already reads, each over "launchers" when its line is there: freehands.txt
// "m320alone 1|0" (and "m320dry 1" for films), recoil.txt "launchaim 1|0" and "launchwait seconds". With no line and "launchers" off, everything is
// exactly as before it.
#include <atomic>

namespace launchers {

constexpr bool kOnByDefault = false;

inline std::atomic<bool> g_on{kOnByDefault};
inline std::atomic<int> g_breakOpen{-1};  // "m320breakopen": -1 no line

inline bool On() { return g_on.load(std::memory_order_relaxed); }
// A part's own word over the switch: said -1 (no line of its own) follows "launchers".
inline bool Pick(int said) { return said < 0 ? On() : said != 0; }
inline bool BreakOpen() { return Pick(g_breakOpen.load(std::memory_order_relaxed)); }

// skin.cpp's ReadWeaponSelection: a line of these words taken (true), and the read's end (a line taken away is its default again; a change logged).
bool TakeLine(const char* line);
void ReadDone();

}  // namespace launchers
