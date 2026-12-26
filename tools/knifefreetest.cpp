// knifefreetest: the knife let go of, thrown and caught (src/knifefree.h, weapon.txt "knifefree"), without the game: its step round knifehip's own on a soldier
// whose weapon slot follows the keys, the hands scripted; how a point goes in; the wiring read from the sources. Exit code 0: nothing failed.

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/knifefree.h"
#include "../src/loose.h"

using namespace knifefree;
using knifehip::Phase;

namespace {
int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok)
        ++g_failed, std::printf("FAILED: %s\n", what);
}

// The game: a gun in slot 0, the knife in 7, its weapon the slot of the key held last, a while after.
struct World {
    State st;
    knifehip::State hip;
    knifehip::In in;
    Seen s;
    Mine mine;
    knifehip::Out o;
    Ms toSlotAt = 0;
    int toSlot = -1, keys = 0, lastKey = 0;
    bool takesKeys = true;
    float squeeze[2] = {};
    bool rib[2] = {};
    holster::Seen seen[2] = {holster::Seen::kSeen, holster::Seen::kSeen};
    bool read[2] = {true, true}, drawn = true;
    Event last = Event::kNone;
    Why why = Why::kNone;
    int events = 0;
    World() {
        in.nowMs = 100000;
        in.on = in.body = true;
        in.gameSlot = 0;
        in.kind[0] = slotkeys::Kind::kOther;
        in.kind[7] = slotkeys::Kind::kKnife;
        in.holsters = true;
        s.on = s.knife = s.ready = s.stowed = true;
    }
    void Frame(int ms = 11) {
        in.nowMs += static_cast<Ms>(ms);
        if (toSlot >= 0 && in.nowMs >= toSlotAt)
            in.gameSlot = toSlot, toSlot = -1;
        const holster::Egg egg = knifehip::EggOf(holster::Settings{});
        for (int h = 0; h < 2; ++h) {
            knifehip::Hand& k = in.hand[h];
            k.seen = seen[h];
            k.read = read[h], k.own = true;
            k.squeeze = squeeze[h];
            for (int i = 0; i < 3; ++i)
                k.at[i] = rib[h] ? egg.mid[i] : i == 0 ? (h ? 0.3f : -0.3f) : i == 1 ? -0.3f : 0.5f;
        }
        s.drawn = o.knifeHand >= 0 && drawn;
        if (s.newLife)
            knifehip::Clear(hip);  // (hands.cpp's KnifeHipStep, before the step)
        o = Step(st, hip, in, s, mine);
        if (mine.event != Event::kNone)
            last = mine.event, why = mine.why, ++events;
        if (o.key) {
            ++keys, lastKey = o.key;
            if (takesKeys)
                toSlot = o.slot, toSlotAt = in.nowMs + 200;
        }
    }
    void Run(int ms) {
        for (int t = 0; t < ms; t += 11)
            Frame();
    }
    void Draw(int h) {  // at the rib, out with it
        rib[h] = true, squeeze[h] = 0.0f;
        Run(50);
        squeeze[h] = 1.0f;
        Run(500);
        rib[h] = false;
        Run(300);
    }
};

