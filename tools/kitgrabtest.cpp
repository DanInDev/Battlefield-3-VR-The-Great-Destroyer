// A dropped kit taken by the hand on a server (src/kitgrab.h, #23), without the game. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  an open hand reaching the kit buzzes once; its grip closing there holds the interact, opening lets go
//   2  a fist closed before it got there never takes it (walking over a kit with a closed hand), nor a hand that holds something, nor an untracked one
//   3  the hold ends at kMaxHoldMs, or when the kit is gone; after a take the grip must open before a new one
//   4  a hand at the edge: no buzz over and over (the leave distance wider than the reach); the other hand can't take while one holds
// Usage: kitgrabtest
#include <cstdio>

#include "../src/kitgrab.h"

namespace {
int g_failed = 0;
void Check(bool ok, const char* name, const char* what) {
    std::printf("%s %s %s\n", ok ? "PASS" : "FAIL", name, what);
    if (!ok)
        ++g_failed;
}

kitgrab::In Frame(unsigned long long now, float leftX, float leftSqueeze, bool kit = true) {
    kitgrab::In in;
    in.kit = kit;
    in.kitAt[0] = 0.0f, in.kitAt[1] = 0.0f, in.kitAt[2] = -0.5f;
    in.now = now;
    in.hand[0].tracked = true, in.hand[0].empty = true;
    in.hand[0].at[0] = leftX, in.hand[0].at[1] = 0.0f, in.hand[0].at[2] = -0.5f;
    in.hand[0].squeeze = leftSqueeze;
    in.hand[1].tracked = true, in.hand[1].empty = false;  // (the right holds the gun)
    in.hand[1].at[0] = 0.0f, in.hand[1].at[2] = -0.5f, in.hand[1].squeeze = 1.0f;
    return in;
}
}  // namespace

int main() {
    {
        kitgrab::State s;
        const kitgrab::Out far = kitgrab::Step(s, Frame(0, 1.0f, 0.0f));
        const kitgrab::Out over = kitgrab::Step(s, Frame(10, 0.2f, 0.0f));
        const kitgrab::Out still = kitgrab::Step(s, Frame(20, 0.1f, 0.2f));
        const kitgrab::Out closed = kitgrab::Step(s, Frame(30, 0.1f, 0.9f));
        const kitgrab::Out kept = kitgrab::Step(s, Frame(800, 0.1f, 0.8f));
        const kitgrab::Out opened = kitgrab::Step(s, Frame(900, 0.1f, 0.1f));
        char what[200];
        std::snprintf(what, sizeof(what), "far: hold %d buzz %d; over: buzz %d; closed: took %d hold %d; kept %d; opened: let go %d hold %d", far.hold, far.buzz,
                      over.buzz, closed.took, closed.hold, kept.hold, opened.letGo, opened.hold);
        Check(!far.hold && far.buzz < 0 && over.buzz == 0 && !over.hold && still.buzz < 0 && !still.hold && closed.took == 0 && closed.hold && kept.hold &&
                  opened.letGo == 0 && !opened.hold,
              "1", what);
    }
    {
        kitgrab::State s;
        kitgrab::Step(s, Frame(0, 1.0f, 0.9f));
        const kitgrab::Out fist = kitgrab::Step(s, Frame(10, 0.1f, 0.9f));
        const kitgrab::Out fist2 = kitgrab::Step(s, Frame(500, 0.1f, 1.0f));
        kitgrab::State h;
        kitgrab::In busy = Frame(0, 0.1f, 0.0f);
        busy.hand[0].empty = false;
        kitgrab::Step(h, busy);
        busy.now = 10, busy.hand[0].squeeze = 1.0f;
        const kitgrab::Out busyOut = kitgrab::Step(h, busy);
        kitgrab::State u;
        kitgrab::In lost = Frame(0, 0.1f, 0.0f);
        lost.hand[0].tracked = false;
        kitgrab::Step(u, lost);
        lost.now = 10, lost.hand[0].squeeze = 1.0f;
        const kitgrab::Out lostOut = kitgrab::Step(u, lost);
        // The right hand (holding the gun) at the kit with its fist closed: never.
        char what[200];
        std::snprintf(what, sizeof(what), "a fist come over: hold %d, %d; a busy hand %d (buzz %d); an untracked one %d (buzz %d)", fist.hold, fist2.hold,
                      busyOut.hold, busyOut.buzz, lostOut.hold, lostOut.buzz);
        Check(!fist.hold && !fist2.hold && fist.buzz == 0 && !busyOut.hold && busyOut.buzz < 0 && !lostOut.hold && lostOut.buzz < 0, "2", what);
    }
    {
        kitgrab::State s;
        kitgrab::Step(s, Frame(0, 0.1f, 0.0f));
        kitgrab::Step(s, Frame(10, 0.1f, 1.0f));
        const kitgrab::Out before = kitgrab::Step(s, Frame(10 + kitgrab::kMaxHoldMs - 1, 0.1f, 1.0f));
        const kitgrab::Out timedOut = kitgrab::Step(s, Frame(10 + kitgrab::kMaxHoldMs, 0.1f, 1.0f));
        const kitgrab::Out stillFist = kitgrab::Step(s, Frame(4000, 0.1f, 1.0f));
        kitgrab::Step(s, Frame(4100, 0.1f, 0.1f));
        const kitgrab::Out again = kitgrab::Step(s, Frame(4200, 0.1f, 1.0f));
        const kitgrab::Out gone = kitgrab::Step(s, Frame(4300, 0.1f, 1.0f, false));
        char what[200];
        std::snprintf(what, sizeof(what), "held till %u ms %d, then %d (let go %d); the fist kept %d; opened and closed again %d (took %d); the kit gone: %d (let go %d)",
                      kitgrab::kMaxHoldMs, before.hold, timedOut.hold, timedOut.letGo, stillFist.hold, again.hold, again.took, gone.hold, gone.letGo);
        Check(before.hold && !timedOut.hold && timedOut.letGo == 0 && !stillFist.hold && again.hold && again.took == 0 && !gone.hold && gone.letGo == 0, "3", what);
    }
    {
        kitgrab::State s;
        int buzzes = 0;
        const float xs[] = {0.29f, 0.33f, 0.29f, 0.35f, 0.30f, 0.37f, 0.29f};
        unsigned long long t = 0;
        for (const float x : xs)
            buzzes += kitgrab::Step(s, Frame(t += 10, x, 0.0f)).buzz == 0;
        // Both hands empty and over it: the left takes, the right's fist while it holds takes nothing.
        kitgrab::State b;
        kitgrab::In two = Frame(0, 0.1f, 0.0f);
        two.hand[1].empty = true, two.hand[1].squeeze = 0.0f, two.hand[1].at[0] = -0.1f;
        kitgrab::Step(b, two);
        two.now = 10, two.hand[0].squeeze = 1.0f;
        const kitgrab::Out left = kitgrab::Step(b, two);
        two.now = 20, two.hand[1].squeeze = 1.0f;
        const kitgrab::Out both = kitgrab::Step(b, two);
        char what[200];
        std::snprintf(what, sizeof(what), "an edge wobble 0.29-0.37 m: %d buzz; two hands: the left took %d, the right's fist after it took %d (holding %d)", buzzes,
                      left.took, both.took, b.holding);
        Check(buzzes == 1 && left.took == 0 && both.took < 0 && b.holding == 0, "4", what);
    }
    return g_failed;
}
