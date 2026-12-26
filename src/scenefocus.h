#pragma once
// While he holds the toy dinosaur the picture's focus is on it (weapon.txt "scenefocus 1", on without a line; 0: the game's own blur). docs/research/scene-hands.md.
//
// Thunder Run begins with him waking up in his tank, the toy in his hands. The game blurs that picture by its depth of field, but its own settings for the scene give it
// no focus at all: focus distance 0, both scales 0, only an amount to add (50), faded to a fifth in 6.7 seconds and gone after 14.5. The flat game's picture is the same
// blur from edge to edge, the toy as soft as the wall behind it: so has been the headset's (each eye's own blur over its own picture, docs/research/eye-effects.md). In a
// headset that reads as eyes that won't focus on what's held before them. So while the toy is in the picture the blur keeps its strength and its fading behind it, and is left
// off what's near: the arms and the toy sharp, the tank behind them soft.
//
// How: the blur is put over the picture by one pixel shader of the game's (94a5f6c1e17c947d, eyefx.h kDofByDistance: the soft picture's share = |the depth - the focus|
// x a scale + the amount). For that draw alone the mod's own takes its place: the same inputs, the same numbers of the game's as they stand bound, the share
// then times 0 up to kSharp and 1 from kSoft. No constants are read or written by the processor. Pure: scenefocusrun.h draws with it, tools/scenefocustest.cpp tests it.
//
// And that draw has to be there. The game makes it only while its amount is under 1: from 1 on its post-processing (0x0068F600, the branch at 0x00690C88) lays the soft picture down
// alone, by a plain copy, and the sharp one never reaches the window. The waking up stands there till 50 x its fading falls under 1, 13.4 of its 14.5 seconds (filmed 2026-12-23,
// 09:59: the toy as soft as the tank till then, sharp at one blow from the first picture of that draw on, the tank still soft). So with the toy in his hands the amount is told a hair
// less than 1 for that one call of the game's (Under), and it goes its other way by itself: the sharp picture, then the soft one over it by distance.

namespace scenefocus {

constexpr bool kOnByDefault = true;
constexpr float kSharp = 0.75f, kSoft = 1.6f;  // metres from the eye: an arm's length and what's past it
constexpr unsigned long long kHeldFor = 250;   // milliseconds after the toy's last draw

constexpr float kMost = 0.999f;  // of the soft picture: the most the game still puts over the sharp one
// What a view's own amount is to be for one call of the game's post-processing, which adds the other's to it: its own, or from 1 on what makes the two kMost.
inline float Under(float own, float other) { return own + other >= 1.0f ? kMost - other : own; }

// Texture and sampler 0 the soft picture, 1 the depth in metres, constants 0 the game's (dofParams its 21st: focus, scale before it, scale behind it, amount).
constexpr char kShader[] = R"(
Texture2D soft : register(t0);
Texture2D depth : register(t1);
SamplerState softSampler : register(s0);
SamplerState depthSampler : register(s1);
cbuffer Game : register(b0) {
    float4 others[20];
    float4 dofParams;
};
float4 main(float4 at : SV_Position, float4 unused : TEXCOORD0, float2 uv : TEXCOORD1) : SV_Target {
    const float metres = depth.Sample(depthSampler, uv).x;
    const float off = metres - dofParams.x;
    const float share = min(saturate((off > 0 ? dofParams.z : dofParams.y) * abs(off)) + dofParams.w, 1);
    return float4(soft.Sample(softSampler, uv).xyz, share * smoothstep(SHARP, SOFT, metres));
}
)";

}  // namespace scenefocus
