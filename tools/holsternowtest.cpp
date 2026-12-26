// A gun drawn or picked is in the hand in the picture of the squeeze (src/holsternow.h, weapon.txt "holsternow 0/1"), without the game:
//   N1  twenty draws by either hand, every order of three guns at their holsters (holster.h's own frames, the game's switch as slow as measured): from the
//       squeeze on, in every picture exactly one gun in the hand; with the word off the same draws leave the hand empty (what the word is for)
//   N2  picks (the D-pad, Y): every order of five weapons, either hand holding: one gun in every picture, never the old one once asked for
//   N8  twenty draws and put-backs with the knife among them (knifehip.h's own frames: the rib cage, the shoulders with the knife up), either hand, every order
//       of the two shoulders, the neck and the rib
//   N3  a pick in the middle of a switch, back to the gun still there, twice in a row
//   N4  refused by the game: the gun he had back, never two; a reload running, a load, a scene, free hands asleep, the hand opened
//   N5  the frame it's drawn at: that gun's grip where the other's was, along the same line, to the micrometre
//   N6  the trigger: pulled meanwhile it fires once, as soon as the game lets it; held from before, not until let go; never the old gun's shot
//   N7  the word; a gun with nothing kept; the lines that tie it to the game
//   N9  a gun of his own lying on the floor as another is drawn: it lies there in every picture, a refusal too
//   N10 the hands stopped within the show (a gun's seat, the mod's hands off): nothing held back for them, nothing fired after; the arms' hold by the clock at every
//       picture rate
// Usage: holsternowtest (from the repository's folder). The exit code is the number of failed checks.

#define main HolsterTestMain
#include "holstertest.cpp"
#undef main

#include <fstream>
#include <functional>
#include <sstream>

#include "../src/holsternow.h"
#include "../src/hostrules.h"
#include "../src/knifefree.h"

namespace {

namespace hn = holsternow;

// The game's switch: a key's slot changes slotAfter s on (measured 0.035 to 0.156), the old gun's draws end then, the new one's first comes drawAfter s later
// (0.23 to 0.30).
struct Game {
    float slotAfter = 0.09f, drawAfter = 0.25f;
    bool refuses = false;
    int slot = 0, want = -1;
    float wantAt = 0.0f, drawAt = -1.0f;
    int drawn = 0;  // the slot of the gun it draws, -1 none
    int shots[10] = {};
    float ready = 0.0f;  // may fire from
    void Key(int s, float now) {
        if (!refuses && s != slot)
            want = s, wantAt = now + slotAfter;
        else if (!refuses && s == slot)
            want = -1;
    }
    void Run(float now) {
        if (want >= 0 && now >= wantAt)
            slot = want, want = -1, drawn = -1, drawAt = now + drawAfter;
        if (drawAt >= 0.0f && now >= drawAt)
            drawn = slot, drawAt = -1.0f, ready = now + 0.15f;
    }
};

constexpr uint32_t kGun[10] = {gunprofile::kRifleId, 9001, 9002, 9003, 0, gunprofile::kSmawId, 0, 4380, 0, 0};

// hands.cpp's frame about it: the change of gun first, the holsters, then holsternow's own step and what the picture shows.
struct World {
    Sim s = StowedRock();
    Game g;
    hn::State now;
    hn::Trigger trig;
    uint32_t nothingKept = 0;
    int profile = 0;  // the slot of the gun the hands know
    bool awake = true, scene = false, newLife = false;
    float goneFor = 0.0f;
    // Counted.
    bool count = false;
    int side = 1;
    int pictures = 0, empty = 0, two = 0, old = 0, jumps = 0, begun = 0;
    int ends[16] = {};
    int inHand = -1;  // the slot of the gun shown in a hand in the last picture, -1 none
    int asked = -1;
    // His own gun on the floor (skin.cpp's DrawHeldPart lying, its copy by the mod after KeepMineLying: HostLying).
    int liesSlot = -1;
    bool lies = false, hosted = false, stowedAll = false;  // stowedAll: every draw of the game's left out from the squeeze on, as it was at first
    int liesDrawnAgo = 1000, missing = 0;

