#pragma once
// The level fixes at run time (levelfix.h has the rules and the reading; levelfix.cpp runs them): Operation Swordbreaker's laundry street door kept
// open from the fist fight's end, and (asked for on its own) the stretch's run-once triggers fired if the game's don't.
#include <cstdint>

namespace levelfix {

// weapon.txt "levelfixes 1": the door alone; "levelfixes 2": the stretch's triggers too; "levelfixes 0" off (oldfaults.cpp; without a line levelfix.h's
// kOnByDefault, the door alone).
void SetOn(bool on, bool triggers = false);
bool On();
// Wanted on the server's thread: on, the game's code as read (Prove), never faulted. pickups.cpp hooks the game's interaction update for it even with
// dropped guns off. Any thread.
bool Wanted();
// The server's thread (pickups.cpp's interaction hook, after the game's own update), the player's server soldier: the walk of the sub-levels every
// 250 ms, a look each tick, the rules, the game's own calls (at most one a tick), the notes for the log. Never throws; every read guarded.
void GameTick(uint32_t soldier);
// The render thread, each frame (xr_runtime.cpp, before pickups::OnFrame): the proofs once, what the server's thread noted said in the log.
void OnFrame();

}  // namespace levelfix
