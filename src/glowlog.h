#pragma once
// What glares in the player's eyes, in numbers (weapon.txt "glowlog 1": a test's word, off without its line, and then one flag is read a draw).
//
// Thunder Run's sun, Swordbreaker's, and Night Shift's street lamps glared so that nothing beside them could be made out (2026-12-22). Each is a few big see-through
// quads laid over the eye's picture after the world, among dozens. While the word is on, one picture (at once, then one every two seconds) has every see-through draw of both eyes drawn
// ONCE MORE, alone, into a picture of the mod's own that starts black: so what is read is what that draw really adds, by the game's own shader, textures and numbers, whatever they are, and
// no memory of the game's is ever read. The card makes that picture small (one cell for 64 pixels) and the sums are read a few pictures later, when they are there.
//
// A line for each big one: its shaders, count and blend, how much of the eye's picture it covers and where, how much light it adds in the middle of it and on average (1 = as white as the
// picture gets, by the eye's own exposure when it's known), its textures' sizes, and how much of that the mod lets through.
//
// This header is pure (the word's cadence, the sums over the cells); src/glowlogrun.cpp has the drawing, tools/glowlogtest.cpp runs both.
#include <cstdint>

struct ID3D11DeviceContext;

namespace glowlog {

constexpr uint64_t kEvery = 2000;      // ms from one picture told to the next
constexpr float kSeen = 0.02f;         // a cell counts as covered from so much light (of 1, white), or so much of what's behind it taken away
constexpr float kBigCover = 0.03f;     // a line of its own from so much of the eye's picture ...
constexpr float kBigLight = 0.5f;      // ... or so much light in its brightest cell
constexpr int kMostLines = 40;         // for one eye's picture
constexpr int kMostDraws = 224;        // both eyes'

struct Seen {
    float cover = 0;                    // of the picture
    float white = 0;                    // ... of it with at least a whole white's light added
    float mean = 0, peak = 0;           // light added: over the whole picture, in the brightest cell
    float left = 0, top = 0, right = 0, bottom = 0;  // the box of the cells covered, in parts of the picture
    float x = 0, y = 0;                 // the light's middle, likewise
    float taken = 0;                    // of what's behind it, taken away where it takes most
};

// rgba: width x height cells of four numbers, the light added and (1 - what is left of what's behind). scale: the eye's exposure (1: not known).
inline Seen Sum(const float* rgba, int width, int height, float scale) {
    Seen s;
    if (width <= 0 || height <= 0)
        return s;
    int covered = 0, white = 0, x0 = width, y0 = height, x1 = -1, y1 = -1;
    double sum = 0, sx = 0, sy = 0;
    for (int y = 0; y < height; ++y)
        for (int x = 0; x < width; ++x) {
            const float* c = rgba + (y * width + x) * 4;
            float light = (c[0] * 0.299f + c[1] * 0.587f + c[2] * 0.114f) * scale;
            float taken = c[3];
            if (!(light >= 0.0f))
                light = 0.0f;  // (not a number, or less than nothing)
            if (!(taken >= 0.0f))
                taken = 0.0f;
            sum += light, sx += light * (x + 0.5), sy += light * (y + 0.5);
            s.peak = light > s.peak ? light : s.peak;
            s.taken = taken > s.taken ? taken : s.taken;
            white += light >= 1.0f;
            if (light < kSeen && taken < kSeen)
                continue;
            ++covered;
            x0 = x < x0 ? x : x0, y0 = y < y0 ? y : y0, x1 = x > x1 ? x : x1, y1 = y > y1 ? y : y1;
        }
    const float cells = static_cast<float>(width) * static_cast<float>(height);
    s.cover = covered / cells, s.white = white / cells;
    s.mean = static_cast<float>(sum / cells);
    if (covered)
        s.left = static_cast<float>(x0) / width, s.top = static_cast<float>(y0) / height, s.right = static_cast<float>(x1 + 1) / width, s.bottom = static_cast<float>(y1 + 1) / height;
    if (sum > 0)
        s.x = static_cast<float>(sx / sum / width), s.y = static_cast<float>(sy / sum / height);
    return s;
}
inline bool Big(const Seen& s) { return s.cover >= kBigCover || s.peak >= kBigLight; }

// weapon.txt's text, "glowlog"'s line taken out of it (null: no file).
void ReadWord(char* text);
// Whether this picture's draws are being taken (one flag: asked for by every draw).
bool Taking();
// A draw of the game's about to be made: taken if it's see-through and lands in an eye's picture. type: 'd' Draw, 'i' DrawIndexed, 'D' DrawInstanced, 'I' DrawIndexedInstanced;
// again: makes that same draw by the game's own function. let: how much of its light the mod lets through (1: all, 0: left out).
void Take(ID3D11DeviceContext* ctx, char type, unsigned count, unsigned instances, float let, void (*again)(void* with), void* with);
template <typename F>
void Take(ID3D11DeviceContext* ctx, char type, unsigned count, unsigned instances, float let, F&& again) {
    Take(ctx, type, count, instances, let, [](void* with) { (*static_cast<F*>(with))(); }, static_cast<void*>(&again));
}
// Once a frame on the render thread, between two pictures.
void OnFrame();

}  // namespace glowlog
