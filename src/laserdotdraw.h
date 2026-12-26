#pragma once
// The laser's dot drawn into an eye's picture (laserdot.h, docs/research/laser-dot.md section 5): the D3D11 part alone. It links only d3d11 and
// d3dcompiler (and the log), so tools/laserdottest.cpp runs this very code on Windows' software graphics device (WARP).
//
// One small "projector" draw: a strip of 4 corners round the beam's line in the picture; its pixel shader reads the eye's own depth where it is (no copy:
// the depth's texture read through views of its own, made once for each depth texture), works out each pixel's place in the world, and lights the ones
// that sit on the line inside the laser light's 0.22-degree frustum, before the cut. Added into the picture (ONE + ONE, red, the alpha never written).
// The game's state is saved before and put back after, every piece of it the draw changes.

#include <d3d11.h>

#include <cstddef>
#include <cstdint>
#include <functional>

#include "laserdotmath.h"

namespace laserdotdraw {

// The HLSL (vs_4_0 and ps_4_0), compiled once: D3DCompile alone, on any thread (laserdot.cpp runs it on a thread of its own, so no frame waits for it).
// error: the compiler's words if it failed (kept till the next call).
bool Compile(const char** error = nullptr);
bool Compiled();
// The compiler refused the HLSL (error: its words): it isn't tried again.
bool CompileFailed(const char** error = nullptr);
// The shaders, states and constant buffers made from that on the game's device: quick, no compiling. False: something couldn't be made (said once).
bool Make(ID3D11Device* device);
bool Made();
// All of it let go of (the depth views kept too, the texture's copy); Compile's code stays. Only with no draw of the dot possible meanwhile (the test).
void Release();
// The depth views alone let go of (they hold the game's depth textures): when the dot goes off. Safe beside a draw (each holds its own for its draw).
void ReleaseViews();

// Why a dot wasn't drawn: each said once by the caller (laserdot.cpp); nothing of the game's state changed.
enum Refusal : int {
    kNotMade = 0,       // the shaders aren't made yet
    kStages,            // a geometry, hull or domain shader is bound
    kUavs,              // the output merger has unordered access views bound
    kNotEyesPicture,    // RTV0 isn't the eye's picture (R16G16B16A16_FLOAT, its viewport the whole of it, one target): at the beam, parked for the sky
    kSamples,           // more than one sample
    kNoDepth,           // no depth bound (no DSV, none bound to the pixel shader either)
    kDepthNotReadable,  // the depth's texture isn't typeless 24/8 or 32/8 with BIND_SHADER_RESOURCE, or isn't the picture's size: "not readable in place"
    kNoViews,           // the depth's views couldn't be made
    kRefusals
};
const char* RefusalName(int r);

// What a draw found, for the logs and the test.
struct Seen {
    unsigned rtvCount = 0, rtvFormat = 0, width = 0, height = 0, samples = 0;
    float viewport[6] = {};      // left, top, width, height, min depth, max depth
    unsigned depthFormat = 0;    // the depth texture's (44 R24G8_TYPELESS, 19 R32G8X24_TYPELESS)
    bool depthFromShader = false;  // found bound to the pixel shader (no DSV), not as the DSV
    unsigned dsvFlags = 0;       // the DSV's read-only flags
};

// The eyes' pictures as the views were built (views::EyeSize): RTV0 must be one (and its viewport the whole of it), unless anyPicture (the test).
struct Target {
    int eyeWidth = 0, eyeHeight = 0;
    bool anyPicture = false;
};

// Draws the dot (draw(4, 0): the game's Draw, unhooked) into ctx's RTV0, with the depth bound as the DSV (or bound to the pixel shader, as at the sky)
// read in place; eye 0 or 1 picks its constant buffer. True: drawn, the game's state put back. False, with why: nothing drawn, nothing changed.
using DrawFn = std::function<void(UINT vertices, UINT first)>;
bool DrawDot(ID3D11DeviceContext* ctx, int eye, const laserdot::Constants& constants, const Target& target, const DrawFn& draw, int* why,
             Seen* seen = nullptr);

// Whether RTV0 is the eye's picture (as DrawDot checks it), with what's bound: anchor A draws there, else parks for the sky.
bool IntoEyesPicture(ID3D11DeviceContext* ctx, const Target& target, Seen* seen = nullptr);

// The LaserProjection texture, copied once from the game's light draw's view of it (CopyResource into the mod's own texture of its description: never
// the CPU, never kept by reference). True when the copy is in place (now or before).
bool TakeTexture(ID3D11DeviceContext* ctx, ID3D11ShaderResourceView* game);
bool HaveTexture();

// What's bound for a draw, in one line (survey 1): the targets, the depth, the viewport, the depth and stencil states, the blend.
void Describe(ID3D11DeviceContext* ctx, char* out, size_t size);

// The HLSL source (the test compiles it too).
extern const char kHlsl[];

}  // namespace laserdotdraw
