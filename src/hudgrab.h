#pragma once

// A rectangle of the game's own HUD layout drawn again into a small picture of the mod's own (issue #53: the minimap for the left wrist). Each HUD draw
// (overlay.cpp, after its eyes' copies) is drawn once more with its viewport moved and scaled so that the rectangle fills the picture, and the game's
// own scissor rectangle, if it has one on, moved and scaled with it (as overlay.cpp DrawPlaced places it for the eyes). The rectangle is in shares of
// the draw's own viewport (0 0 1 1: all of it), so it is the same part of the layout whatever the window's size. The same rectangle is left out of
// the eyes' copies (overlay.cpp DrawOutside: each copy drawn once for each band round it, Outside) while the minimap is on the wrist. Header only, no
// game: tools/hudgrabtest.cpp checks it, on a software graphics card too.

#include <algorithm>
#include <cmath>

namespace hudgrab {

struct Rect {
    float x0 = 0.0f, y0 = 0.0f, x1 = 1.0f, y1 = 1.0f;  // shares of the draw's viewport, top left to bottom right
};

struct View {
    float x = 0.0f, y = 0.0f, w = 0.0f, h = 0.0f;
};

struct Pixels {
    long left = 0, top = 0, right = 0, bottom = 0;
};

struct Plan {
    int width = 0, height = 0;  // the picture's size
    View viewport;               // the draw's viewport moved and scaled into the picture
    float scale = 0.0f;          // picture pixels per target pixel
    float originX = 0.0f, originY = 0.0f;  // the rectangle's top left in the target's pixels
};

// The viewport the game laid the HUD out for. That is always the window both eyes are in, twice as wide as high, but on some starts of the game it
// draws it into one eye's square of it instead (2026-12-16, on the bench four starts in a row: the HUD whole in each eye, squeezed to half its
// width; the grab was black and the corners stayed in the eyes). The shares of the layout are the same either way, so a grab planned for this one
// holds the same picture; the square's scissor rectangles are stretched with it.
inline bool Squeezed(const View& vp) { return vp.h > 0.0f && std::fabs(vp.w - vp.h) <= 1.0f; }
inline View LaidOut(const View& vp) { return Squeezed(vp) ? View{vp.x, vp.y, 2.0f * vp.h, vp.h} : vp; }
inline Pixels LaidOut(const View& vp, const Pixels& p) {
    if (!Squeezed(vp))
        return p;
    const auto x = [&](long v) { return static_cast<long>(std::lround(vp.x + 2.0f * (static_cast<float>(v) - vp.x))); };
    return {x(p.left), p.top, x(p.right), p.bottom};
}

// The picture's size and the draw's viewport in it, for a rectangle of the draw's viewport vp drawn width pixels wide (its height kept in
// proportion, the target's pixels square). False for a rectangle without area or a viewport without size.
inline bool PlanFor(const View& vp, const Rect& r, int width, Plan& out) {
    const float rw = (r.x1 - r.x0) * vp.w, rh = (r.y1 - r.y0) * vp.h;
    if (!(rw >= 1.0f) || !(rh >= 1.0f) || width < 1 || width > 8192)
        return false;
    out.width = width;
    out.scale = width / rw;
    out.height = std::max(1, static_cast<int>(std::lround(rh * out.scale)));
    if (out.height > 8192)
        return false;
    out.originX = vp.x + r.x0 * vp.w;
    out.originY = vp.y + r.y0 * vp.h;
    out.viewport = {(vp.x - out.originX) * out.scale, (vp.y - out.originY) * out.scale, vp.w * out.scale, vp.h * out.scale};
    return true;
}

// The game's scissor rectangle (target pixels) in the picture, cut to the picture: left >= right or top >= bottom: nothing of the draw is inside.
inline Pixels ScissorFor(const Plan& p, const Pixels& game) {
    Pixels s;
    s.left = static_cast<long>(std::floor((game.left - p.originX) * p.scale));
    s.top = static_cast<long>(std::floor((game.top - p.originY) * p.scale));
    s.right = static_cast<long>(std::ceil((game.right - p.originX) * p.scale));
    s.bottom = static_cast<long>(std::ceil((game.bottom - p.originY) * p.scale));
    s.left = std::clamp<long>(s.left, 0, p.width);
    s.right = std::clamp<long>(s.right, 0, p.width);
    s.top = std::clamp<long>(s.top, 0, p.height);
    s.bottom = std::clamp<long>(s.bottom, 0, p.height);
    return s;
}

// A rectangle in the layout's bottom-left corner measured in the viewport's heights (the game lays its HUD out by the window's height and
// anchors the minimap to that corner: measured at 4800x2400 only, #53), as shares of a viewport width over height aspect wide.
inline Rect BottomLeft(float wide, float tall, float aspect) {
    Rect r;
    r.x0 = 0.0f;
    r.x1 = aspect > 0.0f ? std::min(1.0f, wide / aspect) : 0.0f;
    r.y0 = std::max(0.0f, 1.0f - tall);
    r.y1 = 1.0f;
    return r;
}

// Where part (shares of the viewport) lies in the picture grabbed of within (shares too): u0 v0 u1 v1, the picture's own 0-1, for drawing that
// part alone (2026-12-15: the game's minimap and counter from one grab). False when part isn't inside within.
inline bool PartOf(const Rect& within, const Rect& part, float (&uv)[4]) {
    const float w = within.x1 - within.x0, h = within.y1 - within.y0;
    if (!(w > 0.0f) || !(h > 0.0f) || part.x0 < within.x0 - 1e-5f || part.x1 > within.x1 + 1e-5f || part.y0 < within.y0 - 1e-5f ||
        part.y1 > within.y1 + 1e-5f || !(part.x1 > part.x0) || !(part.y1 > part.y0))
        return false;
    uv[0] = (part.x0 - within.x0) / w, uv[1] = (part.y0 - within.y0) / h;
    uv[2] = (part.x1 - within.x0) / w, uv[3] = (part.y1 - within.y0) / h;
    return true;
}

// The rectangle r of viewport vp in its target's pixels, widened to whole pixels.
inline Pixels InTarget(const View& vp, const Rect& r) {
    return {static_cast<long>(std::floor(vp.x + r.x0 * vp.w)), static_cast<long>(std::floor(vp.y + r.y0 * vp.h)),
            static_cast<long>(std::ceil(vp.x + r.x1 * vp.w)), static_cast<long>(std::ceil(vp.y + r.y1 * vp.h))};
}

// What of clip lies outside hole, as at most four rectangles that don't overlap (the band above the hole, the one below, then left and right of
// it between them); returns how many. clip itself (one) when the two don't meet; none when the hole covers it.
inline int Outside(const Pixels& clip, const Pixels& hole, Pixels (&out)[4]) {
    if (clip.left >= clip.right || clip.top >= clip.bottom)
        return 0;
    const Pixels h{std::max(hole.left, clip.left), std::max(hole.top, clip.top), std::min(hole.right, clip.right), std::min(hole.bottom, clip.bottom)};
    if (h.left >= h.right || h.top >= h.bottom) {
        out[0] = clip;
        return 1;
    }
    int n = 0;
    if (clip.top < h.top)
        out[n++] = {clip.left, clip.top, clip.right, h.top};
    if (h.bottom < clip.bottom)
        out[n++] = {clip.left, h.bottom, clip.right, clip.bottom};
    if (clip.left < h.left)
        out[n++] = {clip.left, h.top, h.left, h.bottom};
    if (h.right < clip.right)
        out[n++] = {h.right, h.top, clip.right, h.bottom};
    return n;
}

// Where a target pixel (x, y) of the draw lands in the picture: what the moved viewport does to it.
inline void ToPicture(const Plan& p, float x, float y, float& px, float& py) {
    px = (x - p.originX) * p.scale;
    py = (y - p.originY) * p.scale;
}

}  // namespace hudgrab
