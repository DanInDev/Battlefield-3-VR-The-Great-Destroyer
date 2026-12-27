// weapon.txt's words for the old faults, handed to what they switch (oldfaults.h).
#include "oldfaults.h"

#include "fardetail.h"
#include "levelfix.h"
#include "levelfixrun.h"
#include "log.h"
#include "pouchshade.h"
#include "unseen.h"

namespace oldfaults {

void ReadWords(char* text) {
    Words defaults;
    defaults.levelFixes = levelfix::kOnByDefault ? 1 : 0;
    defaults.pouchShade = pouchshade::kOnByDefault ? 1.0f : 0.0f;
    defaults.unseenHands = unseen::kOnByDefault ? 1 : 0;
    defaults.farDetail = fardetail::kOnByDefault ? 1.0f : 0.0f;
    const Words w = TakeLines(text, defaults);
    levelfix::SetOn(w.levelFixes != 0, w.levelFixes == 2);  // (each says so when it changes)
    pouchshade::SetWord(w.pouchShade);
    if (const int was = unseen::Mode(); unseen::SetMode(w.unseenHands), was != unseen::Mode())
        Log(unseen::Mode() ? "Untracked: on (weapon.txt unseenhands %d, or no line): a hand whose controller is lost isn't drawn, nor the gun it holds"
                           : "Untracked: off (weapon.txt unseenhands %d): a lost hand drawn as the game's own",
            w.unseenHands);
    if (fardetail::SetWord(w.farDetail)) {
        if (fardetail::Now() > 1.0f)
            Log("Far detail: on (weapon.txt fardetail): the eyes' models and ground picked %.2f times finer at a distance", fardetail::Now());
        else
            Log("Far detail: off (weapon.txt fardetail 0, or no line): the game's own");
    }
}

}  // namespace oldfaults
