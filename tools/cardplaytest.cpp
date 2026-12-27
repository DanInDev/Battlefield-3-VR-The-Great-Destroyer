// When each picture of the player's own controller comes (src/cardplay.h as cardplay.cpp runs it, on a clock and a pair of controllers of the test's own):
// the tank's six in their order for a player who does everything at once, one who does nothing, one under fire, one who fires all the time; a load in the
// middle; what he knows already; the game's own tips; the mounted gun's two and a left-handed player's; the jet's checklist in its order and out of it, a step
// done before its card, a death, a card that can't be seen; the cards' own fade in the signs' flag; the boost asked for once; the game's tips, held back, not seen; every hint of the campaign on a card, a grip's sign or left alone for a reason;
// the tank's cabin: how to sit back after all the others, how to go in again as soon as he sits there, both learned by doing them, card or none;
// weapon.txt's words.
#include <cstdio>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../src/cardplay.h"

using namespace cardplay;

static int g_checks = 0, g_failed = 0;
#define CHECK(x) (++g_checks, (x) ? 0 : (++g_failed, std::printf("FAILED %s line %d: %s\n", __func__, __LINE__, #x)))

// taught.h's rules: missed twice is taught.
static std::map<Sign, int> g_taught;  // 1 once, 2 taught
static const Book kBook{[](Sign s) { return g_taught[s] != 2; }, [](Sign s) { g_taught[s] = 2; }, [](Sign s) { g_taught[s] = g_taught[s] ? 2 : 1; }};

struct Came {
    std::string what;
    double at, gone = -1.0;
};
// A player and his frames.
struct Run {
    Lessons lessons;
    Doing doing;
    Fight fight;
    Pads pads;
    Place place = Place::kTank;
    bool play = true, leftHanded = false, seen = true;
    bool cabin = false, out = false;  // the tank's cabin can be used; he sits back in it
    double now = 100.0;
    std::vector<Came> came;
    int up = -1;
    double fade = 0.0;  // s: how long the signs' own flag stays up after a card, as the drawer has it (0: no flag at all)
    bool sign = false;  // a sign of the mod's own stands there
    double fadesTill = -1.0;
    Signs signs;
    void Frame(double dt = 1.0 / 72) {
        now += dt;
        pads.out = out;
        doing.Step(pads, dt < 0.1 ? dt : 0.1);
        if (pads.trigger[1] > 0.6f)
            fight.Fires(now);
        LessonIn in;
        if (up >= 0)
            fadesTill = now + fade;
        in.now = now, in.place = place, in.play = play && !signs.Step(now, up >= 0, sign || (fade > 0.0 && now < fadesTill)), in.leftHanded = leftHanded, in.seen = seen;
        in.cabin = cabin, in.out = out;
        in.quiet = fight.Quiet(now), in.calm = fight.Calm(now, !kBook.show(Sign::kCardTankFire));
        const int row = lessons.Step(in, doing, kBook);
        if (row != up) {
            if (up >= 0)
                came.back().gone = now;
            if (row >= 0)
                came.push_back({kLessons[row].words, now});
            CHECK(row < 0 || up < 0);  // (never one right after another)
        }
        up = row;
    }
    void For(double seconds) {
        for (const double end = now + seconds; now < end;)
            Frame();
    }
    std::string Order() const {
        std::string s;
        for (const Came& c : came)
            s += (s.empty() ? "" : ", ") + c.what;
        return s;
    }
};
static const char* const kAll = "DRIVE, TURN THE TURRET, FIRE, HOLD TO ZOOM, THERMAL VIEW, CHANGE GUN";
static void Everything(Pads& p) {
    p.left[1] = 1.0f, p.right[0] = 1.0f;
    p.trigger[0] = p.trigger[1] = p.grip[0] = p.grip[1] = 1.0f;
    p.leftClick = p.rightClick = p.a = p.x = p.y = true;
}

