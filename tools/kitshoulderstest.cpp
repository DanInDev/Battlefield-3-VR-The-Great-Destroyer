// A script's kit onto the shoulders (src/kitshoulders.h; holster.h as hands.cpp runs it), without the game, weapon.txt "kitshoulders 1" and "twoholsters 1":
//   W1      the word
//   K1-K9   Kaffarov, each of its script's swaps: the jump's PP-2000; the sniper's case (the PP-2000 in the hand, on its shoulder, moved to the left one,
//           lying on the floor); the car's MP-443 and back; the pool house's M82A3 (the AEK-971 in the hand, on its shoulder; the Saiga 12K in the hand);
//           the pool, where all goes; Blackburn's M416
//   M1-M9   the other missions' (docs/research/missions): one table, each with the gun before in the hand and on its shoulder
//   B1      a gun given back after the roof's AT4 stays at its shoulder, as ever
//   H1-H6   whose hand: the one he holds his guns with (a left hander's the left), the other if that one isn't seen or has something in it; the line's word
//   O1      the word off: each of them exactly as "kitguns none" has it
//   R1      20000 random gifts, switches, put-aways and draws: never two guns on a shoulder, no kit's gun without one while one is free, the one the game
//           draws as it gives it always in the hand
// holstertest.cpp is compiled into it for its script (its soldier, slots, hands and grasp). Usage: kitshoulderstest. The exit code is the failed checks.

#define main HolsterTestMain
#include "holstertest.cpp"
#undef main

#include <random>

#include "../src/kitshoulders.h"

