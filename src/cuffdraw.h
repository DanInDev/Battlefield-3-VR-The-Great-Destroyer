#pragma once

// The open handcuff (cuffpart.h) drawn: its Direct3D part, apart from the game, so tools/cufftest.cpp draws with the very same code on a software graphics card.
//
// It is drawn right after a draw of the player's bare arms, with everything that draw has bound (its vertex shader, view, depth, stencil, light), from two buffers
// of the mod's own and a block of bones made from that draw's:
//   - on the game's own closed ring (2682 from 13371): the ring's pixel shader, textures and numbers are bound, and the piece's texture is the same sheet: nothing
//     else is touched, and its steel is the ring's by the game's own hand;
//   - on the arms alone (the game drawing no ring): those are skin's, so the piece brings its own: the ring's three textures, and a pixel shader that writes what
//     the game's own does (the arms' shader and a gun's, read from the game: a normal and its smoothness; the colour and the shine, square-rooted; the sky's share
//     and the kind of thing it is; the light round it), with the ring's own numbers where they're known (its shine 1.5 times, 0.8 face on to 3 at the edge) and
//     none of the arms' (dirt, camouflage, the crevices' shadow, all painted for the arms' sheet).
// Whatever was bound is bound again as Host goes, on every way out.

#include <d3d11.h>
#include <d3dcompiler.h>

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

#include "cuffpart.h"
#include "ownmag.h"
#include "ownmagdraw.h"

namespace cuffdraw {

// Slots 1 to 3 as a gun's shader has its own colour, shine and normals; the light's block at b0 and the view's at b2 are the arms' own draw's, laid out alike in
// every shader of the game's of this kind.
inline constexpr char kSteel[] = R"(
cbuffer Probe : register(b0) { float4 shR, shG, shB, shO; };
cbuffer View : register(b2) { float3 cameraPos : packoffset(c20); };
SamplerState sampler0 : register(s0);
Texture2D<float4> diffuse : register(t1);
Texture2D<float4> specular : register(t2);
Texture2D<float4> normals : register(t3);
struct In {
    float4 at : SV_Position; float4 place : TEXCOORD0; float4 nx : TEXCOORD1; float4 ny : TEXCOORD2; float4 nz : TEXCOORD3; float4 uv : TEXCOORD4;
};
struct Out { float4 normal : SV_Target0; float4 colour : SV_Target1; float4 more : SV_Target2; float4 light : SV_Target3; };
Out PS(In i) {
    Out o;
    float2 xy = normals.Sample(sampler0, i.uv.xy).xy * 2.0 - 1.0;
    float3 t = float3(xy, sqrt(max(1.0 - dot(xy, xy), 0.0)));
    float3 n = normalize(float3(dot(t, i.nx.xyz), dot(t, i.ny.xyz), dot(t, i.nz.xyz)));
    float edge = 1.0 - saturate(dot(n, normalize(cameraPos - i.place.xyz)));
    edge = edge * edge * edge;
    float s = specular.Sample(sampler0, i.uv.xy).y;
    o.normal.xyz = n * 0.5 + 0.5;
    o.normal.w = lerp(0.55, 0.75, edge);
    o.colour.xyz = sqrt(diffuse.Sample(sampler0, i.uv.xy).xyz);
    o.colour.w = sqrt(saturate(1.5 * s * lerp(0.8, 3.0, edge)));
    float4 n1 = float4(n, 1.0);
    o.more = float4(dot(n1, shO), 0.0, 0.011765, 0.0);
    float3 l = max(float3(dot(n1, shR), dot(n1, shG), dot(n1, shB)), 0.0) * 0.125;
    float a = min(max(max(l.x, l.y), max(l.z, 0.000001)), 1.0);
    a = ceil(a * 255.0) * 0.003922;
    o.light = float4(l / a, a);
    return o;
}
)";
inline HRESULT Compile(ID3DBlob** code, std::string& why) {
    ID3DBlob* errors = nullptr;
    const HRESULT hr = D3DCompile(kSteel, sizeof(kSteel) - 1, "cuffsteel", nullptr, nullptr, "PS", "ps_5_0", D3DCOMPILE_OPTIMIZATION_LEVEL3, 0, code, &errors);
    if (FAILED(hr))
        why = errors ? std::string(static_cast<const char*>(errors->GetBufferPointer()), errors->GetBufferSize()) : "no reason given";
    if (errors)
        errors->Release();
    return hr;
}

