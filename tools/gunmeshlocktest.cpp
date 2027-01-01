// A gun's meshes looked up by one thread at a time (src/gunmeshlock.h, #137). Each check prints PASS or FAIL; the exit code is the number failed.
//   1  two threads at the game's own steps without the lock: one reads back an emptied slot (the crash at vu.exe+133C137), or both tell the renderer
//   2  the same under the lock: never an empty slot, the renderer told once a gun, every gun's slot filled
//   3  a second thread that comes meanwhile is counted, and a lone one never is
//   4  the filling called from inside itself on one thread doesn't stand still
//   5  the log: the first at once, then a line every 10 s at most, with how many since
//   6  the game's code (build\vu_mem.exe; SKIP without it): the filling's start as the hook has it, its two "filled already?" checks, and the lookup's emptying
// Usage: gunmeshlocktest [vu_mem.exe]
#include <condition_variable>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <functional>
#include <iterator>
#include <thread>
#include <vector>

#include "../src/gunmeshlock.h"

namespace {

// The game's slot, and its filling with a stop where the crash has one: after the slot is filled and before it's read back.
struct Gun {
    std::atomic<int> slot{0};
    std::atomic<int> told{0}, nulls{0};
};

// Lets both threads come to the same point; gives up after a while, as the second never comes there under the lock.
struct Meet {
    std::mutex m;
    std::condition_variable cv;
    int come = 0;
    void Wait(int of, int ms) {
        std::unique_lock<std::mutex> l(m);
        if (++come >= of)
            cv.notify_all();
        else
            cv.wait_for(l, std::chrono::milliseconds(ms), [&] { return come >= of; });
    }
};

struct Steps {
    Meet empty;     // both have seen the slot empty
    Meet emptied;   // the first has filled it, the second has emptied it again
    std::atomic<int> order{0};
};

void Fill(Gun& g, Steps& s, int ms) {
    if (g.slot.load())  // 0x01034C44: filled already, passed over
        return;
    s.empty.Wait(2, ms);
    if (s.order.fetch_add(1) == 0) {
        g.slot = 7;  // 0x004CA250
        s.emptied.Wait(2, ms);
    } else {
        while (!g.slot.load())
            std::this_thread::yield();
        g.slot = 0;  // 0x004CA224: filled meanwhile, so emptied first
        s.emptied.Wait(2, ms);
        std::this_thread::sleep_for(std::chrono::milliseconds(5));
        g.slot = 7;
    }
    if (!g.slot.load())  // 0x01034C92, handed on at 0x01034CA8
        ++g.nulls;
    ++g.told;
}

}  // namespace

int main(int argc, char** argv) {
    int failed = 0;
    auto check = [&](bool ok, const char* what) {
        std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
        failed += !ok;
    };
    {
        Gun g;
        Steps s;
        std::thread a([&] { Fill(g, s, 2000); }), b([&] { Fill(g, s, 2000); });
        a.join(), b.join();
        check(g.nulls == 1 && g.told == 2, "1 without the lock: one thread reads back an emptied slot, and the renderer is told twice");
    }
    {
        gunmeshlock::Turn turn;
        bool ok = true;
        for (int i = 0; i < 50; ++i) {
            Gun g;
            Steps s;
            auto run = [&] { gunmeshlock::OneAtATime(turn, [&] { Fill(g, s, 2); }); };
            std::thread a(run), b(run);
            a.join(), b.join();
            ok &= g.nulls == 0 && g.told == 1 && g.slot == 7;
        }
        check(ok, "2 under the lock: 50 guns, never an empty slot, the renderer told once of each");
    }
    {
        gunmeshlock::Turn turn;
        gunmeshlock::OneAtATime(turn, [] {});
        const bool alone = turn.waited == 0;
        std::atomic<bool> in{false};
        bool after = false;
        std::thread a([&] {
            gunmeshlock::OneAtATime(turn, [&] {
                in = true;
                while (!turn.waited.load())
                    std::this_thread::yield();
            });
        });
        while (!in)
            std::this_thread::yield();
        gunmeshlock::OneAtATime(turn, [&] { after = true; });
        a.join();
        check(alone && after && turn.waited == 1, "3 a second thread that comes meanwhile is counted once and has its turn after; a lone one isn't counted");
    }
    {
        gunmeshlock::Turn turn;
        int n = 0;
        gunmeshlock::OneAtATime(turn, [&] { gunmeshlock::OneAtATime(turn, [&] { ++n; }); });
        check(n == 1 && turn.waited == 0, "4 called from inside itself: no standstill");
    }
    {
        gunmeshlock::Said s;
        check(gunmeshlock::Due(s, 0, 500) == 0 && gunmeshlock::Due(s, 1, 1000) == 1 && gunmeshlock::Due(s, 4, 5000) == 0 && gunmeshlock::Due(s, 6, 11000) == 5 &&
                  gunmeshlock::Due(s, 6, 90000) == 0,
              "5 the log: the first at once, then every 10 s at most, with how many since");
    }
    std::ifstream f(argc > 1 ? argv[1] : "build\\vu_mem.exe", std::ios::binary);
    if (!f) {
        std::printf("SKIP  6 the game's code: no build\\vu_mem.exe\n");
    } else {
        const std::vector<char> d((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        auto is = [&](uint32_t va, const uint8_t* b, size_t n) { return d.size() > va - 0x400000 + n && !std::memcmp(d.data() + (va - 0x400000), b, n); };
        const uint8_t plain[] = {0x83, 0x7C, 0x07, 0x1C, 0x00, 0x75}, zoom[] = {0x83, 0x7C, 0x0F, 0x24, 0x00, 0x75};
        const uint8_t empties[] = {0x83, 0x7E, 0x04, 0x00, 0x8B, 0x40, 0x08, 0x74, 0x0D, 0xC7, 0x06, 0x00, 0x00, 0x00, 0x00, 0xC7, 0x46, 0x04, 0x00, 0x00, 0x00, 0x00};
        check(is(gunmeshlock::kFillAt, gunmeshlock::kFillStart, sizeof(gunmeshlock::kFillStart)) && is(0x01034BCA, plain, sizeof(plain)) &&
                  is(0x01034C44, zoom, sizeof(zoom)) && is(0x004CA21B, empties, sizeof(empties)),
              "6 the filling's start, its two checks for a filled slot and the lookup's emptying, as read");
    }
    std::printf("%d failed\n", failed);
    return failed;
}