    void Frame() {
        g.Run(s.time);
        const bool bridged = g.drawn < 0;
        goneFor = bridged ? goneFor + kDt : 0.0f;
        const int was = profile;
        if (!bridged && g.drawn != profile) {
            profile = g.drawn;
            const Holder h = s.holder;
            const int t = s.trigger;
            s.Switch(profile);
            if (h == Holder::kHeld)
                s.holder = h, s.trigger = t;  // (gunprofile::OnChange: the hand that had the gun before)
        }
        s.gameSlot = g.slot;
        s.drawnOther = kGun[g.slot] != kGun[profile];
        const bool picked = s.picked;
        const int pickSlot = s.pickSlot;
        const Holder before = s.holder;
        (void)before, (void)was;
        s.Step();
        if (s.r.key >= 0)
            g.Key(s.r.key, s.time);
        if (picked)
            g.Key(pickSlot, s.time);
        const bool stowed = s.holder == Holder::kStowed || s.r.unseenAtPlace || s.r.drawWaits;
        // hands.cpp's NowStep.
        hn::Seen e;
        const Wait& w = s.st.wait;
        e.key = s.r.key, e.waits = w.on, e.slot = w.slot, e.side = w.side, e.presses = w.presses, e.gameWay = w.gameWay, e.giveBack = w.giveBack;
        e.picked = picked, e.pickSlot = pickSlot, e.gameSlot = g.slot;
        e.held = s.holder == Holder::kHeld, e.put = s.holder == Holder::kStowed, e.front = s.holder == Holder::kBarrel;
        e.by = s.trigger, e.shown = now.on;
        const bool live = awake && goneFor < 0.9f;  // (30 pictures the gun before's still, then the switch's bridge of 0.5 s)
        hn::Ask a;
        if (live && !scene && !newLife && hn::Asks(e, a)) {
            a.gun = kGun[a.slot], a.inHand = kGun[profile];
            if (hn::Blade(a.gun) || hn::Blade(a.inHand))
                a.from = hn::From::kKnife;
            asked = a.slot;
            if (now.on)
                ++ends[static_cast<int>(hn::End::kReplaced)], now.on = false;
            if (hn::Shows(a, a.gun != nothingKept)) {
                hn::Begin(now, a);
                hn::Shown(trig, a.side);
                lies = s.holder == Holder::kLoose;
                ++begun;
            }
        } else if (now.on) {
            hn::In in;
            in.dt = kDt, in.awake = live, in.scene = scene, in.newLife = newLife, in.gameSlot = g.slot;
            in.gun = kGun[profile], in.bridged = bridged, in.drawn = !bridged;
            in.held = e.held, in.by = s.trigger, in.put = e.put;
            in.waits = w.on && w.slot == now.ask.slot && now.ask.from == hn::From::kHolster, in.keeps = w.keeps;
            in.harm = s.gameReload || s.m320;
            const hn::End end = hn::Step(now, in);
            if (end != hn::End::kNone) {
                ++ends[static_cast<int>(end)];
                hn::Over(trig, end == hn::End::kTaken, Ms());
            }
        }
        // The picture: the kept one while it's shown (every draw of the game's weapon left out), else the game's own where it's in a hand.
        const bool mine = now.on;
        const bool games = !mine && !stowed && !bridged && (s.holder == Holder::kHeld || s.holder == Holder::kBarrel);
        const bool arms = hn::ArmsStay(static_cast<uint32_t>(std::lround(goneFor / kDt)), static_cast<unsigned long long>(goneFor * 1000.0f), mine);  // (skin.cpp's DrawnLately: no arms, nothing after them)
        if (liesSlot >= 0) {
            hosted = hosted || s.r.key >= 0;
            lies = hn::LiesOn(lies, s.holder == Holder::kLoose, liesDrawnAgo <= 1) && !stowedAll;
            const bool gameDraws = g.drawn == liesSlot, there = gameDraws && s.holder == Holder::kLoose && (mine ? !lies : stowed) == false;
            const bool both = mine && !stowedAll && s.holder == Holder::kLoose;
            const uint32_t kindDrawn = liesDrawnAgo <= 1 ? kGun[liesSlot] : g.drawn >= 0 ? kGun[g.drawn] : 0;
            missing += count && !there && !(hosted && hostrules::DrawnBeside(true, both, kGun[liesSlot], kindDrawn));
            liesDrawnAgo = gameDraws ? 1 : liesDrawnAgo + 1;
        }
        const int shown = !arms ? -1 : mine ? now.ask.slot : games ? g.drawn : -1;
        if (count) {
            ++pictures;
            empty += shown < 0;
            two += mine && games;
            old += asked >= 0 && shown >= 0 && shown != asked;
        }
        inHand = shown;
        newLife = false;
    }
    unsigned long long Ms() const { return 100000ull + static_cast<unsigned long long>(s.time * 1000.0f); }
    void Run(float seconds) {
        for (int k = static_cast<int>(std::lround(seconds / kDt)); k > 0; --k)
            Frame();
    }
    int Ends(hn::End e) const { return ends[static_cast<int>(e)]; }
};

// Three guns at their holsters: the M416 on the right shoulder, a second on the left, the launcher at the neck.
void Kit(World& w) {
    for (SlotIn& v : w.s.slots)
        v = SlotIn{};
    w.s.slots[0] = {true, false, true};
    w.s.slots[1] = {true, false, true};
    w.s.slots[5] = {true, true, true};
    w.s.slots[7] = {true, false, false};
}
const float kPlaces[3][3] = {{0.21f, -0.01f, -0.02f}, {-0.21f, -0.01f, -0.02f}, {0.0f, 0.07f, -0.155f}};
constexpr int kSlotOf[3] = {0, 1, 5};

// Gun n put away by the hand that has it at its place, that hand (or the other) at gun m's, its squeeze: from there on every picture counted for a second.
void Draw(World& w, int m, int by, bool counted = true) {
    const int slot = kSlotOf[m];
    w.s.MoveTo(by, kPlaces[m][0], kPlaces[m][1], kPlaces[m][2]);
    w.Run(0.15f);
    w.side = by, w.asked = slot;
    w.count = counted;
    w.s.hand[by].squeeze = 1.0f;
    w.Run(1.0f);
    w.count = false;
    w.asked = -1;
}
void PutAway(World& w, int n, int by) {
    w.s.MoveTo(by, kPlaces[n][0], kPlaces[n][1], kPlaces[n][2]);
    w.Run(0.2f);
    w.s.hand[by].squeeze = 0.0f;
    w.Run(0.3f);
}

void Draws() {
    for (const bool on : {true, false}) {
        hn::g_on = on;
        int draws = 0, empty = 0, two = 0, old = 0, pictures = 0, missed = 0, taken = 0;
        for (int by = 0; by < 2; ++by)
            for (int first = 0; first < 3; ++first)
                for (int turn = 1; turn <= 2; ++turn) {
                    World w;
                    Kit(w);
                    w.g.slotAfter = 0.035f + 0.02f * static_cast<float>((draws * 5) % 7), w.g.drawAfter = 0.23f + 0.01f * static_cast<float>(draws % 8);
                    int have = first;
                    Draw(w, have, by, false);
                    for (int k = 0; k < 20; ++k) {
                        PutAway(w, have, by);
                        missed += w.s.holder != Holder::kStowed;
                        have = (have + turn) % 3;
                        w.g.slotAfter = 0.035f + 0.02f * static_cast<float>((k * 5) % 7), w.g.drawAfter = 0.23f + 0.01f * static_cast<float>(k % 8);
                        Draw(w, have, by);
                        missed += w.s.holder != Holder::kHeld || w.s.trigger != by || w.inHand != kSlotOf[have];
                        ++draws;
                    }
                    pictures += w.pictures, empty += w.empty, two += w.two, old += w.old;
                    taken += w.Ends(hn::End::kTaken);
                }
        if (on)
            Report("N1", "20 draws by either hand, every order of three guns: one gun in every picture from the squeeze on",
                   missed == 0 && draws == 240 && pictures == 240 * 72 && empty == 0 && two == 0 && old == 0 && taken >= 240,
                   "%d draws, %d pictures: %d empty, %d with two guns, %d with another gun; %d taken over, %d missed", draws, pictures, empty, two, old, taken, missed);
        else
            Report("N1o", "... with the word off the hand is empty meanwhile, as before", missed == 0 && taken == 0 && two == 0 && empty > 240 * 15,
                   "%d empty of %d (%.0f ms a draw)", empty, pictures, 1000.0 * empty * static_cast<double>(kDt) / draws);
    }
    hn::g_on = true;
}

void Picks() {
    constexpr int kFive[5] = {0, 1, 2, 7, 5};
    int picks = 0, empty = 0, two = 0, old = 0, wrong = 0, begun = 0;
    for (int by = 0; by < 2; ++by)
        for (int from = 0; from < 5; ++from)
            for (int step = 1; step < 5; ++step) {
                World w;
                Kit(w);
                w.s.slots[2] = {true, false, true};
                w.s.holder = Holder::kHeld, w.s.trigger = by, w.s.hand[by].squeeze = 1.0f;
                w.g.slot = w.g.drawn = w.profile = kFive[from];
                w.Run(0.2f);
                for (int k = 0; k < 20; ++k) {
                    const int to = kFive[(from + step * (k + 1)) % 5];
                    if (to == w.g.slot)
                        continue;
                    w.g.slotAfter = 0.035f + 0.02f * static_cast<float>((k * 5) % 7), w.g.drawAfter = 0.23f + 0.01f * static_cast<float>(k % 8);
                    w.s.picked = true, w.s.pickSlot = to;
                    w.count = true;
                    w.Run(0.8f);
                    w.count = false;
                    ++picks;
                    wrong += w.inHand != to || w.s.trigger != by;
                }
                empty += w.empty, two += w.two, old += w.old, begun += w.begun;
            }
    Report("N2", "picks: every order of five weapons, either hand: one gun in every picture", picks > 600 && empty == 0 && two == 0 && old == 0 && wrong == 0 && begun == picks,
           "%d picks: %d empty, %d with two, %d with the old gun, %d wrong at the end", picks, empty, two, old, wrong);
}

// ---- The knife among the guns: knifehip.h's own frames beside the holsters'. ----
// Every place there is: a gun at each shoulder, the launcher at the neck, the knife at the rib (a third gun has no place of its own: N2's picks have all five).
// From a gun: put away, the hand to the next's place, its squeeze. From the knife: the squeeze at the gun's place.
constexpr float kRibAtN[3] = {-0.245f, -0.365f, 0.025f};
struct KnifeWorld : World {
    knifehip::State hip;
    bool free = false;  // weapon.txt "knifefree 1": the hand that opens lets go of the knife
    knifefree::State kf;
    int thrown = 0;
    hn::KnifeWay way;
    int knifeIn = -1;     // the hand the game's own knife is drawn in (knifehand.h's gate), -1 none
    bool knifeUp = false;
    float handAt[2][3] = {};
    int pressedKey = 0;
    static uint32_t In(int slot) { return slot >= 0 && slot < 10 ? kGun[slot] : 0; }

