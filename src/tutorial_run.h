#pragma once
// The tips and the plain words in the game (tutorial.h: the rules and the table, tutorialdraw.h: the drawing, taught.h: what's been taught; weapon.txt "tips",
// "nowords"). Each Note is one place of the mod's saying what has just happened; Step works out the frame once the hands are done; the eyes' pictures and the
// Present draw it. With nothing to teach where he is and nothing up, a frame is a handful of flags.

#include <openxr/openxr.h>

#include <atomic>
#include <cstdint>

struct ID3D11DeviceContext;
struct ID3D11Texture2D;
struct IDXGISwapChain;
namespace gripicon {
struct Camera;
}

namespace tutorialrun {

// weapon.txt's whole text, each time it is read, before its reader's lines (null: no file): its own lines are blanked out.
//   nowords 0/1        NO AMMO, NO GRENADES, NO C4, NO CLAYMORES (1, the default, without a line)
//   tiplog 1           why no tip may show, said as it changes
//   tiptest <name>     that tip now, whatever has been taught (taught.h's names: tiptest recenter); "tiptest no_ammo", "no_grenades", "no_c4", "no_claymores" the words
//   pouchempty N       a test's: the gun in the hands has no round left in the pouch, once for each new N
//   tipfirst 1         any level taken as the first mission (a test's)
void ReadWords(char* text);

// Once a frame after hands::Update. head: the head's pose the hands were placed from.
void Step(const XrPosef& head);

extern std::atomic<bool> g_teaching;
inline bool Teaching() { return g_teaching.load(std::memory_order_relaxed); }  // something is left to teach where he is
void NoteSticks(XrVector2f left, XrVector2f right);  // the sticks as read (input.cpp, while Teaching)
void NoteRecentered();                               // the view recentered by the stick's click held
void NoteProfile(const char* path);                  // the right hand's controller
void NoteMenu();                                     // B held has just asked for the game's menu
void NoteClick(bool grenadeLauncher = false);        // a pull of the trigger that clicked: the gun, or the grenade launcher under it, is empty
void NoteLauncherOpen();                             // each frame the belly gives the round of the grenade launcher under the rifle (m320.h's bellyForM320)
// Each frame: the grenades carried (-1 not known), the hand whose squeeze at the left chest found none, the one holding one (-1 none).
void NoteGrenades(int count, int noneBy, int holding);
void NoteCharges(int claymores, int c4, int held, bool holding);  // ... the right chest's: held 0 a claymore, 1 C4, -1 none; holding: one of them or the clacker

// Whether the sign over a gun on the ground shows now: only in Semper Fidelis, till he has taken one up. Any thread.
bool SignOverGun();
// ... and one that keeps its sign after that: the shotgun at Semper Fidelis' jammed door, till he has had it. name: the prompt's own text id. Any thread.
bool KeepsSign(const char* name);

// A tip or a word is up: the eyes' cameras and depth are wanted (gripicon_run.cpp keeps them).
extern std::atomic<bool> g_up;
inline bool Up() { return g_up.load(std::memory_order_relaxed); }
// gripicon's own answer to "is anything up" passed through: with a prompt's ring up no tip comes. True with either.
bool Also(bool ring);
void EyePicture(ID3D11DeviceContext* ctx, int picture, const gripicon::Camera& camera, ID3D11Texture2D* depth, float nearPlane, float farPlane);
void Present(IDXGISwapChain* swap);

}  // namespace tutorialrun
