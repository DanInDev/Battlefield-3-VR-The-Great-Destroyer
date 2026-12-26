#pragma once

#include <atomic>
#include <cstdint>
#include <functional>

#include "crewrun.h"
#include "jetseat.h"
#include "mountgun.h"

struct ID3D11DeviceContext;

// Thunder Run's tank running (src/tankseat.h has its rules; docs/research/tank.md the reasons): the seat's state for every gate, its controls into the
// game's pad and keys, its level picture, the sight's dark box left undrawn, weapon.txt's words for it.
namespace tankrun {

extern std::atomic<bool> g_driving;
extern std::atomic<int> g_glass;  // times the sight's glass is drawn for both eyes (0: not by the mod)
extern std::atomic<float> g_magnify;  // times the eyes' picture is magnified, the tank's own zoom (tankzoom.h); 1 not at all, and always off the tank
extern std::atomic<int> g_hide;  // what of the sight's own mesh isn't drawn now: 1 its box, 2 its glass; 0 off the tank

// The player drives the tank now, or sits in another of the tank missions' seats (crewrun.h: inside the turret, the drone's). Any thread.
inline bool Driving() { return g_driving.load(std::memory_order_relaxed) || crewrun::Drone(); }
// What the tank holds quiet (tankseat::Quiet). Any thread.
bool Quiet(mountgun::What w);

// Each frame, from mountseat::Frame: this frame's read of the seat (vehicle: the vehicle's address) and the seconds now. hull: reads a vehicle's
// transform (right, up, forward, place).
using HullFn = bool (*)(uint32_t vehicle, float* m16);
void Frame(const mountgun::SeatRead& read, uint32_t vehicle, double now, HullFn hull);

// The picture's frame for this build of the game's camera (mountseat::JetBuild asks it off the jet, with its own arguments): true when the eyes are to be
// this level frame turned by the head. gameFov: the game camera's angle as built (radians), for the zoom.
bool Build(const float* gameRows, int cameraKind, bool rowsLeft, jetseat::Frame& frame, float gameFov = 0.0f);

// The tank's own zoom (tankzoom.h), for the eyes being built (views.cpp, camera.cpp; after Build): the times, an angle drawn that much narrower, and a camera's
// rows, already the head's, with their way off the gun drawn a share as large. Without it nothing is changed.
inline float Magnify() { return g_magnify.load(std::memory_order_relaxed); }
float Narrowed(float fov);
void ZoomTurn(float* rows16);

// Each build of the two eye views (views.cpp): the game camera's place and the two main cameras (16 floats), for the sight's glass.
void NoteEyesNow(const float* gameEye, const float* left, const float* right);
inline void NoteEyes(const float* gameEye, const float* left, const float* right) {
    if (Driving())
        NoteEyesNow(gameEye, left, right);
}

// The controls, from input.cpp's Sync. A key by its scan code, sent as that very key.
using KeyFn = void (*)(uint16_t scan, bool down);
struct Controls {
    float rightTrigger = 0.0f, leftTrigger = 0.0f;
    bool a = false, x = false, leftClick = false, rightClick = false;
};
void Press(const Controls& in, KeyFn key);
bool Fire();   // the fire button down, by the last Press
bool Boost();  // the sprint key down
bool Zoom(bool was);  // the game's zoom key down (the right mouse button); was: as it would be without the tank's zoom
bool ZoomWord();      // weapon.txt "tankzoom" is on: the left trigger is the zoom (else the smoke's key). Any thread
// The two sticks, into the pad's triggers and sticks. keys: the game isn't reading its pad, so want (W, S, A, D) gets the left stick's.
void Sticks(float leftX, float leftY, float rightX, float rightY, bool keys, bool* want);
// Everything let go. pads: the pad's sticks and triggers too, at once (else they let go by themselves 250 ms after the last Sticks).
void Release(bool pads, KeyFn key);

// The sight's own mesh, asked for each indexed draw.
bool HideNow(ID3D11DeviceContext* ctx, unsigned count, unsigned start, int what);
inline bool Hide(ID3D11DeviceContext* ctx, unsigned count, unsigned start) {
    const int what = g_hide.load(std::memory_order_relaxed);
    return what != 0 && HideNow(ctx, count, start, what);
}

// The sight's glass drawn for both eyes (tankseat::GlassMove). which: the immediate (0) or a deferred (1) context's functions; draw: the game's own call.
// False: not it, or it can't be: drawn as the game does (it hasn't drawn).
bool GlassNow(int which, ID3D11DeviceContext* ctx, unsigned count, unsigned start, const std::function<void()>& draw);
template <class DrawFn>
inline bool Glass(int which, ID3D11DeviceContext* ctx, unsigned count, unsigned start, const DrawFn& draw) {
    return g_glass.load(std::memory_order_relaxed) != 0 && count == 42 && GlassNow(which, ctx, count, start, draw);
}

// weapon.txt: ReadBegin before its lines, ReadWord each (true: it was one of the tank's), ReadEnd after them; without the file the first and the last.
void ReadBegin();
bool ReadWord(const char* line);
void ReadEnd();

}  // namespace tankrun
