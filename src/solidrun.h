#pragma once
// The solid world in the game (solid.h has its rules, the owner's hard one first: only what's drawn is moved, and it never holds him back;
// docs/research/solid-world.md). hands.cpp gives it the gun and the free hands of each frame, as the hands have them, and moves what it draws by what comes
// back; ground.cpp casts its rays on the game's own thread; skin.cpp asks it where a shot starts.
//
// weapon.txt: "solidgun 0/1", "solidhands 0/1", "cornershots 0/1" (without a line: solid.h's defaults, a constant each), "solidlog 1", "cornertest right up
// [all]" (off without one); with one of the first two, "solidfloor 0" and "solidsoldiers 0/1/2" (solidwords.h).
// With every one off Any() is one relaxed load, and nothing else here is reached.

#include <cstdint>

#include "gunprofile.h"

namespace solidrun {

// The words from weapon.txt's whole text (before the reader cuts it into lines), "" with no file: a line that's gone is off again.
void ReadWords(const char* text);
// Whether a line is one of its own (the reader passes it over).
bool Taken(const char* line);

bool Any();

// The gun in hand this frame, once it's been kicked and before anything is hung on it. Called every frame hands::Update gets that far (a gun or none): the
// hands' own walls go by the same frame.
struct GunIn {
    uint32_t serial = 0;                                   // hands::Update's count: one missed, and everything starts afresh
    float seconds = 0.0f;
    const float *headPose = nullptr, *fromHead = nullptr;  // the head -> the room, and back
    bool scene = false;                                    // a scripted moment
    bool inHand = false;                                   // held (not lying, nor flying into a hand)
    bool busy = false;                                     // its reload: the gun is where the hands hold it
    const gunprofile::Profile* profile = nullptr;
    uint32_t id = 0;                                       // what's drawn: nothing's done unless the profile is that gun's
    const float* pose = nullptr;                           // its space -> the head's, as drawn
    const float* held = nullptr;                           // ... and as the hands hold it, before its kick (proneaim.h)
    const float (*eyes)[3] = nullptr;                      // both eyes in its space
    const float* grip = nullptr;                           // the trigger hand's place on it
    bool haveShoulder = false;                             // that hand's shoulder (the head's space)
    float shoulder[3] = {};
    const float* away[2] = {};                             // each tracked hand that isn't on it: its palm (the head's space), or null
    bool on[2] = {};                                       // each that is (solidhold.h's AtGun)
    bool idle[2] = {};                                     // each with nothing in it and nothing it works at: beside the gun, it goes with it
    int flyingTo = -1;                                     // none in a hand, one flying into this one
    bool shown = false;                                    // shown before the game's own is there (holsternow.h): the mesh known is still the gun before's
    bool together = false;                                 // what's in the hands is in both (a pistol, a mortar)
};
// True: move the drawn gun by move (the head's space). False: leave it as it is, to the bit.
bool Gun(const GunIn& in, float move[3]);

// The two hands, once their gloves are placed and before the arms are solved from them; after Gun, the same frame.
struct HandIn {
    bool free = false;                   // its own tracked glove, in nothing, on nothing
    bool holds = false;                  // ... with a magazine, a round, a grenade or the knife in it, on nothing: stopped alike, by lift (what it holds goes with it)
    bool knife = false;                  // ... the knife: no soldier stops it
    bool onGun = false;                  // it holds a gun, whichever that is (one the solid world doesn't know: the hand stays with it, not lifted)
    bool drawn = false;                  // its glove's place and fingers are known (all the rest here filled in), whatever it holds
    float onto = 0.0f;                   // how far that glove is eased onto the gun (0 where the hand is, 1 on it)
    const float* glove = nullptr;        // the glove's bind space -> the head's (the right's mirrored, so the left's spheres are its own)
    const float (*bones)[12] = nullptr;  // its fingers as posed (the left's layout)
    bool haveShoulder = false;
    float shoulder[3] = {}, palm[3] = {}, wrist[3] = {};  // the head's space
    float velocity[3] = {};                               // its controller's (the room's)
};
// lift: how far straight up onto the floor he's on the gun goes (0, with the hands on it), and the left hand and the right with what they hold (1, 2), in the
// head's space; it comes to move. (A hand that holds something: its push from a wall too, all by lift; so the whole of a reload at a wall.) False: none of the three, to the bit.
bool Hands(const HandIn in[2], bool moved[2], float move[2][3], float lift[3][3]);
// ... the last frame's, metres up in the world (0 the gun, 1 the left hand, 2 the right): what a thing let go of by them is drawn over its real place.
float Lift(int which);

// Where a shot starts (skin.cpp's ShotStart): d, from the game's eye to a point on the gun's sights' line (seen: the gun as the world's picture has it), put
// on this side of a wall it's through. Left to the bit where nothing's in the way, or nothing's known.
void ShotFrom(const float* seen, const float* point, const float* eye, float* d);
// The gun fired round a corner it can't be seen round: a hip shot's scatter (skin::HoldSpread). One relaxed load.
bool Blind();

// The shot's way in the gun's own data: there, a copy of a shot's data just read, as the game's own again where the mod turned it (before it's compared); and
// the way for this frame written. Nothing at all unless a way has been written ("cornertest"; "cornershots" once solid.h's kCornerWay says so).
void Straighten(uintptr_t place, float* there);
void WriteWay(uintptr_t place, const float* there, const float* seen, float up, float right);

// Once a frame (skin::Update): what's left of the frame's rays asked, the ways no longer wanted put back, the lines.
void Tick();

}  // namespace solidrun
