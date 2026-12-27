#pragma once
// The pattern of dirt on the glass (lensround.h kDirtPs) moved over the picture: the game's own pixel shaders with one thing more in them.
//
// Each of the 80 looks its pattern up at the pixel's place over screenSize: "mul r.xy, v0.xy, cb2[1].zw" (two of them once more, "mad r.xy, v0.xy, cb2[1].zw, l(-0.5, -0.5)", from the
// pattern's middle), so from the picture's corner. In two pictures each made for its own lens (lensfit.h) the corner lies in another direction for each eye, and so would every spot. With
// "mad r.xy, v0.xy, cb2[1].zw, cb2[1].xy" the pattern goes where the mod's own buffer says (lensroundrun.cpp gives these draws one of its own already): screenSize's first two numbers, which
// none of these shaders reads, are how far it's moved. Made from the player's own shader as the game made it; nothing of the game's code is in the mod.
//
// Pure, no Direct3D: tools/lensroundtest.cpp.
#include <cstdint>
#include <cstring>
#include <vector>

#include "rimpatch.h"

namespace dirtpatch {

namespace detail {
constexpr uint32_t kAdd = 0, kMad = 50, kCustomData = 53, kMul = 56, kFirstDcl = 88, kLastDcl = 106, kInputPosition = 100, kLaterDcl = 143, kLastLaterDcl = 162;
constexpr uint32_t kTemp = 0, kInput = 1, kNumbers = 4, kDoubles = 5, kBuffer = 8;

struct Operand {
    uint32_t token = 0, type = 0, index[2] = {};
    size_t at = 0, words = 0;  // from the program's start; 0 words: not as read
    int dims = 0;
};
inline Operand Read(const std::vector<uint32_t>& p, size_t at, size_t end) {
    Operand o;
    if (at >= end)
        return o;
    o.at = at, o.token = p[at], o.type = o.token >> 12 & 0xFF, o.dims = static_cast<int>(o.token >> 20 & 3);
    size_t n = 1;
    for (uint32_t t = o.token; t >> 31 && at + n < end; ++n)
        t = p[at + n];
    if (o.type == kNumbers || o.type == kDoubles) {
        const uint32_t many = o.token & 3;  // (one number, or four)
        n += (many == 1 ? 1 : many == 2 ? 4 : 0) * (o.type == kDoubles ? 2 : 1);
    }
    for (int d = 0; d < o.dims; ++d) {
        const uint32_t how = o.token >> (22 + 3 * d) & 7;  // 0: a number; 2: a register's; 3: both
        if (how != 0 && how != 2 && how != 3)
            return o;
        if (how != 2) {
            if (at + n >= end)
                return o;
            if (d < 2)
                o.index[d] = how == 0 ? p[at + n] : 0xFFFFFFFFu;
            ++n;
        } else if (d < 2) {
            o.index[d] = 0xFFFFFFFFu;
        }
        if (how != 0) {
            const Operand inner = Read(p, at + n, end);
            if (!inner.words)
                return o;
            n += inner.words;
        }
    }
    if (at + n > end)
        return o;
    o.words = n;
    return o;
}
// cb2[1] read by its z and w alone; and the same by its x and y in their places.
inline bool IsSize(const Operand& o, uint32_t mask) {
    if (o.type != kBuffer || o.dims != 2 || o.index[0] != 2 || o.index[1] != 1 || (o.token & 0xF) != 0x6 || o.token >> 31 || o.words != 3)
        return false;
    for (int c = 0; c < 4; ++c)
        if (mask >> c & 1 && (o.token >> (4 + 2 * c) & 3) < 2)
            return false;
    return true;
}
inline uint32_t Moved(uint32_t token) {
    for (int c = 0; c < 4; ++c)
        token &= ~(2u << (4 + 2 * c));  // (z to x, w to y)
    return token;
}
}  // namespace detail

// False: not one of these shaders as read (out is empty).
inline bool Make(const uint8_t* code, size_t size, std::vector<uint8_t>& out) {
    using namespace detail;
    out.clear();
    if (!code || size < 64 || size > (1u << 20) || size % 4 || std::memcmp(code, "DXBC", 4) != 0)
        return false;
    std::vector<uint32_t> w(size / 4);
    std::memcpy(w.data(), code, size);
    uint8_t sum[16];
    rimpatch::Checksum(code, size, sum);
    if (w[6] != size || std::memcmp(sum, code + 4, sizeof(sum)) != 0 || w[7] < 1 || w[7] > 32 || 8 + w[7] > w.size())
        return false;
    // The program among its chunks.
    size_t chunk = 0, which = 0;
    for (size_t i = 0; i < w[7]; ++i) {
        const size_t at = w[8 + i] / 4;
        if (w[8 + i] % 4 || at + 2 > w.size())
            return false;
        if (std::memcmp(&w[at], "SHEX", 4) == 0 || std::memcmp(&w[at], "SHDR", 4) == 0)
            chunk = at, which = i;
    }
    if (!chunk || w[chunk + 1] % 4 || chunk + 2 + w[chunk + 1] / 4 > w.size() || w[chunk + 1] < 12)
        return false;
    const size_t from = chunk + 2, end = from + w[from + 1];
    if (end > from + w[chunk + 1] / 4 || w[from] >> 16 != 0)  // (a pixel shader's)
        return false;
    std::vector<uint32_t> made(w.begin() + static_cast<std::ptrdiff_t>(from), w.begin() + static_cast<std::ptrdiff_t>(from) + 2);
    uint32_t place = 0xFFFFFFFFu;  // the pixel's place: its input register
    int changed = 0;
    for (size_t at = from + 2; at < end;) {
        const uint32_t op = w[at] & 0x7FF;
        const size_t words = op == kCustomData ? (at + 1 < end ? w[at + 1] : 0) : w[at] >> 24 & 0x7F;
        if (!words || at + words > end)
            return false;
        const size_t next = at + words;
        const auto keep = [&] { made.insert(made.end(), w.begin() + static_cast<std::ptrdiff_t>(at), w.begin() + static_cast<std::ptrdiff_t>(next)); };
        if (op == kInputPosition && words >= 4 && (w[at + 3] & 0xFFFF) == 1)
            place = w[at + 2];
        if (op == kCustomData || (op >= kFirstDcl && op <= kLastDcl) || (op >= kLaterDcl && op <= kLastLaterDcl)) {
            keep();
            at = next;
            continue;
        }
        size_t first = at + 1;
        for (uint32_t t = w[at]; t >> 31 && first < next; ++first)
            t = w[first];
        Operand o[8];
        int many = 0;
        bool reads = false;
        for (size_t i = first; i < next; ++many) {
            if (many == 8)
                return false;
            o[many] = Read(w, i, next);
            if (!o[many].words)
                return false;
            reads |= o[many].type == kInput && o[many].dims == 1 && o[many].index[0] == place;
            i += o[many].words;
        }
        if (!reads) {
            keep();
            at = next;
            continue;
        }
        // The one thing these shaders do with it (its two factors either way round), or this isn't one of them.
        const uint32_t mask = o[0].token >> 4 & 0xF;
        const bool saturates = w[at] >> 13 & 1;
        const int by = many >= 3 && IsSize(o[2], mask) ? 2 : many >= 3 && IsSize(o[1], mask) ? 1 : 0;
        const Operand& pixel = o[by == 2 ? 1 : 2];
        if (!by || first != at + 1 || (op != kMul && op != kMad) || many != (op == kMul ? 3 : 4) || (op == kMad && saturates) || o[0].type != kTemp || o[0].words != 2 ||
            pixel.type != kInput || pixel.index[0] != place || pixel.token >> 31)
            return false;
        if (op == kMad && o[3].type == kInput)
            return false;
        const size_t mul = 1 + o[0].words + o[1].words + o[2].words;
        made.push_back((w[at] & ~0x7F0007FFu) | kMad | static_cast<uint32_t>(mul + 3) << 24);
        made.insert(made.end(), w.begin() + static_cast<std::ptrdiff_t>(at) + 1, w.begin() + static_cast<std::ptrdiff_t>(at + mul));
        made.push_back(Moved(o[by].token)), made.push_back(2), made.push_back(1);
        if (op == kMad) {  // what it added, added after
            made.push_back(kAdd | static_cast<uint32_t>(1 + 2 + 2 + o[3].words) << 24);
            made.push_back(o[0].token), made.push_back(o[0].index[0]);
            made.push_back(0x00100E46), made.push_back(o[0].index[0]);  // (the same register, x y z w as they are)
            made.insert(made.end(), w.begin() + static_cast<std::ptrdiff_t>(o[3].at), w.begin() + static_cast<std::ptrdiff_t>(o[3].at + o[3].words));
        }
        ++changed;
        at = next;
    }
    if (!changed)
        return false;
    made[1] = static_cast<uint32_t>(made.size());
    const uint32_t more = static_cast<uint32_t>(made.size() - (end - from)) * 4;
    std::vector<uint32_t> all(w.begin(), w.begin() + static_cast<std::ptrdiff_t>(from));
    all.insert(all.end(), made.begin(), made.end());
    all.insert(all.end(), w.begin() + static_cast<std::ptrdiff_t>(end), w.end());
    all[chunk + 1] += more;
    all[6] += more;
    for (size_t i = 0; i < w[7]; ++i)
        if (w[8 + i] > w[8 + which])
            all[8 + i] += more;
    out.resize(all.size() * 4);
    std::memcpy(out.data(), all.data(), out.size());
    rimpatch::Checksum(out.data(), out.size(), sum);
    std::memcpy(out.data() + 4, sum, sizeof(sum));
    return true;
}

}  // namespace dirtpatch
