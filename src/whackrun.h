#pragma once
// The claymores put down by hand, from the picture they're put down in till the game's own stand there: whackdown.h's rules driven in the game
// (docs/research/charges.md, section 8). src/charges.cpp calls it, on the render thread; the draws are told by whacksee.h.

#include <atomic>
#include <cstdint>

#include "whackdown.h"

namespace whackrun {

// weapon.txt: "whackdown 0/1", "whackstart <cm> <degrees> <m/s>", "chargesolid 0/1".
bool ReadWord(const char* line);
void BeginWords();
void EndWords();
const whackdown::Words& Now();  // this frame's (taken by Frame)

// One put down: its place, the held one's (the world), how far over the surface, what the surface is (ground.h's physics material and kind), how fast.
int Add(int side, const float point[3], const float normal[3], const float front[3], const float held[12], float gap, int physics, int what, float speed);
const whackdown::Put* Due();     // the oldest not asked of the game yet whose time it is (null: none)
void Asked(int id);              // the game's placing asked for it
void Out(int id);                // the count went down for it
void Drop(int id);               // the game places none: the copy goes
int Pending();                   // still counted as carried by the game
bool Any();
// Whether the next one, in a hand there (its place, the world), would be clear of those standing and of the last one's surface.
bool ClearFor(const float body[12]);
// Where the head is and looks (the world; look a unit): which of those standing can be in the picture.
void NoteLook(const float eye[3], const float look[3]);
// Every frame: the falling ones' landing (their knock), the game's own looked for, the copies gone as theirs stand. data: the ProjectileData the shot makes
// (0 not known); count: carried (-1 not known).
void Frame(float dt, uint32_t data, int count);
// The copies to draw: each its place in the world (its size in it), its origin's whole metres taken off. How many.
int Copies(float world[][12], int origin[][3]);

// The game's own draws of one, this frame so far by eye (whacksee.h).
inline std::atomic<bool> g_watch{false};
inline std::atomic<int> g_drawn[2];

}  // namespace whackrun