// Everything at once: all six in their order, each two seconds, two empty between, each once in his life.
static void EverythingAtOnce() {
    g_taught.clear();
    Run r;
    Everything(r.pads);
    r.For(120.0);
    CHECK(r.Order() == kAll);
    CHECK(!r.came.empty() && r.came[0].at - 100.0 >= 3.0 && r.came[0].at - 100.0 < 3.2);
    for (size_t i = 0; i < r.came.size(); ++i) {
        CHECK(r.came[i].gone - r.came[i].at >= kLeastFor - 0.001 && r.came[i].gone - r.came[i].at < kLeastFor + 0.6);
        CHECK(i == 0 || r.came[i].at - r.came[i - 1].gone >= kEmptyFor - 0.001);
    }
    Run again;  // (Fear No Evil: nothing left to teach)
    Everything(again.pads);
    again.For(60.0);
    CHECK(again.came.empty());
}
// Nothing at all: each five seconds, in their order, once; the same six once more after a break, then never.
static void Nothing() {
    g_taught.clear();
    Run r;
    r.For(60.0);
    CHECK(r.Order() == kAll);
    for (const Came& c : r.came)
        CHECK(c.gone - c.at >= kUpFor - 0.001 && c.gone - c.at < kUpFor + 0.05);
    r.For(30.0);
    CHECK(r.came.size() == 6);  // (still the same quiet stretch)
    r.play = false;
    r.For(5.0);
    r.play = true;
    r.For(60.0);
    CHECK(r.Order() == std::string(kAll) + ", " + kAll);
    r.play = false, r.For(5.0), r.play = true, r.For(200.0);
    CHECK(r.came.size() == 12);
    g_taught.clear();
    Run u;  // (what draws them shows none: nothing was taught)
    u.seen = false;
    u.For(60.0), u.play = false, u.For(3.0), u.play = true, u.For(60.0);
    CHECK(u.came.size() == 12 && kBook.show(Sign::kCardTankDrive) && g_taught[Sign::kCardTankDrive] == 0);
}
// As the real drawer has it: the signs' flag is up for our own card and 0.43 s after it. The six come once each in their order all the same; a sign that is
// another's keeps them away.
static void OwnFade() {
    g_taught.clear();
    Run r;
    r.fade = 0.43;
    r.For(60.0);
    CHECK(r.Order() == kAll);
    CHECK(!r.came.empty() && r.came.back().gone > 0.0 && r.came.back().gone - 100.0 < 45.0);
    g_taught.clear();
    Run s;
    s.fade = 0.43;
    s.For(4.0);
    CHECK(s.up == 0);
    s.sign = true, s.For(20.0);
    CHECK(s.came.size() == 1);
    s.sign = false, s.For(4.0);
    CHECK(s.came.size() == 2);
}
// The boost, asked for by the game's tip and by nothing else: a hit, a load or five seconds take nothing from it.
static void Boost() {
    const auto know = [] {
        g_taught.clear();
        for (const Lesson& l : kLessons)
            g_taught[l.sign] = l.asked ? 0 : 2;
    };
    know();
    Run r;
    r.For(20.0);
    CHECK(r.came.empty());
    r.lessons.Ask(Sign::kCardTankBoost, r.now, kBook), r.For(1.0);
    CHECK(r.Order() == "BOOST");
    r.fight.Hit(r.now), r.For(kHitFor + 4.0);
    CHECK(r.Order() == "BOOST, BOOST");
    know();
    Run l;
    l.lessons.Ask(Sign::kCardTankBoost, l.now, kBook), l.lessons.Reset(), l.For(4.0);
    CHECK(l.Order() == "BOOST");
    l.For(6.0), l.play = false, l.For(3.0), l.play = true, l.For(9.0);  // (not done: once more in the next quiet stretch, then he knows it)
    CHECK(l.Order() == "BOOST, BOOST");
    l.play = false, l.For(3.0), l.play = true, l.For(20.0);
    CHECK(l.Order() == "BOOST, BOOST" && !kBook.show(Sign::kCardTankBoost));
    know();
    Run o;  // (named long ago, in another mission: not here)
    o.lessons.Ask(Sign::kCardTankBoost, o.now, kBook), o.place = Place::kNone;
    o.For(kAskedMost + 1.0), o.place = Place::kTank, o.For(30.0);
    CHECK(o.came.empty());
}
// A stretch that never ends: what was missed comes again after a long while of an empty view.
// The tank's cabin. His hands go to his face, both grips held, and he sits back; or he is back in the full view.
static const char* const kBack = "HOLD BOTH GRIPS BESIDE YOUR FACE, PUSH AWAY";
static const char* const kIn = "GRIP THE SCREEN'S SIDES, PULL IT TO YOUR FACE";
static void Hands(Run& r, bool out) {
    r.pads.grip[0] = r.pads.grip[1] = 1.0f, r.For(0.4);
    r.out = out, r.For(0.4);
    r.pads.grip[0] = r.pads.grip[1] = 0.0f;
}
static void TankKnown() {
    g_taught.clear();
    for (const Lesson& l : kLessons)
        if (l.place == Place::kTank && !OfCabin(l.act))
            g_taught[l.sign] = 2;
}
static void Cabin() {
    // After all the others, and nine seconds long; not done it comes once more in another quiet stretch, then never. Not a word of it where there is no cabin.
    g_taught.clear();
    Run r;
    r.cabin = true;
    r.For(70.0);
    CHECK(r.Order() == std::string(kAll) + ", " + kBack);
    CHECK(r.came.back().gone - r.came.back().at >= kUpForTwo - 0.001 && r.came.back().gone - r.came.back().at < kUpForTwo + 0.05);
    CHECK(kBook.show(Sign::kCardTankSitBack));
    r.play = false, r.For(5.0), r.play = true, r.For(80.0);
    CHECK(r.came.size() == 14 && r.came.back().what == kBack && !kBook.show(Sign::kCardTankSitBack));
    r.play = false, r.For(5.0), r.play = true, r.For(80.0);
    CHECK(r.came.size() == 14);
    TankKnown();
    Run none;
    none.For(120.0);
    none.place = Place::kGun, none.cabin = true, none.For(30.0);  // (a mounted gun has none)
    CHECK(none.came.size() == 2 && none.Order().find("FACE") == std::string::npos && kBook.show(Sign::kCardTankSitBack));

    // He knows the others (0.2.0's player): it is the first thing, and as he does it the card goes at once and is learned. Three quiet seconds later the way in.
    TankKnown();
    Run k;
    k.cabin = true;
    k.For(3.5);
    CHECK(k.up == LessonOf(Sign::kCardTankSitBack));
    k.pads.grip[0] = k.pads.grip[1] = 1.0f, k.For(1.0);
    CHECK(k.up == LessonOf(Sign::kCardTankSitBack) && kBook.show(Sign::kCardTankSitBack));  // (both grips alone aren't it)
    k.out = true, k.Frame();
    CHECK(k.up < 0 && k.lessons.event == Event::kDone && !kBook.show(Sign::kCardTankSitBack));
    const double since = k.now;
    k.pads.grip[0] = k.pads.grip[1] = 0.0f, k.For(4.0);
    CHECK(k.up == LessonOf(Sign::kCardTankSitIn) && k.came.back().at - since >= 3.0 && k.came.back().at - since < 3.2);
    Hands(k, false);
    CHECK(k.up < 0 && !kBook.show(Sign::kCardTankSitIn));
    Hands(k, true), k.For(30.0), Hands(k, false), k.For(30.0);
    CHECK(k.Order() == std::string(kBack) + ", " + kIn);

    // By himself, before a card said so: that one never comes. The way in does, before what is left of the others; and one that was up is gone with the view,
    // not counted against him, and comes again.
    g_taught.clear();
    Run s;
    s.cabin = true;
    s.For(3.5);
    CHECK(s.up == LessonOf(Sign::kCardTankDrive));
    Hands(s, true);
    CHECK(s.up < 0 && s.came.size() == 1 && s.came[0].gone - s.came[0].at < 1.5 && !kBook.show(Sign::kCardTankSitBack) && g_taught[Sign::kCardTankDrive] == 0);
    s.For(4.0);
    CHECK(s.came.size() == 2 && s.came[1].what == kIn && s.up >= 0);
    // A scene takes him back into the full view: no doing of his, so the way in is still to be told. The others go on in there too.
    s.out = false, s.play = false, s.For(5.0), s.play = true;
    CHECK(s.up < 0 && kBook.show(Sign::kCardTankSitIn) && g_taught[Sign::kCardTankSitIn] == 0);
    Hands(s, true), s.For(3.0);
    CHECK(s.came.size() == 3 && s.came[2].what == kIn);
    s.For(60.0);
    CHECK(s.Order() == std::string("DRIVE, ") + kIn + ", " + kIn + ", " + kAll);
    CHECK(g_taught[Sign::kCardTankSitIn] == 1);
    // Back in and out while nobody shows anything: known.
    TankKnown();
    Run q;
    q.play = false, q.cabin = true;
    q.For(2.0), Hands(q, true), q.For(2.0), Hands(q, false), q.play = true, q.For(20.0), Hands(q, true), q.For(20.0);
    CHECK(q.came.empty() && !kBook.show(Sign::kCardTankSitBack) && !kBook.show(Sign::kCardTankSitIn));
    // It can't be drawn any more (its word taken out while the card stands): no card for it.
    TankKnown();
    Run w;
    w.cabin = true, w.For(4.0);
    CHECK(w.up == LessonOf(Sign::kCardTankSitBack));
    w.cabin = false, w.Frame();
    CHECK(w.up < 0 && kBook.show(Sign::kCardTankSitBack));
}
static void NoBreak() {
    g_taught.clear();
    Run r;
    r.For(300.0);
    CHECK(r.came.size() == 12 && r.came[6].at - r.came[5].gone >= kStretch - 0.1);
}
// He does each when he sees it: gone a second later.
static void Answers() {
    g_taught.clear();
    Run r;
    for (const double end = 160.0; r.now < end;) {
        r.pads = Pads{};
        if (r.up >= 0 && r.now - r.came.back().at > 2.5)
            Everything(r.pads);
        r.Frame();
    }
    CHECK(r.Order() == kAll);
    for (const Came& c : r.came)
        CHECK(c.gone - c.at > 3.4 && c.gone - c.at < 4.1);
}
// Under fire: the card goes at once, none while the hits go on nor for a while after, then the same one again; it isn't held against him.
static void UnderFire() {
    g_taught.clear();
    Run r;
    r.For(4.0);
    CHECK(r.up == 0);
    r.fight.Hit(r.now), r.Frame();
    CHECK(r.up < 0 && r.lessons.event == Event::kCut && kBook.show(Sign::kCardTankDrive) && g_taught[Sign::kCardTankDrive] == 0);
    for (int i = 0; i < 20; ++i) {
        r.For(1.0);
        r.fight.Hit(r.now);
        CHECK(r.up < 0);
    }
    r.For(kHitFor + 2.5);
    CHECK(r.up < 0);
    r.For(1.0);
    CHECK(r.up == 0 && r.came.size() == 2);
    // Cut again and again once it was long enough to be read: as good as shown.
    for (int i = 0; i < 6; ++i)
        r.For(3.0), r.fight.Hit(r.now), r.For(kHitFor + 3.5);
    CHECK(!kBook.show(Sign::kCardTankDrive));
    // Arcs drawn every frame for a minute and more aren't hits: the cards come all the same.
    g_taught.clear();
    Run d;
    for (int i = 0; i < 72 * 55; ++i)
        d.fight.Hit(d.now), d.Frame();
    CHECK(d.came.empty());
    for (int i = 0; i < 72 * 12; ++i)
        d.fight.Hit(d.now), d.Frame();
    CHECK(d.came.size() == 1);
}
// He fires (once he knows how): none comes, one that is up stays. A trigger he never lets go of keeps nothing away for good.
static void Firing() {
    g_taught.clear();
    g_taught[Sign::kCardTankDrive] = g_taught[Sign::kCardTankTurret] = g_taught[Sign::kCardTankFire] = 2;
    Run r;
    for (int i = 0; i < 40; ++i) {  // a shot every two seconds
        r.pads.trigger[1] = 1.0f, r.For(0.2), r.pads.trigger[1] = 0.0f, r.For(1.8);
        CHECK(!(i >= 1 && i < 11) || r.up < 0);
    }
    CHECK(!r.came.empty() && r.came[0].at - 100.0 >= kMostShots - 0.5);
    r = Run{};
    g_taught[Sign::kCardTankZoom] = 0;
    r.For(4.0);
    CHECK(r.up == 3);
    r.pads.trigger[1] = 1.0f, r.For(1.0);
    CHECK(r.up == 3);
}
// A load in the middle, the headset off, the seat left: the card is gone and comes again.
static void Loads() {
    g_taught.clear();
    Run r;
    r.For(4.0);
    CHECK(r.up == 0);
    r.lessons.Reset(), r.Frame();
    CHECK(r.up < 0 && kBook.show(Sign::kCardTankDrive));
    r.For(4.0);
    CHECK(r.up == 0);
    r.Frame(3.0);  // (no frames for three seconds)
    CHECK(r.up < 0);
    r.For(4.0);
    CHECK(r.up == 0 && r.came.size() == 3);
    r.place = Place::kNone, r.Frame();
    CHECK(r.up < 0);
    r.For(30.0);
    CHECK(r.came.size() == 3);
    r.place = Place::kTank, r.For(4.0);
    CHECK(r.up == 0 && r.came.size() == 4);
}
// What he knows doesn't come: Fear No Evil after half of Thunder Run.
static void Known() {
    g_taught.clear();
    for (const Sign s : {Sign::kCardTankDrive, Sign::kCardTankTurret, Sign::kCardTankFire})
        g_taught[s] = 2;
    Run r;
    r.For(40.0);
    CHECK(r.Order() == "HOLD TO ZOOM, THERMAL VIEW, CHANGE GUN");
}
// The game's own tip names one: it comes next, the others after it; one he knows isn't asked again.
static void Asked() {
    g_taught.clear();
    Run r;
    for (const char* sid : {"ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA", "ID_H_MES_SP_TANK_120_MM_CANNON", "ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN"})
        CHECK(LessonOf(LessonOfTip(sid)) >= 4);
    CHECK(LessonOfTip("ID_H_MES_SP_TANK_BOOST_SPEED") == Sign::kCardTankBoost && LessonOfTip(nullptr) == Sign::kCount);
    CHECK(r.lessons.Ask(Sign::kCardTankThermal, r.now, kBook));
    r.For(60.0);
    CHECK(r.Order() == "THERMAL VIEW, DRIVE, TURN THE TURRET, FIRE, HOLD TO ZOOM, CHANGE GUN");
    CHECK(r.lessons.Ask(Sign::kCardTankBoost, r.now, kBook));  // (never by itself, seen in every other run here; once the game names it)
    r.For(8.0);
    CHECK(r.came.size() == 7 && r.came.back().what == "BOOST");
    g_taught[Sign::kCardTankZoom] = 2;
    CHECK(!r.lessons.Ask(Sign::kCardTankZoom, r.now, kBook) && !r.lessons.Ask(Sign::kWalk, r.now, kBook));
}
// A mounted gun: both grips, then the trigger, in the middle of the fight; it fires by either.
static void Gun() {
    g_taught.clear();
    Run r;
    r.place = Place::kGun, r.leftHanded = true;
    r.fight.Hit(r.now), r.For(1.0);
    CHECK(r.up >= 0 && std::strcmp(kLessons[r.up].words, "HOLD THE GUN") == 0);
    r.pads.grip[0] = 1.0f, r.For(1.5);
    CHECK(kBook.show(Sign::kCardGunHold));  // (one hand isn't both)
    r.pads.grip[1] = 1.0f, r.Frame();
    CHECK(!kBook.show(Sign::kCardGunHold));
    r.For(4.0);
    CHECK(r.up == LessonOf(Sign::kCardGunFire));
    r.pads.trigger[1] = 1.0f, r.Frame();
    CHECK(!kBook.show(Sign::kCardGunFire));
    g_taught[Sign::kCardGunFire] = 0;
    Run o;
    o.place = Place::kGun, o.For(1.0), o.pads.trigger[0] = 1.0f, o.Frame();
    CHECK(o.up == LessonOf(Sign::kCardGunFire) && !kBook.show(Sign::kCardGunFire));
    // Both hands on it already as he comes to it, or firing already: nothing is taught that he is doing, the rest is.
    for (int fires = 0; fires < 2; ++fires) {
        g_taught.clear();
        Run a;
        a.place = Place::kGun, a.pads.grip[0] = a.pads.grip[1] = 1.0f, a.pads.trigger[fires ? 0 : 1] = fires ? 1.0f : 0.0f;
        a.For(3.0);
        CHECK(!kBook.show(Sign::kCardGunHold) && (fires ? a.came.empty() : a.came.size() == 1 && a.up == LessonOf(Sign::kCardGunFire)));
        CHECK(kBook.show(Sign::kCardGunFire) == (fires == 0));
    }
    // (the tank's lessons come whole, whatever he does already: the owner's own wish of 2026-12-22)
    g_taught.clear();
    Run t;
    t.pads.left[1] = 1.0f;
    t.For(12.0);
    CHECK(!t.came.empty() && t.came[0].what == "DRIVE");
    g_taught[Sign::kCardTankFire] = g_taught[Sign::kCardTankDrive] = g_taught[Sign::kCardTankTurret] = 0;
    Doing d;
    Pads p;
    p.trigger[0] = 1.0f, d.Step(p, 0.1);
    CHECK(!d.Does(Act::kRightTrigger));  // (the tank's is the right one alone)
    CHECK(For(Act::kRightTrigger, true, true) == Act::kLeftTrigger && For(Act::kRightTrigger, true, false) == Act::kRightTrigger && For(Act::kRightTrigger, false, true) == Act::kRightTrigger);
}
// The jet's checklist as the level's own prompts ask it: the card is the step's, as long as the game asks; in any order; one done before its card; a death.
struct Jet {
    Asks asks;
    double now = 50.0;
    int shown = -1;
    double shownAt = 0.0;
    std::vector<std::string> came;
    int own = 0;  // frames the game's own line stood
    void Frame(std::vector<const char*> asked, bool up = true, bool can = true) {
        now += 1.0 / 72;
        for (const char* sid : asked) {
            const int row = PromptOf(sid, -1);
            asks.Asked(row, now);
            own += !LeftOut(row, asks.From(row), shown, shownAt, up, can, now);
        }
        const int row = can ? asks.Now(now) : -1;
        if (row != shown) {
            shown = row, shownAt = now;
            if (row >= 0)
                came.push_back(kPrompts[row].words);
        }
    }
    void For(double seconds, std::vector<const char*> asked, bool up = true, bool can = true) {
        for (const double end = now + seconds; now < end;)
            Frame(asked, up, can);
    }
};
#define JET(s) "ID_H_MES_SP_JET_" s
// The takeoff's card: the thumb first, then the button, by turns, while a thumbs up gives it; else the button; no other step's.
static void TakesOff() {
    const Ask& a = kPrompts[PromptOf(JET("PRESS_E_FOR_TAKEOFF"), -1)];
    CHECK(ShownFor(a, true, 0.0) == Act::kThumbUp && ShownFor(a, true, 4.9) == Act::kThumbUp && ShownFor(a, true, 5.1) == Act::kButtonY && ShownFor(a, true, 7.9) == Act::kButtonY && ShownFor(a, true, 8.1) == Act::kThumbUp);
    CHECK(ShownFor(a, false, 0.0) == Act::kButtonY && ShownFor(a, false, 9.0) == Act::kButtonY && ShownFor(a, true, -1.0) == Act::kThumbUp);
    for (const Ask& other : kPrompts)
        CHECK(&other == &a || ShownFor(other, true, 0.0) == other.act);
}
static void Checklist() {
    const char* const steps[] = {JET("PRESS_E_TO_CLOSE_CANOPY"), "ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE_FLAPS_AND_STABILAZORS", "ID_H_OBJ_SP_JET_CHECK_RIGHT_SIDE_FLAPS_AND_STABILAZORS",
                                 JET("TO_ENABLE_HELMET_HMD"), JET("WEAPON_SELECT_1"), JET("TO_FIRE_CANNON"), JET("WEAPON_SELECT_2"), JET("TO_FIRE_MISSILE"), JET("TO_LAUNCH_FLARES"),
                                 JET("PRESS_E_FOR_TAKEOFF")};
    const Act acts[] = {Act::kButtonY, Act::kTurnHead, Act::kTurnHead, Act::kButtonY, Act::kLeftStickFlickLeft, Act::kRightTrigger, Act::kLeftStickFlickRight, Act::kRightTrigger,
                        Act::kLeftTrigger, Act::kButtonY};
    Jet j;
    for (int i = 0; i < 10; ++i) {
        CHECK(PromptOf(steps[i], -1) >= 0 && kPrompts[PromptOf(steps[i], -1)].act == acts[i]);
        j.For(i == 3 ? 90.0 : 4.0, {steps[i]});  // (the helmet asked for a minute and a half: its card never tires)
        CHECK(j.shown == PromptOf(steps[i], -1) && j.now - j.shownAt > 3.9);
        j.For(kAskedFor + 0.05, {});
        CHECK(j.shown < 0);  // (the game waits no longer: gone at once, not after a clock)
        j.For(2.0, {});
    }
    CHECK(j.came.size() == 10 && j.own == 0);
    // The wrong order, two at once: the one that came last; back to the first when that is done.
    Jet w;
    w.For(1.0, {steps[8]}), w.For(1.0, {steps[8], steps[4]}), w.For(1.0, {steps[8]});
    CHECK(w.came.size() == 3 && w.came[0] == "FLARES" && w.came[1] == "GUN" && w.came[2] == "FLARES");
    CHECK(w.own >= 72 && w.own < 72 + 72 * (kAskedFor + 0.1));  // (the other one's own line stays the game's meanwhile)
    // Done before the card could come: the game asks for a frame or two, nothing is left standing.
    Jet d;
    d.Frame({steps[0]}), d.Frame({steps[0]}), d.For(1.0, {});
    CHECK(d.shown < 0 && d.came.size() == 1);
    // A death: the game asks no more; the checkpoint asks again from an earlier step.
    Jet k;
    k.For(2.0, {steps[6]}), k.asks.Reset(), k.For(0.05, {});
    CHECK(k.shown < 0);
    k.For(2.0, {steps[4]});
    CHECK(k.shown == PromptOf(steps[4], -1) && k.came.size() == 2);
    // No card is seen (a controller without that button), the pod's one flat picture: the game's own line stays.
    Jet n;
    n.For(3.0, {steps[0]}, false);
    CHECK(n.own > 72 * 2 && n.own < 72 * 2.5);
    Jet p;
    p.For(1.0, {JET("SELECT_JDAMS_WEAPON2")}, true, false);
    CHECK(p.own == 72 || p.own == 73);
    CHECK(p.shown < 0);
    // One text on two keys: the pod's HARM missiles on E and on 1.
    CHECK(kPrompts[PromptOf(JET("SELECT_HARM_MISSILES_WEAPON1"), 35)].act == Act::kButtonY && kPrompts[PromptOf(JET("SELECT_HARM_MISSILES_WEAPON1"), 16)].act == Act::kLeftStickFlickLeft);
    CHECK(PromptOf("ID_H_INT_SP_BANK_BREACH", 35) < 0 && PromptOf(nullptr, 0) < 0 && PromptOf("", 0) < 0);
}
// The game's own tips: a card a row, done or five seconds, a wait while none may stand; a tip with a row the cards don't have stays the game's.
static void Tips() {
    g_taught.clear();
    Notes n;
    Doing d;
    Pads p;
    double now = 10.0;
    bool seen = true;
    uint64_t taught = 0;
    const auto run = [&](double seconds, bool can = true, bool left = false) {
        int row = -1;
        for (const double end = now + seconds; now < end;)
            now += 1.0 / 72, d.Step(p, 1.0 / 72), row = n.Step(now, can, seen, d, left, kBook), taught |= n.teaches;
        return row;
    };
    run(0.1);
    n.Put(TipOf("ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS"), now), n.Put(TipOf("ID_H_MES_SP_NEW_YORK_FIRE"), now), n.Put(TipOf("ID_H_MES_SP_NEW_YORK_ZOOM"), now);
    n.Put(TipOf("ID_H_MES_SP_NEW_YORK_RELOAD"), now), n.Put(TipOf("ID_H_MES_SP_NEW_YORK_RELOAD"), now);
    CHECK(run(1.0) == TipOf("ID_H_MES_SP_NEW_YORK_FIRE"));
    p.trigger[1] = 1.0f;
    run(0.2, true, true);
    CHECK(kBook.show(Sign::kFire));  // (left-handed: his own trigger alone)
    run(0.2);
    CHECK(!kBook.show(Sign::kFire));
    p = Pads{};
    CHECK(run(1.2) == TipOf("ID_H_MES_SP_NEW_YORK_RELOAD"));
    CHECK(run(3.0, false) == -1 && n.Any());  // (a quick-time event: it waits, its time with it)
    CHECK(run(4.0) >= 0);
    run(1.5);
    CHECK(!n.Any());
    n.Put(TipOf("ID_H_MES_SP_FINALE_CROUCH"), now);
    p.right[0] = 1.0f, run(3.0);
    CHECK(kBook.show(Sign::kCrouch) && n.Any());  // (turning isn't crouching)
    p.right[0] = 0.0f, p.right[1] = -1.0f, run(0.1);
    CHECK(!kBook.show(Sign::kCrouch));
    p = Pads{}, run(2.0);
    CHECK(!n.Any());
    n.Put(TipOf("ID_H_MES_SP_JET_ ZOOM_CAMERA"), now, 1), run(20.0, false);
    CHECK(!n.Any() && !taught);
    const char* const weapons[] = {"ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS", "ID_H_MES_SP_NEW_YORK_FIRE", "ID_H_MES_SP_NEW_YORK_ZOOM", "ID_H_MES_SP_NEW_YORK_RELOAD"};
    const char* const tank[] = {"ID_H_MES_SP_TANK_AIM_TURRET", "ID_H_MES_SP_TANK_TOGGLE_ZOOM", "ID_H_MES_SP_TANK_FIRE_MAIN_GUN"};
    const char* const boost[] = {"ID_H_MES_SP_TANK_BOOST_SPEED", "ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA"};
    const char* const other[] = {"ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON"};
    CHECK(WholeTip(weapons, 4, true, true) && !WholeTip(weapons, 1, true, true) && !WholeTip(weapons + 2, 1, true, true));
    CHECK(WholeTip(tank, 3, true, false) && !WholeTip(tank, 3, false, true) && !WholeTip(boost, 2, true, false) && WholeTip(boost, 2, true, true) && WholeTip(boost + 1, 1, false, false));
    CHECK(!WholeTip(other, 1, true, true) && !WholeTip(other, 0, true, true));
    // What was shown is kept only as its card is seen: each row its own lesson, the row without a card (the sight) with the first.
    tipsonce::Row rows[4];
    for (int i = 0; i < 4; ++i)
        rows[i] = {weapons[i], false};
    const uint64_t all = tipsonce::LessonsOf(rows, 4), reload = tipsonce::LessonsOf(rows + 3, 1);
    CHECK(reload && RowTeaches(weapons, 4, 1, all) == (all & ~reload) && RowTeaches(weapons, 4, 3, all) == reload && RowTeaches(weapons, 4, 3, all & ~reload) == 0);
    const auto put = [&] {
        for (int i = 0; i < 4; ++i)
            n.Put(TipOf(weapons[i]), now, RowTeaches(weapons, 4, i, all));
    };
    // One of the mod's own tips is up for eight seconds as the game sends it: both cards come after it, their time whole.
    put(), run(8.0, false);
    CHECK(!taught && run(4.9) == TipOf(weapons[1]) && taught == (all & ~reload));
    CHECK(run(4.9) == TipOf(weapons[3]) && taught == all);
    run(0.5);
    CHECK(!n.Any());
    // Its drawer holds it back two seconds: its five seconds begin when it is seen.
    taught = 0, seen = false, put(), run(2.0);
    CHECK(!taught && n.Any());
    seen = true;
    CHECK(run(4.8) == TipOf(weapons[1]));
    n.Reset(), taught = 0;
    // Never seen, a death on the way: it isn't kept as shown, so the game's tip comes again another time.
    seen = false, put(), run(10.0);
    CHECK(!n.Any() && !taught);
    seen = true, put(), run(0.2), n.Reset(), run(1.0);
    CHECK(!n.Any() && !taught);
    // The tank's tips are the lessons': known once a lesson is.
    CHECK(TipBits(Sign::kCardTankBoost) && TipBits(Sign::kCardTankDrive) && !TipBits(Sign::kCardGunFire));
}

