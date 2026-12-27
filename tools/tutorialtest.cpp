// The VR tips and NO AMMO without the game (src/tutorial.h the rules and the table, src/tutorialart.h the pictures, src/tutorialdraw.cpp the drawing itself on
// Windows' software device):
//   u1  the table: no sign and no moment twice, six words at most, a control on every controller, the jump the right stick's click alone, no D-pad, no View
//   u2  a whole first mission by a player who does as he is told: each tip once, one at a time, six seconds apart, then none ever again
//   u3  one who does nothing they say: each at most twice, a minute apart, then never again; one who does it all by himself: no tip at all
//   u4  nothing in a scene, a prompt, a menu, under fire; one that is up is gone at once and comes again; the basics only in the first mission
//   u4b a picture of his controller (cardshow.h) up: no new tip beside it, one that is up stays, and what he does meanwhile counts as known
//   u5  done: it lights, 0.4 s, gone; its fades
//   u6  NO AMMO, NO GRENADES, NO C4, NO CLAYMORES: only for a new try that found nothing left, never while one is or the count isn't known, not within 4 s
//   u7  where they stand: low in front, still as the head turns, after it once it has turned away; by the hand; each eye's own picture at its true distance
//   u8  every picture on every controller made, its control lit apart from the rest; drawn into both eyes, legible on dark, bright and green
//   u9  the player's hands over it; the game's own state put back; nothing drawn, not a byte changed, with nothing to show
//   u10 the wiring: each hook where it was put
//   u11 what a frame costs with nothing up
//   u12 cut short again and again by his own shots, scenes, the headset off: twice at the most all the same; a glimpse is let pass once
//   u13 what isn't a fight's (standing up), isn't his own doing (a pause by the keyboard), isn't in his hands (the pistol in its slot), isn't carried
// Usage: tutorialtest                            (from the project folder)
//        tutorialtest pictures FOLDER            every tip's picture on dark, as raw RGB files (420 x 130)
//        tutorialtest over FOLDER SIDE DEGREES FILE.rgb,WHAT,X,Y ...   a tip (its row) or a word over a picture of the game (raw RGB, SIDE square, so many
//                                                degrees across), its middle that many degrees off the picture's: out as over_N.rgb

#include <windows.h>
#include <d3d11_1.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "../src/tutorial.h"
#include "../src/tutorialdraw.h"

namespace taught {  // (the test's own books: tools/taughttest.cpp has the real ones)
const char* Name(Sign s) {
    static char s_name[16];
    std::snprintf(s_name, sizeof(s_name), "%d", static_cast<int>(s));
    return s_name;
}
}  // namespace taught

namespace {

using namespace tutorial;
using gripicon::Camera;
using gripicon::kDegree;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool ok, const char* fmt, ...) {
    char line[700];
    va_list args;
    va_start(args, fmt);
    std::vsnprintf(line, sizeof(line), fmt, args);
    va_end(args);
    std::printf("%-4s%s  %s: %s\n", id, ok ? "ok  " : "FAIL", what, line);
    ++g_counted;
    g_failed += !ok;
}
double Seconds() {
    LARGE_INTEGER f, t;
    QueryPerformanceFrequency(&f), QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}

int g_book[64] = {};  // 0 new, 1 shown once, 2 taught
const Book kTest{[](Sign s) { return g_book[static_cast<int>(s)] < 2; }, [](Sign s) { g_book[static_cast<int>(s)] = 2; },
                 [](Sign s) { ++g_book[static_cast<int>(s)]; }};
void Fresh() { std::memset(g_book, 0, sizeof(g_book)); }
const auto kReady = [](int) { return true; };
constexpr Family kFamilies[] = {Family::kTouch, Family::kIndex, Family::kFrame, Family::kMixed, Family::kVive};

// ---- u1 ----
void Table() {
    std::set<int> signs;
    std::set<std::string> moments;
    int twice = 0, wordy = 0, bare = 0, jump = 0, foreign = 0, noPicture = 0, most = 0;
    for (const Tip& t : kTips) {
        twice += !signs.insert(static_cast<int>(t.sign)).second;
        twice += !moments.insert(t.when).second;
        for (Family f : kFamilies)
            for (int hand = -1; hand < 2; ++hand)
                for (int turn = 0; turn < 4; ++turn) {
                    const Said s = SaidOf(ControlOf(t, turn & 1), f, hand, turn & 2);
                    const char* deed = DeedOf(t, turn & 1);
                    if (!*s.words) {
                        bare += t.sign != Sign::kMenu || (f != Family::kMixed && f != Family::kVive);
                        continue;
                    }
                    const int words = WordCount(s.words) + WordCount(deed);
                    most = (std::max)(most, words);
                    wordy += words > 6;
                    if (words > 6)
                        std::printf("     %s %s\n", s.words, deed);
                    noPicture += s.icon.art == Art::kNone;
                    jump += t.sign == Sign::kJump && std::strcmp(s.words, f == Family::kVive || f == Family::kMixed ? controlwords::Word(controlwords::kRightStickClick, f) : "RIGHT STICK CLICK") != 0;
                    for (const char* no : {"D-PAD", "DPAD", "VIEW", "NOT IN VR", "SPACE", "KEY"})
                        foreign += std::strstr(s.words, no) != nullptr;
                }
    }
    Report("u1", "the table", twice == 0 && wordy == 0 && bare == 0 && jump == 0 && foreign == 0 && noPicture == 0,
           "%d tips; %d signs or moments twice, %d over six words (the most %d), %d with no control or no picture, %d jumps not the right stick's click, %d D-pads, Views or keys", kTipCount,
           twice, wordy, most, bare + noPicture, jump, foreign);
    // (What a hand's other side is called follows the gun.)
    const Said right = SaidOf(Ctl::kFrontGrip, Family::kTouch, 1, false), left = SaidOf(Ctl::kFrontGrip, Family::kTouch, 0, false);
    const Said ribs = SaidOf(Ctl::kKnife, Family::kTouch, 1, true);
    Report("u1", "the other hand's name", !std::strcmp(right.words, "HOLD LEFT GRIP") && right.icon.left && !std::strcmp(left.words, "HOLD RIGHT GRIP") && !left.icon.left &&
           !std::strcmp(ribs.words, "GRIP AT RIGHT RIBS"), "the gun in the right hand: %s; in the left: %s; the holsters mirrored: %s", right.words, left.words, ribs.words);
}

// ---- A mission of its own, 72 frames a second ----
struct Player {
    Tips tips;
    Facts f;
    std::map<int, int> came;
    std::vector<std::pair<double, int>> order;
    double lastOver = -100.0, leastApart = 1e9, cameAt = 0.0;
    int two = 0, inScene = 0, was = -1, done = 0;
    bool obeys = true;
    double doIn = 1.2;  // s after it comes he does it
    Player() {
        f.now = 100.0, f.play = true, f.first = true, f.gun = true, f.grips = true, f.gunHand = 1, f.magazine = true, f.spare = 30;
        f.knifeCarried = true;
    }
    void Do(Sign s) {
        switch (s) {
        case Sign::kHoldGun: f.squeezed = true; break;
        case Sign::kFire: f.shot = true; break;
        case Sign::kMagazineOut: f.magOut = true; break;
        case Sign::kFreshMagazine: f.freshHeld = true; break;
        case Sign::kSlide: f.rack = false; break;
        case Sign::kFloorGun: f.tookGun = true; break;
        case Sign::kStand: f.turnY = 1.0f, f.stance = 0; break;
        case Sign::kRecenter: f.recentered = true; break;
        case Sign::kWalk: f.walk = 1.0f; break;
        case Sign::kTurn: f.turnX = 1.0f; break;
        case Sign::kSecondHand: f.twoHands = true; break;
        case Sign::kShoulders: f.stowed = true; break;
        case Sign::kSprint: f.sprints = true; break;
        case Sign::kCrouch: f.turnY = -1.0f, f.stance = 1; break;
        case Sign::kJump: f.jumped = true; break;
        case Sign::kProne: f.turnY = -1.0f, f.stance = 2; break;
        case Sign::kKnife: f.knife = true; break;
        case Sign::kMenu: f.menu = true, f.play = false; break;
        case Sign::kGrenade: f.grenadeHeld = true; break;
        case Sign::kLauncher: f.launcher = true; break;
        case Sign::kUnderbarrel: f.m320 = true; break;
        case Sign::kClaymore: f.chargeHeld = 1; break;
        case Sign::kC4: f.chargeHeld = 2; break;
        case Sign::kLiftLid: f.lidUp = true; break;
        case Sign::kLadder: f.tookLadder = true; break;
        case Sign::kBolt: f.rack = false; break;
        default: break;
        }
    }
    void Rest() {  // what lasts a moment only
        f.tookGun = f.shot = f.click = f.hurt = f.recentered = f.jumped = f.sprints = f.knife = f.menu = f.grenadeHeld = f.launcher = f.m320 = f.stowed = f.lidUp = f.tookLadder = false;
        f.chargeHeld = 0, f.turnX = f.turnY = 0.0f, f.play = true;
    }
    Up Frame() {
        f.now += 1.0 / 72.0;
        const Up u = tips.Step(f, kTest, kReady);
        const int tip = u.tip;
        if (tip >= 0 && !f.play && !(kTips[tip].sign == Sign::kMenu) && u.alpha > 0.0f && f.now - lastPlay > kCut + 0.03)
            ++inScene;
        if (f.play)
            lastPlay = f.now;
        if (tip != was) {
            if (was >= 0)
                lastOver = f.now;
            if (tip >= 0) {
                two += was >= 0;
                leastApart = (std::min)(leastApart, f.now - lastOver);
                ++came[static_cast<int>(kTips[tip].sign)];
                order.push_back({f.now, tip});
                cameAt = f.now;
            }
            was = tip;
        }
        return u;
    }
    void For(double seconds) {
        for (const double end = f.now + seconds; f.now < end;) {
            const bool now = obeys && was >= 0 && f.now - cameAt > doIn && f.now - cameAt < doIn + 0.7;
            if (now)
                Do(kTips[was].sign);
            else
                Rest();
            Frame();
        }
        Rest();
    }
    double lastPlay = 100.0;
};

