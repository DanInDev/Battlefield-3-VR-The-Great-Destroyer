#include "cardplay_run.h"

#include <windows.h>

#include <mutex>

#include "ammo.h"
#include "cabinrun.h"
#if __has_include("cardrun.h")
#include "cardrun.h"
#endif
#include "crewrun.h"
#include "gearsounds.h"
#include "god.h"
#include "gripicon_run.h"
#include "hands.h"
#include "hudplacerun.h"
#include "input.h"
#include "jetseat.h"
#include "log.h"
#include "mountseat.h"
#include "overlay.h"
#include "skin.h"
#include "takeoffrun.h"
#include "tankrun.h"
#include "tipsonce_run.h"
#include "tutorial_run.h"

namespace cardplay {
std::atomic<bool> g_on{kOnByDefault}, g_listens{false}, g_drawn{true};
}

namespace {

using namespace cardplay;

double Now() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}

std::atomic<bool> g_log{false};
std::atomic<double> g_tipAt{-1e9};
std::atomic<bool> g_asksNow{false};  // a step of the game's own has its card
std::atomic<uint32_t> g_asked{0};  // the lessons the game's own tips named since the last frame: a bit each

// The render thread's: the controllers, the lessons.
Pads g_pads;
Doing g_doing;
Fight g_fight;
Lessons g_lessons;
Notes g_notes;
std::atomic<double> g_frameAt{-1e9};
unsigned g_hitsWas = 0;
unsigned g_life = 0;
std::atomic<bool> g_leftHanded{false};
bool g_shown = false;  // a card of ours is asked for

// A card of this act can come at all: they are on, and his controller has a button for it (a Vive wand has no A).
bool Can([[maybe_unused]] Act a) {
#if __has_include("cardrun.h")
    return cardrun::Can(a);
#else
    return true;
#endif
}
// The zoom is taught only where the left trigger is one (tankzoom.h, weapon.txt "tankzoom"; without it that trigger is the smoke's).
bool Zooms() {
#if __has_include("tankzoom.h")
    return tankrun::ZoomWord();
#else
    return false;
#endif
}
// ... and the boost where one click keeps it (tankboost.h).
#if __has_include("tankboost.h")
constexpr bool kBoosts = true;
#else
constexpr bool kBoosts = false;
#endif
// What the game asks for, between its thread and the render thread.
std::mutex g_mutex;
Asks g_asks;
int g_askShown = -1;      // the step whose card is asked for ...
double g_askShownAt = 0.0;  // ... since when
bool g_can = false;       // a card could be seen this moment
bool g_canTip = false;    // ... one of a tip's too: he is alive, in no scene, the game's display is there
struct Row {
    int tip;
    uint64_t teaches;
} g_tips[9];                // the game's tips since the last frame, by their rows' cards
int g_tipCount = 0;

// (The game's own tip of what he knows now isn't new to him either.)
void TipToo(Sign s) {
    if (const uint64_t bits = TipBits(s); bits && !taught::Show(s))
        tipsonce::Shown(bits);
}
const Book kBook{[](Sign s) { return (s != Sign::kCardTankZoom || Zooms()) && (LessonOf(s) < 0 || Can(kLessons[LessonOf(s)].act)) && taught::Show(s); }, [](Sign s) { taught::Done(s), TipToo(s); },
                 [](Sign s) { taught::Missed(s), TipToo(s); }};

constexpr double kTipStands = 5.5;  // s: a tip of the game's own (its DisplayTime is 5 in every level)

Place PlaceNow() {
    if (mountseat::Jet() != jetseat::Kind::kNone)
        return Place::kNone;
    return crewrun::Drives() ? Place::kTank : mountseat::Seated() ? Place::kGun : Place::kNone;
}

// "" where a lesson may stand, else why none may.
const char* WhyNot(double now, bool sign, bool pictures) {
    if (!god::PlayerClientSoldier() || !pictures)
        return "no soldier, a film or a loading screen";
    if (skin::GamePaused())
        return "the game is paused";
    if (input::InCutscene())
        return "a scripted moment";
    if (QuickTime())
        return "a quick-time event";
    if (now - g_tipAt.load(std::memory_order_relaxed) < kTipStands)
        return "a tip of the game's own stands there";
    if (sign)
        return "a sign of the mod's own stands there";
    return "";
}

