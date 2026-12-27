#pragma once
// The dirt and the drops on the glass round, and as wide as in the flat game (weapon.txt "lensround", on without a line; 0: as the game lays them over an eye's picture).
//
// What was seen (2026-12-22): the drops of the sprinklers in Comrades, and the pale spots a sun or a street lamp lights on a dirty lens, came out as ovals about twice as high as wide, in both
// eyes alike.
//
// Why. Neither is a thing in the world: both are a pattern laid over the picture by its size in pixels, which the shaders read from the view's constants (viewConstants, screenSize at +16:
// width, height, one over each).
// - The dirt: 80 pixel shaders of flares (40, each for the cards of Direct3D 11 and for those before) look a pattern (FX/LensFlares/Textures/SD_Dirty and others, twice as wide as high) up at the
//   pixel's place over screenSize: the pattern once over the whole picture. Over 16 to 9 its spots are about round; over an eye's square they're 1.8 times as high as wide, and over its
//   106 degrees everything is 1.4 to 2.5 times the size.
// - The drops, and the dirt some levels hang on the screen themselves: ten pixel shaders of whole-picture squares count the pattern by screenSize's pixels, so many to a drop. The window
//   the game knows is two to one, the picture it's laid over an eye's square: half as wide as high.
//
// So for these draws alone the shader reads the view's constants from a buffer of the mod's own, the same but for screenSize: what makes the pattern as wide and as high, in degrees round
// straight ahead, as over the flat game's 1920 x 1080 with its 55 degrees up and down. The dirt's pattern ends then before the eye's picture does: it's looked up by samplers of the mod's own, the game's but
// going back and forth past the end, so no seam shows. Every draw is known by its shader and its count of vertices; the scope's own picture is left as it is, and so is a picture that has
// the flat game's shape and angle.
//
// Pure: src/lensroundrun.cpp has the draw's side, tools/lensroundtest.cpp both, drawn on a software graphics card.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <iterator>

struct ID3D11Buffer;
struct ID3D11DeviceContext;
struct ID3D11PixelShader;
struct ID3D11SamplerState;