// ---- u4b ----
void BesideACard() {
    Fresh();
    Player p;
    p.obeys = false;
    p.f.squeezed = true;
    p.f.card = true;
    p.For(20.0);
    const int beside = static_cast<int>(p.order.size());
    p.Rest(), p.f.recentered = true;
    p.Frame();
    p.Rest();
    const bool knows = !kTest.show(Sign::kRecenter);
    p.f.card = false;
    p.For(4.0);
    const int first = p.was;
    p.f.card = true;  // (it comes while the tip is up: the card waits, not the tip)
    p.For(1.5);
    Report("u4", "beside a picture of his controller", beside == 0 && knows && first >= 0 && p.was == first, "none begins in 20 s of it (%d); what he does meanwhile is known: %s; one comes after it and stays as another picture is asked for: %s",
           beside, knows ? "yes" : "NO", first >= 0 && p.was == first ? "yes" : "NO");
}

// ---- u2 ----
void FirstMission() {
    Fresh();
    Player p;
    p.For(90.0);             // held, fired, recenter, walk, turn ...
    p.f.walk = 0.9f;         // he walks on
    p.For(40.0);
    p.f.walk = 0.0f, p.f.stance = 0;  // (up again from lying)
    p.f.click = true;        // the gun clicks empty
    p.Frame();
    p.For(0.3);
    p.f.click = true, p.Frame();
    p.For(9.0);              // the magazine out ...
    p.f.magOut = true;
    p.For(8.0);              // a fresh one
    p.f.magOut = false, p.f.rack = true, p.f.freshHeld = false;
    p.For(9.0);              // the slide
    p.f.longGun = true, p.f.guns = 2, p.f.floorGun = true;
    p.For(160.0);
    int once = 0, more = 0, missing = 0;
    for (const Tip& t : kTips)
        if (t.first) {
            const int n = p.came[static_cast<int>(t.sign)];
            once += n == 1, more += n > 1, missing += n == 0;
            if (n != 1)
                std::printf("     sign %d (%s) came %d times\n", static_cast<int>(t.sign), t.deed, n);
        }
    std::string said;
    for (const auto& [at, tip] : p.order)
        said += (said.empty() ? "" : ", ") + std::string(kTips[tip].deed);
    Report("u2", "a first mission", once == 18 && more == 0 && missing == 0 && p.two == 0 && p.inScene == 0 && p.leastApart >= kApart - 0.02,
           "%d of 18 tips once, %d more than once, %d never; two at a time %d, the least %.1f s from one to the next, %d in a scene: %s", once, more, missing, p.two, p.leastApart, p.inScene,
           said.c_str());
    const size_t before = p.order.size();
    Player again;
    again.f.longGun = true, again.f.guns = 2, again.f.walk = 0.9f;
    again.For(200.0);
    again.f.click = true, again.Frame();
    again.For(20.0);
    Report("u2", "... and its next start", again.order.empty() && before > 0, "%zu tips the first time, %zu the second", before, again.order.size());

    // The shotgun at the jammed door, with the train's pistol in hand: no grip takes it (the game's own HOLD [X] stands there), so nothing says one does.
    Fresh();
    Player j;
    j.obeys = false, j.f.grips = false, j.f.floorGun = true;
    j.For(200.0);
    const int door = j.came[static_cast<int>(Sign::kFloorGun)];
    j.f.grips = true, j.f.squeezed = true;
    j.For(200.0);
    Report("u2", "no [GRIP AT GUN] where no grip takes it", door == 0 && j.came[static_cast<int>(Sign::kFloorGun)] >= 1, "%d times in 200 s with the pistol, %d in 200 s once the grips hold his guns",
           door, j.came[static_cast<int>(Sign::kFloorGun)] - door);
}

// ---- u3 ----
void NoGoodAtIt() {
    Fresh();
    Player p;
    p.obeys = false;
    p.f.longGun = true, p.f.guns = 2, p.f.squeezed = true;
    double least = 1e9;
    p.For(1500.0);
    std::map<int, double> last;
    int over = 0;
    for (const auto& [at, tip] : p.order) {
        if (last.count(tip))
            least = (std::min)(least, at - last[tip]);
        last[tip] = at;
        over += p.came[static_cast<int>(kTips[tip].sign)] > 2;
    }
    const size_t so = p.order.size();
    p.For(600.0);
    Report("u3", "one who does none of it", over == 0 && so > 0 && least >= kAgain && p.order.size() == so && p.two == 0 && p.leastApart >= kApart - 0.02,
           "%zu shown in 25 minutes, none over twice (%d), the same one no sooner than %.0f s after, none in the ten minutes after that (%zu)", so, over, least, p.order.size() - so);

    Fresh();
    Player k;  // (he knows it all: does each in the first three seconds of play)
    k.obeys = false;
    for (int i = 0; i < 200; ++i) {
        k.Rest();
        static constexpr Sign kAll[] = {Sign::kRecenter, Sign::kHoldGun, Sign::kFire, Sign::kWalk, Sign::kTurn, Sign::kSprint, Sign::kKnife, Sign::kCrouch, Sign::kStand, Sign::kProne, Sign::kStand, Sign::kJump};
        k.Do(kAll[(std::min)(i / 16, 11)]);
        k.f.walk = 1.0f, k.f.turnX = 1.0f, k.f.sprints = true;
        k.Frame();
    }
    k.f.walk = 0.0f;
    k.Rest();
    k.f.menu = true, k.f.play = false;
    k.Frame();
    k.For(120.0);
    std::string left;
    for (const auto& [at, tip] : k.order)
        left += std::string(" ") + kTips[tip].deed;
    Report("u3", "one who knows it", k.order.size() <= 1, "%zu tips in two minutes:%s", k.order.size(), left.c_str());
}

