#pragma once

// The glance panels (the owner, 2026-12-05: quicker than BF4-VR's, and three of them): the minimap on the left wrist, looked at
// (wristglance QuickWrist); the ammo card at the held gun's magazine, looked at from the gun's side (wristglance Magazine: the rounds loaded,
// the magazines left, the grenades; the gun hand the one on the pistol grip, hands::GripHand); the round's objectives' markers while
// either hand is held flat at the brow (browglance.h): since 2026-12-06 (the owner: "the in-world markers") a marker at each objective where it
// is in the world (objmarks.h: its letter, its side's colour, its distance), from the client Lua's list (posebridge::Objectives), not the HUD; one out
// of the view waits at its edge with an arrow ([together] scout_look 0: no markers). Each fades in and out (glancefade.h), and while both hands are on
// the gun neither the wrist nor the brow counts.
// The rest of the HUD (hits, points, people, the use prompt; issue #100) is worldmarks.h, drawn from here with the same cameras.
//
// Before 2026-12-05: the ammo counter on the right wrist in the game (issue #22): the wrist glance (wristglance.h, #58) on the gun hand's wrist, the counter's picture
// (wristpanel.h, #59) with the server's counts (posebridge::ServerAmmo: the gun's rounds, the pouch's, the magazine's size), drawn into both eyes'
// halves of the window as it goes to the headset (from the Present hook, before the headset's copy: xr_runtime.cpp OnPresent), each eye through its
// own projection (wristview.h; views.h LastCameras, EyeOffset), over the finished picture as the HUD is.
// The minimap on the left wrist (#53) likewise, through the left wrist's glance: the game's own minimap, its corner of the HUD drawn again each frame
// into a picture of the mod's (overlay.h SetHudGrabCorner, hudgrab.h) and painted there see-through; while the panels are on, that corner is left
// out of the head-locked HUD whether the wrist is looked at or not.
//
// Together mode with bf3vr.ini [together] wrist_panels = 1 (the default; 0: nothing runs). Never with the eyes' pictures off-centre (weapon.txt
// "offcentre": the projection here is the centred one), nor with only one view.
//
// weapon.txt "wristtest 1" (the bench, nobody in the headset): a made-up head looking down at a made-up right wrist turned to the eyes
// (wristview BenchPose), through the same glance, with the server's counts (as last told: "rcon bfvr.sync fake reach" makes the bench's player a
// VR player for the server, whose pouch then holds the spare rounds, but the client Lua then polls no pose); "wristtest 2" with made-up counts
// (27 over 4/30) when the server says none; both show the minimap on a made-up left wrist beside it. "wristtest 3" the whole HUD on the left wrist,
// opaque, and written once to hudgrab.bmp beside the DLL (research: kMinimapWide/Tall were measured off it); "wristtest 4" both hands held down (no
// panel, the corner still empty); "wristtest 5" a level head with the right hand saluting at the brow: the objectives' markers (two made-up
// M-COMs ahead when the client Lua told none). In modes 1-3 the right grip is moved so its gun's magazine sits where its wrist was (the ammo card there). Every 2 s a line says where each panel's corners landed in each eye (pixels of the window's back buffer), or that
// none was drawn. The line taken away stops it.
//
// The minimap and the counter are the game's own (its HUD's bottom band grabbed, each corner drawn from it, the band left out of the eyes' HUD)
// while the profile's safe area puts them on the picture (hudsafe.h; together\gamesettings.txt ScreenSafeArea auto); else the mod's own.

#include <dxgi.h>
#include <openxr/openxr.h>

#include "hudgrab.h"

namespace wristdraw {

// The minimap's corner of the HUD's own layout, in the HUD viewport's heights (hudgrab BottomLeft), and how wide it's grabbed (#53: overlay.h
// SetHudGrabCorner). Measured on the bench 2026-12-03 in "wristtest 3"'s hudgrab.bmp (the whole HUD of a 4800x2400 window at 1200x600): the
// map's picture 49x46 px from the left edge, the team bars above it from row 535, the compass strip below it to 82 px across: 0.072 x 0.115 of
// the window, the squad list starting at 0.077 (left on the HUD).
inline constexpr float kMinimapWide = 0.144f, kMinimapTall = 0.115f;
inline constexpr int kMinimapPixels = 512;
// The game's bottom band (hudsafe.h Band: its minimap and its counter, 2026-12-15) grabbed this many pixels wide: the counter ~190 px of it.
inline constexpr int kBandPixels = 4096;

// From the frame loop with the head the hands are placed from (xr_runtime.cpp, beside hands::Update). Render thread.
void NoteHead(const XrPosef& head);

// From the Present hook, the eyes side by side in the back buffer, before the headset's copy. Render thread.
void Present(IDXGISwapChain* swap);

// weapon.txt "wristtest N" (0 off).
void SetTest(int mode);

}  // namespace wristdraw
