#pragma once

// A line under a film's screen: how to skip it (2026-12-22, for weapon.txt "filmscreen 1"). The game draws no words of its own over a film that are known
// of, and nothing told a player that the right stick's click skips one. Shown for kShownMs under the first film of a launch
// that may be skipped, never again after it (a tip, not a sign: the view stays empty), and only while the game says it may be
// skipped (filmrun::Skippable), as a second small layer of the headset's own below the film: nothing is drawn into the film or into the window.
// "filmscreen 1 2.5 2.4 0" leaves it out.
//
// Place and Shown are pure: tools/filmsigntest.cpp runs them, and Paint.

#include <cmath>
#include <cstdint>
#include <vector>

#include "filmwatch.h"

namespace filmhint {

constexpr char kText[] = "Click the right stick to skip";
constexpr int kPixelsWide = 1024, kPixelsTall = 96;
constexpr double kShownMs = 10000.0;
constexpr float kOfFilm = 0.42f;     // its width, of the film's
constexpr float kGapOfFilm = 0.03f;  // the gap under the film, of the film's width

// Below the film's quad (its pose and its height; filmWidth the film's part across), upright and turned as it is: the pose and the size, metres.
inline filmwatch::Pose Place(const filmwatch::Pose& film, float quadTall, float filmWidth, float& across, float& tall) {
    across = kOfFilm * filmWidth;
    tall = across * static_cast<float>(kPixelsTall) / static_cast<float>(kPixelsWide);
    filmwatch::Pose p = film;  // (the film's turn is about the upright alone: straight down is straight down)
    p.position[1] -= quadTall * 0.5f + kGapOfFilm * filmWidth + tall * 0.5f;
    return p;
}

// since: the clock when the line first stood under a film of this launch (below 0: not yet), kept by the caller.
inline bool Shown(bool wanted, bool skippable, double since, double ms) {
    return wanted && skippable && (since < 0.0 || ms - since < kShownMs);
}

// The line's picture: white on black, greys alone (the same bytes in either order of red and blue), kPixelsWide x kPixelsTall. Empty: not made.
std::vector<uint32_t> Paint();

}  // namespace filmhint