    void KnifeFrame() {
        // The game, and the change of gun: the knife's first picture puts free hands to sleep, a gun's wakes them.
        g.Run(s.time);
        const unsigned long long ms = Ms();
        const bool asleep = knifeUp && g.drawn == 7, bridged = g.drawn < 0;
        goneFor = bridged ? goneFor + kDt : 0.0f;
        const int in = g.drawn;
        bool knifeDraw = false;
        if (!bridged && in != 7 && in != profile) {
            // OnGunChanged: a gun drawn at its place with the knife up into that hand while it squeezes, else as the holsters have it.
            const knifehip::Switch* sw = knifehip::SwitchFor(hip, in, ms);
            const bool placed[2] = {true, true};
            const int into = sw && sw->kind == knifehip::SwitchKind::kShoulder ? knifehip::DrawArrives(hip, in, placed, ms) : -1;
            knifeDraw = sw && sw->kind == knifehip::SwitchKind::kShoulder;
            if (sw)
                knifehip::SwitchTaken(hip);
            const bool fromKnife = profile == 7;
            profile = in;
            s.Switch(in);
            if (knifeDraw)
                s.holder = into >= 0 ? Holder::kHeld : Holder::kStowed, s.trigger = into;
            (void)fromKnife;
        }
        if (!bridged && in == 7)
            profile = 7;
        const bool live = profile != 7 && goneFor < 0.9f;
        s.gameSlot = g.slot;
        s.on = live;
        s.drawnOther = kGun[g.slot] != kGun[profile];
        if (live)
            s.Step();
        else
            s.time += kDt, s.r = Result{};
        // The rib and the shoulders.
        knifehip::In k;
        k.nowMs = ms, k.on = true, k.body = true, k.set = &s.set, k.gameSlot = g.slot;
        for (int i = 0; i < slotkeys::kSlots; ++i)
            k.kind[i] = i == 7 ? slotkeys::Kind::kKnife : kGun[i] ? slotkeys::Kind::kOther : slotkeys::Kind::kNone;
        for (int i = 0; i < 2; ++i) {
            knifehip::Hand& h = k.hand[i];
            h.seen = Seen::kSeen, h.read = h.own = true, h.squeeze = s.hand[i].squeeze;
            std::memcpy(h.at, s.hand[i].pos, sizeof(h.at));
            h.busy = s.r.busy[i];
            h.holds = live && s.holder == Holder::kHeld && s.trigger == i;
        }
        k.holsters = true;
        k.gunAt[static_cast<int>(Place::kRightShoulder)] = 0, k.gunAt[static_cast<int>(Place::kLeftShoulder)] = 1, k.gunAt[static_cast<int>(Place::kNeck)] = 5;
        knifefree::Seen f;
        knifefree::Mine told;
        f.on = free, f.knife = f.ready = f.stowed = true, f.drawn = knifeIn >= 0;
        const knifehip::Out o = knifefree::Step(kf, hip, k, f, told);
        const bool noHand = knifefree::NoHand(kf, hip);
        thrown += told.event == knifefree::Event::kLetGo;
        knifeUp = o.knifeHand >= 0;
        if (o.key)
            g.Key(o.slot, s.time), pressedKey = o.slot;
        if (s.r.key >= 0)
            g.Key(s.r.key, s.time);
        // knifehand.h: the game's knife in its hand once it's drawn (and as it goes, till its draws end).
        const int knifeWas = noHand ? -1 : knifeIn;
        knifeIn = noHand ? -1 : !bridged && in == 7 ? (o.knifeHand >= 0 ? o.knifeHand : knifeIn) : -1;
        const bool stowed = s.holder == Holder::kStowed || s.r.unseenAtPlace || s.r.drawWaits;
        // hands.cpp's NowStep.
        hn::KnifeSeen q;
        q.now = ms, q.hip = &hip, q.awake = live, q.inHand = knifeWas >= 0 || noHand, q.up = knifeUp, q.gameSlot = g.slot, q.gun = live ? kGun[profile] : 0;
        q.wasPut = true, q.in = &In;
        const hn::KnifeAsk ka = hn::KnifeStep(way, q);
        const Wait& w = s.st.wait;
        hn::Seen e;
        e.key = s.r.key, e.waits = w.on, e.slot = w.slot, e.side = w.side, e.presses = w.presses, e.gameWay = w.gameWay, e.giveBack = w.giveBack;
        e.gameSlot = g.slot, e.held = s.holder == Holder::kHeld, e.put = s.holder == Holder::kStowed, e.by = s.trigger, e.shown = now.on;
        hn::Ask a = ka.ask;
        const bool begins = ka.asked || (live && hn::Asks(e, a));
        if (begins) {
            if (!ka.asked)
                a.gun = kGun[a.slot], a.inHand = kGun[profile];
            asked = a.slot;
            if (now.on)
                ++ends[static_cast<int>(hn::End::kReplaced)], now.on = false;
            if (a.side >= 0 && hn::Shows(a, true)) {
                hn::Begin(now, a);
                ++begun;
            }
            if (ka.asked && !hn::Blade(a.gun) && hn::On())
                hn::KnifeGoes(way, ms);
        } else if (now.on) {
            const bool knife = now.ask.from == hn::From::kKnife;
            hn::In i;
            i.dt = kDt, i.awake = live || (knife && (hn::Blade(now.ask.gun) ? knifeUp : way.away)), i.gameSlot = g.slot;
            i.gun = live ? kGun[profile] : 0, i.bridged = bridged && live, i.drawn = !bridged && in != 7;
            i.held = e.held && live, i.by = s.trigger, i.put = e.put && live;
            i.waits = knife ? way.shoulder && hip.sw.kind == knifehip::SwitchKind::kShoulder : w.on && w.slot == now.ask.slot;
            i.keeps = knife ? hip.sw.keeps : w.keeps;
            if (const hn::End end = hn::Step(now, i); end != hn::End::kNone)
                ++ends[static_cast<int>(end)];
        }
        // NowKnifeAway, then NowGloves: the knife in no hand; the game's own knife there takes over.
        if (way.away)
            knifeIn = -1;
        if (now.on && hn::Blade(now.ask.gun) && knifeIn >= 0)
            now.on = false, ++ends[static_cast<int>(hn::End::kTaken)];
        const bool mine = now.on;
        const bool games = !mine && live && !stowed && !bridged && s.holder == Holder::kHeld;
        const bool arms = way.away || noHand || knifeIn >= 0 || hn::ArmsStay(static_cast<uint32_t>(std::lround(goneFor / kDt)), static_cast<unsigned long long>(goneFor * 1000.0f), mine);
        const int shown = !arms ? -1 : mine ? now.ask.slot : knifeIn >= 0 ? 7 : games ? g.drawn : -1;
        if (count) {
            ++pictures;
            empty += shown < 0;
            two += (mine ? 1 : 0) + (knifeIn >= 0 ? 1 : 0) + (games ? 1 : 0) > 1;
            old += asked >= 0 && shown >= 0 && shown != asked;
        }
        inHand = shown;
        (void)asleep;
    }
    void Go(float seconds) {
        for (int k = static_cast<int>(std::lround(seconds / kDt)); k > 0; --k)
            KnifeFrame();
    }
};

void Knives() {
    const float* const at[4] = {kPlaces[0], kPlaces[1], kPlaces[2], kRibAtN};
    constexpr int kSlots4[4] = {0, 1, 5, 7};
    for (const int mode : {1, 0, 2}) {  // (2: on, the knife let go of in the air before each gun)
        const bool on = mode != 0;
        hn::g_on = on;
        int draws = 0, pictures = 0, empty = 0, two = 0, old = 0, missed = 0, orders = 0, thrown = 0;
        char worst[128] = "";
        int order[4] = {0, 1, 2, 3};
        do {
            ++orders;
            for (int by = 0; by < 2; ++by) {
                KnifeWorld w;
                Kit(w);
                w.free = mode == 2;
                const auto move = [&](const float* p) { w.s.MoveTo(by, p[0], p[1], p[2]); };
                // From the M416 put away.
                int have = -1;
                for (int k = 0; k < 20; ++k) {
                    const int next = order[k % 4];
                    if (have >= 0 && kSlots4[have] != 7) {  // its gun put away first
                        move(at[have]);
                        w.Go(0.2f);
                        w.s.hand[by].squeeze = 0.0f;
                        w.Go(0.3f);
                    } else if (have >= 0) {  // the knife in the hand, let go of away from the rib: it stays (knifehip.h)
                        const float front[3] = {0.0f, -0.30f, 0.45f};
                        move(front);
                        w.Go(0.2f);
                        w.s.hand[by].squeeze = 0.0f;
                        w.Go(0.2f);
                    }
                    w.g.slotAfter = 0.035f + 0.02f * static_cast<float>((k * 5) % 7), w.g.drawAfter = 0.23f + 0.01f * static_cast<float>(k % 8);
                    move(at[next]);
                    w.Go(0.15f);
                    const int emptyWas = w.empty, twoWas = w.two, oldWas = w.old;
                    w.asked = kSlots4[next];
                    w.count = true;
                    w.s.hand[by].squeeze = 1.0f;
                    w.Go(1.0f);
                    w.count = false;
                    w.asked = -1;
                    ++draws;
                    const bool wrong = w.inHand != kSlots4[next] || (kSlots4[next] != 7 && w.s.trigger != by) || (kSlots4[next] == 7 && w.knifeIn != by);
                    missed += wrong;
                    if (!worst[0] && on && (wrong || w.empty != emptyWas || w.two != twoWas || w.old != oldWas))
                        std::snprintf(worst, sizeof(worst), "; first: order %d, hand %d, draw %d: slot %d after %d: %d empty, %d two, %d old, %d at the end", orders, by, k, kSlots4[next], have < 0 ? -1 : kSlots4[have],
                                      w.empty - emptyWas, w.two - twoWas, w.old - oldWas, w.inHand);
                    have = next;
                }
                pictures += w.pictures, empty += w.empty, two += w.two, old += w.old, thrown += w.thrown;
            }
        } while (std::next_permutation(order, order + 4));
        if (mode == 2)
            Report("N8t", "... and with the knife let go of in the air before each gun (\"knifefree 1\"): the gun in the hand in the squeeze's own picture", missed == 0 && empty == 0 && two == 0 && old == 0 && thrown >= 200,
                   "%d draws, %d throws, %d pictures: %d empty, %d with two, %d with another, %d missed%s", draws, thrown, pictures, empty, two, old, missed, worst);
        else if (on)
            Report("N8", "20 draws by either hand, every order of two shoulders, the neck and the knife: one weapon in every picture", orders == 24 && missed == 0 && empty == 0 && two == 0 && old == 0,
                   "%d draws, %d pictures: %d empty, %d with two, %d with another, %d missed%s", draws, pictures, empty, two, old, missed, worst);
        else
            Report("N8o", "... and with the word off, as before", missed == 0 && two == 0 && empty + old > draws * 10, "%d empty, %d with the one before", empty, old);
    }
    hn::g_on = true;
}

World Holding(int slot, int by = 1) {
    World w;
    Kit(w);
    w.s.slots[2] = {true, false, true};
    w.s.holder = Holder::kHeld, w.s.trigger = by, w.s.hand[by].squeeze = 1.0f;
    w.g.slot = w.g.drawn = w.profile = slot;
    w.Run(0.2f);
    return w;
}
void Pick(World& w, int slot) {
    w.s.picked = true, w.s.pickSlot = slot;
    w.count = true;
}

void Middles() {
    int cases = 0, bad = 0;
    char worst[128] = "";
    for (int gap = 1; gap <= 40; ++gap)
        for (const int second : {0, 2, 1}) {  // back to the gun he had, a third, the same again
            World w = Holding(0);
            Pick(w, 1);
            w.Run(static_cast<float>(gap) * kDt);
            const bool same = w.g.slot == second;
            Pick(w, second);
            if (same)
                w.asked = w.now.on ? w.asked : -1;
            w.Run(1.6f);
            ++cases;
            if (w.empty || w.two || w.old || w.inHand != second || w.now.on || w.s.trigger != 1) {
                if (!bad++)
                    std::snprintf(worst, sizeof(worst), "; first: pick %d after %d frames: %d empty, %d two, %d old, %d at the end", second, gap, w.empty, w.two, w.old, w.inHand);
            }
        }
    Report("N3", "a pick in the middle of a switch, at every frame of it, back or on to a third", bad == 0, "%d of %d%s", cases - bad, cases, worst);
}

void Ends() {
    {
        World w = Holding(0);
        w.g.refuses = true;
        Pick(w, 1);
        w.Run(1.0f);
        const int shown = w.pictures;
        Report("N4a", "a pick refused: shown 0.35 s, then the gun he had, never empty, never two", w.Ends(hn::End::kRefused) == 1 && w.inHand == 0 && w.empty == 0 && w.two == 0 && !w.now.on,
               "%d pictures, %d of the asked one", shown, shown - w.old);
    }
    for (int by = 0; by < 2; ++by) {
        World w;
        Kit(w);
        w.s.set.back = true;
        Draw(w, 0, by, false);
        PutAway(w, 0, by);
        w.g.refuses = true;
        w.s.MoveTo(by, kPlaces[2][0], kPlaces[2][1], kPlaces[2][2]);
        w.Run(0.15f);
        w.count = true, w.side = by;
        w.s.hand[by].squeeze = 1.0f;
        w.Run(1.0f);
        Report(by ? "N4b" : "N4B", "a draw refused: the gun he had back in that hand, no empty picture", w.Ends(hn::End::kRefused) + w.Ends(hn::End::kElsewhere) == 1 && w.inHand == 0 && w.empty <= 1 && w.two == 0,
               "%d empty of %d, gun %d in the %s hand", w.empty, w.pictures, w.inHand, w.s.trigger ? "right" : "left");
    }
    {
        // The game takes its time with a reload running (the key goes on once it's over).
        int bad = 0;
        for (float reload = 0.1f; reload < 0.95f; reload += 0.1f) {
            World w = Holding(0);
            w.s.gameReload = true;
            w.g.slotAfter = reload + 0.05f;
            Pick(w, 1);
            w.Run(reload);
            w.s.gameReload = false;
            w.Run(1.2f);
            bad += w.empty || w.two || w.old || w.inHand != 1 || w.Ends(hn::End::kTaken) != 1;
        }
        Report("N4c", "a reload running: shown till the game's switch follows it", bad == 0, "%d bad of 9", bad);
    }
    const auto ended = [](const char* id, const char* what, hn::End why, const std::function<void(World&)>& act) {
        int bad = 0;
        for (int gap = 1; gap < 24; ++gap) {
            hn::g_on = true;
            World w = Holding(0);
            Pick(w, 1);
            w.Run(static_cast<float>(gap) * kDt);
            const bool shown = w.now.on;
            act(w);
            w.Frame();
            bad += !shown || w.now.on || w.Ends(why) != 1 || w.two;
        }
        Report(id, what, bad == 0, "%d bad of 23", bad);
    };
    {
        // A gun drawn at its place with the knife up: the hand opened first ends it, the gun come into it takes over; put back, no hand is asked.
        const auto go = [](bool waits, bool keeps, bool arrives) {
            hn::State s;
            hn::Begin(s, {hn::From::kKnife, 0, 1, 9001, 0});
            hn::In in;
            in.dt = kDt, in.awake = true, in.gameSlot = 7, in.waits = waits;
            for (int k = 0; k < 40; ++k) {
                in.gameSlot = k > 6 ? 1 : 7;
                in.keeps = keeps || k < 10;
                if (arrives && k == 24)
                    in.gun = 9001, in.drawn = in.held = true, in.by = 0, in.waits = false;
                if (const hn::End e = hn::Step(s, in); e != hn::End::kNone)
                    return e;
            }
            return hn::End::kNone;
        };
        const hn::End a = go(true, true, true), b = go(true, false, true), c = go(false, false, true);
        Report("N4j", "with the knife up: the gun drawn at its place, that hand opened, the knife put back", a == hn::End::kTaken && b == hn::End::kOpened && c == hn::End::kTaken, "%s; %s; %s", hn::Words(a),
               hn::Words(b), hn::Words(c));
        const bool own = hn::KeptKind(hn::kKnife) != hn::kKnife && hn::KeptKind(gunprofile::kSmawId) != gunprofile::kSmawId && hn::KeptKind(9001) == 9001 && !(hn::kOwnBit & 0x40000000u);
        Report("N4k", "the M416's, the SMAW's and the blades' kept draws under kinds of their own", own, "-");
    }
    ended("N4d", "a load or a new life ends it in that picture", hn::End::kLife, [](World& w) { w.newLife = true; });
    ended("N4e", "a scene beginning ends it in that picture", hn::End::kScene, [](World& w) { w.scene = true; });
    ended("N4f", "free hands asleep end it in that picture", hn::End::kAsleep, [](World& w) { w.awake = false; });
    ended("N4g", "the word taken away ends it in that picture", hn::End::kOff, [](World& w) { (void)w, hn::g_on = false; });
    hn::g_on = true;
    {
        int bad = 0;
        for (int gap = 6; gap < 22; ++gap) {
            World w;
            Kit(w);
            Draw(w, 0, 1, false);
            PutAway(w, 0, 1);
            w.s.MoveTo(1, kPlaces[2][0], kPlaces[2][1], kPlaces[2][2]);
            w.Run(0.15f);
            w.s.hand[1].squeeze = 1.0f;
            w.Run(static_cast<float>(gap) * kDt);
            const bool shown = w.now.on;
            w.s.hand[1].squeeze = 0.0f;
            w.Run(0.15f);
            const bool gone = !w.now.on && w.inHand < 0;
            w.Run(1.5f);
            bad += !shown || !gone || w.inHand >= 0 || w.s.holder != Holder::kStowed;
        }
        Report("N4h", "the hand opened at once: it leaves the hand, the gun at its place", bad == 0, "%d bad of 16", bad);
    }
    {
        World w = Holding(0);
        w.g.drawAfter = 30.0f;
        Pick(w, 1);
        w.Run(4.0f);
        Report("N4i", "a gun the game never draws isn't shown for good", !w.now.on && w.Ends(hn::End::kLate) + w.Ends(hn::End::kAsleep) == 1, "late %d, asleep %d", w.Ends(hn::End::kLate),
               w.Ends(hn::End::kAsleep));
    }
}

void Lying() {
    int bad = 0, cases = 0, missing = 0, before = 0;
    char worst[128] = "";
    for (const bool refused : {false, true})
        for (int by = 0; by < 2; ++by)
            for (int k = 0; k < 7; ++k)
                for (const bool stowedAll : {false, true}) {
                    World w;
                    Kit(w);
                    w.s.set.back = w.s.set.two = true;  // (a second gun drawn while one lies: twoholsters.h)
                    Draw(w, 0, 1, false);
                    w.s.MoveTo(1, 0.1f, -0.5f, 0.5f);
                    w.Run(0.2f);
                    w.s.hand[1].squeeze = 0.0f;
                    w.Run(0.4f);
                    const bool lay = w.s.holder == Holder::kLoose;
                    w.liesSlot = 0, w.stowedAll = stowedAll;
                    w.Run(0.1f);
                    w.g.slotAfter = 0.035f + 0.02f * static_cast<float>(k), w.g.drawAfter = 0.23f + 0.01f * static_cast<float>(k);
                    w.g.refuses = refused;
                    Draw(w, 1, by);
                    if (stowedAll) {
                        before += w.missing;
                        continue;
                    }
                    ++cases;
                    missing += w.missing;
                    if (!lay || w.begun < 1 || w.missing || w.two || (!refused && (w.empty || w.old || w.inHand != 1 || w.s.trigger != by)) || (refused && w.inHand == 1)) {
                        if (!bad++)
                            std::snprintf(worst, sizeof(worst), "; first: %s, hand %d, %d: lay %d, shown %d, missing %d, two %d, empty %d, %d at the end", refused ? "refused" : "drawn", by, k, lay, w.begun, w.missing, w.two, w.empty,
                                          w.inHand);
                    }
                }
    Report("N9", "his own gun on the floor as another is drawn: it lies there in every picture, refused or not", bad == 0 && before > cases, "%d of %d, %d pictures without it (%d with every draw left out)%s", cases - bad, cases,
           missing, before, worst);
}

void Stopped() {
    {
        // The step not run any more after a draw (a seat, the mod's hands off): the trigger fires again; the pull of before never does.
        int bad = 0;
        for (const bool pulled : {false, true}) {
            hn::Trigger t;
            unsigned long long now = 1000;
            const float none[2] = {}, pull[2] = {0.0f, 1.0f};
            hn::Beat(t, now);
            hn::Shown(t, 1);
            for (int k = 0; k < 5; ++k, now += 14)
                hn::Beat(t, now), bad += !hn::FireStep(t, pulled && k > 1 ? pull : none, 20, now).block;
            int blocked = 0;
            for (int k = 0; k < 200; ++k, now += 14) {
                const hn::Fire f = hn::FireStep(t, none, 20, now);
                blocked += f.block, bad += f.press;
            }
            bad += blocked > 20 || t.phase != hn::Trigger::Phase::kNone;
            const hn::Fire f = hn::FireStep(t, pull, 20, now);
            bad += f.block || f.press || f.holdOff;  // (an ordinary pull)
        }
        Report("N10a", "no frame of the hands' for a while: the trigger isn't held back for good, nothing fires by itself", bad == 0, "%d bad", bad);
    }
    {
        // Update left before the hands ran, the frame after tells it.
        const bool rule = !hn::Missed(41, 42) && hn::Missed(40, 42) && hn::Missed(5, 42) && !hn::Missed(0xFFFFFFFFu, 0);
        hn::Trigger t;
        const float none[2] = {}, pull[2] = {0.0f, 1.0f};
        hn::Shown(t, 1);
        hn::FireStep(t, none, 20, 1000), hn::FireStep(t, pull, 20, 1014);
        hn::Over(t, false, 1028), hn::Drop(t);
        const hn::Fire held = hn::FireStep(t, pull, 20, 1042), after = hn::FireStep(t, none, 20, 1056);
        hn::Trigger o;
        hn::Shown(o, 1);
        hn::FireStep(o, none, 20, 1000), hn::FireStep(o, pull, 20, 1014);
        const bool owed = hn::Over(o, true, 1028);
        hn::Drop(o);
        const hn::Fire gone = hn::FireStep(o, none, 20, 1042);
        Report("N10b", "... and as they run again nothing of it is left: no shot of a minute ago", rule && held.holdOff && !held.press && !after.press && owed && !gone.press && !gone.block, "%d %d %d %d", rule, held.holdOff, owed, gone.press);
    }
    {
        int bad = 0;
        for (const int hz : {30, 60, 72, 90, 120, 144})
            for (int k = 0; k <= hz * 13 / 20; ++k)  // (0.65 s without a gun of the game's)
                bad += !hn::ArmsStay(static_cast<uint32_t>(k), static_cast<unsigned long long>(k * 1000 / hz), true);
        const bool plain = hn::ArmsStay(30, 5000, false) && !hn::ArmsStay(31, 100, false), over = !hn::ArmsStay(300, 2100, true);
        Report("N10c", "the arms stay the mod's through 0.65 s without a gun, 30 to 144 pictures a second; not shown, 30 pictures as ever", bad == 0 && plain && over, "%d bad, %d %d", bad, plain, over);
    }
}

void Frames() {
    // The grip at the hand's place and the sights along the hand's line, whatever the two guns.
    double at = 0.0, line = 0.0, own = 0.0;
    for (int k = 0; k < 200; ++k) {
        const float y = 0.31f * static_cast<float>(k), p = 0.17f * static_cast<float>(k % 9);
        float from[12];
        const float cy = std::cos(y), sy = std::sin(y), cp = std::cos(p), sp = std::sin(p);
        const float m[9] = {cy, sy * sp, sy * cp, 0, cp, -sp, -sy, cy * sp, cy * cp};
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c)
                from[r * 4 + c] = m[r * 3 + c];
        from[3] = 0.2f, from[7] = -0.1f, from[11] = -0.4f;
        hn::Grip a, b;
        a.at[0] = 0.01f, a.at[1] = -0.05f, a.at[2] = 0.03f, a.up = 0.4f, a.right = -0.2f;
        b.at[0] = -0.003f, b.at[1] = -0.07f, b.at[2] = -0.08f, b.up = 1.3f + 0.01f * static_cast<float>(k % 20), b.right = 0.1f;
        float out[12], same[12];
        if (!hn::Onto(from, a, b, out) || !hn::Onto(from, a, a, same)) {
            at = 1.0;
            break;
        }
        for (int r = 0; r < 3; ++r) {
            const auto place = [r](const float* g, const float* v) { return g[r * 4] * v[0] + g[r * 4 + 1] * v[1] + g[r * 4 + 2] * v[2] + g[r * 4 + 3]; };
            at = std::fmax(at, std::fabs(place(from, a.at) - place(out, b.at)));
        }
        for (int i = 0; i < 12; ++i)
            own = std::fmax(own, std::fabs(same[i] - from[i]));
        // Each gun's sights' line: its frame times its turn's transpose; the two are one.
        float ta[9], tb[9];
        gunprofile::SightsTurn(a.up, a.right, ta);
        gunprofile::SightsTurn(b.up, b.right, tb);
        for (int r = 0; r < 3; ++r)
            for (int c = 0; c < 3; ++c) {
                float la = 0, lb = 0;
                for (int i = 0; i < 3; ++i)
                    la += from[r * 4 + i] * ta[c * 3 + i], lb += out[r * 4 + i] * tb[c * 3 + i];
                line = std::fmax(line, std::fabs(la - lb));
            }
    }
    Report("N5", "its grip where the other's was, along the same line; its own frame for itself", at < 1e-6 && line < 1e-5 && own < 1e-6, "%.2e m, %.2e, %.2e", at, line, own);
}

