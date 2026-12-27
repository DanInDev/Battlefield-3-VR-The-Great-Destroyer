#pragma once
// weapon.txt's words for every mounted gun (the Abrams' roof .50, the Humvee's M2, Swordbreaker's truck; docs/research/mounted_gun.md 20): each a repair of
// 2026-12-23, on without its line, 0 puts the old way back, live.
//   turretsteady   the gunner's arms in their place while their space goes from one whole metre to the next (seatdrive.h): no flicker while it drives or turns
//   turrethands    his own hands seen there: free at the controllers, closing on the handles as they take them (turrethands.h)
//   turrettrigger  either trigger fires while a hand holds the gun; one pulled at a handle takes it by itself (turrethold.h)
//   turrethold     a closed hand never loses the gun; a recenter throws none off (turrethold.h)
//   turretall      all of this at the Humvee's and the truck's guns too; 0: there the game's own hands and the mouse as before (roofgun.h)
//   turretcenter   he stands behind the gun, whatever way his hands turn it (turrethold.h)
//   turrethang     the arms on the gun hung on the gun itself, draw by draw, and never his own shoulders before the eyes (gunhang.h)
//   turretarms     with the muzzle well down the arms on the gun go to the player's own shoulders, the same in both eyes (heldarms.h)
//   turretpair     both drawings of an eye's arms, their depth and their colour, by one and the same build of the camera and the gun (seatbody.h, gunhang.h)
//   turretring     where the gun's ring stands read from the game's own list of the tank's parts, not guessed from its camera (ringread.h)
//   turretmetal    a hand that doesn't hold the gun stays outside its metal (turretmetaldata.h, roofhands.inc)
//   turretzero     the gunner's arms his own within 20 m of the level's zero too, where the origin of their space stays at it (armszero.h)
// Read from weapon.txt's whole text before its reader goes line by line; the lines are blanked out, so no other word finds itself in them.

#include <atomic>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace turretwords {

enum Word { kSteady, kHands, kHang, kTrigger, kHold, kCentre, kAll, kArms, kPair, kRing, kMetal, kZero, kWords };
inline constexpr const char* kNames[kWords] = {"turretsteady", "turrethands", "turrethang", "turrettrigger", "turrethold", "turretcenter", "turretall", "turretarms", "turretpair", "turretring", "turretmetal", "turretzero"};
inline constexpr bool kDefault[kWords] = {true, true, true, true, true, true, true, true, true, true, true, true};  // (without its line: the one place to change it)
inline std::atomic<bool> g_on[kWords] = {kDefault[0], kDefault[1], kDefault[2], kDefault[3], kDefault[4], kDefault[5], kDefault[6], kDefault[7], kDefault[8], kDefault[9], kDefault[10], kDefault[11]};

inline bool On(Word w) { return g_on[w].load(std::memory_order_relaxed); }

struct Words {
    bool on[kWords] = {kDefault[0], kDefault[1], kDefault[2], kDefault[3], kDefault[4], kDefault[5], kDefault[6], kDefault[7], kDefault[8], kDefault[9], kDefault[10], kDefault[11]};
};
inline Words Take(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        for (int i = 0; i < kWords; ++i)
            if (const char* at = weaponwords::WordAt(line, kNames[i])) {
                int v = 1;
                std::sscanf(at + std::strlen(kNames[i]), "%d", &v);
                w.on[i] = v != 0;
                std::memset(line, ' ', n);
                break;
            }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return w;
}
// The words as they are now (text null: no file). say(name, on): each that changed.
template <class Say>
void Read(char* text, Say say) {
    const Words w = Take(text);
    for (int i = 0; i < kWords; ++i)
        if (g_on[i].exchange(w.on[i], std::memory_order_relaxed) != w.on[i])
            say(kNames[i], w.on[i]);
}

}  // namespace turretwords
