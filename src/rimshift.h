#pragma once
// The game's shaders with the dark rim (and the suppression blur's clear middle), each once more for each eye with its middle straight ahead (rimpatch.h), made ahead of their draws:
// one a frame at Present, from the code the game itself made them of.

#include <cstddef>
#include <cstdint>

struct ID3D11PixelShader;

namespace rimshift {

// From the post pin (postpin.cpp NoteShader): one of its shaders, with its code.
void NoteShader(ID3D11PixelShader* ps, uint64_t checksum, const void* code, size_t size);
// Once a frame at Present: the next one still to be made, for the windows the eyes are asked to have.
void Step();
// To draw that eye's picture with the middle at (x, y): true with out the shader to bind, or null where the game's own has it there. False: not made (yet).
bool For(uint64_t checksum, int eye, float x, float y, ID3D11PixelShader*& out);

}  // namespace rimshift