// Every prompt and tip of the campaign (docs/research/prompt-words.md, read from the game's own files): on a card, on a grip's own sign, or left to the game
// for the reason here.
struct Left {
    const char *sid, *why;
};
static constexpr Left kLeft[] = {
    {"ID_H_INT_SP_EARTHQUAKE2_STAB", "[TRIGGER], the mod's own sign"},
    {"ID_H_INT_SP_SNIPER_STEALTH_KILL", "[TRIGGER], the mod's own sign"},
    {"ID_H_INT_SP_FINALE_IRONSIGHT", "no button: the sight comes up to the eye"},
    {"ID_H_MES_SP_FINALE_IRONSIGHT", "no button: the sight comes up to the eye"},
    {"ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON", "no button: the sight comes up to the eye"},
    {"ID_H_MES_SP_EARTHQUAKE2_ZOOM_GUN", "on no control in VR"},
    {"ID_H_MES_SP_VILLA_TOGGLE_FLASHLIGHT", "on no control in VR"},
    {"ID_H_MES_SP_VILLA_INFRA_RED", "on no control in VR"},
};
static void Campaign() {
    std::FILE* f = std::fopen("docs/research/prompt-words.md", "rb");
    if (!f)
        f = std::fopen("../docs/research/prompt-words.md", "rb");
    CHECK(f);
    if (!f)
        return;
    std::string doc;
    char part[4096];
    for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
        doc.append(part, n);
    std::fclose(f);
    int rows = 0, cards = 0, grips = 0, left = 0;
    std::vector<bool> prompts(kPromptCount), tips(kTipCount + 1), lefts(sizeof(kLeft) / sizeof(kLeft[0]));
    const size_t tipsFrom = doc.find("ID_H_MES_PREFABS_AMMO_CRATE_WALK_UP_CLOSE");
    CHECK(tipsFrom != std::string::npos);
    for (size_t at = 0; at < doc.size();) {
        const size_t end = (std::min)(doc.find('\n', at), doc.size());
        const std::string line = doc.substr(at, end - at);
        const bool tip = at + line.size() > tipsFrom;
        at = end + 1;
        std::vector<std::string> cell;
        for (size_t from = 0, bar; line.size() && line[0] == '|' && (bar = line.find(" | ", from)) != std::string::npos; from = bar + 3)
            cell.push_back(line.substr(from, bar - from));
        if (cell.size() != 6 || (cell[1].rfind("ID_H_", 0) != 0 && cell[1].rfind("ID_P_", 0) != 0))
            continue;
        ++rows;
        const char* const sid = cell[1].c_str();
        const std::string& control = cell[5];
        bool known = control.find("grip") != std::string::npos && ++grips;  // (a free hand's grip: doors, ways in, pickups, pushes)
        const int action = cell[3] == "PRESS SPACE" ? 12 : cell[3] == "PRESS E" ? 35 : -1;
        if (const int i = tip ? -1 : PromptOf(sid, action); i >= 0)
            CHECK(!known), prompts[i] = known = true, ++cards;
        else if (tip && (TipOf(sid) >= 0 || LessonOfTip(sid) != Sign::kCount))
            known = true, ++cards, tips[TipOf(sid) >= 0 ? TipOf(sid) : kTipCount] = true;
        for (size_t i = 0; i < lefts.size(); ++i)
            if (std::strcmp(kLeft[i].sid, sid) == 0)
                CHECK(!known || !tip), known = lefts[i] = true, ++left;
        known |= control.find("no box") != std::string::npos;  // (names no button)
        CHECK(known);
        if (!known)
            std::printf("  %s: %s\n", sid, control.c_str());
    }
    std::printf("  the campaign: %d hints, %d on a card, %d a grip's own sign, %d left to the game for a reason\n", rows, cards, grips, left);
    CHECK(rows >= 140);
    for (int i = 0; i < kPromptCount; ++i)
        CHECK(prompts[i]);  // (no row of ours that the game never asks)
    for (int i = 0; i < kTipCount; ++i)
        CHECK(tips[i]);
    for (const bool b : lefts)
        CHECK(b);
    // Every card has words, and a control the Quest has: no button of the others' alone (the fixed header has none), no thumb it can't feel.
    const auto quest = [](Act a) { return a > Act::kNone && a < Act::kCount && a != Act::kThumbUp; };
    for (const Ask& a : kPrompts)
        CHECK(quest(a.act) && a.words && *a.words && std::strlen(a.words) <= 28);
    for (const Tip& t : kTips)
        CHECK(!t.words || (quest(t.act) && std::strlen(t.words) <= 28));
    for (const Lesson& l : kLessons)
        CHECK(quest(l.act) && l.words);
}
static void ReadsWords() {
    char text[] = "  cardplay 0\r\nother 3\r\ncardplaylog 1\r\ncardplayer 0\r\n";
    const Words w = TakeLines(text);
    CHECK(!w.on && w.log && std::strstr(text, "other 3") && std::strstr(text, "cardplayer 0") && !std::strstr(text, "cardplaylog"));
    CHECK(TakeLines(nullptr).on && !TakeLines(nullptr).log);
    char bare[] = "cardplay 0\ncardplay";
    CHECK(TakeLines(bare).on);
    CHECK(std::strcmp(ActName(Act::kTurnHead), "head turned") == 0 && std::strcmp(ActName(Act::kButtonA), "A") == 0 && std::strcmp(ActName(Act::kRightStickHoldDown), "right stick held down") == 0);
    CHECK(CardsOff("a 1\r\n cards 0\r\n") && !CardsOff("cards 0\ncards 1") && !CardsOff("cards") && !CardsOff("cardsx 0\nxcards 0") && !CardsOff("") && !CardsOff(nullptr));
}

int main() {
    EverythingAtOnce(), Nothing(), OwnFade(), Boost(), Cabin(), NoBreak(), Answers(), UnderFire(), Firing(), Loads(), Known(), Asked(), Gun(), Checklist(), TakesOff(), Tips(), Campaign(), ReadsWords();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
