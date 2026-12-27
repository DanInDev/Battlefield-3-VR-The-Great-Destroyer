#pragma once
// From a point of the game's menu in the room to the game's own pointer. The game lays its menus out over the whole picture it draws at (4800 x 2400 with two
// eyes side by side, 2400 x 2400 at the main menu as it starts, or whatever [window] size makes it), at one pixel of its interface's 1280 x 720 a pixel, in the
// middle (the pause menu's pieces logged on 2026-12-16: x 1855 to 2940 and y 869 to 1303 of 4800 x 2400). It reads the pointer in that size too, whatever size
// the window on the monitor is (window.cpp tells it so). Pure: tools/vrmenutest.cpp.

#include <algorithm>
#include <cmath>

namespace menumap {

struct Rect {
    int x = 0, y = 0, width = 0, height = 0;
    bool operator==(const Rect& r) const { return x == r.x && y == r.y && width == r.width && height == r.height; }
};

constexpr int kUiWidth = 1280, kUiHeight = 720;       // the game's interface
constexpr int kShownWidth = 1408, kShownHeight = 792;  // the piece of the picture round it that is shown: 16:9, a tenth more (a row's glow, a wide box)

// The interface's own place in a picture that size: in its middle; the whole picture where it is smaller.
inline Rect Middle(int width, int height, int w, int h) {
    w = std::min(w, width), h = std::min(h, height);
    return {(width - w) / 2, (height - h) / 2, w, h};
}
inline Rect Interface(int width, int height) { return Middle(width, height, kUiWidth, kUiHeight); }
inline Rect Shown(int width, int height) { return Middle(width, height, kShownWidth, kShownHeight); }

// (u, v) of what is shown (part: a piece of the picture, or all of it) as a pixel of the picture.
inline void ToPicture(const Rect& part, float u, float v, float& x, float& y) {
    x = part.x + std::clamp(u, 0.0f, 1.0f) * part.width;
    y = part.y + std::clamp(v, 0.0f, 1.0f) * part.height;
}

constexpr unsigned long kSaidMs = 500;  // what is said every frame (the piece the window shows, a menu taken) holds this long without it

// The window on the monitor shows `part` of the picture stretched over all of it (width x height pixels of its own): a pixel of the picture as one of the
// window's, and back. With part the whole picture these are what window.cpp has always done.
inline int ToWindow(float at, int partFrom, int partSize, int window) {
    if (partSize <= 0 || window <= 0)
        return 0;
    return std::clamp(static_cast<int>(std::floor((at - partFrom) * window / partSize)), 0, window - 1);
}
inline int FromWindow(int at, int partFrom, int partSize, int window) {
    if (window <= 0)
        return at;
    return partFrom + static_cast<int>(std::lround((static_cast<double>(at) + (partSize > window ? 0.5 : 0.0)) * partSize / window));
}

// The rows of the game's own lists, for the tick as another lights: 36 pixels each, from 97 down its interface, 95 to 433 across (the pause menu's six). 0 to
// n, or -1 off them. (Another page's rows stand on the same grid; where they don't, the tick alone is off.)
inline int RowAt(const Rect& ui, float x, float y) {
    const float across = x - ui.x, down = y - ui.y - 97.0f;
    return across >= 95.0f && across <= 433.0f && down >= 0.0f && down < 13 * 36.0f ? static_cast<int>(down / 36.0f) : -1;
}

}  // namespace menumap
