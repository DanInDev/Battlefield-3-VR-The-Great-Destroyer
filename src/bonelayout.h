#pragma once
// Whether what is being drawn is a mesh on bones, told by its vertex layout (Direct3D gives back no layout's elements, so each is marked as the game makes it: shaders.cpp).
//
// The game's layouts name every element TEXCOORD. A mesh on bones has, in every pass, its half positions at 0, its four bones' numbers as whole bytes at 8 (R8G8B8A8_UINT)
// and their four weights at 12 (the M67's kit as learnt from the game, build\m67\kit.bin: 10 at 0, 30 at 8, 28 at 12 ...; the guns' and the handcuffs' alike). A picture laid
// over another, a particle, a level's fixed mesh has no such bytes.
//
// For the rules that go by "the bones this thread sent last" (unposed.h): the constants stay bound after a man's draw, so what comes right after him seems to have his bones
// too. In Comrades' corridor before the lift that was the half-size smoke laid back over an eye's picture, right after the glass of the man who waits in the lift: one eye
// without any smoke in one picture of nine (2026-12-22).
#include <windows.h>

#include <d3d11.h>

#include <cstdint>

namespace bonelayout {

inline constexpr GUID kGuid = {0x2b7d91c4, 0x53ea, 0x4f06, {0xa8, 0x17, 0x6c, 0xd0, 0x3e, 0x95, 0xb1, 0x4a}};
constexpr UINT kLeastIndexes = 12;  // a picture's or a single quad's six are never a part of a man

inline bool OnBones(const D3D11_INPUT_ELEMENT_DESC* elements, UINT count) {
    for (UINT i = 0; elements && i < count; ++i)
        if (elements[i].Format == DXGI_FORMAT_R8G8B8A8_UINT && elements[i].InputSlotClass == D3D11_INPUT_PER_VERTEX_DATA)
            return true;
    return false;
}

// As the game makes it.
inline void Mark(ID3D11InputLayout* layout, const D3D11_INPUT_ELEMENT_DESC* elements, UINT count) {
    const uint8_t mark = OnBones(elements, count) ? 1 : 0;
    layout->SetPrivateData(kGuid, sizeof(mark), &mark);
}

// What's bound now: 1 a mesh on bones, 0 none (or nothing read by a layout at all), -1 not known (made before the mod looked).
inline int Bound(ID3D11DeviceContext* ctx) {
    ID3D11InputLayout* layout = nullptr;
    ctx->IAGetInputLayout(&layout);
    if (!layout)
        return 0;
    uint8_t mark = 0;
    UINT size = sizeof(mark);
    const bool known = SUCCEEDED(layout->GetPrivateData(kGuid, &size, &mark)) && size == sizeof(mark);
    layout->Release();
    return known ? mark : -1;
}

// A draw that can't be the man's whose bones are still bound (never asked of a part of him known by its numbers).
inline bool Else(UINT indexes, int bound) {
    return indexes < kLeastIndexes || bound == 0;
}

}  // namespace bonelayout
