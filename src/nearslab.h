#pragma once
// The held gun nearer than the world's near plane, in order (docs/research/scope-nails.md): the ACOG's screws and mount nuts ("nails") were seen
// through its housing and its lens with the eye pressed to the eyepiece.
//
// The game's depth starts 6 cm in front of the eye, and stays there: the world's far things flicker with a nearer plane. The mod draws the held gun
// with nothing cut off nearer than that (skin.cpp NoNearCut), and the graphics card then puts all of it at depth 0, one flat sheet in which whatever's
// drawn last wins. So such a draw is made twice instead, each half cut at that plane:
//   the far half, further off than the near plane: the game's own numbers, cut at the plane as the game would;
//   the near half, from kNearest to the plane: with a depth of its own, squeezed into the nearest two-thousandth of the depth's range (the picture's
//   viewport), in front of everything the far half and the world can have.
// The two meet at the plane, so every pixel of the gun is drawn as before, now with a depth that tells what's in front. Nothing of the world's changes.
//
// This header is the sums alone (tools/nearslabtest.cpp runs them, and the draws on a software graphics card).
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace nearslab {

inline constexpr bool kOnByDefault = true;  // weapon.txt "nearslab 1"; no line: this
inline constexpr float kNearest = 0.003f;    // metres: the near half's own near plane
inline constexpr float kOver = 1.0003f;      // the near half goes this much past the plane (0.02 mm): no crack between the two
inline constexpr float kRange = 1.0f / 2048.0f;       // the near half's part of the depth's range
inline constexpr float kEyeNear = 0.25f, kEyeFar = 0.30f;  // the eye this near the gun starts it, this far off ends it

// A view-projection's near plane (metres) where its depth is the game's own (z = a w + b, a about 1): 0 for any other (a shadow map's, the sky's).
// m: 16 floats by rows (x, y, z, w), column vectors.
inline float NearOf(const float* m) {
    const float* z = m + 8;
    const float* w = m + 12;
    int big = 0;
    for (int k = 1; k < 3; ++k)
        if (std::fabs(w[k]) > std::fabs(w[big]))
            big = k;
    const float size = w[0] * w[0] + w[1] * w[1] + w[2] * w[2];
    if (!(size > 0.98f && size < 1.02f))
        return 0.0f;
    const float a = z[big] / w[big];
    if (!(a > 0.99f && a < 1.01f))
        return 0.0f;
    for (int k = 0; k < 3; ++k)
        if (std::fabs(z[k] - a * w[k]) > 0.001f)
            return 0.0f;
    const float n = -(z[3] - a * w[3]) / a;
    return n > 0.03f && n < 0.08f ? n : 0.0f;
}

// The near half's view-projection: x, y and w the same, z = A (w - kNearest), 0 at kNearest and w at the plane (a little past it). False: not such a view.
inline bool NearView(const float* m, float* out) {
    const float plane = NearOf(m);
    if (!(plane > 0.0f))
        return false;
    const float past = plane * kOver, A = past / (past - kNearest);
    if (out != m)
        std::memcpy(out, m, 16 * sizeof(float));
    for (int k = 0; k < 4; ++k)
        out[8 + k] = A * m[12 + k];
    out[11] -= A * kNearest;
    return true;
}

// The same in the game's per-view constants (352 bytes, 88 floats), which have two: the view-projection at +176, which no vertex shader of the game's
// reads (of 1255 saved, 1120 read the other), and the one from the camera's place at +240, which the guns' do. (With +176 alone the near half was cut at
// the game's plane, and the stock was open at the eye: in the game, 2026-12-21.) False: not such views, the block then not to be used.
inline constexpr int kViewProj = 44, kViewProjFromCamera = 60;  // floats
inline bool NearBlock(float* block) {
    return NearView(block + kViewProjFromCamera, block + kViewProjFromCamera) && NearView(block + kViewProj, block + kViewProj);
}

// The depth (0 to 1, the whole range) either half gives w metres in front of the eye; below 0: cut off.
inline float NearDepth(float w, float plane) {
    const float past = plane * kOver;
    return w < kNearest || w > past ? -1.0f : kRange * (past / (past - kNearest)) * (1.0f - kNearest / w);
}

// ---- When ----
// The gun from its pose (3 rows of 4: rotation | translation, z along the barrel): how far the eye is from the line of it, stock to muzzle.
inline float EyeFrom(const float* pose, const float* eye) {
    const float d[3] = {eye[0] - pose[3], eye[1] - pose[7], eye[2] - pose[11]};
    const float z[3] = {pose[2], pose[6], pose[10]};
    const float along = std::clamp(d[0] * z[0] + d[1] * z[1] + d[2] * z[2], -0.45f, 0.9f);
    const float off[3] = {d[0] - z[0] * along, d[1] - z[1] * along, d[2] - z[2] * along};
    return std::sqrt(off[0] * off[0] + off[1] * off[1] + off[2] * off[2]);
}
// Settled for a whole frame by the frame before's nearest eye: a gun's depth pass and its colour must agree. A frame with a draw whose view wasn't known
// (unknown) holds it off from the next frame for a while, longer each time, and then it's tried again.
inline constexpr uint32_t kHoldFrames = 360;  // 5 s at 72; then 10, 20, 40, 80
struct Gate {
    uint32_t frame = 0;
    float least = 1e9f;  // this frame's
    bool on = false;
    bool held = false;
    uint32_t heldTo = 0;
    int holds = 0;
    static uint32_t HoldOf(int holds) { return kHoldFrames << std::min(holds, 4); }
    // (True when it changed.)
    bool Note(uint32_t now, float distance, bool unknown = false) {
        bool changed = false;
        if (now != frame) {
            const bool was = on;
            if (unknown)
                held = true, heldTo = now + HoldOf(holds++);
            else if (held && static_cast<int32_t>(now - heldTo) >= 0)
                held = false;
            on = !held && now - frame <= 2 && least < (on ? kEyeFar : kEyeNear);
            changed = on != was;
            frame = now;
            least = 1e9f;
        }
        if (distance < least)
            least = distance;
        return changed;
    }
};

}  // namespace nearslab
