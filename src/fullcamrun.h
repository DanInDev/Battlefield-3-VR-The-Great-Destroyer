#pragma once
// Going Hunting's targeting pod and Thunder Run's drone seen from inside, in the game (fullcam.h has the rules and why; weapon.txt "podfull", on without a
// line): the eyes' cameras at the game's own camera, the game's zoom over the whole view, its symbols and its target boxes on what they mark in both eyes. In
// no such seat it costs one load a build and one a draw of 6 or 3480 indices.

#include <windows.h>

#include <atomic>
#include <cstdint>
#include <functional>

#include "jethud.h"
#include "jetseat.h"

struct ID3D11DeviceContext;

namespace fullcamrun {

extern std::atomic<bool> g_on;  // (On's)

// weapon.txt's words, by podrun.cpp's Word and WordsRead.
bool Word(const char* line);
void WordsRead();
bool WordOn();   // all round him now: VR SETTINGS' TARGET CAM where he chose, else "podfull"

// Each frame at Present (podrun::Step), render thread. seat: the player is in one of the two; drone: the drone's; perEye: the per-eye stereo view.
void Frame(bool seat, bool drone, bool perEye);
// The two eyes stand at such a camera (from the Present after the seat is taken).
inline bool On() { return g_on.load(std::memory_order_relaxed); }

// The head's turn the picture is made and handed over with (xr_runtime.cpp, as the view turn is published; x, y, z, w): at life size left as it is, enlarged
// the picture's middle. True: changed.
bool Head(float* q);
void TurnPose(const float* head, const float* middle, float* eye);  // an eye's own turn (x, y, z, w), given by the head's, by the middle's instead

// The view builder (views.cpp MakeEyes), after BeginViews. Build: the frame for camera::SetFrameJet, false when this build's camera isn't one of the two.
bool Build(const float* gameRows, int cameraKind, bool rowsLeft, float gameFov, jetseat::Frame& frame);
// ... and of that build: the eyes' distance times this, and the angle to draw a camera with (fovPair: the camera's two angles).
float EyeShare();
void WriteFov(float* fovPair, float eyeFov);
void NoteEyes(const float* gameEye, const float* left, const float* right);

// The angle the eyes' cameras really have, given the one the headset is told (skyrays.cpp).
float TrueFov(float told);

// The controls (render thread): podrun's Stick and ZoomDown ask these while On; the drone's left trigger comes from crewrun.
void Stick(float x, float y, short& sx, short& sy);
bool ZoomDown(bool pull);
void Hold(bool pull);  // "podzoom hold": the close view while the trigger is held
void DroneTrigger(bool pull);
void DroneStick(float x, float y, short& sx, short& sy);  // the pad's value for the drone's camera, its speed even over the throw

// The camera's own symbols: drawn for its eye as seen from the game camera's place, always the same size. False: the game draws it.
inline bool Wants(UINT count, UINT start) { return (count == 6 || count == 3480) && start == 0 && On(); }
bool Draw(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, const std::function<void()>& draw);

// jethuddraw.h's LayerReady and TakeLayer for these seats: the HUD's orange boxes laid on their targets in both eyes.
bool LayerReady();
bool TakeLayer(jethud::Layer& out);

}  // namespace fullcamrun
