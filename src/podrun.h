#pragma once
// Going Hunting's targeting pod on its screen, in the game (podscreen.h has the rules and why; weapon.txt "podscreen", "podzoom", "podstick", "podscale"): the rules' state kept
// frame by frame, what the game's view builder says of the pod's own camera, the words, the log. With the player in no pod seat it costs a few numbers
// compared a frame and nothing a draw.

#include "podscreen.h"

namespace podrun {

// weapon.txt's reader (skin.cpp ReadWeaponSelection). Word: true for a line of these words, taken. WordsRead: the whole file read, or none there: the
// lines taken since the last call in force, a word without a line its default; said as it changes.
bool Word(const char* line);
void WordsRead();
// "podscreen" 1 or 2 now (for the seat's line in the log).
bool WordOn();

// Each frame at Present, render thread, before the view count is set (xr_runtime.cpp OnPresent): the frame just finished. perEye: the per-eye stereo
// view; session: a VR session running, its swapchains made (the picture's size in pixels with it, for the log); soldier: in a level, the player there.
void Step(bool perEye, bool session, bool soldier, int pixelsWide, int pixelsHigh);

// What the headset gets for the frame just finished, and whether the game is asked for one view in the frames to come. Render thread.
podscreen::Show Show();
inline bool Shown() { return Show() != podscreen::Show::kEyes; }
bool OneView();
// Between the two kinds of frame, or in the one: the window keeps the shape it has (xr_runtime.cpp).
inline bool Busy() { return OneView() || Shown(); }

// The view builder (views.cpp BuildViewsHook, its own thread), each build as the game made it, before the eyes are made: how many views, the first one's
// main camera (its rows, place and field of view).
void OnBuild(unsigned views, const float* mainCamera, float fov);

// The screen's place in the room, taken once a sitting from the eyes as located for this frame (eyes: the middle between them; null: not located now),
// again after a recenter (RoomMoved). False with none yet.
bool Place(const float* eyes, podscreen::Pose& pose, float& width);
void RoomMoved();
// The picture given to the runtime's swapchain, or not taken.
void NoteHanded(bool taken);

// The right stick as the pad's in the pod seat (input.cpp, in jetseat::LookStick's place): false with "podstick 0", the back seat's map then.
bool Stick(float x, float y, short& sx, short& sy);
// The pod's zoom button (input.cpp's right mouse button) for the left trigger's pull (jetseat::RouteButtons): "podzoom".
bool ZoomDown(bool pull);

}  // namespace podrun