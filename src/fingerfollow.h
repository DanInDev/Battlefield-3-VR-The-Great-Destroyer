#pragma once
// The fingers that follow the player's own (weapon.txt "fingerfollow", on without its line: the free hands' fingers open as they leave the controller and
// close as they touch it; "triggerfinger 1", off without: the finger off the trigger lies straight along the gun and curls on it as the trigger is touched
// and pulled; "thumbstill", on without: the thumbs still while he walks, whatever they roll over: thumbstill.h). Each at 0: that part as it was, bit for
// bit. The rules are fingerrules.h's, the gun's finger fingerpose.h's, where it lies fingeroff.h's or,
// for a gun without a row, fingerfit.h's once.
// What the controllers sense comes through six actions of the mod's own, bound at the start on every profile that has the paths (they can't be bound
// later; with both words off by default only if weapon.txt names one of them then). bf3vr.ini [controllers] finger_touches=0 leaves them out whatever
// weapon.txt says. The runtime's own finger joints (an Index's
// curls) only with finger_joints=1.

#include <cstddef>
#include <cstdint>

#include <openxr/openxr.h>

#include "fingerpose.h"

namespace fingerfollow {

// The words' defaults. ("fingerfollow" on for everyone since the thumbs are still, 2026-12-23; "triggerfinger" off until the owner's yes.)
constexpr bool kFollowDefault = true, kTriggerDefault = false;

// ---- weapon.txt (skin.cpp's reader) ----
// A line of it: true when it was one of these words (fingerfollow, triggerfinger, thumbstill, fingersense). null: the file is read (or gone): what its lines gave is
// put on, a word without a line at its default.
bool Word(const char* line);

// ---- The runtime (xr_runtime.cpp, input.cpp) ----
// The extension the joints need, to enable if the runtime offers it (offered: asked only when they're wanted); null when they aren't asked for or offered.
const char* JointsExtension(bool (*offered)(const char* name));
void JointsRefused();  // (the instance refused with it and made again without: none read)
void MakeActions(XrInstance instance, XrActionSet set);
// The suggestion as given with the touches added where the profile has them; refused, exactly as given; taken then, with fewer (fingertouches::InTurn).
XrResult Suggest(XrInstance instance, const XrInteractionProfileSuggestedBinding& info, const char* profile);
// Once a frame from the sync, the touches as the runtime has them now.
void Read(XrSession session, XrSpace base, XrTime time);
// ... then the thumbs, from the same sync. thumb: each on its stick as just read ([0] the left): with "thumbstill" on replaced by the thumb as it's to be
// drawn, its stick and all it can touch beside it as one, still while its stick is pushed. push, pull, squeeze: each hand's stick, trigger and grip;
// empty: nothing in it, on nothing (hands::HandBare).
void Thumbs(XrSession session, const XrAction onStick[2], const float push[2], const float pull[2], const float squeeze[2], const bool empty[2], XrTime time, bool thumb[2]);
bool ThumbStill();         // the word
bool ThumbHeld(int side);  // that thumb stays where it's drawn now, half way down too: its stick is pushed, or was till just now (false with the word off)
// The player's own thumbs up: his thumb off everything (its stick, every button, the pad, the rest) for a quarter second with that hand's grip and trigger
// closed, whatever the words say. False on a controller that can't feel a thumb, and while none is read.
bool ThumbUp(int side);
// That hand's controller can feel its thumb on all it has for one: without it there's never a thumbs up (a sign should name a button instead). False too
// where its buttons' touches weren't bound (finger_touches=0, a runtime that refused them): its stick alone would take a thumb on X for one in the air.
bool ThumbFelt(int side);
void Drop();  // the session and its instance gone (input::DropSession): what was made from them forgotten

// ---- The hands (hands.cpp) ----
// Once a frame before any of them is posed: each hand's own trigger and grip as the mod reads them.
void Step(const float pull[2], const float squeeze[2], float seconds);
// A free hand's fingers with what its controller senses (0 the left, 1 the right), by how much; nothing with the word off.
void Free(int side, handpose::Fingers& fingers, float squeeze, float by);
// How far the index is off its trigger with either word on (0 with both off): the launcher's under a rifle.
float IndexOff(int side);
// The trigger finger on this gun's pistol grip this frame, from the game's own right hand there (grip, its bones on the gun; null: not known yet, or the shape
// loaded isn't this gun's: a gun without a row waits).
// False with the word off: the finger as it was. busy: the game's own move plays: the finger back round the trigger. pull: the trigger's (0: bent already).
bool TriggerIndex(int side, uint32_t gun, const char* name, const float (*grip)[12], bool busy, float pull, fingerpose::Off& out);

}  // namespace fingerfollow
