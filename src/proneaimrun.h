#pragma once
// proneaim.h in the game: lying with an eye at the sights the ground turns the drawn gun about that eye instead of lifting it away (weapon.txt "proneaim 0/1/2",
// on without a line). solidrun.cpp hands it each frame before solid.h's own step of the gun and gives it its rays' answers; hands.cpp turns what it draws and
// the aim by it. One relaxed load where he isn't lying, or with the word off.

#include <initializer_list>  // (solid.h's own loops)

#include "solid.h"
#include "solidrun.h"

namespace proneaimrun {

// "proneaim 0/1/2" (2: the view stays where it is) out of weapon.txt's whole text (its line taken out); null: no file.
void ReadWords(char* text);

// Once a frame, f filled in and not yet stepped (solidrun::Gun): f's gun turned and lifted as it's going to be drawn, and what solid.h leaves to this. w: its
// world as of the last frame. back: the rays' answers come in with this frame, or null. on: the gun and the floor he's on are solid at all.
void Gun(const solid::World& w, solid::FrameIn& f, const solidrun::GunIn& in, const ground::FanAnswer* back, bool on);

// The same frame, after solid.h's step (hands.cpp's SolidGun): drawn turned as well, and move with the lift in it. moved: whether solid.h moved it. Returns
// whether it's anywhere else than the hands have it; turn: the turn in the gun's own space (x y z w), for the aim (w 1: none).
bool Put(float drawn[12], bool moved, float move[3], float turn[4]);

// The gloves on the gun as drawn (solidrun::Hands), for the next frame.
void Gloves(const solid::HandIn both[2]);

// Its rays after these, in what room the fan has; the count.
int Ask(ground::Segment* out, int count);

// The view up with it (proneaim.h's Prop): added to the head's move in the world this build (views.cpp); moved: whether there was one. Returns whether there is.
bool View(float move[3], bool moved);

// Whether the gun rests on the ground (the scope's steadying: scopeeaserun.cpp).
bool Rests();

}  // namespace proneaimrun