// ---- u4 ----
void NotNow() {
    Fresh();
    Player p;
    p.obeys = false;
    p.f.squeezed = true;
    p.For(1.0);
    int up = 0;
    for (int i = 0; i < 72 * 30; ++i) {  // a scene from before the first
        p.f.play = false;
        up += p.Frame().tip >= 0;
    }
    p.For(4.0);
    const int first = p.was;
    double gone = 0.0;
    if (first >= 0) {
        p.f.play = false;
        for (gone = p.f.now; p.Frame().tip >= 0 && p.f.now - gone < 2.0;) {
        }
        gone = p.f.now - gone;
    }
    const bool still = first >= 0 && g_book[static_cast<int>(kTips[first].sign)] < 2;
    p.Rest();
    p.For(30.0);
    const int soon = p.came[static_cast<int>(kTips[first < 0 ? 0 : first].sign)];
    p.For(60.0);
    Report("u4", "nothing in a scene", up == 0 && first >= 0 && gone < 0.25 && still && soon == 1 && p.came[static_cast<int>(kTips[first < 0 ? 0 : first].sign)] == 2,
           "%d frames with one up in half a minute of scene; one that is up is gone in %.2f s, isn't taught by that and comes once more, a minute later", up, gone);

    // Under fire: hit every two seconds; his own shots keep away all but the few of use between them.
    Fresh();
    Player h;
    h.obeys = false, h.f.squeezed = true, h.f.longGun = true, h.f.guns = 2;
    int hit = 0;
    for (int i = 0; i < 72 * 60; ++i) {
        h.Rest();
        h.f.hurt = i % 144 == 0;
        hit += h.Frame().tip >= 0;
    }
    Fresh();
    Player s;
    s.obeys = false, s.f.squeezed = true, s.f.longGun = true, s.f.guns = 2;
    int calm = 0;
    for (int i = 0; i < 72 * 60; ++i) {
        s.Rest();
        s.f.shot = i % 144 == 0;
        const int tip = s.Frame().tip;
        calm += tip >= 0 && !kTips[tip].fight;
    }
    Report("u4", "nothing in a fight", hit == 0 && calm == 0, "hit every 2 s for a minute: %d frames with a tip; firing every 2 s: %d with one of no use then", hit, calm);

    // An enemy near: a tip of no use then waits, and one that is up is gone at once; what is of use (FIRE) stands.
    Fresh();
    Player n;
    n.obeys = false, n.f.squeezed = true, n.f.longGun = true, n.f.guns = 2, n.f.foeNear = true;
    int near_ = 0, use = 0;
    for (int i = 0; i < 72 * 60; ++i) {
        n.Rest();
        const int tip = n.Frame().tip;
        near_ += tip >= 0 && !kTips[tip].fight, use += tip >= 0 && kTips[tip].fight;
    }
    n.f.foeNear = false;
    int up2 = -1;
    for (int i = 0; i < 72 * 120 && (up2 < 0 || kTips[up2].fight); ++i)
        n.Rest(), up2 = n.Frame().tip;
    n.For(1.0);
    n.f.foeNear = true;
    double left = n.f.now;
    while (n.Frame().tip == up2 && n.f.now - left < 3.0) {
    }
    left = n.f.now - left;
    Report("u4", "nothing over an enemy near", near_ == 0 && use > 0 && up2 >= 0 && left < 0.25, "one near for a minute: %d frames with a tip of no use then, %d with one that is; he comes near: "
           "the one that is up is gone in %.2f s", near_, use, left);

    // Another mission: none of the basics; what first comes there is taught once.
    Fresh();
    Player o;
    o.f.first = false, o.f.longGun = true, o.f.guns = 2, o.f.squeezed = true;
    o.For(60.0);
    const size_t none = o.order.size();
    o.f.grenades = 3, o.f.launcherCarried = true, o.f.m320Carried = true, o.f.claymores = 2, o.f.c4 = 2, o.f.lidAsk = o.f.ladder = true;
    o.For(60.0);
    o.f.claymores = 0;
    o.For(30.0);
    o.f.bolt = o.f.rack = o.f.click = true;
    o.Frame();
    o.For(10.0);
    o.f.seat = Seat::kTank;
    const auto ride = [&](double seconds) {
        for (const double end = o.f.now + seconds; o.f.now < end;) {
            o.Rest();
            const Sign now = o.was >= 0 ? kTips[o.was].sign : Sign::kCount;
            const bool go = o.was >= 0 && o.f.now - o.cameAt > 1.0;
            o.f.leftY = go && now == Sign::kTankDrive ? 1.0f : 0.0f, o.f.leftX = go && now == Sign::kJetTurn ? 1.0f : 0.0f;
            o.f.turnX = go && now == Sign::kTankTurret ? 1.0f : 0.0f;
            o.f.pull[1] = go && (now == Sign::kTankFire || now == Sign::kJetFire || now == Sign::kPodFire) ? 1.0f : 0.0f;
            o.f.pull[0] = go && (now == Sign::kJetFlares || now == Sign::kPodZoom) ? 1.0f : 0.0f;
            o.f.grip[0] = o.f.grip[1] = go && now == Sign::kMountedGun ? 1.0f : 0.0f;
            o.Frame();
        }
        o.f.pull[0] = o.f.pull[1] = 0.0f;
    };
    ride(40.0);
    for (Seat seat : {Seat::kJet, Seat::kPod, Seat::kGun, Seat::kOther})
        o.f.seat = seat, ride(45.0);
    {
        Fresh();
        Player b;
        b.obeys = false, b.f.first = false, b.f.squeezed = true, b.f.bolt = true;
        const int row = TipOf(Sign::kBolt);
        int before = 0, up = 0, again = 0, after = 0;
        for (int i = 0; i < 72 * 20; ++i)
            b.Rest(), before += b.Frame().tip >= 0;
        const auto click = [&] { b.Rest(), b.f.rack = b.f.click = true, b.Frame(); };
        const double at = b.f.now;
        double came = -1.0, went = -1.0;
        click();
        for (int i = 0; i < 72 * 40; ++i) {
            b.Rest();
            const int tip = b.Frame().tip;
            up += tip == row;
            if (tip == row && came < 0.0) came = b.f.now - at;
            if (tip == row) went = b.f.now - at;
        }
        click();
        for (int i = 0; i < 72 * 3; ++i)
            b.Rest(), again += b.Frame().tip == row;
        b.f.rack = false;
        for (int i = 0; i < 72 * 3; ++i)
            b.Rest(), b.Frame();
        const bool taughtNow = !kTest.show(Sign::kBolt);
        click();
        for (int i = 0; i < 72 * 20; ++i)
            b.Rest(), after += b.Frame().tip == row;
        Report("u4b", "a turn bolt by hand", before == 0 && came >= 0.0 && came < 0.5 && went > 15.0 && again > 0 && taughtNow && after == 0,
               "before the click %d frames; it comes %.2f s after it and stands %.1f s; left alone it comes with the next click (%d frames); the bolt worked: taught %d, never again (%d)",
               before, came, went, again, taughtNow, after);
    }
    int once = 0, not1 = 0;
    for (const Tip& t : kTips)
        if (!t.first)
            (o.came[static_cast<int>(t.sign)] == 1 ? once : not1) += 1;
    Report("u4", "another mission", none == 0 && not1 == 0, "%zu basics in a minute; the %d that first come elsewhere once each (%d not)", none, once, not1);
}

// ---- u12 ----
void CutShort() {
    // A later mission: he carries grenades and never takes one by hand, a shot every so many seconds.
    int worst = 0;
    std::string said;
    for (int every : {8, 10, 12, 15, 20}) {
        Fresh();
        Player p;
        p.obeys = false, p.f.first = false, p.f.squeezed = true, p.f.longGun = true, p.f.guns = 2;
        p.f.grenades = 3, p.f.launcherCarried = true, p.f.m320Carried = true;
        for (int i = 0; i < 72 * 60 * 20; ++i) {
            p.Rest();
            p.f.shot = i % (72 * every) == 0;
            p.Frame();
        }
        int most = 0;
        for (const auto& [sign, times] : p.came)
            most = (std::max)(most, times);
        worst = (std::max)(worst, most);
        said += " " + std::to_string(every) + " s: " + std::to_string(p.order.size());
    }
    // ... an hour of the first mission the same way, and with a scene of a second every nine.
    for (int way = 0; way < 2; ++way) {
        Fresh();
        Player p;
        p.obeys = false, p.f.squeezed = true, p.f.longGun = true, p.f.guns = 2, p.f.floorGun = true;
        for (int i = 0; i < 72 * 60 * 60; ++i) {
            p.Rest();
            p.f.shot = way == 0 && i % (72 * 12) == 0, p.f.play = way == 0 || i % (72 * 9) > 72;
            p.Frame();
        }
        for (const auto& [sign, times] : p.came)
            worst = (std::max)(worst, times);
    }
    Report("u12", "cut short again and again", worst <= 3, "the most any one came: %d times (twice, and once more if one was a glimpse); in 20 minutes with a shot every%s in all", worst, said.c_str());

    // A glimpse is let pass once; the second one counts.
    const auto cut = [](Player& p, double up) {
        while (p.was < 0 && p.f.now < 5000.0)
            p.Rest(), p.Frame();
        const int tip = p.was;
        for (const double end = p.f.now + up; p.f.now < end;)
            p.Rest(), p.Frame();
        p.f.play = false;
        for (int i = 0; i < 72; ++i)
            p.Frame();
        return tip < 0 ? 9 : g_book[static_cast<int>(kTips[tip].sign)];
    };
    Fresh();
    Player g;
    g.obeys = false, g.f.first = false, g.f.squeezed = true, g.f.grenades = 2;
    const int one = cut(g, 0.4), two = cut(g, 0.4), three = cut(g, 3.0);
    Report("u12", "a glimpse", one == 0 && two == 1 && three == 2, "0.4 s: %d, 0.4 s again: %d, 3 s: %d (0 new, 1 once more, 2 never again)", one, two, three);

    // The headset off one second after it came, back a minute later: gone at once, counted as the second it was, nothing up as he comes back.
    Fresh();
    Player o;
    o.obeys = false, o.f.first = false, o.f.squeezed = true, o.f.grenades = 2;
    while (o.was < 0 && o.f.now < 5000.0)
        o.Rest(), o.Frame();
    for (int i = 0; i < 36; ++i)
        o.Frame();
    o.f.now += 60.0;
    const Up back = o.Frame();
    Report("u12", "the headset off with one up", back.tip < 0 && o.tips.event == Event::kCut && g_book[static_cast<int>(Sign::kGrenade)] == 0,
           "back a minute later: %s, half a second of it counted as a glimpse (%d)", back.tip < 0 ? "gone" : "still up", g_book[static_cast<int>(Sign::kGrenade)]);
}