// input's fire button about a gun shown, and the game's gun under it: one round a press (single shots) or a round every 0.1 s while down (automatic).
struct Shooter {
    hn::Trigger t;
    int rounds = 20, oldRounds = 12;
    bool old = true, automatic = false, wasDown = false, heldOff = false;
    int fired = 0, wrong = 0, pressesSeen = 0;
    double readyAt = 0.0, lastShot = -1.0, hz = 72.0;
    const char* over = nullptr;
    void Frame(double now, float pull, bool read = true) {
        const float p[2] = {0.0f, pull};
        const hn::Fire f = hn::FireStep(t, p, read ? (old ? oldRounds : rounds) : -1, static_cast<unsigned long long>(100000.0 + now * 1000.0));
        over = f.over ? f.over : over;
        bool down = (pull >= 0.6f || f.press) && !f.block;
        if (pull < 0.4f)
            heldOff = false;
        if (f.holdOff)
            heldOff = true;
        if (heldOff && !f.press)
            down = false;
        pressesSeen += down && !wasDown;
        if (down && old)
            ++wrong;
        else if (down && now >= readyAt && (automatic ? now - lastShot >= 0.1 : !wasDown))
            ++fired, --rounds, lastShot = now;
        wasDown = down;
    }
};

void Triggers() {
    const auto run = [](bool automatic, double from, double to, double ready, bool read, Shooter& s) {
        // The gun shown from 0, the game's own from 0.33 s, able to fire from ready on; the trigger down from..to.
        s.automatic = automatic, s.readyAt = ready;
        hn::Shown(s.t, 1);
        for (int k = 0; k < static_cast<int>(2.8 * s.hz); ++k) {
            const double now = k / s.hz;
            if (s.old && now >= 0.33) {
                s.old = false;
                hn::Over(s.t, true, static_cast<unsigned long long>(100000.0 + now * 1000.0));
            }
            s.Frame(now, now >= from && now < to ? 1.0f : 0.0f, read);
        }
    };
    int bad = 0, cases = 0;
    double latest = 0.0;
    for (const double hz : {30.0, 72.0, 90.0, 144.0})
        for (const bool automatic : {false, true})
            for (double ready = 0.33; ready < 1.05; ready += 0.07)
                for (double from = 0.04; from < 0.24; from += 0.05) {
                    Shooter s;
                    s.hz = hz;
                    run(automatic, from, from + 0.08, ready, true, s);  // a tap while it's shown
                    ++cases;
                    bad += s.fired != 1 || s.wrong;
                    latest = std::fmax(latest, s.lastShot - std::fmax(ready, 0.33));
                }
    Report("N6a", "a tap while it's shown: one round, as soon as the game lets it, at 30 to 144 pictures a second", bad == 0 && latest < 0.17, "%d of %d; at most %.2f s after the game lets it", cases - bad, cases, latest);
    {
        // Begun as the game's gun comes, 0.5 in that very picture, or a moment after it.
        int wrong = 0, tried = 0;
        for (const double hz : {30.0, 72.0, 144.0})
            for (double from = 0.30; from < 0.60; from += 0.01) {
                Shooter s;
                s.hz = hz, s.readyAt = 0.75;
                hn::Shown(s.t, 1);
                for (int k = 0; k < static_cast<int>(2.8 * hz); ++k) {
                    const double now = k / hz;
                    if (s.old && now >= 0.33)
                        s.old = false, hn::Over(s.t, true, static_cast<unsigned long long>(100000.0 + now * 1000.0));
                    s.Frame(now, static_cast<float>(std::clamp((now - from) / 0.06, 0.0, 1.0)) * (now < from + 0.2 ? 1.0f : 0.0f));
                }
                ++tried;
                wrong += s.fired != 1 || s.wrong;
            }
        Report("N6g", "a pull on its way down as the gun comes, or just after it: one round, once the game lets it", wrong == 0, "%d of %d", tried - wrong, tried);
    }
    {
        Shooter s, a;
        run(false, 0.1, 2.0, 0.5, true, s);
        run(true, 0.1, 2.0, 0.5, true, a);
        Report("N6b", "pulled and held: a single shot once, an automatic goes on", s.fired == 1 && s.wrong == 0 && a.fired > 8 && a.wrong == 0, "%d, %d", s.fired, a.fired);
    }
    {
        Shooter s, l;
        run(true, -1.0, 0.8, 0.4, true, s);
        const int held = s.fired;
        run(true, -1.0, 0.8, 0.4, true, l);
        for (int k = 0; k < 40; ++k)
            l.Frame(3.0 + k / 72.0, k > 10 ? 1.0f : 0.0f);
        Report("N6c", "held from before the squeeze: nothing till it's let go, then as ever", held == 0 && s.wrong == 0 && l.fired > 2, "%d, then %d", held, l.fired);
    }
    {
        Shooter s;
        s.rounds = 0;
        run(false, 0.1, 0.2, 5.0, true, s);
        Shooter b;
        run(false, 0.1, 0.2, 0.33, false, b);
        Report("N6d", "an empty gun isn't pressed again and again; one whose rounds can't be read once", s.pressesSeen <= 1 && b.fired == 1 && b.pressesSeen == 1, "%d presses; %d fired in %d", s.pressesSeen, b.fired,
               b.pressesSeen);
    }
    {
        // Refused by another rule: once. Not taken over (refused, a load): nothing owed.
        hn::Trigger t;
        hn::Shown(t, 0);
        const float none[2] = {}, pulled[2] = {1.0f, 0.0f};
        hn::FireStep(t, none, -1, 1000);
        const bool blocked = hn::FireStep(t, pulled, -1, 1010).block;
        hn::Shown(t, 0);  // (another gun asked for in between: still owed)
        const bool owed = hn::Over(t, true, 1020) && hn::FireStep(t, none, 20, 1030).press;
        hn::Refused(t);
        const bool once = !hn::FireStep(t, none, 20, 1040).press;
        hn::Shown(t, 0);
        hn::FireStep(t, none, -1, 1000);
        hn::FireStep(t, pulled, -1, 1010);
        const bool no = !hn::Over(t, false, 1020) && hn::FireStep(t, pulled, 20, 1030).holdOff && !hn::FireStep(t, pulled, 20, 1040).press;
        Report("N6e", "refused by another rule: once; the gun never came: that pull fires nothing", blocked && owed && once && no, "%d %d %d %d", blocked, owed, once, no);
    }
    {
        hn::Trigger t;
        const float pulled[2] = {1.0f, 1.0f};
        const hn::Fire f = hn::FireStep(t, pulled, 20, 1000);
        Report("N6f", "with no gun shown nothing of the trigger is touched", !f.block && !f.press && !f.fresh && !f.holdOff, "-");
    }
}

