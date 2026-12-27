#pragma once
// A gun's handles, bolts, lids and breeches felt in both hands, and the empty trigger's tap (leverfeel.h: the rules; docs/research/levers.md). hands.cpp,
// reload's bolt and gearsounds.cpp tell what happened, each in one line; the pulses of a frame go out together after hands::Update (Frame), one a hand, the
// strongest, never over recoil's own, never with its controller unseen, never in a scene, a fight, a seat or a pause. Render thread.
//
// weapon.txt (this file's own reader, called by one line in skin.cpp's):
//   leverbuzz 0/1 [strength 0.1 to 2]   the pulses, the trigger's tap with them; on by default. 0: the shotguns' own as before, nothing else
//   racklive 0/1                        a loaded gun's handle drawn to its end throws the chambered round out, and a gun keeps the one in its chamber as its
//                                       magazine goes; on by default. 0: as before
//
// Any sound that should go with a handle's end, its let-go, its slam or the empty trigger hooks onto Lever's answer or Tap: they're the one place each is
// known (gearsounds.cpp's dry click goes with Tap).

#include "leverfeel.h"

namespace leverrun {

void BeginWords();
bool WeaponLine(const char* line);
void EndWords();
bool On();  // "leverbuzz"

// A gun's handle this frame, as it's drawn (leverfeel.h's LeverIn; travel 0: none): what it came to, felt and said. Each part its own.
enum class Part { kRifle, kHeld, kSlide, kTube, kParts };
leverfeel::LeverOut Lever(Part part, const char* name, const char* shape, const leverfeel::LeverIn& in);

// What hits something with no handle drawn for it. hand: the one at work (-1: none), gunHand: the one holding the gun. False with the word off: whoever
// asks does what it did before.
enum class Hit { kRelease /* a bolt let go by its release, or by the magazine going home */, kLatch, kLidUp, kLidShut, kBreechOpen, kBreechShut, kPumpBack, kPumpHome };
bool Struck(Hit what, const char* shape, int hand, int gunHand);

// The trigger pulled on an empty gun, by the hand holding it: why, for the log. False with the word off.
bool Tap(const char* why, int hand = -1);

// Once a frame, after hands::Update: this frame's pulses sent.
void Frame();

}  // namespace leverrun