const char* PlaceName(Place p) { return p == Place::kTank ? "driving the tank" : p == Place::kGun ? "at a mounted gun" : "no place of the lessons'"; }

// The row of a prompt's text id, its first or its second (the game's own strings, read where they lie).
int RowOf(uint32_t words, uint32_t name, int action) {
    __try {
        for (const uint32_t at : {name, words})
            if (at)
                if (const int row = PromptOf(reinterpret_cast<const char*>(static_cast<uintptr_t>(at)), action); row >= 0)
                    return row;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
    return -1;
}

// The step the game waits for and whether its card can stand there; its coming and going in the log.
int AskNow(double now, bool can) {
    std::lock_guard lock(g_mutex);
    g_can = can;
    const int row = can ? g_asks.Now(now) : -1;
    if (row != g_askShown) {
        if (g_askShown >= 0)
            Log("Cards: the game no longer asks for %s: its card gone after %.1f s", kPrompts[g_askShown].sid, now - g_askShownAt);
        if (row >= 0)
            Log("Cards: the game asks for %s: [%s] %s, its own line left out", kPrompts[row].sid, ActName(For(kPrompts[row].act, kPrompts[row].gunHand, g_leftHanded)), kPrompts[row].words);
        g_askShown = row, g_askShownAt = now;
    }
    return row;
}

void Say(const Lessons& l) {
    if (l.event == Event::kNone || l.which < 0)
        return;
    const Lesson& at = kLessons[l.which];
    const char* const name = taught::Name(at.sign);
    switch (l.event) {
    case Event::kCame:
        Log("Cards: \"%s\" comes up: [%s] %s (%s)", name, ActName(For(at.act, at.gunHand, g_leftHanded)), at.words, PlaceName(at.place));
        break;
    case Event::kDone: Log("Cards: \"%s\" done after %.1f s: taught", name, l.upFor); break;
    case Event::kMissed: Log("Cards: \"%s\" not done in %.0f s: %s", name, UpFor(at.act), taught::Show(at.sign) ? "once more in the next quiet stretch" : "shown twice now, taught"); break;
    default: Log("Cards: \"%s\" gone after %.1f s: %s%s", name, l.upFor, l.why, taught::Show(at.sign) ? "; it comes again" : ""); break;
    }
}

}  // namespace

