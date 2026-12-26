// Two rifle holsters and guns off the floor by touch (src/twoholsters.h, src/floorgrab.h; holster.h and grasp.h as hands.cpp runs them), without the game:
//   W1-W5   the words: read standing alone, their numbers, no line the default, the bare word on
//   N1-N3   where the game itself puts a taken gun (its rule as read in 00894EE0): the two slots empty and full, the gun in the hands in each
//   P1-P10  the plan: off, the level's own, a launcher, more than is read; an empty slot first, a shoulder's gun never moved while a slot is free or its
//           gun lies; all three hanging: told, no take; the launcher under a rifle never emptied; every state of three slots gone through
//   M1-M9   the guns on the floor still in their slots: noted once a slot, over as the slot changes or the game draws them, room for three; a slot not read
//           for a moment, the same gun made afresh, a take telling it's another; two of a kind; one taken up whose key the game let pass
//   B1      every gun in slots 0, 1 and 5 comes up by a button
//   X1-X4   the game's own take (X held); a take that could only go where a gun hangs: not made; every state of a drop
//   K1-K3   the slot of the gun in the hands past the first two
//   S1-S7   holsters with "two" on (holstertest's own script and grasp): a gun let go of at a full shoulder falls (off: it stays in the hand), a swing's too;
//           at an empty one it's put away; a gun out in a pickup keeps its shoulder; a rifle in slot 5 at either shoulder; a draw while a gun lies; a hand
//           just out of sight that lets go
//   G1-G6   the touch: nothing from 20 cm, taken at 8; a lowered hand's gun, straight in; 0 m of it: by touch alone; the glides; off: as before
//   L1-L5   the shown gun's way: starts where it lay, ends on the hold, stays square and near, half turns, broken numbers; which way a gun is shown
//   F1-F7   every slot full (src/floorswap.h): which takes are such a swap and keep the pickup's body; the gun given up: its pickup asked for once the hand
//           has done with the taken one's body and it lies still, its copy off the ground once its own body is drawn there, never while it's the game's own
//   E1      a run of 20000 random takes, let-goes, draws and put-aways against the game's rule: no gun ever lost, never two on a shoulder, a shoulder's gun
//           never moved but by a hand
// Usage: twoholsterstest. The exit code is the number of failed checks.

#define main HolsterTestMain
#include "holstertest.cpp"
#undef main

#include <random>

#include "../src/floorgrab.h"
#include "../src/floorswap.h"
#include "../src/grasp.h"
#include "../src/twoholsters.h"

