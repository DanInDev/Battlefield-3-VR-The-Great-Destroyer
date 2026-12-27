#pragma once
// The stock to the shoulder in the game (stockhold.h has what it does and why it stays a help): hands.cpp gives it the steer's turn of the gun and takes it
// back a little steadier while the butt's at the shoulder; recoilrun takes its share of the climb. hands::Update's thread; the words the drawing thread's.
//
// weapon.txt, off without its line: "stockhold 1 [strength 0-1] [climb] [reach, cm]", "stocklog 1" (a line a second). With it off Steady is one relaxed
// load and gives the steer back as it was, to the bit.

#include <cstdint>

#include "steer.h"

namespace stockrun {

// The words from weapon.txt's whole text, taken out of it (null: no file).
void ReadWords(char* text);

struct Gun {
    const char* shape = nullptr;      // "m416", "smaw", a held gun's (skin::HeldShape); null: none that counts
    uint32_t id = 0;
    bool held = false;                // by its pistol grip
    int side = 1;                     // ... in this hand (0 left, 1 right)
    float seconds = 0.0f;             // since the last frame
    const float* grip = nullptr;      // that hand's place on it (its own space) ...
    const float* at = nullptr;        // ... and where that is (the head's space)
    const float* turn = nullptr;      // the gun as that hand alone holds it (its space -> the head's, 9)
    const float* headPose = nullptr;  // the head -> the room (12)
    const float* boxMin = nullptr;    // its body's box (a gun with no row of its own)
};
// The steer's turn with the stock's after it. in: what the steer was worked out from.
steer::Output Steady(const steer::Output& s, const steer::Input& in, const Gun& gun);

// The recoil's climb now, a share of the gun's own (1 but while shouldered in both hands with "stockhold 1 1 0.8").
float Climb();

}  // namespace stockrun
