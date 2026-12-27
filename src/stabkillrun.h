#pragma once
// The knife's stab that kills, at run time (stabkill.h: who dies of it and how; knifestab.h: when the point is in him). weapon.txt "knifestab".
#include <cstdint>

namespace knifestrike {
struct State;
struct In;
struct Out;
}  // namespace knifestrike

namespace stabkillrun {

// skin.cpp's reader: "knifestab 0/1", "knifestab look" (everything decided and said, nothing of the game's called), "knifestab test" (the stand-in's
// thrusts), "knifestabwait ms", "knifestabfire 0/1/2", "knifestabunarmed 0/1". True when the line was one of them. The file read (or none there): WordsEnd.
bool Word(const char* line);
void WordsEnd();

// On, and the game's code as read. The frame's thread.
bool On();
// The server's thread wanted for it (pickups.cpp hooks the game's interaction update for it even with dropped guns off). Any thread.
bool Wanted();
// The server's thread (pickups.cpp's interaction hook, after the game's own update), the player's server soldier, and whether the game targets a prompt on
// its Fire now (the stab stands aside; read there, so with dropped guns off too): a kill asked for made here, one a tick at most. Nothing asked: two loads.
void GameTick(uint32_t own, bool firePrompt = false);
// The render thread, each frame (xr_runtime.cpp, before pickups::OnFrame): the proofs once, what's to be said.
void OnFrame();

// The frame's thread, before Step: where the head faces in the world (seenFrom: the picture's head -> the world, 3x4; null: the aim can't be turned) and the
// aim's limit, degrees: the stab's own Fire is pressed only where the game can be aimed at him.
void Facing(const float* seenFrom, float limitDeg);
// The frame's thread, hands.cpp's KnifeStrikeStep. The knife in a hand: after the swing's step; its Out as the caller is to act on it: a strike held back a
// moment, or the stab's own Fire and aim in its place. Off: the swing's as it was.
knifestrike::Out Step(knifestrike::State& s, const knifestrike::In& in, const knifestrike::Out& swing);
// No knife in a hand (or all off): everything let go of. letGo: the hand opened (weapon.txt "knifefree"): whoever is dying of its stab dies all the same.
void Away(const knifestrike::In& in, bool letGo = false);
// Whether the strike just handed to input.cpp's tap is the stab's own (it presses with weapon.txt "knifestrike" off too), and whether a strike's tap pressed.
bool OwnFire();
// "knifestab test" on: input.cpp's KnifeAlone presses the stab's own Fire with nobody in the headset too.
bool Testing();
void Pressed(bool pressed);

}  // namespace stabkillrun
