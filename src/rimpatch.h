#pragma once
// The middle of the game's dark rim, and of the suppression blur's clear middle, put somewhere else than the picture's own (lensfit.h RimOf): straight ahead, in a picture that reaches
// further outward and down than inward and up.
//
// Each of the 25 pixel shaders with one starts it the same way: add r.xy, v.xyxx, l(-0.5, -0.5, 0, 0), the picture's place (0 to 1) from its middle. That pair stands in the shader's
// code as a number by itself (no constant of the game's holds it), once in each. So the mod draws with the player's own shader, taken as the game made it, those two
// numbers changed, and its checksum with them (Direct3D takes no shader whose checksum isn't its code's). Nothing of the game's code is in the mod.
//
// The rules alone, no Direct3D: tools/lensfittest.cpp.

#include <cstdint>
#include <cstring>
#include <vector>

namespace rimpatch {

namespace detail {
inline uint32_t Left(uint32_t v, int by) { return v << by | v >> (32 - by); }
inline void Block(uint32_t (&s)[4], const uint8_t* p) {
    static constexpr uint32_t kAdd[64] = {
        0xd76aa478, 0xe8c7b756, 0x242070db, 0xc1bdceee, 0xf57c0faf, 0x4787c62a, 0xa8304613, 0xfd469501, 0x698098d8, 0x8b44f7af, 0xffff5bb1, 0x895cd7be, 0x6b901122,
        0xfd987193, 0xa679438e, 0x49b40821, 0xf61e2562, 0xc040b340, 0x265e5a51, 0xe9b6c7aa, 0xd62f105d, 0x02441453, 0xd8a1e681, 0xe7d3fbc8, 0x21e1cde6, 0xc33707d6,
        0xf4d50d87, 0x455a14ed, 0xa9e3e905, 0xfcefa3f8, 0x676f02d9, 0x8d2a4c8a, 0xfffa3942, 0x8771f681, 0x6d9d6122, 0xfde5380c, 0xa4beea44, 0x4bdecfa9, 0xf6bb4b60,
        0xbebfbc70, 0x289b7ec6, 0xeaa127fa, 0xd4ef3085, 0x04881d05, 0xd9d4d039, 0xe6db99e5, 0x1fa27cf8, 0xc4ac5665, 0xf4292244, 0x432aff97, 0xab9423a7, 0xfc93a039,
        0x655b59c3, 0x8f0ccc92, 0xffeff47d, 0x85845dd1, 0x6fa87e4f, 0xfe2ce6e0, 0xa3014314, 0x4e0811a1, 0xf7537e82, 0xbd3af235, 0x2ad7d2bb, 0xeb86d391};
    static constexpr int kTurn[4][4] = {{7, 12, 17, 22}, {5, 9, 14, 20}, {4, 11, 16, 23}, {6, 10, 15, 21}};
    uint32_t w[16], a = s[0], b = s[1], c = s[2], d = s[3];
    std::memcpy(w, p, sizeof(w));
    for (int i = 0; i < 64; ++i) {
        const int round = i / 16;
        const uint32_t f = round == 0 ? (b & c) | (~b & d) : round == 1 ? (d & b) | (~d & c) : round == 2 ? b ^ c ^ d : c ^ (b | ~d);
        const int at = round == 0 ? i : round == 1 ? (5 * i + 1) % 16 : round == 2 ? (3 * i + 5) % 16 : (7 * i) % 16;
        const uint32_t next = b + Left(a + f + kAdd[i] + w[at], kTurn[round][i % 4]);
        a = d, d = c, c = b, b = next;
    }
    s[0] += a, s[1] += b, s[2] += c, s[3] += d;
}
constexpr size_t kFrom = 20;  // what the checksum is of: everything after it
}  // namespace detail

// The 16 bytes at a compiled shader's place 4, of the rest of it.
inline void Checksum(const uint8_t* code, size_t size, uint8_t out[16]) {
    uint32_t s[4] = {0x67452301, 0xefcdab89, 0x98badcfe, 0x10325476};
    const uint8_t* p = code + detail::kFrom;
    const size_t n = size - detail::kFrom, whole = n / 64 * 64, rest = n - whole;
    for (size_t i = 0; i < whole; i += 64)
        detail::Block(s, p + i);
    const uint32_t bits = static_cast<uint32_t>(n * 8), odd = bits >> 2 | 1;
    uint8_t last[64] = {};
    if (rest >= 56) {
        std::memcpy(last, p + whole, rest);
        last[rest] = 0x80;
        detail::Block(s, last);
        std::memset(last, 0, sizeof(last));
        std::memcpy(last, &bits, 4);
    } else {
        std::memcpy(last, &bits, 4);
        std::memcpy(last + 4, p + whole, rest);
        last[4 + rest] = 0x80;
    }
    std::memcpy(last + 60, &odd, 4);
    detail::Block(s, last);
    std::memcpy(out, s, 16);
}

// Where the two numbers stand in the code (the first of the two); -1: not a compiled shader whole, or not exactly one such pair in it.
inline long Find(const uint8_t* code, size_t size) {
    uint32_t said = 0;
    if (!code || size < 64 || size > (1u << 20) || size % 4 || std::memcmp(code, "DXBC", 4) != 0)
        return -1;
    std::memcpy(&said, code + 24, 4);
    if (said != size)
        return -1;
    const float four[4] = {-0.5f, -0.5f, 0.0f, 0.0f};
    constexpr uint32_t kFourNumbers = 0x00004002;  // (an operand that is four numbers standing in the code)
    long found = -1;
    for (size_t i = 32; i + 20 <= size; i += 4) {
        uint32_t token;
        std::memcpy(&token, code + i, 4);
        if (token != kFourNumbers || std::memcmp(code + i + 4, four, sizeof(four)) != 0)
            continue;
        if (found >= 0)
            return -1;
        found = static_cast<long>(i + 4);
    }
    return found;
}

// The same shader with its middle at (x, y) of the picture (0 to 1, from the left and the top). False: this one can't be (out is empty).
inline bool Make(const uint8_t* code, size_t size, float x, float y, std::vector<uint8_t>& out) {
    out.clear();
    const long at = Find(code, size);
    if (at < 0 || !(x > 0.0f && x < 1.0f && y > 0.0f && y < 1.0f))
        return false;
    uint8_t sum[16];
    Checksum(code, size, sum);
    if (std::memcmp(sum, code + 4, sizeof(sum)) != 0)
        return false;  // (its own checksum isn't what this one makes of it: a changed one's wouldn't be taken either)
    out.assign(code, code + size);
    const float middle[2] = {-x, -y};
    std::memcpy(out.data() + at, middle, sizeof(middle));
    Checksum(out.data(), size, sum);
    std::memcpy(out.data() + 4, sum, sizeof(sum));
    return true;
}

}  // namespace rimpatch
