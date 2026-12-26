#pragma once
// The pictures of the player's own controller, each in its moment (cardplay.h has the rules and the tables, cardshow.h draws them; weapon.txt "cardplay",
// "cardplaylog"). The hooks of the game's prompts and tips (gripprompts.cpp, controlwords.cpp) ask it first; Frame decides once a frame.

#include <atomic>
#include <cstdint>

#include "cardplay.h"

namespace cardplay {

extern std::atomic<bool> g_on;
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// The cards are drawn as they're asked for; false once one was asked for and not seen (they are off, or can't be drawn), till one is seen again: then the
// game's own lines and the older tips are there as before.
extern std::atomic<bool> g_drawn;
inline bool Drawn() { return On() && g_drawn.load(std::memory_order_relaxed); }
// A tip of the game's own waits for its card: none of the mod's own begins before it.
inline std::atomic<bool> g_waits{false};
inline bool Waiting() { return g_waits.load(std::memory_order_relaxed); }

// weapon.txt's whole text each time it's read, before its reader's lines (null: no file): its own lines are blanked out.
void ReadWords(char* text);

// Once a frame after tutorialrun::Step (the hands placed, the headset on).
void Frame();
// The controllers as read (input.cpp, each Sync), only while they're listened to.
extern std::atomic<bool> g_listens;
inline bool Listens() { return g_listens.load(std::memory_order_relaxed); }
void NotePads(const Pads& p);
// The game drew its red arcs: a hit came from there (overlay.cpp, whether they're left out or not). Any thread.
inline std::atomic<unsigned> g_hits{0};
inline void NoteHit() { g_hits.fetch_add(1, std::memory_order_relaxed); }

// A prompt of the game's own world it is about to draw (gripprompts.cpp TagHook, the game's thread, every frame it stands): words and name its text ids, foot:
// asked after the mod's own signs. True: its card stands there, and the game's own line is left out.
bool TakesPrompt(uint32_t words, uint32_t name, int action, bool foot);

// A tip the game is about to build (controlwords.cpp, the game's thread), its rows' text ids and actions: whether the cards have it, so that it isn't to be
// shown itself; and its cards wanted now (tipsonce.h says whether it's still new to him, and what in it: teaches, kept as shown once its card is seen).
bool TakesTip(const char* const* sids, int count);
void ShowTip(const char* const* sids, int count, uint64_t teaches);
// ... a tip of the lessons' (the tank's): they come at the next moment that fits, whatever tipsonce.h says. 1; 0 he knows them all; -1 it is none of those.
int AskLessons(const char* const* sids, int count);
// A quick-time event has the view to itself: a fist fight, the knife's stab, any trigger live in a scripted moment. Not every live trigger (input.h
// QteAnyLive): the levels ask their ordinary steps by the same triggers, the jet's whole checklist and Thunder Run's drive (Fire for 188 s of it), and those
// are what the cards are for. False while a card stands for what the game itself asks. Any thread.
bool QuickTime();
// ... for what draws the cards: whatever trigger is live is such an ordinary step, no reason to hold a card back. False with the cards off.
inline std::atomic<bool> g_plainSteps{false};
inline bool PlainSteps() { return g_plainSteps.load(std::memory_order_relaxed); }
void NoteGameTip();  // a tip of the game's stands there as the game has it

}  // namespace cardplay
