#pragma once
// The list of fits1223.h: each magazine's hand redone, by the table it stands in for. (Included by fits1223.h alone.) How each was made and how it measures:
// docs/research/maghands-1223.md.

#include "fits1221.h"
#include "handmag.h"
#include "handpose.h"
#include "magposes.h"

namespace fits1223 {

namespace fitted {  // (the tables by the names of the ones they stand in for; m416.h: pouch.cpp's hold and hands.cpp's fingers)
#include "magposes/f1223/aek971.h"
#include "magposes/f1223/g3a3.h"
#include "magposes/f1223/kh2002.h"
#include "magposes/f1223/kh2002_carry.h"
#include "magposes/f1223/m16a4.h"
#include "magposes/f1223/m416.h"
#include "magposes/f1223/m4a1.h"
#include "magposes/f1223/mp7_carry.h"
#include "magposes/f1223/mp7x_carry.h"
#include "magposes/f1223/rpk.h"
#include "magposes/f1223/saiga12k.h"
#include "magposes/f1223/ump45.h"
}  // namespace fitted

struct Swap {
    const float* was;            // the table it stands in for, by where it lies
    const float* was1221;        // ... and the one that stands in for it with "fits1221"; null: none
    const float* hold;           // the gun's frame in the left glove's bind space, as that one
    const float (*fingers)[12];  // the glove's bones, as that one's
    const char* gun;
    float grab[3];               // its row's (skin.cpp): where the hand takes the seated magazine
};

inline constexpr Swap kSwaps[] = {
    {magposes::kM4a1Hold, fits1221::fitted::kM4a1Hold, fitted::kM4a1Hold, fitted::kM4a1Fingers, "M4A1", {0.0f, -0.133f, 0.461f}},
    {magposes::kM16a4Hold, fits1221::fitted::kM16a4Hold, fitted::kM16a4Hold, fitted::kM16a4Fingers, "M16A4", {0.0f, -0.136f, 0.464f}},
    {magposes::kAek971Hold, nullptr, fitted::kAek971Hold, fitted::kAek971Fingers, "AEK-971", {0.0f, -0.088f, 0.436f}},
    {magposes::kG3a3Hold, fits1221::fitted::kG3a3Hold, fitted::kG3a3Hold, fitted::kG3a3Fingers, "G3A3", {0.0f, -0.055f, 0.450f}},
    {magposes::kKh2002Hold, fits1221::fitted::kKh2002Hold, fitted::kKh2002Hold, fitted::kKh2002Fingers, "KH2002", {0.0f, -0.060f, 0.150f}},
    {magposes::kRpkHold, fits1221::fitted::kRpkHold, fitted::kRpkHold, fitted::kRpkFingers, "RPK", {0.0f, -0.100f, 0.460f}},
    {magposes::kSaiga12kHold, fits1221::fitted::kSaiga12kHold, fitted::kSaiga12kHold, fitted::kSaiga12kFingers, "Saiga-12K", {-0.002f, -0.069f, 0.461f}},
    {magposes::kUmp45Hold, nullptr, fitted::kUmp45Hold, fitted::kUmp45Fingers, "UMP-45", {0.0f, -0.120f, 0.461f}},
};

// A second hand for a magazine carried, its own given as it goes in: the thumb and the index (the KH2002's: the thumb) on the magazine's sides, the rest the hand's own (magclose.h).
struct Carry {
    const char* gun;             // its name, as a Swap's
    const float* hold;           // whose: its hand's hold as this word gives it, by where it lies
    const float (*fingers)[12];  // the glove's bones with those two on the magazine
    float open, shut;            // m from its seat: its own hand up to the one, this one from the other on
};
inline constexpr Carry kCarries[] = {
    // (The MP7's grip comes 7 cm down over the hand: with the fingers on the magazine they'd be in it nearer than that. Each mix between measured at its place: holdsweep's mix=.)
    {"MP7", magposes::kMp7Hold, fitted::kMp7CarryFingers, 0.052f, 0.073f},
    // (The long one's hand never gets to the grip: its two fingers only make room over the last of the way, as the other's.)
    {"MP7", magposes::kMp7xHold, fitted::kMp7xCarryFingers, 0.002f, 0.025f},
    // (The KH2002's thumb lies along the gun over its magazine, which is wider by 4 mm.)
    {"KH2002", fitted::kKh2002Hold, fitted::kKh2002CarryFingers, 0.048f, 0.070f},
};

// The M416's magazine (pouch.cpp, pouchfit.h).
inline constexpr const float (&kPouchHold)[12] = fitted::kM416Hold;
inline constexpr const float (&kPouchFingers)[handpose::kBones][12] = fitted::kM416Fingers;

}  // namespace fits1223
