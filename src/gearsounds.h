#pragma once
// The empty gun's dry click, the gear's rustle and the charging handle's missing clacks, played from the game's own files (src/gearrules.h: the rules and
// weapon.txt's words "drysound", "gearsound", "leversound"; docs/research/gear-sounds.md). The dry click on by default, the rest off: each call then does
// nothing. The empty trigger's tap in the hand goes with the click, by its own word (leverfeelrun.h).
// Render thread.

#include <openxr/openxr.h>

#include "gearrules.h"

namespace gearsounds {

// In play on foot ("") or why not: no sound of these then, nor a pulse of leverfeelrun's.
const char* NotInPlay();
// weapon.txt's words as a read of it left them (skin.cpp's ReadWeaponSelection): said when they change.
void SetWords(const gearrules::Words& words);
// Once a frame, after hands::Update (xr_runtime.cpp): the rustle, and the M416's charging handle let go of short of chambering.
void Frame();
// A pull of the trigger that did nothing (input.cpp's FireButton, once a pull): the dry click, if the gun is empty. fresh: this pull has fired nothing yet.
void RefusedPull(bool fresh);
// The train pistol's trigger pulled with nothing in the chamber (input.cpp, before the hands hear of it): fresh as above.
void PistolPulled(bool fresh);
// ... and nothing for the pull to send home (hands.cpp's PistolRounds).
void PistolDryPull();
// A held gun's charging handle let go of (hands.cpp), drawn so far; whether far enough to chamber (the hands play that clack themselves); whether its bolt
// stays caught back (nothing springs home).
void LeverLet(float drawn, bool chambers, bool caught);
// A fresh magazine touched the old one too gently to knock it out (hands.cpp): its own gun's knock; false with leversound off (the old sound then).
bool MagazineTouched();

}  // namespace gearsounds