// ---- u13 ----
void NotHis() {
    // Behind cover on a knee, firing once a second: no STAND UP. Quiet, by the stick: it comes. By his own knees: never.
    int stand[3] = {};
    for (int way = 0; way < 3; ++way) {
        Fresh();
        for (Sign s : {Sign::kHoldGun, Sign::kFire, Sign::kRecenter, Sign::kWalk, Sign::kTurn, Sign::kCrouch, Sign::kSecondHand, Sign::kShoulders})
            g_book[static_cast<int>(s)] = 2;
        Player p;
        p.obeys = false, p.f.squeezed = true, p.f.stance = 1, p.f.ducked = way == 2;
        for (int i = 0; i < 72 * 120; ++i) {
            p.Rest();
            p.f.stance = 1, p.f.shot = way == 0 && i % 72 == 0;
            p.Frame();
        }
        stand[way] = p.came[static_cast<int>(Sign::kStand)];
    }
    Report("u13", "STAND UP", stand[0] == 0 && stand[1] >= 1 && stand[2] == 0, "firing once a second on a knee: %d; quiet: %d; on his own knees: %d", stand[0], stand[1], stand[2]);

    // A pause that B held didn't make teaches nothing; B held does, tip up or not.
    Fresh();
    Player k;
    k.obeys = false;
    k.Frame();
    k.f.play = false;
    for (int i = 0; i < 200; ++i)
        k.Frame();
    const int keyboard = g_book[static_cast<int>(Sign::kMenu)];
    k.f.menu = true;
    k.Frame();
    Report("u13", "HOLD B", keyboard == 0 && g_book[static_cast<int>(Sign::kMenu)] == 2, "after a pause by the keyboard: %d; after B held: %d (2 taught)", keyboard, g_book[static_cast<int>(Sign::kMenu)]);

    // The pistol counted in its slot while another gun is in the hands.
    HeldIn in;
    in.pistolCounted = true;
    const Held rifle = HeldOf(in);
    in.tubeInHand = in.tubeCounted = true;
    const Held shotgun = HeldOf(in);
    in = HeldIn{}, in.pistolCounted = true, in.launcher = true;
    const Held rocket = HeldOf(in);
    in.launcher = false, in.pistolInHand = true;
    // A gun run dry keeps one round that never fires: none left, so its slide isn't what he is to draw and NO AMMO can be said (seen the wrong way round on
    // 2026-12-22: "PULL SLIDE BACK" over the empty M9).
    const bool left = LeftToFire(1, true, false, false) == 0 && LeftToFire(1, true, true, false) == 0 && LeftToFire(1, true, true, true) == 1 && LeftToFire(1, true, false, true) == 0 &&
                      LeftToFire(31, true, false, false) == 30 && LeftToFire(0, true, false, false) == 0 && LeftToFire(-1, true, false, false) == -1 && LeftToFire(1, false, false, false) == 1;
    Report("u13b", "the round an empty gun keeps", left, "%s", left ? "none left to fire" : "NOT");
    Report("u13", "whose rounds", rifle == Held::kGun && shotgun == Held::kTube && rocket == Held::kLauncher && HeldOf(in) == Held::kPistol,
           "the pistol in its slot: a rifle's, a shotgun's and a launcher's own count; in the hand: its own");

    // Nothing carried: nothing left to teach of what he doesn't have.
    int could = 0, all = 0;
    for (const Tip& t : kTips)
        if (!t.first && t.seat == Seat::kFoot)
            ++all, could += Could(t.sign, Carried{});
    const Carried full{1, 1, 1, true, true, true, true, true};
    int can = 0;
    for (const Tip& t : kTips)
        can += Could(t.sign, full);
    Report("u13", "what isn't carried", could == 0 && all == 8 && can == kTipCount && Named("ID_P_WNAME_M1014", kAwaited) && Named("m1014", kAwaited) && !Named("ID_P_WNAME_AKS74U", kAwaited) &&
           !Named(nullptr, kAwaited), "%d of %d later tips with nothing carried; the jammed door's shotgun by its name", could, all);
}

// ---- u5 ----
void Lights() {
    Fresh();
    Player p;
    p.obeys = false;
    p.For(2.6);
    const int tip = p.was;
    float most = 0.0f, in = 0.0f;
    for (int i = 0; i < 40; ++i) {
        const Up u = p.Frame();
        most = (std::max)(most, u.alpha), in = (std::max)(in, u.bright);
    }
    p.f.squeezed = true;
    const double from = p.f.now;
    double gone = 0.0;
    float lit = 1.0f, bright = 0.0f, whole = 1.0f;
    for (int i = 0; i < 100 && !(gone > 0.0); ++i) {
        const Up u = p.Frame();
        if (u.tip < 0)
            gone = p.f.now - from;
        else if (p.f.now - from < kLit)
            lit = (std::min)(lit, u.lit), bright = (std::max)(bright, u.bright), whole = (std::min)(whole, u.alpha);
    }
    Report("u5", "done", tip == TipOf(Sign::kHoldGun) && most > 0.99f && in == 0.0f && lit == 1.0f && bright > 0.9f && whole > 0.9f && gone > kLit + kOut - 0.02 && gone < kLit + kOut + 0.05 &&
           g_book[static_cast<int>(Sign::kHoldGun)] == 2, "lit and bright (%.2f, %.2f) for %.1f s, gone %.2f s after, taught", lit, bright, kLit, gone);
}

