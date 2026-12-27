#pragma once
// The VR tips, once each, in the first mission, and NO AMMO / NO GRENADES (weapon.txt "tips": taught.h; "nowords": tutorial_run.cpp). The owner, 2026-12-22:
// "it should all really be introduced in the first missions and then never should show up again, it's down to the player to remember"; "empty HUD really does
// bring out the immersion"; "if the gun no longer has like available ammo left in his pouch, then you can just say like no ammo"; "if some dude's trying to
// like grab a grenade and he doesn't have grenades ... a no grenades type of thing as well".
//
// One table (kTips): each tip's sign, where it is taught (Semper Fidelis alone, or wherever it first comes), its control, its words, and whether it may come
// between shots. Fits says when a tip's moment is, Does when the player has done it, both on Facts, the mod's own state as tutorial_run.cpp reads it once a
// frame. Tips picks: one at a time, never two within kApart, not in a scene, a quick-time event, a menu or while a prompt's ring is up; done: it lights and is
// gone, taught; not done in kUp, or cut short once it has been seen: gone, once more at another moment (kAgain later), then taught too.
// Empties: the plain words, which stay for good.
// Pure, no call of the game's: tools/tutorialtest.cpp runs all of it. docs/research/vr-tips.md has the table in plain words.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "controlwords.h"
#include "gripicon.h"
#include "taught.h"
#include "tutorialart.h"

