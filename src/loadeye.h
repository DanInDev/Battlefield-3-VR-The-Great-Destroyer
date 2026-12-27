#pragma once

// The game's loading screens whole in both eyes (2026-12-16, Comrades: build\survey\loading_1216). In a level the game's window is the two eyes side
// by side and the headset gets each eye its half of it (xr_runtime.cpp HalfImage). While the game loads (LOAD LAST CHECKPOINT, a death, a mission's
// start) it draws neither eye, only its loading screen in the middle of the whole window, across the seam between the halves: the left eye had that
// picture's left half at its right edge and the right eye the rest at its left edge, for the 3 to 8 s of every load. With weapon.txt "loadeye 1" both
// eyes get the window's middle half for those frames (MiddleRect: as wide and as tall as an eye's own half), so the same picture whole, in its own
// shape, and the window's one picture (streamview.cpp) is made from that part too.
//
// How a loading screen is told, by the count the films are told by (filmwatch.h): how many finished pictures the game put onto the window in the very
// frame at Present (overlay.h LastFramePictures). Two at least in every frame of a level, of its scenes, of the pause menu, of a death with the world
// still drawn (blurred behind the last two, but drawn), and of the main menu, whose background is drawn for both eyes as well; one in a film's; none in a
// loading screen's, whose few draws are all blended. (That count is the same with weapon.txt "hudeye" on and off. overlay.cpp's g_viewPictures isn't one
// to go by: it is counted with "hudeye 1" alone, so without it every frame would look like a load.) So: no picture, and no soldier of the player's, for
// kStartMs and kStartFrames frames in a row starts it, while the count is in force (xr_runtime.cpp LoadStep) and has counted both eyes since it came
// into force, so it is known to work here. Every frame shown this way is such a frame itself: the first with any picture in it, or with the soldier
// there, has ended it already, and goes to the eyes as ever. Unsure is no loading screen.
//
// The mod's logs up to that day: 250,744 seconds in a level, 5 of them without an eye drawn, each the first of a launch's first level (the window just
// made two eyes wide); in all 374 loads that told both, the eyes' pictures were back 0.64 s or more before the soldier. A film needs the soldier there
// and one picture a frame, a loading screen neither, so the two are never on together (tools/loadeyetest.cpp runs both over the same frames).
//
// Header only: tools/loadeyetest.cpp runs it.

namespace loadeye {

// What weapon.txt without a "loadeye" line gives: on since 2026-12-22 (on in the owner's own play of 2026-12-17, every load of an hour of Comrades; without it
// every player's loading screen was cut in two between the eyes).
inline constexpr bool kOnByDefault = true;

constexpr double kStartMs = 300.0;  // no picture and no soldier this long ...
constexpr int kStartFrames = 8;     // ... and this many frames in a row (a stall, however long, is one frame)

struct State {
    bool on = false;        // this frame is shown as a loading screen
    bool eyesSeen = false;  // both eyes' pictures counted in a frame since the count came into force
    double runFrom = -1.0;  // the first frame of this run without a picture or a soldier (-1: none)
    int runFrames = 0;      // the run's frames so far
    double shownFrom = 0.0;  // (on) when it came on
    int shownFrames = 0;     // the frames shown this way; kept once it's over, with shownFrom and runMs, for the log
    double runMs = 0.0;      // how long the run was when it ended
};

enum class Change { kNone, kStarted, kEnded };
enum class Why { kNone, kPicture, kSoldier, kNotCounting };

// One frame at Present, before it goes to the headset. counting: the count of pictures means something (per-eye stereo with the right eye drawn at the
// left, in a window it counts in: Counts); soldier: the player's soldier is there; pictures: the frame's unblended pictures over the whole window; ms:
// a clock in milliseconds. s.on then says whether this very frame is shown as a loading screen.
inline Change Step(State& s, bool counting, bool soldier, int pictures, double ms, Why* why = nullptr) {
    if (why)
        *why = Why::kNone;
    if (!counting)
        s.eyesSeen = false;
    else if (pictures >= 2)
        s.eyesSeen = true;
    const Why other = !counting ? Why::kNotCounting : pictures != 0 ? Why::kPicture : soldier ? Why::kSoldier : Why::kNone;
    if (other != Why::kNone || !s.eyesSeen) {
        s.runMs = s.runFrom < 0.0 ? 0.0 : ms - s.runFrom;
        s.runFrom = -1.0, s.runFrames = 0;
        if (!s.on)
            return Change::kNone;
        s.on = false;
        if (why)
            *why = other;
        return Change::kEnded;
    }
    if (s.runFrom < 0.0)
        s.runFrom = ms, s.runFrames = 0;
    ++s.runFrames;
    if (s.on) {
        ++s.shownFrames;
        return Change::kNone;
    }
    if (s.runFrames < kStartFrames || ms - s.runFrom < kStartMs)
        return Change::kNone;
    s.on = true;
    s.shownFrom = ms;
    s.shownFrames = 1;
    return Change::kStarted;
}

// Whether overlay.cpp counts pictures in a window this size: the eyes' two squares side by side, 1000 rows or more (the viewport its Draw looks for).
// In any other every frame has none, whatever the game draws.
constexpr bool Counts(int width, int height) { return height >= 1000 && width == 2 * height; }

// The part of the window's picture an eye is handed (pixels).
struct Rect {
    int x = 0, y = 0, width = 0, height = 0;
};
// In a level: its own half, the left eye's (eye 0) at the left edge, the right eye's (1) beside it. (Of an odd width the last column is nobody's.)
constexpr Rect HalfRect(int width, int height, int eye) {
    const int half = width > 0 ? width / 2 : 0;
    return {eye == 1 ? half : 0, 0, half, height > 0 ? height : 0};
}
// Of a loading screen: the same for both, as wide as a half, from the middle (an odd column over goes to its right).
constexpr Rect MiddleRect(int width, int height) {
    const int half = width > 0 ? width / 2 : 0;
    return {(width > 0 ? width - half : 0) / 2, 0, half, height > 0 ? height : 0};
}

}  // namespace loadeye
