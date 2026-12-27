#pragma once

// The tank's cabin in the running game (docs/research/tank-cabin.md; the words: weapon.txt "tankcabin"): cabinrules.h fed with the headset and the controllers
// once a frame, the game's camera kept straight ahead while he sits back, the game's finished picture put on the monitor and the cabin drawn round it.
//
// A frame, all of it on the thread the game shows its pictures on (xr_runtime.cpp, RenderFrame): Begin; Hands, out of input::Sync, or Settle where no
// controller was read; Draw, over the game's finished picture before it goes to the headset; Follow, for the next picture's cameras. The game's cameras are
// built on another thread: Build. While Out() is false (the sight's full view, as everybody has it who never pulls himself back) no picture, no camera and
// no control is touched.

#include <atomic>
#include <cstdint>

#include "cabintypes.h"

struct ID3D11Device;
struct ID3D11Texture2D;

namespace cabinways {
struct Rock;   // (cabinways.h)
}
namespace cabinrun {

inline std::atomic<bool> g_out{false}, g_usable{false}, g_feeds{false}, g_builds{false}, g_drawn{false}, g_reads{false};
inline std::atomic<int> g_grips{0};

// He's out of the full view now (the cabin is drawn, or gliding). Any thread.
inline bool Out() { return g_out.load(std::memory_order_relaxed); }
// He could sit back now: the word is on, and the cabin is ready to be drawn. Any thread. (cardplay.cpp: no picture of a control teaches what can't be done.)
inline bool Usable() { return g_usable.load(std::memory_order_relaxed); }
// The picture that went out last had the cabin in it: what the mod lays over a finished picture (the cards) comes after the cabin, not before. Till the next one.
inline bool Drawn() { return g_drawn.load(std::memory_order_relaxed); }

// weapon.txt, read live:
//   tankcabin 0|1       1 (without a line too); 0: everything as without the cabin
//   tankmotion 0|1      the sticks by the hands' motion too, over VR SETTINGS' own pick; without a line that one
//   tankcabinlight 0.3  how brightly the inside is lit, 0.05 to 2 (its screens and the day in the vision blocks stay as they are)
//   tankcabinlog 1      a line a second while he sits back
//   tankcabintest 1|2   1: to the seat by itself, 2: back to the full view, for a film with nobody in the headset; 0 nothing
void ReadBegin();
bool ReadWord(const char* line);
void ReadEnd();

// ---- The frame's steps ----
struct Told {                // what xr_runtime.cpp knows of the frame
    const char* no = nullptr;  // why the sight's own picture isn't up: a load, a film, a scene's camera (null: it is). Then he begins afresh, in the full view
    bool play = false;       // both eyes' pictures are drawn and wanted: the headset asks for frames, or a film's are made without one
    double seconds = 0.0;    // the time the head and the hands were located for
    bool head = false;
    cabin::Pose at;          // the head then, in the room
};
bool Wants();                // he sits at the tank's sight and the cabin is there: Begin needs the head
void Begin(const Told& told, ID3D11Device* device);
struct Pad {                 // a controller, as input.cpp has just read it
    bool tracked = false;    // its place is known, seen or guessed; what is pressed on it counts without that too (beside the cheek no headset sees it)
    cabin::Pose grip;        // in the room
    float squeeze = 0.0f, trigger = 0.0f, x = 0.0f, y = 0.0f;
    bool thumb = false;
};
inline bool Reads() { return g_reads.load(std::memory_order_relaxed) || g_grips.load(std::memory_order_relaxed) != 0; }  // the controllers are wanted
void Hands(const Pad (&pads)[2]);
void Settle();
void NoteRecentered();       // the room was recentred

// What the rest of the mod gets of the controllers from here on, this frame. Feeds: the tank's controls come from the cabin (the sticks' lean, a trigger that
// rests till it's let go). Grip: a grip as the others may read it: 0 while the cabin has it, and after that till it's let go.
inline bool Feeds() { return g_feeds.load(std::memory_order_relaxed); }
void Sticks(float& leftX, float& leftY, float& rightX, float& rightY);
void Triggers(float& right, float& left);
inline float Grip(int side, float squeeze) { return (g_grips.load(std::memory_order_relaxed) >> side & 1) != 0 ? 0.0f : squeeze; }

// ---- The game's cameras ----
// The head the next picture's cameras get, and the eyes their pose is named by (camera::ViewTurn): as much of its turn and its place as the rules say.
void Follow(uint32_t pose, float* turn4, float* place3, cabin::Pose (&eye)[2]);
// tankrun.cpp, as those cameras are built (the builder's thread): how far this picture's is turned up after the gun, radians, for the pose it is built with.
// gun: the gun's rise; hull: the hull's straight ahead from the picture's, to the right; radians both. place, ahead: the camera in the world and the
// picture's straight ahead there, level.
inline bool Builds() { return g_builds.load(std::memory_order_relaxed); }  // a picture asked for by Follow may still come
// rock: how the tank stands and where, for the cabin that leans and rocks with it.
float Build(uint32_t pose, float gun, float hull, const float* place3, const float* ahead3, const cabinways::Rock* rock = nullptr);
// ... and a picture's turn as the headset is to be told it: with that rise.
void Raised(uint32_t pose, float* turn4);
void Shot();                 // the cannon has fired. Any thread

// ---- The picture ----
struct Shown {
    ID3D11Texture2D* back = nullptr;  // the game's finished picture, both eyes side by side: the cabin goes over it
    uint32_t pose = 0;                // the pose it was drawn with, by its number, ...
    cabin::Q4 turn;                   // ... and its turn, as the headset would have been told it
    cabin::Pose eye[2];               // the eyes now, in the room
    float field[2][4] = {};           // the tangents of each eye's field as the headset is told it: left, right, up, down (left and down negative)
};
// On the last centimetres before the glass the full view itself, as it was drawn, still lies over the cabin: then the cabin is to be drawn for the eyes that
// picture was drawn for, or the two would stand apart by the head's move since. Else for the eyes as they are now.
bool AsDrawn(uint32_t pose);
bool Draw(ID3D11Device* device, const Shown& shown);  // true: `back` holds the cabin now, as shown.eye sees it

}  // namespace cabinrun