// ---- u6 ----
void NoWords() {
    Empties e;
    EmptyIn base;
    base.play = true, base.gunHand = 1, base.loaded = 0, base.spare = 0;
    double now = 10.0;
    int wrong = 0;
    const auto ask = [&](const EmptyIn& in, bool want, Empty what, int hand, const char* name) {
        now += 10.0;
        const bool got = AskEmpty(in, e, now);
        const bool ok = got == want && (!want || (e.what == what && e.hand == hand));
        wrong += !ok;
        if (!ok)
            std::printf("     %s: %d\n", name, got);
    };
    EmptyIn in = base;
    in.click = true;
    ask(in, true, Empty::kAmmo, -1, "a click with nothing left");
    in.spare = 1;
    ask(in, false, Empty::kAmmo, 0, "a click with one round left in the pouch");
    in.spare = -1;
    ask(in, false, Empty::kAmmo, 0, "a click, the count not known");
    in.spare = 0, in.loaded = 5;
    ask(in, false, Empty::kAmmo, 0, "a click with rounds in the magazine (its handle to be drawn)");
    in.loaded = 0, in.freshHeld = true;
    ask(in, false, Empty::kAmmo, 0, "a click with the last magazine in the other hand");
    in = base, in.play = false, in.click = true;
    ask(in, false, Empty::kAmmo, 0, "a click in a scene");
    in = base, in.belly[0] = in.shut[0] = in.empty[0] = true;
    ask(in, true, Empty::kAmmo, 0, "the left hand at the belly");
    in.loaded = 20;
    ask(in, true, Empty::kAmmo, 0, "... with rounds still in the gun");
    in.spare = 12;
    ask(in, false, Empty::kAmmo, 0, "... a magazine there");
    in = base, in.belly[1] = in.shut[1] = in.empty[1] = true;
    ask(in, false, Empty::kAmmo, 1, "the gun's own hand at the belly");
    in = base, in.belly[0] = in.shut[0] = true;
    ask(in, false, Empty::kAmmo, 0, "a hand that holds something");
    in = base, in.shut[0] = in.empty[0] = true;
    ask(in, false, Empty::kAmmo, 0, "a hand closed anywhere else");
    in = base, in.noGrenade = 0;
    ask(in, true, Empty::kGrenades, 0, "no grenade at the left chest");
    in = base, in.rightChest[0] = in.shut[0] = in.empty[0] = true, in.c4 = 0, in.claymores = 0;
    ask(in, false, Empty::kC4, 0, "the right chest, the level gave none");
    in.hadC4 = true;
    ask(in, true, Empty::kC4, 0, "C4 used up");
    in.c4 = 1;
    ask(in, false, Empty::kC4, 0, "C4 left");
    in.c4 = -1;
    ask(in, false, Empty::kC4, 0, "C4 not known");
    in = base, in.rightChest[1] = in.shut[1] = in.empty[1] = true, in.gunHand = 0, in.claymores = 0, in.hadClaymores = true;
    ask(in, true, Empty::kClaymores, 1, "claymores used up");
    in.c4 = 2, in.hadC4 = true;
    ask(in, false, Empty::kClaymores, 1, "claymores used up, C4 left");
    // The grenade launcher under the rifle open and empty: the belly gives its round, or none, whatever the rifle has left.
    in = base, in.belly[0] = in.shut[0] = in.empty[0] = true, in.spare = 90, in.launcherOpen = true, in.launcherSpare = 0;
    ask(in, true, Empty::kAmmo, 0, "no round for the open launcher, the rifle's pouch full");
    in.spare = 0, in.launcherSpare = 2;
    ask(in, false, Empty::kAmmo, 0, "a round for the open launcher, none for the rifle");
    in = base, in.rightChest[0] = in.shut[0] = in.empty[0] = true, in.c4 = 0, in.hadC4 = true, in.charge = true;
    ask(in, false, Empty::kC4, 0, "the C4's clacker taken there");
    // Again and again: not within four seconds, and only for a new try.
    in = base, in.click = true;
    int shown = 0;
    e = Empties{};
    for (int i = 0; i < 720; ++i)
        now += 1.0 / 72.0, shown += AskEmpty(in, e, now);
    double first = -1.0, last = -1.0;
    e = Empties{};
    e.Ask(Empty::kAmmo, 0, now);
    float most = 0.0f;
    for (double t = 0.0; t < 3.0; t += 1.0 / 72.0) {
        const float a = e.Alpha(now + t);
        most = (std::max)(most, a);
        if (a > 0.0f)
            first = first < 0.0 ? t : first, last = t;
    }
    Squeeze s;
    int fresh = 0;
    for (int i = 0; i < 100; ++i)
        fresh += s.Fresh(true, i < 20 ? 0.9f : i < 40 ? 0.1f : 0.9f);  // held from before, let go, held on
    fresh += 10 * s.Fresh(false, 0.0f) + 10 * s.Fresh(true, 0.9f);      // (its reading lost and back: no new squeeze)
    Report("u6", "the plain words", wrong == 0 && shown == 3 && most > 0.99f && first < 0.02 && last < 1.21 && last > 1.1 && fresh == 1,
           "%d of 22 moments wrong; pulled at every frame for 10 s: %d times (4 s apart); up at once and for %.2f s; a grip held on is one try (%d)", wrong, shown, last, fresh);
}

// ---- u7 ----
Camera Look(float yaw, float pitch) {  // degrees; yaw to the left, pitch up
    Camera c;
    const float a = yaw * kDegree, b = pitch * kDegree;
    const float rows[9] = {std::cos(a), 0, -std::sin(a), std::sin(a) * std::sin(b), std::cos(b), std::cos(a) * std::sin(b), std::sin(a) * std::cos(b), -std::sin(b), std::cos(a) * std::cos(b)};
    std::memcpy(c.rows, rows, sizeof(rows));
    c.eye[0] = 210.0f, c.eye[1] = 34.0f, c.eye[2] = -77.0f;
    c.fov = 100.0f * kDegree, c.aspect = 1.0f, c.along[0] = -0.032f, c.along[1] = 0.032f;
    return c;
}
void Places() {
    Stand s;
    s.Front(Look(20, 0), -1.0f, 0.0, true);
    float side, up;
    SeenAt(Look(20, 0), s.off, side, up);
    const float far0 = std::sqrt(gripicon::Dot(s.off, s.off));
    float was[3];
    std::memcpy(was, s.off, sizeof(was));
    float moved = 0.0f;
    for (int i = 0; i < 72; ++i)  // the head turns 25 degrees and nods: it stands where it was
        s.Front(Look(20 + 25 * std::sin(i * 0.087f), 10 * std::sin(i * 0.2f)), -1.0f, 1 / 72.0, false);
    for (int k = 0; k < 3; ++k)
        moved += std::fabs(s.off[k] - was[k]);
    for (int i = 0; i < 144; ++i)  // turned right round by the stick: it comes along
        s.Front(Look(170, 0), -1.0f, 1 / 72.0, false);
    float side2, up2;
    SeenAt(Look(170, 0), s.off, side2, up2);
    Report("u7", "low in front, and still", std::fabs(up + kUnder) < 0.2f && side < -5.0f && std::fabs(far0 - kAhead) < 0.001f && moved == 0.0f && std::fabs(up2 + kUnder) < 3.0f && std::fabs(side2) < 16.0f,
           "%.1f degrees under the middle, %.1f to the left, %.2f m off; the head turned 25 degrees: moved %.4f m; turned 150: %.1f under, %.1f aside two seconds later", -up, -side, far0, moved,
           -up2, side2);

    // The room's axes into the world's by the look of the same head.
    float worst = 0.0f;
    for (float room : {-170.0f, -40.0f, 0.0f, 75.0f})
        for (float world : {-120.0f, 0.0f, 33.0f, 179.0f}) {
            const Camera a = Look(room, 12), b = Look(world, 12);
            const float turn = TurnBetween(a.rows + 6, b.rows + 6);
            float hand[3], out[3];
            for (int k = 0; k < 3; ++k)
                hand[k] = 0.2f * a.rows[k] - 0.3f * a.rows[3 + k] - 0.4f * a.rows[6 + k];
            Turned(hand, turn, out);
            for (int k = 0; k < 3; ++k)
                worst = (std::max)(worst, std::fabs(out[k] - (0.2f * b.rows[k] - 0.3f * b.rows[3 + k] - 0.4f * b.rows[6 + k])));
        }
    const Camera c = Look(-30, 0);
    float low[3], seen[3];  // a hand at the belly: 60 degrees down, brought to the edge of what he looks at
    for (int k = 0; k < 3; ++k)
        low[k] = -0.55f * c.rows[3 + k] - 0.18f * c.rows[6 + k] - 0.1f * c.rows[k], seen[k] = low[k];
    IntoSight(c, seen);
    SeenAt(c, seen, side, up);
    Report("u7", "by the hand", worst < 1e-4f && !InSight(c, low) && std::fabs(up + kSeenDown) < 0.1f && std::fabs(std::sqrt(gripicon::Dot(seen, seen)) - std::sqrt(gripicon::Dot(low, low))) < 1e-3f,
           "a hand's place in the world within %.5f m; one at the belly: the word %.0f degrees under the middle, %.2f m off as the hand is", worst, -up, std::sqrt(gripicon::Dot(seen, seen)));

    // Each eye's own picture: nearer, further apart.
    float gap[2];
    for (int i = 0; i < 2; ++i) {
        float off[3], out[2][4][4];
        for (int k = 0; k < 3; ++k)
            off[k] = -(i ? 1.8f : 0.45f) * c.rows[6 + k];
        const gripicon::Placed p = PlaceOff(c, off, kTipDegrees, 276.0f);
        const float box[4] = {-138, -138, 138, 138};
        gripicon::Corners(c, 0, p, box, out[0]), gripicon::Corners(c, 1, p, box, out[1]);
        gap[i] = out[0][0][0] / out[0][0][3] - out[1][0][0] / out[1][0][3];
        const float across = (out[0][1][0] / out[0][1][3] - out[0][0][0] / out[0][0][3]) * std::tan(0.5f * c.fov) / kDegree;
        if (i)
            Report("u7", "each eye's own", std::fabs(gap[0] / gap[1] - 4.0f) < 0.05f && std::fabs(across - kTipDegrees) < 0.15f, "four times as far, %.2f times as near together; the ring %.2f degrees across", gap[0] / gap[1],
                   across);
    }
}

