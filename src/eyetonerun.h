#pragma once
// Both eyes' exposure and film grain made alike (eyetone.h has the words and the rules; docs/research/eye-effects.md), in the copy of the tone map's constants
// the post pin draws each eye's picture with (postpin.cpp), at any width: where the pin itself has nothing to do (a picture of 100 degrees or less, pin_effects
// or "postpin" off) it makes its copy for these alone and scales nothing. With every word off, one relaxed load for each of the pin's two draws a frame.

#include <cstdint>

struct ID3D11PixelShader;

namespace eyetonerun {

// The words from weapon.txt's whole text (before the reader cuts it into lines), "" with no file: a line that's gone is the built-in again.
void ReadWords(const char* text);
// Whether a line is one of its own (the reader passes it over).
bool Taken(const char* line);
// Whether either is on: the post pin is then wanted at any width.
bool On();

// An eye's tone map about to be drawn: bytes, the mod's own copy of its constants (never the game's memory), made what it's drawn with.
// Before the pin notes them: what it says an eye is exposed with (the thermal sight's glass reckons with it) is what the picture was drawn with.
void Draw(ID3D11PixelShader* ps, int eye, uint8_t* bytes, uint32_t size);

}  // namespace eyetonerun