void Throws() {
    World w;
    w.Draw(1);
    Check(w.o.knifeHand == 1 && w.in.gameSlot == 7, "drawn: in the right hand");
    w.squeeze[1] = 0.0f;
    w.Frame(), w.Frame();
    Check(w.o.knifeHand == 1, "two frames open: still in it");
    w.Frame();
    Check(w.last == Event::kLetGo && w.mine.hand == 1 && w.o.knifeHand == -1 && w.st.where == Where::kAir, "the third: let go of, in no hand");
    Check(NoHand(w.st, w.hip) && w.in.gameSlot == 7 && w.keys == 1, "the knife still the game's weapon, no key held");
    w.Run(700);
    Check(w.st.where == Where::kAir && w.keys == 1, "in the air: nothing asked");
    w.st.where = Where::kLies;
    w.Run(600);
    Check(w.keys == 2 && w.hip.phase == Phase::kReturning && w.o.knifeHand == -1, "lying past 1.2 s: his gun's key");
    w.Run(400);
    Check(w.in.gameSlot == 0 && w.hip.phase == Phase::kAway && Out(w.st.where) && w.last == Event::kGunBack, "his gun the game's again, the knife lying still");
    Check(!NoHand(w.st, w.hip), "the hands as with any gun put away");
    w.Run(3500);
    Check(w.st.where == Where::kNone && w.last == Event::kSheathed && w.mine.event == Event::kNone, "5 s: in its sheath");
    w.Draw(0);
    Check(w.o.knifeHand == 0 && w.in.gameSlot == 7, "and drawn again, by the left");

    // Not put away at a place (raised by B with the gun in the hand): the gun comes only once the knife is back.
    World b;
    b.s.stowed = false;
    b.Draw(1);
    b.squeeze[1] = 0.0f;
    b.Run(60);
    b.st.where = Where::kStuck;
    b.Run(4700);
    Check(b.keys == 1 && b.st.where == Where::kStuck, "a gun that was in the hand: not before the knife is back");
    b.Run(1500);
    Check(b.in.gameSlot == 0 && b.st.where == Where::kNone && b.keys == 2, "then it is");

    // No gun at all.
    World n;
    n.in.gameSlot = 7;
    n.in.kind[0] = slotkeys::Kind::kNone;
    n.Run(1700);
    Check(n.o.knifeHand == 1, "raised by the game: in the right hand");
    n.squeeze[1] = 0.0f;
    n.Run(100);
    Check(n.o.knifeHand == 1, "never squeezed: it stays");
    n.squeeze[1] = 1.0f;
    n.Run(100);
    n.squeeze[1] = 0.0f;
    n.Run(100);
    Check(n.st.where == Where::kAir && n.o.knifeHand == -1, "squeezed and opened: let go of");
    n.Run(5200);
    Check(n.st.where == Where::kSheathed && n.keys == 0 && NoHand(n.st, n.hip), "no gun: in its sheath, the knife the game's, no key");
    n.rib[0] = true;
    n.Run(50);
    n.squeeze[0] = 1.0f;
    n.Run(40);
    Check(n.o.knifeHand == 0 && n.last == Event::kTaken && n.keys == 0, "taken there at once, no deploy");
    Check(n.o.busy[0], "that squeeze is the knife's");
    n.rib[0] = false;
    n.Run(100);
    n.rib[0] = true;
    n.Run(50);
    n.squeeze[0] = 0.0f;
    n.Run(60);
    Check(n.st.where == Where::kSheathed && n.o.knifeHand == -1, "let go of at the sheath: in it, with no gun to go back to");
}

void Catches() {
    for (int h = 0; h < 2; ++h) {
        World w;
        w.Draw(1);
        w.squeeze[1] = 0.0f;
        w.Run(40);
        Check(w.st.where == Where::kAir, "thrown up");
        w.s.reach[h] = 0.4f;
        w.Run(200);
        w.squeeze[h] = 1.0f;  // (closed early)
        w.Run(80);
        Check(w.o.knifeHand == -1, "too far: not yet");
        w.s.reach[h] = 0.14f;
        w.Frame();
        Check(w.o.knifeHand == h && w.last == Event::kCaught && w.st.where == Where::kNone, "closed a little early, 14 cm: caught");
        Check(w.mine.clear && w.o.click && w.o.busy[h] && w.keys == 1, "in that picture, a click, no key, its squeeze the knife's");
        w.s.reach[h] = 0.0f;
        w.Run(600);
        Check(w.o.knifeHand == h, "it stays there");
        w.squeeze[h] = 0.0f;
        w.Run(60);
        Check(w.st.where == Where::kAir, "and is let go of again");
        w.s.reach[h] = 1e9f;
        w.squeeze[h] = 1.0f;
        w.Run(300);
        w.s.reach[h] = 0.05f;
        w.Run(100);
        Check(w.o.knifeHand == -1, "a hand closed long before catches nothing");
    }
    // Out of the other hand, back and forth.
    World j;
    j.Draw(1);
    for (int i = 0; i < 6; ++i) {
        const int to = i % 2;
        j.s.reach[to] = 0.10f;
        j.squeeze[to] = 0.0f;
        j.Run(60);
        j.squeeze[to] = 1.0f;
        j.Frame();
        Check(j.o.knifeHand == to && j.last == Event::kTaken, "taken out of the other hand");
        j.squeeze[1 - to] = 0.0f;
        j.Run(80);
        Check(j.o.knifeHand == to && j.st.where == Where::kNone, "the other's opening lets go of nothing");
    }
    Check(j.keys == 1, "no key in all that");
    j.s.reach[0] = 0.13f;
    j.squeeze[0] = 0.0f, j.Run(60), j.squeeze[0] = 1.0f, j.Frame();
    Check(j.o.knifeHand == 1 || j.hip.hand == 1 || j.hip.hand == 0, "(either hand)");
    // A hand that holds something catches nothing.
    World m;
    m.Draw(1);
    m.squeeze[1] = 0.0f;
    m.Run(60);
    m.s.reach[0] = 0.05f;
    m.squeeze[0] = 1.0f;
    m.in.hand[0].carries = true;
    m.Frame();
    Check(m.o.knifeHand == -1, "a full hand: not caught");
    // Off the ground once his gun is the game's again: by its key.
    World g;
    g.Draw(1);
    g.squeeze[1] = 0.0f;
    g.Run(60);
    g.st.where = Where::kLies;
    g.Run(1800);
    Check(g.in.gameSlot == 0 && Out(g.st.where), "his gun back, the knife lying");
    g.s.reach[1] = 0.1f;
    g.squeeze[1] = 1.0f;
    g.Frame();
    Check(g.last == Event::kDrawn && g.hip.phase == Phase::kDrawing && g.o.toKnife && g.mine.clear, "taken off the ground: its key");
    g.Run(400);
    Check(g.o.knifeHand == 1 && g.in.gameSlot == 7, "in that hand");
    g.squeeze[1] = 0.0f;
    g.Run(60);
    Check(g.st.where == Where::kAir, "and thrown again");
    // A gun in a hand meanwhile: left lying.
    World k;
    k.Draw(1);
    k.squeeze[1] = 0.0f;
    k.Run(60);
    k.st.where = Where::kLies;
    k.Run(1800);
    k.in.hand[0].holds = true;
    k.s.reach[1] = 0.1f;
    k.squeeze[1] = 1.0f;
    k.Frame();
    Check(k.keys == 2 && Out(k.st.where), "with a gun in a hand the knife is left where it lies");
}

