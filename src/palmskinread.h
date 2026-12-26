// The points of a hand's skin (src/palmskin.h: which of its mesh's vertices they are) as src/palmflat.h works on them, made out of the bytes of the game's own
// vertex buffer. No place and no share of the game's meshes is in the mod's files: it reads them on the player's own PC, once, as the game draws that hand
// (src/palmskinrun.cpp), and holds them against the checksum of what was measured. Header only and pure; tools/palmskin.cpp and the tests go through it too.
#pragma once

#include <cmath>
#include <cstdint>
#include <cstring>

#include "barehold.h"
#include "barestate.h"
#include "dimaarms.h"
#include "handpose.h"
#include "palmflat.h"

namespace palmflat {

struct SkinVertex {
    uint16_t at;    // its number in that draw's vertices
    uint8_t draw;   // palmskinread::kDraw's
    int8_t finger;  // (SkinPoint's own)
    uint8_t part;
};
struct SkinTable {
    const SkinVertex* points = nullptr;
    int count = 0;
    uint64_t sum = 0;      // the finished points' (palmskinread::Sum): what it was measured by
    float down[3] = {};    // (Skin's own)
    float centre[3] = {};
};

}  // namespace palmflat

namespace palmskinread {

using palmflat::SkinPoint;
using palmflat::SkinTable;

constexpr int kSkins = 6;  // the Marines' gloves, Dima's, Blackburn's bare hands: the left and the right of each
inline constexpr const char* kName[kSkins] = {"the Marines' left glove", "the Marines' right glove", "Dima's left hand", "Dima's right hand", "the bare left hand", "the bare right hand"};

// The game's draws the hands are in, both hands in each (base vertex 0).
struct Draw {
    uint32_t count, start[2];  // its index count, its first index (the bare arms' in both their states: the same vertices)
    int dima;                  // dimaarms::kDraws' (-1: none of his)
};
enum : uint8_t { kMarines, kDimasGloves, kDimasFingers, kBare, kDraws };
inline constexpr Draw kDraw[kDraws] = {
    {13755, {15051, 15051}, -1},
    {dimaarms::kDraws[1].count, {dimaarms::kDraws[1].start, dimaarms::kDraws[1].start}, 1},
    {dimaarms::kDraws[2].count, {dimaarms::kDraws[2].start, dimaarms::kDraws[2].start}, 2},
    {barestate::kStates[0].arms.count, {barestate::kStates[0].arms.start, barestate::kStates[1].arms.start}, -1},
};
constexpr int DrawOf(uint32_t count, uint32_t start, int32_t base) {
    if (base == 0)
        for (int d = 0; d < kDraws; ++d)
            if (kDraw[d].count == count && (kDraw[d].start[0] == start || kDraw[d].start[1] == start))
                return d;
    return -1;
}

// A vertex as the game's meshes have it: its place in half floats, at 8 its four bones (entries of its draw's own list), at 12 their shares out of 255.
constexpr uint32_t kStride = 48, kBonesAt = 8, kSharesAt = 12;

inline float Half(uint16_t h) {
    const int e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const float v = e == 0 ? static_cast<float>(m) * (1.0f / 16777216.0f) : e < 25 ? static_cast<float>(m + 1024) / static_cast<float>(1u << (25 - e)) : static_cast<float>((m + 1024) << (e - 25));
    return h & 0x8000 ? -v : v;
}
// ... to five places after the point, as the skin was measured with (an exact half to the even one, whatever the thread's own rounding).
inline float Five(uint16_t h) {
    const int e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const uint64_t whole = static_cast<uint64_t>(e == 0 ? m : m + 1024) * 100000u;  // (times 2^-24, or 2^(e - 25))
    const int down = e == 0 ? 24 : 25 - e;
    uint64_t n = down <= 0 ? whole << -down : whole >> down;
    if (down > 0) {
        const uint64_t rest = whole - (n << down), half = 1ull << (down - 1);
        n += rest > half || (rest == half && (n & 1)) ? 1 : 0;
    }
    const float v = static_cast<float>(static_cast<double>(n) / 100000.0);
    return h & 0x8000 ? -v : v;
}

// Each entry of a draw's own list of bones as one of the hand's (handpose.h's, the left glove's; a right hand's as its twin on the left): handpose::kBones for none of its.
struct Twins {
    uint8_t of[256];
};
inline Twins TwinsOf(int draw, bool right) {
    Twins t;
    std::memset(t.of, handpose::kBones, sizeof(t.of));
    const auto glove = [&](int entry) {  // (an entry of the Marines' gloves' list: 0-22 the left's, 23-44 the right's)
        if (right)
            return entry >= handpose::kRightFirst && entry < handpose::kRightFirst + handpose::kRightBones ? static_cast<uint8_t>(handpose::kLeftOfRight[entry - handpose::kRightFirst])
                                                                                                            : static_cast<uint8_t>(handpose::kBones);
        return static_cast<uint8_t>(entry >= 0 && entry < handpose::kBones ? entry : handpose::kBones);
    };
    constexpr int kEntries = handpose::kBones + handpose::kRightBones;
    static_assert(sizeof(dimaarms::kMarineGloves) == kEntries);
    if (draw == kMarines) {
        for (int e = 0; e < kEntries; ++e)
            t.of[e] = glove(e);
    } else if (draw == kBare) {
        for (int e = 0; e < barehold::kBareBones; ++e)
            t.of[e] = glove(barehold::kBareGlove[e]);
    } else {
        const dimaarms::Draw& d = dimaarms::kDraws[kDraw[draw].dima];
        for (int e = 0; e < d.boneCount; ++e)
            for (int k = 0; k < kEntries; ++k)
                if (dimaarms::kMarineGloves[k] == d.bones[e])
                    t.of[e] = glove(k);
    }
    return t;
}

// One vertex as a point of the hand's skin: its shares of the hand's bones, the greatest first, 255 in all; a right hand's place mirrored into the left hand's.
inline SkinPoint Point(const uint8_t* v, const Twins& twins, bool right, int finger, int part) {
    SkinPoint p{};
    float weight[4];
    int bone[4], order[4] = {0, 1, 2, 3};
    for (int k = 0; k < 4; ++k) {
        if (k < 3) {
            uint16_t h;
            std::memcpy(&h, v + k * 2, 2);
            p.at[k] = Half(h) * (right && k == 0 ? -1.0f : 1.0f);
        }
        weight[k] = v[kSharesAt + k] / 255.0f;
        bone[k] = twins.of[v[kBonesAt + k]];
    }
    for (int i = 1; i < 4; ++i)  // (two alike stay as they are)
        for (int k = i; k > 0 && weight[order[k]] > weight[order[k - 1]]; --k) {
            const int o = order[k];
            order[k] = order[k - 1], order[k - 1] = o;
        }
    float sum = 0.0f;
    for (const int o : order)
        sum += weight[o] > 0.0f && bone[o] < handpose::kBones ? weight[o] : 0.0f;
    int left = 255;
    for (int k = 0; k < 4; ++k) {
        const int o = order[k];
        const bool used = weight[o] > 0.0f && bone[o] < handpose::kBones;
        p.bone[k] = used ? static_cast<uint8_t>(bone[o]) : 0;
        const int whole = used ? static_cast<int>(static_cast<double>(weight[o] / sum * 255.0f) + 0.5) : 0, share = whole < left ? whole : left;
        p.share[k] = static_cast<uint8_t>(share);
        left -= share;
    }
    p.share[0] = static_cast<uint8_t>(p.share[0] + left);
    p.finger = static_cast<int8_t>(finger), p.part = static_cast<uint8_t>(part);
    return p;
}
// ... finished: its place to the five places it was measured with.
inline void Finish(SkinPoint& p, const uint8_t* v, bool right) {
    for (int k = 0; k < 3; ++k) {
        uint16_t h;
        std::memcpy(&h, v + k * 2, 2);
        p.at[k] = Five(right && k == 0 ? static_cast<uint16_t>(h ^ 0x8000) : h);
    }
}

inline uint64_t Sum(const SkinPoint* p, int count) {
    uint64_t s = 14695981039346656037ull;
    for (int i = 0; i < count; ++i) {
        uint32_t word[6];
        std::memcpy(word, p[i].at, 12), std::memcpy(word + 3, p[i].bone, 4), std::memcpy(word + 4, p[i].share, 4);
        word[5] = static_cast<uint8_t>(p[i].finger) | static_cast<uint32_t>(p[i].part) << 8;
        for (const uint32_t w : word)
            s = (s ^ w) * 1099511628211ull;
    }
    return s;
}

// How many of a draw's vertices, from its first, that table needs; 0: none of that draw.
inline uint32_t Needs(const SkinTable& t, int draw) {
    uint32_t most = 0;
    for (int i = 0; i < t.count; ++i)
        if (t.points[i].draw == draw && t.points[i].at + 1u > most)
            most = t.points[i].at + 1u;
    return most;
}

struct Bytes {  // a draw's vertices from its first
    const uint8_t* at = nullptr;
    size_t size = 0;
    uint32_t stride = 0;
};
enum class Got { kAsMeasured, kNoBytes, kStride, kShort, kChanged };

// The table's points out of its draws' bytes into out (room for t.count of them). sum: theirs, where they were read at all.
inline Got Make(const SkinTable& t, bool right, const Bytes (&of)[kDraws], SkinPoint* out, uint64_t* sum = nullptr) {
    Twins twins[kDraws];
    bool have[kDraws] = {};
    if (sum)
        *sum = 0;
    for (int i = 0; i < t.count; ++i) {
        const palmflat::SkinVertex& v = t.points[i];
        const Bytes& b = of[v.draw];
        if (!b.at)
            return Got::kNoBytes;
        if (b.stride != kStride)
            return Got::kStride;
        if ((static_cast<size_t>(v.at) + 1) * kStride > b.size)
            return Got::kShort;
        if (!have[v.draw])
            twins[v.draw] = TwinsOf(v.draw, right), have[v.draw] = true;
        const uint8_t* const at = b.at + static_cast<size_t>(v.at) * kStride;
        out[i] = Point(at, twins[v.draw], right, v.finger, v.part);
        Finish(out[i], at, right);
    }
    const uint64_t s = Sum(out, t.count);
    if (sum)
        *sum = s;
    return t.count > 0 && s == t.sum ? Got::kAsMeasured : Got::kChanged;
}

}  // namespace palmskinread
