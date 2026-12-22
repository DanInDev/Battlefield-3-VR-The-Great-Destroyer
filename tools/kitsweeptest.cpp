// The kit swept at a life's start (src/kitsweep.h, the owner's 2026-12-21 ask: every item in 3D at its body place from the first spawn), without the
// game. Each check prints PASS or FAIL; the exit code is the number failed.
//   1  a fresh kit (US Assault: the M1911, the knife, the M67, the medic bag, the defibrillator): nothing till the primary is in the hands and kept;
//      then each place's key in turn (2, 6, 5, 3, 4), the next only once the one before is kept; the primary's key 1 at the end; done when it's back
//   2  a key pressed again only after kRepressMs while the game's slot hasn't come; never while it has
//   3  an item never kept: given up after kPlaceMs, the sweep goes on to the next
//   4  everything kept already (a later life): no key at all, done at once
//   5  the player's own pick stops it where it is (no key 1 sent after); a death mid-sweep and a new life sweep again what's still missing
//   6  the primary not kept within kPrimaryWaitMs: swept anyway; off (bf3 not in front) stops it; not in the kit: no key for that place
//   7  the trigger pulled mid-sweep: the primary's key 1 at once, no item's key after, done once it's back
// Usage: kitsweeptest

#include <cstdarg>
#include <cstdio>

#include "../src/kitsweep.h"

namespace {

int g_failed = 0, g_counted = 0;
void Check(bool ok, const char* fmt, ...) {
    char text[512];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    printf("  %s  %s\n", ok ? "PASS" : "FAIL", text);
    ++g_counted;
    g_failed += !ok;
}

// The US Assault kit as the client Lua's slots line has it: 0 M16A4, 1 M1911, 4 medic bag, 5 defibrillator, 6 M67, 7 knife.
kitsweep::In Assault(unsigned long long now) {
    kitsweep::In in;
    in.on = true, in.life = true, in.current = 0, in.primarySlot = 0, in.primaryKept = true, in.now = now;
    const int slots[kitsweep::kPlaces] = {0, 1, 7, 6, 4, 5};
    for (int p = 0; p < kitsweep::kPlaces; ++p)
        in.slot[p] = slots[p];
    in.kept[0] = true;
    return in;
}

// Plays the game: a key pressed makes its slot current a frame later; a place's draws kept kKeepMs after its slot came.
struct Game {
    kitsweep::In in;
    int keyFor[10] = {};
    int pending = -1;
    unsigned long long cameAt = 0;
    unsigned long long keepMs = 400;
    bool neverKeep[kitsweep::kPlaces] = {};
    int keys[64] = {};
    int nKeys = 0;
    void Press(int key) {
        keys[nKeys++] = key;
        for (int s = 0; s < 10; ++s)
            if (KeyOfSlot(s) == key)
                pending = s;
    }
    int KeyOfSlot(int s) const {
        for (int p = 0; p < kitsweep::kPlaces; ++p)
            if (in.slot[p] == s)
                return kitsweep::KeyOf(p, s);
        return 0;
    }
    void Frame() {
        if (pending >= 0) {
            in.current = pending, pending = -1, cameAt = in.now;
        }
        for (int p = 1; p < kitsweep::kPlaces; ++p)
            if (in.slot[p] == in.current && !neverKeep[p] && in.now - cameAt >= keepMs)
                in.kept[p] = true;
        in.now += 14;
    }
};

}  // namespace

