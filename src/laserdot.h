#pragma once
// The laser's dot where the held gun's beam meets the world (docs/research/laser-dot.md).
//
// The owner, 2026-12-09, Operation Guillotine with the 870 MCS: the beam follows the gun, but "I move my head and the dot is on the wall wherever I'm
// looking at, rather than sticking to wherever my gun is aiming at. And there's kind of a sway too when I'm walking." The game's dot is a light on its own
// first-person gun (in front of the game's camera, which follows the head, with the walk's sway), along its irons' line: 30 to 50 cm off the held gun's.
//
// The mod's own dot instead: in each eye, right after the held gun's beam is drawn, one small "projector" draw lights the world's pixels that sit on the
// beam's line inside the laser light's own 0.22-degree frustum, by that eye's own depth (laserdotdraw.h). The line is the beam's drawn bone, in the very
// draw and view the beam is drawn with: head turns and moves, the walk's bob and the aim's limits never reach it. The game's own ray cast along the line
// (ground.h Sweep, one a frame) only says where the light must stop, so nothing behind what it meets is lit. The game's dot is skipped where its light is
// drawn (H2), or switched off in its data (H1, weapon.txt "laserdothide 1"); "laserdot 1" draws nothing until one of them is ready (never two dots).
//
// weapon.txt (all off by default; no bf3vr.ini key until the owner says yes):
//   "laserdot 1 [brightness 30] [size 1.0]"  the mod's dot, the game's hidden;  "laserdot 2 ..." both shown (a test);  "laserdot 0" off
//   "laserdotsurvey 1|2|3"  8 s of lines: 1 the beam's draw, 2 the ray, 3 the light's draw
//   "laserdothide 1"        H1: the game's dot's intensity written 0 in its data (with laserdot 1)

#include <d3d11.h>

#include <cstdint>

namespace laserdot {

void SetMode(int mode, float brightness, float size);
void SetSurvey(int survey);
void SetHide(bool on);

// Anything of the dot's on (the hooks ask this first): one relaxed load.
bool Wanted();

// Hook 1 (skin.cpp DrawHeldPart, under the hands' lock, for every draw of the held gun): a laser gun's body colour draw arms the game's dot's hide; draw
// 12/0 is told for its beam or not.
struct HeldNote {
    unsigned count = 0, start = 0;
    int base = 0;
    unsigned kind = 0;      // the held gun's body (skin.cpp kHeldKinds' bodyIndices)
    bool colour = false;    // its body's colour draw
    bool inHand = false;    // a hand holds it
    bool exact = false;     // its frame from this very view
    bool sightOwn = false;  // a sight's own draw (skin.cpp SightOwnRow): the ACOG's chevron is 12/0 too
};
struct Beam {
    bool isBeam = false;
    unsigned kind = 0;
    bool inHand = false, exact = false;
    uint32_t frame = 0;                  // the dot's own frame count (OnFrame)
    float start[3] = {}, along[3] = {};  // rel0: the beam's bone on the gun's frame (survey 1)
};
// The beam's draw key (laserrows.h kBeamCount, kBeamStart): only such a draw is worth asking skin.cpp's SightOwnRow about.
inline bool MaybeBeam(unsigned count, unsigned start) {
    return count == 12 && start == 0;
}
void NoteHeldDraw(const HeldNote& note, const float* inverse, const float* game, Beam& beam);

// Hook 2: right after the beam's draw, with the palette it was drawn with (bones: bone 0 the beam's), its draw's way from the world (skin.cpp
// WorldPlacing), its view (ViewOfDraw: vp null when not known) and eye. Draws the dot into the eye's picture (anchor A), or parks it for the eye's sky.
void AfterBeam(int which, ID3D11DeviceContext* ctx, const Beam& beam, const float* bones, const float* fromWorld, const float* origin, bool have,
               const float* vp, int eye, const float* viewToArms);

// Anchor B (effects.cpp Draw0, Draw1, before the game's draw): a dot parked for this eye in this frame drawn just before its sky.
void BeforeSky(int which, ID3D11DeviceContext* ctx, UINT count);

// H2 (effects.cpp HiddenPs, every draw): true to skip this draw, the game's own laser light. drawName and count for survey 3's lines.
bool HideGameDot(ID3D11DeviceContext* ctx, const char* drawName, UINT count);

// The game's constant buffer uploads (skin.cpp HandleUpload, the mod's own copy on AMD), only while H2 or survey 3 needs them.
bool WatchingUploads();
void NoteUpload(ID3D11Resource* resource, const void* bytes, unsigned size);

// Every Map's memory (skin.cpp's Map hook, any map), only while H1 may look through the game's memory: the allocation it's in is never read by H1's
// scan nor written (memory the game maps for the graphics card: uncached on AMD's cards, not always marked so on NVIDIA's).
bool WatchingMaps();
void NoteMap(const void* data);

// Once a frame on the render thread (xr_runtime.cpp, beside ground::OnFrame): its frame count, the shaders, the ray, the hide's arming, the log, H1.
void OnFrame();

}  // namespace laserdot
