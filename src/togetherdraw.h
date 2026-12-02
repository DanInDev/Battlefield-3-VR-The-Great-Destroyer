#pragma once

// Drawing by hand on a server (issue #57): the owner's BF4-VR layout (2026-12-02) as places on the body (bodyzones.h, #56), a grip pressed at
// one drawing what the together kit carries there through the game's own switch (drawrules.h). Together mode only, and only with bf3vr.ini
// [together] holsters = 1 (default 0: nothing runs, nothing changes). The campaign's holsters (holster.h, hands.cpp) are untouched.
//
// Not yet here: the rifle let go of hanging on the sling and its draw from there (drawrules::ToSling, #61's hosting at a body place); the
// grenade at the chest (#54, #60); the knife's key in multiplayer (not known: its draw says "no switch" naming it).

#include <openxr/openxr.h>

namespace togetherdraw {

// Each frame after the hands' update (xr_runtime.cpp, beside the pose's publish), with the head the hands were placed from (the room's). Render thread.
void Update(const XrPosef& head);

}  // namespace togetherdraw
