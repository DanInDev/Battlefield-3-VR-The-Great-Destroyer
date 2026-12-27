#pragma once
// controlwords.h's rules running in the game (weapon.txt "controlwords"): gripprompts.cpp's hooks ask here first.

#include <cstdint>

#include "controlwords.h"

namespace controlwords {

// weapon.txt's whole text, each time it is read, before its reader's lines (null: no file): its own line is blanked out. Drawing thread.
void ReadText(char* text);
// The interaction profile of a hand's controller as the runtime names it (input.cpp, as it changes): which names its buttons have. Any thread.
void NoteProfile(const char* path);

bool Wanted();  // weapon.txt asks for it
bool On();      // ... and its places are as read and hooked: gripprompts.cpp's hooks ask below, whatever "gripprompts" says
// Every 300 ms from gripprompts::OnFrame, hooked: its own hooks are in. Nothing till "controlwords 1" was read once. Drawing thread.
void OnFrame(bool hooked);

// The game's interface thread, each only with On(); answers: gripprompts::Pack's.
// Whether a prompt in the world says HOLD, in the low byte of the word the game gave (hold).
uint32_t TagHold(const gripprompts::Tag& t, uint32_t hold, uint32_t answers);
// A key's name asked for by the prompt in the world (t) or, with none, by the caller the return address says: what it reads instead (the mod's own
// constant: nothing to free, the game's string left as it is), or null: the game's.
gripprompts::GameString* OnName(const gripprompts::Tag* t, const void* caller, const gripprompts::GameString* game, uint32_t answers);
// A tip's row, the game's name for its key just written into s: the word written over it.
void OnHint(int action, gripprompts::GameString* s, uint32_t answers);
// The slot of the gun a tip on the screen asks for, for Y held (input.cpp PickAsked); -1: none, that gun up already, or the word off. Any thread.
int TipSlot(int gameSlot);
// What a quick-time box reads instead of its key's name (key), where gripprompts.cpp answers grip: the right stick's click at a plain jump.
const wchar_t* QteWords(const wchar_t* key, const wchar_t* grip);
// A text the interface asks the translation of: one of the loading screen's sentences (null: none, as nearly always), and once the game has answered into
// the record, what it says instead (null: the game's).
const Sentence* Asked(const wchar_t* const* record);
const wchar_t* Says(const Sentence& s, const wchar_t* const* record, uint32_t answers);

}  // namespace controlwords
