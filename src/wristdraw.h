#pragma once

// The ammo counter on the right wrist in the game (issue #22): the wrist glance (wristglance.h, #58) on the gun hand's wrist, the counter's picture
// (wristpanel.h, #59) with the server's counts (posebridge::ServerAmmo: the gun's rounds, the pouch's, the magazine's size), drawn into both eyes'
// halves of the window as it goes to the headset (from the Present hook, before the headset's copy: xr_runtime.cpp OnPresent), each eye through its
// own projection (wristview.h; views.h LastCameras, EyeOffset), over the finished picture as the HUD is.
//
// Together mode with bf3vr.ini [together] wrist_panels = 1 (default 0: nothing runs). Never with the eyes' pictures off-centre (weapon.txt
// "offcentre": the projection here is the centred one), nor with only one view.
//
// weapon.txt "wristtest 1" (the bench, nobody in the headset): a made-up head looking down at a made-up right wrist turned to the eyes
// (wristview BenchPose), through the same glance, with the server's counts (as last told: "rcon bfvr.sync fake reach" makes the bench's player a
// VR player for the server, whose pouch then holds the spare rounds, but the client Lua then polls no pose); "wristtest 2" with made-up counts
// (27 over 4/30) when the server says none. Every 2 s a line says where the counter's corners landed in each eye (pixels of the window's back buffer). The line taken away stops it.

#include <dxgi.h>
#include <openxr/openxr.h>

namespace wristdraw {

// From the frame loop with the head the hands are placed from (xr_runtime.cpp, beside hands::Update). Render thread.
void NoteHead(const XrPosef& head);

// From the Present hook, the eyes side by side in the back buffer, before the headset's copy. Render thread.
void Present(IDXGISwapChain* swap);

// weapon.txt "wristtest N" (0 off).
void SetTest(int mode);

}  // namespace wristdraw
