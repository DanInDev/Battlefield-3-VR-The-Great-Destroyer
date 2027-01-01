#pragma once
// The physics' step length as Venice Unleashed gives it to the game, for the log (#154: in some sessions a turning turret is turned about four times too fast
// on this PC and pulled back by the server; what sets it off isn't known).
//
// Read in build\vu_mem.exe, 2027-01-01 (docs/research/vu-step.md): VU has the game's own constant replaced by two words of its own, a float and the same as a
// double by the look of it. The float is multiplied with in 0058C100, 0058CF40, 0058D6C0, 005CA480 and 005CA660 (a body's setTransform among them), the
// double divided by in 01064D20, 01084B60 and four functions from 0119BA80 on. Where they lie changes with every start of VU: the address is taken out of the
// game's instruction that reads them. Only read, never written.
// Header only, memory through the caller's reader: views.cpp logs it, tools/vusteptest.cpp runs it.
#include <cmath>
#include <cstdint>
#include <cstring>

namespace vustep {

constexpr uint32_t kFloatRead = 0x005CA4E1;   // fld dword ptr [the float]: D9 05 and its address
constexpr uint32_t kDoubleRead = 0x01084BCC;  // fdiv qword ptr [the double]: DC 35 and its address
constexpr uint8_t kFloatOp[] = {0xD9, 0x05}, kDoubleOp[] = {0xDC, 0x35};

struct Step {
    float single = 0.0f;
    double twice = 0.0;
    bool agree = false;  // the two say the same length
};

// read(address, out, size): false where nothing can be read. False when the code isn't as read or a word is no step's length (1 to 200 a second).
template <typename Read>
bool Take(Read&& read, Step& out) {
    uint8_t a[6] = {}, b[6] = {};
    if (!read(kFloatRead, a, sizeof(a)) || !read(kDoubleRead, b, sizeof(b)) || std::memcmp(a, kFloatOp, 2) || std::memcmp(b, kDoubleOp, 2))
        return false;
    uint32_t single = 0, twice = 0;
    std::memcpy(&single, a + 2, 4);
    std::memcpy(&twice, b + 2, 4);
    Step s;
    if (!read(single, &s.single, sizeof(s.single)) || !read(twice, &s.twice, sizeof(s.twice)))
        return false;
    const auto length = [](double v) { return std::isfinite(v) && v >= 1.0 / 200.0 - 1e-6 && v <= 1.0; };
    if (!length(s.single) || !length(s.twice))
        return false;
    s.agree = std::fabs(s.single - s.twice) < 1e-4;
    out = s;
    return true;
}

}  // namespace vustep
