#pragma once
// The hooks of gripprompts.h's rules (weapon.txt "gripprompts").

namespace gripprompts {

// weapon.txt's whole text, each time it is read (null: no file). Drawing thread.
void ReadText(const char* text);
// Every 300 ms, after weapon.txt's read: the hooks once they are wanted and the game's build is known, and what the settings let the grips answer.
// Nothing at all till "gripprompts 1" was read once. Drawing thread.
void OnFrame();

}  // namespace gripprompts
