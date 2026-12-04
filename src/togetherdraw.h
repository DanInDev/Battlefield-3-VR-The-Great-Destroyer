#pragma once

// Drawing by hand on a server (issue #57): the owner's BF4-VR layout (2026-12-02) as places on the body (bodyzones.h, #56), a grip pressed at
// one drawing what the together kit carries there through the game's own switch (drawrules.h). Together mode only, and only with bf3vr.ini
// [together] holsters = 1 (default 0: nothing runs, nothing changes). While it's on, the campaign's shoulder holsters (holster.h) answer nothing
// on a server, and a squeeze made at a place is the draw's alone: the free hand's use-key tap (hands.cpp, usepoint.h) skips it (BF4-VR
// holsters' grip claim).
//
// Not yet here: a weapon let go of doesn't hang on the sling or the hip (#35's goal, drawn there by #55 step 1 on #61's hosting), so it stays
// the game's current weapon and a grab at its place does nothing ("already in the hand"); the grenade at the chest (#54, #60); the knife's key
// in multiplayer (#41: not known, its draw says "no switch" naming it). A right-handed body: this fork has no left-handed setting yet.

#include <openxr/openxr.h>

namespace togetherdraw {

// Together mode with [together] holsters on.
bool On();

// Each frame at the start of the hands' update (hands.cpp), with the head the hands are placed from (the room's), so a squeeze at a place is
// known before the hands' own paths see it. Render thread.
void Update(const XrPosef& head);

// The hand's last squeeze began at a place on the body (side 0 left, 1 right): it's the draw's, not the use key's. Render thread.
bool ClaimsGrip(int side);
// The body's yaw the zones go by (bodyzones::Zones: it follows the head's past the slack), while Update has run with a head in the last 0.5 s: the
// slung primary hangs by it (#55, hands.cpp SlingStep), so it hangs where a grab at the sling draws it. False: none. The render thread's.
bool BodyYaw(float& yaw);

// weapon.txt "drawtest N" (0 off): the bench's made-up head and gun hand at place N (bodyzones Config order: 1 the sling, 2 the right hip, 3 the
// left chest, 4 the right shoulder, 5 the left), the grip pressed there once 0.3 s after; a new N (or 0 between) for the next.
void SetBench(int place);

// Every frame from the Present hook (xr_runtime.cpp OnPresent): the bench's made-up draw and the wait that follows it. Nothing while off, nor
// while a headset session's frame loop feeds Update. Render thread.
void Bench();

}  // namespace togetherdraw
