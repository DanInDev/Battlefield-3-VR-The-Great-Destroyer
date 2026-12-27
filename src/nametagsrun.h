#pragma once
// nametags.h's rules at work on the game (weapon.txt "hudnames"): the hooks on the names' and the vehicles' triangles' own component. The drawing side is hudplacerun.cpp's.

#include "nametags.h"

namespace nametags {

// Once a Present (hudgame.cpp): the hooks tried the first time it's anything but kAsBefore; eyes: the HUD is laid into both eyes' pictures now (not the flat view, not "hudeye 0"), or all of
// it stays the game's own meanwhile; scene: a scripted one; log: weapon.txt "hudlog 1".
void OnPresent(Mode mode, bool eyes, bool scene, bool log);

}  // namespace nametags