std::string Text(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::ostringstream o;
    o << f.rdbuf();
    std::string t = o.str();
    t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
    return t;
}
int Times(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}

void Word() {
    hn::g_on = true;
    char off[] = "gun 1\r\nholsternow 0\r\nbulletspeed 1\r\n", none[] = "gun 1\r\n", on[] = "holsternow 1\n";
    const bool a = hn::ReadWord(off) && !hn::On() && !std::strstr(off, "holsternow") && std::strstr(off, "bulletspeed 1");
    const bool b = hn::ReadWord(none) && hn::On();
    const bool c = !hn::ReadWord(on) && hn::On() && !hn::ReadWord(nullptr) && hn::On();
    Report("N7a", "the word: 0 takes it away, no line or no file is on; its line taken out", a && b && c, "%d %d %d", a, b, c);
    World w = Holding(0);
    w.nothingKept = kGun[1];
    Pick(w, 1);
    w.Run(1.0f);
    Report("N7b", "nothing kept of it yet: as before, with the game's own first picture", w.begun == 0 && w.inHand == 1 && w.two == 0, "%d empty", w.empty);
    const std::string hands = Text("src/hands.cpp"), skin = Text("src/skin.cpp"), input = Text("src/input.cpp"), own = Text("src/holsternow.inl");
    const bool found = hands.size() > 1000 && skin.size() > 1000 && input.size() > 1000 && own.size() > 1000;
    const size_t stowed = hands.find("t.stowed = now.holder == Holder::kStowed || hr.unseenAtPlace || hr.drawWaits;"), step = hands.find("NowStep(p, f, hf, hr, enabled);");
    const size_t draw = hands.find("NowDraw(t);"), set = hands.find("skin::SetHands(handed ? &t : nullptr);");
    const size_t changed = hands.find("OnGunChanged(p, enabled);"), arrives = hands.find("NowArrives(p);");
    Report("N7c", "hands.cpp: after the change of gun, after the game's gun is left out, before the hands are handed on",
           found && stowed < step && step - stowed < 200 && draw < set && set - draw < 40 && changed < arrives && Times(hands, "NowGloves(t, fromHead, toView);") == 1 && Times(hands, "NowAim(") == 1, "%zu %zu %zu", step - stowed,
           set - draw, arrives - changed);
    Report("N7d", "skin.cpp keeps every held gun's draws for it, reads its word twice; input.cpp asks it at the fire button",
           Times(skin, "holsternow::ReadWord(") == 2 && Times(skin, "|| holsternow::On()") == 1 && Times(input, "= NowFire(leftPull, rightPull);") == 1, "%d %d", Times(skin, "holsternow::ReadWord("),
           Times(input, "NowFire("));
    const size_t gate = hands.find("\n    EmptyHandsStep(t);"), away = hands.find("\n    NowKnifeAway(t);");
    Report("N7f", "the knife gone from the hand after its own gate and empty hands'; its draws, the M416's and the SMAW's kept", gate < away && away - gate < 40 && Times(skin, "    KeepForHolster(which, ctx") == 4,
           "%zu, %d", away - gate, Times(skin, "KeepForHolster(which, ctx"));
    Report("N7e", "the gun's own draws left out in every picture it's shown", Times(own, "t.stowed = !g_now.lies;") == 1 && Times(own, "holsternow::Asks(seen, ask)") == 1 && Times(own, "skin::HoldArms(") == 2 && Times(skin, "holsternow::ArmsStay(") == 1, "-");
}

