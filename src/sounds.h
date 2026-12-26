#pragma once

#include "handlesound.h"

#include <cstddef>

namespace sounds {

// weapon.txt's text at a read (null: no file): the sounds' own words taken out of it ("soundsinside": soundmake.h; "handsounds": handlevels.h).
void ReadWords(char* text);
// The player's settings file's text, whenever it's read (keybind.cpp): the mod's sounds follow the game's own sound volume in it (handlevels.h GameGain).
void ReadProfile(const char* text, size_t size);

// The game's own reload sounds, cut from a recording of its reload (tools/capture.cpp) into
// build\sounds\<name>.wav, played when the hands do the same by hand: "mag_out", "mag_in",
// "bolt" (the bolt going home), "charge" (the charging handle drawn back). pan: -1 left to 1
// right; the reloads play in the middle (user, 2026-10-30: not off to the gun's side). A file
// that isn't there plays nothing; a changed one is read again. Any thread.
void Play(const char* name, float pan = 0.0f);
// The same at its own loudness (gain: 1 as the clip was cut, 0-4) and speed (pitch: 1 its own, 0.5-2): the gear's sounds (src/gearsounds.cpp). soft: one of
// the rustles, that SincePlay doesn't count. Any thread.
void PlayAt(const char* name, float pan, float gain, float pitch, bool soft = false);
// A piece of it: from there on, so long (seconds of the clip's own), faded out over its last 40 ms (gunknock.h: a gun dropped falls over and strikes again;
// one in the hands doesn't). As soft. Any thread.
void PlayPart(const char* name, float pan, float gain, float pitch, float from, float seconds);
// A drawn handle's clip by what the handle does (handlesound.h): with "leverbuzz" its hit comes as the hands feel it; without, whole, as Play. Any thread.
void PlayHandle(const char* name, handlesound::When when);
// weapon.txt "leversound 1 <volume>": how loud every charging handle's and bolt's clip plays (gearrules::IsLever), 1 as they were cut. Any thread.
void SetLeverGain(float gain);
// weapon.txt "drysound": how loud the M320's and the shotguns' own dry clicks play (gearrules::IsDry), 1 as they were cut. Any thread.
void SetDryGain(float gain);
// ms since a clip was last asked for, the soft ones aside; ~0ULL none yet. Any thread.
unsigned long long SincePlay();
// That clip read from its file ahead of its first play (grenades.cpp: the M67's in a level, before its first take), on the sounds' thread in Play's
// order: nothing played, their output not started for it; its first play then reads nothing (a clip read already, its file not written since:
// nothing done). Any thread.
void Preload(const char* name);
// Whether that clip can be played: there, or being made in this very start (soundmake.h). Any thread.
bool Have(const char* name);
// Whether it can be played this very moment (Have says yes to one still being made: its play waits for it a moment).
bool Ready(const char* name);
// At the mod's start: the sounds' thread starts, finds where the game's own sound plays (the
// output with this process's sound on it) and starts there, so the mod's sounds are heard where
// the game's are (a Quest player's video, 2026-11-17: none of the mod's sounds); `say` gets the
// launch report's line naming that output. They follow the game's sound to another output.
void Begin(void (*say)(const char*));
// How many clips there are, whole, in build\sounds and the Windows user's own folder (%LOCALAPPDATA%\BF3 VR\sounds) together: each clip plays
// from whichever holds it (soundsdir.h, the rules both folders go by).
int Count();
// At the mod's start: every clip the mod plays, and the pieces of the game's own meshes it draws itself, made from the game's own files (gameDir, or bf3.exe's
// folder) by a thread of the mod's own, or taken as an earlier start kept them (soundmake.h). `line` gets the launch report's lines, `warn` its problems, each
// with what happened and the one thing the player can do. No other program is started: until 2026-12-22 build\gamesounds.exe did it.
void MakeMissing(void (*line)(const char*), void (*warn)(const char*), const wchar_t* gameDir = nullptr);
// Those pieces may still be made in this start: from MakeMissing's call till its thread is through with them, made, there already or not to be had. One
// not there after that isn't coming before the next start: nobody need look for it again.
bool PartsMaking();

}