void Returns() {
    World w;
    w.Draw(1);
    w.squeeze[1] = 0.0f;
    w.Run(300);
    w.st.where = Where::kLies;
    w.rib[0] = true;
    w.Run(60);
    Check(w.st.where == Where::kLies, "a hand just come there: not yet");
    for (int i = 0; i < 6 && w.st.where == Where::kLies; ++i)
        w.Frame();
    Check(w.st.where == Where::kSheathed && w.last == Event::kSheathed && w.mine.why == Why::kReach && w.mine.clear, "a hand come to the sheath and slow there: it's there within 0.13 s");
    w.squeeze[0] = 1.0f;
    w.Run(30);
    Check(w.o.knifeHand == 0 && w.keys == 1, "and in that hand with its squeeze, no deploy");
    // The other hand resting there all the while, the throwing hand's swing ending there: the throw goes on.
    for (int c = 0; c < 2; ++c) {
        World t;
        t.rib[0] = c == 0;
        t.Draw(1);
        t.s.speed[1] = 6.0f;
        t.squeeze[1] = 0.0f;
        t.Run(220);
        t.rib[1] = c == 1;
        t.Run(66);
        t.rib[1] = false;
        t.Run(100);
        Check(t.st.where == Where::kAir && t.events == 1, c ? "the throw's own swing past the sheath: it flies on" : "the other hand at rest there: it flies on");
        if (c == 1) {
            t.rib[1] = true, t.s.speed[1] = 0.1f;
            t.Run(300);
            Check(t.st.where == Where::kAir, "in the air an open hand at the sheath: it flies on");
            t.squeeze[1] = 1.0f;
            t.Frame();
            Check(t.o.knifeHand == 1 && t.keys == 1, "a squeeze there: in that hand at once");
        } else {
            t.st.where = Where::kLies;
            t.Run(600);
            Check(t.st.where == Where::kLies, "nor for lying: the hand at rest there never came for it");
            t.squeeze[0] = 1.0f;
            t.Frame();
            Check(t.o.knifeHand == 0, "that hand's squeeze: in it at once");
        }
    }
    // Slow, just outside the rib: put back.
    World p;
    p.Draw(1);
    p.s.speed[1] = 0.3f;
    p.rib[1] = true;
    p.Run(50);
    p.squeeze[1] = 0.0f;
    p.Run(400);
    Check(p.in.gameSlot == 0 && p.st.where == Where::kNone && p.events == 0, "let go of at the rib cage: knifehip's own put-back");
    // Everything that ends it.
    for (int c = 0; c < 8; ++c) {
        World e;
        e.Draw(1);
        e.squeeze[1] = 0.0f;
        e.Run(200);
        bool* const flag[7] = {&e.in.scripted, &e.in.fight, &e.in.quickTime, &e.in.seat, &e.in.prompt, &e.s.newLife, &e.s.ladder};
        if (c < 7)
            *flag[c] = true;
        else
            e.s.on = false;
        e.Frame();
        const Why why[8] = {Why::kScene, Why::kFight, Why::kKey, Why::kSeat, Why::kPrompt, Why::kLife, Why::kLadder, Why::kOff};
        Check(e.last == Event::kBackAtOnce && e.mine.why == why[c] && e.mine.clear && e.st.where == Where::kNone, WhyWord(why[c]));
        Check(c == 6 ? e.o.key != 0 : e.o.knifeHand == 1, c == 6 ? "a ladder: his gun's key" : "the knife in the hand as the game has it, never lost");
        if (c > 4)
            continue;
        // Over: in its sheath, the hand open; then his gun.
        e.Run(3000);
        Check(e.o.knifeHand == 1 && e.st.where == Where::kNone && e.keys == 1, "that goes on for 3 s: as the game has it");
        World held = e;
        *flag[c] = false;
        e.Run(400);
        *flag[c] = true;
        e.Run(100);
        *flag[c] = false;
        e.Run(400);
        Check(e.o.knifeHand == 1, "over for a moment only: not yet");
        e.Run(200);
        Check(e.st.where == Where::kSheathed && e.o.knifeHand == -1 && e.last == Event::kSheathed, "over: in its sheath, not in the open hand");
        e.Run(1200);
        Check(e.in.gameSlot == 0 && e.st.where == Where::kNone && e.keys == 2, "and his gun the game's again");
        held.in.scripted = held.in.fight = held.in.quickTime = held.in.seat = held.in.prompt = false;
        held.squeeze[1] = 1.0f;
        held.Run(1500);
        Check(held.o.knifeHand == 1 && held.keys == 1, "over and he squeezes: he has it");
        held.squeeze[1] = 0.0f;
        held.Run(60);
        Check(held.st.where == Where::kAir, "till he opens");
    }
    // Not let go of in those moments either, nor when it can't be drawn out of a hand.
    for (int c = 0; c < 6; ++c) {
        World e;
        e.Draw(1);
        bool* const flag[5] = {&e.in.scripted, &e.in.fight, &e.in.quickTime, &e.in.seat, &e.in.prompt};
        if (c < 5)
            *flag[c] = true;
        else
            e.s.ready = false;
        e.squeeze[1] = 0.0f;
        e.Run(300);
        Check(e.o.knifeHand == 1 && e.st.where == Where::kNone && e.keys == 1, "it stays in the hand");
        const Why why[6] = {Why::kScene, Why::kFight, Why::kKey, Why::kSeat, Why::kPrompt, Why::kNotReady};
        Check(e.last == Event::kStays && e.events == 1 && e.why == why[c], "and that's said once, with why");
        if (c == 5) {
            e.s.ready = true;
            e.Frame();
            Check(e.st.where == Where::kAir && e.last == Event::kLetGo, "ready, the hand still open: let go of then");
        }
    }
    // The hand's place only guessed (out of the cameras' sight), its controller lost for a while, its grip not read.
    {
        World g;
        g.Draw(1);
        g.seen[1] = holster::Seen::kGuessed;
        g.squeeze[1] = 0.0f;
        g.Run(60);
        Check(g.st.where == Where::kAir && g.last == Event::kLetGo, "behind his head, the place guessed: let go of all the same");
        World r2;
        r2.Draw(1);
        r2.seen[1] = holster::Seen::kGuessed;
        r2.rib[1] = true;
        r2.squeeze[1] = 0.0f;
        r2.Run(60);
        Check(r2.st.where == Where::kSheathed && r2.mine.why != Why::kNotReady, "guessed at its sheath: in it");
        World l;
        l.Draw(1);
        l.seen[1] = holster::Seen::kNone, l.drawn = false;
        l.squeeze[1] = 0.0f;
        l.Run(300);
        Check(l.o.knifeHand == 1 && l.last == Event::kStays && l.why == Why::kUnseen, "lost and not drawn: it stays, and why");
        World again = l;
        l.seen[1] = holster::Seen::kSeen, l.drawn = true;
        l.Frame(), l.Frame();
        Check(l.st.where == Where::kAir, "seen again, the hand still open: let go of");
        again.squeeze[1] = 1.0f;
        again.Run(50);
        again.seen[1] = holster::Seen::kSeen, again.drawn = true;
        again.Run(200);
        Check(again.o.knifeHand == 1 && again.st.where == Where::kNone, "closed again meanwhile: he has it");
        World u;
        u.Draw(1);
        u.read[1] = false;
        u.Run(200);
        u.read[1] = true, u.squeeze[1] = 0.0f;
        u.Run(60);
        Check(u.st.where == Where::kAir, "its grip not read as it opened: let go of once it is");
        World c;
        c.Draw(1);
        c.read[1] = false;
        c.Run(200);
        c.read[1] = true;
        c.Run(400);
        Check(c.o.knifeHand == 1 && c.st.where == Where::kNone, "read again and closed: he has it");
    }
    // A gun's key the game doesn't take: asked again 3 s on, the knife never in two places.
    World r;
    r.Draw(1);
    r.takesKeys = false;
    r.squeeze[1] = 0.0f;
    r.Run(60);
    r.st.where = Where::kLies;
    r.Run(4500);
    Check(r.keys >= 3 && r.keys <= 6 && r.o.knifeHand == -1 && NoHand(r.st, r.hip), "a refused key: asked again, in no hand all the while");
    // The machete: never.
    World d;
    d.in.kind[7] = slotkeys::Kind::kMachete;
    d.in.machete = true;
    d.s.knife = false;
    d.Draw(1);
    d.squeeze[1] = 0.0f;
    d.Run(300);
    Check(d.o.knifeHand == 1 && d.st.where == Where::kNone, "the machete stays in its hand, as before");
}

