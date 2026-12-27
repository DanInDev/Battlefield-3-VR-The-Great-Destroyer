#pragma once
// Pictures drawn off-centre (views.cpp "offcentre"; the Pimax player's double image of 2026-12-17, gone with "offcentre 0.105 0", the arms, the hands and the gun then
// drawn at the game's 55 degrees, "half the screen"): the numbers the FOV fix, the body lock, the scope's lens and the headset's own field need. Header only
// (tools/offcentretest.cpp runs it).
//
// A perspective matrix's x row (points taken as columns; the y row alike) is its scale along the camera's right plus a part along its w row: where in the picture
// straight ahead goes. A window moved off the picture's middle by a share s of its width puts 2 s there (the w row unit), so the row is that much longer than its
// scale: with the player's 0.105 the game's 1.921 came to 1.932, 0.6% over, and the FOV fix (which allows 0.2%) never knew the arms' views. Widening the field of
// view changes the scale alone: the part along w stays where it is, or the picture's middle would slide by (1 - k) 2 s.

#include <algorithm>
#include <cmath>

namespace offcentre {

// A row's (or, stored the other way round, a column's: step 4) scale and its part along the w row, over the turn's three lanes.
struct Split {
    float scale = 0.0f, shift = 0.0f;
};
// A part along w smaller than this is none: the row read as it always was (its length its scale, to the bit).
constexpr float kNoShift = 1e-4f;

// shift = (row . w) / (w . w); scale = |row - shift w| (with no shift, the row's length, worked out as the FOV fix always has).
inline Split SplitRow(const float* row, const float* w, int step) {
    Split s;
    const float a = row[0], b = row[step], c = row[2 * step];
    double rw = 0.0, ww = 0.0;
    for (int i = 0; i < 3; ++i) {
        rw += static_cast<double>(row[i * step]) * w[i * step];
        ww += static_cast<double>(w[i * step]) * w[i * step];
    }
    const double shift = ww > 1e-12 ? rw / ww : 0.0;
    if (!(std::fabs(shift) >= kNoShift)) {  // (also NaN)
        s.scale = std::sqrt(a * a + b * b + c * c);
        return s;
    }
    const double rr = static_cast<double>(a) * a + static_cast<double>(b) * b + static_cast<double>(c) * c;
    s.shift = static_cast<float>(shift);
    s.scale = static_cast<float>(std::sqrt(std::max(0.0, rr - shift * shift * ww)));
    return s;
}

// The row (all four lanes) at k times its scale, its part along w (shift, as SplitRow gave it) kept: k row + (1 - k) shift w. With no shift, the row times k.
inline void WidenRow(float* row, const float* w, int step, float k, float shift) {
    if (shift == 0.0f) {
        for (int i = 0; i < 4; ++i)
            row[i * step] *= k;
        return;
    }
    const float keep = (1.0f - k) * shift;
    for (int i = 0; i < 4; ++i)
        row[i * step] = k * row[i * step] + keep * w[i * step];
}

// Where the middle of an eye's own field is, as a share of its width (or height): its far sides' tangents from straight ahead, toward and away (both positive). A
// window moved that share toward the far side (views.cpp) puts straight ahead where the headset's own field has it: (away - toward) / (2 (toward + away)). The
// Pimax player's left eye (52.3 degrees left, 40.2 right): -0.1049 to the right, the 0.105 outward his try found. 0 when either side isn't a sane angle's.
inline float MiddleShare(float toward, float away) {
    const float kLeast = 0.17f, kMost = 11.5f;  // about 10 to 85 degrees
    if (!(toward > kLeast && toward < kMost && away > kLeast && away < kMost))
        return 0.0f;
    return (away - toward) / (2.0f * (toward + away));
}

// From the headset's own field of both eyes (each's angles as OpenXR gives them: left and down negative, radians), the move views.cpp makes: outward (the left
// eye's window to the left, the right eye's to the right) and down, as shares, the two eyes' alike (averaged). False with any angle not a sane one.
inline bool FromField(const float left[4], const float right[4], float& outward, float& down) {
    outward = down = 0.0f;
    const float* eyes[2] = {left, right};
    float across[2], up[2];
    for (int e = 0; e < 2; ++e) {
        const float* f = eyes[e];  // left, right, up, down
        for (int i = 0; i < 4; ++i)
            if (!std::isfinite(f[i]))
                return false;
        const float l = std::tan(-f[0]), r = std::tan(f[1]), u = std::tan(f[2]), d = std::tan(-f[3]);
        const float x = MiddleShare(l, r), y = MiddleShare(d, u);  // to the right, up
        if ((x == 0.0f && std::fabs(l - r) > 1e-4f) || (y == 0.0f && std::fabs(u - d) > 1e-4f))
            return false;  // (a side out of sane angles)
        across[e] = e == 0 ? -x : x;  // outward: the left eye's to the left
        up[e] = y;
    }
    outward = 0.5f * (across[0] + across[1]);
    down = -0.5f * (up[0] + up[1]);
    return true;
}

// Whether a headset's name has a word in it, any case (a Pimax: "aapvr", its SteamVR driver's, or "pimax").
inline bool NameHas(const char* name, const char* word) {
    if (!name || !word || !*word)
        return false;
    const auto lower = [](char c) { return c >= 'A' && c <= 'Z' ? static_cast<char>(c - 'A' + 'a') : c; };
    for (const char* at = name; *at; ++at) {
        const char *a = at, *b = word;
        while (*a && *b && lower(*a) == lower(*b))
            ++a, ++b;
        if (!*b)
            return true;
    }
    return false;
}

// One eye's part of a picture drawn over the whole window (no eyes drawn by the game: a load's picture, the frames before the eyes; xr_runtime.cpp's depth 3D puts it
// whole into each eye's image): the rectangle of it, and that rectangle's four angles, that an eye drawn off-centre by (right, up) shows of the world, the same
// field as its own picture's (its half of the window, side by side), only made smaller (about straight ahead) where it would reach past the window's edge. Told
// the whole window's centred field, a headset whose eyes look off their pictures' middles (the Pimax) shows the eyes the same thing that far apart: the Pimax
// player's load screen after a death, doubled (2026-12-18), the play itself right. In: the window's half width and height as tangents (W, H) and in pixels, one
// eye's (w, h), the eye's move as views.cpp's (shares of its width and height, to the right and up). Out: the rectangle in pixels; its angles (radians, OpenXR's
// left, right, up, down: left and down negative) made from the rectangle's own pixels, so the field told is the one handed over to the pixel. False when a
// number isn't sane (the whole window then, as ever).
struct Crop {
    int x = 0, y = 0, width = 0, height = 0;
    float left = 0.0f, right = 0.0f, up = 0.0f, down = 0.0f;
};
inline bool WholeWindowEye(float W, float H, int pixelsWide, int pixelsHigh, float w, float h, float right, float up, Crop& out) {
    if (!(W > 0.0f && H > 0.0f && w > 0.0f && h > 0.0f && W < 100.0f && H < 100.0f && w < 100.0f && h < 100.0f) || pixelsWide < 4 || pixelsHigh < 4 ||
        !(std::fabs(right) <= 0.45f) || !(std::fabs(up) <= 0.45f))
        return false;
    const float L = w * (2.0f * right - 1.0f), R = w * (2.0f * right + 1.0f), U = h * (2.0f * up + 1.0f), D = h * (2.0f * up - 1.0f);
    const float k = std::min({1.0f, W / std::max(std::fabs(L), std::fabs(R)), H / std::max(std::fabs(U), std::fabs(D))});
    const auto column = [&](float t) { return std::clamp(static_cast<int>(std::lround((t * k + W) / (2.0f * W) * pixelsWide)), 0, pixelsWide); };
    const auto row = [&](float t) { return std::clamp(static_cast<int>(std::lround((H - t * k) / (2.0f * H) * pixelsHigh)), 0, pixelsHigh); };
    const int x0 = column(L), x1 = column(R), y0 = row(U), y1 = row(D);
    if (x1 - x0 < 2 || y1 - y0 < 2)
        return false;
    out.x = x0, out.y = y0, out.width = x1 - x0, out.height = y1 - y0;
    out.left = std::atan(W * (2.0f * x0 / pixelsWide - 1.0f));
    out.right = std::atan(W * (2.0f * x1 / pixelsWide - 1.0f));
    out.up = std::atan(H * (1.0f - 2.0f * y0 / pixelsHigh));
    out.down = std::atan(H * (1.0f - 2.0f * y1 / pixelsHigh));
    return true;
}

}  // namespace offcentre