namespace cardplay {

void ReadWords(char* text) {
    const Words w = TakeLines(text);
    const bool off = CardsOff(text);  // (nothing draws them)
    static int s_said = -1;
    g_log.store(w.log, std::memory_order_relaxed);
    g_on.store(w.on && !off, std::memory_order_relaxed);
    if (const int said = w.on + 2 * off; s_said != said) {
        s_said = said;
        if (w.on && off)
            Log("Cards: none is asked for, as nothing draws them (weapon.txt cards 0): the game's own lines and the older tips");
        else
    Log("Cards: %s", w.on ? "on (weapon.txt cardplay 1, the default): the campaign's hints that name a button, what the jet's checklist asks for, the tank's and the mounted guns' controls as pictures of the player's own controller"
                              : "off (weapon.txt cardplay 0): the game's own lines and the older tips");
    }
}

void NotePads(const Pads& p) { g_pads = p; }
bool QuickTime() {
    if (g_asksNow.load(std::memory_order_relaxed))
        return false;
    return input::QteFightLive() || input::KnifePromptLive() || (input::InCutscene() && input::QteAnyLive());
}
void NoteGameTip() { g_tipAt.store(Now(), std::memory_order_relaxed); }

bool TakesPrompt(uint32_t words, uint32_t name, int action, bool foot) {
    if (!On())
        return false;
    const double now = Now();
    if (now - g_frameAt.load(std::memory_order_relaxed) > kStepGap)
        return false;
    const int row = RowOf(words, name, action);
    if (row < 0 || kPrompts[row].foot != foot || !Can(For(kPrompts[row].act, kPrompts[row].gunHand, g_leftHanded)))
        return false;
    std::lock_guard lock(g_mutex);
    g_asks.Asked(row, now);
    return LeftOut(row, g_asks.From(row), g_askShown, g_askShownAt, cardshow::Up(), g_can, now);
}

bool TakesTip(const char* const* sids, int count) {
    if (!Drawn() || Now() - g_frameAt.load(std::memory_order_relaxed) > kStepGap || !WholeTip(sids, count, Zooms(), kBoosts))
        return false;
    for (int i = 0; i < count; ++i) {
        const int l = LessonOf(LessonOfTip(sids[i])), t = l < 0 ? TipOf(sids[i]) : -1;
        if (l >= 0 && (!taught::Mode() || !Can(kLessons[l].act)))
            return false;  // ("tips 0": no lesson comes, so the game's own line does)
        if (t >= 0 && kTips[t].words && !Can(For(kTips[t].act, kTips[t].gunHand, g_leftHanded)))
            return false;
    }
    std::lock_guard lock(g_mutex);
    return g_canTip;
}

int AskLessons(const char* const* sids, int count) {
    int found = -1;
    for (int i = 0; i < count; ++i)
        if (const int l = LessonOf(LessonOfTip(sids[i])); l >= 0) {
            found = (std::max)(found, 0);
            if (taught::Show(kLessons[l].sign))
                g_asked.fetch_or(1u << l, std::memory_order_relaxed), found = 1;
        }
    return found;
}

void ShowTip(const char* const* sids, int count, uint64_t teaches) {
    std::lock_guard lock(g_mutex);
    for (int i = 0; i < count; ++i)
        if (const int tip = TipOf(sids[i]); tip >= 0 && g_tipCount < 9)
            g_tips[g_tipCount++] = {tip, RowTeaches(sids, count, i, teaches)};
    g_waits.store(true, std::memory_order_relaxed);
}

void Frame() {
    const double now = Now(), dt = std::clamp(now - g_frameAt.exchange(now, std::memory_order_relaxed), 0.0, 0.1);
    if (!On()) {
        g_listens.store(false, std::memory_order_relaxed);
        g_asksNow.store(false, std::memory_order_relaxed), g_plainSteps.store(false, std::memory_order_relaxed), g_waits.store(false, std::memory_order_relaxed);
        AskNow(now, false);
        if (std::exchange(g_shown, false))
            cardshow::Hide();
        g_lessons.Reset(), g_notes.Reset();
        return;
    }
    if (const unsigned life = ammo::LifeSerial(); life != g_life)
        g_life = life, g_lessons.Reset(), g_notes.Reset();
    const bool dead = god::PlayerDead();  // (his soldier is still there on MISSION FAILED, both pictures drawn)
    if (dead)
        g_notes.Reset();
    static double s_picturesAt = -1e9;  // (one frame alone without both eyes' pictures takes no card away)
    if (overlay::LastFramePictures() >= 2)
        s_picturesAt = now;
    const bool pictures = now - s_picturesAt < 0.3, can = pictures && !skin::GamePaused();
    int ask = AskNow(now, can);
    if (ask >= 0 && ByThumb(kPrompts[ask]) && takeoffrun::HandsStay())
        ask = -1;  // (given: its card goes at once; the game takes its own words back 0.4 s later, and the card had turned to the button's for so long)
    g_asksNow.store(ask >= 0, std::memory_order_relaxed);
    g_plainSteps.store(!QuickTime(), std::memory_order_relaxed);
    const bool foot = PlaceNow() == Place::kNone && mountseat::Jet() == jetseat::Kind::kNone && !mountseat::InVehicle() && input::OnFoot() != 0;
    const bool canTip = can && !dead && (!foot || (!*gearsounds::NotInPlay() && !hudplace::HudGone(400)));
    {
        std::lock_guard lock(g_mutex);
        g_canTip = canTip;
        for (int i = 0; i < g_tipCount; ++i)
            g_notes.Put(g_tips[i].tip, now, g_tips[i].teaches);
        g_tipCount = 0;
        g_waits.store(g_notes.Any(), std::memory_order_relaxed);
    }
    if (hands::HoldsGun() && hands::KnifeHand() < 0 && hands::GripHand() >= 0)
        g_leftHanded = hands::GripHand() == 0;  // (kept in a seat, where no hand holds a gun of his own)

    LessonIn in;
    in.now = now;
    in.place = PlaceNow();
    in.leftHanded = g_leftHanded, in.seen = cardshow::Up();
    const bool listens = in.place != Place::kNone || g_notes.Any();
    g_listens.store(listens, std::memory_order_relaxed);
    if (!listens)
        g_pads = Pads{};
    in.cabin = cabinrun::Usable(), in.out = g_pads.out = cabinrun::Out();
    g_doing.Step(g_pads, dt);
    if (in.place == Place::kTank && g_pads.trigger[1] > 0.6f)
        g_fight.Fires(now);
    if (const unsigned hits = g_hits.load(std::memory_order_relaxed); hits != g_hitsWas)
        g_hitsWas = hits, g_fight.Hit(now);
    const int note = g_notes.Step(now, canTip && ask < 0 && !QuickTime() && !tutorialrun::Up(), cardshow::Up(), g_doing, g_leftHanded, kBook);
    if (g_notes.teaches)
        tipsonce::Shown(g_notes.teaches);
    if (g_notes.event != Event::kNone) {
        const Tip& t = kTips[g_notes.which];
        Log("Cards: the game's tip %s: [%s] %s %s", t.sid, ActName(For(t.act, t.gunHand, g_leftHanded)), t.words,
            g_notes.event == Event::kCame ? "comes up in its place" : g_notes.event == Event::kDone ? "done" : g_notes.event == Event::kMissed ? "gone after its 5 s" : "let go: no moment for it, or its picture wasn't seen");
    }
    if (ask >= 0 && in.place == Place::kTank && kPrompts[ask].act == Act::kLeftStickMove && g_doing.Does(Act::kLeftStickMove) && taught::Show(Sign::kCardTankDrive))
        taught::Done(Sign::kCardTankDrive);  // (Fear No Evil's own prompt has taught it)
    static Signs s_signs;
    const bool sign = s_signs.Step(now, g_shown || cardshow::Up(), gripicon::Watching());
    const char* why = in.place == Place::kNone ? "" : note >= 0 ? "a tip of the game's has its card" : ask >= 0 ? "the game asks for something itself" : WhyNot(now, sign, pictures);
    in.play = !*why;
    in.quiet = g_fight.Quiet(now);
    in.calm = g_fight.Calm(now, !taught::Show(Sign::kCardTankFire));
    if (const uint32_t asked = g_asked.exchange(0, std::memory_order_relaxed))
        for (int i = 0; i < kLessonCount; ++i)
            if (asked >> i & 1)
                g_lessons.Ask(kLessons[i].sign, now, kBook);
    if (!*why && !in.quiet)
        why = "he is shot at";
    else if (!*why && !in.calm)
        why = "he is firing";
    g_lessons.why = *why ? why : in.place == Place::kNone ? "he left the seat" : "the game stood still for a moment";
    const int row = taught::Mode() ? g_lessons.Step(in, g_doing, kBook) : -1;
    Say(g_lessons);
    if (g_log.load(std::memory_order_relaxed)) {
        static const char* s_why = nullptr;
        static Place s_place = Place::kNone;
        if (in.place != s_place || (in.place != Place::kNone && why != s_why))
            Log("Cards: %s: %s%s", PlaceName(in.place), *why ? "none comes: " : in.place == Place::kNone ? "none" : "one may come", why);
        s_place = in.place, s_why = why;
    }
    if (ask >= 0) {
        cardshow::Show({For(ShownFor(kPrompts[ask], takeoffrun::Awaited(), now - g_askShownAt), kPrompts[ask].gunHand, g_leftHanded), kPrompts[ask].words});
        g_shown = true;
    } else if (note >= 0) {
        const Tip& t = kTips[note];
        cardshow::Show({For(t.act, t.gunHand, g_leftHanded), t.words});
        g_shown = true;
    } else if (row >= 0) {
        const Lesson& l = kLessons[row];
        cardshow::Show({For(l.act, l.gunHand, g_leftHanded), l.words});
        g_shown = true;
    } else if (std::exchange(g_shown, false)) {
        cardshow::Hide();
    }
    // Asked for and never seen: said, a few times at most, so that a drawer that holds back doesn't pass for a moment that never came.
    static double s_seenAt = 0.0;
    static int s_unseen = 0;
    if (g_shown && cardshow::Up())
        g_drawn.store(true, std::memory_order_relaxed);
    if (!g_shown || cardshow::Up())
        s_seenAt = now;
    else if (now - s_seenAt > 1.5) {
        s_seenAt = now;
        g_drawn.store(false, std::memory_order_relaxed);
        if (s_unseen < 5)
            ++s_unseen, Log("Cards: a card asked for 1.5 s ago isn't seen (what draws it holds it back or can't; the game's own line stays): %s",
                                        ask >= 0 ? kPrompts[ask].sid : note >= 0 ? kTips[note].sid : taught::Name(kLessons[row].sign));
    }
}

}  // namespace cardplay