void Holds() {
    World w;
    w.s.second = true;
    w.s.sheath[1] = -0.8f;
    w.Draw(1);
    Check(w.st.up && w.o.knifeHand == 1, "drawn with the hand the other way round: blade up");
    w.s.along[0] = 0.9f, w.s.reach[0] = 0.1f;
    w.squeeze[0] = 1.0f;
    w.Frame();
    Check(w.o.knifeHand == 0 && !w.st.up, "the left takes it as ever by the way it's turned");
    w.squeeze[0] = 0.0f;
    w.Run(60);
    w.s.reach[0] = 1e9f, w.s.reach[1] = 0.1f, w.s.along[1] = -0.5f;
    w.squeeze[1] = 0.0f, w.Run(60), w.squeeze[1] = 1.0f;
    w.Frame();
    Check(w.o.knifeHand == 1 && w.st.up, "caught blade up");
    World v;
    v.s.sheath[1] = v.s.along[1] = -1.0f;
    v.Draw(1);
    Check(!v.st.up, "without the second hold: always as ever");
}

// With the word off: knifehip's own step, field for field.
void Off() {
    World a;
    a.s.on = false;
    knifehip::State hip;
    unsigned seed = 7;
    const auto next = [&]() { return seed = seed * 1664525u + 1013904223u, seed >> 16; };
    bool same = true;
    for (int i = 0; i < 20000 && same; ++i) {
        if (next() % 40 == 0)
            a.squeeze[next() % 2] = static_cast<float>(next() % 3) * 0.5f;
        if (next() % 60 == 0)
            a.rib[next() % 2] = next() % 2 != 0;
        if (next() % 700 == 0)
            a.in.scripted = !a.in.scripted;
        if (next() % 400 == 0)
            a.in.prompt = !a.in.prompt;
        if (next() % 900 == 0)
            a.in.gameSlot = next() % 2 ? 7 : 0;
        a.Frame();
        const knifehip::Out p = knifehip::Step(hip, a.in);
        same = p.key == a.o.key && p.event == a.o.event && p.knifeHand == a.o.knifeHand && p.busy[0] == a.o.busy[0] && p.busy[1] == a.o.busy[1] && p.at[0] == a.o.at[0] &&
               p.at[1] == a.o.at[1] && p.live == a.o.live && p.why == a.o.why && hip.hand == a.hip.hand && hip.phase == a.hip.phase && a.mine.event == Event::kNone;
    }
    Check(same, "the word off: knifehip's step to the letter, 20000 frames");
    // (The word on, the hand never opened away from the rib: the same draws and put-backs.)
    World b;
    b.Draw(1);
    b.rib[1] = true;
    b.Run(50);
    b.squeeze[1] = 0.0f;
    b.Run(500);
    Check(b.in.gameSlot == 0 && b.keys == 2 && b.events == 0, "the word on: drawn and put back at the rib as ever");
}

