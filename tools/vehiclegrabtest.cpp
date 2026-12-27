// Getting into a vehicle by taking hold of it (src/vehiclegrab.h, #165), without the game. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  an open hand at the vehicle buzzes once; closed there and kept closed it holds the interact from 0.3 s on, once, and lets go as it opens or we sit
//   2  a fist closed before it got there, one half a metre short, an untracked one and a hand with something in it never do
//   3  a fist that turns out to be for the gun's front, a magazine or a grenade (not empty within 0.3 s) never does, nor a short click
//   4  the Lua's word flickering between its tellings doesn't break a hold; a hold ends by itself, and the fist must open before another
// Usage: vehiclegrabtest
#include <cstdio>

#include "../src/vehiclegrab.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* name, const char* what) {
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", name, what);
    if (!ok)
        ++g_failed;
}
struct Run {
    vehiclegrab::State s;
    vehiclegrab::In in;
    int buzzes = 0, takes = 0, held = 0, firstHeld = -1;
    Run() {
        in.vehicle = true, in.now = 1000;
        in.hand[0].tracked = in.hand[0].empty = in.hand[0].at = true;
        in.hand[1].tracked = true;  // (the right holds the gun, by the vehicle too)
        in.hand[1].at = true, in.hand[1].squeeze = 1.0f;
    }
    void For(int ms, float squeeze) {
        in.hand[0].squeeze = squeeze;
        for (int t = 0; t < ms; t += 10) {
            const vehiclegrab::Out o = vehiclegrab::Step(s, in);
            buzzes += o.buzz >= 0, takes += o.took >= 0, held += o.hold;
            if (o.hold && firstHeld < 0)
                firstHeld = static_cast<int>(in.now) - 1000;
            in.now += 10;
        }
    }
};
}  // namespace

int main() {
    {
        Run r;
        r.For(500, 0.0f);
        r.For(500, 1.0f);
        const bool held = r.s.holding == 0 && r.firstHeld >= 800 && r.firstHeld <= 820;
        r.For(20, 0.0f);
        Check(held && r.buzzes == 1 && r.takes == 1 && r.s.holding < 0, "1a", "one buzz, held from 0.3 s after the fist closed, let go as it opens");
        Run q;
        q.For(200, 0.0f), q.For(400, 1.0f);
        q.in.vehicle = false;  // (seated)
        q.For(10, 1.0f);
        const int at = q.held;
        q.in.vehicle = true;
        q.For(1000, 1.0f);
        Check(at > 0 && q.held == at, "1b", "let go as we sit; the fist still closed takes nothing after");
    }
    {
        Run r;
        r.in.hand[0].at = false;
        r.For(300, 1.0f);
        r.in.hand[0].at = true;
        r.For(1000, 1.0f);
        Check(r.held == 0, "2a", "a fist closed before it got there takes nothing");
        Run q;
        q.in.hand[0].at = false;
        q.For(200, 0.0f), q.For(1000, 1.0f);
        Check(q.held == 0 && q.buzzes == 0, "2b", "a hand not at the vehicle: nothing, no buzz");
        Run u;
        u.in.hand[0].tracked = false;
        u.For(200, 0.0f), u.For(1000, 1.0f);
        Run e;
        e.in.hand[0].empty = false;
        e.For(200, 0.0f), e.For(1000, 1.0f);
        Check(u.held == 0 && e.held == 0, "2c", "an unseen hand, and one with something in it: nothing");
    }
    {
        Run r;
        r.For(200, 0.0f), r.For(100, 1.0f);
        r.in.hand[0].empty = false;  // (it was for the gun's front)
        r.For(1000, 1.0f);
        r.in.hand[0].empty = true;
        r.For(1000, 1.0f);
        Check(r.held == 0, "3a", "a fist that took something else within 0.3 s never gets us in, nor after it dropped it still closed");
        Run q;
        q.For(200, 0.0f), q.For(200, 1.0f), q.For(500, 0.0f);
        Check(q.held == 0, "3b", "a click of 0.2 s: nothing");
    }
    {
        Run r;
        r.For(200, 0.0f);
        r.For(50, 1.0f);
        r.in.hand[0].at = false;
        r.For(100, 1.0f);
        r.in.hand[0].at = true;
        r.For(300, 1.0f);
        const bool held = r.takes == 1 && r.s.holding == 0;
        r.For(4000, 1.0f);
        const bool ended = r.s.holding < 0 && r.takes == 1;
        r.For(100, 0.0f), r.For(400, 1.0f);
        Check(held && ended && r.takes == 2, "4", "a flicker doesn't break it; a hold ends after 1.5 s, and only a fresh fist takes again");
    }
    std::printf("%d checks failed\n", g_failed);
    return g_failed;
}
