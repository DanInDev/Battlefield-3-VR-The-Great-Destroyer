#pragma once
// Claymores and C4 held and placed by hand in the game: src/chargerules.h's rules (pure, tools/chargetest.cpp) driven here (docs/research/charges.md).
// weapon.txt "heldclaymore 0/1" (on by default), "heldc4 0/1" (off); with both 0 nothing here reads, draws or presses anything. Render thread unless said.

#include <cstdint>

#include "handpose.h"

namespace charges {

struct HandIn {
    bool tracked = false, read = false, own = false, empty = false;
    float grip[12] = {};   // its grip pose, the room
    float glove[12] = {};  // its glove as the controller puts it, the room (the hand's bind space: pinhand.h Glove)
    float squeeze = 0.0f, trigger = 0.0f;
};
struct HandsIn {
    float dt = 0.0f;
    bool awake = false;    // free hands awake (empty hands with a charge up: NoteEmptyHands)
    bool frozen = false;
    HandIn hand[2];
    bool body = false;
    float neck[3] = {}, yaw = 0.0f;
    bool world = false;    // the room into the world: as grenades::HandsIn's
    float roomToArms[12] = {};
    int origin[3] = {};
};
struct HandsOut {
    bool busy[2] = {};     // that hand's squeeze is the charge's
    bool atChest[2] = {};  // that hand, empty, at the right chest with a charge to take
};
void Hands(const HandsIn& in, HandsOut& out);
void OnFrame();  // every frame, headset on or off: the game's charges, the placing under way

// Any thread.
bool Any();                // a word is on
bool Holding(int hand);    // that hand has a charge or the clacker
bool GearOff(int gear);    // emptyhands.h kGear's row is a charge whose word is off (the game's own arms with it, as before)
void NoteEmptyHands(int gear);  // empty hands are on for that row of kGear this frame (-1: not)

// input.cpp: the game's Fire this frame, down as its own rules have it (only the placing's own tap while a charge is the game's weapon in the player's
// hands); that tap alone (nobody in the headset); the C4's other fire (the clacker's lever).
bool FireNow(bool down);
bool Tap();
bool AltTap();

// What skin.cpp draws this frame: the charge in a hand (its glove's palm times hold), and those put down till the game's own are there.
constexpr int kPlacedMost = 5;  // (whackdown.h's kMost, and the first way's one)
struct Drawn {
    bool any = false;
    int item = 0;          // chargerules.h's Item
    int hand = -1;         // -1: none in a hand
    float hold[12] = {};   // the mesh on that hand's palm bone
    bool clacker = false;  // the C4's clacker, not its block: part each of its colour draw's bones on hold
    float part[10][12] = {};
    int placed = 0;
    float world[kPlacedMost][12] = {};  // each one's place (its size in it), its origin's whole metres taken off
    int origin[kPlacedMost][3] = {};
};
void DrawNow(Drawn& out);
// How much of a hand's fingers are the charge's (0-1); its fingers on it, each bone on its palm in the left glove's layout, and by how much they're to go
// in (lever: the clacker's squeezed ones, over the first by its lever), false none; the right's the game's own hand as drawn now instead ("chargehold
// live"): true with right filled (skin.h's rightFingers).
float GripShare(int side);
bool GripTable(int side, bool lever, float (*table)[12], float& share);
bool GameFingers(float (*right)[12]);
// A charge's key pressed with a gun up: the hands and the gun in them stay as they are till the game draws the gun again (grenades.cpp's ThrowViewHands and
// BridgeSwitch say so too: skin.cpp's and hands.cpp's way for a grenade's throw), ViewMs at most; the game's own charge isn't drawn meanwhile.
bool ViewHands();
// The claymore in the hand kept out of what it's pushed at (whackdown.h KeepOut): its hand's lift (hands.cpp's solidLift: the head's space; [1] the left hand's,
// [2] the right's, what it holds with it) made as much longer as the claymore needs. fromHead: the room -> the head; have: lift is filled in (else it's
// cleared). True: something was added. Tells whackrun where the head looks too. weapon.txt "chargesolid 0": never.
bool HoldOut(const float fromHead[12], float lift[3][3], bool have);
// The last claymore just put down, the gun not drawn again yet (0.4 s): hands.cpp keeps the hands the player's own, empty, through it (else the game's own
// arms show for that long, the claymore's reach still in them).
bool LastGone();
unsigned ViewMs();
// skin.cpp: the game's own right hand on its charge in a frame that drew both (its palm bone 32, bones 23-44, the charge's bone 0): said once, and kept
// for "chargehold live". WatchingHold: worth telling (a charge is the game's weapon and its word is on).
bool WatchingHold();
void NoteGameHold(int item, const float* palm, const float (*hand)[12], const float* body);

// weapon.txt: one line (true: it was one of ours); the words as with no line, before a read; the words taken, after it.
bool ReadWord(const char* line);
void BeginWords();
void EndWords();

}  // namespace charges
