#pragma once
// When each picture of the player's own controller comes (cardshow.h draws it), and with which words. Three sources, one card at a time, the first that has one:
//   Asks     what the game itself asks for now: a prompt of its own world (kPrompts, by its text id). Its card is up exactly as long as the game goes on
//            asking, never by a clock, and the game's own line isn't drawn meanwhile. The jet's checklist is all of this kind.
//   Notes    the game's own tips (kTips), which it only sends: each row its card, till it's done or its five seconds are over.
//   Lessons  what no prompt teaches well enough: the tank's six controls on the quiet drive, the way back into its cabin and in again, a mounted gun's two. Each
//            once in the player's life.
// This header is the rules alone, no call of the game's: tools/cardplaytest.cpp runs it. cardplay.cpp runs it in the game.
//
// weapon.txt: "cardplay 0" none of it, the game's own lines and the older tips of the vehicles as before (no line: on); "cardplaylog 1" why a card came or
// didn't.

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <utility>

#include "cardshow.h"
#include "taught.h"
#include "tipsonce.h"
#include "weaponwords.h"

namespace cardplay {

using cardshow::Act;
using taught::Sign;

// ---- weapon.txt ----
constexpr bool kOnByDefault = true;
struct Words {
    bool on = kOnByDefault, log = false;
};
// Its own lines, blanked out of the text (null: no file). The last one stands; no number: on.
inline Words TakeLines(char* text) {
    Words w;
    for (char* line = text; line && *line;) {
        char* const end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        const char* at = line + std::strspn(line, " \t\r");
        for (const auto& [word, value] : {std::pair<const char*, bool*>{"cardplay", &w.on}, {"cardplaylog", &w.log}})
            if (const size_t l = std::strlen(word); std::strncmp(at, word, l) == 0 && !weaponwords::WordChar(at[l])) {
                const char* v = at + l + std::strspn(at + l, " \t");
                *value = *v != '0';
                std::memset(line, ' ', n);
                break;
            }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return w;
}
// "cards 0", the drawer's own word (cardrun.h; its line left where it is): nothing draws them, so all is as with "cardplay 0". The last line stands.
inline bool CardsOff(const char* text) {
    bool off = false;
    for (const char* line = text; line && *line;) {
        const char* at = line + std::strspn(line, " \t");
        if (std::strncmp(at, "cards", 5) == 0 && !weaponwords::WordChar(at[5]))
            at += 5 + std::strspn(at + 5, " \t"), off = *at == '0';
        line = std::strchr(line, '\n');
        line += line != nullptr;
    }
    return off;
}

inline const char* ActName(Act a) {
    static constexpr const char* kNames[] = {"none", "left stick", "right stick", "left trigger", "right trigger", "left grip", "right grip", "both grips", "left stick click",
                                             "right stick click", "left stick flicked left", "left stick flicked right", "left stick flicked down", "left stick held down",
                                             "A", "B", "X", "Y", "A held", "B held", "X held", "Y held", "thumbs up", "head turned", "right stick down", "right stick held down",
                                             "both grips pushed away", "both grips pulled near"};
    static_assert(sizeof(kNames) / sizeof(kNames[0]) == static_cast<size_t>(Act::kCount));
    return a < Act::kCount ? kNames[static_cast<int>(a)] : "?";
}

// ---- What his controllers do now, and whether that is what a card shows ----
struct Pads {
    float left[2] = {}, right[2] = {};       // the sticks: right and up positive
    float trigger[2] = {}, grip[2] = {};     // 0 the left hand's, 1 the right's
    bool leftClick = false, rightClick = false, a = false, x = false, y = false;
    bool out = false;                        // he sits back in the tank's cabin (cabinrun.h Out)
};
constexpr double kStickFor = 0.4, kHeldFor = 0.6;  // s: a stick is worked, not brushed; a button is held
constexpr double kByHandsFor = 1.5;                // s: back in the full view so soon after both his grips were held, it was his doing, no scene's or load's
class Doing {
public:
    void Step(const Pads& p, double dt) {
        now_ = p;
        const auto count = [&](double& t, bool on) { t = on ? t + dt : 0.0; };
        count(left_, std::hypot(p.left[0], p.left[1]) > 0.4f), count(right_, std::hypot(p.right[0], p.right[1]) > 0.4f);
        count(down_, p.left[1] < -0.6f), count(rightDown_, p.right[1] < -0.6f), count(a_, p.a), count(x_, p.x), count(y_, p.y);
        count(noGrips_, !(p.grip[0] > 0.5f && p.grip[1] > 0.5f));
    }
    bool Does(Act act) const {
        const Pads& p = now_;
        switch (act) {
        case Act::kLeftStickMove: return left_ >= kStickFor;
        case Act::kRightStickMove: return right_ >= kStickFor;
        case Act::kLeftTrigger: return p.trigger[0] > 0.6f;
        case Act::kRightTrigger: return p.trigger[1] > 0.6f;
        case Act::kLeftGrip: return p.grip[0] > 0.5f;
        case Act::kRightGrip: return p.grip[1] > 0.5f;
        case Act::kBothGrips: return p.grip[0] > 0.5f && p.grip[1] > 0.5f;
        case Act::kLeftStickClick: return p.leftClick;
        case Act::kRightStickClick: return p.rightClick;
        case Act::kLeftStickFlickLeft: return p.left[0] < -0.6f;
        case Act::kLeftStickFlickRight: return p.left[0] > 0.6f;
        case Act::kLeftStickFlickDown: return p.left[1] < -0.6f;
        case Act::kLeftStickHoldDown: return down_ >= kStickFor;
        case Act::kRightStickDown: return rightDown_ > 0.0;
        case Act::kRightStickHoldDown: return rightDown_ >= kStickFor;
        case Act::kButtonA: return p.a;
        case Act::kButtonX: return p.x;
        case Act::kButtonY: return p.y;
        case Act::kHoldA: return a_ >= kHeldFor;
        case Act::kHoldX: return x_ >= kHeldFor;
        case Act::kHoldY: return y_ >= kHeldFor;
        case Act::kSitBack: return p.out;
        case Act::kSitIn: return !p.out && noGrips_ < kByHandsFor;
        default: return false;  // (B, a thumb, the head: not known here)
        }
    }

private:
    Pads now_;
    double left_ = 0.0, right_ = 0.0, down_ = 0.0, rightDown_ = 0.0, a_ = 0.0, x_ = 0.0, y_ = 0.0, noGrips_ = 1e9;
};
// The same control on the other hand, for what goes with the hand the gun is in.
constexpr Act Other(Act a) {
    switch (a) {
    case Act::kRightTrigger: return Act::kLeftTrigger;
    case Act::kLeftTrigger: return Act::kRightTrigger;
    case Act::kRightGrip: return Act::kLeftGrip;
    case Act::kLeftGrip: return Act::kRightGrip;
    default: return a;
    }
}
constexpr Act For(Act a, bool gunHand, bool leftHanded) { return gunHand && leftHanded ? Other(a) : a; }

// ---- The lessons: the tank on the quiet drive, a mounted gun ----
enum class Place : uint8_t { kNone, kTank, kGun };
struct Lesson {
    Sign sign;
    Place place;
    Act act;
    bool gunHand;       // his gun hand's own control (a mounted gun's trigger: the other hand's does it too)
    const char* words;
    bool asked = false;  // only when a tip of the game's own names it
};
// In their order. No smoke: neither tank mission lets the player fire any. The boost only as the game's own tip names it: the levels bar it for much of both
// drives (docs/research/cardplay.md).
inline constexpr Lesson kLessons[] = {
    {Sign::kCardTankDrive, Place::kTank, Act::kLeftStickMove, false, "DRIVE"},
    {Sign::kCardTankTurret, Place::kTank, Act::kRightStickMove, false, "TURN THE TURRET"},
    {Sign::kCardTankFire, Place::kTank, Act::kRightTrigger, false, "FIRE"},
    {Sign::kCardTankZoom, Place::kTank, Act::kLeftTrigger, false, "HOLD TO ZOOM"},
    {Sign::kCardTankThermal, Place::kTank, Act::kRightStickClick, false, "THERMAL VIEW"},
    {Sign::kCardTankGun, Place::kTank, Act::kButtonA, false, "CHANGE GUN"},
    {Sign::kCardTankBoost, Place::kTank, Act::kLeftStickClick, false, "BOOST", true},
    {Sign::kCardTankSitBack, Place::kTank, Act::kSitBack, false, "HOLD BOTH GRIPS BESIDE YOUR FACE, PUSH AWAY"},
    {Sign::kCardTankSitIn, Place::kTank, Act::kSitIn, false, "GRIP THE SCREEN'S SIDES, PULL IT TO YOUR FACE"},
    {Sign::kCardGunHold, Place::kGun, Act::kBothGrips, false, "HOLD THE GUN"},
    {Sign::kCardGunFire, Place::kGun, Act::kRightTrigger, true, "FIRE, EITHER TRIGGER"},
};
constexpr int kLessonCount = static_cast<int>(sizeof(kLessons) / sizeof(kLessons[0]));
constexpr int LessonOf(Sign s) {
    for (int i = 0; i < kLessonCount; ++i)
        if (kLessons[i].sign == s)
            return i;
    return -1;
}
// The game's own tips in the tank, by the lesson that says the same (kCount: none).
struct TankTip {
    const char* sid;
    Sign sign;
};
inline constexpr TankTip kTankTips[] = {
    {"ID_H_MES_SP_TANK_THROTTLE", Sign::kCardTankDrive},
    {"ID_H_MES_SP_TANK_STEER", Sign::kCardTankDrive},
    {"ID_H_MES_SP_TANK_REVERSE", Sign::kCardTankDrive},
    {"ID_H_MES_SP_TANK_AIM_TURRET", Sign::kCardTankTurret},
    {"ID_H_MES_SP_TANK_FIRE_MAIN_GUN", Sign::kCardTankFire},
    {"ID_H_MES_SP_TANK_TOGGLE_ZOOM", Sign::kCardTankZoom},
    {"ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA", Sign::kCardTankThermal},
    {"ID_H_MES_SP_TANK_BOOST_SPEED", Sign::kCardTankBoost},
    {"ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN", Sign::kCardTankGun},
    {"ID_H_MES_SP_TANK_120_MM_CANNON", Sign::kCardTankGun},
};
inline Sign LessonOfTip(const char* sid) {
    for (const TankTip& t : kTankTips)
        if (sid && std::strcmp(sid, t.sid) == 0)
            return t.sign;
    return Sign::kCount;
}
// What tipsonce.h calls the same: that tip isn't new to him either once he knows this lesson.
inline uint64_t TipBits(Sign s) {
    uint64_t bits = 0;
    for (const TankTip& t : kTankTips)
        if (const tipsonce::Text* const text = t.sign == s ? tipsonce::TextOf(t.sid) : nullptr)
            bits |= tipsonce::BitOf(text->lesson);
    return bits;
}
// The older tips of tutorial.h whose place these cards take while they're on.
constexpr bool Replaces(Sign s) {
    return s == Sign::kMountedGun || s == Sign::kJetFire || s == Sign::kJetFlares || s == Sign::kJetTurn || s == Sign::kPodZoom || s == Sign::kPodFire || s == Sign::kTankDrive ||
           s == Sign::kTankTurret || s == Sign::kTankFire;
}

constexpr double kUpFor = 5.0;        // s: a card he doesn't answer
constexpr double kUpForTwo = 9.0;     // ... and one that asks for both hands and has two lines to read
constexpr bool OfCabin(Act a) { return a == Act::kSitBack || a == Act::kSitIn; }
constexpr double UpFor(Act a) { return OfCabin(a) ? kUpForTwo : kUpFor; }
constexpr double kDoneFor = 1.0;      // ... goes this long after he has done it
constexpr double kLeastFor = 2.0;     // ... but no card is read in less
constexpr double kEmptyFor = 2.0;     // the view empty between two
constexpr double kQuietFor[] = {0.0, 3.0, 0.7};  // the place quiet this long before the first (Place)
constexpr double kStretch = 90.0;     // the view empty of cards this long: a new stretch, what was missed may come again
constexpr double kStepGap = 0.5;      // no frame for this long (the headset off, a load): everything waits anew
constexpr double kAskedMost = 600.0;  // s: what the game's own tip named is asked for this long (its boost: barred again in other parts of the drives)
constexpr int kCutTwice = 3;          // cut short this many times after kLeastFor: as good as missed

struct Book {  // what he has been taught (taught.h; a test's own)
    bool (*show)(Sign);
    void (*done)(Sign);
    void (*missed)(Sign);
};
enum class Event : uint8_t { kNone, kCame, kDone, kMissed, kCut };

struct LessonIn {
    double now = 0.0;
    Place place = Place::kNone;
    bool play = false;     // nothing scripted, no menu, nothing of the game's or the mod's own standing in the view
    bool quiet = false;    // nobody shoots at him (a mounted gun's cards don't ask: it is only ever manned in a fight)
    bool calm = false;     // ... and he doesn't fire himself: a card that is up stays, none comes
    bool leftHanded = false;
    bool seen = true;      // what draws the cards has one up: a card nobody saw taught nothing
    bool cabin = false;    // the tank's cabin is there to sit back in (cabinrun.h Usable) ...
    bool out = false;      // ... and he does (Out)
};
// How to sit back is shown while he looks through the sight, how to go in again once he sits there.
constexpr bool Stands(Act a, const LessonIn& in) { return a == Act::kSitBack ? in.cabin && !in.out : a == Act::kSitIn ? in.out : true; }
class Lessons {
public:
    Event event = Event::kNone;  // this frame's, for the log ...
    int which = -1;              // ... and whose
    double upFor = 0.0;          // ... how long it had been up
    const char* why = "";        // what would send one away now (the caller's, for its log)
    int Current() const { return cur_; }

    // The game's own tip names this one: it comes before the others at the next moment that fits. False: he knows it.
    // Asked for till he knows it: a hit, a scene or a load on the way takes nothing from it (the game names it only once).
    bool Ask(Sign s, double now, const Book& book) {
        const int i = LessonOf(s);
        if (i < 0 || !book.show(s))
            return false;
        askedAt_[i] = now, tried_[i] = false;
        return true;
    }
    // A load, a death, another level: nothing of it counts against him.
    void Reset() {
        const Lessons was = *this;
        *this = Lessons{};
        why = was.why;
        std::copy(std::begin(was.askedAt_), std::end(was.askedAt_), std::begin(askedAt_));
    }

    // One frame: kLessons' row to show, -1 none.
    int Step(const LessonIn& in, const Doing& doing, const Book& book) {
        event = Event::kNone, which = -1;
        const bool gap = in.now - was_ > kStepGap || in.now < was_;
        was_ = in.now;
        const bool fits = !gap && in.place != Place::kNone && in.play && (in.quiet || in.place == Place::kGun);
        // Out of the full view or in again: he knows that way now, card or none. All that is round him changes, so whatever stands there goes, and the place is a
        // new one: quiet for a while before the next.
        const bool moved = in.out != out_;
        out_ = in.out;
        const auto went = [&](const Lesson& l) { return moved && OfCabin(l.act) && doing.Does(l.act); };
        for (const Lesson& l : kLessons)
            if (went(l) && book.show(l.sign))
                book.done(l.sign);
        if (cur_ >= 0) {
            const Lesson& l = kLessons[cur_];
            upFor = in.now - at_;
            seen_ |= in.seen;
            if (went(l)) {
                End(Event::kDone, in.now);
            } else if (!fits || in.place != l.place || moved || !Stands(l.act, in)) {
                if (doneAt_ < 0.0 && seen_ && upFor >= kLeastFor && ++cuts_[cur_] >= kCutTwice)
                    cuts_[cur_] = 0, book.missed(l.sign);
                End(Event::kCut, in.now);
            } else {
                if (doneAt_ < 0.0 && (doing.Does(l.act) || (l.gunHand && doing.Does(Other(l.act))))) {
                    doneAt_ = in.now;
                    book.done(l.sign);
                    event = Event::kDone, which = cur_;
                }
                if (doneAt_ >= 0.0 && in.now >= (std::max)(doneAt_ + kDoneFor, at_ + kLeastFor)) {
                    End(Event::kNone, in.now);
                } else if (doneAt_ < 0.0 && upFor >= UpFor(l.act)) {
                    tried_[cur_] = true;
                    if (seen_)
                        book.missed(l.sign);
                    End(Event::kMissed, in.now);
                }
            }
        }
        if (!fits || in.place != place_ || moved) {
            place_ = in.place, since_ = in.now;
            std::fill(std::begin(tried_), std::end(tried_), false);  // (the quiet stretch is over: what he missed comes in the next)
            if (!fits)
                return -1;
        }
        if (cur_ < 0 && (in.calm || in.place == Place::kGun) && in.now - since_ >= kQuietFor[static_cast<int>(in.place)] && in.now - freeAt_ >= kEmptyFor)
            Pick(in, doing, book);
        return cur_;
    }

private:
    void End(Event e, double now) {
        if (e != Event::kNone)
            event = e, which = cur_;
        cur_ = -1, freeAt_ = now;
    }
    void Pick(const LessonIn& in, const Doing& doing, const Book& book) {
        if (in.now - freeAt_ >= kStretch)
            std::fill(std::begin(tried_), std::end(tried_), false);
        for (const bool asked : {true, false})
            for (int i = 0; i < kLessonCount; ++i) {
                // (The way in again comes before all others: he sits out there and doesn't know it yet.)
                const bool now = kLessons[i].act == Act::kSitIn || (askedAt_[i] > 0.0 && in.now - askedAt_[i] <= kAskedMost);
                if (kLessons[i].place != in.place || tried_[i] || !Stands(kLessons[i].act, in) || ((asked || kLessons[i].asked) && !now) || !book.show(kLessons[i].sign))
                    continue;
                // At a gun nothing is taught that he is doing this very moment (both hands on it already): the view stays empty, and he knows it.
                if (const Lesson& l = kLessons[i]; l.place == Place::kGun && (doing.Does(l.act) || (l.gunHand && doing.Does(Other(l.act))))) {
                    book.done(l.sign);
                    continue;
                }
                cur_ = i, at_ = in.now, doneAt_ = -1.0, seen_ = false;
                event = Event::kCame, which = i, upFor = 0.0;
                return;
            }
    }
    int cur_ = -1;
    bool seen_ = false, out_ = false;
    double at_ = 0.0, doneAt_ = -1.0, was_ = -1e9, since_ = 0.0, freeAt_ = -1e9;
    Place place_ = Place::kNone;
    bool tried_[kLessonCount] = {};
    double askedAt_[kLessonCount] = {};  // (0: never)
    int cuts_[kLessonCount] = {};
};
// Whether a sign of the mod's own stands there. Its flag (gripicon_run.h Watching) is up for our own card too, through its fade-out: only what stays on after
// a card is another's. (Without it every card's end broke the quiet stretch, and what he hadn't done came again at once, the later ones never.)
constexpr double kFadesFor = 0.7;  // s: a card asked for no more is out of the flag by then (cardfade.h kOut 0.4)
struct Signs {
    double cardAt = -1e9;
    bool Step(double now, bool card, bool flag) {
        if (card)
            cardAt = now;
        return flag && now - cardAt > kFadesFor;
    }
};

// ---- Asks: what the game itself asks for now ----
// Its prompts in the world, by their text id. The game builds each one anew every frame it stands (gripprompts.cpp TagHook), so a prompt is up exactly as
// long as the game waits for that step, whatever the player does and however he dies; so is its card.
struct Ask {
    const char* sid;
    Act act;
    const char* words;
    bool foot = false;     // asked only where no sign of the mod's own ([GRIP], [TRIGGER]) has taken the prompt already
    bool gunHand = false;  // his gun hand's own control (written for the right one)
    int action = -1;       // only with this action of the game's (controlwords.h Action), where one text stands on two keys; -1 any
};
inline constexpr Ask kPrompts[] = {
    // Going Hunting's checklist, in the order the level asks it (jetseat.h RouteButtons has the controls)
    {"ID_H_MES_SP_JET_PRESS_E_TO_CLOSE_CANOPY", Act::kButtonY, "CLOSE THE CANOPY"},
    {"ID_H_OBJ_SP_JET_CHECK_LEFT_SIDE_FLAPS_AND_STABILAZORS", Act::kTurnHead, "LOOK FAR LEFT"},
    {"ID_H_OBJ_SP_JET_CHECK_RIGHT_SIDE_FLAPS_AND_STABILAZORS", Act::kTurnHead, "LOOK FAR RIGHT"},
    {"ID_H_MES_SP_JET_TO_ENABLE_HELMET_HMD", Act::kButtonY, "HELMET DISPLAY"},
    {"ID_H_MES_SP_JET_WEAPON_SELECT_1", Act::kLeftStickFlickLeft, "GUN"},
    {"ID_H_MES_SP_JET_TO_FIRE_CANNON", Act::kRightTrigger, "FIRE THE GUN"},
    {"ID_H_MES_SP_JET_WEAPON_SELECT_2", Act::kLeftStickFlickRight, "MISSILE"},
    {"ID_H_MES_SP_JET_TO_FIRE_MISSILE", Act::kRightTrigger, "FIRE THE MISSILE"},
    {"ID_H_MES_SP_JET_TO_LAUNCH_FLARES", Act::kLeftTrigger, "FLARES"},
    {"ID_H_MES_SP_JET_PRESS_E_FOR_TAKEOFF", Act::kButtonY, "TAKE OFF"},
    // ... its pod's seat
    {"ID_H_MES_SP_JET_SELECT_HARM_MISSILES_WEAPON1", Act::kButtonY, "HARM MISSILES", false, false, 35},
    {"ID_H_MES_SP_JET_SELECT_HARM_MISSILES_WEAPON1", Act::kLeftStickFlickLeft, "HARM MISSILES"},
    {"ID_H_MES_SP_JET_SELECT_JDAMS_WEAPON2", Act::kLeftStickFlickRight, "JDAM BOMBS"},
    {"ID_H_INT_SP_JET_TO_CALL_IN_THE_A10_THUNDERBOLT", Act::kLeftStickFlickDown, "CALL IN THE A-10"},
    {"ID_H_INT_SP_JET_TO_TOGGLE_INFRARED", Act::kLeftStickClick, "INFRARED"},
    {"ID_H_MES_SP_JET_KEEP_CROSSHAIR_OVER_TARGET", Act::kRightStickMove, "STAY ON THE TARGET"},
    {"ID_H_MES_SP_JET_MARK_GUNRUN_STRIKE_POSITION", Act::kRightTrigger, "MARK THE GUN RUN"},
    {"ID_H_OBJ_SP_JET_CALL_IN_JDAM_TO_DESTROY_ALL_PARKED_PLANES", Act::kRightTrigger, "DROP THE JDAM"},
    // Thunder Run's drone (crewseats.h: the right trigger or either grip is its use key), Fear No Evil's first drive
    {"ID_H_MES_SP_TANK_LASER_DESIGNATE_THE_TARGET", Act::kRightTrigger, "CALL IN THE STRIKE"},
    {"ID_H_INT_SP_TANK_B_FOR_THROTTLE", Act::kLeftStickMove, "DRIVE"},
    // On foot: what no grip answers. (With "jumpgrips" the climbs are the grips' and show their sign: these rows are asked after it.)
    {"ID_H_INT_SP_BANK_TO_CLIMB", Act::kRightStickClick, "CLIMB", true},
    {"ID_H_INT_SP_BANK_JUMP_IN_WINDOW", Act::kRightStickClick, "JUMP IN", true},
    {"ID_H_INT_SP_BANK_CLIMB_OVER", Act::kRightStickClick, "CLIMB OVER", true, false, 12},  // (the same text on E elsewhere: a grip's)
    {"ID_H_INT_SP_FINALE_JUMP_OUT_OF_WINDOW", Act::kRightStickClick, "JUMP OUT", true},
    {"ID_H_INT_SP_SNIPER_TO_CLIMB_WALL", Act::kRightStickClick, "CLIMB THE WALL", true},
    {"ID_H_INT_SP_EARTHQUAKE_TO_PRONE", Act::kRightStickHoldDown, "LIE DOWN", true},
    {"ID_H_INT_SP_EARTHQUAKE2_TO_PRONE", Act::kRightStickHoldDown, "LIE DOWN", true},
    {"ID_H_INT_SP_EARTHQUAKE2_CROUCH", Act::kRightStickDown, "CROUCH", true},
    {"ID_H_INT_SP_FINALE_CROUCH", Act::kRightStickDown, "CROUCH", true},
    {"ID_H_INT_SP_FINALE_FIRE", Act::kRightTrigger, "FIRE", true, true},
};
constexpr int kPromptCount = static_cast<int>(sizeof(kPrompts) / sizeof(kPrompts[0]));
// The takeoff: a thumbs up gives the game's E as well as the button does (takeoffrun.h). Its card shows the two by turns, the thumb first.
constexpr double kThumbFor = 5.0, kButtonFor = 3.0;  // s
inline bool ByThumb(const Ask& a) { return std::strcmp(a.sid, "ID_H_MES_SP_JET_PRESS_E_FOR_TAKEOFF") == 0; }
inline Act ShownFor(const Ask& a, bool thumb, double since) {
    return thumb && ByThumb(a) && std::fmod((std::max)(since, 0.0), kThumbFor + kButtonFor) < kThumbFor ? Act::kThumbUp : a.act;
}
inline int PromptOf(const char* sid, int action) {
    if (sid && std::strncmp(sid, "ID_H_", 5) == 0)
        for (int i = 0; i < kPromptCount; ++i)
            if ((kPrompts[i].action < 0 || kPrompts[i].action == action) && std::strcmp(kPrompts[i].sid, sid) == 0)
                return i;
    return -1;
}
constexpr double kAskedFor = 0.25;  // s: not asked for this long, the step is over (the game asks every frame)
constexpr double kComesIn = 0.6;    // s: a card asked for is seen by then; else the game's own line stays there
class Asks {
public:
    Asks() { Reset(); }
    void Reset() {
        for (int i = 0; i < kPromptCount; ++i)
            from_[i] = at_[i] = -1e9;
    }
    void Asked(int row, double now) {
        if (now - at_[row] > kAskedFor || now < at_[row])
            from_[row] = now;
        at_[row] = now;
    }
    // The step the game waits for now: of several the one that came last (-1 none).
    int Now(double now) const {
        int newest = -1;
        for (int i = 0; i < kPromptCount; ++i)
            if (now - at_[i] <= kAskedFor && (newest < 0 || from_[i] > from_[newest]))
                newest = i;
        return newest;
    }
    double From(int row) const { return from_[row]; }

private:
    double from_[kPromptCount], at_[kPromptCount];
};
// Whether the game's own line for this step is left out: only while its own card stands there, or is just coming.
//   shown, shownAt: the step whose card is asked for, since when; up: a card is seen; can: one could be, this moment (in the headset, both eyes' pictures).
inline bool LeftOut(int row, double from, int shown, double shownAt, bool up, bool can, double now) {
    if (!can)
        return false;
    if (row != shown)
        return now - from < 0.1;  // (the frame it comes in: its card is next)
    return up || now - shownAt < kComesIn;
}

// ---- Notes: the game's own tips ----
// The game sends a tip once and has it stand five seconds (tipsonce.h: which it still shows). One whose every row is here, a heading or a lesson's comes as
// its rows' cards, one after another; any other stays the game's own.
struct Tip {
    const char* sid;
    Act act;
    const char* words;      // null: nothing of its own to press, no card for it (a heading; the sight comes up to the eye by itself)
    bool gunHand = false;   // ... by the hand his gun is in (written for the right one)
    Sign knows = Sign::kCount;  // the mod's own tip that teaches the same: done here, taught there
};
inline constexpr Tip kTips[] = {
    {"ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS", Act::kNone, nullptr},
    {"ID_H_MES_SP_NEW_YORK_MOVEMENT_CONTROL", Act::kNone, nullptr},
    {"ID_H_MES_SP_NEW_YORK_ZOOM", Act::kNone, nullptr},
    {"ID_H_MES_SP_NEW_YORK_FIRE", Act::kRightTrigger, "FIRE", true, Sign::kFire},
    {"ID_H_MES_SP_NEW_YORK_RELOAD", Act::kButtonX, "RELOAD"},
    {"ID_H_MES_SP_FINALE_FIRE", Act::kRightTrigger, "FIRE", true, Sign::kFire},
    {"ID_H_MES_SP_FINALE_CROUCH", Act::kRightStickDown, "CROUCH", false, Sign::kCrouch},
    {"ID_H_INT_SP_EARTHQUAKE2_CROUCH", Act::kRightStickDown, "CROUCH", false, Sign::kCrouch},
    {"ID_H_MES_SP_EARTHQUAKE_TO_SPRINT", Act::kLeftStickClick, "RUN", false, Sign::kSprint},
    {"ID_H_MES_SP_EARTHQUAKE_SPRINT_PAST_WINDOWS", Act::kLeftStickClick, "RUN PAST THE WINDOWS", false, Sign::kSprint},
    {"ID_H_MES_SP_EARTHQUAKE_THROW_GRENADE", Act::kLeftGrip, "GRENADE, AT YOUR LEFT CHEST", true},
    {"ID_H_MES_SP_EARTHQUAKE_TO_SWITCH_PRIMARY_WEAPONS", Act::kHoldY, "OTHER GUN"},
    {"ID_P_WNAME_Javelin", Act::kHoldY, "THE JAVELIN"},
    {"ID_H_MES_SP_VALLEY_SWITCH_TO_AT4", Act::kHoldY, "THE ROCKET LAUNCHER"},
    {"ID_H_MES_SP_VILLA_SWITCH_TO_SVD", Act::kHoldY, "THE SVD"},
    {"ID_H_MES_SP_SNIPER_STEADY_AIM", Act::kLeftStickClick, "HOLD IT TO STEADY YOUR AIM"},
    {"ID_H_MES_SP_VILLA_HOLD_BREATH", Act::kLeftStickClick, "HOLD IT TO HOLD YOUR BREATH"},
    {"ID_H_MES_SP_JET_TO_FIRE_CANNON", Act::kRightTrigger, "FIRE THE GUN"},
    {"ID_H_MES_SP_JET_AIM_AND_PRESS_FIRE_WHEN_LOCKED", Act::kRightTrigger, "FIRE WHEN LOCKED"},
    {"ID_H_MES_SP_JET_PRESS_TO_LAUNCH_COUNTERMEASURE", Act::kLeftTrigger, "FLARES"},
    {"ID_H_MES_SP_JET_ ZOOM_CAMERA", Act::kLeftTrigger, "ZOOM"},  // (the space is the game's)
    {"ID_H_MES_SP_TANK_LASER_DESIGNATOR", Act::kRightTrigger, "CALL IN THE STRIKE"},
};
constexpr int kTipCount = static_cast<int>(sizeof(kTips) / sizeof(kTips[0]));
inline int TipOf(const char* sid) {
    for (int i = 0; sid && i < kTipCount; ++i)
        if (std::strcmp(kTips[i].sid, sid) == 0)
            return i;
    return -1;
}
// The cards have this whole tip. zooms, boosts: the tank's left trigger is a zoom, one click of its left stick the boost (else that row says something wrong).
inline bool WholeTip(const char* const* sids, int count, bool zooms, bool boosts) {
    int cards = 0;
    for (int i = 0; i < count; ++i) {
        const Sign lesson = LessonOfTip(sids[i]);
        const int tip = TipOf(sids[i]);
        if (lesson != Sign::kCount ? (!zooms && lesson == Sign::kCardTankZoom) || (!boosts && lesson == Sign::kCardTankBoost) : tip < 0)
            return false;
        cards += lesson != Sign::kCount || kTips[tip].words;
    }
    return cards > 0;
}
// What this row's card teaches of what the whole tip has new (teaches: tipsonce.h's bits): its own; with the first card those of the rows without one.
inline uint64_t RowTeaches(const char* const* sids, int count, int row, uint64_t teaches) {
    const auto bits = [&](int i) {
        const tipsonce::Text* const t = tipsonce::TextOf(sids[i]);
        return t ? tipsonce::BitOf(t->lesson) & teaches : 0;
    };
    const auto card = [&](int i) { return TipOf(sids[i]) >= 0 && kTips[TipOf(sids[i])].words; };
    uint64_t its = bits(row);
    for (int i = 0; i < row; ++i)
        if (card(i))
            return its;
    for (int i = 0; i < count; ++i)
        if (!card(i))
            its |= bits(i);
    return its;
}
constexpr double kNoteWaits = 10.0;  // s: a tip that found no moment by then is let go
constexpr double kUnseenFor = 3.0;   // s: ... and one asked for and not seen (its drawer holds it back, or has no picture for it)
class Notes {
public:
    Event event = Event::kNone;
    int which = -1;
    uint64_t teaches = 0;  // this frame's: a card is seen now, what it teaches was shown him (never before: a tip nobody saw comes again)
    void Reset() { *this = Notes{}; }
    bool Any() const { return count_ > 0; }
    void Put(int tip, double now, uint64_t its = 0) {
        if (tip < 0 || !kTips[tip].words)
            return;
        for (int i = 0; i < count_; ++i)
            if (rows_[i] == tip) {
                its_[i] |= its;
                return;
            }
        if (count_ < kMost)
            rows_[count_] = tip, its_[count_] = its, put_[count_++] = now;
    }
    // One frame: kTips' row to show, -1 none. can: a card may stand now; seen: one is seen (its five seconds wait for both).
    int Step(double now, bool can, bool seen, const Doing& doing, bool leftHanded, const Book& book) {
        event = Event::kNone, which = -1, teaches = 0;
        const double dt = now - was_;
        was_ = now;
        if (!count_)
            return -1;
        if (!can || dt > kStepGap || dt < 0.0) {
            if (up_ && dt > 0.0)
                at_ += dt, doneAt_ += doneAt_ >= 0.0 ? dt : 0.0;
            if (now - put_[0] > kNoteWaits + kUpFor || dt < 0.0)
                Next(Event::kCut, now);
            return -1;
        }
        if (!up_) {
            up_ = true, at_ = now, doneAt_ = -1.0, seen_ = false, unseen_ = 0.0, event = Event::kCame, which = rows_[0];
        } else if (!seen_) {
            if (!seen) {
                at_ += dt, doneAt_ += doneAt_ >= 0.0 ? dt : 0.0, unseen_ += dt;
                if (unseen_ >= kUnseenFor) {
                    Next(Event::kCut, now);
                    return -1;
                }
            } else if (now - at_ >= kFadesFor) {  // (before that it may be the last one, fading)
                seen_ = true, teaches = its_[0];
            }
        }
        const Tip& t = kTips[rows_[0]];
        if (doneAt_ < 0.0 && doing.Does(For(t.act, t.gunHand, leftHanded))) {
            doneAt_ = now;
            if (t.knows != Sign::kCount)
                book.done(t.knows);
        }
        if (doneAt_ >= 0.0 ? now >= (std::max)(doneAt_ + kDoneFor, at_ + kLeastFor) : now - at_ >= kUpFor)
            Next(doneAt_ >= 0.0 ? Event::kDone : Event::kMissed, now);
        return count_ && up_ ? rows_[0] : -1;
    }

private:
    static constexpr int kMost = 9;
    void Next(Event e, double now) {
        event = e, which = rows_[0], up_ = false;
        for (int i = 1; i < count_; ++i)
            rows_[i - 1] = rows_[i], its_[i - 1] = its_[i], put_[i - 1] = now;
        --count_;
    }
    int rows_[kMost] = {}, count_ = 0;
    uint64_t its_[kMost] = {};
    double put_[kMost] = {}, at_ = 0.0, doneAt_ = -1.0, was_ = -1e9, unseen_ = 0.0;
    bool up_ = false, seen_ = false;
};

// ---- Whether somebody shoots at him ----
// The game's red arcs were drawn (a hit came from there), or he fires himself: a fight. His own fire says it only once he knows it as a lesson, and a
// trigger he never lets go of says nothing after a while.
constexpr double kHitFor = 8.0, kShotFor = 5.0, kMostShots = 25.0;
constexpr double kMostHits = 60.0;  // arcs never gone for a second in a whole minute are no hits: something of the display's own stands there
struct Fight {
    double hitAt = -1e9, hitsFrom = -1e9, shotAt = -1e9, shotsFrom = -1e9;
    void Hit(double now) {
        if (now - hitAt > 1.0)
            hitsFrom = now;
        hitAt = now;
    }
    void Fires(double now) {
        if (now - shotAt > kShotFor)
            shotsFrom = now;
        shotAt = now;
    }
    bool Quiet(double now) const { return now - hitAt >= kHitFor || now - hitsFrom >= kMostHits; }
    bool Calm(double now, bool knowsFire) const { return !knowsFire || now - shotAt >= kShotFor || now - shotsFrom >= kMostShots; }
};

}  // namespace cardplay