void Points() {
    const float down[12] = {1, 0, 0, 0, 0, 1, 0, 0.30f, 0, 0, 1, 0};  // (its blade along -y: straight down, the tip 5.5 cm over the floor)
    Face f;
    f.have = true;
    f.normal[1] = 1.0f;
    f.ground = 0;
    const float v[3] = {0.5f, -6.0f, 0.0f};
    float out[12];
    Check(Sticks(f, down, v, 0.011f, out), "earth, straight down at 6 m/s, there within the picture");
    float tip[3];
    knifehand::Transform(out, knifehand::kTip, tip);
    Check(tip[1] < -0.02f && tip[1] > -0.075f, "its point 2 to 7 cm in");
    Check(!Sticks(f, down, v, 0.005f, out), "not before it's there");
    f.ground = 7;
    Check(!Sticks(f, down, v, 0.011f, out), "concrete: never");
    f.ground = 11;
    Check(Sticks(f, down, v, 0.011f, out), "wood");
    const float slow[3] = {0.0f, -1.0f, 0.0f};
    float low[12];
    std::memcpy(low, down, sizeof(low));
    low[7] = 0.25f;
    Check(!Sticks(f, low, slow, 0.011f, out), "dropped: too slow");
    float flat[12] = {0, -1, 0, 0, 1, 0, 0, 0.005f, 0, 0, 1, 0};
    Check(!Sticks(f, flat, v, 0.011f, out), "flat: not by its point");
    float handle[12] = {-1, 0, 0, 0, 0, -1, 0, -0.24f, 0, 0, 1, 0};
    Check(!Sticks(f, handle, v, 0.011f, out), "handle first: no");
    float aside[12];
    std::memcpy(aside, down, sizeof(aside));
    aside[3] = 2.0f;
    Check(!Sticks(f, aside, v, 0.011f, out), "another place than the one asked about: no");
    const float at[3] = {0.10f, 0.30f, 0.0f};
    Check(std::fabs(Reach(down, at) - 0.10f) < 1e-4f, "a hand 10 cm beside the handle: 10 cm");
    float way[3];
    Along(down, way);
    Check(way[1] == -1.0f, "the blade's way");
}