namespace {

using twoholsters::How;

twoholsters::PlanIn Drop(unsigned carried, unsigned shoulder, int current, bool under = true) {
    twoholsters::PlanIn in;
    in.on = true, in.plain = true, in.carried = carried, in.shoulder = shoulder, in.current = current;
    in.entry[0].gun = true, in.entry[0].slot = 0, in.entry[0].alt = 1;
    in.entries = in.entriesAll = 1;
    if (under) {
        in.entry[1].slot = 2, in.entry[1].alt = 3, in.entry[1].linked = 0;
        in.entries = in.entriesAll = 2;
    }
    return in;
}

void Words() {
    int v = twoholsters::kOnByDefault;
    const bool a = twoholsters::ParseWord("twoholsters 1", v) && v == 1, b = twoholsters::ParseWord("twoholsters 0", v) && v == 0;
    const bool c = twoholsters::ParseWord("  twoholsters", v) && v == 1, d = !twoholsters::ParseWord("mytwoholsters 1", v) && !twoholsters::ParseWord("two holsters", v);
    Report("W1", "twoholsters: 1, 0, the bare word, never inside another", a && b && c && d, "%d %d %d %d", a, b, c, d);
    floorgrab::Asked g;
    const bool e = floorgrab::ParseWord("floorgrab 1", g) && g.level == 1 && g.down == floorgrab::kDownDefault;
    const bool f = floorgrab::ParseWord("floorgrab 2 0", g) && g.level == 2 && g.down == 0.0f;
    const bool h = floorgrab::ParseWord("floorgrab 9 50", g) && g.level == 2 && g.down == 2.0f;
    const bool i = floorgrab::ParseWord("floorgrab", g) && g.level == 1 && floorgrab::ParseWord("floorgrab 0", g) && g.level == 0;
    Report("W2", "floorgrab: its level and its metres down", e && f && h && i, "%d %d %d %d", e, f, h, i);
    Report("W3", "on without a line: two holsters, floorgrab 2 (the owner, 2026-12-22)", twoholsters::On() && floorgrab::Level() == 2 && floorgrab::Asked{}.level == 2, "%d %d",
           twoholsters::On(), floorgrab::Level());
    twoholsters::g_on = false, floorgrab::g_level = 0;  // (each check below turns on what it needs)
    Report("W4", "holsters.txt never turns it on", !Settings{}.two && !ParseText("two 1\ntwoholsters 1\n").two, "%d", Settings{}.two);
    v = floorswap::kOnByDefault;
    const bool j = v == 1 && floorswap::On(), k = floorswap::ParseWord("floorswap 0", v) && v == 0, l = floorswap::ParseWord("  floorswap", v) && v == 1;
    const bool m = floorswap::ParseWord("floorswap 0 // before", v) && v == 0 && floorswap::ParseWord("floorswap 2\r", v) && v == 1;
    const bool n = !floorswap::ParseWord("floorgrab 2", v) && !floorswap::ParseWord("myfloorswap 0", v) && v == 1 && !floorgrab::ParseWord("floorswap 1", g);
    Report("W5", "floorswap: on without a line; 0, 1, the bare word, never another's line", j && k && l && m && n, "%d %d %d %d %d", j, k, l, m, n);
}

void Natural() {
    twoholsters::Entry e;
    e.gun = true, e.slot = 0, e.alt = 1;
    const auto n = [&](unsigned carried, int current) { return twoholsters::Natural(e, carried, current); };
    Report("N1", "slot 0 empty: 0; 0 full and 1 empty: 1", n(0, -1) == 0 && n(2, 1) == 0 && n(1, 0) == 1, "%d %d %d", n(0, -1), n(2, 1), n(1, 0));
    Report("N2", "both full: the gun in the hands' slot if it's 1, else 0", n(3, 0) == 0 && n(3, 1) == 1 && n(3, 5) == 0, "%d %d %d", n(3, 0), n(3, 1), n(3, 5));
    e.alt = -1, e.slot = 1;
    Report("N3", "no other choice: the slot it names", n(3, 0) == 1 && n(0, 0) == 1, "%d %d", n(3, 0), n(0, 0));
}

void PlanRows() {
    auto in = Drop(3, 3, 0);
    in.on = false;
    auto p = twoholsters::Plan(in);
    Report("P1", "off: nothing written, the slots as the game has them", !p.write && p.gunSlot == 0 && p.slot[1] == 2, "%d %d %d", p.write, p.gunSlot, p.slot[1]);
    in = Drop(3, 3, 0), in.plain = false;
    const bool a = !twoholsters::Plan(in).write;
    in = Drop(3, 3, 0), in.launcher = true;
    const bool b = !twoholsters::Plan(in).write;
    in = Drop(3, 3, 0), in.entriesAll = 7;
    const bool c = !twoholsters::Plan(in).write;
    in = Drop(3, 3, 0), in.entry[1].gun = true;
    const bool d = !twoholsters::Plan(in).write;
    Report("P2", "the level's own, a launcher, more than is read, two guns: the game's way", a && b && c && d, "%d %d %d %d", a, b, c, d);
    p = twoholsters::Plan(Drop(3, 3, 0));
    Report("P3", "both rifles at the shoulders: into slot 5, nobody's moved", p.write && p.gunSlot == 5 && p.how == How::kEmpty, "slot %d (%s)", p.gunSlot, p.why);
    p = twoholsters::Plan(Drop(1, 1, 0));
    Report("P4", "one rifle: into slot 1, as the game", p.gunSlot == 1 && p.how == How::kEmpty, "slot %d", p.gunSlot);
    p = twoholsters::Plan(Drop(0x21, 0x20, 0));
    Report("P5", "a rifle on the floor (0), the launcher at its place (5): slot 1, the one on the floor lies on", p.gunSlot == 1, "slot %d", p.gunSlot);
    p = twoholsters::Plan(Drop(0x23, 0x22, 0));
    const auto q = twoholsters::Plan(Drop(0x23, 0x21, 0));
    Report("P6", "all three full: the one that lies gives its slot (0; and 1, though the game would take the shoulder's 0)",
           p.gunSlot == 0 && p.how == How::kLying && q.gunSlot == 1 && q.how == How::kLying && q.write, "slots %d %d", p.gunSlot, q.gunSlot);
    p = twoholsters::Plan(Drop(0x23, 0x23, 0));
    Report("P7", "all three hanging: told so, nothing written (hands.cpp's TakeFull takes nothing)", !p.write && p.how == How::kShoulder && p.gunSlot == 0, "slot %d (%s)", p.gunSlot, p.why);
    p = twoholsters::Plan(Drop(7, 7, 0));
    Report("P8", "the launcher under the rifle at the shoulder: the empty entry goes to slot 3, not its 2", p.gunSlot == 5 && p.slot[1] == 3, "slots %d %d", p.gunSlot,
           p.slot[1]);
    p = twoholsters::Plan(Drop(0x10F, 3, 0));
    const auto r = twoholsters::Plan(Drop(0x10F, 3, 0, false));
    Report("P9", "no empty slot for the empty entry: the game's way; with no empty entry: slot 5", !p.write && r.write && r.gunSlot == 5, "%d %d %d", p.write, r.write,
           r.gunSlot);
    int bad = 0, seen = 0;
    for (unsigned carried = 0; carried < 1024; ++carried)
        for (unsigned hung = 0; hung < 8; ++hung)
            for (int current = -1; current < 10; ++current) {
                const unsigned shoulder = ((hung & 1) ? 1u : 0) | ((hung & 2) ? 2u : 0) | ((hung & 4) ? 32u : 0);
                if (shoulder & ~carried)
                    continue;
                const auto x = twoholsters::Plan(Drop(carried, shoulder, current));
                ++seen;
                if (!x.write)
                    bad += x.how != How::kShoulder && (carried & 0x10C) != 0x10C;
                else
                    bad += ((shoulder >> x.gunSlot) & 1u) != 0 || (x.gunSlot != 0 && x.gunSlot != 1 && x.gunSlot != 5) || ((carried >> x.slot[1]) & 1u) != 0 ||
                           (x.how == How::kLying && (carried & 0x23) != 0x23) || x.slot[1] == x.gunSlot;
            }
    Report("P10", "every state: never a shoulder's slot, never a full one for the empty entry, a lying gun's only when none is empty", bad == 0, "%d of %d", bad, seen);
}

void MineRows() {
    twoholsters::Owned o;
    const twoholsters::Mine a{11, 0, 0xA0, 77}, b{12, 1, 0xB0, 78}, c{13, 5, 0xC0, 79};
    const bool in = twoholsters::Note(o, a) && twoholsters::Note(o, b) && twoholsters::Note(o, c);
    const bool twice = twoholsters::Note(o, a) || twoholsters::Note(o, twoholsters::Mine{14, 0, 1, 2}) || twoholsters::Note(o, twoholsters::Mine{15, 7, 1, 2});
    Report("M1", "three guns, one a slot, no key no record", in && !twice && o.n == 3, "%d", o.n);
    using twoholsters::End;
    const auto end = [&](uint32_t id, uint32_t kind, uint32_t drawn, int current) {
        twoholsters::Mine m = a;
        return twoholsters::EndOf(m, twoholsters::SlotNow{id, kind}, drawn, current, 1000);
    };
    Report("M2", "over as its slot holds another gun", end(0xA1, 78, 0, 1) == End::kGone, "-");
    Report("M3", "over as the game draws it; lies on while it's another's turn",
           end(0xA0, 77, 77, 0) == End::kDrawn && end(0xA0, 77, 78, 1) == End::kNone && end(0xA0, 77, 78, 0) == End::kNone, "-");
    twoholsters::Drop(o, twoholsters::FindBody(o, 12));
    Report("M4", "one taken up: the others stay", o.n == 2 && twoholsters::FindSlot(o, 1) < 0 && twoholsters::FindSlot(o, 5) == 1 && twoholsters::FindBody(o, 11) == 0,
           "%d", o.n);
}

void HandSlotRows() {
    twoholsters::g_on = false;
    const bool off = twoholsters::HandSlot(0, 5, true, true, true, 0) == 0;
    twoholsters::g_on = true;
    const bool five = twoholsters::HandSlot(0, 5, true, true, true, 0) == 5 && twoholsters::HandSlot(0, 5, true, false, false, 5) == 5;
    const bool not5 = twoholsters::HandSlot(1, 5, true, true, false, 1) == 1 && twoholsters::HandSlot(1, 5, false, true, true, 1) == 1 &&
                      twoholsters::HandSlot(0, 0, true, true, true, 5) == 0 && twoholsters::HandSlot(1, 5, true, false, false, 1) == 1;
    twoholsters::g_on = false;
    Report("K1", "off: never slot 5", off, "-");
    Report("K2", "the game's current slot 5 with the gun drawn there, and through a frame with none drawn", five, "-");
    Report("K3", "another gun drawn (a switch under way), the launcher's slot, another slot current: as before", not5, "-");
}

// Rock's hands with the M416 (0) at the right shoulder and an AN-94 (1) in the right hand, held up at p, then let go of.
Sim AtFull(bool two, const float* p) {
    Sim s = An94InRight();
    s.set.two = two;
    s.st.home[0].role = Role::kPrimary;
    s.Move(1, p);
    s.Run(0.3f);
    s.events.clear(), s.falls = s.stows = 0;
    LetGo(s, 1);
    return s;
}
void HolsterRows() {
    {
        const Sim on = AtFull(true, kRS), off = AtFull(false, kRS);
        const Event* e = on.Find(What::kStowRefused);
        Report("S1", "a gun let go of at a full shoulder falls to the floor, said; off: it stays in the hand",
               on.falls == 1 && on.holder == Holder::kLoose && e && e->why == Why::kTaken && !e->kept && off.falls == 0 && off.holder == Holder::kHeld, "falls %d/%d", on.falls,
               off.falls);
    }
    {
        const Sim on = AtFull(true, kLS);
        Report("S2", "at the empty one it's put away", on.stows == 1 && Hung(on, 1) == Place::kLeftShoulder, "stows %d at %s", on.stows, Name(Hung(on, 1)));
    }
    {
        int fell = 0, kept = 0;
        for (int two = 0; two < 2; ++two) {  // swung at the right shoulder, let go of 10 cm short of it
            Sim s = An94InRight();
            s.set.two = two != 0;
            s.st.home[0].role = Role::kPrimary;
            const float from[3] = {kRS[0], kRS[1] - 0.02f, kRS[2] + 0.45f};
            for (int k = 0; k < 40 && s.holder == Holder::kHeld; ++k) {
                const float z = from[2] - 1.2f * kDt * static_cast<float>(k);
                s.MoveTo(1, from[0], from[1], z, 0.0f, 0.0f, -1.2f);
                if (z < kRS[2] + 0.30f)
                    s.hand[1].squeeze = 0.0f;
                s.Step();
            }
            s.Run(0.2f);
            (two ? fell : kept) = two ? s.holder == Holder::kLoose : s.holder == Holder::kHeld;
        }
        Report("S3", "swung at a full shoulder it falls too (off: kept)", fell && kept, "%d %d", fell, kept);
    }
    {
        for (int two = 0; two < 2; ++two) {
            Sim s = An94InRight();
            s.set.two = two != 0;
            s.st.home[0].role = Role::kNone;
            Away& w = s.st.away[0];
            w.on = true, w.slot = 0, w.kind = 0x999, w.entity = 0x5000, w.role = Role::kPrimary;
            int away = -1;
            Why why = Why::kNothing;
            const Place to = StowTo(s.set, s.slots, s.st, 1, Place::kRightShoulder, nullptr, &why, nullptr, &away);
            Report(two ? "S4" : "S4b", two ? "a shoulder's gun out in a pickup keeps its shoulder" : "off: the newer word wins it, as before",
                   two ? to == Place::kNone && why == Why::kTaken && away == 0 : to == Place::kRightShoulder, "%s", Name(to));
        }
    }
    {
        Sim s = HandRock();
        s.set.two = true;
        s.slots[5] = SlotIn{};
        s.slots[5].carried = s.slots[5].known = true, s.slots[5].id = 0x5150, s.slots[5].kind = 0x515;
        const Place l = StowTo(s.set, s.slots, s.st, 5, Place::kLeftShoulder);
        s.st.home[0].role = Role::kNone;
        const Place r = StowTo(s.set, s.slots, s.st, 5, Place::kRightShoulder);
        s.st.home[0].role = Role::kPrimary;
        const Place full = StowTo(s.set, s.slots, s.st, 5, Place::kRightShoulder);
        s.slots[5].launcher = true;
        const Role launcher = KitRole(s.slots, s.set, 5);
        Report("S5", "a rifle in slot 5: on either shoulder, never a full one; a launcher there as ever",
               l == Place::kLeftShoulder && r == Place::kRightShoulder && full == Place::kNone && launcher == Role::kLauncher, "%s %s %s", Name(l), Name(r), Name(full));
    }
    {
        for (int two = 0; two < 2; ++two) {  // the M416 dropped in front, a second rifle at the left shoulder drawn by the right hand
            Sim s = HandRock();
            s.set.two = two != 0;
            s.slots[1].carried = s.slots[1].known = true, s.slots[1].id = 0x111, s.slots[1].kind = 0x11;
            s.st.home[1].role = Role::kSecondary;
            s.st.memo[0] = Memo{};
            LetGo(s, 1);
            s.Run(0.5f);
            s.Move(1, kLS);
            s.Run(0.3f);
            s.hand[1].squeeze = 1.0f;
            s.Run(0.2f);
            Report(two ? "S6" : "S6b", two ? "with your own gun on the floor another is drawn from its shoulder" : "off: take that one first, as before",
                   (s.Keys(1) > 0) == (two != 0), "%d keys", s.Keys(1));
        }
    }
    {
        Sim s = An94InRight();
        s.set.two = true;
        s.st.home[0].role = Role::kPrimary;
        s.MoveTo(1, kRS[0], kRS[1], kRS[2] + 0.05f);
        s.Run(0.3f);
        s.hand[1].seen = Seen::kNone;
        s.Run(0.1f);
        LetGo(s, 1);
        s.Run(0.3f);
        Report("S7", "a hand just out of sight that lets go at a full shoulder: it falls, as anywhere", s.falls == 1 && s.stows == 0, "falls %d", s.falls);
    }
}

// One hand by a rifle lying flat along x at the floor; squeezed after 0.2 s. grab: floorgrab's reach; own: the player's own lying gun, else the game's.
struct Taken {
    int at = -1;       // frame of the take after the squeeze
    int held = -1;     // ... and of the gun in the hand (own)
    bool magnet = false;
};
Taken Reach(float up, float side, bool grab, float down, bool lowered, bool own) {
    grasp::State st;
    st.holder = grasp::Holder::kLoose, st.trigger = -1, st.barrel = -1;
    Taken out;
    for (int k = 0; k < 60; ++k) {
        grasp::Frame f;
        f.dt = kDt, f.enabled = true, f.magnet = true, f.haveGun = false;
        const float lie[12] = {0, 0, 1, 0, 1, 0, 0, 0, 0, 1, 0, -0.5f};
        for (int i = 0; i < 3; ++i) {
            const float lo[3] = {-0.03f, -0.1f, -0.2f}, hi[3] = {0.03f, 0.1f, 0.7f};
            f.boxMin[i] = f.candidates[0].boxMin[i] = lo[i], f.boxMax[i] = f.candidates[0].boxMax[i] = hi[i];
        }
        std::memcpy(own ? f.lyingRoom : f.candidates[0].room, lie, sizeof(lie));
        f.lying = f.lyingResting = own, f.candidateCount = own ? 0 : 1;
        if (grab) {
            const auto o = floorgrab::Reach(down);
            f.pickReach = o.pick, f.magnetSphere = o.sphere, f.magnetDown = o.down, f.magnetUp = o.up, f.magnetWiden = o.widen, f.worldGlide = floorgrab::kArrive;
            f.magnet = o.down > 0.0f;
        }
        auto& h = f.hand[1];
        h.tracked = h.own = h.read = h.settled = true, h.reachDown = lowered;
        const float pose[12] = {1, 0, 0, 0.2f, 0, 1, 0, 0.03f + up, 0, 0, 1, -0.5f + 0.1f + side};
        std::memcpy(h.pose, pose, sizeof(pose));
        h.squeeze = k >= 15 ? 1.0f : 0.0f;
        const auto r = grasp::Update(f, st);
        if (out.at < 0 && (r.pickedUp == 1 || r.reachedFor == 1))
            out.at = k - 15, out.magnet = r.magnet;
        if (out.held < 0 && r.arrived == 1)
            out.held = k - 15;
    }
    return out;
}
void Touch() {
    for (int own = 0; own < 2; ++own) {
        const char* what = own ? "your own" : "the game's";
        const Taken far1 = Reach(0.20f, 0.0f, true, 1.2f, false, own != 0), near1 = Reach(0.08f, 0.0f, true, 1.2f, false, own != 0);
        const Taken before = Reach(0.20f, 0.0f, false, 1.2f, false, own != 0);
        Report(own ? "G1b" : "G1", "not from 20 cm; at 8 cm, the squeeze's own frame (off: from 20 cm)", far1.at < 0 && near1.at == 0 && before.at == 0, "%s: %d %d %d", what,
               far1.at, near1.at, before.at);
        const Taken low = Reach(0.70f, 0.05f, true, 1.2f, true, own != 0), wide = Reach(0.70f, 0.60f, true, 1.2f, true, own != 0),
                    none = Reach(0.70f, 0.05f, true, 0.0f, true, own != 0);
        Report(own ? "G2b" : "G2", "a hand lowered beside the body, the gun 70 cm under it: taken; 60 cm to its side: not", low.at == 0 && wide.at < 0, "%s: %d %d", what, low.at,
               wide.at);
        Report(own ? "G3b" : "G3", "\"floorgrab 1 0\": by touch alone", none.at < 0, "%s: %d", what, none.at);
        if (own) {
            const Taken was = Reach(0.70f, 0.05f, false, 1.2f, true, true);
            Report("G4", "in the hand within 3 frames of the squeeze, from under a lowered hand too (off: it flew in)",
                   near1.held > 0 && near1.held <= 3 && low.held > 0 && low.held <= 3 && was.held > 8, "%d %d, before %d frames", near1.held, low.held, was.held);
        }
    }
    int bad = 0;
    for (int i = 0; i < 30; ++i) {  // with the word off the glides are as they were: worldGlide 0 bit for bit
        const Taken a = Reach(0.02f * static_cast<float>(i), 0.0f, false, 1.2f, i % 2 != 0, true);
        bad += a.at >= 0 && a.held - a.at < 8;
    }
    Report("G5", "off: every glide as long as before", bad == 0, "%d short", bad);
}

void Shown() {
    const float from[12] = {0, 0, 1, 0.3f, 1, 0, 0, 0.0f, 0, 1, 0, -0.5f};
    const float to[12] = {1, 0, 0, 0.2f, 0, 1, 0, 0.7f, 0, 0, 1, -0.4f};
    float out[12];
    const bool a = floorgrab::Lift(from, to, 0.0f, out) && std::memcmp(out, from, sizeof(out)) == 0;
    const bool b = floorgrab::Lift(from, to, floorgrab::kLift, out) && std::memcmp(out, to, sizeof(out)) == 0;
    Report("L1", "starts where it lay, is on the hold after its time", a && b, "%d %d", a, b);
    std::mt19937 rng(5);
    std::uniform_real_distribution<float> u(-3.14f, 3.14f);
    float worst = 0.0f, det = 1.0f;
    for (int n = 0; n < 4000; ++n) {
        float m[2][12];
        for (auto& x : m) {
            const float ca = std::cos(u(rng)), p = u(rng), q = u(rng), y = u(rng);
            (void)ca;
            const float cy = std::cos(y), sy = std::sin(y), cp = std::cos(p), sp = std::sin(p), cr = std::cos(q), sr = std::sin(q);
            const float r[9] = {cy * cr + sy * sp * sr, -cy * sr + sy * sp * cr, sy * cp, cp * sr, cp * cr, -sp, -sy * cr + cy * sp * sr, sy * sr + cy * sp * cr, cy * cp};
            for (int i = 0; i < 3; ++i)
                x[i * 4] = r[i * 3], x[i * 4 + 1] = r[i * 3 + 1], x[i * 4 + 2] = r[i * 3 + 2], x[i * 4 + 3] = u(rng) * 0.2f;
        }
        if (!floorgrab::Lift(m[0], m[1], floorgrab::kLift * 0.01f * static_cast<float>(n % 100), out)) {
            worst = 9.0f;
            continue;
        }
        for (int i = 0; i < 3; ++i)
            for (int k = 0; k < 3; ++k) {
                const float d = out[i] * out[k] + out[4 + i] * out[4 + k] + out[8 + i] * out[8 + k] - (i == k ? 1.0f : 0.0f);
                worst = std::max(worst, std::fabs(d));
            }
        det = std::min(det, out[0] * (out[5] * out[10] - out[6] * out[9]) - out[1] * (out[4] * out[10] - out[6] * out[8]) + out[2] * (out[4] * out[9] - out[5] * out[8]));
    }
    Report("L2", "square and never inside out on the way, any turn to any other", worst < 1e-3f && det > 0.99f, "%.5f, %.3f", worst, det);
    float bad[12];
    std::memcpy(bad, to, sizeof(bad));
    bad[7] = kNaN;
    Report("L3", "a number that isn't one: nothing shown", !floorgrab::Lift(from, bad, 0.05f, out) && !floorgrab::Lift(bad, to, 0.05f, out), "-");
    const float gripA[3] = {0.0f, -0.05f, -0.1f}, gripB[3] = {0.01f, -0.09f, 0.2f};
    float hold[12];
    const bool ok = floorgrab::HoldFor(from, gripB, gripA, hold);
    float pa[3], pb[3], off = 0.0f;
    for (int r = 0; r < 3; ++r) {
        pa[r] = from[r * 4] * gripA[0] + from[r * 4 + 1] * gripA[1] + from[r * 4 + 2] * gripA[2] + from[r * 4 + 3];
        pb[r] = hold[r * 4] * gripB[0] + hold[r * 4 + 1] * gripB[1] + hold[r * 4 + 2] * gripB[2] + hold[r * 4 + 3];
        off = std::max(off, std::fabs(pa[r] - pb[r]));
    }
    Report("L4", "another gun's grip goes where the last one's was in the hand", ok && off < 1e-5f, "%.6f m", off);
    using floorgrab::Show;
    Report("L5", "shown by its kept draws; else at level 2 by its body, only with its pickup kept as it is and the hook in",
           floorgrab::ShowOf(1, true, false, false) == Show::kKept && floorgrab::ShowOf(1, false, true, true) == Show::kNothing &&
               floorgrab::ShowOf(2, false, true, true) == Show::kFloor && floorgrab::ShowOf(2, false, false, true) == Show::kNothing &&
               floorgrab::ShowOf(2, false, true, false) == Show::kNothing && floorgrab::ShowOf(0, true, true, true) == Show::kNothing,
           "-");
}

// ---- F: every slot full (floorswap.h) ----
struct Seen {
    unsigned long long asked = 0, bare = 0, over = 0;  // ms of the first ask, of its copy's end and of its record's (0 never)
    int asks = 0;
    const char* why = "";
};
// A gun given up at t = 1000: shown till shownTo, at rest from restsAt, the game's own till gamesTo, in its pickup late ms after it was asked for (settled as
// told; by itself at 3 s), its own body drawn from drawnFrom ms after that, twice a frame; 72 frames a second.
Seen Give(unsigned long long shownTo, unsigned long long restsAt, unsigned long long gamesTo, int settled, unsigned long long late, unsigned long long drawnFrom, bool copy = true,
          bool counted = true, unsigned long long to = 20000) {
    floorswap::State s;
    s.at = 1000;
    Seen o;
    unsigned long long in = 0;
    unsigned drawn = 0;
    for (int f = 0;; ++f) {
        const unsigned long long t = 1000 + f * 1000ull / 72;
        if (t > to)
            return o;
        if (!in && ((o.asked && t >= o.asked + late) || t >= 4000))
            in = t;
        if (in && counted && t >= in + drawnFrom)
            drawn += 2;
        floorswap::Now n;
        n.now = t, n.shown = t < shownTo, n.copy = copy, n.rests = t >= restsAt, n.games = t < gamesTo, n.settled = in ? settled : 0, n.counted = counted, n.drawn = drawn;
        const floorswap::Next r = floorswap::Step(s, n);
        if (r.ask && !o.asked)
            o.asked = t;
        o.asks += r.ask;
        if (r.bare && !o.bare)
            o.bare = t, o.why = r.why, copy = false;
        if (r.over) {
            o.over = t;
            return o;
        }
    }
}
void Swaps() {
    floorswap::AskIn in{true, true, true, true, true};
    const auto of = [&] { return floorswap::Of(in); };
    bool all = of().swap && of().keep;
    in.carry = false, all = all && of().swap && !of().keep, in.carry = true;
    for (bool* part : {&in.ready, &in.lying, &in.drop, &in.restEmpty})
        *part = false, all = all && !of().swap && !of().keep, *part = true;
    Report("F1", "a swap: all of it or none; its body kept where it can be carried", all, "%d", all);
    // As day-1-rest's take: the hand done 0.6 s on, the gun lying still.
    const Seen a = Give(1600, 0, 1590, 1, 20, 90);
    Report("F2", "its pickup asked for as the hand is done, its copy gone 60 ms after its own body is first drawn there",
           a.asked >= 1600 && a.asked < 1616 && a.bare >= a.asked + 20 + 90 + floorswap::kSeenMs && a.bare < a.asked + 20 + 90 + floorswap::kSeenMs + 45 && a.over == a.bare &&
               std::strstr(a.why, "drawn there"),
           "asked %llu, gone %llu: %s", a.asked, a.bare, a.why);
    const Seen falls = Give(1300, 2000, 1290, 1, 20, 90), slides = Give(1300, 99999, 1290, 1, 20, 90), shown = Give(9000, 0, 1290, 1, 20, 90);
    Report("F3", "falling still as the hand is done: waited for till it lies, 1.2 s at most; and 2.5 s since the swap at most, whatever is shown",
           falls.asked >= 2000 && falls.asked < 2015 && slides.asked >= 1300 + floorswap::kFallMs && slides.asked < 1330 + floorswap::kFallMs &&
               shown.asked >= 1000 + floorswap::kMostMs && shown.asked < 1015 + floorswap::kMostMs && slides.over && shown.over,
           "%llu, %llu, %llu", falls.asked, slides.asked, shown.asked);
    const Seen games = Give(1000, 0, 3000, 1, 0, 0);
    Report("F4", "never taken out while it's the game's own gun lying", games.bare >= 3000 && games.bare < 3015 && games.over == games.bare, "gone %llu", games.bare);
    const Seen unseen = Give(1300, 0, 1290, 1, 20, 99999), blind = Give(1300, 0, 1290, 1, 20, 0, true, false);
    Report("F5", "nobody looks there: 10 s on; its draws not counted: 0.3 s on",
           unseen.bare >= unseen.asked + 20 + floorswap::kUnseenMs && unseen.bare < unseen.asked + 60 + floorswap::kUnseenMs && blind.bare >= blind.asked + 20 + floorswap::kBlindMs &&
               blind.bare < blind.asked + 60 + floorswap::kBlindMs && unseen.over == unseen.bare && blind.over == blind.bare,
           "%llu, %llu", unseen.bare - unseen.asked, blind.bare - blind.asked);
    const Seen there = Give(1300, 0, 1290, 2, 20, 99999), none = Give(1300, 0, 1290, -1, 20, 99999), bare = Give(1300, 99999, 1290, 1, 20, 99999, false);
    const auto late0 = [](const Seen& x) { return x.over >= x.asked + 20 + floorswap::kBlindMs && x.over < x.asked + 60 + floorswap::kBlindMs; };
    Report("F6", "in the pickup where the taken one lay, or in none: its copy gone at once, all done 0.3 s on; so too with no copy of it",
           there.bare && there.bare < there.asked + 40 && std::strstr(there.why, "taken") && late0(there) && none.bare && none.bare < none.asked + 40 && late0(none) &&
               bare.asked < 1315 && late0(bare),
           "%llu %llu %llu, over %llu %llu %llu", there.bare - there.asked, none.bare - none.asked, bare.bare - bare.asked, there.over - there.asked, none.over - none.asked,
           bare.over - bare.asked);
    const Seen late = Give(1300, 0, 1290, 1, 99999, 90);
    Report("F7", "not in its pickup yet: asked for each frame till it is", late.asks > 100 && late.over, "%d asks", late.asks);
}

// The game's take as read, on made-up guns: every gun is somewhere at every moment.
void Random() {
    std::mt19937 rng(20261221);
    const auto dice = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    int lost = 0, moved = 0, shared = 0, thirds = 0, takes = 0, away = 0;
    for (int run = 0; run < 200; ++run) {
        int slot[10] = {};          // the gun in each slot (0 none)
        int shoulder[2] = {};       // ... at each shoulder
        std::vector<int> floor;     // in the game's pickups
        int hand = 0, next = 1, current = 0, all = 0;
        slot[0] = next++, slot[1] = next++, slot[5] = dice(2) ? next++ : 0, slot[2] = dice(2) ? 900 : 0;
        hand = slot[0], shoulder[1] = slot[1];
        for (int k = 0; k < 6; ++k)
            floor.push_back(next++);
        all = next - 1;
        const auto slotOf = [&](int gun) { return gun == slot[0] ? 0 : gun == slot[1] ? 1 : gun == slot[5] ? 5 : -1; };
        for (int step = 0; step < 100; ++step) {
            const int what = dice(4);
            if (hand && what == 0) {
                hand = 0;  // (dropped: it lies, its slot its own)
            } else if (hand && what == 1) {
                const int s = dice(2);
                if (!shoulder[s])
                    shoulder[s] = hand;
                hand = 0;  // (a full one: it falls)
            } else if (!hand && what == 2) {
                const int s = dice(2);
                if (shoulder[s] && slotOf(shoulder[s]) >= 0)
                    hand = shoulder[s], current = slotOf(hand), shoulder[s] = 0;
            } else if (!hand && what == 3 && !floor.empty()) {
                ++takes;
                const int f = dice(static_cast<int>(floor.size()));
                unsigned carried = 0, hung = 0;
                for (int k = 0; k < 10; ++k)
                    carried |= slot[k] ? 1u << k : 0u;
                for (const int g : shoulder)
                    if (g && slotOf(g) >= 0)
                        hung |= 1u << slotOf(g);
                const auto p = twoholsters::Plan(Drop(carried, hung, current));
                const int before[2] = {shoulder[0], shoulder[1]};
                const int gone = slot[p.gunSlot];
                const int taken = floor[static_cast<size_t>(f)];
                slot[p.gunSlot] = taken;
                if (gone)
                    floor[static_cast<size_t>(f)] = gone;
                else
                    floor.erase(floor.begin() + f);
                if (slot[p.slot[1]])
                    ++lost;  // (the empty entry took the launcher under a rifle)
                hand = taken, current = p.gunSlot;
                thirds += p.gunSlot == 5;
                away += p.how == How::kShoulder;
                moved += (gone && (gone == before[0] || gone == before[1])) ? 1 : 0;
            }
            shared += shoulder[0] && shoulder[0] == shoulder[1];
            int have = static_cast<int>(floor.size()) + (slot[0] != 0) + (slot[1] != 0) + (slot[5] != 0);
            lost += have != all;
        }
    }
    Report("E1", "no gun lost, none on two shoulders, a shoulder's gun moved by a take never", !lost && !moved && !shared && !away && thirds > 100, "%d takes, %d into slot 5; %d %d %d %d",
           takes, thirds, lost, moved, shared, away);
}

}  // namespace

