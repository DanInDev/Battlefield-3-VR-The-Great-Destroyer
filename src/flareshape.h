#pragma once
// The suns' and the lamps' flares as big, as round and as bright beside themselves as in the flat game (weapon.txt "flareshape", "whiteglare", "lampglare"; all on without a line).
//
// What was seen (2026-12-22): Thunder Run's sun, Swordbreaker's and Night Shift's street lamps glared over half the view, so nothing beside them could be made out, and the pale spots a
// light throws over the view were ovals twice as high as wide.
//
// Why. Every part of a flare (the glow round the light, its ghosts, the dirt it lights on the glass) is a square the game makes itself (0178BFD0, once a view, for each lamp and each of
// its parts), sized by the SCREEN: so much of its height, and of its width by the shape the view is said to have. In the headset the game's window is two to one and says so, but an eye's
// picture is square and takes in 106 degrees up and down where the flat game's takes in 55. So each part came out 2.5 times as high as in the flat game and 1.27 times as wide: twice as
// high as wide, three times the area. (How strong and how big a part is goes by how far its light is from the middle of the screen too, and that is counted in the eye's wider
// picture. That stays: a glow then changes from the middle to the edge of what the player sees. "flareshape 2": as at the flat screen's place.)
//
// So round that function each part has, for one view, the size that comes out as the flat game's in degrees; right after it every number is the game's again. A view that is as the flat
// game's (or narrower: a sight's) is left as it is, to the bit. Nothing is left out, and no part is moved: the middle of each is where it was.
//
// Two of them are held down besides, by what they are:
// - the sun's own glow (the white one, pixel shader 14b9e2a6ee6e989b, 20 times white in its middle; Swordbreaker's and Kaffarov's yellow one, e50685070c30565d, drawn at "sunglare" of its light):
//   10 degrees beside the sun it adds "whiteglare" of white (0.2) at the most, by its SIZE: as small as that takes, its heart as bright as the level has it. (Dimmed as a whole instead, 2026-12-23's
//   first way, the sun became a pale disc and still added more than white at 10 degrees.) The levels give it from 0.07 to 0.98 of its light and 37 to 75 degrees from its middle to its edge: one
//   that adds less there stays as it is. The sky's own sun is another thing: src/skysun.h.
// - a lamp's glow wider than 12 degrees from its middle: "lampglare" of its light from 24 degrees on, all of it at 12, between them between.
//
// Pictures each made for its own lens (lensfit.h; a Pimax): straight ahead isn't in their middle, and at another place in each eye's. The game lays a light's ghosts and halos along the line
// from the light through the picture's middle, and tells how big and strong a part is by how far its light is from there: so each eye would have its ghosts in another direction. Two places
// inside the function count from straight ahead instead (kFromAhead, kBackAt: src/ownglowrun.cpp hooks them): with c straight ahead and s the light, a part "along" the way is then at
// s - 2 along (s - c). In a centred picture c is nothing and every number the game's own.
//
// Header only and pure but for the memory it's given: src/flareshaperun.cpp has the words, the lock and the lines, src/ownglowrun.cpp the hook, tools/flareshapetest.cpp all of it against
// the game's own sums played by the test.
#include <cmath>
#include <cstdint>
#include <cstring>
#include <vector>

#include "ownglow.h"

