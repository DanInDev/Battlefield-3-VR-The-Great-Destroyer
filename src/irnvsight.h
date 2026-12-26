#pragma once
// The IRNV night sight (weapons/accessories/irnv/irnv_1p_mesh): the thermal scope of Night Shift's M40A5 (the level's sp_sniper_nvg) and Kaffarov's M82A3
// (sp_villa_irnv), 8.51 times, and the same sight on dropped guns, 1.43 times. In one place: which draw is it, how much it magnifies on which gun, and its
// cross. The thermal look is a property of this mesh (thermalview.h's Mark), so any gun's row with it gets the look. Its rows in skin.cpp's kHeldSights are
// the guns': one for each rifle (onlyOn its body) at PowerOn's 8.51 with kMarks, any other gun's at 1.43 with its own dot (moresights.h).
//
// Measured from the game's own files (docs/research/thermal.md): its body, depth pass and glass; the glass flat at z -0.0828, 12.4 mm round (-0.0004
// 0.0390). It is a closed tube with a screen at its back: the game never sees through it unzoomed.
//
// Its cross is the mod's own: zoomed, the game draws a cross as a mesh of its own (irnv_crossreticule_1p_mesh, 558 indices from 0, its shader
// Scope_HUD_Preset) 6.35 cm from end to end with a small mark every 2.27 mm out to 9 mm and a dot in the middle, 0.7 mm thick, seen from the zoomed eye 31.5 cm
// behind it on the M40A5 (28.3 cm on the M82A3) through the weapon's zoomed 8 degrees (9) over the world's 7. In the world's slope off the line that is
//   2.27 mm / 31.5 cm x tan(3.5) / tan(4) = 0.0063 a mark (the M82A3's 0.0062: the same within 1%), its arms' ends at 0.088, past the glass's dark edge
// (0.035 to 0.045): so the arms run to the glass's edge. How thick the game's line looks isn't known (the mesh's 0.7 mm would be 0.0019; drawn thinner here).
// Made on the CPU in the lens shader's layout, as clumarks.h makes the Javelin's. Pure, header only: skin.cpp, thermalview.cpp, scopezoom.cpp,
// tools/thermaltest.cpp.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <vector>

#include "scopemarks.h"