namespace lensround {

inline constexpr bool kOnByDefault = true;
inline constexpr float kFlatHalf = 0.5205671f;  // tan(55 / 2 degrees): the flat game's picture, up from its middle
inline constexpr float kFlatShape = 16.0f / 9.0f, kFlatHigh = 1080.0f;
inline constexpr unsigned kViewSlot = 2, kViewBytes = 352, kScreenAt = 16, kProjectionAt = 112;  // viewConstants: the shader's slot, its size, screenSize and the projection in it

enum class Kind { kNone, kDirt, kDrops };
// Rising, for the search.
inline constexpr uint64_t kDirtPs[] = {
    0x0271ae1a2ec981faull, 0x0d657539bcf0cba4ull, 0x11227b79e5aa3d71ull, 0x12fd93e45174fcd5ull, 0x13b539318e4407dbull, 0x14d4236852a8a779ull,
    0x1aa718ce3c53221aull, 0x1aeafe1f48425bc5ull, 0x1e30b6a1cae192a8ull, 0x1fd17c5948daa587ull, 0x22cf5bb2eb444f53ull, 0x2616b5b2c5cb414aull,
    0x27b4d65b2147629full, 0x2931d0bd6ca52cb7ull, 0x2aa246ea61c90f4eull, 0x2bbcef3699a70bdfull, 0x313691fcef9bf1bbull, 0x3660bd77f04d4678ull,
    0x3ad198e8fc3ce628ull, 0x3de31f04c2c078acull, 0x3ecee33241c30db3ull, 0x4440f918e9c87f9dull, 0x4509ede3fb2f76acull, 0x4f4c23445f5892acull,
    0x516c40a8b5d381efull, 0x526405c7cb9cffa5ull, 0x58206dc2bdbba05cull, 0x5cb3f3528c629684ull, 0x5e6c8c3840c8521full, 0x6050fa2d20ccb29eull,
    0x6387fee4d70ae2efull, 0x66f3a6b768f0abaeull, 0x680de137ec2085e5ull, 0x6ad22c180d198056ull, 0x6b99cbb2f7a96820ull, 0x6c87e1c92af1744eull,
    0x7198f9dcf91a386cull, 0x724a9e90378cda8bull, 0x72c3d0ad4f39e91bull, 0x73d5a301d6290e34ull, 0x7717c56fa2d420a1ull, 0x7adfd55823c31c6cull,
    0x7e0a0bb5fb989510ull, 0x7f5cf92e353bab68ull, 0x80e1d30cc3d28e5bull, 0x819141a893e94dd6ull, 0x81f0a9b20c7aa128ull, 0x8374cf0c17f18995ull,
    0x8683560f3326ab81ull, 0x92565224f834e52cull, 0xa4a0a347b98ee53cull, 0xa821d3d3f7a34bd2ull, 0xae9cfe1cb590527full, 0xb2cbaf2c7a05610eull,
    0xb4ece91a96345fe2ull, 0xbc0e3cc36902b003ull, 0xbe1dd4c58c78058bull, 0xc1c249db33ebcb8dull, 0xc201dc354194ebacull, 0xc222e16a727633bbull,
    0xc5a1387e15d74556ull, 0xcc3de79df4f07c7aull, 0xcdade21b960b9961ull, 0xcfe7b62a917e9c00ull, 0xd00b3ba83cb3013aull, 0xd65e44b67a584433ull,
    0xd67ea34b55d1c275ull, 0xd72b3a17effdb5f7ull, 0xe024f714a6d40807ull, 0xe15a19b66dfdeaddull, 0xe5c40eb9694ebc5aull, 0xed86e41044a4af35ull,
    0xeed0a03bcae53084ull, 0xef2e58b2dde0ad4full, 0xf5add1bbd1c584afull, 0xf66cde2dd954070eull, 0xfa76568e8666de34ull, 0xfcdcb8cc93418b51ull,
    0xfe9c81311557120cull, 0xfeea3170616817a5ull,
};
// The drops: Comrades' sprinklers (the first, and 436a for the older cards), Night Shift's rain, Going Hunting's. The levels' own dirt on the screen: ScreenEffectDirt_01_Main of Thunder Run,
// Fear No Evil, Comrades' garage, Uprising's sunset and The Great Destroyer (c5e1, 8a5f for the older cards), and Guillotine's hill's (cba4, ed73).
inline constexpr uint64_t kDropsPs[] = {0xe504e3666ebe19b8ull, 0x436acde64ea3a16full, 0xa3a09eaf4ff7d0f3ull, 0x966480a182eb21beull, 0x934b637fe377f1c3ull, 0x2cc9d59e400494b9ull,
                                        0xc5e1435d61066610ull, 0x8a5f76fe1c407a4aull, 0xcba40108e962b536ull, 0xed73290a86e52fb3ull};
inline constexpr unsigned kDirtCount = 6, kDropsCount = 24;
inline bool Counts(unsigned count) { return count == kDirtCount || count == kDropsCount; }
inline Kind Of(uint64_t ps, unsigned count) {
    if (count == kDirtCount && std::binary_search(std::begin(kDirtPs), std::end(kDirtPs), ps))
        return Kind::kDirt;
    if (count == kDropsCount && std::find(std::begin(kDropsPs), std::end(kDropsPs), ps) != std::end(kDropsPs))
        return Kind::kDrops;
    return Kind::kNone;
}

struct Screen {
    float wide = 0, high = 0;
};
enum class Why { kDone, kAsFlat, kNoSize, kNotSquare };
// read: the screenSize the game gave. The viewport's size and the projection's two scales (half the picture for a tangent of one): what the picture is.
inline Why Size(Kind kind, Screen read, float viewWide, float viewHigh, float across, float up, Screen& now) {
    now = read;
    across = std::fabs(across), up = std::fabs(up);
    if (kind == Kind::kNone || !(read.wide >= 1.0f && read.high >= 1.0f && read.wide < 65536.0f && read.high < 65536.0f) || !(viewWide >= 1.0f && viewHigh >= 1.0f))
        return Why::kNoSize;
    const float shape = viewWide / viewHigh;
    // (An angle that isn't this picture's: a view of another kind read last.)
    const bool known = across > 0.05f && up > 0.05f && across < 60.0f && up < 60.0f && std::fabs(across * shape / up - 1.0f) < 0.03f;
    if (!known) {
        if (kind == Kind::kDirt)
            return Why::kNotSquare;
        now.wide = read.high * shape;  // (round at the least)
        return std::fabs(now.wide / read.wide - 1.0f) < 0.02f ? Why::kAsFlat : Why::kDone;
    }
    const float half = std::min(kFlatHalf, 1.0f / up);
    if (kind == Kind::kDrops) {
        // So many of its pixels over the picture as the flat game's 1080 are over half: a drop is the same share of them.
        now.wide = kFlatHigh / (half * across), now.high = kFlatHigh / (half * up);
        // (A picture that is the flat game's: left at the player's own resolution.)
        if (std::fabs(half * up - 1.0f) < 0.02f && std::fabs(read.wide / read.high / shape - 1.0f) < 0.02f)
            now = read;
    } else {
        // Once over the flat game's picture. (By the height read, which may be another than the viewport's: the flares drawn at half size.)
        const float wide = std::fabs(read.wide / read.high / shape - 1.0f) < 0.02f ? read.wide : read.high * shape;
        now.wide = wide * half * kFlatShape * across, now.high = read.high * half * up;
    }
    return std::fabs(now.wide / read.wide - 1.0f) < 0.02f && std::fabs(now.high / read.high - 1.0f) < 0.02f ? (now = read, Why::kAsFlat) : Why::kDone;
}

// ---- Pictures each made for its own lens (lensfit.h; a Pimax) ----
// Straight ahead isn't in the middle of these, and at another place in each eye's. Both patterns lie far off, so they have to be in one direction for both eyes.
// - The drops' squares are laid about straight ahead with all else that lies over the whole picture, so much bigger that they reach every corner (overlay.cpp CoverPlaceFor): their pattern is
//   counted finer by as much, so a drop stays as wide.
// - The dirt goes by the pixel's place from the corner: moved, by the same shaders with that one thing more in them (dirtpatch.h), so that the middle of its pattern is straight ahead, as it's
//   in the middle of the flat game's picture.
// at: the draw's viewport; right, up: how far the eye's window is moved, a share of its picture (views::OffCentre).
struct At {
    float left = 0, top = 0, wide = 0, high = 0;
};
inline void Moved(Screen read, Screen now, const At& at, float right, float up, float& u, float& v) {
    const float middle = 0.5f * at.high / read.high;  // (a half: but the flares of the half-size picture see the pattern's first quarter, in the flat game too)
    u = middle - (at.left + at.wide * (0.5f - right)) / now.wide;
    v = middle - (at.top + at.high * (0.5f + up)) / now.high;
}

namespace detail {
inline thread_local float t_bigger = 1.0f;                  // how many times as big as its picture what's drawn now is laid
inline thread_local void (*t_again)(float) = nullptr;       // the drops' draw now under way on this thread: its pattern counted again
}  // namespace detail
// Round the draws of one that is laid k times as big (the overlay's: it alone knows which it lays so): a drop stays as wide.
class Bigger {
public:
    explicit Bigger(float k) : was_(detail::t_bigger) {
        detail::t_bigger = k;
        if (detail::t_again && k != was_)
            detail::t_again(k);
    }
    ~Bigger() { detail::t_bigger = was_; }
    Bigger(const Bigger&) = delete;
    Bigger& operator=(const Bigger&) = delete;

private:
    float was_;
};

// ---- The draw's side (src/lensroundrun.cpp) ----
// A pixel shader the game made, its code beside it: the dirt's are kept, to be made again so that their pattern can be moved. (shaders.cpp)
void NoteShader(ID3D11PixelShader* ps, uint64_t checksum, const void* code, size_t size);
void Step();  // once a frame: one of them made, once the pictures are off-centre
void ReadWord(char* text);  // weapon.txt "lensround", taken out of its text; null: no file
class Guard {               // round one draw: nothing but a look at the shader for any other
public:
    Guard(ID3D11DeviceContext* ctx, unsigned count);
    ~Guard();
    Guard(const Guard&) = delete;
    Guard& operator=(const Guard&) = delete;

private:
    ID3D11DeviceContext* ctx_ = nullptr;  // null: nothing changed
    ID3D11Buffer* view_ = nullptr;
    ID3D11PixelShader* ps_ = nullptr;     // the game's own, where the moved one is bound for it
    ID3D11SamplerState* samplers_[2] = {};
    bool dirt_ = false;
};

}  // namespace lensround
