#pragma once

// Where the game's soldier HUD lands in the stereo picture (2026-12-15, docs/research/hud-layout.md). In stereo the game lays its minimap
// and its ammo and grenade counter out against the screen safe area (GstRender.ScreenSafeAreaWidth, Height in its profile) and pushes them
// further out the bigger [window] size is: at the usual 0.95 they fall off the picture above size ~2400. tools/gamesettings.ps1 sets the
// safe area from the size ("auto", GsSafeArea: the same line as SafeAreaFor), so they sit ~6% of the width in from the edges, and the wrist
// and the magazine draw them from one grab (wristdraw.cpp). Measured on the bench in "wristtest 3"'s grab of the whole HUD (1200x600 for the
// 2:1 back buffer): the counter's right edge 5.6% in at size 2900, safe 0.70; 6.3% at 2560, 0.78; 2.5% at 2900, 0.75; 12.1% at 2900, 0.60;
// 10.8% at 2400, 0.75. Header only, no game: tools/hudsafetest.cpp.

#include <algorithm>

#include "hudgrab.h"

namespace hudsafe {

// The safe area "auto" gives for [window] size (tools/gamesettings.ps1 GsSafeArea: "hudsafe: 0.825 0.00026 2400 0.60 0.95").
inline constexpr float kSafeAt = 0.825f, kSafePerPixel = 0.00026f, kSafeSize = 2400.0f, kSafeLeast = 0.60f, kSafeMost = 0.95f;

inline float SafeAreaFor(int size) {
    return std::clamp(kSafeAt - kSafePerPixel * (static_cast<float>(size) - kSafeSize), kSafeLeast, kSafeMost);
}

// How far in from the picture's side edges (a share of its width) the game's corners sit for a safe area and a size: the measurements
// above, fitted (within 0.003 of each).
inline float MarginFor(float safe, int size) {
    return 0.108f - 0.64f * (safe - 0.75f) - 0.000166f * (static_cast<float>(size) - 2400.0f);
}

// The corners usable on the wrist: on the picture with room to spare (the measured range), else the mod's own.
inline constexpr float kLeastMargin = 0.02f, kMostMargin = 0.16f;
inline bool Usable(float margin) {
    return margin >= kLeastMargin && margin <= kMostMargin;
}

// The minimap (its tilted square, the team bars over it, the compass under it) and the counter (ammo, grenades, health) in shares of the
// HUD's viewport, for a margin: at 2900, 0.70 (margin 0.057) the square spans 0.055-0.094 across, 0.84-0.93 down with the bars and the
// compass; the counter 0.905-0.943 across, 0.885-0.94 down.
inline hudgrab::Rect Minimap(float margin) {
    return {margin - 0.014f, 0.83f, margin + 0.047f, 0.955f};
}
inline hudgrab::Rect Counter(float margin) {
    return {1.0f - margin - 0.045f, 0.875f, 1.0f - margin + 0.008f, 0.95f};
}
// The one grab both are drawn from (and left out of the eyes' HUD): the bottom band between them, a little wider.
inline hudgrab::Rect Band(float margin) {
    return {std::max(0.0f, margin - 0.03f), 0.82f, std::min(1.0f, 1.0f - margin + 0.03f), 0.965f};
}

// The game's points and kill messages, left out of the eyes while the server's switch has them off (bfvr.sync points off, issue #68): the
// middle below the crosshair down to its line of words ("ENEMY KILLED 100"). Measured 2026-12-16 at the bench's first kill of the human's own: that line
// at y 0.763, who killed whom with what at 0.826 (below it: the squad list, x 0.39-0.46, y 0.80-0.83, and the killer's name stay).
inline constexpr float kPoints[4] = {0.36f, 0.52f, 0.64f, 0.795f};
// That line of words alone, while the points are shown beside the gun instead (worldmarks.h): its widget is one other messages share.
inline constexpr float kPointsWords[4] = {0.36f, 0.735f, 0.64f, 0.795f};

}  // namespace hudsafe
