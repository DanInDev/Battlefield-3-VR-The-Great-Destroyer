#pragma once
// The gun and the hands at other men's drawn bodies, in the game (solidmen.h has the rule and the word "solidmen"): the men near him read each picture, what they wear told by their draws, and what
// solidrun.cpp moves the gun and the hands by.

#include <cstdint>
#include <initializer_list>

#include "ground.h"
#include "solid.h"
#include "solidrun.h"

struct ID3D11DeviceContext;

namespace solidmenrun {

// solidrun.cpp's Gun, before solid::StepGun: the men near him this picture. eye: the game's (the world), or null.
void Look(const solid::FrameIn& f, const float* eye);
// The rays' answers: a soldier whose drawn body is known isn't met by them any more (his physics' body is thicker than he is).
void Answered(ground::FanAnswer& a, uint32_t self);
// ... and after it: the gun put on them. move: how far it goes (the head's space), added to; w's own push with it. on: the gun's word and the soldiers' (else only where they are is worked out, for the hands). True: it's to be moved.
bool Gun(solid::World& w, const solid::FrameIn& f, const solidrun::GunIn& in, bool on, bool moved, float move[3]);
// solidrun.cpp's Hands, last: each hand with nothing to do with the gun. A hand that holds something goes by lift (0: the gun's, 1 and 2 theirs), a free one by move. True: lift has something.
bool Hands(solid::World& w, const solid::FrameIn& f, const solidrun::HandIn in[2], bool moved[2], float move[2][3], float lift[3][3]);

// skin.cpp, each indexed draw of a palette's: a man's clothes. bones: the first matrix of the draw's own upload; null: it has none of this draw. Cheap: nothing unless a man near isn't known yet.
bool Wants(uint32_t count, uint32_t start);
void SawDraw(uint32_t count, uint32_t start, const float* bones);

}  // namespace solidmenrun