// The body thrown over a floor: it comes to rest on it, on its hull, not through it; and a soft floor holds it only point first.
void Falls() {
    loose::Clear();
    loose::Frame f;
    f.dt = 1.0f / 90.0f;
    f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
    f.eye[1] = 1.2f, f.look[2] = -1.0f;
    f.floor = [](void*, const float* at, loose::Plane* planes, int) {
        planes[0] = loose::Plane{};
        planes[0].point[0] = at[0], planes[0].point[2] = at[2];
        planes[0].normal[1] = 1.0f;
        planes[0].surface = loose::kDirt;
        planes[0].firm = true;
        return 1;
    };
    int rested = 0, stuck = 0, stuckDeep = 0, standing = 0;
    float worst = 0.0f, longest = 0.0f, high = 0.0f;
    for (int i = 0; i < 60; ++i) {
        const float a = 0.1f + 0.37f * static_cast<float>(i), c = std::cos(a), n = std::sin(a);
        const float bone[12] = {1, 0, 0, 0.2f, 0, c, -n, 1.1f, 0, n, c, -0.3f};
        const float v[3] = {0.3f * n, 1.0f, -static_cast<float>(i % 7)}, axis[3] = {1, 0, 0};
        const int id = loose::Flick(Body(), 7, bone, 0, v, axis, static_cast<float>(i % 5) * 4.0f, f);
        Check(id != 0, "it starts");
        float t = 0.0f, pose[12] = {}, was[3] = {};
        bool have = false, rests = false, held = false;
        for (int k = 0; k < 450 && !rests; ++k) {
            const loose::Result& r = loose::Step(f);
            t += f.dt;
            for (int q = 0; q < r.poses; ++q)
                if (r.pose[q].id == id)
                    std::memcpy(pose, r.pose[q].bone, sizeof(pose)), rests = r.pose[q].resting;
            float tip[3], speed[3], out[12];
            knifehand::Transform(pose, knifehand::kTip, tip);
            for (int q = 0; q < 3; ++q)
                speed[q] = have ? (tip[q] - was[q]) / f.dt : 0.0f, was[q] = tip[q];
            Face face;
            face.have = true, face.normal[1] = 1.0f, face.ground = 0, face.point[0] = tip[0], face.point[2] = tip[2];
            if (!held && have && Sticks(face, pose, speed, f.dt, out)) {
                held = true, ++stuck;
                float in[3];
                knifehand::Transform(out, knifehand::kTip, in);
                stuckDeep += in[1] < -0.012f && in[1] > -0.075f;
            }
            have = true;
            rests = Lying(rests, static_cast<Ms>(t * 1000.0f), Length(speed));
        }
        float low = 1.0f;
        for (const auto& h : kHull) {
            float p[3];
            knifehand::Transform(pose, h, p);
            low = std::fmin(low, p[1]);
        }
        rested += rests;
        standing += std::fabs(pose[5]) > 0.7f;
        worst = std::fmin(worst, low), high = std::fmax(high, low), longest = std::fmax(longest, t);
        loose::Remove(id);
    }
    std::printf("60 throws over a floor: %d lying within 5 s (the longest %.1f s), the lowest of it %.1f to %.1f mm over the floor; on earth %d would have stayed by the point\n",
                rested, longest, worst * 1000.0f, high * 1000.0f, stuck);
    Check(rested == 60 && worst > -0.004f && high < 0.004f, "every one lies on the floor, none in it and none over it");
    Check(standing == 0, "none stands on its point");
    Check(stuck > 3 && stuck < 57 && stuckDeep == stuck, "on earth those that came point first, 1.2 to 7.5 cm deep");
}

