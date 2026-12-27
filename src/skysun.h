#pragma once
// The sun the SKY draws, no wider than a man beside it can be seen by (weapon.txt "skysun", on without a line; "skysun 1": as the game has it).
//
// What was seen (2026-12-22): on Thunder Run's highway a big white glow stood round the sun with the sun's flare (14b9e2a6ee6e989b) left out; the smoke before it cut into it, so it was no
// flare (those are drawn over everything) but something in the sky. In the desert, with the same flare parts, there was none.
//
// Why. The sky's pixel shader (78425db3e8d75475 and its other forms) adds a sun of its own where the level gives one a size (SunSize; its light: SunColor times SunScale). In the desert the size is 0; on the highway 0.005 at 800 times white, in Swordbreaker 0.016 at 279, in Thunder Run's streets 0.018 at 100. With g = 1 - size
//     light(angle) = the colour x min(1, (1 - g^2)^2 / (4 pi (1 + g^2 - 2 g cos(angle))^1.5))
// so it falls off with the third power of the angle only: 10 degrees beside the sun the highway's still adds 1.2 times white, the streets' 1.9, Swordbreaker's 4.3 (more than all its flares).
// It's so in the flat game too, over a smaller picture.
//
// The light far from its middle goes with the size squared, that of its middle not at all. So the size the shader is given is made as small as it takes to add "skysun" (0.2) of white at
// 10 degrees: the sun stays a white disc, as bright as ever in its middle, with its glow round it, a smaller one. A sun that adds less there stays as it is, to the bit.
//
// The sky is one quad over an eye's picture, and its shader has over a hundred forms (with fog, clouds, smoothed edges or not); all have the same first rows of constants and the same sum. So the
// draw is known by its shader (shaders::IsSky, eyefx.h) and six corners, and it alone reads its constants from a copy of the mod's own with the smaller size in it. What was in them is
// kept as the game writes them (skin.cpp HandleUpload, which sees every upload; in the mod's own copy where the card's memory reads slowly). A scope's own picture is left as the game has it.
//
// Pure but for the last lines: src/skysunrun.cpp has the word, the draw and the lines, tools/skysuntest.cpp all of it, the shader's own sum drawn on a software graphics card.
#include <cmath>
#include <cstring>

struct ID3D11Buffer;
struct ID3D11DeviceContext;
struct ID3D11Resource;

namespace skysun {

inline constexpr float kBeside = 0.2f;              // "skysun"
inline constexpr float kCos = 0.98480775f;          // 10 degrees
inline constexpr unsigned kBytes = 400;             // the sky's constants: twenty-five rows (g_sunColorAndSize the first, g_sunDirAndSkyGradientScale the second)
inline constexpr float kMostSize = 0.2f, kLeastSize = 1e-4f;

// The shader's own sum: the part of the colour a sun of that size adds at that angle.
inline float Share(float size, float cosine) {
    const float g = 1.0f - size, a = 1.0f - g * g, b = 1.0f + g * g - 2.0f * g * cosine;
    const float v = a * a / (12.566371f * b * std::sqrt(b));
    return v < 1.0f ? v : 1.0f;
}
// The size that adds no more than word at 10 degrees; the size itself where it doesn't. white: the colour's strongest.
inline float Size(float size, float white, float word) {
    if (word >= 0.999f || !(white * Share(size, kCos) > word * 1.001f))
        return size;
    word = word > 0.01f ? word : 0.01f;
    float lo = 0.0f, hi = size;  // (the share there only grows with the size, up to 0.2: the test)
    for (int i = 0; i < 20; ++i)
        (white * Share((lo + hi) * 0.5f, kCos) > word ? hi : lo) = (lo + hi) * 0.5f;
    return lo;
}
// Whether an upload can be a sky's: its first two rows, the sun's colour and size, its direction and how bright the sky is. (Which it is, the draw's shader says.)
inline bool CanBe(const void* data, unsigned size) {
    if (!data || size < kBytes)
        return false;
    float c[8];
    std::memcpy(c + 3, static_cast<const unsigned char*>(data) + 12, 4);
    if (!(c[3] >= 0.0f && c[3] <= kMostSize))  // (nearly every other upload ends here)
        return false;
    std::memcpy(c, data, sizeof(c));
    const float n = c[4] * c[4] + c[5] * c[5] + c[6] * c[6];
    return n > 0.996f && n < 1.004f && c[7] > 0.0f && c[7] < 1e4f && c[0] >= 0.0f && c[1] >= 0.0f && c[2] >= 0.0f && c[0] < 1e7f && c[1] < 1e7f && c[2] < 1e7f;
}
struct Seen {
    float white = 0, was = 0, now = 0;
};
// The sky's sun made smaller where it's too wide: false: not a bit of the constants changed.
inline bool Change(float* c, float word, Seen& seen) {
    seen.white = c[0] > c[1] ? c[0] : c[1];
    seen.white = seen.white > c[2] ? seen.white : c[2];
    seen.was = seen.now = c[3];
    if (c[3] >= kLeastSize)
        seen.now = Size(c[3], seen.white, word);
    if (seen.now == seen.was)
        return false;
    c[3] = seen.now;
    return true;
}

// ---- The game's side (src/skysunrun.cpp) ----
void ReadWord(char* text);  // weapon.txt "skysun", taken out of its text; null: no file
void NoteUpload(ID3D11Resource* resource, const void* data, unsigned size);  // a whole upload of constants, on the thread that draws with them
class Guard {               // round one draw: nothing but a look at the shader for any other of six corners
public:
    Guard(ID3D11DeviceContext* ctx, unsigned count);
    ~Guard();
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;

private:
    ID3D11DeviceContext* ctx_ = nullptr;  // null: nothing changed
    ID3D11Buffer* game_ = nullptr;
};

}  // namespace skysun
