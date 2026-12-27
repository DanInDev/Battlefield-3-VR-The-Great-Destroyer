#pragma once
// The game's side of weapon.txt "hudplace": where the game puts the names and markers of the world (hudmarkers; the squad's names left out, hudnames) and the
// rounds its HUD shows (hudcount, with the corner panels shown alone), by hooks on four of its functions (hudplace.h's kPlaces). Nothing is hooked till a
// word wants it.

namespace hudgame {

// Once a Present, right after ammo::Update. Drawing thread.
void OnPresent();

}  // namespace hudgame