int main() {
    using kitsweep::Phase;
    printf("1  a fresh kit: each item in turn, then the primary back\n");
    {
        Game g;
        g.in = Assault(1000);
        g.in.primaryKept = false;
        kitsweep::Sweep s;
        bool keyBeforeKept = false;
        for (int i = 0; i < 20; ++i) {
            const kitsweep::Out o = s.Step(g.in);
            keyBeforeKept = keyBeforeKept || o.key;
            g.Frame();
        }
        Check(!keyBeforeKept && s.phase() == Phase::kWaitPrimary, "no key while the primary isn't kept yet (phase %d)", static_cast<int>(s.phase()));
        g.in.primaryKept = true;
        bool sweepingAll = true;
        int hiddenWrong = 0;
        for (int i = 0; i < 2000 && s.phase() != Phase::kDone; ++i) {
            const kitsweep::Out o = s.Step(g.in);
            if (o.key)
                g.Press(o.key);
            if (s.phase() == Phase::kItem)
                sweepingAll = sweepingAll && o.sweeping;
            if (o.place >= 0 && g.in.slot[o.place] < 0)
                ++hiddenWrong;
            g.Frame();
        }
        const int want[] = {2, 6, 5, 3, 4, 1};
        bool same = g.nKeys == 6;
        for (int k = 0; k < 6 && same; ++k)
            same = g.keys[k] == want[k];
        Check(same, "the keys 2 6 5 3 4 then 1, each once (%d keys: %d %d %d %d %d %d)", g.nKeys, g.keys[0], g.keys[1], g.keys[2], g.keys[3], g.keys[4],
              g.keys[5]);
        bool all = true;
        for (int p = 1; p < kitsweep::kPlaces; ++p)
            all = all && g.in.kept[p];
        Check(all && s.phase() == Phase::kDone && g.in.current == 0, "every place kept, done, the primary's slot current again");
        Check(sweepingAll && hiddenWrong == 0, "sweeping said through every item; the hidden place always one in the kit");
        const kitsweep::Out after = s.Step(g.in);
        Check(!after.key && !after.sweeping, "done: no key and not sweeping after");
    }
    printf("2  a key again only after kRepressMs while its slot hasn't come\n");
    {
        kitsweep::In in = Assault(5000);
        kitsweep::Sweep s;
        kitsweep::Out o = s.Step(in);
        Check(o.key == 2 && o.place == 1, "the sidearm's key 2 first (key %d, place %d)", o.key, o.place);
        int again = 0;
        unsigned long long firstAgain = 0;
        for (unsigned long long t = 14; t < kitsweep::kPlaceMs; t += 14) {  // (till it's given up: 1.5 s since #129)
            in.now = 5000 + t;
            o = s.Step(in);
            if (o.key) {
                ++again;
                if (!firstAgain)
                    firstAgain = t;
            }
        }
        const int most = static_cast<int>((kitsweep::kPlaceMs - 1) / kitsweep::kRepressMs);
        Check(again == most && firstAgain >= kitsweep::kRepressMs && firstAgain < kitsweep::kRepressMs + 14,
              "pressed again %d times before it's given up, the first at %llu ms", again, firstAgain);
        kitsweep::Sweep fresh;
        in.now = 5000, in.current = 0;
        fresh.Step(in);
        in.current = 1;
        int whileCurrent = 0;
        for (unsigned long long t = 14; t < kitsweep::kPlaceMs - 100; t += 14) {
            in.now = 5000 + t;
            const kitsweep::Out w = fresh.Step(in);
            whileCurrent += w.key == 2;
        }
        Check(whileCurrent == 0, "no key while its slot is current (%d)", whileCurrent);
    }
    printf("3  an item never kept: given up after kPlaceMs\n");
    {
        Game g;
        g.in = Assault(1000);
        g.neverKeep[3] = true;  // the M67
        kitsweep::Sweep s;
        unsigned long long m67At = 0, nextAt = 0;
        for (int i = 0; i < 3000 && s.phase() != Phase::kDone; ++i) {
            const kitsweep::Out o = s.Step(g.in);
            if (o.key == 5 && !m67At)
                m67At = g.in.now;
            if (o.key == 3 && !nextAt)
                nextAt = g.in.now;
            if (o.key)
                g.Press(o.key);
            g.Frame();
        }
        Check(m67At && nextAt && nextAt - m67At >= kitsweep::kPlaceMs && nextAt - m67At < kitsweep::kPlaceMs + 30,
              "gadget 1's key %llu ms after the M67's", nextAt - m67At);
        Check(s.phase() == Phase::kDone && !g.in.kept[3] && g.in.kept[4] && g.in.kept[5] && g.in.current == 0,
              "done, the M67 not kept, the gadgets kept, the primary back");
    }
    printf("4  everything kept already: nothing\n");
    {
        kitsweep::In in = Assault(1000);
        for (int p = 0; p < kitsweep::kPlaces; ++p)
            in.kept[p] = true;
        kitsweep::Sweep s;
        const kitsweep::Out o = s.Step(in);
        Check(!o.key && !o.sweeping && s.phase() == Phase::kDone && o.said, "no key, done at once (%s)", o.said ? o.said : "nothing said");
    }
    printf("5  the player's pick stops it; a new life sweeps what's missing\n");
    {
        Game g;
        g.in = Assault(1000);
        kitsweep::Sweep s;
        for (int i = 0; i < 40; ++i) {  // (into the knife's turn: the sidearm kept)
            const kitsweep::Out o = s.Step(g.in);
            if (o.key)
                g.Press(o.key);
            g.Frame();
        }
        Check(g.in.kept[1] && s.phase() == Phase::kItem, "the sidearm kept, the sweep on (phase %d, place %d)", static_cast<int>(s.phase()), s.place());
        g.in.pickAt = g.in.now;
        int keys = 0;
        for (int i = 0; i < 300; ++i) {
            keys += s.Step(g.in).key != 0;
            g.Frame();
        }
        Check(keys == 0 && s.phase() == Phase::kDone, "the pick: no key after, done (%d)", keys);
        g.in.life = false;
        s.Step(g.in);
        g.in.life = true;
        g.in.current = 0;
        g.nKeys = 0;
        for (int i = 0; i < 2000 && s.phase() != Phase::kDone; ++i) {
            const kitsweep::Out o = s.Step(g.in);
            if (o.key)
                g.Press(o.key);
            g.Frame();
        }
        Check(g.nKeys > 0 && g.keys[0] != 2 && g.keys[g.nKeys - 1] == 1, "the new life: the sidearm not again, the rest, then the primary (%d keys, first %d)",
              g.nKeys, g.keys[0]);
        // (A death in the middle: Idle, then sweeps again.)
        kitsweep::Sweep d;
        kitsweep::In in = Assault(1000);
        kitsweep::Out o = d.Step(in);
        in.life = false;
        o = d.Step(in);
        Check(d.phase() == Phase::kIdle && !o.sweeping && o.said, "a death mid-sweep: idle, not sweeping");
        in.life = true;
        in.now += 100;
        o = d.Step(in);
        Check(o.key == 2, "the next life starts again (key %d)", o.key);
    }
    printf("6  the primary not kept, off, not in the kit\n");
    {
        kitsweep::In in = Assault(1000);
        in.primaryKept = false;
        kitsweep::Sweep s;
        kitsweep::Out o = s.Step(in);
        in.now += kitsweep::kPrimaryWaitMs - 1;
        o = s.Step(in);
        Check(!o.key, "no key 1 ms before kPrimaryWaitMs");
        in.now += 1;
        o = s.Step(in);
        Check(o.key == 2, "swept at kPrimaryWaitMs (key %d)", o.key);
        in.on = false;
        o = s.Step(in);
        Check(!o.key && !o.sweeping && s.phase() == Phase::kDone && o.said, "off: stopped, not sweeping");
        kitsweep::In none = Assault(1000);
        none.slot[1] = none.slot[3] = none.slot[4] = -1;  // (no sidearm, no M67, no gadget 1)
        Game g;
        g.in = none;
        kitsweep::Sweep t;
        for (int i = 0; i < 2000 && t.phase() != Phase::kDone; ++i) {
            const kitsweep::Out q = t.Step(g.in);
            if (q.key)
                g.Press(q.key);
            g.Frame();
        }
        Check(g.nKeys == 3 && g.keys[0] == 6 && g.keys[1] == 4 && g.keys[2] == 1, "only the knife's, gadget 2's and the primary's keys (%d: %d %d %d)",
              g.nKeys, g.keys[0], g.keys[1], g.keys[2]);
        Check(kitsweep::KeyOf(2, 7) == 6 && kitsweep::KeyOf(3, 6) == 5 && kitsweep::KeyOf(4, 4) == 3 && kitsweep::KeyOf(5, 5) == 4 &&
                  kitsweep::KeyOf(1, 1) == 2 && kitsweep::KeyOf(0, 0) == 1,
              "the keys: knife 6, M67 5, gadget 1 3, gadget 2 4, sidearm 2, primary 1");
    }
    printf("7  the trigger pulled mid-sweep\n");
    {
        Game g;
        g.in = Assault(1000);
        kitsweep::Sweep s;
        for (int i = 0; i < 40; ++i) {
            const kitsweep::Out o = s.Step(g.in);
            if (o.key)
                g.Press(o.key);
            g.Frame();
        }
        g.in.fireAt = g.in.now;
        g.nKeys = 0;
        const kitsweep::Out o = s.Step(g.in);
        Check(o.key == 1 && o.said, "key 1 at once (key %d)", o.key);
        g.Press(o.key);
        g.Frame();
        int itemKeys = 0;
        for (int i = 0; i < 300 && s.phase() != Phase::kDone; ++i) {
            const kitsweep::Out q = s.Step(g.in);
            itemKeys += q.key && q.key != 1;
            g.Frame();
        }
        Check(itemKeys == 0 && s.phase() == Phase::kDone && g.in.current == 0, "no item's key after, done with the primary back (%d)", itemKeys);
    }
    printf("\n%d of %d passed\n", g_counted - g_failed, g_counted);
    return g_failed;
}