// ---- The software device ----
template <typename T>
void Let(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}
struct Screen {
    int side = 2000;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11Texture2D *window = nullptr, *staging = nullptr;
    ID3D11RenderTargetView* target = nullptr;
    bool Start(int eye) {
        side = eye;
        const D3D_FEATURE_LEVEL level = D3D_FEATURE_LEVEL_11_0;
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, &level, 1, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        D3D11_TEXTURE2D_DESC d{};
        d.Width = 2 * side, d.Height = side, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R8G8B8A8_UNORM, d.SampleDesc.Count = 1;
        d.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&d, nullptr, &window)) || FAILED(device->CreateRenderTargetView(window, nullptr, &target)))
            return false;
        d.BindFlags = 0, d.Usage = D3D11_USAGE_STAGING, d.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        return SUCCEEDED(device->CreateTexture2D(&d, nullptr, &staging));
    }
    void Stop() { Let(target), Let(staging), Let(window), Let(ctx), Let(device); }
    void Paint(const float (&colour)[4]) { ctx->ClearRenderTargetView(target, colour); }
    std::vector<uint8_t> Back() {
        std::vector<uint8_t> all(static_cast<size_t>(side) * side * 8);
        ctx->CopyResource(staging, window);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (SUCCEEDED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m))) {
            for (int y = 0; y < side; ++y)
                std::memcpy(&all[static_cast<size_t>(y) * side * 8], static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch, static_cast<size_t>(side) * 8);
            ctx->Unmap(staging, 0);
        }
        return all;
    }
};
void WriteRaw(const std::string& path, const std::vector<uint8_t>& rgb) {
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "wb") == 0 && f) {
        std::fwrite(rgb.data(), 1, rgb.size(), f);
        std::fclose(f);
    }
}
constexpr float kDark4[4] = {0.043f, 0.063f, 0.078f, 1.0f}, kBright4[4] = {0.86f, 0.85f, 0.80f, 1.0f}, kGreen4[4] = {0.235f, 0.290f, 0.172f, 1.0f};

int Wait(int (*ask)(void*), void* what) {
    for (const double end = Seconds() + 60.0; Seconds() < end; Sleep(2))
        if (const int p = ask(what); p >= 0)
            return p;
    return -1;
}
int TipPicture(const Said& s, const char* deed) {
    struct A {
        const Said* s;
        const char* deed;
    } a{&s, deed};
    return Wait([](void* w) { return tutorialdraw::Tip(static_cast<A*>(w)->s->icon, static_cast<A*>(w)->s->words, static_cast<A*>(w)->deed); }, &a);
}
int WordPicture(const char* text) {
    return Wait([](void* w) { return tutorialdraw::Word(static_cast<const char*>(w)); }, const_cast<char*>(text));
}
tutorialdraw::Item ItemAt(const Camera& c, int picture, const float* off, bool tip, float lit, float alpha = 1.0f) {
    tutorialdraw::Item i;
    i.picture = picture, i.lit = lit, i.alpha = alpha;
    float box[4];
    const gripicon::Placed p = PlaceOff(c, off, tip ? kTipDegrees : kWordDegrees, tip ? 276.0f : 53.0f);
    for (int eye = 0; eye < 2; ++eye)
        i.in[eye] = p.ok && tutorialdraw::Box(picture, box) && gripicon::Corners(c, eye, p, box, i.corners[eye]);
    return i;
}
bool WaitReady(Screen& s) {
    tutorialdraw::Start();
    const char* why = nullptr;
    for (const double end = Seconds() + 60.0; Seconds() < end; Sleep(5))
        if (tutorialdraw::Ready(s.device, &why))
            return true;
        else if (why) {
            std::printf("     %s\n", why);
            return false;
        }
    return false;
}

// ---- u8 ----
void Pictures(Screen& s) {
    for (int e = 0; e < 4; ++e)
        WordPicture(EmptyText(static_cast<Empty>(e)));
    int made = 0, all = 0, plain = 0, slow = 0, cut = 0;
    double most = 0.0;
    float wide = 0.0f;
    std::set<std::string> seen;
    for (const Tip& t : kTips)
        for (Family f : kFamilies)
            for (int hand = 0; hand < 2; ++hand) {
                const Said said = SaidOf(t.control, f, hand, false);
                const std::string key = std::string(said.words) + "/" + t.deed;
                if (!*said.words || !seen.insert(key).second)
                    continue;
                ++all;
                const double from = Seconds();
                const int p = TipPicture(said, t.deed);
                const double took = Seconds() - from;
                most = (std::max)(most, took), slow += took > 1.0;
                made += p >= 0;
                float box[4];
                if (p >= 0 && tutorialdraw::Box(p, box))
                    wide = (std::max)(wide, box[2] - box[0]);
                cut += p < 0 || !tutorialdraw::Box(p, box) || box[2] - box[0] > 1250.0f;
                // Its control lit is something else than unlit.
                tutorialart::Two two = tutorialart::Drawn(said.icon);
                float light = 0.0f;
                for (float v : two.lit.at)
                    light = (std::max)(light, v);
                plain += light < 0.5f;
            }
    Report("u8", "every picture", made == all && plain == 0 && cut == 0, "%d of %d made, the slowest in %.0f ms on a thread of its own; %d with nothing lit, %d too wide (the widest %.1f degrees)", made, all, most * 1000.0, plain, cut,
           wide / 276.0f * kTipDegrees);
    int there = 0;
    for (int e = 0; e < 4; ++e)
        there += tutorialdraw::Word(EmptyText(static_cast<Empty>(e))) >= 0;
    Report("u8", "the plain words kept ready", there == 4, "%d of 4 there at once after %d other pictures", there, all);

    // Drawn: both eyes, the words' white against what is round them.
    const Camera c = Look(0, 0);
    float off[3] = {0.0f, 0.0f, -0.9f};
    const Said said = SaidOf(Ctl::kMagazine, Family::kTouch, 1, false);
    const int tip = TipPicture(said, "DROP MAGAZINE"), word = WordPicture("NO AMMO");
    for (int n = 0; n < 2; ++n) {
        const char* const what = n ? "NO AMMO" : "a tip";
        const tutorialdraw::Item item = ItemAt(c, n ? word : tip, off, !n, 1.0f);
        std::string said2;
        bool ok = item.in[0] && item.in[1];
        for (const auto* paint : {&kDark4, &kBright4, &kGreen4}) {
            s.Paint(*paint);
            tutorialdraw::Draw(s.ctx, s.window, &item, 1);
            const std::vector<uint8_t> all2 = s.Back();
            const int ground = static_cast<int>(((*paint)[0] + (*paint)[1] + (*paint)[2]) * 85.0f);
            for (int eye = 0; eye < 2; ++eye) {
                int white = 0, dark = 0, touched = 0;
                for (int y = 0; y < s.side; ++y)
                    for (int x = 0; x < s.side; ++x) {
                        const uint8_t* p = &all2[(static_cast<size_t>(y) * s.side * 2 + eye * s.side + x) * 4];
                        const int l = (p[0] + p[1] + p[2]) / 3;
                        white += p[0] > 180 && p[1] > 190 && p[2] > 200, dark += l < ground - 50, touched += std::abs(l - ground) > 6;
                    }
                // (On the bright ground the ground itself is that white: there the dark round the letters is what tells them.)
                ok &= touched > 1200 && touched < s.side * s.side / 200 && (paint == &kBright4 ? dark > 600 : white > (n ? 300 : 200));
                if (!eye)
                    said2 += " " + std::to_string(white) + "/" + std::to_string(touched) + "/" + std::to_string(dark);
            }
        }
        Report("u8", what, ok, "in both eyes on dark, bright and green (white / touched / darker than the ground, 15 pixels a degree):%s", said2.c_str());
    }
}