namespace flareshape {

inline constexpr int kShape = 1;             // 0: the game's own sizes, 1: the flat game's, 2: ... and their change toward the edge as in the flat game's picture (past it: as at its edge)
inline constexpr float kWhite = 0.20f;       // "whiteglare"
inline constexpr float kLamp = 0.6f;         // "lampglare"

inline constexpr float kFlatHalf = 0.5205671f;       // tan(55 / 2 degrees): the flat game's picture, up from its middle
inline constexpr float kFlatShape = 16.0f / 9.0f;
inline constexpr double kGameShape = 1.7778;         // ... as the game writes it (02143160)

// ---- The game's view (the function's second) and lamps (ownglow.h has the table) ----
constexpr size_t kViewAt = 0x30, kEyeAt = kViewAt + 0x30, kShapeAt = kViewAt + 0x58, kClipAt = kViewAt + 0x3C0;  // its eye's place; wide by high; world to clip, four rows
constexpr size_t kPlaceAt = 0x50, kFaceAt = 0x60, kHiderAt = 0x70, kPartsAt = 0x80, kPartsEndAt = 0x84, kKindAt = 0x610;
constexpr size_t kPartSize = 0xB0, kMostParts = 64;
// A part's: how far along to the other side of the middle it stands (0: on the light), its width and height, then curves of four (cubed, squared, once, alone), each held to 0..1.
constexpr size_t kAlongAt = 0x04, kSizeAt = 0x08, kSizeByPlace = 0x10, kSizeByHidden = 0x20, kSizeByFace = 0x30, kSizeByFar = 0x40, kSizeFarAt = 0x50;
constexpr size_t kLightByPlace = 0x60, kLightByHidden = 0x70, kLightByFace = 0x80, kLightByFar = 0x90, kLightFarAt = 0xA0;

// A sun's occluder is 50 to 5000 m wide and it has three parts or more; a lamp's is 0.05 to 25, but for one billboard in The Great Destroyer's street: 50, and a single part.
inline constexpr float kSunHider = 40.0f;
constexpr size_t kSunParts = 2;
inline float Float(const uint8_t* at) {
    float v;
    std::memcpy(&v, at, 4);
    return v;
}
inline float Curve(const uint8_t* c, float t) {
    const float v = ((Float(c) * t + Float(c + 4)) * t + Float(c + 8)) * t + Float(c + 12);
    return v > 1.0f ? 1.0f : v >= 0.0f ? v : 0.0f;
}

struct View {
    float shape = 1;                     // wide by high, as it says
    float across = 1, up = 1;            // the picture's half for a tangent of one
    float offAcross = 0, offUp = 0;      // straight ahead in it
    bool ahead = false;                  // the game counts from there for this call, not from the picture's middle
    float eye[3] = {};
    const uint8_t* clip = nullptr;
};
// False: not a view as read (nothing is touched then).
inline bool ReadView(const uint8_t* view, View& v) {
    v.shape = Float(view + kShapeAt);
    v.clip = view + kClipAt;
    float c[3][3];  // the clip's x, y and w by the world's three
    for (int i = 0; i < 3; ++i)
        c[0][i] = Float(v.clip + 16 * i), c[1][i] = Float(v.clip + 16 * i + 4), c[2][i] = Float(v.clip + 16 * i + 12), v.eye[i] = Float(view + kEyeAt + 4 * i);
    const auto dot = [](const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; };
    const float w = dot(c[2], c[2]);
    if (!(v.shape > 0.2f && v.shape < 8.0f) || !(w > 0.98f && w < 1.02f))
        return false;
    v.offAcross = dot(c[0], c[2]) / w, v.offUp = dot(c[1], c[2]) / w;
    const float a = dot(c[0], c[0]) - v.offAcross * v.offAcross * w, u = dot(c[1], c[1]) - v.offUp * v.offUp * w;
    if (!(a > 1e-4f && a < 1e6f) || !(u > 1e-4f && u < 1e6f))
        return false;
    v.across = std::sqrt(a), v.up = std::sqrt(u);
    return true;
}
// Half the flat game's picture up from its middle, as a tangent, where the view isn't narrower itself (a sight's own zoom: that view's).
inline float FlatHalf(const View& v) { return 1.0f / v.up < kFlatHalf ? 1.0f / v.up : kFlatHalf; }
// What a part's width and height are multiplied by to come out as in the flat game.
inline void Shrink(const View& v, float& width, float& height) {
    const float f = FlatHalf(v);
    width = f * v.across * v.shape, height = f * v.up;
    if (std::fabs(width - 1.0f) < 0.01f)
        width = 1.0f;
    if (std::fabs(height - 1.0f) < 0.01f)
        height = 1.0f;
}
// How far from the middle a light stands, for the curves by place: in the view's own picture, and in the flat game's (its edge being 1; no further than that). False: behind.
inline bool Off(const View& v, const uint8_t* lamp, float& own, float& flat) {
    float p[3], clip[4];
    for (int i = 0; i < 3; ++i)
        p[i] = Float(lamp + kPlaceAt + 4 * i);
    for (int i = 0; i < 4; ++i)
        clip[i] = p[0] * Float(v.clip + 4 * i) + p[1] * Float(v.clip + 16 + 4 * i) + p[2] * Float(v.clip + 32 + 4 * i) + Float(v.clip + 48 + 4 * i);
    if (!(clip[3] > 1e-4f))
        return false;
    const float x = clip[0] / clip[3], y = clip[1] / clip[3], f = FlatHalf(v);
    const float fromX = v.ahead ? x - v.offAcross : x, fromY = v.ahead ? y - v.offUp : y;
    own = std::sqrt(fromX * fromX + fromY * fromY);
    const float a = (x - v.offAcross) / (v.across * f * kFlatShape), b = (y - v.offUp) / (v.up * f);
    flat = std::sqrt(a * a + b * b);
    if (!(own >= 0.0f) || !(flat >= 0.0f))
        return false;
    flat = flat > 1.0f ? 1.0f : flat;
    return true;
}

// ---- How much of its light a glow keeps ----
// The light of the sun's own picture (FX/LensFlares/Textures/Sun_01, read out of the game's files) from its middle (0) to its edge (1), by sixteenths, as the shader has it.
inline float SunLight(float r) {
    constexpr float kBy[] = {0.90f, 0.79f, 0.62f, 0.43f, 0.28f, 0.177f, 0.109f, 0.066f, 0.040f, 0.024f, 0.0145f, 0.0084f, 0.0048f, 0.0025f, 0.0009f, 0.0002f, 0.0f};
    const float at = r * 16.0f - 0.5f;
    if (!(at > 0.0f))
        return kBy[0];
    if (at >= 16.0f)
        return 0.0f;
    const int i = static_cast<int>(at);
    return kBy[i] + (kBy[i + 1] - kBy[i]) * (at - static_cast<float>(i));
}
inline constexpr float kBeside = 0.1763270f;     // tan(10 degrees)
inline constexpr float kWhiteLight = 19.828f;    // the white glow's shader: its picture twice, at 12 + 7.828 in the red
inline constexpr float kYellowLight = 4.0f * 0.35f;  // the yellow one's: 2 + 2, at "sunglare" of it as it is without a line (effects.cpp)
inline constexpr float kNoHook = 0.10f;          // how much of the white glow is drawn where the game's making of it isn't hooked (another build of the game)
// What of the picture's own light is left at r of the way out: the r where it falls to that (0: never as much).
inline float SunReach(float light) {
    float lo = 0.0f, hi = 1.1f;
    if (light >= SunLight(0.0f))
        return 0.0f;
    for (int i = 0; i < 24; ++i)
        (SunLight((lo + hi) * 0.5f) > light ? lo : hi) = (lo + hi) * 0.5f;
    return hi;
}
// How big a sun's own glow may be, of its size: light: what its shader makes of a white picture, times the part's own share; half: from its middle to its edge, a tangent; word: "whiteglare".
inline float SunSize(float word, float light, float half) {
    if (word >= 0.999f || !(light > 0.0f) || !(half > 0.0f))
        return 1.0f;
    const float reach = SunReach((word > 0.01f ? word : 0.01f) / light), most = reach > 0.0f ? kBeside / reach : half;
    return most < half ? most / half : 1.0f;
}
// half: likewise, the smaller of the two ways (a thin streak isn't a big glow). word: "lampglare".
inline float LampLet(float word, float half) {
    if (word >= 0.999f)
        return 1.0f;
    const float degrees = std::atan(half) * 57.29578f;
    float t = (degrees - 12.0f) / 12.0f;
    t = t < 0.0f ? 0.0f : t > 1.0f ? 1.0f : t;
    return 1.0f + (word - 1.0f) * t * t * (3.0f - 2.0f * t);
}
// The sun's white glow by its pixel shader, for the cards of Direct3D 11 and for those before.
inline constexpr uint64_t kWhitePs[] = {0x14b9e2a6ee6e989bull, 0x695c413cd5af425dull};
inline bool IsWhite(uint64_t ps) { return ps == kWhitePs[0] || ps == kWhitePs[1]; }

// ---- Round the game's making of the squares, for one view ----
struct Words {
    int shape = kShape;
    float lamp = kLamp;
    float sun = 1.0f;  // ("whiteglare")
    bool ahead = false;  // the ghosts through straight ahead, where the picture is off-centre
};
// The two places inside the game's function (from its start, the same in both builds), eight bytes of whole instructions at each that nothing jumps into. At the first the light's place in the
// picture is in xmm4 and xmm5, and its distance from the middle is about to be counted; before the second twice that place is kept for the parts (their way along), and the place itself, at
// [esp+40h] and [esp+44h], is only the parts' start from there on.
inline constexpr uint32_t kFromAheadAt = 0x2F9, kBackAt = 0x452;
inline constexpr uint8_t kFromAheadCode[8] = {0xF3, 0x0F, 0x5A, 0xCD, 0x66, 0x0F, 0x28, 0xD9};  // cvtss2sd xmm1,xmm5 | movapd xmm3,xmm1
inline constexpr uint8_t kBackCode[8] = {0x66, 0x0F, 0x28, 0xD5, 0xF2, 0x0F, 0x59, 0xD0};       // movapd xmm2,xmm5 | mulsd xmm2,xmm0
constexpr int kNumbers = 10;  // of a part: its two sizes, then the size's curve by place, then the light's
constexpr size_t kNumberAt[kNumbers] = {kSizeAt, kSizeAt + 4, kSizeByPlace, kSizeByPlace + 4, kSizeByPlace + 8, kSizeByPlace + 12, kLightByPlace, kLightByPlace + 4, kLightByPlace + 8, kLightByPlace + 12};
struct Was {
    uint8_t* part = nullptr;
    float was[kNumbers], now[kNumbers];
};
struct Sun {  // its own glow, the last one of the call
    bool there = false, yellow = false;
    float light = 0, half = 0, size = 1;  // in its middle, times white; from there to its edge as the flat game has it, a tangent; how much of that it's drawn at
};
struct Done {
    std::vector<Was> parts;           // (its room is kept from view to view)
    Sun sun;
    uint32_t lamps = 0, dimmed = 0;
    float width = 1, height = 1;      // what the sizes were multiplied by
    bool flat = false;                // the flat game's own view: nothing touched
    float ahead[2] = {};              // straight ahead in the picture (its half: 1), for the game to count from; nothing: its middle
};

// One lamp's parts. Its place in the picture is asked for once.
inline void ShapeLamp(const View& v, const Words& words, uint8_t* lamp, Done& done) {
    float own = 0, flat = 0;
    if (!Off(v, lamp, own, flat))
        return;
    uint8_t *const from = *reinterpret_cast<uint8_t**>(lamp + kPartsAt), *const to = *reinterpret_cast<uint8_t**>(lamp + kPartsEndAt);
    if (!from || to <= from || static_cast<size_t>(to - from) % kPartSize || static_cast<size_t>(to - from) > kMostParts * kPartSize)
        return;
    // (Its size and light as with nothing before it: what part of it is seen is only read inside the call, and a light come out from behind a wall mustn't be let through whole for a picture.)
    const float hidden = 0.0f, at = words.shape == 2 ? flat : own;
    const bool sun = Float(lamp + kHiderAt) >= kSunHider && static_cast<size_t>(to - from) >= kSunParts * kPartSize;
    bool yellow = false;
    float away[3];
    for (int i = 0; i < 3; ++i)
        away[i] = v.eye[i] - Float(lamp + kPlaceAt + 4 * i);
    const float far0 = std::sqrt(away[0] * away[0] + away[1] * away[1] + away[2] * away[2]);
    float face = far0 > 0.0f ? (away[0] * Float(lamp + kFaceAt) + away[1] * Float(lamp + kFaceAt + 4) + away[2] * Float(lamp + kFaceAt + 8)) / far0 : 0.0f;
    face = std::acos(face < -1.0f ? -1.0f : face > 1.0f ? 1.0f : face) / 3.1415927f;
    ++done.lamps;
    for (uint8_t* part = from; part != to; part += kPartSize) {
        Was w;
        w.part = part;
        for (int i = 0; i < kNumbers; ++i)
            w.was[i] = w.now[i] = Float(part + kNumberAt[i]);
        if (words.shape)
            w.now[0] *= done.width, w.now[1] *= done.height;
        const float byPlace = Curve(part + kSizeByPlace, at), light = Curve(part + kLightByPlace, at);
        if (words.shape == 2)
            w.now[2] = w.now[3] = w.now[4] = w.now[6] = w.now[7] = w.now[8] = 0.0f, w.now[5] = byPlace, w.now[9] = light;
        // A glow on the light itself (not a ghost along the way to the other side): how big it is there, of the smaller way, and what it may keep.
        if (std::fabs(Float(part + kAlongAt)) <= 0.1f) {
            const float size = byPlace * Curve(part + kSizeByHidden, hidden) * Curve(part + kSizeByFace, face) * Curve(part + kSizeByFar, far0 / Float(part + kSizeFarAt));
            const float across = static_cast<float>(kGameShape) / v.shape * std::fabs(w.now[0]) * size / v.across, up = static_cast<float>(kGameShape) * std::fabs(w.now[1]) * size / v.up;
            const float half = across < up ? across : up, grows = Float(part + kSizeByPlace + 8);
            if (!sun) {
                const float let = LampLet(words.lamp, half);
                if (let < 0.999f) {
                    w.now[6] = w.now[7] = w.now[8] = 0.0f, w.now[9] = light * let;
                    ++done.dimmed;
                }
            } else if (half > 0.0f && (part == from || (yellow && grows < 0.0f))) {
                // The sun's own glow is its first part, on the light itself: the white one doesn't grow toward the picture's edge, the yellow one grows by a third, and has a second one further on
                // that shrinks. The halo and the lit dirt after them grow by more. So in every level's data; The Great Destroyer's first is of no size.
                yellow = yellow || grows >= 0.2f;
                const float full = light * Curve(part + kLightByHidden, hidden) * Curve(part + kLightByFace, face) * Curve(part + kLightByFar, far0 / Float(part + kLightFarAt)) *
                                   (yellow ? kYellowLight : kWhiteLight);
                const float to10 = across > up ? across : up, let = grows < 0.4f ? SunSize(words.sun, full, to10) : 1.0f;
                w.now[0] *= let, w.now[1] *= let;
                if (part == from)
                    done.sun = {true, yellow, full * SunLight(0.0f), half, let};
            }
        }
        if (!std::memcmp(w.was, w.now, sizeof(w.was)))
            continue;
        done.parts.push_back(w);
        for (int i = 0; i < kNumbers; ++i)
            std::memcpy(part + kNumberAt[i], &w.now[i], 4);
    }
}
// Every lamp this call will draw (kind: the lamps of the half-size picture, or the others). False: the table isn't as read.
inline bool Before(uint8_t* drawer, const uint8_t* view, uint32_t kind, const Words& words, Done& done) {
    done.parts.clear();
    done.sun = {}, done.lamps = done.dimmed = 0, done.flat = false, done.ahead[0] = done.ahead[1] = 0.0f;
    View v;
    if (!ReadView(view, v))
        return true;
    if (words.ahead && (std::fabs(v.offAcross) > 0.004f || std::fabs(v.offUp) > 0.004f) && std::fabs(v.offAcross) < 1.0f && std::fabs(v.offUp) < 1.0f)
        v.ahead = true, done.ahead[0] = v.offAcross, done.ahead[1] = v.offUp;
    Shrink(v, done.width, done.height);
    if (done.width == 1.0f && done.height == 1.0f) {
        done.flat = true;  // (the flat game's own view: as it is, to the bit)
        return true;
    }
    return ownglow::Each(drawer, [&](uint8_t* lamp) {
        if (lamp[ownglow::kDrawAt] && lamp[kKindAt] == static_cast<uint8_t>(kind))
            ShapeLamp(v, words, lamp, done);
    });
}
// The game's numbers back, but for one that isn't what was put there (the game's own newer one, if ever).
inline void After(Done& done) {
    for (const Was& w : done.parts)
        for (int i = 0; i < kNumbers; ++i)
            if (!std::memcmp(w.part + kNumberAt[i], &w.now[i], 4))
                std::memcpy(w.part + kNumberAt[i], &w.was[i], 4);
    done.parts.clear();
}

// ---- The game's side (src/flareshaperun.cpp) ----
void ReadWords(char* text);  // weapon.txt "flareshape", "whiteglare", "lampglare", taken out of its text; null: no file
bool Wanted();               // whether the hook is wanted for these
float White();               // the share of the sun's white glow's light to draw now: 1, but where its size can't be seen to (no hook)
void SetAhead(bool can);     // whether the two places inside the function are hooked
class Round {                // round one call of the game's
public:
    Round(uint8_t* drawer, void* view, uint32_t kind);
    ~Round();
    Round(const Round&) = delete;
    Round& operator=(const Round&) = delete;
    const float* Ahead() const;  // where the game is to count from in this call, across and up; null: from the picture's middle

private:
    bool mine_ = false;
};

}  // namespace flareshape
