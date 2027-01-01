// What the game has gathered of enemy fire on the player's soldier, read for the log (src/suppresslog.h, #126). Each check prints PASS or FAIL; the exit code is
// the number failed.
//   1  the whole walk: the share gathered, its seconds, the two marks, past the mark or not
//   2  any link not as read (another soldier's component, another table, a count past its most, marks that are no shares, nothing to read): nothing
//   3  the line: one every ten seconds while fire comes near, none while none does; a near miss counted once; seconds suppressed
//   4  the code it was read from, in VU's client (build\vu_mem.exe; SKIP without it)
// Usage: suppresslogtest [vu_mem.exe]
#include <cstdio>
#include <fstream>
#include <iterator>
#include <map>
#include <string>
#include <vector>

#include "../src/suppresslog.h"

int main(int argc, char** argv) {
    using namespace suppresslog;
    int failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
        failed += !ok;
    };
    std::map<uint32_t, std::vector<uint8_t>> memory;
    auto put = [&](uint32_t at, auto value) {
        const uint8_t* p = reinterpret_cast<const uint8_t*>(&value);
        memory[at] = std::vector<uint8_t>(p, p + sizeof(value));
    };
    auto read = [&](uint32_t at, void* out, size_t size) {
        const auto found = memory.find(at);
        if (found == memory.end() || found->second.size() < size)
            return false;
        std::memcpy(out, found->second.data(), size);
        return true;
    };
    constexpr uint32_t soldier = 0x10000000, component = 0x20000000, asked = 0x30000000, part = 0x40000018, data = 0x50000000;
    auto game = [&](uint32_t count, float since, uint8_t on) {
        memory.clear();
        put(soldier + 0x35C, component), put(component + 0xB8, soldier), put(component + 0xDC, asked), put(asked + 0x38, part);
        put(part, uint32_t{0x020AED34}), put(part + 4, data), put(part + 8, count), put(part + 0xC, since), put(part + 0x10, on);
        put(data + 0x60, 0.4f), put(data + 0x64, 0.3f);
    };
    Live l;
    game(32768, 0.25f, 1);
    check(Take(read, soldier, l) && std::fabs(l.gathered - 0.5f) < 1e-4f && l.since == 0.25f && l.high == 0.4f && l.low == 0.3f && l.on, "1 half gathered, past the mark");
    game(0, 9.0f, 0);
    check(Take(read, soldier, l) && l.gathered == 0.0f && !l.on, "1 nothing gathered");
    int taken = 0;
    auto bad = [&](auto&& spoil) {
        game(32768, 0.25f, 1);
        spoil();
        taken += Take(read, soldier, l);
    };
    bad([&] { put(component + 0xB8, soldier + 4); });
    bad([&] { put(part, uint32_t{0x020B4AF0}); });  // (the server's own)
    bad([&] { put(part + 8, uint32_t{65536}); });
    bad([&] { put(part + 0x10, uint8_t{7}); });
    bad([&] { put(part + 0xC, std::nanf("")); });
    bad([&] { put(data + 0x60, 40.0f); });
    bad([&] { memory.erase(asked + 0x38); });
    bad([&] { memory.erase(data + 0x64); });
    taken += Take(read, 0, l);
    check(taken == 0, "2 any link not as read: nothing taken");

    Tally t;
    char words[256] = {};
    int lines = 0;
    uint64_t now = 1000;
    auto run = [&](float seconds, float gathered, float every, bool on) {  // (60 frames a second; a near miss each 'every' seconds, 0 none)
        float since = every > 0.0f ? 0.0f : 20.0f;
        for (int i = 0; i < static_cast<int>(seconds * 60.0f); ++i, now += 16, since += 0.016f) {
            if (every > 0.0f && since >= every)
                since = 0.0f;
            lines += Step(t, {gathered, since, 0.4f, 0.3f, on}, now, words, sizeof(words));
        }
    };
    run(60.0f, 0.0f, 0.0f, false);
    check(lines == 0, "3 a minute with no fire near: no line");
    run(11.0f, 0.2f, 1.0f, false);
    check(lines == 1 && std::string(words).find("20% gathered") != std::string::npos && std::string(words).find("never past it") != std::string::npos,
          "3 fire near, under the mark: one line that says so");
    std::printf("      %s\n", words);
    int came = 0;
    std::sscanf(words, "near misses came %d times", &came);
    check(came >= 9 && came <= 11, "3 a near miss a second: each counted once");
    t = Tally{}, lines = 0;
    run(11.0f, 0.6f, 0.5f, true);
    check(lines == 1 && std::string(words).find("never") == std::string::npos && std::string(words).find("40.0%, till 30.0%") != std::string::npos, "3 past the mark: the seconds suppressed");
    std::printf("      %s\n", words);
    t = Tally{}, lines = 0;
    run(10.1f, 0.6f, 0.5f, true);
    run(3.0f, 0.5f, 0.0f, true);
    run(12.0f, 0.0f, 0.0f, false);
    float suppressed = 0.0f;
    if (const char* at = std::strstr(words, "%: "))
        std::sscanf(at, "%%: %f s", &suppressed);
    std::printf("      %s\n", words);
    check(lines == 2 && suppressed > 2.5f && suppressed < 3.5f, "3 still suppressed after a line with no more fire: those seconds in the next line");
    lines = 0;
    run(60.0f, 0.0f, 0.0f, false);
    check(lines <= 1, "3 the fire over: at most the line still owed");

    std::ifstream f(argc > 1 ? argv[1] : "build\\vu_mem.exe", std::ios::binary);
    if (!f) {
        std::printf("SKIP  4 the game's code: no build\\vu_mem.exe\n");
    } else {
        const std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto same = [&](uint32_t at, std::initializer_list<int> bytes) {
            size_t i = at - 0x400000;
            if (d.size() < i + bytes.size())
                return false;
            for (const int b : bytes)
                if (static_cast<uint8_t>(d[i++]) != b)
                    return false;
            return true;
        };
        check(same(0x01045FE0, {0x8B, 0x81, 0xDC, 0, 0, 0, 0xC3}), "4 what the guns ask: the component's +0xDC");
        check(same(0x007B026F, {0x8D, 0x77, 0x18}) && same(0x007B0277, {0x89, 0x70, 0x38}), "4 the suppression's part (+0x18) put at its +0x38");
        check(same(kPartTable, {0x80, 0x79, 0x7A, 0}) && same(kPartEntry, {0x6A, 0, 0x83, 0xC1, 4}), "4 the part's table and its one entry, the count behind +4");
        check(same(0x006F8695, {0x80, 0x79, 0x0C, 0}) && same(0x006F86A1, {0xF3, 0x0F, 0x10, 0x60, 0x64}), "4 nothing for the guns till the byte is set; the low mark at +0x64");
        check(same(0x007A791F, {0x89, 0x46, 0x10}), "4 the count as the server sends it");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