// ---- u9 ----
void HandsAndState(Screen& s) {
    const Camera c = Look(0, 0);
    const float off[3] = {0.0f, 0.0f, -0.9f};
    const int tip = TipPicture(SaidOf(Ctl::kWalk, Family::kTouch, 1, false), "WALK");
    tutorialdraw::Item item = ItemAt(c, tip, off, true, 1.0f);
    // A depth with something of the player's (0.2 m) over its left half, the world 5 m off elsewhere.
    ID3D11Texture2D *depth = nullptr, *from = nullptr;
    D3D11_TEXTURE2D_DESC d{};
    d.Width = d.Height = s.side, d.MipLevels = d.ArraySize = 1, d.Format = DXGI_FORMAT_R32_TYPELESS, d.SampleDesc.Count = 1;
    d.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
    s.device->CreateTexture2D(&d, nullptr, &depth);
    D3D11_DEPTH_STENCIL_VIEW_DESC v{};
    v.Format = DXGI_FORMAT_D32_FLOAT, v.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
    ID3D11DepthStencilView* dsv = nullptr;
    s.device->CreateDepthStencilView(depth, &v, &dsv);
    const float zn = 0.06f, zf = 2000.0f, k = zf / (zf - zn);
    const auto at = [&](float metres) { return k - zn * k / metres; };
    int seen[2] = {};
    bool masked = true;
    for (int n = 0; n < 2; ++n) {
        s.ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH, at(n ? 0.2f : 5.0f), 0);
        s.Paint(kDark4);
        for (int eye = 0; eye < 2; ++eye)
            masked &= tutorialdraw::Mask(s.ctx, eye, &item, 1, depth, zn * k, k);
        tutorialdraw::Draw(s.ctx, s.window, &item, 1);
        for (const std::vector<uint8_t> all = s.Back(); const uint8_t p : all)
            seen[n] += p > 200 && p != 255;
    }
    // The game's own state as it was; with nothing up not a byte changed.
    ID3D11BlendState* blend = nullptr;
    D3D11_BLEND_DESC bd{};
    bd.RenderTarget[0].RenderTargetWriteMask = 5;
    s.device->CreateBlendState(&bd, &blend);
    const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
    s.ctx->OMSetBlendState(blend, factor, 0x1234);
    s.ctx->OMSetRenderTargets(1, &s.target, nullptr);  // (the depth is one eye wide: Windows wouldn't take both)
    s.ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_LINELIST);
    const D3D11_VIEWPORT port{3, 4, 50, 60, 0.1f, 0.9f};
    s.ctx->RSSetViewports(1, &port);
    tutorialdraw::Draw(s.ctx, s.window, &item, 1);
    ID3D11BlendState* blend2 = nullptr;
    float factor2[4];
    UINT mask2 = 0, ports = 1;
    ID3D11RenderTargetView* rt = nullptr;
    ID3D11DepthStencilView* ds = nullptr;
    D3D11_PRIMITIVE_TOPOLOGY topology;
    D3D11_VIEWPORT port2{};
    s.ctx->OMGetBlendState(&blend2, factor2, &mask2), s.ctx->OMGetRenderTargets(1, &rt, &ds), s.ctx->IAGetPrimitiveTopology(&topology), s.ctx->RSGetViewports(&ports, &port2);
    const bool same = blend2 == blend && !std::memcmp(factor, factor2, sizeof(factor)) && mask2 == 0x1234 && rt == s.target && ds == nullptr && topology == D3D11_PRIMITIVE_TOPOLOGY_LINELIST &&
                      !std::memcmp(&port, &port2, sizeof(port));
    Let(blend), Let(blend2), Let(rt), Let(ds);
    s.Paint(kGreen4);
    const std::vector<uint8_t> clean = s.Back();
    item.alpha = 0.0f;
    tutorialdraw::Draw(s.ctx, s.window, &item, 1);
    tutorialdraw::Draw(s.ctx, s.window, &item, 0);
    const bool untouched = s.Back() == clean;
    s.ctx->OMSetRenderTargets(0, nullptr, nullptr);
    Let(dsv), Let(depth), Let(from);
    Report("u9", "the hands over it, the game's state", masked && seen[0] > 500 && seen[1] == 0 && same && untouched, "%d bright bytes with the world 5 m off, %d with his hands before it; the state %s; nothing up: %s",
           seen[0], seen[1], same ? "as it was" : "CHANGED", untouched ? "not a byte" : "CHANGED");
}

// ---- u10 ----
bool Has(const char* path, std::initializer_list<const char*> lines) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return false;
    std::string all;
    char part[65536];
    for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
        all.append(part, n);
    std::fclose(f);
    bool ok = true;
    size_t from = 0;
    for (const char* l : lines) {
        const size_t at = all.find(l, from);
        if (at == std::string::npos) {
            std::printf("     %s: \"%s\" isn't there after the one before\n", path, l);
            ok = false;
        } else {
            from = at + std::strlen(l);
        }
    }
    return ok;
}
bool Holds(const char* path, const char* what) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return false;
    std::string all;
    char part[65536];
    for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
        all.append(part, n);
    std::fclose(f);
    return all.find(what) != std::string::npos;
}
// Which of the count's steps down is a shot of his (tutorial.h Shots), at 72 frames a second.
void ShotsSeen() {
    struct Way { const char* name; double pulledFor, countAt; int down; bool written, swapped; int want; };
    const Way ways[] = {
        {"a quick tap, the count down 0.13 s after it began", 0.06, 0.13, 1, false, false, 1},
        {"the trigger held", 0.50, 0.13, 1, false, false, 1},
        {"a shell's worth later", 0.10, 0.35, 1, false, false, 1},
        {"the count down long after the pull", 0.06, 0.80, 1, false, false, 0},
        {"no pull at all", 0.0, 0.13, 1, false, false, 0},
        {"the mod's own write (a magazine out)", 0.06, 0.13, 3, true, false, 0},
        {"another gun in the hand", 0.06, 0.13, 3, false, true, 0},
        {"a whole magazine gone at once", 0.06, 0.13, 12, false, false, 0},
    };
    bool ok = true;
    for (const Way& w : ways) {
        Shots shots;
        int seen = 0;
        for (int i = 0; i < 144; ++i) {
            const double t = 10.0 + i / 72.0, on = i / 72.0 - 0.5;  // (the pull begins after half a second)
            const bool down = on >= w.countAt;
            seen += shots.Step(t, w.swapped && down ? 7 : 6, down ? 15 - w.down : 15, w.written && down ? 1u : 0u, on >= 0.0 && on < w.pulledFor ? 1.0f : 0.0f);
        }
        if (seen != w.want)
            std::printf("     %s: %d shots seen, %d wanted\n", w.name, seen, w.want), ok = false;
    }
    Shots burst;  // (seven taps, 0.45 s apart, as in the train's first fight)
    int seven = 0;
    for (int i = 0; i < 72 * 5; ++i) {
        const double t = i / 72.0, in = std::fmod(t, 0.45);
        const int fired = (std::min)(7, static_cast<int>(t / 0.45) + (in >= 0.13 ? 1 : 0));
        seven += burst.Step(t, 6, 16 - fired, 0, t < 7 * 0.45 && in < 0.06 ? 1.0f : 0.0f);
    }
    ok &= seven == 7;
    Report("u14", "a round of his that left, by a quick tap too", ok, "eight ways the count goes down, and seven taps of the M9");
}
void Wiring() {
    bool ok = Has("src/xr_runtime.cpp", {"hands::Update(head);", "tutorialrun::Step(head);", "tutorialrun::Present(swap);", "gripicon::Present(swap);"});
    ok &= Has("src/gripicon_run.cpp", {"tutorialrun::EyePicture(ctx, picture, b.camera, depth, b.nearPlane, b.farPlane);", "if (tutorialrun::Up())", "tutorialrun::Also("});
    ok &= Has("src/gearsounds.cpp", {"void Dry(const char* why) {", "tutorialrun::NoteClick();", "if (!g_words.dry)"});
    ok &= Has("src/hands.cpp", {"tutorialrun::NoteLauncherOpen();", "tutorialrun::NoteClick(!skin::M320AloneHeld());", "PlayTube(\"dry\"), tutorialrun::NoteClick();"});
    ok &= Has("src/hands.cpp", {"heldMag = handmag::Update(hf);", "beltguns::SeeLid(hf, heldMag);"});
    ok &= Has("src/tutorial_run.cpp", {"const lidsign::Seen lid = beltguns::TakeLid();", "f.lidAsk = g_lidAsk.Step(now, lid), f.lidUp = lid.up;", "Gather(rounds);"});
    ok &= Has("src/grenades.cpp", {"grenade::Update(g_set, f, g_state);", "tutorialrun::NoteGrenades("});
    ok &= Has("src/charges.cpp", {"charge::Update(g_now, f, g_state);", "tutorialrun::NoteCharges("});
    ok &= Has("src/input.cpp", {"tutorialrun::NoteMenu();", "SendKey(pausemenu::kScanEscape, true);", "tutorialrun::NoteProfile(name);", "tutorialrun::NoteRecentered();", "tutorialrun::NoteSticks("});
    ok &= Has("src/skin.cpp", {"tutorialrun::ReadWords(nullptr);", "tutorialrun::ReadWords(text);"});
    ok &= Has("src/tutorial_run.cpp", {"loaded = LeftToFire(loaded, skin::HeldByHand() || (skin::RifleInHand() && ammo::MagazineSize() >= 5), skin::MagazineOut(), ammo::LiveInChamber());"});
    ok &= Has("src/tutorial_run.cpp", {"in.pistolInHand = skin::TrainPistolInHand();", "const Held held = HeldOf(in);", "const bool pistol = rounds.held == Held::kPistol"});
    Report("u10", "the wiring", ok, "nine files' hooks where they were put");
    // Where the grip icon asks whether a gun on the ground gets a sign (not in every branch yet), it must ask what has been taught.
    if (!Holds("src/gripicon_run.cpp", "bool SignOverGun()")) {
        std::printf("u10 SKIP  the sign over a gun: gripicon_run.cpp has no SignOverGun here\n");
        ++g_skipped;
    } else {
        Report("u10", "the sign over a gun", Holds("src/gripicon_run.cpp", "tutorialrun::SignOverGun()") && Holds("src/gripicon_run.cpp", "tutorialrun::KeepsSign("),
               "gripicon_run.cpp's SignOverGun asks tutorialrun::SignOverGun(), its LaidOut tutorialrun::KeepsSign(id) (docs/research/vr-tips.md has the two lines)");
    }
}