namespace kits {
namespace shoulders {

Settings Words(bool on) {
    Settings s;
    s.two = true;
    kitshoulders::g_on.store(on);
    kitshoulders::Apply(s);
    return s;
}

enum class Before { kHeld, kStowed, kLeft, kLying };  // the gun of the slot as the kit comes: in the hand, on its shoulder, on the left one, on the floor

// A soldier with one gun or two, past a new life's first seconds.
Sim Soldier(bool on, uint32_t kind0, const char* name0, uint32_t kind1 = 0, const char* name1 = "") {
    Sim s;
    s.set = Words(on);
    NoSlots(s);
    Gun(s, 0, kind0 * 16u + 1u, kind0, name0, true);
    if (kind1)
        Gun(s, 1, kind1 * 16u + 2u, kind1, name1, true);
    Gear(s, 7, 0xC031, kMachete, "Machete");
    Draws(s, 0);
    s.Run(20.0f);
    Grip(s, 1);
    return s;
}

void Now(Sim& s, Before b) {
    if (b == Before::kStowed)
        PutOn(s, 1, kRS);
    else if (b == Before::kLeft)
        PutOn(s, 1, kLS);
    else if (b == Before::kLying)
        s.holder = Holder::kLoose, s.trigger = -1, s.hand[1].squeeze = 0.0f, s.Run(0.5f);
}

// The game's script gives a gun into a slot and draws it (or keeps the one drawn): its arrival.
ArriveOut Gives(Sim& s, int slot, uint32_t kind, const char* name, uint32_t id = 0) {
    Gun(s, slot, id ? id : kind * 16u + 7u, kind, name, true);
    s.Step();
    return Draws(s, slot);
}

bool InHand(const Sim& s, int slot) { return s.holder == Holder::kHeld && s.trigger == 1 && s.gameSlot == slot; }
bool Apart(const Sim& s) {
    const Role a = s.st.home[0].role, b = s.st.home[1].role;
    return a != Role::kNone && b != Role::kNone && a != b;
}
std::string Roles(const Sim& s) {
    char b[160];
    std::snprintf(b, sizeof(b), "slot 0 %s, slot 1 %s, holder %d by %d; %s", RoleName(s.st.home[0].role), RoleName(s.st.home[1].role), static_cast<int>(s.holder),
                  s.trigger, Audit(s).c_str());
    return b;
}

void WordRows() {
    bool v = false;
    const bool a = kitshoulders::ReadWord("kitshoulders 1", v) && v, b = kitshoulders::ReadWord("kitshoulders 0", v) && !v;
    const bool c = kitshoulders::ReadWord("kitshoulders", v) && v, d = !kitshoulders::ReadWord("mykitshoulders 1", v) && !kitshoulders::ReadWord("kitguns holster", v);
    Report("W1", "kitshoulders: 1, 0, the bare word, never inside another; off by default; no line of holsters.txt", a && b && c && d && !kitshoulders::kOnByDefault &&
           !Settings{}.kitShoulders && !ParseText("kitshoulders 1\n").kitShoulders, "%d %d %d %d", a, b, c, d);
}

void Kaffarovs() {
    {
        Sim s;
        s.set = Words(true);
        NoSlots(s);
        Gun(s, 0, 0x2000A, kPp2000, "PP-2000", true);
        Gear(s, 7, 0xC031, kMachete, "Machete");
        Draws(s, 0, true);  // (a new life)
        s.Run(5.0f);
        Report("K1", "the jump: the PP-2000 the game forces is in the right hand, its holster the right shoulder", InHand(s, 0) && s.st.home[0].role == Role::kPrimary && Audit(s).empty(),
               "%s", Roles(s).c_str());
    }
    static const struct {
        const char* id;
        Before before;
        const char* what;
        Role aek;
    } kCase[] = {
        {"K2", Before::kHeld, "the PP-2000 in the hand", Role::kPrimary},
        {"K3", Before::kStowed, "the PP-2000 on the right shoulder", Role::kPrimary},
        {"K4", Before::kLeft, "the PP-2000 moved to the left shoulder", Role::kSecondary},
        {"K5", Before::kLying, "the PP-2000 let go of, on the floor", Role::kNone},
    };
    for (const auto& c : kCase) {
        Sim s = Soldier(true, kPp2000, "PP-2000");
        Now(s, c.before);
        const size_t from = s.events.size();
        Gun(s, 1, 0x5A10, kSaiga, "Saiga 12K", true);
        Gear(s, 6, 0x6740, kM67, "M67");
        Gun(s, 9, 0x4430, kMp443, "MP-443", false);
        Gives(s, 0, kAek, "AEK-971");
        s.Run(1.5f);
        const bool pass = InHand(s, 0) && Apart(s) && (c.aek == Role::kNone || s.st.home[0].role == c.aek) && s.st.home[9].role == Role::kNone && AwayCount(s) == 0 &&
                          CountFrom(s, What::kKit, from) == 2 && Audit(s).empty();
        char what[200];
        std::snprintf(what, sizeof(what), "the sniper's case, %s: the AEK-971 in the hand at once, it and the Saiga 12K a shoulder each, nothing of the PP-2000", c.what);
        Report(c.id, what, pass, "%s", Roles(s).c_str());
        if (!pass)
            std::printf("%s\n", Said(s, from).c_str());
        if (c.before == Before::kHeld) {
            // ... and then both hung and drawn, each from its own shoulder.
            Grip(s, 1);
            PutOn(s, 1, kRS);
            const bool hung = s.holder == Holder::kStowed && Hung(s, 0) == Place::kRightShoulder && Hung(s, 1) == Place::kLeftShoulder;
            const bool back = merge::DrawnCaseA(s, 1, kRS);
            Report("K2b", "... then the AEK-971 put on the right shoulder, the Saiga 12K on the left; the AEK-971 drawn back", hung && back, "%d %d", hung, back);
        }
    }
    const auto pool = [](Sim& s) {  // the case's kit, played on
        Gun(s, 1, 0x5A10, kSaiga, "Saiga 12K", true);
        Gun(s, 9, 0x4430, kMp443, "MP-443", false);
        Gives(s, 0, kAek, "AEK-971");
        s.Run(30.0f);
        Grip(s, 1);
    };
    {
        Sim s = Soldier(true, kPp2000, "PP-2000");
        pool(s);
        s.frozen = true;
        Draws(s, 9);
        s.Run(2.9f);
        Draws(s, 0, false, false);
        s.frozen = false;
        s.Run(0.5f);
        const bool pass = InHand(s, 0) && Apart(s) && s.st.home[9].role == Role::kNone && Audit(s).empty();
        Report("K6", "the car: the scene's MP-443 for 3 s, then the AEK-971 again in the hand, both shoulders kept, the MP-443 on none", pass, "%s", Roles(s).c_str());
    }
    static const struct {
        const char* id;
        int how;
        const char* what;
    } kPool[] = {{"K7", 0, "the AEK-971 in the hand"}, {"K8", 1, "the AEK-971 on its shoulder"}, {"K9", 2, "the Saiga 12K in the hand, the AEK-971 on its shoulder"}};
    for (const auto& c : kPool) {
        Sim s = Soldier(true, kPp2000, "PP-2000");
        pool(s);
        const Role saiga = s.st.home[1].role;
        if (c.how)
            PutOn(s, 1, kRS);
        if (c.how == 2) {
            s.st.pickAt = s.st.clock;
            Draws(s, 1);
            s.Run(4.0f);
            Grip(s, 1);
        }
        const size_t from = s.events.size();
        Gives(s, 0, kM82, "M82A3");
        s.Run(1.5f);
        const bool pass = InHand(s, 0) && s.st.home[0].role == Role::kPrimary && s.st.home[1].role == saiga && saiga == Role::kSecondary && AwayCount(s) == 0 && Audit(s).empty();
        char what[200];
        std::snprintf(what, sizeof(what), "the pool house, %s: the M82A3 in the hand at once with the AEK-971's right shoulder, the Saiga 12K's left kept", c.what);
        Report(c.id, what, pass, "%s", Roles(s).c_str());
        if (!pass)
            std::printf("%s\n", Said(s, from).c_str());
    }
    {
        Sim s = Soldier(true, kPp2000, "PP-2000");
        pool(s);
        for (int k = 0; k < kSlots; ++k)
            Gone(s, k);
        s.frozen = true;
        s.Run(5.0f);
        bool none = AwayCount(s) == 0;
        for (int k = 0; k < kSlots; ++k)
            none = none && PlaceNow(s, k) == Place::kNone;
        NewLife(s.st);
        Gun(s, 0, 0x4169, kM416Kind, "M416", true);
        s.frozen = false;
        Draws(s, 0, true);
        s.Run(1.5f);
        Report("K10", "the pool takes every gun, none left at a shoulder; Blackburn's M416 in the hand, the right shoulder's", none && InHand(s, 0) && s.st.home[0].role == Role::kPrimary &&
               Audit(s).empty(), "%d, %s", none, Roles(s).c_str());
    }
}

struct Swap {
    const char* id;
    const char* where;
    uint32_t was0, was1;      // slots 0 and 1 before (0: empty)
    int slot;                 // the kit's gun's slot
    uint32_t kind;
    const char* name;
};
constexpr Swap kSwaps[] = {
    {"M1", "Uprising's stab: the AKS-74u", 0x416, 0, 0, kAks, "AKS-74u"},
    {"M2", "Guillotine after the mortar: the SCAR-H", 0x416, 0x4A1, 0, kScar, "SCAR-H"},
    {"M3", "Guillotine after the mortar: the 870 MCS", 0x416, 0, 1, k870, "870 MCS"},
    {"M4", "Guillotine's bridge: the M4A1", kScar, k870, 0, 0x4A1, "M4A1"},
    {"M5", "The Great Destroyer's kick: an AKS-74u in slot 0", 0x416, 0, 0, kAks, "AKS-74u"},
    {"M6", "The Great Destroyer: the forced M1014", kAks, 0, 1, kM1014, "M1014"},
    {"M7", "The Great Destroyer's sewers: the SG 553", kAks, kM1014, 0, kSg553, "SG 553"},
    {"M8", "Semper Fidelis's kick: an AKS-74u", 0x416, 0x9A9, 1, kAks, "AKS-74u"},
};
void Missions() {
    for (const Swap& w : kSwaps) {
        bool ok[2] = {};
        std::string said;
        for (int v = 0; v < 2; ++v) {
            Sim s = Soldier(true, w.was0, "the gun before", w.was1, "the second gun");
            Now(s, v ? Before::kStowed : Before::kHeld);
            const Role other = s.st.home[1 - w.slot].role;
            Gives(s, w.slot, w.kind, w.name);
            s.Run(1.5f);
            ok[v] = InHand(s, w.slot) && s.st.home[w.slot].role != Role::kNone && s.st.home[1 - w.slot].role == other && AwayCount(s) == 0 && Audit(s).empty();
            if (!ok[v])
                said += Roles(s);
        }
        char what[200];
        std::snprintf(what, sizeof(what), "%s: in the hand at once with a shoulder of its own, the other gun's kept (the gun before in the hand, on its shoulder)", w.where);
        Report(w.id, what, ok[0] && ok[1], "%d %d %s", ok[0], ok[1], said.c_str());
    }
    {
        Sim s = Soldier(true, kSg553, "SG 553", kM1014, "M1014");
        Now(s, Before::kStowed);
        Gives(s, 9, kM9, "M9");
        s.Run(1.5f);
        const bool hand = InHand(s, 9) && s.st.home[9].role == Role::kNone && Apart(s);
        Draws(s, 0);
        s.Run(0.5f);
        Report("M9", "The Great Destroyer's climb: the M9 (slot 9) in the hand on no shoulder, the two others' kept", hand && Audit(s).empty(), "%s", Roles(s).c_str());
    }
    {
        // The roof: the M4A1's kit takes it for the AT4 and gives it back after the shot, the spent tube put away or in the hands: at its shoulder.
        Sim s = Soldier(true, 0x4A1, "M4A1", kMp7, "Mk11");
        PutOn(s, 1, kRS);
        Gun(s, 0, 0xA741, 0xA74, "AT4", true, true);
        s.Step();
        const ArriveOut at4 = Draws(s, 0);
        s.Run(20.0f);
        Gun(s, 0, 0x4A19, 0x4A1, "M4A1", true);
        s.Step();
        const ArriveOut o = Draws(s, 0);
        s.Run(1.5f);
        Report("B1", "Swordbreaker's roof: the M4A1 given back after the AT4's shot is at its shoulder, never into a hand by itself", o.arrival == Arrival::kAtPlace &&
               s.st.home[0].role == Role::kPrimary && Audit(s).empty(), "the AT4's arrival %d, the M4A1's %d; %s", static_cast<int>(at4.arrival), static_cast<int>(o.arrival), Roles(s).c_str());
    }
}

// Whose hand it comes into. The gun before held by `by` (0 the left) and hung on the left shoulder by it; then both hands as asked, and the pool house's
// gun: the hand it is in, and its line.
struct Came {
    int by = -2;
    std::string line;
};
Came Comes(int by, void (*hands)(Sim&), bool mirror = false, bool everHeld = true) {
    Sim s = Soldier(true, kAek, "AEK-971");
    s.set.mirror = mirror;
    if (by == 0) {
        s.trigger = 0, s.hand[1].squeeze = 0.0f;
        Grip(s, 0);
    }
    PutOn(s, by, kLS);
    if (!everHeld)
        s.st.heldBy = -1;
    hands(s);
    s.Run(0.3f);
    const size_t from = s.events.size();
    const ArriveOut o = Gives(s, 0, kM82, "M82A3");
    Came c;
    c.by = o.arrival == Arrival::kHand && s.holder == Holder::kHeld && s.trigger == o.side && o.event.side == o.side && o.event.kit ? o.side : -1;
    c.line = Said(s, from);
    return c;
}
void Hands() {
    const auto as = [](Sim&) {};
    const Came left = Comes(0, as), right = Comes(1, as);
    Report("H1", "a left hander's comes into his left hand", left.by == 0 && left.line.find("in the left hand at once") != std::string::npos, "%d; %s", left.by, left.line.c_str());
    Report("H2", "a right hander's into his right", right.by == 1 && right.line.find("in the right hand at once") != std::string::npos, "%d; %s", right.by, right.line.c_str());
    const auto leftGone = [](Sim& s) { s.hand[0].seen = Seen::kNone; };
    const auto leftFull = [](Sim& s) { s.hand[0].magazine = true; };
    const auto rightFull = [](Sim& s) { s.hand[1].magazine = true; };
    const auto bothFull = [](Sim& s) { s.hand[0].magazine = s.hand[1].magazine = true; };
    const auto noneSeen = [](Sim& s) { s.hand[0].seen = s.hand[1].seen = Seen::kNone; };
    const int gone = Comes(0, leftGone).by, full = Comes(0, leftFull).by, other = Comes(1, rightFull).by;
    Report("H3", "his own hand not seen, or with a magazine in it: the other one, free", gone == 1 && full == 1 && other == 0, "the left not seen: %d; full: %d; the right full: %d", gone, full, other);
    const int both = Comes(0, bothFull).by, none = Comes(0, noneSeen).by, noneRight = Comes(1, noneSeen).by;
    Report("H4", "both full: his own all the same; neither seen: the right, as at a spawn", both == 0 && none == 1 && noneRight == 1, "%d %d %d", both, none, noneRight);
    const int fresh = Comes(1, as, false, false).by, mirrored = Comes(1, as, true, false).by;
    Report("H5", "no gun held yet: the right, a mirrored body's left", fresh == 1 && mirrored == 0, "%d %d", fresh, mirrored);
    Sim s = Soldier(true, kAek, "AEK-971");
    s.trigger = 0, s.hand[1].squeeze = 0.0f;
    Grip(s, 0);
    NewLife(s.st);
    const int life = s.st.heldBy;
    Reset(s.st);
    Report("H6", "a new life and free hands off and on don't forget it", life == 0 && s.st.heldBy == 0, "%d %d", life, s.st.heldBy);
}

// The word off: the same swaps end as today, "kitguns none".
void Off() {
    int same = 0, all = 0;
    std::string said;
    for (int v = 0; v < 3; ++v) {
        Sim s = Soldier(false, kPp2000, "PP-2000");
        Now(s, v == 0 ? Before::kHeld : v == 1 ? Before::kStowed : Before::kLeft);
        Gun(s, 1, 0x5A10, kSaiga, "Saiga 12K", true);
        const ArriveOut o = Gives(s, 0, kAek, "AEK-971");
        s.Run(1.5f);
        ++all;
        same += s.st.home[0].role == Role::kNone && s.st.home[1].role == Role::kNone && o.arrival == Arrival::kToday && InHand(s, 0);
        said += std::to_string(static_cast<int>(o.arrival)) + ": " + Roles(s) + "; ";
    }
    Report("O1", "the word off: the case's guns in the hand, on no shoulder till a hand puts them there, as today", same == all, "%d of %d: %s", same, all, said.c_str());
}

void Random() {
    std::mt19937 rng(1221);
    const auto pick = [&](int n) { return static_cast<int>(rng() % static_cast<unsigned>(n)); };
    static constexpr uint32_t kKinds[] = {kAks, kScar, k870, kAek, kSaiga, kM82, kM1014, kSg553, kPp2000, kG3};
    int gifts = 0, notInHand = 0, twoOnOne = 0, homeless = 0;
    uint32_t id = 0x100000;
    for (int run = 0; run < 400; ++run) {
        Sim s = Soldier(true, 0x416, "M416", pick(2) ? 0x4A1 : 0, "M4A1");
        for (int step = 0; step < 50; ++step) {
            switch (pick(4)) {
            case 0: {
                const int slot = pick(2);
                uint32_t kind = kKinds[pick(10)];
                if (s.slots[1 - slot].kind == kind || s.slots[slot].kind == kind)
                    break;
                // (A gun of a kind held not long ago is the game giving that one back: its record's word, not a kit's new gun.)
                bool known = false;
                for (const Away& a : s.st.away)
                    known = known || (a.on && a.kind == kind);
                if (known)
                    break;
                Gives(s, slot, kind, "gun", ++id);
                ++gifts;
                notInHand += !InHand(s, slot);
                s.Run(1.2f);
                homeless += s.st.home[slot].role == Role::kNone;
                break;
            }
            case 1:
                if (s.holder == Holder::kHeld) {
                    Grip(s, 1);
                    PutOn(s, 1, pick(2) ? kRS : kLS);
                }
                break;
            case 2:
                if (s.slots[1 - (s.gameSlot & 1)].carried) {
                    s.st.pickAt = s.st.clock;
                    Draws(s, 1 - (s.gameSlot & 1));
                }
                break;
            default:
                s.Run(0.5f + static_cast<float>(pick(30)) * 0.1f);
            }
            if (s.slots[0].carried && s.slots[1].carried)
                twoOnOne += s.st.home[0].role != Role::kNone && s.st.home[0].role == s.st.home[1].role;
        }
    }
    Report("R1", "random gifts, switches and put-aways: the gun given and drawn always in the hand, each with a shoulder, never two on one", gifts > 3000 && !notInHand && !twoOnOne && !homeless,
           "%d gifts: %d not in the hand, %d on none, %d times two on one", gifts, notInHand, homeless, twoOnOne);
}

}  // namespace shoulders
}  // namespace kits

int main() {
    g_counted = g_failed = 0;
    kits::shoulders::WordRows();
    kits::shoulders::Kaffarovs();
    kits::shoulders::Missions();
    kits::shoulders::Hands();
    kits::shoulders::Off();
    kits::shoulders::Random();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
