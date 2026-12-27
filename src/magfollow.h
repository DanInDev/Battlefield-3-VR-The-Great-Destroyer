#pragma once
// A magazine in a hand while the game's own moves on the gun are followed (its own reload running, or its hands 6 cm off their rest on it). Then the gun's
// parts go as the game has them, and nothing else of a magazine was drawn: the one in the player's hand not at all ("Magazine: in a hand but not drawn: the
// game's own moves on the AS Val followed", 70 frames of 10 s, the whole time an empty one was held, 2026-12-21), so there was nothing to fall as it was let
// go of; and those lying on the ground were gone till the game was done ("2 at rest; 0 copies drawn in the second"). It takes the gun's hidden last round
// fired: the game then reloads by itself. Now the hand's is drawn at the hand by its last known seat in the gun as in every other pull, falls and lies like
// any other, and the lying ones stay. The gun's own meanwhile (skin.cpp, DrawHeldPart):
//   - hidden while the hand is drawing it out, and once it's out, as in the mod's own pulls: never a second one in the well the hand has just emptied;
//   - but as the game has it where the player asked for the game's own reload (X held) with no magazine in a hand: that reload is the game's, as ever;
//   - the game's spare one (a second magazine its reload brings) hidden with one in a hand;
//   - a belt gun's belt (the M249's, the M240's, the PKP's: a draw of its own) gone with its box from the well, never left hanging at the feed; and in the
//     hand while a hand has it (a box home by hand, its belt being laid).
// weapon.txt "magfollow 0": as before. Pure, header only: tools/handleaptest.cpp runs it.

#include <atomic>

#include "handleap.h"

namespace magfollow {

inline constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return g_on.load(std::memory_order_relaxed); }

struct In {
    bool magInHand = false;  // HandTargets::mag
    bool drawingOut = false; // the hand is rocking the seated one out (HandTargets::heldMagHidden)
    bool out = false;        // the mod has it out (g_magOut)
    bool asked = false;      // the game's own reload asked for by its key just now
    bool belt = false;       // a belt gun
    bool beltHeld = false;   // ... its belt in a hand (HandTargets::heldBeltHeld)
};
struct Now {
    bool hideSeat = false;   // the gun's own magazine not drawn
    bool hideSpare = false;  // nor the game's spare one
    bool drawHeld = false;   // the hand's drawn, by its seat
    bool hideBelt = false;   // the belt drawn nowhere
    bool drawBelt = false;   // ... where the hand has it (HandTargets::heldBeltBones)
};
inline Now Of(const In& f) {
    Now n;
    n.drawHeld = f.magInHand;
    n.hideSeat = f.drawingOut || (f.out && (f.magInHand || !f.asked));
    n.hideSpare = f.magInHand || n.hideSeat;
    n.hideBelt = f.belt && f.out && n.hideSeat;  // (not with the hand only closed on the box, as in the mod's own pulls)
    n.drawBelt = f.belt && f.beltHeld && !n.hideBelt;
    return n;
}
inline constexpr unsigned long long kAskedMs = 8000;  // the key let go of this long ago: the reload it asked for is over (ammo.cpp's own wait for one)

// True: it changed.
inline bool ReadWords(char* text) {
    const bool on = handleap::TakeWord(text, "magfollow", kOnByDefault);
    return g_on.exchange(on, std::memory_order_relaxed) != on;
}

}  // namespace magfollow