// Buttons to a third gun, X held, a record's end, two of a kind, a key let pass, the lowered hand.
void Reviewed() {
    using twoholsters::End;
    using twoholsters::SlotNow;
    twoholsters::g_on = true;
    // Every gun comes up by a button: slots 0, 1 and 5 in turn, by the D-pad's picks and by Y alone.
    {
        int bad = 0;
        for (int first = 0; first < 2; ++first)  // (slot 1's gun a launcher or not; known or not)
            for (int known = 0; known < 2; ++known)
                for (unsigned carried = 0; carried < 4; ++carried) {
                    const bool c0 = carried & 1, c1 = (carried & 2) != 0;
                    const int pick = slotkeys::LauncherPickSlot(c1, known != 0, first != 0, false, true);
                    bad += pick != 5;
                    for (int from : {0, 1, 5, 7}) {
                        unsigned got = 0;
                        int slot = from;
                        bool toggle = true;
                        for (int press = 0; press < 4; ++press) {
                            slot = slotkeys::NotEmptySlot(slotkeys::SwapSlot(slot, pick, c1, toggle), c0, true);
                            toggle = slot == 0;
                            got |= 1u << slot;
                        }
                        const unsigned all = (c0 ? 1u : 0) | (c1 ? 2u : 0) | 32u;
                        bad += (got & all) != all || (got & ~all) != 0;
                    }
                }
        const bool was = slotkeys::LauncherPickSlot(true, true, false, false) == 1 && slotkeys::LauncherPickSlot(true, true, false, true) == 5 &&
                         slotkeys::NotEmptySlot(0, false, false) == 0;
        Report("B1", "a gun in slot 5 and those in 0 and 1 all come up by one button in turn; without one as before", bad == 0 && was, "%d, %d", bad, was);
    }
    // The game's own take (X held) of a drop, and what a take can't go anywhere else for.
    {
        const int a = twoholsters::TakesOffShoulder(Drop(3, 3, 5)), b = twoholsters::TakesOffShoulder(Drop(3, 2, 0)), c = twoholsters::TakesOffShoulder(Drop(3, 1, 1)),
                  d = twoholsters::TakesOffShoulder(Drop(1, 1, 0));
        auto off = Drop(3, 3, 0), placed = Drop(3, 3, 0);
        off.on = false, placed.plain = false;
        Report("X1", "X held: slot 0's shoulder with the third gun in the hands is told; the hands' own slot, an empty one, off, the level's own aren't",
               a == 0 && b == -1 && c == -1 && d == -1 && twoholsters::TakesOffShoulder(off) == -1 && twoholsters::TakesOffShoulder(placed) == -1, "%d %d %d %d", a, b, c, d);
        auto l = Drop(0x23, 0x20, 0, false);
        l.launcher = true, l.entry[0].slot = 5, l.entry[0].alt = -1;
        const auto refused = twoholsters::Plan(l);
        l.shoulder = 0;
        const auto goes = twoholsters::Plan(l);
        const auto spare = twoholsters::Plan(Drop(0x12F, 0x23, 0));
        Report("X2", "a launcher's drop whose own slot hangs, or no slot for the empty entry with all hanging: not taken; else its own way",
               refused.how == How::kShoulder && goes.how == How::kGame && !goes.write && spare.how == How::kShoulder, "%d %d %d", static_cast<int>(refused.how),
               static_cast<int>(goes.how), static_cast<int>(spare.how));
        int bad = 0;
        for (unsigned carried = 0; carried < 1024; ++carried)
            for (unsigned hung = 0; hung < 8; ++hung)
                for (int current = -1; current < 10; ++current)
                    for (int kind = 0; kind < 3; ++kind) {
                        const unsigned shoulder = ((hung & 1) ? 1u : 0) | ((hung & 2) ? 2u : 0) | ((hung & 4) ? 32u : 0);
                        if (shoulder & ~carried)
                            continue;
                        auto in = Drop(carried, shoulder, current);
                        in.launcher = kind == 1;
                        if (kind == 2)
                            in.entriesAll = 7;
                        const auto x = twoholsters::Plan(in);
                        for (int e = 0; e < 2; ++e)
                            bad += x.how != How::kShoulder && x.slot[e] >= 0 && ((shoulder >> x.slot[e]) & 1u) != 0;
                    }
        Report("X3", "every state of a drop: a take that goes ahead never touches a gun at a holster", bad == 0, "%d", bad);
    }
    // The level's own, none of its flags: out of a shoulder's slot wherever another can be had, never refused.
    {
        int bad = 0, moved = 0;
        for (unsigned carried = 0; carried < 1024; ++carried)
            for (unsigned hung = 0; hung < 8; ++hung)
                for (int current = -1; current < 10; ++current) {
                    const unsigned shoulder = ((hung & 1) ? 1u : 0) | ((hung & 2) ? 2u : 0) | ((hung & 4) ? 32u : 0);
                    if (shoulder & ~carried)
                        continue;
                    auto in = Drop(carried, shoulder, current), off = in;
                    in.plain = false, in.placed = true, off.on = false;
                    const auto x = twoholsters::Plan(in), was = twoholsters::Plan(off);
                    const auto takes = [&](const twoholsters::PlanOut& p) {
                        return ((shoulder >> p.slot[0]) & 1u) != 0 || ((shoulder >> p.slot[1]) & 1u) != 0;
                    };
                    bad += x.how == How::kShoulder;                                                     // (never refused)
                    bad += !takes(was) && (x.write || x.gunSlot != was.gunSlot);                        // (as the game has it when it harms nothing)
                    bad += takes(x) && (shoulder & 0x23) != 0x23 && (carried & 0x10C) != 0x10C;         // (a slot was to be had)
                    moved += takes(was) && !takes(x);
                }
        Report("X4", "the level's own: moved off a shoulder's slot where it can be, never refused, else the game's way", bad == 0 && moved > 0, "%d, %d moved", bad, moved);
    }
    // A record's end.
    {
        twoholsters::Mine m{11, 0, 0xA0, 77};
        bool ok = twoholsters::EndOf(m, SlotNow{}, 0, 5, 1000) == End::kNone && twoholsters::EndOf(m, SlotNow{}, 0, 5, 1400) == End::kNone &&
                  twoholsters::EndOf(m, SlotNow{0xA0, 77}, 0, 5, 1450) == End::kNone && twoholsters::EndOf(m, SlotNow{}, 0, 5, 1900) == End::kNone &&
                  twoholsters::EndOf(m, SlotNow{0xA9, 0}, 0, 5, 2300) == End::kNone && twoholsters::EndOf(m, SlotNow{}, 0, 5, 2400) == End::kGone;
        Report("M5", "a slot not read for a moment ends nothing; half a second does", ok, "-");
        m = twoholsters::Mine{11, 0, 0xA0, 77};
        ok = twoholsters::EndOf(m, SlotNow{0xA1, 77}, 0, 5, 1000) == End::kNone && m.id == 0xA1 && twoholsters::EndOf(m, SlotNow{0xA1, 77}, 0, 5, 9000) == End::kNone;
        Report("M6", "the game makes the same gun afresh: it lies on", ok, "%X", m.id);
        twoholsters::Mine told{11, 0, 0xA0, 77}, late{11, 0, 0xA0, 77}, rounds{11, 0, 0xA0, 77};
        ok = twoholsters::EndOf(told, SlotNow{0xA0, 77, true}, 0, 5, 1000) == End::kNone && twoholsters::EndOf(told, SlotNow{0xA1, 77}, 0, 5, 1014) == End::kGone &&
             twoholsters::EndOf(late, SlotNow{0xA1, 77}, 0, 5, 1000) == End::kNone && twoholsters::EndOf(late, SlotNow{0xA1, 77, true}, 0, 5, 1014) == End::kGone &&
             twoholsters::EndOf(rounds, SlotNow{0xA0, 77, true}, 0, 5, 1000) == End::kNone && twoholsters::EndOf(rounds, SlotNow{0xA0, 77}, 0, 5, 3000) == End::kNone;
        Report("M7", "a take put another of its kind there: over, told before or after the slot is read; a take of its rounds alone: no end", ok, "-");
    }
    // Two of a kind: one on the floor in slot 0, the other taken into 5.
    {
        const bool waits = twoholsters::SwitchAwaited(77, 77, 0, 5) && twoholsters::SwitchAwaited(77, 77, -1, 5);
        const bool comes = !twoholsters::SwitchAwaited(77, 77, 5, 5) && !twoholsters::SwitchAwaited(78, 77, 0, 5) && !twoholsters::SwitchAwaited(0, 0, 0, 5) &&
                           !twoholsters::SwitchAwaited(77, 77, 0, 2);
        twoholsters::Mine m{11, 0, 0xA0, 77};
        const bool lies = twoholsters::EndOf(m, SlotNow{0xA0, 77}, 77, 5, 1000) == End::kNone;
        Report("M8", "the second of a kind arrives only with the game's switch to it; the first lies on", waits && comes && lies, "%d %d %d", waits, comes, lies);
    }
    // One of yours taken up, its key let pass by the game.
    {
        unsigned long long pressed = 0;
        int presses = 0, at = 0;
        for (int ms = 0; ms < 1500; ms += 14)
            if (twoholsters::PressAgain(5000, pressed, 1, 0, ms > 700, 5000 + ms))
                ++presses, at = ms;
        const bool none = !twoholsters::PressAgain(9000, pressed, 0, 0, true, 9800) && !twoholsters::PressAgain(9000, pressed, -1, 0, true, 9800);
        twoholsters::Mine m{11, 0, 0xA0, 77};
        m.takenAt = 5000;
        const bool waits = !twoholsters::LiesAgain(m, 6500), lies = twoholsters::LiesAgain(m, 6700) && !m.takenAt && !twoholsters::LiesAgain(m, 6800);
        Report("M9", "its key once more, one time, never while it could do harm; never up: it lies, to be taken again", presses == 1 && at > 700 && at < 730 && none && waits && lies,
               "%d at %d", presses, at);
    }
    twoholsters::g_on = false;
    // The lowered hand: its arm down at its length, the gun right under it.
    {
        const float neck[3] = {0, 1.0f, 0}, hangs[3] = {0.19f, 0.42f, 0.02f}, half[3] = {0.25f, 0.56f, 0.15f};
        floorgrab::g_level = 1;
        const bool on = floorgrab::ArmOut(hangs, neck) && !floorgrab::ArmOut(half, neck);
        floorgrab::g_level = 0;
        const bool off = floorgrab::ArmOut(half, neck);
        const Taken under = Reach(1.10f, 0.15f, true, 1.2f, true, false), side = Reach(1.10f, 0.30f, true, 1.2f, true, false), near2 = Reach(0.25f, 0.16f, true, 1.2f, true, false);
        Report("G6", "the arm let down at its length, not on the way; 1.1 m under it from 15 cm aside, not 30; 25 cm above not from 16 aside",
               on && off && under.at == 0 && side.at < 0 && near2.at < 0, "%d %d; %d %d %d", on, off, under.at, side.at, near2.at);
        // The tick: once on coming to a gun, not for a tremble at its edge nor for one just let go of there; again after a while away; off: none.
        const auto ticks = [](int level, bool heldFirst) {
            floorgrab::g_level = level;
            floorgrab::TickState t;
            int n = 0;
            unsigned long long ms = 1000;
            for (; heldFirst && ms < 1500; ms += 14)
                n += floorgrab::Tick(t, true, true, ms);
            for (int i = 0; i < 40; ++i, ms += 14)
                n += floorgrab::Tick(t, i % 3 != 0, false, ms);  // (trembling at the edge)
            for (int i = 0; i < 40; ++i, ms += 14)
                n += floorgrab::Tick(t, false, false, ms);
            const int first = n;
            for (int i = 0; i < 10; ++i, ms += 14)
                n += floorgrab::Tick(t, true, false, ms);
            floorgrab::g_level = 0;
            return first * 10 + n;
        };
        const int come = ticks(1, false), let = ticks(1, true), none = ticks(0, false);
        Report("G7", "a tick as the hand comes to a gun: one, not at once for one just let go of there, again after a while away; off none", come == 12 && let == 1 && none == 0,
               "%d %d %d", come, let, none);
    }
}

int main() {
    g_counted = g_failed = 0;
    Words();
    Natural();
    PlanRows();
    MineRows();
    HandSlotRows();
    HolsterRows();
    Touch();
    Shown();
    Swaps();
    Random();
    Reviewed();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