// ---- u11 ----
void Cost() {
    for (int& b : g_book)
        b = 2;
    Tips t;
    Facts f;
    f.play = f.first = f.gun = f.grips = f.magazine = true, f.gunHand = 1;
    Empties e;
    EmptyIn in;
    in.play = true;
    constexpr int kTimes = 200000;
    float sum = 0.0f;
    const double from = Seconds();
    for (int i = 0; i < kTimes; ++i) {
        f.now += 1.0 / 72.0;
        sum += t.Step(f, kTest, kReady).alpha + AskEmpty(in, e, f.now) + e.Alpha(f.now);
    }
    const double all = (Seconds() - from) / kTimes * 1e6;
    Report("u11", "what a frame costs", all < 1.0 && sum == 0.0f, "%.3f us with nothing up, all the rules run (the mod skips them once all is taught)", all);
}

// ---- pictures for looking at ----
void WriteAll(Screen& s, const std::string& folder) {
    const Camera c = Look(0, 0);
    const float off[3] = {0.0f, 0.0f, -0.9f};
    int n = 0;
    const auto save = [&](const char* name, int picture, bool tip, float lit) {
        const tutorialdraw::Item item = ItemAt(c, picture, off, tip, lit);
        s.Paint(kDark4);
        tutorialdraw::Draw(s.ctx, s.window, &item, 1);
        const std::vector<uint8_t> all = s.Back();
        std::vector<uint8_t> rgb;
        const int w = 420, h = 130, x0 = (s.side - w) / 2, y0 = (s.side - h) / 2;
        for (int y = 0; y < h; ++y)
            for (int x = 0; x < w; ++x) {
                const uint8_t* p = &all[(static_cast<size_t>(y0 + y) * s.side * 2 + x0 + x) * 4];
                rgb.insert(rgb.end(), p, p + 3);
            }
        char path[300];
        std::snprintf(path, sizeof(path), "%s\\%02d_%s.rgb", folder.c_str(), n++, name);
        WriteRaw(path, rgb);
    };
    for (const Tip& t : kTips)
        save("tip", TipPicture(SaidOf(t.control, Family::kTouch, 1, false), t.deed), true, 1.0f);
    save("index_menu", TipPicture(SaidOf(Ctl::kMenu, Family::kIndex, 1, false), "GAME MENU"), true, 1.0f);
    save("wands_magazine", TipPicture(SaidOf(Ctl::kMagazine, Family::kVive, 1, false), "DROP MAGAZINE"), true, 1.0f);
    save("unlit", TipPicture(SaidOf(Ctl::kMagazine, Family::kTouch, 1, false), "DROP MAGAZINE"), true, 0.0f);
    for (int e = 0; e < 4; ++e)
        save("word", WordPicture(EmptyText(static_cast<Empty>(e))), false, 0.0f);
}
// Over the game's own pictures: raw RGB of an eye's square, side by side; "file.rgb,what,x,y" each: a sign's name or a word, its middle in degrees off the middle.
void Over(Screen& s, const std::string& folder, float degrees, int count, char** files) {
    Camera c = Look(0, 0);
    c.fov = degrees * kDegree;
    for (int n = 0; n < count; ++n) {
        char path[300] = "", what[40] = "";
        float x = 0.0f, y = 0.0f;
        if (sscanf_s(files[n], "%299[^,],%39[^,],%f,%f", path, static_cast<unsigned>(sizeof(path)), what, static_cast<unsigned>(sizeof(what)), &x, &y) != 4)
            continue;
        std::vector<uint8_t> rgb(static_cast<size_t>(s.side) * s.side * 3), rgba(static_cast<size_t>(s.side) * s.side * 8);
        FILE* f = nullptr;
        if (fopen_s(&f, path, "rb") != 0 || !f)
            continue;
        std::fread(rgb.data(), 1, rgb.size(), f);
        std::fclose(f);
        for (int py = 0; py < s.side; ++py)
            for (int px = 0; px < 2 * s.side; ++px)
                for (int k = 0; k < 4; ++k)
                    rgba[(static_cast<size_t>(py) * s.side * 2 + px) * 4 + k] = k == 3 ? 255 : rgb[(static_cast<size_t>(py) * s.side + px % s.side) * 3 + k];
        s.ctx->UpdateSubresource(s.window, 0, nullptr, rgba.data(), s.side * 8, 0);
        const int row = std::atoi(what);
        const bool tip = what[0] >= '0' && what[0] <= '9';
        char* word = what;
        for (char* p = what; *p; ++p)
            *p = *p == '_' ? ' ' : *p;
        const int picture = tip ? TipPicture(SaidOf(kTips[row].control, Family::kTouch, 1, false), kTips[row].deed) : WordPicture(word);
        const float a = x * kDegree, b = y * kDegree, off[3] = {0.9f * std::sin(a) * std::cos(b), 0.9f * std::sin(b), -0.9f * std::cos(a) * std::cos(b)};
        const tutorialdraw::Item item = ItemAt(c, picture, off, tip, 1.0f);
        tutorialdraw::Draw(s.ctx, s.window, &item, 1);
        const std::vector<uint8_t> all = s.Back();
        for (int py = 0; py < s.side; ++py)
            for (int px = 0; px < s.side; ++px)
                std::memcpy(&rgb[(static_cast<size_t>(py) * s.side + px) * 3], &all[(static_cast<size_t>(py) * s.side * 2 + px) * 4], 3);
        std::snprintf(path, sizeof(path), "%s\\over_%d.rgb", folder.c_str(), n);
        WriteRaw(path, rgb);
    }
}

}  // namespace

int main(int argc, char** argv) {
    const bool pictures = argc > 2 && !std::strcmp(argv[1], "pictures"), over = argc > 5 && !std::strcmp(argv[1], "over");
    Screen s;
    if (pictures || over) {
        if (!s.Start(over ? std::atoi(argv[3]) : 2000) || !WaitReady(s))
            return 1;
        pictures ? WriteAll(s, argv[2]) : Over(s, argv[2], static_cast<float>(std::atof(argv[4])), argc - 5, argv + 5);
        tutorialdraw::Release();
        s.Stop();
        return 0;
    }
    Table();
    FirstMission();
    NoGoodAtIt();
    NotNow();
    BesideACard();
    CutShort();
    NotHis();
    Lights();
    NoWords();
    ShotsSeen();
    Places();
    if (!s.Start(2000)) {
        std::printf("u8  SKIP  no software graphics card (WARP) here\n");
        ++g_skipped;
    } else if (!WaitReady(s)) {
        Report("u8", "its shaders", false, "not made");
    } else {
        Pictures(s);
        HandsAndState(s);
        tutorialdraw::Release();
    }
    s.Stop();
    Wiring();
    Cost();
    std::printf("tutorialtest: %d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