namespace tutorial {

using controlwords::Family;
using taught::Sign;
using tutorialart::Art;

// ---- What the mod knows this frame ----
enum class Seat : uint8_t { kFoot, kJet, kPod, kTank, kGun, kOther };
struct Facts {
    double now = 0.0;
    bool play = false;       // his soldier there, both eyes drawn, nothing scripted, no menu, no quick-time event, no prompt's ring up
    Seat seat = Seat::kFoot;
    bool first = false;      // Semper Fidelis (SP_New_York)
    bool hurt = false;       // his health went down this frame
    bool foeNear = false;    // a living enemy within kFoeNear of him
    Family family = Family::kTouch;
    bool mirrored = false;   // the holsters the other way round: the knife right, the main gun left
    // His hands and gun. gunHand: the hand on its grip (0 left, 1 right, -1 none).
    bool gun = false;        // the game's weapon is a gun
    int gunHand = -1;
    bool grips = false;      // it is held by that hand's grip (free hands: hands::FreeAwake); else it stays in the right hand by itself
    bool squeezed = false;   // ... and that hand's grip really is squeezed (at a mission's start the gun is in it by itself)
    bool longGun = false;    // it has a front for the second hand
    bool twoHands = false;
    bool shot = false;       // a round of his left this frame
    bool click = false;      // a pull on an empty gun this frame
    bool magOut = false, magazine = false;  // its magazine is out; it has one a hand can change
    bool button = true;      // ... with a button that drops it (the AK family's is pulled out by hand)
    bool freshHeld = false;  // a magazine, shell or round from the belly in a hand
    bool floorGun = false;   // a gun lies within his reach (the game's own pickup has it as its target)
    bool tookGun = false;    // ... and he has taken one up, this frame
    int spare = -1;          // rounds in the pouch for it (-1 not known)
    bool rack = false;       // a magazine in and nothing in the chamber: its slide or handle is to be drawn
    bool bolt = false;       // ... a rifle whose turn bolt a hand works (bolt40.h)
    int guns = 0;            // guns carried in the first two slots
    bool lidAsk = false, lidUp = false;  // a machine gun's feed cover: a box was just brought to it shut (lidsign.h); it is up, by hand
    bool stowed = false;     // a gun is put away at a shoulder, or was drawn from one
    bool knifeCarried = false, knife = false;  // the knife: carried, in a hand
    bool launcherCarried = false, launcher = false;
    bool m320Carried = false, m320 = false;    // under the rifle; a hand on its grip
    int grenades = -1;
    bool grenadeHeld = false;
    int claymores = -1, c4 = -1;
    int chargeHeld = 0;      // 1 a claymore, 2 C4
    // His sticks and buttons as the mod reads them.
    float walk = 0.0f;       // the left stick's push, 0..1
    float leftX = 0.0f, leftY = 0.0f, turnX = 0.0f, turnY = 0.0f;
    float pull[2] = {};      // the triggers
    float grip[2] = {};
    int stance = 0;          // 0 standing, 1 crouched, 2 prone
    bool ducked = false;     // ... by his own knees: only he can stand up from that, no stick
    bool jumped = false, sprints = false, recentered = false;
    bool card = false;       // a picture of his controller (cardshow.h) is up or comes: no new tip begins beside it, all else is as without
    bool ladder = false;     // a ladder his hands could take within reach (weapon.txt "ladderhands": never without it)
    bool tookLadder = false; // ... and a hand has taken hold of one
    bool menu = false;       // B held has just asked for the game's menu (a pause by the keyboard, or by itself, teaches him nothing)
};

// ---- The controls: their words and their picture on each family ----
enum class Ctl : uint8_t {
    kRecenter, kWalk, kTurn, kGunGrip, kGunTrigger, kFrontGrip, kMagazine, kMagazinePull, kBelly, kSlide, kCrouch, kStand, kProne, kJump, kSprint, kShoulder,
    kKnife, kMenu, kLeftChest, kRightChest, kLauncher, kUnderBarrel, kBothGrips, kFire, kFlares, kDrive, kTurret, kWeapons, kFloorGun, kLid, kCount
};
struct Said {
    char words[48] = {};     // what stands in the brackets ("": no control for it there, so no tip)
    tutorialart::Icon icon;
};
inline Said SaidOf(Ctl c, Family f, int gunHand, bool mirrored) {
    namespace cw = controlwords;
    Said s;
    const bool gunLeft = gunHand == 0, otherLeft = !gunLeft;
    const auto put = [&](const char* a, const char* b = "") { std::snprintf(s.words, sizeof(s.words), "%s%s", a, b); };
    const auto word = [&](cw::Control k) { put(cw::Word(k, f)); };
    const auto icon = [&](Art a, bool left, bool hold = false, char letter = 0) { s.icon.art = a, s.icon.left = left, s.icon.hold = hold, s.icon.letter = letter; };
    switch (c) {
    case Ctl::kRecenter: put("HOLD ", cw::Word(cw::kRightStickClick, f)), icon(Art::kPush, false, true); break;
    case Ctl::kWalk:
    case Ctl::kDrive: word(cw::kLeftStick), icon(Art::kStick, true); break;
    case Ctl::kTurn: word(cw::kRightStick), icon(Art::kSides, false); break;
    case Ctl::kGunGrip: put(mirrored ? "HOLD LEFT GRIP" : "HOLD RIGHT GRIP"), icon(Art::kGrip, mirrored, true); break;
    case Ctl::kGunTrigger: put(gunLeft ? "LEFT TRIGGER" : "RIGHT TRIGGER"), icon(Art::kTrigger, gunLeft); break;
    case Ctl::kFrontGrip: put(otherLeft ? "HOLD LEFT GRIP" : "HOLD RIGHT GRIP"), icon(Art::kGrip, otherLeft, true); break;
    case Ctl::kMagazine:
        word(cw::kMagazine);
        switch (f) {
        case Family::kTouch: icon(Art::kFaceLow, true, false, 'X'); break;
        case Family::kIndex: icon(Art::kFaceLow, true, false, 'A'); break;
        case Family::kFrame: icon(Art::kFaceLow, false, false, 'X'); break;  // (its four letters are all on the right)
        case Family::kMixed: icon(Art::kPush, true); break;
        default: icon(Art::kMenu, true); break;
        }
        break;
    case Ctl::kMagazinePull: put(otherLeft ? "LEFT GRIP" : "RIGHT GRIP"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kBelly: put("GRIP AT BELLY"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kSlide: put(otherLeft ? "HOLD LEFT TRIGGER" : "HOLD RIGHT TRIGGER"), icon(Art::kTrigger, otherLeft, true); break;
    case Ctl::kCrouch: word(cw::kRightStickDown), icon(Art::kDown, false); break;
    case Ctl::kStand: put(f == Family::kVive ? "RIGHT PAD UP" : "RIGHT STICK UP"), icon(Art::kUp, false); break;
    case Ctl::kProne: word(cw::kRightStickHeldDown), icon(Art::kDown, false, true); break;
    case Ctl::kJump: word(cw::kRightStickClick), icon(Art::kPush, false); break;
    case Ctl::kSprint: word(cw::kLeftStickClick), icon(Art::kPush, true); break;
    case Ctl::kShoulder: put("GRIP AT SHOULDER"), icon(Art::kGrip, false); break;
    case Ctl::kKnife: put(mirrored ? "GRIP AT RIGHT RIBS" : "GRIP AT LEFT RIBS"), icon(Art::kGrip, false); break;
    case Ctl::kMenu:  // (pausemenu.h: B held; Windows Mixed Reality's and the Vive's controllers have none)
        if (f == Family::kMixed || f == Family::kVive)
            break;
        put(f == Family::kIndex ? "HOLD RIGHT B" : "HOLD B"), icon(Art::kFaceUp, false, true, 'B');
        break;
    case Ctl::kLeftChest: put("GRIP AT LEFT CHEST"), icon(Art::kGrip, false); break;
    case Ctl::kRightChest: put("GRIP AT RIGHT CHEST"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kLauncher: put(mirrored ? "GRIP AT RIGHT SHOULDER" : "GRIP AT LEFT SHOULDER"), icon(Art::kGrip, false); break;
    case Ctl::kUnderBarrel: put(otherLeft ? "LEFT GRIP" : "RIGHT GRIP", " UNDER BARREL"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kBothGrips: put("HOLD BOTH GRIPS"), icon(Art::kBoth, false, true); break;
    case Ctl::kFire: put("RIGHT TRIGGER"), icon(Art::kTrigger, false); break;
    case Ctl::kFlares: put("LEFT TRIGGER"), icon(Art::kTrigger, true); break;
    case Ctl::kFloorGun: put("GRIP AT GUN"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kLid: put("GRIP"), icon(Art::kGrip, otherLeft); break;
    case Ctl::kTurret: word(cw::kRightStick), icon(Art::kStick, false); break;
    case Ctl::kWeapons: put(f == Family::kVive ? "FLICK LEFT PAD" : "FLICK LEFT STICK"), icon(Art::kSides, true); break;
    default: break;
    }
    return s;
}

// ---- The table ----
enum class At : uint8_t { kFront, kGunHand, kOtherHand, kLid };  // by which hand it stands (none, or out of sight: low in front), or over the gun's feed cover
struct Tip {
    Sign sign;
    bool first;          // Semper Fidelis alone (else wherever it first comes)
    bool fight;          // of use between shots, so his own fire doesn't keep it away
    float after;         // its moment has lasted this long, s
    Seat seat;
    Ctl control;
    At at;
    const char* deed;    // the words under the control's
    const char* when;    // its moment in plain words (the sheet's and the log's)
};
// In order: the first that fits comes first.
inline constexpr Tip kTips[] = {
    {Sign::kHoldGun, true, true, 0.8f, Seat::kFoot, Ctl::kGunGrip, At::kFront, "YOUR GUN", "he has a gun and no hand squeezes its grip"},
    {Sign::kFire, true, true, 1.0f, Seat::kFoot, Ctl::kGunTrigger, At::kGunHand, "FIRE", "he holds a gun and hasn't fired yet"},
    {Sign::kMagazineOut, true, true, 0.0f, Seat::kFoot, Ctl::kMagazine, At::kGunHand, "DROP MAGAZINE", "the gun first clicks empty"},
    {Sign::kFreshMagazine, true, true, 0.5f, Seat::kFoot, Ctl::kBelly, At::kOtherHand, "NEW MAGAZINE", "the magazine is out"},
    {Sign::kSlide, true, true, 0.7f, Seat::kFoot, Ctl::kSlide, At::kOtherHand, "PULL SLIDE BACK", "the new one is in, nothing in the chamber"},
    {Sign::kFloorGun, true, false, 0.5f, Seat::kFoot, Ctl::kFloorGun, At::kFront, "PICK IT UP", "a gun first lies within his reach"},
    {Sign::kStand, true, false, 3.0f, Seat::kFoot, Ctl::kStand, At::kFront, "STAND UP", "quiet, and he is down by the stick"},
    {Sign::kRecenter, true, false, 2.0f, Seat::kFoot, Ctl::kRecenter, At::kFront, "RECENTER", "the first quiet moment"},
    {Sign::kWalk, true, false, 1.0f, Seat::kFoot, Ctl::kWalk, At::kFront, "WALK", "quiet, and he stands still"},
    {Sign::kTurn, true, false, 1.0f, Seat::kFoot, Ctl::kTurn, At::kFront, "TURN", "quiet, he knows how to walk"},
    {Sign::kSecondHand, true, false, 3.0f, Seat::kFoot, Ctl::kFrontGrip, At::kOtherHand, "GUN'S FRONT", "he holds a long gun in one hand"},
    {Sign::kShoulders, true, false, 2.0f, Seat::kFoot, Ctl::kShoulder, At::kFront, "OTHER GUN", "he first has two guns"},
    {Sign::kSprint, true, false, 3.0f, Seat::kFoot, Ctl::kSprint, At::kFront, "RUN", "he has walked for three seconds"},
    {Sign::kCrouch, true, false, 1.0f, Seat::kFoot, Ctl::kCrouch, At::kFront, "CROUCH", "quiet, he knows how to walk and turn"},
    {Sign::kJump, true, false, 1.0f, Seat::kFoot, Ctl::kJump, At::kFront, "JUMP", "quiet, he has crouched and stood up"},
    {Sign::kProne, true, false, 1.0f, Seat::kFoot, Ctl::kProne, At::kFront, "LIE DOWN", "quiet, after the jump"},
    {Sign::kKnife, true, false, 1.0f, Seat::kFoot, Ctl::kKnife, At::kFront, "KNIFE", "quiet, he carries the knife"},
    {Sign::kMenu, true, false, 3.0f, Seat::kFoot, Ctl::kMenu, At::kFront, "GAME MENU", "quiet, the last of them"},

    {Sign::kLiftLid, false, true, 0.0f, Seat::kFoot, Ctl::kLid, At::kLid, "LIFT THE LID", "he first pulls at the box of a machine gun whose lid is shut, or brings it one"},
    {Sign::kBolt, false, true, 0.0f, Seat::kFoot, Ctl::kLid, At::kOtherHand, "BOLT UP AND BACK", "a rifle with a turn bolt first clicks on the case it fired"},
    {Sign::kLadder, false, false, 0.0f, Seat::kFoot, Ctl::kLid, At::kLid, "CLIMB", "he first stands at a ladder"},
    {Sign::kGrenade, false, false, 2.0f, Seat::kFoot, Ctl::kLeftChest, At::kFront, "GRENADE", "he first carries grenades"},
    {Sign::kLauncher, false, false, 2.0f, Seat::kFoot, Ctl::kLauncher, At::kFront, "LAUNCHER", "he first carries a launcher"},
    {Sign::kUnderbarrel, false, false, 2.0f, Seat::kFoot, Ctl::kUnderBarrel, At::kOtherHand, "GRENADE LAUNCHER", "his rifle first has one"},
    {Sign::kClaymore, false, false, 2.0f, Seat::kFoot, Ctl::kRightChest, At::kFront, "CLAYMORE", "he first carries claymores"},
    {Sign::kC4, false, false, 2.0f, Seat::kFoot, Ctl::kRightChest, At::kFront, "C4", "he first carries C4"},
    {Sign::kMountedGun, false, true, 0.5f, Seat::kGun, Ctl::kBothGrips, At::kFront, "THE GUN", "he first sits at a mounted gun"},
    {Sign::kJetFire, false, true, 2.0f, Seat::kJet, Ctl::kFire, At::kFront, "FIRE", "he first sits in the jet"},
    {Sign::kJetFlares, false, true, 4.0f, Seat::kJet, Ctl::kFlares, At::kFront, "FLARES", "in the jet, once he knows its fire"},
    {Sign::kJetTurn, false, true, 6.0f, Seat::kJet, Ctl::kWeapons, At::kFront, "CHANGE WEAPON", "in the jet, once he knows its flares"},
    {Sign::kTankDrive, false, true, 1.0f, Seat::kTank, Ctl::kDrive, At::kFront, "DRIVE", "he first drives the tank"},
    {Sign::kTankTurret, false, true, 1.0f, Seat::kTank, Ctl::kTurret, At::kFront, "TURRET", "in the tank, once he has driven it"},
    {Sign::kTankFire, false, true, 1.0f, Seat::kTank, Ctl::kFire, At::kFront, "FIRE", "in the tank, once he has turned its turret"},
};
constexpr int kTipCount = static_cast<int>(sizeof(kTips) / sizeof(kTips[0]));
// The signs with no tip here: the one over a gun on the ground (kGunSign: gripicon's own ring and words; with it up kFloorGun's tip stays away), the jet's target
// camera (one flat picture on a screen, the level's own hints on it: podscreen.h), and those no control of the mod's does by default or whose own prompt the
// mission shows at the very moment (docs/research/vr-tips.md): a scope's zoom, the light and laser, the designator, the mortar, the gas mask.
inline int TipOf(Sign s) {
    for (int i = 0; i < kTipCount; ++i)
        if (kTips[i].sign == s)
            return i;
    return -1;
}
// The words under the control's with this gun, and its control: a long gun's handle; a magazine with no button to drop it, taken out by hand.
inline const char* DeedOf(const Tip& t, bool longGun) { return t.sign == Sign::kSlide && longGun ? "PULL HANDLE BACK" : t.deed; }
inline Ctl ControlOf(const Tip& t, bool button) { return t.sign == Sign::kMagazineOut && !button ? Ctl::kMagazinePull : t.control; }
inline int WordCount(const char* s) {
    int n = 0;
    for (bool in = false; *s; ++s) {
        const bool letter = *s != ' ';
        n += letter && !in;
        in = letter;
    }
    return n;
}

// ---- Rules ----
constexpr double kIn = 0.30, kLit = 0.40, kOut = 0.25, kCut = 0.15;  // s: it fades in; stays lit once done; fades out; is cut short
constexpr double kUp = 8.0;                       // not done in this long: gone
constexpr double kLidUp = 20.0;                   // (... the lid's: it stands by the gun, and he has a box to let go of first)
constexpr double kApart = 6.0;                    // from one's end to the next one's beginning
constexpr double kSeen = 1.0;                     // cut short after this long it has been seen, and counts as if it had been up its whole time
constexpr double kAgain = 60.0;                   // one not done, or cut short, comes once more, this much later at the soonest
constexpr double kGap = 0.3;                      // no frame for this long (the headset off, a loading): what was up is gone, everything waits anew
constexpr double kHurtFor = 5.0, kShotFor = 10.0; // a fight: he was hit, or fired, this lately (longer than the lulls between his shots)
constexpr float kFoeNear = 8.0f;                  // m: a man this near is one to look at, no words over him (RUN hung 2.2 s over the man who knifed him: 2026-12-22)
constexpr double kStart = 1.5;                    // his soldier must have been the player's this long
constexpr double kMostPlay = 480.0;               // s of play in the first mission after which the menu's tip waits no more for the others

// What only time tells of what he has done (kept over the frames).
struct Memory {
    double hurtAt = -1e9, shotAt = -1e9, clickAt = -1e9, downAt = -1e9, upAt = -1e9, centredAt = -1e9;
    double turnFor = 0.0, walkFor = 0.0, driveFor = 0.0, lookFor = 0.0;
    double playFor = 0.0;  // s of play in the first mission
    int stanceWas = 0;
};
// What of the later tips' things he carries. A tip about none of them waits for something else (a mission, a seat): always possible.
struct Carried {
    int grenades = -1, claymores = -1, c4 = -1;
    bool launcher = false, m320 = false;
    bool belt = false;       // a machine gun with a feed cover, in the hands
    bool ladders = false;    // a ladder to climb by hand is beside him (weapon.txt "ladderhands")
    bool bolt = false;       // a rifle with a turn bolt by hand, in the hands
};
inline bool Could(Sign s, const Carried& c) {
    switch (s) {
    case Sign::kGrenade: return c.grenades > 0;
    case Sign::kLauncher: return c.launcher;
    case Sign::kUnderbarrel: return c.m320;
    case Sign::kClaymore: return c.claymores > 0;
    case Sign::kC4: return c.c4 > 0;
    case Sign::kLiftLid: return c.belt;
    case Sign::kLadder: return c.ladders;
    case Sign::kBolt: return c.bolt;
    default: return true;
    }
}
// Which of the mod's counts is that of the gun in the hands. The train's pistol is counted in its slot too, beside another gun: it must really be in the hand.
enum class Held : uint8_t { kPistol, kTube, kAt4, kAerial, kM320, kLauncher, kGun };
struct HeldIn {
    bool pistolCounted = false, pistolInHand = false, tubeCounted = false, tubeInHand = false, at4 = false, aerial = false, m320Alone = false, launcher = false;
};
inline Held HeldOf(const HeldIn& h) {
    return h.pistolCounted && h.pistolInHand ? Held::kPistol
           : h.tubeCounted && h.tubeInHand   ? Held::kTube
           : h.at4                           ? Held::kAt4
           : h.aerial                        ? Held::kAerial
           : h.m320Alone                     ? Held::kM320
           : h.launcher                      ? Held::kLauncher
                                             : Held::kGun;
}
// The rounds he can still fire of a gun worked by hand. The count never goes to none (the game would reload it by itself): the last one of it never fires with a
// magazine in (input.cpp: "the magazine is empty" at 1), and with it out only when it is the live round in the chamber (weapon.txt "racklive").
inline int LeftToFire(int count, bool byHand, bool magazineOut, bool liveInChamber) {
    return count < 1 || !byHand || (magazineOut && liveInChamber) ? count : count - 1;
}
// A round of his left: the gun's count went down, by no hand of the mod's, with its trigger pulled then or just before. A quick tap is let go of before the
// count is down: in the game that came 0.13 s after the pull, and the tap was over after 0.06 (2026-12-24: seven shots of the M9 in the train's first fight,
// none of them seen, and FIRE came up after them).
constexpr double kPulledFor = 0.4;  // s
class Shots {
public:
    // gun: whose count it is; loaded: the rounds in it (-1 not known); writes: how often the mod itself has set it; pull: the trigger of the hand on it (0: none is)
    bool Step(double now, int gun, int loaded, unsigned writes, float pull) {
        if (gun != gun_)
            gun_ = gun, loaded_ = -1, pulledAt_ = -1e9;  // (another gun's count: no shot of this one)
        if (pull > 0.2f)
            pulledAt_ = now;
        const bool left = loaded >= 0 && loaded_ > loaded && loaded_ - loaded <= 4 && writes == writes_ && now - pulledAt_ < kPulledFor;
        loaded_ = loaded, writes_ = writes;
        return left;
    }
    void Forget() { loaded_ = -1; }

private:
    int gun_ = -1, loaded_ = -1;
    unsigned writes_ = 0;
    double pulledAt_ = -1e9;
};
// No fight: on foot never within kHurtFor of a hit, nor within kShotFor of his own shot or with an enemy near but for the few of use then. In a seat it is
// always one.
inline bool Calm(const Tip& t, const Facts& f, const Memory& m) {
    if (t.seat != Seat::kFoot || t.sign == Sign::kLiftLid)  // (the lid's stands by the gun he can't reload, and that is in a fight)
        return true;
    return f.now - m.hurtAt > kHurtFor && (t.fight || (!f.foeNear && f.now - m.shotAt > kShotFor));
}
template <class Shown>
bool Fits(Sign s, const Facts& f, const Memory& m, Shown&& shown) {
    const auto known = [&](Sign k) { return !shown(k); };  // (taught, or never to be shown)
    switch (s) {
    case Sign::kHoldGun: return f.gun && f.grips && (f.gunHand < 0 || !f.squeezed) && !f.knife && !f.stowed && !f.grenadeHeld;
    case Sign::kFire: return f.gun && f.gunHand >= 0 && (f.squeezed || !f.grips) && !f.magOut && !f.rack;
    case Sign::kMagazineOut: return f.magazine && !f.magOut && f.spare > 0 && f.now - m.clickAt < 6.0 && !f.rack;
    case Sign::kFreshMagazine: return f.magazine && f.magOut && f.spare > 0 && !f.freshHeld && f.gunHand >= 0;
    case Sign::kSlide: return f.magazine && !f.magOut && f.rack && f.gunHand >= 0;
    case Sign::kFloorGun: return f.floorGun && !f.knife && f.grips;  // (with the train's pistol no grip takes the shotgun at the jammed door: the game's own HOLD [X] stands there)
    case Sign::kStand: return f.stance > 0 && !f.ducked;
    case Sign::kRecenter: return f.stance == 0;
    case Sign::kWalk: return f.walk < 0.2f;
    case Sign::kTurn: return known(Sign::kWalk);
    case Sign::kSecondHand: return f.longGun && f.gunHand >= 0 && !f.twoHands && !f.magOut;
    case Sign::kShoulders: return f.guns >= 2 && f.gunHand >= 0;
    case Sign::kSprint: return f.stance == 0 && f.walk > 0.6f && !f.sprints;
    case Sign::kCrouch: return f.stance == 0 && known(Sign::kWalk) && known(Sign::kTurn);
    case Sign::kJump: return f.stance == 0 && known(Sign::kCrouch) && known(Sign::kStand);
    case Sign::kProne: return f.stance < 2 && known(Sign::kJump);
    case Sign::kKnife: return f.knifeCarried && !f.knife && f.stance == 0 && known(Sign::kProne);
    case Sign::kMenu: {
        if (m.playFor > kMostPlay)
            return true;
        for (const Sign k : {Sign::kFire, Sign::kRecenter, Sign::kWalk, Sign::kTurn, Sign::kCrouch, Sign::kJump, Sign::kProne, Sign::kSprint})
            if (!known(k))
                return false;
        return true;
    }
    case Sign::kGrenade: return f.grenades > 0 && !f.grenadeHeld && f.gunHand >= 0;
    case Sign::kLauncher: return f.launcherCarried && !f.launcher;
    case Sign::kUnderbarrel: return f.m320Carried && !f.m320 && f.gunHand >= 0;
    case Sign::kClaymore: return f.claymores > 0 && f.chargeHeld == 0;
    case Sign::kC4: return f.c4 > 0 && f.chargeHeld == 0 && f.claymores <= 0;
    case Sign::kLiftLid: return f.lidAsk && !f.lidUp;
    case Sign::kLadder: return f.ladder;
    case Sign::kBolt: return f.bolt && f.rack && f.gunHand >= 0 && f.now - m.clickAt < 6.0;
    case Sign::kMountedGun: return f.grip[0] < 0.5f || f.grip[1] < 0.5f;
    case Sign::kJetFlares: return known(Sign::kJetFire);
    case Sign::kJetTurn: return known(Sign::kJetFire) && known(Sign::kJetFlares);
    case Sign::kTankTurret: return known(Sign::kTankDrive);
    case Sign::kTankFire: return known(Sign::kTankTurret);
    case Sign::kJetFire:
    case Sign::kTankDrive: return true;
    default: return false;
    }
}
// He has done it, this frame, whether its tip was up or not.
inline bool Does(Sign s, const Facts& f, const Memory& m) {
    switch (s) {
    case Sign::kHoldGun: return f.gun && f.grips && f.gunHand >= 0 && f.squeezed;
    case Sign::kFire: return f.shot;
    case Sign::kMagazineOut: return f.magazine && f.magOut;
    case Sign::kFreshMagazine: return f.magazine && f.freshHeld;
    case Sign::kSlide: return f.magazine && !f.magOut && !f.rack && f.gunHand >= 0;  // (only counted with its tip up: ByItself)
    case Sign::kFloorGun: return f.tookGun;
    case Sign::kStand: return f.stance < m.stanceWas && f.now - m.upAt < 1.2;
    case Sign::kRecenter: return f.recentered;
    case Sign::kWalk: return m.walkFor > 0.5;
    case Sign::kTurn: return m.turnFor > 0.35;
    case Sign::kSecondHand: return f.longGun && f.twoHands;
    case Sign::kShoulders: return f.guns >= 2 && f.stowed;
    case Sign::kSprint: return f.sprints;
    case Sign::kCrouch: return f.stance == 1 && m.stanceWas == 0 && f.now - m.downAt < 1.2;
    case Sign::kJump: return f.jumped && f.now - m.centredAt > 2.0;
    case Sign::kProne: return f.stance == 2;
    case Sign::kKnife: return f.knife;
    case Sign::kMenu: return f.menu;
    case Sign::kGrenade: return f.grenadeHeld;
    case Sign::kLauncher: return f.launcher;
    case Sign::kUnderbarrel: return f.m320;
    case Sign::kClaymore: return f.chargeHeld == 1;
    case Sign::kC4: return f.chargeHeld == 2;
    case Sign::kLiftLid: return f.lidUp;
    case Sign::kLadder: return f.tookLadder;
    case Sign::kBolt: return f.bolt && !f.magOut && !f.rack && f.gunHand >= 0;  // (only counted with its tip up: ByItself)
    case Sign::kMountedGun: return f.seat == Seat::kGun && f.grip[0] > 0.5f && f.grip[1] > 0.5f;
    case Sign::kJetFire: return f.seat == Seat::kJet && f.pull[1] > 0.6f;
    case Sign::kJetFlares: return f.seat == Seat::kJet && f.pull[0] > 0.6f;
    case Sign::kJetTurn: return f.seat == Seat::kJet && std::fabs(f.leftX) + std::fabs(f.leftY) > 0.8f;
    case Sign::kTankDrive: return f.seat == Seat::kTank && m.driveFor > 0.4;
    case Sign::kTankTurret: return f.seat == Seat::kTank && m.lookFor > 0.4;
    case Sign::kTankFire: return f.seat == Seat::kTank && f.pull[1] > 0.6f;
    default: return false;
    }
}
// Done by himself with no tip up counts as taught too: he knows it. Not the slide's: a gun ready to fire says nothing.
inline bool ByItself(Sign s) { return s != Sign::kSlide && s != Sign::kBolt; }

struct Book {  // what's been taught (taught.h; a test's own)
    bool (*show)(Sign);
    void (*done)(Sign);
    void (*missed)(Sign);
};
struct Up {
    int tip = -1;            // kTips' row, -1 none
    float alpha = 0.0f, lit = 0.0f, bright = 0.0f;
};
enum class Event : uint8_t { kNone, kCame, kDone, kMissed, kCut, kKnew };

class Tips {
public:
    Memory m;
    Event event = Event::kNone;  // this frame's, for the log ...
    Sign which = Sign::kCount;   // ... and whose
    Tips() {
        for (double& h : held_)
            h = -1.0;
    }
    int Current() const { return tip_; }

    // One frame. ready(row): the row's picture is made (asked for by the call).
    template <class Ready>
    Up Step(const Facts& f, const Book& book, Ready&& ready) {
        event = Event::kNone, which = Sign::kCount;
        const double dt = std::clamp(f.now - was_, 0.0, 0.1), last = was_;
        was_ = f.now;
        if (f.now - last > kGap) {  // (nothing was drawn meanwhile: what was up counts by how long it was, and is gone)
            if (tip_ >= 0 && doneAt_ < 0.0 && cutAt_ < 0.0 && goneAt_ < 0.0)
                Leave(book, Event::kCut, last);
            ended_ = tip_ >= 0 ? f.now : ended_, tip_ = -1, since_ = f.now;
            for (double& h : held_)
                h = -1.0;
            m.shotAt = f.now;  // (whether a fight was on isn't known: as if he had just fired)
        }
        Remember(f, dt);
        Knows(f, book);
        if (f.card)
            since_ = f.now;
        if (tip_ >= 0)
            Go(f, book);
        else if (f.play && f.now - since_ > kStart && f.now - ended_ > kApart)
            Pick(f, book, ready);
        if (!f.play)
            for (double& h : held_)
                h = -1.0;
        m.stanceWas = f.stance;
        return Look(f.now);
    }

private:
    void Say(Event e, Sign s) { event = e, which = s; }
    // It goes and he hasn't done it. Seen, that was one of its two times, whatever sent it away; a glimpse shorter than kSeen is let pass once a start. Its next
    // moment is kAgain off either way.
    void Leave(const Book& book, Event e, double now) {
        const Sign s = kTips[tip_].sign;
        missedAt_[tip_] = now;
        if (s != Sign::kBolt && (now - at_ >= kSeen || glimpsed_[tip_]))
            book.missed(s);
        else
            glimpsed_[tip_] = true;
        Say(e, s);
    }
    void Remember(const Facts& f, double dt) {
        if (f.hurt)
            m.hurtAt = f.now;
        if (f.shot)
            m.shotAt = f.now;
        if (f.click)
            m.clickAt = f.now;
        if (f.recentered)
            m.centredAt = f.now;
        if (f.turnY < -0.6f)
            m.downAt = f.now;
        if (f.turnY > 0.6f)
            m.upAt = f.now;
        if (!f.play) {
            since_ = f.now;
            m.walkFor = m.turnFor = m.driveFor = m.lookFor = 0.0;
            return;
        }
        if (f.first)
            m.playFor += dt;
        const bool foot = f.seat == Seat::kFoot, tank = f.seat == Seat::kTank;
        m.walkFor = foot && f.walk > 0.3f ? m.walkFor + dt : 0.0;
        m.turnFor = foot && std::fabs(f.turnX) > 0.4f ? m.turnFor + dt : 0.0;
        m.driveFor = tank && std::fabs(f.leftX) + std::fabs(f.leftY) > 0.4f ? m.driveFor + dt : 0.0;
        m.lookFor = tank && std::fabs(f.turnX) + std::fabs(f.turnY) > 0.4f ? m.lookFor + dt : 0.0;
    }
    // What he does with no tip up for it: his for good, silently.
    void Knows(const Facts& f, const Book& book) {
        if (!f.play) {
            if (f.menu && f.first && tip_ < 0 && book.show(Sign::kMenu))  // (B held where no tip may come: found by himself all the same)
                book.done(Sign::kMenu), Say(Event::kKnew, Sign::kMenu);
            return;
        }
        for (int i = 0; i < kTipCount; ++i) {
            const Tip& t = kTips[i];
            if (i == tip_ || t.seat != f.seat || (t.first && !f.first) || !ByItself(t.sign) || !Does(t.sign, f, m) || !book.show(t.sign))
                continue;
            if (t.sign == Sign::kJump && tip_ >= 0 && kTips[tip_].sign == Sign::kRecenter)
                continue;  // (the same click let go too soon)
            book.done(t.sign), Say(Event::kKnew, t.sign);
        }
    }
    template <class Ready>
    void Pick(const Facts& f, const Book& book, Ready&& ready) {
        const auto shown = [&](Sign s) { return book.show(s); };
        for (int i = 0; i < kTipCount; ++i) {
            const Tip& t = kTips[i];
            if (t.seat != f.seat || (t.first && !f.first) || !book.show(t.sign) || !Fits(t.sign, f, m, shown) ||
                !*SaidOf(ControlOf(t, f.button), f.family, f.gunHand, f.mirrored).words) {
                held_[i] = -1.0;
                continue;
            }
            if (held_[i] < 0.0)
                held_[i] = f.now;
            if (f.now - held_[i] < t.after || !Calm(t, f, m) || (missedAt_[i] > 0.0 && f.now - missedAt_[i] < (t.sign == Sign::kBolt ? 10.0 : kAgain)))
                continue;
            if (!ready(i))
                return;  // (its picture is on its way: a moment later)
            tip_ = i, at_ = f.now, doneAt_ = cutAt_ = goneAt_ = -1.0;
            Say(Event::kCame, t.sign);
            return;
        }
    }
    void Go(const Facts& f, const Book& book) {
        const Tip& t = kTips[tip_];
        const auto shown = [&](Sign s) { return book.show(s); };
        if (doneAt_ < 0.0 && cutAt_ < 0.0 && goneAt_ < 0.0) {
            if (Does(t.sign, f, m) && (f.play || t.sign == Sign::kMenu)) {
                doneAt_ = f.now;
                book.done(t.sign), Say(Event::kDone, t.sign);
            } else if (!f.play || t.seat != f.seat || !Calm(t, f, m) || !book.show(t.sign)) {
                cutAt_ = f.now;  // (a scene, a prompt, a fight: out of the way at once)
                Leave(book, Event::kCut, f.now);
            } else if (f.now - at_ > (t.sign == Sign::kLiftLid || t.sign == Sign::kBolt ? kLidUp : kUp)) {
                goneAt_ = f.now;
                Leave(book, Event::kMissed, f.now);
            } else if (f.now - at_ > 1.5 && !Stays(t.sign) && !Fits(t.sign, f, m, shown)) {
                goneAt_ = f.now;  // (its moment is over)
                Leave(book, Event::kCut, f.now);
            }
        }
        const double over = doneAt_ >= 0.0 ? doneAt_ + kLit + kOut : cutAt_ >= 0.0 ? cutAt_ + kCut : goneAt_ >= 0.0 ? goneAt_ + kOut : 1e18;
        if (f.now >= over)
            held_[tip_] = -1.0, tip_ = -1, ended_ = f.now;
    }
    // Their moment only brings them: these stay up when it has passed (he stops walking, he moves).
    static bool Stays(Sign s) {
        return s == Sign::kSprint || s == Sign::kWalk || s == Sign::kTurn || s == Sign::kMagazineOut || s == Sign::kFire || s == Sign::kRecenter || s == Sign::kBolt;
    }
    Up Look(double now) const {
        Up u;
        if (tip_ < 0)
            return u;
        u.tip = tip_;
        u.alpha = gripicon::Soft(gripicon::Share(now, at_, kIn));
        u.lit = 0.72f + 0.28f * static_cast<float>(std::cos(6.283185307 * (now - at_) / 1.4));
        if (doneAt_ >= 0.0) {
            u.lit = 1.0f, u.bright = 1.0f - 0.5f * gripicon::Share(now, doneAt_, kLit);
            u.alpha = (std::max)(u.alpha, 0.6f) * (1.0f - gripicon::Share(now, doneAt_ + kLit, kOut));
        } else if (cutAt_ >= 0.0) {
            u.alpha *= 1.0f - gripicon::Share(now, cutAt_, kCut);
        } else if (goneAt_ >= 0.0) {
            u.alpha *= 1.0f - gripicon::Share(now, goneAt_, kOut);
        }
        return u;
    }
    int tip_ = -1;
    double was_ = 0.0, since_ = 0.0, at_ = 0.0, doneAt_ = -1.0, cutAt_ = -1.0, goneAt_ = -1.0, ended_ = -1e9;
    double held_[kTipCount];
    double missedAt_[kTipCount] = {};
    bool glimpsed_[kTipCount] = {};
};

// ---- NO AMMO, NO GRENADES ----
enum class Empty : uint8_t { kAmmo, kGrenades, kC4, kClaymores, kCount };
inline const char* EmptyText(Empty e) {
    static constexpr const char* kText[] = {"NO AMMO", "NO GRENADES", "NO C4", "NO CLAYMORES"};
    return e < Empty::kCount ? kText[static_cast<int>(e)] : "";
}
constexpr double kEmptyFor = 1.2, kEmptyOut = 0.35, kEmptyIn = 0.08, kEmptyApart = 4.0;
struct Empties {
    double at = -1e9;
    Empty what = Empty::kCount;
    int hand = -1;           // it stands by this hand; -1 over the gun
    // A new try that found nothing. False: too soon after the last.
    bool Ask(Empty e, int side, double now) {
        if (now - at < kEmptyApart)
            return false;
        at = now, what = e, hand = side;
        return true;
    }
    float Alpha(double now) const {
        const double t = now - at;
        if (what == Empty::kCount || t < 0.0 || t >= kEmptyFor)
            return 0.0f;
        return gripicon::Soft(gripicon::Share(now, at - 1e-3, kEmptyIn)) * (1.0f - gripicon::Soft(gripicon::Share(now, at + kEmptyFor - kEmptyOut, kEmptyOut)));
    }
};
// A grip closed afresh: open under kOpenGrip since the last time, now past kShutGrip. Never one through a gap in its reading.
constexpr float kOpenGrip = 0.35f, kShutGrip = 0.6f;
struct Squeeze {
    bool armed = false;
    bool Fresh(bool read, float v) {
        if (!read) {
            armed = false;
            return false;
        }
        if (v < kOpenGrip)
            armed = true;
        if (!armed || v < kShutGrip)
            return false;
        armed = false;
        return true;
    }
};
// What the frame says, for each of the words. loaded and spare as the mod counts them (its hidden round off); -1 not known: then never a word.
struct EmptyIn {
    bool play = false;             // on foot, nothing scripted, no menu, no quick-time event
    bool click = false;            // a pull on an empty gun
    int loaded = -1, spare = -1;   // of the gun in the hands
    bool freshHeld = false;        // a magazine, shell or rocket already in a hand: that one's left
    int gunHand = -1;
    bool shut[2] = {};             // that hand's grip closed afresh ...
    bool empty[2] = {};            // ... and it held nothing
    bool belly[2] = {}, rightChest[2] = {};
    bool launcherOpen = false;     // the grenade launcher under his rifle stands open and empty, so the belly gives its round ...
    int launcherSpare = -1;        // ... and has this many
    int noGrenade = -1;            // the hand whose squeeze at the left chest found none (grenades.cpp says so itself)
    int c4 = -1, claymores = -1;
    bool charge = false;           // a charge, or the C4's clacker, is in a hand: the right chest had something
    bool hadC4 = false, hadClaymores = false;  // the level gave him some
};
inline bool AskEmpty(const EmptyIn& in, Empties& e, double now) {
    if (!in.play)
        return false;
    if (in.click && in.spare == 0 && in.loaded == 0 && !in.freshHeld)
        return e.Ask(Empty::kAmmo, -1, now);
    if (in.noGrenade >= 0)
        return e.Ask(Empty::kGrenades, in.noGrenade, now);
    for (int h = 0; h < 2; ++h) {
        if (!in.shut[h] || !in.empty[h])
            continue;
        if (in.belly[h] && in.gunHand == 1 - h && (in.launcherOpen ? in.launcherSpare : in.spare) == 0 && !in.freshHeld)
            return e.Ask(Empty::kAmmo, h, now);
        const bool none = (in.hadC4 || in.hadClaymores) && (!in.hadC4 || in.c4 == 0) && (!in.hadClaymores || in.claymores == 0);
        if (in.rightChest[h] && none && !in.charge)
            return e.Ask(in.hadClaymores ? Empty::kClaymores : Empty::kC4, h, now);
    }
    return false;
}

// ---- The sign over a gun on the ground ----
// One the first mission waits for, which keeps its sign after his first: the shotgun at the jammed door, till he has had it. name: the prompt's own text id.
inline constexpr const char* kAwaited = "M1014";
inline bool Named(const char* name, const char* part) {  // (part in capitals)
    char big[96] = {};
    for (int i = 0; name && name[i] && i < 95; ++i)
        big[i] = name[i] >= 'a' && name[i] <= 'z' ? static_cast<char>(name[i] - 32) : name[i];
    return std::strstr(big, part) != nullptr;
}

// ---- Where they stand ----
constexpr float kAhead = 0.9f, kUnder = 25.0f, kBeside = 13.0f;  // m, degrees: low in front, a little to the side the gun isn't on
constexpr float kTipDegrees = 4.4f;                              // the ring across, as seen
constexpr float kWordDegrees = 0.95f;                            // a capital of NO AMMO high, as seen
constexpr float kOverHand = 0.13f;                               // m: over the hand's middle
constexpr float kSeenSide = 26.0f, kSeenDown = 24.0f;            // degrees off the middle of the view: a hand further off isn't looked at
constexpr float kNear = 0.38f;                                   // m: never nearer to the eyes
// The room's axes into the world's: a point off the head in the room (y up) as an offset off the eyes in the world. turn: the room's about the vertical.
inline void Turned(const float* room, float turn, float* world) {
    const float c = std::cos(turn), s = std::sin(turn);
    world[0] = c * room[0] + s * room[2], world[1] = room[1], world[2] = -s * room[0] + c * room[2];
}
inline float Wrapped(float a) { return std::remainder(a, 6.28318531f); }
// ... its turn, by the look of the same head in both (its back axis, z of its rows), radians.
inline float TurnBetween(const float* roomBack, const float* worldBack) {
    return Wrapped(std::atan2(worldBack[0], worldBack[2]) - std::atan2(roomBack[0], roomBack[2]));
}
struct Stand {
    bool have = false;
    float off[3] = {};       // from the middle of the eyes, in the world's axes: it goes with him as he walks, and stays where it is as he looks about
    // Low in front of the look as it comes up, and drawn after him once he has turned away from it. side: -1 left of the middle, 1 right.
    void Front(const gripicon::Camera& c, float side, double dt, bool fresh) {
        float ahead[3] = {-c.rows[6], 0.0f, -c.rows[8]}, r[3] = {c.rows[0], 0.0f, c.rows[2]};
        if (std::fabs(c.rows[7]) > 0.95f || !gripicon::Unit(ahead) || !gripicon::Unit(r))
            return;  // (straight up or down: it stays where it is)
        // (25 degrees under the middle of the view while he looks about level; no lower than 50 under the level, however far down he looks.)
        const float pitch = std::asin(std::clamp(-c.rows[7], -1.0f, 1.0f)) / gripicon::kDegree;
        const float down = std::clamp(kUnder - pitch, 5.0f, 50.0f) * gripicon::kDegree, a = side * kBeside * gripicon::kDegree;
        float want[3];
        for (int i = 0; i < 3; ++i)
            want[i] = (ahead[i] * std::cos(a) + r[i] * std::sin(a)) * std::cos(down) * kAhead;
        want[1] = -std::sin(down) * kAhead;
        Go(want, dt, fresh, 0.55f);
    }
    // Towards a place: still while it is within `slack` metres of it, eased after it once it isn't.
    void Go(const float* want, double dt, bool fresh, float slack) {
        if (fresh || !have) {
            std::memcpy(off, want, sizeof(off));
            have = true, going_ = false;
            return;
        }
        float d = 0.0f;
        for (int i = 0; i < 3; ++i)
            d += (want[i] - off[i]) * (want[i] - off[i]);
        d = std::sqrt(d);
        going_ = d > slack || (going_ && d > 0.02f);
        if (!going_)
            return;
        const float k = 1.0f - std::exp(-static_cast<float>(dt) * 5.0f);
        for (int i = 0; i < 3; ++i)
            off[i] += (want[i] - off[i]) * k;
    }

private:
    bool going_ = false;
};
inline void SeenAt(const gripicon::Camera& c, const float* off, float& side, float& up) {  // degrees off the middle of the view
    const float x = gripicon::Dot(off, c.rows), y = gripicon::Dot(off, c.rows + 3), z = -gripicon::Dot(off, c.rows + 6);
    side = std::atan2(x, z) / gripicon::kDegree, up = std::atan2(y, std::sqrt(x * x + z * z)) / gripicon::kDegree;
}
inline bool InSight(const gripicon::Camera& c, const float* off) {
    float side, up;
    SeenAt(c, off, side, up);
    return std::fabs(side) < kSeenSide && std::fabs(up) < kSeenDown;
}
// An offset off the eyes brought into what he sees: no further to the side or down than a hand he looks at, no nearer than kNear; its own distance kept.
inline void IntoSight(const gripicon::Camera& c, float* off) {
    float side = 0.0f, up = 0.0f, l = std::sqrt(gripicon::Dot(off, off));
    if (l > 0.02f)
        SeenAt(c, off, side, up);
    side = std::clamp(side, -kSeenSide, kSeenSide), up = std::clamp(up, -kSeenDown, kSeenDown), l = (std::max)(l, kNear);
    const float a = side * gripicon::kDegree, b = up * gripicon::kDegree;
    for (int i = 0; i < 3; ++i)
        off[i] = l * (c.rows[i] * std::sin(a) * std::cos(b) + c.rows[3 + i] * std::sin(b) - c.rows[6 + i] * std::cos(a) * std::cos(b));
}
// A picture standing at that offset, facing the eyes, upright: `degrees` for `units` of it.
inline gripicon::Placed PlaceOff(const gripicon::Camera& c, const float* off, float degrees, float units) {
    const float at[3] = {c.eye[0] + off[0], c.eye[1] + off[1], c.eye[2] + off[2]};
    gripicon::Placed p = gripicon::PlaceAt(c, at, 1.0f);
    if (p.ok)
        p.unit = 2.0f * p.distance * std::tan(0.5f * degrees * gripicon::kDegree) / units;
    return p;
}

}  // namespace tutorial
