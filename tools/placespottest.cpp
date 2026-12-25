// Where a gadget set down by hand stands when the hand's own place hasn't the room the game asks for (src/placespot.h, #97).
// Each check prints PASS or FAIL; the exit code is the number failed.
//   1  the spot in the world: along the soldier's own left and forward, whichever way it faces
//   2  a wall ahead: the nearest free place is back from it, no further than it must be, within 50 cm of the hand
//   3  a kerb to the left: the place moves right
//   4  no room within 50 cm: none
//   4b a place with less than 6 cm to spare past it is passed over
//   5  a hand ahead of the feet never sends it behind them
//   6  the game's code the hook reads: the check's and the box test's first bytes, as copied here, and the box reader's the notes name (build\vu_mem.exe; SKIP without it)
// Usage: placespottest [vu_mem.exe]
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <vector>

#include "../src/placespot.h"

int main(int argc, char** argv) {
    using placespot::Spot;
    int failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
        failed += !ok;
    };
    auto off = [](const Spot& a, const Spot& b) { return std::hypot(a.left - b.left, a.ahead - b.ahead); };
    // Facing +x: its left is -z (left = up x forward).
    const float soldier[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 10, 5, 20, 1};
    float w[3];
    placespot::World(soldier, {0.3f, 0.6f}, w);
    check(std::fabs(w[0] - 10.6f) < 1e-4f && std::fabs(w[1] - 5.0f) < 1e-4f && std::fabs(w[2] - 19.7f) < 1e-4f, "1 the spot in the world, on the soldier's axes");
    const Spot hand{-0.3f, 0.6f};
    Spot at;
    bool found = placespot::Nearest(hand, [](const Spot& s) { return s.ahead + 0.35f < 0.80f; }, at);
    check(found && at.ahead < 0.45f && off(at, hand) <= 0.25f + 1e-4f, "2 a wall 80 cm ahead: back from it by the second ring at most");
    found = placespot::Nearest(hand, [](const Spot& s) { return s.left + 0.35f < 0.0f; }, at);
    check(found && at.left < -0.35f && off(at, hand) <= 0.125f + 1e-4f, "3 a kerb on the left: moved right by one ring");
    int asked = 0;
    found = placespot::Nearest(hand, [&](const Spot& s) { ++asked; return off(s, hand) > 0.51f; }, at);
    check(!found && asked > 0 && asked <= 48, "4 no room within 50 cm: none, in 48 tries at most");
    // Room only in a gap 4 cm wide on the way, and beyond 30 cm: the gap is passed over.
    found = placespot::Nearest(hand, [&](const Spot& s) { const float d = off(s, hand); return (d > 0.10f && d < 0.14f) || d > 0.30f; }, at);
    check(found && off(at, hand) > 0.30f, "4b a place on the very edge isn't taken: 6 cm to spare past it");
    bool behind = false;
    placespot::Nearest({0.0f, 0.1f}, [&](const Spot& s) { behind |= s.ahead < 0.0f; return false; }, at);
    check(!behind, "5 never behind the feet");
    std::ifstream f(argc > 1 ? argv[1] : "build\\vu_mem.exe", std::ios::binary);
    if (!f) {
        std::printf("SKIP  6 the game's code: no build\\vu_mem.exe\n");
    } else {
        const std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto is = [&](uint32_t va, std::vector<uint8_t> b) { return d.size() > va - 0x400000 + b.size() && !std::memcmp(d.data() + (va - 0x400000), b.data(), b.size()); };
        check(is(0x704C10, {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x81, 0xEC, 0xF4, 0x01, 0x00, 0x00}) && is(0x5C6C20, {0x83, 0xEC, 0x08, 0x8B, 0x4C, 0x24, 0x0C}) &&
                  is(0x589D40, {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x28}) && is(0x7055C5, {0xC2, 0x18, 0x00}),
              "6 the check, the box test, the box reader where the hook has them, the check's ret 18h");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
