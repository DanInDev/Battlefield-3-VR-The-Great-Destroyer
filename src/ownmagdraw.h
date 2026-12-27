#pragma once

// A gun's magazine the game doesn't draw (ownmag.h), drawn: its Direct3D part, apart from the game, so tools/ownmagtest.cpp draws with the very same code
// on a software graphics card. Its mesh is in two buffers of the mod's own; each of its draws takes the place of the gun's body's, whose shaders, textures,
// view and states are all as the body's draw has them bound, with a block of bones made from the body's.

#include <d3d11.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <vector>

#include "ownmag.h"

namespace ownmagdraw {

// The piece's vertices and indices on the graphics card (made[0], made[1]), never written again. Neither when one can't be made.
inline HRESULT Make(ID3D11Device* device, const std::vector<uint8_t>& vertices, const std::vector<uint8_t>& indices, ID3D11Buffer** made) {
    const std::vector<uint8_t>* const from[2] = {&vertices, &indices};
    made[0] = made[1] = nullptr;
    HRESULT hr = device ? S_OK : E_POINTER;
    for (int i = 0; i < 2 && SUCCEEDED(hr); ++i) {
        D3D11_BUFFER_DESC desc{};
        desc.ByteWidth = static_cast<UINT>(from[i]->size());
        desc.Usage = D3D11_USAGE_IMMUTABLE;
        desc.BindFlags = i ? D3D11_BIND_INDEX_BUFFER : D3D11_BIND_VERTEX_BUFFER;
        const D3D11_SUBRESOURCE_DATA data{from[i]->data(), 0, 0};
        hr = device->CreateBuffer(&desc, &data, &made[i]);
    }
    for (int i = 0; i < 2 && FAILED(hr); ++i)
        if (made[i])
            made[i]->Release(), made[i] = nullptr;
    return hr;
}

// The body's own vertices and indices as its draw left them bound, bound again as this goes.
class Stream {
public:
    explicit Stream(ID3D11DeviceContext* ctx) : ctx_(ctx) {
        ctx_->IAGetPrimitiveTopology(&topology_);
        ctx_->IAGetVertexBuffers(0, 1, &vertices_, &stride_, &vertexAt_);
        ctx_->IAGetIndexBuffer(&indices_, &format_, &indexAt_);
    }
    ~Stream() {
        ctx_->IASetVertexBuffers(0, 1, &vertices_, &stride_, &vertexAt_);
        ctx_->IASetIndexBuffer(indices_, format_, indexAt_);
        if (vertices_)
            vertices_->Release();
        if (indices_)
            indices_->Release();
    }
    Stream(const Stream&) = delete;
    Stream& operator=(const Stream&) = delete;
    // Whether the body's vertices are laid out as the section's: triangles, as many bytes each (48 in colour, 16 in depth, in every gun's mesh of the game).
    bool Takes(const ownmag::Section& section) const { return topology_ == D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST && stride_ == section.stride; }
    // The section's in their place: drawn with its count from its start, base 0.
    void Bind(ID3D11Buffer* const* made, const ownmag::Section& section) const {
        const UINT stride = section.stride, at = section.vertexOffset;
        ctx_->IASetVertexBuffers(0, 1, &made[0], &stride, &at);
        ctx_->IASetIndexBuffer(made[1], DXGI_FORMAT_R16_UINT, 0);
    }

private:
    ID3D11DeviceContext* ctx_;
    D3D11_PRIMITIVE_TOPOLOGY topology_ = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
    ID3D11Buffer *vertices_ = nullptr, *indices_ = nullptr;
    UINT stride_ = 0, vertexAt_ = 0, indexAt_ = 0;
    DXGI_FORMAT format_ = DXGI_FORMAT_UNKNOWN;
};

// One draw's block: as the game sent it with the body, but its bones (the first so many, 48 bytes each) none but this draw's two, on the body's frame bone.
inline void Block(const std::vector<uint8_t>& body, size_t bones, int frameBone, const ownmag::Part& part, int section, const ownmag::Place& place,
                  std::vector<uint8_t>& out) {
    float frame[12];
    std::memcpy(frame, body.data() + static_cast<size_t>(frameBone) * 48, sizeof(frame));
    out = body;
    std::memset(out.data(), 0, bones * 48);
    ownmag::Palette(frame, place, part.magBone[section], part.roundsBone[section], reinterpret_cast<float*>(out.data()));
}

}  // namespace ownmagdraw
