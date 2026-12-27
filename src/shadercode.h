#pragma once

// The game's shaders' bytecode and its input layouts' elements, so an item's model kept on disk (gunhostdisk.h) can make its own shaders in a later run
// without waiting for the game to make them: Direct3D gives neither back once made.
//
// The bytecode goes into one file of this run's (delete on close, temporary: Windows keeps what it can in its own cache, never in the game's 32-bit address
// space), each shader once by its checksum. The layouts' elements go on the layout itself (private data), so they live and die with it.

#include <d3d11.h>

#include <cstdint>
#include <vector>

#include "eyefx.h"

namespace shadercode {

// Which of a shader's texture slots it reads (RDEF, the resource definitions in its bytecode): bit i for slot i below 32. all: no definitions to read (every
// slot taken as read). The game leaves others bound from draws before, render targets too: those are nothing of the item's.
inline uint32_t TextureSlots(const void* code, size_t size, bool& all) {
    using namespace eyefx::detail;
    all = true;
    const auto* p = static_cast<const uint8_t*>(code);
    const uint8_t* rdef = nullptr;
    size_t length = 0;
    uint32_t count = 0, at = 0;
    if (!p || !FindChunk(p, size, "RDEF", rdef, length) || !Read32(rdef, length, 8, count) || !Read32(rdef, length, 12, at) || count > 256)
        return 0xFFFFFFFFu;
    uint32_t slots = 0;
    for (uint32_t i = 0; i < count; ++i) {
        uint32_t type = 0, first = 0, n = 0;
        const size_t row = static_cast<size_t>(at) + 32u * i;
        if (!Read32(rdef, length, row + 4, type) || !Read32(rdef, length, row + 20, first) || !Read32(rdef, length, row + 24, n))
            return 0xFFFFFFFFu;
        if (type == 0 || type == 3)  // (D3D_SIT_CBUFFER, D3D_SIT_SAMPLER)
            continue;
        for (uint32_t s = first; s < 32 && s - first < n; ++s)
            slots |= 1u << s;
    }
    all = false;
    return slots;
}

// One element of an input layout, its name with it.
struct Element {
    char name[32];
    UINT index, format, slot, offset, perInstance, step;
};
constexpr UINT kMostElements = 32;
void MarkLayout(ID3D11InputLayout* layout, const D3D11_INPUT_ELEMENT_DESC* elements, UINT n);
// Its elements; false: not marked (made before the hook, or a name too long).
bool LayoutOf(ID3D11InputLayout* layout, std::vector<Element>& out);

// Where this run's file goes (a folder, with its last backslash); nothing is kept before it.
void Open(const wchar_t* folder);
void Note(uint64_t checksum, const void* code, size_t size);
bool Get(uint64_t checksum, std::vector<uint8_t>& out);
void Totals(uint32_t& shaders, uint64_t& bytes);

}  // namespace shadercode
