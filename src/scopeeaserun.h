#pragma once
// scopeease.h in the game (weapon.txt "scopeease", on without a line): skin.cpp tells where a magnified sight's glass is on the gun in hand as its body is
// drawn; hands.cpp, once a frame, puts the tremble's steadying into the steer's turn and asks how far the sight slides back to the eye behind it
// (HandTargets::scopeSlide, which skin.cpp draws it by). ammo.cpp tells each gun's round, and a ray along the sight's line how far off what the cross is on
// is: the glass looks at where the round lands there. scopezoom.cpp and scopeview.cpp ask scopeease::On alone.

#include <cstdint>

#include "steer.h"

namespace recoilguns {
struct Row;
}

namespace scopeeaserun {

// "scopeease 0/1" out of weapon.txt's whole text (its line taken out); null: no file.
void ReadWords(char* text);

// A magnified sight drawn on the gun in hand (its body's draw): its glass at its own place in the gun's space, how far its line falls a metre along the
// gun's z, its power. gun: the gun's id as recoilrun::In's (its body's index count).
void NoteGlass(uint32_t gun, const float glass[3], float fall, float power);

// The gun as the hands hold it, for the steadying (hands.cpp, after the steer and the stock's turn).
struct Gun {
    const float* turn = nullptr;      // the trigger hand's turn of it (rows), its space -> the head's; s's turn comes after it
    const float* headPose = nullptr;  // the head -> the room (3x4 rows)
    bool twoHands = false;            // both hands hold it
    float seconds = 0.0f;
};
// s with the tremble taken out of its turn; s itself, to the bit, while no eye is at a scope or the word is off.
steer::Output Steady(const steer::Output& s, const Gun& gun);

// Once a frame, with the gun as it's drawn (kicked, moved off a wall): how far back along its line the sight goes (metres; 0 at its own place), and in aside
// how far to its right and up it stays with the eye. held: the pose the eyes were put into the gun's space by. moved: how far the solid world moved it this
// frame (it rests on something then).
float Slide(uint32_t gun, bool inHand, const float* held, const float* drawn, const float eyes[2][3], const float* moved, float seconds, float aside[2]);

// A gun in the soldier's slots (ammo.cpp, twice a second): its row, its firing data (a FiringFunctionData), its round's speed now. Its round's own drop is
// read there, by the game's reflection: Shot.ProjectileData at +0x98, a BulletEntityData's TimeToLive +0x78, Gravity +0xCC, InstantHit +0x105.
void NoteRound(const recoilguns::Row* row, uintptr_t fire, float speed);

}  // namespace scopeeaserun