std::string Source(const char* name) {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self);
    dir = dir.substr(0, dir.find_last_of("\\/"));
    std::ifstream f(dir + "\\..\\src\\" + name, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    std::string text = s.str(), out;
    for (char c : text)
        if (c != '\r')
            out += c;
    return out;
}
void Wiring() {
    const std::string hands = Source("hands.cpp"), skin = Source("skin.cpp"), run = Source("knifefreerun.inl");
    if (hands.empty() || skin.empty() || run.empty()) {
        std::printf("SKIPPED: the sources aren't beside the build folder\n");
        return;
    }
    const auto has = [](const std::string& s, const char* what) { return s.find(what) != std::string::npos; };
    Check(kOnByDefault && On(), "on without a line");
    Check(has(hands, "KnifeFreeStep(in, f.newLife, g_sleptStowedId != 0)"), "round knifehip's step");
    Check(has(hands, "KnifeFreeBefore(f, t);") && has(hands, "n = KnifeFreeHosted(r, f, poses, kinds, n);"), "round loose's step");
    Check(hands.find("NowKnifeAway(t);") < hands.find("KnifeFreeHands(t);"), "after holsternow's own");
    Check(has(hands, "hit.kind == kLooseKnife"), "its landings are its own");
    Check(has(skin, "knifefree::ReadWord(text)") && has(skin, "knifefree::ReadWord(nullptr)"), "the word read, and forgotten with no file");
    Check(!has(hands, "knifehip::Step(g_knifeHip, in)"), "knifehip's step asked in one place");
    Check(has(Source("holsternow.inl"), "s.inHand = g_knifeInHand >= 0 || g_knifeInNoHand.load(std::memory_order_relaxed)"), "a gun asked for with the knife let go of: in the hand at once");
    char off[] = "knifefree 0\r\n";
    Check(ReadWord(off) && !On() && g_test.load() == 0, "knifefree 0");
    char text[] = "god 1\r\nknifefree 1\r\nknifefreetest 1\r\nknifehip 1\r\n";
    Check(ReadWord(text) && On() && g_test.load() == 1, "knifefree 1, knifefreetest 1");
    Check(!std::strstr(text, "knifefree") && std::strstr(text, "knifehip 1") && std::strstr(text, "god 1"), "their lines alone taken out");
    char again[] = "knifefree 0\r\n";
    Check(ReadWord(again) && !On() && g_test.load() == 0, "knifefree 0 after it");
    Check(ReadWord(nullptr) && On(), "no file: on");
}
}  // namespace

int main() {
    Throws();
    Catches();
    Returns();
    Holds();
    Off();
    Points();
    Falls();
    Wiring();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
