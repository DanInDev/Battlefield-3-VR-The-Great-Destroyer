#pragma once
// buzzplan.h's rules run: which runtime and which controller each hand has, input.cpp's Buzz asking what to send, the ticks that wait, the hello pulse
// with its line in the log, the hint about a SteamVR binding without vibration, and a profile's bindings kept path by path where a runtime refuses one of
// them (so that neither its controls nor its vibration are lost for one path). Its own state alone: tools/buzzxrtest.cpp runs it against the pretend
// headset, every profile in turn. Buzz may come from any thread; the rest from the render thread's Sync.

#include <openxr/openxr.h>

#include <initializer_list>
#include <vector>

#include "buzzplan.h"

namespace buzzrun {

void SetRuntime(const char* name);  // xr_runtime.cpp: as the runtime names itself, once the instance is made
void SetVibration(float scale);     // bf3vr.ini [controllers] vibration: 0 none, 0.5 half as strong, 1

// weapon.txt (skin.cpp's reader): the whole text at once ("" with no file), then whether a line was one of these words'.
void Read(const char* text);
bool Own(const char* line);

// The bindings a profile took (input.cpp's SuggestOnce), and the ones it refused: all of a profile's tries together are kept, and Rescue, after the last
// of them, finds the paths the runtime won't have, one at a time, and leaves only those out. haptics: the two vibration actions, tried first. A try
// taken without them after one with them was refused: each hand's alone beside what was taken. last: how the bindings left are given in the end (input.cpp:
// fingerfollow::Suggest, which adds the fingers' touches, as to every try).
// True: the profile's bindings are in after all, or a hand's vibration beside them (hands: whose, bit 0 the left, bit 1 the right). A profile it doesn't
// know: four calls, false.
using SuggestAs = XrResult (*)(XrInstance instance, const XrInteractionProfileSuggestedBinding& info, const char* profile);
void NoteAccepted(XrPath profile, const XrInteractionProfileSuggestedBinding& info);
void NoteRefused(XrPath profile, const char* name, const std::vector<XrActionSuggestedBinding>& bindings);
bool Rescue(XrInstance instance, const XrAction (&haptics)[2], SuggestAs last, XrPath& profile, int& hands);
void ForgetRefused();

// A hand's controller as the runtime names it, whenever it changes (input.cpp's NoteBuzzProfile): the rule its pulses go by from here, said.
void NoteProfile(XrInstance instance, int side, XrPath profile);
// The runtime names no source for that hand's vibration. True on SteamVR, which names none whatever the binding: said so, and the binding judged by its own
// file instead (buzzsaved.h: SteamVR's settings and the binding a player chose there, read only, once a start for each controller), or, where that can't
// be read, by its inputs (asOld: inputs the mod has had for as long as the vibration and this profile's bindings hold; null ones are skipped). One without
// the vibration: the hint. One nobody can tell about: said so, never that it's there.
bool NoSource(XrSession session, int side, XrAction trigger, std::initializer_list<XrAction> asOld);
void Drop();  // the session and its actions gone (input::DropSession)

// A pulse asked for (input::Buzz): made the one to send. False: none now (it waits for the last tick's end, or the player wants none at all).
// scale: a player's own word for its strength, in the amplitude already (buzzplan.h's Strength).
bool Take(int side, buzzplan::Kind kind, float& amplitude, float& seconds, float& hertz, float scale = 1.0f);
float Least(int side);  // that hand's shortest pulse by its rule now, s (0: as asked)
bool Due(int side, float& amplitude, float& seconds, float& hertz);  // each frame: the tick that waited, at its turn
// Each frame with the controllers read: the hands to give the hello pulse now (bit 0 the left, bit 1 the right); then what the runtime said to each.
int HelloDue(bool left, bool right);
buzzplan::Pulse HelloPulse(int side);
void SayHello(XrInstance instance, XrSession session, int hands, const XrAction (&haptics)[2], const XrResult (&results)[2]);

}  // namespace buzzrun