void Walls() {
    const std::string hands = Text("src/hands.cpp"), own = Text("src/holsternow.inl"), run = Text("src/solidrun.cpp"), floor = Text("src/floorhands.inl");
    const size_t gloves = own.find("void NowGloves("), solid = own.find("NowSolidGun(t, fromHead, toView, h, g_now.view, front, move);"), glove = own.find("NowGlove(t, 1, g_now.view, right);");
    const size_t gun = hands.find("bool SolidGun(const skin::HandTargets& t"), leaves = hands.find("if (NowSolid())\n        return false;");
    const size_t both = hands.find("bool SolidHands("), on = hands.find("if (NowOn(s))"), drawn = hands.find("if (!h.drawn)", both);
    Report("N11a", "the gun shown at walls by its own shape: once a frame, before the hand is put on it, that hand with it",
           gloves < solid && solid < glove && glove != std::string::npos && gun < leaves && leaves - gun < 400 && both < on && on < drawn && Times(own, "NowSolidGun(t, fromHead, toView, h, nullptr, false, move);") == 2 && Times(run, "if (!in.shown)") == 1,
           "-");
    const size_t serial = hands.find("++g_updateSerial;"), watch = hands.find("NowWatch();"), off = hands.find("if (!g_on) {", serial);
    Report("N11b", "the hands' stop told before any of Update's ways out; the gun on the floor's copy drawn beside",
           serial < watch && watch < off && watch - serial < 60 && Times(hands, "|| NowLies(h.looseId);") == 1 && Times(floor, "bool NowLies(int looseId);") == 1 && Times(own, "g_nowStepped = g_updateSerial;") == 1, "-");
}

}  // namespace

int main() {
    Draws();
    Picks();
    Knives();
    Middles();
    Ends();
    Lying();
    Stopped();
    Frames();
    Triggers();
    Word();
    Walls();
    std::printf("holsternowtest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
