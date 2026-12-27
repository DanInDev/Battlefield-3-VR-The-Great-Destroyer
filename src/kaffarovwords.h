#pragma once
// weapon.txt's words of Kaffarov's lane, read in one place (skin.cpp's reader calls these three): "lightbutton", "lightclick", "lightbuttontest"
// (lightbutton.h), "kitshoulders" (kitshoulders.h), "rx01guns", "m145sight", "irnvsight" (moresights.h), "sprintlatch" and "sprintlatchtest"
// (sprintlatch.h), "fightguard" (fightgap.h). Without its line each is as its own constant says ("irnvsight" on while "thermal" is, as it is with no line;
// "lightclick" does nothing without "lightbutton"), and so again at the next read once its line is gone. Each change is said once in the log.

#include "fightgap.h"
#include "kitshoulders.h"
#include "lightbutton.h"
#include "log.h"
#include "moresights.h"
#include "sprintlatch.h"
#include "thermallook.h"

namespace kaffarov {

struct Words {
    lightbutton::Words light;
    bool kits = kitshoulders::kOnByDefault;
    moresights::Words sights;
    bool sprint = sprintlatch::kOnByDefault;
    int sprintTest = 0;
    bool fightGap = fightgap::kOnByDefault;
};
inline Words g_words;

inline void BeginWords() { g_words = Words{}; }
inline bool WeaponLine(const char* line) {
    return lightbutton::ReadWord(line, g_words.light) || kitshoulders::ReadWord(line, g_words.kits) || moresights::ReadWord(line, g_words.sights) ||
           sprintlatch::ReadWord(line, g_words.sprint) || sprintlatch::ReadTest(line, g_words.sprintTest) ||
           fightgap::ReadWord(line, g_words.fightGap);
}
inline void EndWords() {
    const Words& w = g_words;
    if (lightbutton::g_mode.exchange(w.light.mode) != w.light.mode)
        Log("Light button: %s (weapon.txt \"lightbutton %d\")",
            w.light.mode == 0   ? "off"
            : w.light.mode == 1 ? "on: the free hand's trigger at the held gun's light or laser presses the game's own key for them"
                                : "on: the free hand's trigger at the held gun's light or laser, or the front hand's trigger tapped, presses the game's own key for them",
            w.light.mode);
    lightbutton::g_click.store(w.light.click);
    lightbutton::g_tests.fetch_add(w.light.tests);  // (each read of the file with its line: that many presses more)
    if (kitshoulders::g_on.exchange(w.kits) != w.kits)
        Log("Kit shoulders: %s", w.kits ? "on: a script's kit onto the shoulders, the gun it hands over in the hand at once (weapon.txt \"kitshoulders 1\")"
                                        : "off, as before (weapon.txt \"kitshoulders 0\")");
    if (sprintlatch::g_on.exchange(w.sprint) != w.sprint)
        Log("Sprint: %s", w.sprint ? "one click of the left stick keeps it on till the stick eases back (weapon.txt \"sprintlatch 1\")"
                                   : "on only while the left stick is held in, as before (weapon.txt \"sprintlatch 0\")");
    if (w.sprintTest)
        sprintlatch::g_testOwed.store(w.sprintTest);
    if (fightgap::g_on.exchange(w.fightGap) != w.fightGap)
        Log("QTE fight: %s", w.fightGap ? "the wrong keys held back between a fight's prompts too (weapon.txt \"fightguard 1\")"
                                        : "the wrong keys held back only while a prompt is up, as before (weapon.txt \"fightguard 0\")");
    const auto sight = [](std::atomic<bool>& now, bool to, const char* name, const char* word) {
        if (now.exchange(to) != to)
            Log("Scope: %s: %s (weapon.txt \"%s %d\")", name, to ? "on: its lens, from the game's own files" : "off: as the game draws it", word, to ? 1 : 0);
    };
    sight(moresights::g_rx01, w.sights.rx01, "the RX01 on the SCAR-H and the M27 IAR", "rx01guns");
    sight(moresights::g_m145, w.sights.m145, "the M145", "m145sight");
    const bool look = thermallook::g_on.load(std::memory_order_relaxed);  // (read before this one's words: the night sight's own look wants its lens)
    sight(moresights::g_irnv, w.sights.irnv || look, "the IRNV on dropped guns", look ? "thermal" : "irnvsight");
}

}  // namespace kaffarov
