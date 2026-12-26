#pragma once
// The M249's cloth pouch off the gun: "a dark box" in the hand, falling and lying (the owner's list, item 47).
//
// What it is (read 2026-12-21 from the game's own files, docs/research/m249.md): not a part the mod draws without its light. The gun's colour texture
// (weapons/m249/m249_d) has the shadow of the gun painted into it: the pouch's lid and its top, which sit under the receiver, are 7 to 21 of 255 where
// the same lid's end, clear of the gun, is 47 to 49 and the cloth's sides are 32 to 44. On the gun that top is never seen; in a hand it is what one
// looks at.
//
// So the mod's copies of that one draw (in a hand, falling, lying: never the pouch on the gun) can be drawn with the game's own pixel shader for it
// (1bb0e34f1be87932: written out again below, its lines the same) with one line more: where the texture round a point is darker than the pouch's
// unshadowed cloth, its colour is brought up to that, its own detail kept. "Round a point": the texture's own smaller copy 64 texels across the
// sheet, so a seam or a stitch stays dark on its cloth. Everything else of the pixel (its normal, shine, light) is the game's.
//
// weapon.txt "pouchshade 1" (off without it: kOnByDefault); "pouchshade 20" to "pouchshade 160": that grey (of 255) instead of the texture's own 48.
// Header only (tools/pouchshadetest.cpp draws it on a software card beside the game's own shader); the draws' side is pouchshade.cpp.

#include <cmath>
#include <cstdint>

struct ID3D11DeviceContext;
struct ID3D11PixelShader;

namespace pouchshade {

constexpr bool kOnByDefault = false;
constexpr uint32_t kCount = 987, kStart = 27099;           // the pouch's own draw (HeldMagBones::partCount: the M249's)
constexpr uint64_t kGameShader = 0x1bb0e34f1be87932ull;    // its pixel shader's bytecode (shaders::ChecksumOf)
constexpr float kCloth = 48.0f;                            // of 255: the lid's end clear of the gun, as the texture has it
constexpr float kLeast = 20.0f, kMostGrey = 160.0f;        // what "pouchshade N" may ask for
constexpr float kMostGain = 8.0f;                          // a point brought up at most this many times (linear light)

// weapon.txt's number: 0 off, 1 the cloth's own grey, else that grey within bounds. (0: off.)
inline float GreyOf(float word) {
    if (!(word > 0.0f))
        return 0.0f;
    return word < 2.0f ? kCloth : word < kLeast ? kLeast : word > kMostGrey ? kMostGrey : word;
}
// A texture's grey (0-255, as painted) in linear light, as the shader gets it.
inline float Linear(float grey) {
    const float s = grey / 255.0f;
    return s <= 0.04045f ? s / 12.92f : std::pow((s + 0.055f) / 1.055f, 2.4f);
}
// How much a point is brought up: round it (linear) against the cloth's (linear). The shader's own line.
inline float Gain(float round, float cloth) {
    const float g = cloth / (round > 0.0001f ? round : 0.0001f);
    return g < 1.0f ? 1.0f : g > kMostGain ? kMostGain : g;
}

// SHADE_CLOTH: the cloth's linear grey (a cbuffer of the mod's own would need a slot the game may use: pouchshade.cpp puts the number in the text).
inline constexpr char kHlsl[] = R"(
cbuffer Probe : register(b0) { float4 shR, shG, shB, shO; };
cbuffer External : register(b1) {
    float3 darkening : packoffset(c0); float pickupSpec : packoffset(c1.x); float2 normalTiling : packoffset(c2.x);
    float smoothRegular : packoffset(c3.x); float smoothMasked : packoffset(c4.x);
};
cbuffer View : register(b2) { float3 cameraPos : packoffset(c20); };
SamplerState sampler0 : register(s0);
Texture2D<float4> diffuse : register(t1);
Texture2D<float4> specular : register(t2);
Texture2D<float4> normals : register(t3);
struct In {
    float4 at : SV_Position; float4 place : TEXCOORD0; float4 nx : TEXCOORD1; float4 ny : TEXCOORD2; float4 nz : TEXCOORD3; float4 uv : TEXCOORD4;
};
struct Out { float4 normal : SV_Target0; float4 colour : SV_Target1; float4 more : SV_Target2; float4 light : SV_Target3; };
float Round(float2 uv) {
    uint w, h, levels;
    diffuse.GetDimensions(0, w, h, levels);
    float3 c = diffuse.SampleLevel(sampler0, uv, clamp(log2((float)w) - 6.0, 0.0, (float)levels - 1.0)).xyz;
    return dot(c, float3(0.2126, 0.7152, 0.0722));
}
Out PS(In i) {
    Out o;
    float3 m = normals.Sample(sampler0, i.uv.xy * normalTiling).xyw;
    float2 xy = float2(m.z * m.x, m.y) * 2.0 - 1.0;
    float3 t = float3(xy, sqrt(max(1.0 - dot(xy, xy), 0.0)));
    float3 n = normalize(float3(dot(t, i.nx.xyz), dot(t, i.ny.xyz), dot(t, i.nz.xyz)));
    o.normal.xyz = n * 0.5 + 0.5;
    float2 s = specular.Sample(sampler0, i.uv.xy).yz;
    o.normal.w = s.y * (smoothMasked - smoothRegular) + smoothRegular;
    float sheen = 1.001 - dot(n, normalize(cameraPos - i.place.xyz));
    sheen = saturate(sheen * sheen * sheen) * 4.5 + 0.5;
    o.colour.w = sqrt(s.x * sheen + pickupSpec);
    float3 c = diffuse.Sample(sampler0, i.uv.xy).xyz * darkening;
    c *= clamp(SHADE_CLOTH / max(Round(i.uv.xy), 0.0001), 1.0, SHADE_MOST);
    o.colour.xyz = sqrt(c);
    float4 n1 = float4(n, 1.0);
    o.more = float4(dot(n1, shO), 0.0, 0.011765, 0.0);
    float3 l = max(float3(dot(n1, shR), dot(n1, shG), dot(n1, shB)), 0.0) * 0.125;
    float a = min(max(max(l.x, l.y), max(l.z, 0.000001)), 1.0);
    a = ceil(a * 255.0) * 0.003922;
    o.light = float4(l / a, a);
    return o;
}
)";

// ---- The draws' side (pouchshade.cpp) ----

// weapon.txt's word as last read (the render thread): 0 off.
void SetWord(float word);
bool On();
// Round the mod's copies of one draw (skin.cpp's DrawHeldPart): with the word on and this the pouch's colour draw, the shader above bound for as long
// as it lives, the game's put back after. Any other draw, pass or shader: nothing.
class Copies {
public:
    Copies(ID3D11DeviceContext* ctx, uint32_t count, uint32_t start) {
        if (count == kCount && start == kStart && On())
            Begin(ctx);
    }
    ~Copies() {
        if (ctx_)
            End();
    }
    Copies(const Copies&) = delete;
    Copies& operator=(const Copies&) = delete;

private:
    void Begin(ID3D11DeviceContext* ctx);
    void End();
    ID3D11DeviceContext* ctx_ = nullptr;
    ID3D11PixelShader* game_ = nullptr;
};

}  // namespace pouchshade
