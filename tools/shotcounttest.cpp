// shotcounttest: the rounds counted for the drawn kick and the firing buzz (src/shotcount.h, issue #34): from one frame's loaded count to the
// next, and the client Lua's told count standing for the slot in hand alone (together mode).

#include <cstdio>

#include "../src/shotcount.h"

namespace {

int g_failures = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
    if (!ok)
        ++g_failures;
}

}  // namespace

int main() {
    // Fired between two frames.
    Check(shotcount::Fired(200, 199) == 1, "s1 one round between two frames: 1");
    Check(shotcount::Fired(200, 197) == 3, "s2 three rounds between two frames (a fast gun, a slow frame): 3");
    Check(shotcount::Fired(30, 26) == 0, "s3 four gone between two frames: a magazine out and in, not shots");
    Check(shotcount::Fired(199, 199) == 0, "s4 no change: none");
    Check(shotcount::Fired(5, 30) == 0, "s5 the count up (a magazine in): none");
    Check(shotcount::Fired(-1, 199) == 0 && shotcount::Fired(200, -1) == 0, "s6 a count not known either side: none");
    Check(shotcount::Fired(1, 0) == 1, "s7 the last round: 1");
    // The bench's measured run (2026-12-03, the M249, the client's count as told): 200, 199, 198, then 197, 196 after a pause; four rounds.
    {
        const int told[] = {200, 199, 198, 198, 198, 197, 196, 196};
        int rounds = 0;
        for (int i = 1; i < static_cast<int>(sizeof(told) / sizeof(told[0])); ++i)
            rounds += shotcount::Fired(told[i - 1], told[i]);
        Check(rounds == 4, "s8 the bench's measured counts (200 to 196 in two bursts): 4 rounds");
    }
    // The told count stands for the slot in hand alone.
    {
        int out = 7;
        Check(shotcount::ToldRounds(true, 0, 0, 199, out) && out == 199, "s9 slot 0 in hand, its count told: 199");
        out = 7;
        Check(!shotcount::ToldRounds(true, 1, 0, 9, out) && out == 7, "s10 the pistol in hand (slot 1): slot 0's count not known, out untouched");
        Check(!shotcount::ToldRounds(false, 0, 0, 199, out) && out == 7, "s11 nothing told yet: none");
        Check(!shotcount::ToldRounds(true, 0, 0, -1, out) && out == 7, "s12 no gun's count told ('none'): none");
        Check(!shotcount::ToldRounds(true, -1, -1, 5, out) && out == 7, "s13 no slot in hand (no soldier) asked as -1: none");
    }
    // A magazine out by hand on a server: 72 frames a second, the server's answer 0.15 s later.
    {
        constexpr double kFrame = 1.0 / 72.0;
        struct Run {
            shotcount::HandOut out;
            double now = 100.0;
            unsigned outs = 5;
            int last = -1, rounds = 0;
            void For(double seconds, int loaded) {
                for (double t = 0.0; t < seconds; t += kFrame, now += kFrame)
                    rounds += out.Step(now, outs, last, loaded), last = loaded;
            }
        };
        bool none = true, chambered = true, shotToo = true, open = true;
        for (int left = 2; left <= 4; ++left) {
            Run r;
            r.For(0.5, left + 1);
            r.For(0.1, left);  // (a shot, then the magazine out at once)
            ++r.outs;
            r.For(0.15, left);
            r.For(0.1, 1);
            none = none && r.rounds == 1;
            r.For(0.2, 0);
            chambered = chambered && r.rounds == 2;
            Run s;
            s.For(0.5, left + 2);
            ++s.outs;
            s.For(0.05, left + 2);
            s.For(0.1, left + 1);  // (a shot that was still on its way)
            s.For(0.1, 1);
            shotToo = shotToo && s.rounds == 1;
            Run o;
            o.For(0.5, left);
            ++o.outs;
            o.For(0.15, left);
            o.For(0.5, 0);
            open = open && o.rounds == 0;
        }
        Check(none, "s14 a magazine out by hand with 2 to 4 left: its drop to the chambered round is no shot");
        Check(chambered, "s15 ... and the chambered round fired right after is one");
        Check(shotToo, "s16 a shot between the hand and the server's answer still counts");
        Check(open, "s17 an open bolt's box out, to 0: no shot");
        Run r;
        r.For(0.5, 1);
        ++r.outs;
        r.For(0.2, 1);
        r.For(0.2, 0);
        Check(r.rounds == 1, "s18 only the chambered round in the gun, the magazine out, fired: a shot");
        Run late;
        late.For(0.5, 3);
        ++late.outs;
        late.For(1.5, 3);  // (the server never answered)
        late.For(0.1, 2), late.For(0.1, 1), late.For(0.1, 0);
        Check(late.rounds == 3, "s19 no answer within a second: later shots all count");
        Run first;
        first.For(0.1, 2);
        first.For(0.1, 1);
        Check(first.rounds == 1, "s20 magazines taken out before this was first asked: nothing waits for them");
    }
    std::printf("%d of %d checks failed\n", g_failures, g_checks);
    return g_failures ? 1 : 0;
}
