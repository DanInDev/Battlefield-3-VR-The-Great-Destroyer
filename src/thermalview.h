#pragma once
// The thermal picture in a night scope's glass, live (thermallook.h has the look, the words and the numbers; docs/research/thermal.md what was read of the
// game's). With "thermal 0" every call here is one load of a switch.

#include <d3d11.h>

#include <cstdint>

#include "scopezoom.h"

namespace thermalview {

// weapon.txt's text whole, before its reader's loop writes into it ("": no file, every word its built-in).
void ReadWords(const char* text);

// A lens about to be drawn by the lens shader (scopezoom.cpp's Begin): own, with the second renderer's picture. When its glass is thermal, the look's
// numbers into the constants' unused parts (sharpen.yzw, marksAt.zw) and true. False, nothing written: the glass as ever.
bool Fill(const scopezoom::Lens& lens, bool own, float* sharpen, float* marksAt);
// The lens shader with the look in it (null till it has been compiled on its own thread: the glass as ever meanwhile). Kept here: not the caller's.
ID3D11PixelShader* Shader(ID3D11Device* device, bool own);

// A held sight's lens (skin.cpp's DrawHeldPart), by its body's draw: the night sight's (irnvsight.h) is a thermal one while the word is on, and with a power
// under 1.5 looked through by its own picture as the Javelin's CLU is (the sight is a closed tube: the eye's own picture there is its inside).
void Mark(scopezoom::Lens& lens, unsigned bodyCount, unsigned bodyStart);
// The mod's own cross for that scope on the two rifles that zoom it 8.51 times (irnvsight.h), while the word is on: skin.cpp's SightMarks and SightRefused
// ask here first, so the scope has its lens and its cross there even where its gun's row says its own marks aren't measured. Null: the row's own word stands.
const scopemarks::Marks* Cross(unsigned bodyCount, unsigned bodyStart, unsigned gunBody);
// Its cross's map (irnvsight.h), made on the CPU, for scopezoom.cpp's list of them: null when it can't be made. The caller's to release.
ID3D11ShaderResourceView* MarksMap(ID3D11Device* device);

// Each lens looked into (Begin, where scopeview.h's NoteLens has it, with its numbers: pixels in the eye's picture): whether the magnified glass looked
// through now is a thermal one, and whether a picture of its own is coming.
void Note(const scopezoom::Lens& lens, float radius, float off, float focal);
// The world renderer's copy of the environment for one of its views (thermallook.h's kStateAt in the view), made afresh each dispatch, before the view's
// setup reads it: second, the scope's own picture's: with "thermal 2" and a thermal glass looked through, the thermal light and heat key written into it.
// Any other view's is only read (the eyes' tone map). May run on the game's job threads.
void BeforeSetup(uint8_t* state, bool second);

// Once a frame on the frame's own thread: what it says in the log, on a change ("thermallog 1": once a second too).
void Frame();

}  // namespace thermalview
