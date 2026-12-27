// src/seatswitch.h's rule, with no game: a made-up vehicle whose server answers after a while.
#include <cstdio>
#include <vector>

#include "../src/seatswitch.h"

using namespace seatswitch;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += ok ? 0 : 1;
}

// free: whether each seat can be taken; the answer takes a while.
struct Vehicle {
    std::vector<bool> free;
    int seat = 0;
    uint64_t now = 1000, due = 0, slow = 300;
    int want = -1, asks = 0;
    State state;
    bool moved = false, gaveUp = false;
    void Frame(bool tap) {
        const Out o = Step(state, tap, seat, now);
        if (o.seat >= 0) {
            ++asks;
            if (o.seat < static_cast<int>(free.size()) && free[o.seat])
                want = o.seat, due = now + slow;
        }
        moved = moved || o.moved, gaveUp = gaveUp || o.gaveUp;
        now += 14;
        if (want >= 0 && now >= due)
            seat = want, want = -1;
    }
    void Tap() {
        moved = gaveUp = false, asks = 0;
        Frame(true);
        for (int i = 0; i < 400; ++i)
            Frame(false);
    }
};
}  // namespace

int main() {
    Vehicle jeep{{true, true, true}};
    jeep.Tap();
    Check(jeep.seat == 1 && jeep.moved && jeep.asks == 1, "1 one tap: from the wheel to the gun, one key");
    jeep.Tap();
    Check(jeep.seat == 2 && jeep.asks == 1, "2 the next: the passenger's");
    jeep.Tap();
    Check(jeep.seat == 0 && jeep.moved && jeep.asks == 3, "3 the last seat: two it hasn't, then the wheel");
    jeep.free[1] = false;
    jeep.Tap();
    Check(jeep.seat == 2 && jeep.asks == 2, "4 the gun taken: skipped");
    jeep.free[0] = false;
    jeep.Tap();
    Check(jeep.seat == 2 && jeep.gaveUp && !jeep.moved && jeep.asks == 7, "5 every seat taken: he stays, each asked for once");
    Vehicle foot{{true, true}};
    foot.seat = -1;
    foot.Tap();
    Check(foot.asks == 0 && !foot.gaveUp, "6 on foot: nothing");
    Vehicle out{{true, false, false, true}};
    out.Frame(true);
    out.seat = -1;
    for (int i = 0; i < 100; ++i)
        out.Frame(false);
    Check(out.asks == 1 && !out.moved, "7 got out meanwhile: no more keys");
    Vehicle twice{{true, false, true}};
    twice.Frame(true);
    for (int i = 0; i < 100; ++i)
        twice.Frame(i % 5 == 0 && i < 20);
    Check(twice.seat == 2, "8 tapped again and again while it looks: one wish");
    Vehicle far{{true, true, true}};
    far.slow = 550;
    far.Tap();
    Check(far.seat == 1 && far.asks == 1, "10 a slow server: one tap is still one seat");
    Vehicle away{{true, false, true}};
    away.Frame(true);
    away.now += 5000;
    away.asks = 0;
    for (int i = 0; i < 100; ++i)
        away.Frame(false);
    Check(away.asks == 0 && away.seat == 0, "11 the window away for a while in the middle: no key without a new tap");
    bool once = true;
    for (int from = 0; from < kSeats; ++from) {
        int seen = 0;
        for (int n = 1; n < kSeats; ++n)
            seen |= 1 << Nth(from, n);
        once = once && seen == (0xFF & ~(1 << from));
    }
    Check(once, "9 from any seat every other one is tried, once");
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
