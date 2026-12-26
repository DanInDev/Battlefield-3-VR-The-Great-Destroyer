#pragma once
// tipsonce.h in the running game: what's been shown is kept in %LOCALAPPDATA%\BF3 VR\tips_shown.txt, so a new version of the mod doesn't start over.
// In a build that has taught.h (what the player has been taught, the mod's own tips with it) that keeps it instead, by each lesson's first text id.

#include "tipsonce.h"

namespace tipsonce {

// weapon.txt's whole text before its reader's lines ("tipsonce", its lines taken out); no text: the default. Reader's thread.
void ReadText(char* text);
// What this PC has seen, read once as the tips' place is hooked.
void Load();
// The one question for a tip the game is about to build: whether it's shown, and what is new in it (Shown takes that once the game has built it: with its
// interface not up it builds none, and the tip comes again another time). Any thread, no file touched on it. taught.h answers
// in these two where it is there.
Verdict Ask(const Row* rows, int count);
void Shown(uint64_t teaches);

}  // namespace tipsonce
