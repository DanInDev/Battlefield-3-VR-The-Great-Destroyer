#pragma once
// Which of the game's pixel shaders read the light where a thing stands from their own block of constants ($Globals, 64 bytes: lightProbeShR, G, B and O, the
// first person's arms, their skin and their guns alike), told as each shader is made and kept on the shader itself. For a draw drawn again where the game
// draws another (gunhost.h): its light is the one that pass's own draw has now, never the one of the moment it was kept (docs/research/loose-look.md).
#include <d3d11.h>

#include <cstdint>
#include <cstring>

#include "shaderdef.h"

namespace lightblock {

struct Block {
    uint32_t number = 0;  // shaderdef's: the slot, the size and each constant's name, place and size
    int32_t slot = -1;
};
// {6B1C2E5A-41D7-4E0B-9C63-2F8A7D105E94}
inline constexpr GUID kOnShader = {0x6b1c2e5a, 0x41d7, 0x4e0b, {0x9c, 0x63, 0x2f, 0x8a, 0x7d, 0x10, 0x5e, 0x94}};
inline constexpr uint32_t kBytes = 64;

inline bool Holds(const void* code, size_t size, const char* name) {
    const size_t n = std::strlen(name);
    const auto* p = static_cast<const char*>(code);
    for (const char *at = p, *end = p + size; at && static_cast<size_t>(end - at) >= n; ++at) {
        at = static_cast<const char*>(std::memchr(at, name[0], static_cast<size_t>(end - at) - n + 1));
        if (!at)
            return false;
        if (std::memcmp(at, name, n) == 0)
            return true;
    }
    return false;
}

// As a shader is made (shaders.cpp): one that reads that block has it noted on it.
inline void NoteShader(ID3D11PixelShader* ps, const void* code, size_t size) {
    if (!ps || !code || !Holds(code, size, "lightProbeShR"))
        return;
    shaderdef::Reads reads;
    if (!shaderdef::Read(code, size, reads) || reads.globals < 0 || reads.globalsBytes != kBytes || !reads.block)
        return;
    const Block b{reads.block, reads.globals};
    ps->SetPrivateData(kOnShader, sizeof(b), &b);
}
inline bool Of(ID3D11PixelShader* ps, Block& out) {
    UINT size = sizeof(out);
    return ps && SUCCEEDED(ps->GetPrivateData(kOnShader, &size, &out)) && size == sizeof(out) && out.number && out.slot >= 0;
}
// Both read the very same block: its slot (gunhost::Fns::light). -1: not, or not known.
inline int Same(ID3D11PixelShader* kept, ID3D11PixelShader* now) {
    Block a, b;
    return Of(kept, a) && Of(now, b) && a.number == b.number && a.slot == b.slot ? a.slot : -1;
}

}  // namespace lightblock
