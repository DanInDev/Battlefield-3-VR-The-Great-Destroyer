#pragma once

// The player's own gloves and arms in the tank's cabin (docs/research/tank-cabin.md): each bone's move for a frame's two hands, for the file's "arms" mesh
// (cabinfile.h), and where a hand sits on a thing it holds. Pure: no game, no Direct3D. Offline test: cabinhandstest.

#include "cabinfile.h"
#include "cabintypes.h"

namespace cabinhands {

constexpr int kMostBones = 64;

// From the file, once.
struct Rig {
    bool ready = false;
    int count = 0;                       // the file's bones
    int palm[2] = {-1, -1}, wrist[2] = {-1, -1}, elbow[2] = {-1, -1}, shoulder[2] = {-1, -1};
    int finger[2][5][3] = {};            // [side][thumb, index, middle, ring, little][from the palm outwards]
    float rest[kMostBones][12] = {}, inverse[kMostBones][12] = {};
    int parent[kMostBones] = {};
    int skeleton[kMostBones] = {};       // each bone's number in the game's own skeleton (seathands.h says what it is)
};
bool Make(const cabinfile::View& file, Rig& rig, void (*log)(const char*));

// A frame's bones: rows of 3x4, a rest vertex of the mesh into CABIN SPACE.
struct Bones {
    int count = 0;
    float m[kMostBones][12] = {};
    bool shown[2] = {};                  // an arm not shown: its bones' matrices are all zero
};
// Grip, trigger and thumb eased, one kept by the caller from picture to picture: a button is down or up, a finger isn't (the mod's other tracked hands go the same
// 0.35 of the way a picture). Without one the fingers are at once where the hands say, and nothing is remembered.
struct Eased {
    bool known[2] = {};                  // false: the next picture's as they are (a hand just shown starts so by itself)
    float grip[2] = {}, trigger[2] = {}, thumb[2] = {};
};
void Posed(const Rig& rig, const cabin::Hand (&hand)[2], const cabin::Pose& head, Bones& out, Eased* eased = nullptr, float seconds = 0.0f);

// How a tracked hand sits on its controller: the left glove's bind space into the left grip pose's axes (hands.cpp's g_leftOffset, rows of 3x4; the right hand has
// its mirror image). Until it is set: the mod's built-in one (cabinholds.h). A build\grip.txt has another: set it before anything below is asked, the holds are
// reckoned with it. False: a number that is none, nothing changed. On the thread that calls Posed.
bool SetLineUp(const float left[12]);

// The controller's grip pose that puts the hand on the thing, in the thing's own axes: the stick's (its foot at the origin, upright, cabin space's axes), the
// upper monitor's (its glass' middle at the origin), and the toy's place in the grip pose's axes. Fitted by tools/cabinholdfit.cpp on the player's own files,
// kept as numbers in cabinholds.h.
cabin::Pose OnStick(cabin::Side side);
cabin::Pose OnMonitor(cabin::Side side);
cabin::Pose ToyInHand(cabin::Side side);

}  // namespace cabinhands