namespace irnvsight {

inline constexpr unsigned kBody[2] = {6441, 24}, kDepth[2] = {6441, 6465}, kGlass[2] = {24, 0};  // each draw's count and start
inline constexpr float kEyepiece[3] = {0.0f, 0.0390f, -0.0828f};                                 // in its bone (the mesh's own middle is 0.4 mm to the side)
inline constexpr float kRadius = 0.0124f;

// Whether a sight's body draw is this one's.
constexpr bool IsThermal(unsigned count, unsigned start) { return count == kBody[0] && start == kBody[1]; }

inline constexpr unsigned kM40A5 = 14127, kM82A3 = 17022;  // the two rifles' body draws
// How much it magnifies on a gun (its body draw's index count): the level's 10xENVG on the two rifles, field of view 7 against 55; 1xENVG, 40, on any other.
constexpr float PowerOn(unsigned gunBody) { return gunBody == kM40A5 || gunBody == kM82A3 ? 8.51f : 1.43f; }

// ---- The marks, in the world's slope from the sight's line ----
struct Shape {
    float arm;       // the cross's arms, from the middle out to this (0: no cross)
    float step;      // a small mark across an arm every step ...
    int steps;       // ... this many of them
    float tick;      // half a small mark's length
    float core;      // a line's light middle, across
    float edge;      // its dark edge, each side
    float dot;       // the middle dot's radius
    float reach;     // the furthest of it all
};
inline constexpr Shape kCross{0.0460f, 0.0063f, 4, 0.0010f, 0.0004f, 0.0002f, 0.0006f, 0.0465f};  // (a head at 110 m is 0.0025 wide)
inline constexpr float kLight = 0.06f;  // the light's colour in the map: the lens draws it five times over
inline constexpr int kSize = 512;       // the map's side, texels

// As scopezoom's lens takes them: no triangles of the game's sheet (the map is Make's).
inline constexpr scopemarks::Marks kMarks{nullptr, 0, nullptr, 0, {0.0f, 0.0f, 0.0f}, kCross.reach};
// The cross, where this sight is a scope (the two rifles); null on any other gun, and for any other sight: those have their rows' marks.
constexpr const scopemarks::Marks* CrossOn(unsigned count, unsigned start, unsigned gunBody) {
    return IsThermal(count, start) && PowerOn(gunBody) > 1.5f ? &kMarks : nullptr;
}

struct Rect {
    float x0, y0, x1, y1;
};
inline std::vector<Rect> Lines(const Shape& s) {
    std::vector<Rect> r;
    const float h = s.core * 0.5f;
    if (s.arm > 0.0f) {
        r.push_back({-s.arm, -h, s.arm, h});
        r.push_back({-h, -s.arm, h, s.arm});
    }
    for (int i = 1; i <= s.steps; ++i)
        for (const float side : {-1.0f, 1.0f}) {
            const float at = side * s.step * static_cast<float>(i);
            r.push_back({at - h, -s.tick, at + h, s.tick});
            r.push_back({-s.tick, at - h, s.tick, at + h});
        }
    return r;
}
// How much of the texel [x0, x1] x [y0, y1] a line covers, grown by grow on every side; and the dot.
inline float Cover(const Rect& r, float grow, float x0, float y0, float x1, float y1) {
    const float w = std::fmin(x1, r.x1 + grow) - std::fmax(x0, r.x0 - grow), h = std::fmin(y1, r.y1 + grow) - std::fmax(y0, r.y0 - grow);
    return w > 0.0f && h > 0.0f ? w * h / ((x1 - x0) * (y1 - y0)) : 0.0f;
}
inline float Round(float radius, float x0, float y0, float x1, float y1) {
    const float x = (x0 + x1) * 0.5f, y = (y0 + y1) * 0.5f, inside = radius - std::sqrt(x * x + y * y);
    return std::fmin(std::fmax(inside / (x1 - x0) + 0.5f, 0.0f), 1.0f);
}

// The map: kSize x kSize texels of RGBA8 (R first; colour premultiplied by its cover, the cover in alpha), then each smaller level down to 1 x 1, one after
// another (level l: side[l] across, from offset[l]), each texel the mean of the four under it. u = 0.5 + x k, v = 0.5 - y k, k = 0.5 / (reach 1.02).
struct Map {
    std::vector<uint32_t> texels;
    int levels = 0;
    int side[16] = {}, offset[16] = {};
};
inline Map Make(const Shape& s) {
    Map m;
    const std::vector<Rect> lines = Lines(s);
    const float texel = 2.0f * s.reach * 1.02f / kSize;
    std::vector<float> light(static_cast<size_t>(kSize) * kSize), alpha(light.size());
    // (Each piece only over the texels it reaches: alpha holds the dark's cover till they're all in.)
    const auto each = [&](const Rect& r, const auto& cover) {
        const auto texelOf = [&](float slope) { return std::min(std::max(static_cast<int>(std::floor(slope / texel)) + kSize / 2, 0), kSize - 1); };
        for (int up = texelOf(r.y0 - s.edge) - 1; up <= texelOf(r.y1 + s.edge) + 1; ++up)
            for (int i = texelOf(r.x0 - s.edge) - 1; i <= texelOf(r.x1 + s.edge) + 1; ++i) {
                if (up < 0 || i < 0 || up >= kSize || i >= kSize)
                    continue;
                const float x0 = static_cast<float>(i - kSize / 2) * texel, y0 = static_cast<float>(up - kSize / 2) * texel;
                const size_t at = static_cast<size_t>(kSize - 1 - up) * kSize + i;
                light[at] = std::fmax(light[at], cover(0.0f, x0, y0));
                alpha[at] = std::fmax(alpha[at], cover(s.edge, x0, y0));
            }
    };
    for (const Rect& r : lines)
        each(r, [&](float grow, float x0, float y0) { return Cover(r, grow, x0, y0, x0 + texel, y0 + texel); });
    if (s.dot > 0.0f)
        each({-s.dot, -s.dot, s.dot, s.dot}, [&](float grow, float x0, float y0) { return Round(s.dot + grow, x0, y0, x0 + texel, y0 + texel); });
    for (size_t k = 0; k < light.size(); ++k)
        alpha[k] = light[k] + alpha[k] * (1.0f - light[k]);
    m.texels.reserve(static_cast<size_t>(kSize) * kSize * 4 / 3 + 1);
    const auto byte = [](float v) { return static_cast<uint32_t>((v < 1.0f ? v : 1.0f) * 255.0f + 0.5f); };  // (never under 0)
    for (int side = kSize, offset = 0;; side /= 2) {
        m.side[m.levels] = side;
        m.offset[m.levels++] = offset;
        for (size_t k = 0; k < light.size(); ++k) {
            const uint32_t c = byte(kLight * light[k]);
            m.texels.push_back(c | c << 8 | c << 16 | byte(alpha[k]) << 24);
        }
        offset += side * side;
        if (side == 1)
            return m;
        const int half = side / 2;
        const auto smaller = [&](std::vector<float>& v) {
            std::vector<float> n(static_cast<size_t>(half) * half);
            for (int j = 0; j < half; ++j)
                for (int i = 0; i < half; ++i) {
                    const size_t p = static_cast<size_t>(2 * j) * side + 2 * i;
                    n[static_cast<size_t>(j) * half + i] = (v[p] + v[p + 1] + v[p + side] + v[p + side + 1]) * 0.25f;
                }
            v.swap(n);
        };
        smaller(light);
        smaller(alpha);
    }
}

}  // namespace irnvsight
