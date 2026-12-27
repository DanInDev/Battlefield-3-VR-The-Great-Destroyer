#pragma once

#include <d3d11.h>

#include <cstdint>
#include <functional>

namespace overlay {

// The eyes side by side on the window, each drawn as the game draws a split screen's first view.
// BF3 draws each eye's finished picture onto the window, then that eye's own screen effects (the
// screen's blood, the damage tint), then the HUD once, for the second view. The right eye's view is
// placed at the window's left edge like the left's (views.cpp: placed at the right, its screen
// effects read the scene past its edge while suppressed and smeared the whole eye into streaks,
// 2026-10-30), so all of that comes out at the left edge; here it goes where it belongs: the right
// eye's picture and its own effects into the window's right half, the HUD into both halves.
// From the Draw and DrawIndexed hooks with the vertex or index count; true when it has drawn it.
// (start and base: a DrawIndexed's, for weapon.txt "tail" to read its vertices.)
bool Draw(ID3D11DeviceContext* ctx, UINT count, const std::function<void()>& draw, bool indexed = false,
          UINT start = 0, INT base = 0);

// From the Present hook, before NewFrame: the frame's HUD is done; the enemies' orange markers are
// taken off it (unless SetKeepOrange). What is drawn on this thread from here till NewFrame is the mod's own: Draw leaves it as it is.
void FinishFrame(IDXGISwapChain* swap);
// weapon.txt "orangemarkers 1": the enemies' orange markers left on.
void SetKeepOrange(bool keep);
// weapon.txt "crosshair 1": the game's own crosshair (four ticks round the view's middle) left on.
void SetKeepCrosshair(bool keep);
// weapon.txt "hitmarkers 1": the game's own hit indicator (the X round the view's middle at a hit, on foot and seated: hudmarks.h) left on. Off (the
// default): left out of the HUD.
void SetKeepHitMarkers(bool keep);
// weapon.txt "huddamage 1" or "gamehud 1": the game's red arcs round the view's middle where a hit came from (hudmarks.h) left on. Off (the default): left
// out. Any thread.
void SetKeepDamageArcs(bool keep);

// From the Present hook: a new frame's pictures follow.
void NewFrame();
// The game is about to give its picture another size, at whatever place in a frame (on the drawing thread): what's kept of the old one till the frame's end is let go, or the change
// fails and the game stops with its "DirectX Error" box (seen on 2026-12-26: a headset put on in the level, its lens another than the last one's).
void BeforeResize();

// weapon.txt "tail": log the next frame's choices. "hudfix N": a HUD experiment (0 none).
void LogNextFrame();
void SetHudFix(int mode);
// weapon.txt "hudskip 10-19 40": the HUD's draws with those numbers in each frame (0-255, in the
// order the game draws them) left out, to tell which is which.
void SetHudSkip(const uint64_t (&bits)[4]);
// weapon.txt "hudskiptex 64x32": the HUD's draws whose first texture is that size (width << 16 |
// height, up to four; the first 0: none) left out.
void SetHudSkipTextures(const uint32_t (&sizes)[4]);

// The HUD grab (hudgrab.h, issue #53): the rectangle x0 y0 to x1 y1 (shares of the HUD draws' viewport) of the HUD's own layout drawn again, unplaced,
// into a picture of the mod's own width pixels wide, each frame (the minimap for the left wrist, wristdraw.h). Off: nothing drawn, the picture let go.
void SetHudGrab(bool on, float x0, float y0, float x1, float y1, int width);
// With the grab on (SetHudGrab): these two rectangles (x0 y0 x1 y1, shares of the viewport) left out of the eyes' copies of the HUD, not the
// whole grab (2026-12-15: the game's minimap and counter, on the wrist and the magazine; the rest of the band stays in view).
void SetHudGrabHoles(const float (&a)[4], const float (&b)[4]);
// One more rectangle (x0 y0 x1 y1, shares of the HUD's viewport) left out of the eyes' copies of the HUD, grab or not; null: none. Issue #68: the
// game's points and kill messages while the server's switch has them off (bfvr.sync points off).
void SetHudExtraHole(const float* rect);
// The grab on for the layout's bottom-left corner wide x tall in the HUD viewport's heights (hudgrab BottomLeft: the minimap), and with hide that
// corner left out of the eyes' copies of the HUD (on the wrist instead). SetHudGrab(false, ...) turns it off.
void SetHudGrabCorner(float wide, float tall, int width, bool hide);
// The grab's picture of the frame just finished (AddRef'd), its size and how many HUD draws went into it; false while off or not drawn lately.
bool HudGrab(ID3D11ShaderResourceView** out, int* width, int* height, int* draws);

// How many eyes' pictures have gone onto the window this frame so far (0: the left eye's scene is being drawn, 1: the right eye's, 2: the HUD's time).
int EyePicturesSoFar();
// Both of them so far came from the game's blur: the pause menu's, or a death's ("hudeye" on: the default).
bool PictureBlurred();
// The frame just finished: how many went onto the window in all (NewFrame keeps it). Two in the level's frames; one alone, the film's (filmwatch.h).
int LastFramePictures();
// The frame just finished: both its pictures came from the game's blur, half an eye square (behind the pause menu, a gun drawn or not, and in a death).
// Counted only while WatchBlur is on (src/gearsounds.cpp's words), whatever "hudeye" is; nothing drawn differently for it.
bool LastFrameBlurred();
void WatchBlur(bool on);
// A film on the headset's screen (filmwatch.h, weapon.txt "filmscreen 1"): what the game draws over its one picture is left as the game draws it
// (not a HUD copied into the right eye: a subtitle would come out twice). Set at each Present for the frame that follows.
void SetFilm(bool on);
// The player's soldier there or not, at each Present for the frame that follows: the pause menu's blur is told from a death's by him ("hudeye": the menu's own
// orange stays on it, a death's HUD loses its orange markers as in play).
void SetSoldier(bool there);

// Each eye's own passes (2026-11-25, build\designs\per_eye_effects.md; eyefx.h):
// weapon.txt "dofroute 0": the depth of field's two composites routed by their viewport alone, as before (on by default: by their pixel shaders, each
// view's own over its own eye only).
void SetDofRoute(bool on);
// The game's suppression blur (eyefx kClearMiddle, #126) in both eyes. SetSuppressionBlur: whether this player takes the server's share of it
// ([together] suppression_blur; server false: the campaign, the game's whole). SetServerBlur: that share, 0 none (till a server says) to 1 the game's.
void SetSuppressionBlur(bool on, bool server);
void SetServerBlur(float share);
// "fxcensus 0": no screen effects' census lines (on by default; nothing changes by them).
void SetCensus(bool on);
// "fxreaders 1": an effect on the window with an eye's viewport that reads its view's picture drawn as that view's own pass (off by default).
void SetReaders(bool on);
// "fxhold 1": an effect only the first view draws (three frames without a match) held for the right eye too (off by default).
void SetHold(bool on);
// "huddepth M": the HUD on a flat plane M metres ahead, each eye's copy moved toward the other (0 by default: at infinity, as before; the depth is the
// owner's to choose).
void SetHudDepth(float metres);
// "hudscale K": the HUD drawn K times its size about each eye's middle (1 by default, and for 0 or less; at least 0.5).
void SetHudScale(float k);
// "hudseat 0": a vehicle's HUD on the face, as before; on by default: where the vehicle points (camera::DrawnAhead, #152).
void SetHudSeat(bool on);
// "hudeye 1": the HUD and the pause menu whole in each eye's own square, hurt or not: a HUD draw that comes with the window's viewport (most
// do: the HUD sets none of its own, and the last one set is the second eye's picture's) drawn with an eye's, in both eyes, as the game's own
// come out while the soldier is hurt and all through some levels (overlay.cpp). Only after both views' own pictures: a film, a loading screen
// and the flat main menu as the game starts are never touched; the main menu reached from a mission, with the VR view still on, is drawn over
// both views' pictures and laid like the pause menu. The menus' mouse isn't moved: the game finds the row under the pointer by its layout
// over the whole window (the arrow keys move the highlight, Enter or the right stick's click picks it). 0 (the default till the owner has
// seen it): where the viewport it comes with puts it, as before.
void SetHudEye(int mode);
// Whether the HUD was laid into both eyes' pictures in the last frame ("hudeye 1", not the flat view, no loading screen): what hudplacerun.cpp places its pieces in.
bool HudInEyes();

}
