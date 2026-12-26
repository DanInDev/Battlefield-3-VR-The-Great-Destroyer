#pragma once
// A dropped gun's own body on the floor moved with the hand that took it (weapon.txt "floorgrab 2": floorgrab.h), till the game draws the gun in the hand.
// The client asks 0084A7C0 where a pickup's body is each time it draws it; while a gun is carried the answer for that one pickup is the hand's. Hooked the
// first time "floorgrab 2" is on, its 1150 bytes as read (gamebuild.h), never before; passed through with two reads of a flag while nothing is carried.
// Seen in the game 2026-12-22: the body is drawn at the hand, 28 ms after the squeeze till the game's own gun is there.
//
// A swap (floorswap.h): the pickup keeps the taken gun's body too, and gets the gun given up for it after: only the taken one's kind is ever carried or
// put out of sight, never the one that comes into the pickup then. That one is drawn where the mod's copy of it lies from its first draw on, and its draws
// there are counted (Watch, Lies), till the client has it there by itself.

namespace floorcarry {

// Render thread, each frame: the hook put in once "floorgrab 2" is on and the game's pickups are up.
void OnFrame(bool wanted, bool pickupsHooked);
bool Ready();
// The pickup of this blueprint drawn within 0.2 m of drawn (its frame in the world, rows: rotation | translation) is carried from now.
void Begin(unsigned blueprint, const float* drawn);
// ... or out of sight from now: a swap's, whose gun the mod shows in the hand by its kept draws. Once they have been drawn there, never before: told as the
// take was asked, the gun was nowhere for two or three pictures (seen in the game 2026-12-22, build 51: four takes of five).
void PutUnder();
// Where the hand has it now (the world); each frame. (Carried only.)
void Move(const float* world);
// Its gun is in the hand: the body is put out of sight till the game has taken it off the ground, or put another gun in its pickup (or 2 s). landed false
// (the take came to nothing): it lies where it lay, from the next draw.
void End(bool landed = true);
// The pickup hasn't got the gun given up yet: what's out of sight stays so, 2 s from the last of these; and it has, the client too: nothing of it is out of
// sight any more (the one given up may be of the very kind taken).
void Wait();
void Done();
// Drawn moved (or put out of sight) since Begin: times.
unsigned Moved();
// The gun given up is in the game's own pickup, and its copy lies there (drawn, the world): from now that pickup's draws of its blueprint are drawn there and
// counted. (The pickup never drawn since the take: its draws within so many metres of there are only counted.) blueprint 0: its copy has gone: drawn there
// on till the client has it there by itself (floorswap.h's HeldShare).
void Watch(unsigned blueprint, const float* drawn, float within);
// Where its copy lies now; each frame it's there.
void Lies(const float* drawn);
unsigned Watched();

}  // namespace floorcarry
