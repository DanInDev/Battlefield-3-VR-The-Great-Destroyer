#pragma once
// Three small gun details, each off till it has been tried in the headset, each its own weapon.txt word (this file's own reader, called by one line in
// skin.cpp's):
//   "magrounds 1"      magazines keep their own rounds (magrounds.h; ammo.cpp)
//   "chambercheck 1"   the charging handle eased back shows the round in the chamber, and let go forward again keeps it (chamberround.h; skin.cpp draws it)
//   "fireselect 1"     B tapped: the game's fire-mode key (fireselect.h; input.cpp)
// For filming them with nobody in the headset:
//   "chambertest MM"   a held gun's charging handle drawn that far, as "pull MM" does the M416's
//   "chamberplace X Y Z"  the round in the port moved by that many mm (left, up, forward), to find its place from the pictures
//   "fireselecttest N"    B's own tap N times, once a read of the file, half a second apart, with neither controller tracked
// Every line taken away is its default again at the next read.

#include <cstdint>

#include "chamberround.h"

namespace gundetail {

// weapon.txt's reader: before its lines, each line (true: it was one of these words), after them. No file: Begin and End alone.
void BeginWords();
bool WeaponLine(const char* line);
void EndWords();

// Any thread.
bool MagRounds();
bool ChamberCheck();
bool FireSelect();
float TestBack();  // "chambertest", metres; 0 none
// A tap of "fireselecttest" due now (one at a time, half a second apart).
bool TakeSelectTap(unsigned long long nowMs);

// hands.cpp, once a frame with the gun in the hands known (after its magazine's and its handle's step); render thread.
struct Frame {
    const char* shape = nullptr;  // its shape ("m416", "an94" ...); null: none worked by hand
    const char* name = "";        // for the log
    float back = 0.0f;            // its charging handle drawn this far (m)
    float toCharge = 0.045f;      // drawn this far and let go, it chambers
    bool counted = false;         // its rounds read: loaded as the mod counts them (the one the gun keeps with them)
    int loaded = 0;
    bool dry = false;             // its chamber empty till the handle's drawn (or its bolt locked back)
    bool magOut = false;          // its magazine out
    bool live = false;            // the chamber's round counted on its own, besides the one the gun keeps (leverfeel.h, "racklive")
    int handRounds = -1;          // the rounds in the magazine in a hand (ammo::MagHandRounds; -1 not known)
};
void Step(const Frame& f);

// skin.cpp, any thread.
// The round to draw in the port, how far back the bolt has it (m), and by how much it's moved ("chamberplace", m). False: none (the word off, the handle
// home, the chamber empty).
bool RoundInPort(float& back, float moved[3]);
// That magazine has no rounds: none drawn at its top. inHand: the one in a hand (the seated one as a hand draws it down likewise); else the seated one.
bool NoRounds(bool inHand);

}  // namespace gundetail
