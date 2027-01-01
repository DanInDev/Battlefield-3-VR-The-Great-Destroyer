// The physics' step length as VU gives it to the game (src/vustep.h, #154). Each check prints PASS or FAIL; the exit code is the number failed.
//   1  both words found through the two instructions, and agreeing
//   2  the two at odds: told so
//   3  other code there, an address that can't be read, a word that's no step's length: nothing
//   4  the two instructions as read in VU's client, their words outside the game's image (build\vu_mem.exe; SKIP without it)
// Usage: vusteptest [vu_mem.exe]
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <vector>

#include "../src/vustep.h"

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
        failed += !ok;
    };
    std::map<uint32_t, std::vector<uint8_t>> memory;
    auto put = [&](uint32_t at, const void* data, size_t size) {
        const uint8_t* p = static_cast<const uint8_t*>(data);
        memory[at] = std::vector<uint8_t>(p, p + size);
    };
    auto read = [&](uint32_t at, void* out, size_t size) {
        const auto found = memory.find(at);
        if (found == memory.end() || found->second.size() < size)
            return false;
        std::memcpy(out, found->second.data(), size);
        return true;
    };
    auto game = [&](float single, double twice) {
        memory.clear();
        const uint8_t a[] = {0xD9, 0x05, 0x44, 0xEE, 0xF7, 0x60}, b[] = {0xDC, 0x35, 0x48, 0xEE, 0xF7, 0x60};
        put(vustep::kFloatRead, a, sizeof(a)), put(vustep::kDoubleRead, b, sizeof(b));
        put(0x60F7EE44, &single, sizeof(single)), put(0x60F7EE48, &twice, sizeof(twice));
    };
    vustep::Step s;
    game(1.0f / 30.0f, 1.0 / 30.0);
    check(vustep::Take(read, s) && s.agree && std::fabs(s.single - 1.0f / 30.0f) < 1e-7f, "1 a server's 30 steps a second: both words, agreeing");
    game(1.0f / 30.0f, 1.0 / 120.0);
    check(vustep::Take(read, s) && !s.agree, "2 the two at odds: told");
    int taken = 0;
    for (const float bad : {0.0f, -0.1f, 1e9f, std::nanf("")}) {
        game(bad, 1.0 / 30.0);
        taken += vustep::Take(read, s);
    }
    game(1.0f / 30.0f, 1.0 / 30.0);
    memory[vustep::kFloatRead][0] = 0xE9;
    taken += vustep::Take(read, s);
    game(1.0f / 30.0f, 1.0 / 30.0);
    memory.erase(0x60F7EE48);
    taken += vustep::Take(read, s);
    check(taken == 0, "3 no step's length, other code, nothing to read: nothing taken");
    std::ifstream f(argc > 1 ? argv[1] : "build\\vu_mem.exe", std::ios::binary);
    if (!f) {
        std::printf("SKIP  4 the game's code: no build\\vu_mem.exe\n");
    } else {
        const std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto word = [&](uint32_t at, const uint8_t op[2]) {
            uint32_t to = 0;
            if (d.size() < at - 0x400000 + 6 || std::memcmp(d.data() + (at - 0x400000), op, 2))
                return to;
            std::memcpy(&to, d.data() + (at - 0x400000 + 2), 4);
            return to;
        };
        const uint32_t single = word(vustep::kFloatRead, vustep::kFloatOp), twice = word(vustep::kDoubleRead, vustep::kDoubleOp);
        check(single > 0x400000 + d.size() && twice == single + 4, "4 the two instructions in VU's client: side by side, outside the game's own image");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