// What it's drawn from, on the graphics card; never written again.
struct Made {
    ID3D11Buffer* buffer[2] = {};              // the vertices and the indices, the closed ring's after the piece's
    ID3D11ShaderResourceView* steel[3] = {};   // colour, shine, normals
    ID3D11PixelShader* shader = nullptr;
    void Release() {
        for (ID3D11Buffer*& b : buffer)
            if (b)
                b->Release(), b = nullptr;
        for (ID3D11ShaderResourceView*& s : steel)
            if (s)
                s->Release(), s = nullptr;
        if (shader)
            shader->Release(), shader = nullptr;
    }
    bool Whole() const { return buffer[0] && buffer[1]; }
    bool Steel() const { return shader && steel[0] && steel[1] && steel[2]; }
};
// Made from the piece's file and its steel's compiled shader (Compile, a good while, so never on the drawing thread; null: none). The buffers or nothing; without
// the steel (why says so) it's drawn on the game's own ring alone.
inline HRESULT Make(ID3D11Device* device, const cuffpart::Piece& piece, ID3DBlob* code, Made& made, std::string& why) {
    std::vector<uint8_t> vertices, indices;
    if (!device || !cuffpart::WithRing(piece.blob[cuffpart::kBlobVertices], piece.blob[cuffpart::kBlobIndices], vertices, indices)) {
        why = "the closed ring can't be made of it";
        return E_FAIL;
    }
    HRESULT hr = ownmagdraw::Make(device, vertices, indices, made.buffer);
    if (FAILED(hr)) {
        why = "the graphics card's driver refused its buffers";
        return hr;
    }
    const DXGI_FORMAT formats[3] = {DXGI_FORMAT_BC1_UNORM_SRGB, DXGI_FORMAT_BC1_UNORM_SRGB, DXGI_FORMAT_BC5_UNORM};
    for (int i = 0; i < 3 && SUCCEEDED(hr); ++i) {
        D3D11_SUBRESOURCE_DATA data[cuffpart::kMips] = {};
        const uint8_t* at = piece.blob[cuffpart::kBlobColour + i].data();
        const uint32_t block = i == 2 ? 16 : 8;
        for (uint32_t m = 0, w = cuffpart::kTexture; m < cuffpart::kMips; ++m, w = w > 1 ? w / 2 : 1) {
            const uint32_t across = (w + 3) / 4;
            data[m] = {at, across * block, 0};
            at += static_cast<size_t>(across) * across * block;
        }
        D3D11_TEXTURE2D_DESC desc{};
        desc.Width = desc.Height = cuffpart::kTexture, desc.MipLevels = cuffpart::kMips, desc.ArraySize = 1, desc.Format = formats[i], desc.SampleDesc.Count = 1;
        desc.Usage = D3D11_USAGE_IMMUTABLE, desc.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        ID3D11Texture2D* texture = nullptr;
        hr = device->CreateTexture2D(&desc, data, &texture);
        if (SUCCEEDED(hr))
            hr = device->CreateShaderResourceView(texture, nullptr, &made.steel[i]);
        if (texture)
            texture->Release();
    }
    if (FAILED(hr)) {
        why = "the graphics card's driver refused its steel's textures";
        return S_FALSE;
    }
    if (!code || FAILED(device->CreatePixelShader(code->GetBufferPointer(), code->GetBufferSize(), nullptr, &made.shader)))
        why = code ? "the graphics card's driver refused its steel's shader" : "its steel's shader couldn't be compiled";
    return made.shader ? S_OK : S_FALSE;
}

// Its steel in the arms' skin's place, put back after. Nothing in a pass without a pixel shader (a depth pass).
class Steel {
public:
    Steel(ID3D11DeviceContext* ctx, const Made& made, bool wanted) {
        if (!wanted)
            return;
        ctx->PSGetShader(&shader_, nullptr, nullptr);
        if (!shader_)
            return;
        ctx_ = ctx;
        ctx->PSGetShaderResources(1, 3, views_);
        ctx->PSSetShaderResources(1, 3, made.steel);
        ctx->PSSetShader(made.shader, nullptr, 0);
    }
    ~Steel() {
        if (ctx_) {
            ctx_->PSSetShader(shader_, nullptr, 0);
            ctx_->PSSetShaderResources(1, 3, views_);
        }
        for (ID3D11ShaderResourceView* v : views_)
            if (v)
                v->Release();
        if (shader_)
            shader_->Release();
    }
    Steel(const Steel&) = delete;
    Steel& operator=(const Steel&) = delete;

private:
    ID3D11DeviceContext* ctx_ = nullptr;
    ID3D11PixelShader* shader_ = nullptr;
    ID3D11ShaderResourceView* views_[3] = {};
};

// One draw of it after the draw it hangs from: count of its indices (cuffpart::Shows), its bones (cuffpart::Palette), the host's own block of bones as sent
// (paletteBones of them, whatever comes after left as it is). draw(count, block) draws from index 0 with the block in the host's one's place. False: not drawn
// (the host's vertices laid out otherwise, or the draw refused); everything bound is as it was either way.
template <class DrawFn>
bool Draw(ID3D11DeviceContext* ctx, const Made& made, uint32_t count, const float (*bones)[12], const uint8_t* host, size_t hostBytes, size_t paletteBones, DrawFn&& draw) {
    if (!count || !made.Whole() || (count > cuffpart::kIndices && !made.Steel()) || hostBytes < paletteBones * 48 || paletteBones < cuffpart::kBones)
        return false;
    const ownmagdraw::Stream stream(ctx);  // (the host's own buffers back as this ends)
    const ownmag::Section section{count, 0, 0, cuffpart::kAllVertices, cuffpart::kStride};
    if (!stream.Takes(section))
        return false;
    const Steel steel(ctx, made, count > cuffpart::kIndices);
    stream.Bind(made.buffer, section);
    thread_local std::vector<uint8_t> t_block;
    t_block.assign(host, host + hostBytes);
    std::memset(t_block.data(), 0, paletteBones * 48);
    std::memcpy(t_block.data(), bones, static_cast<size_t>(cuffpart::kBones) * 48);
    return draw(count, t_block.data());
}

}  // namespace cuffdraw
