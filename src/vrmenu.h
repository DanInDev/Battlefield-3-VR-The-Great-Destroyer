#pragma once
// The menus in the headset: the game's own pause menu standing still in the room, VR SETTINGS beside it, and the laser that points at both with the trigger as
// its click. The owner, 2026-12-22: "if they're side by side, then that's fine. As long as they're not blocking any wording", and "I call it laser pointing, and
// trigger would be like the activate, like the click, basically, like clicking a mouse". On without a line; weapon.txt "menulaser 0" puts everything back as it
// was, "vrpanel 0" leaves the panel out; with either what was chosen on the panel is laid aside too (no panel is there to undo it on), and back with the word.
//
// How. While a menu of the game's is up (menustate.h) the pieces the game draws of it are drawn once into a picture of the mod's (Take, from overlay.cpp)
// instead of over each eye's; the middle of that picture, the menu, goes to the headset as a layer of its own standing in the room, with the panel, the line
// and the dot (Layers, from xr_runtime.cpp). At the flat screen (the main menu before a mission) the screen itself is what the laser points at. The rules are
// in menulaser.h, menumap.h, vrpanel.h, vrkeep.h, snapturn.h and vignette.h, tested by tools/vrmenutest.cpp.

#include <windows.h>
#include <d3d11.h>
#include <openxr/openxr.h>

#include <cstdint>
#include <functional>

namespace vrmenu {

// weapon.txt, its whole text (null: no file). Its own lines are blanked out, as gripicon.h's.
void ReadText(char* text);

// ---- overlay.cpp, the game's draws ----
bool Taking();  // a menu is up and its pieces are taken
bool Take(ID3D11DeviceContext* ctx, const std::function<void()>& draw);

// ---- input.cpp, once a frame with the controllers read ----
struct Hands {
    double ms = 0.0;
    float dt = 0.0f;
    bool there[2] = {};       // left, right
    XrPosef aim[2] = {};
    float trigger[2] = {}, grip[2] = {};  // as read; as play may have them after
    XrVector2f left{}, right{};           // the sticks
    bool pick = false;                    // the button that picks a row (A)
    bool scene = false;                   // a scene's or a seat's: no vignette
    int tick = -1;                        // a light tick wanted in this hand
};
bool Reads();         // the sticks, A and the hands' aims are wanted this frame (a menu up, or a vignette): in plain play not
void Step(Hands& h);
bool Owns(int hand);               // this trigger isn't play's now
bool Mouse(bool fire, bool down);  // the game's mouse buttons: as play has it, or the laser's click
bool PanelHasStick();              // the sticks and A are the panel's (the laser last pointed at it)

// ---- What the panel chose, for those who ask each frame (nothing chosen: as they were) ----
float SnapDegrees();              // 0: the smooth turn
float TurnDegrees(float config);  // degrees a second at the whole stick
float Raised();                   // metres the eyes stand higher
int GameHud();                    // 1 on, 0 off, -1 not chosen (the word "gamehud" says)

// ---- xr_runtime.cpp ----
void Eyes(const XrPosef& left, const XrPosef& right);  // where this frame's pictures are drawn from, in the room
// The same drawn into both eyes' halves of the window's picture (a film of it; frames nothing is handed over), the vignette too if wanted.
void IntoEyes(ID3D11Device* device, ID3D11Texture2D* back, const XrFovf& left, const XrFovf& right, bool ring);
// This frame's layers over the game's own, every frame. screen: the flat screen's, or null. most: how many there is room for, 0 with nothing handed over,
// below 0 while a film has the headset's screen (the game's menu left as it is). How many were added.
int Layers(XrSession session, XrSpace room, XrSpace head, ID3D11Device* device, int64_t format, const XrCompositionLayerQuad* screen,
           const XrCompositionLayerBaseHeader** list, int most);
void Window(ID3D11Device* device, ID3D11Texture2D* back);  // the window on the monitor shows the menu too
void RoomMoved();     // recentered
bool TakeRecenter();  // the panel's RECENTER was picked three seconds ago
void Drop();          // the session is gone, its pictures with it

}  // namespace vrmenu
