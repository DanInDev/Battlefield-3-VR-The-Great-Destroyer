#pragma once
// Every prompt and tip of the campaign names the VR control instead of a PC key (weapon.txt "controlwords 1", the default since 2026-12-23, kOnByDefault; 0 off): "1", "C",
// "W", "LEFT CTRL" or "RMB" mean nothing to a player with no keyboard. The rest of gripprompts.h's work, on top of it: its GRIP and TRIGGER stand where
// they are right (with "controlwords 1" they're on whatever "gripprompts" says) and one table (ControlAt) says the others.
//
// The words go by the action behind the prompt (the game's own EntryInputActionEnum, both builds alike) and by the place the player is in, never by the
// letter the game would show: a key the player moved in the options, or took away, gives the same word. What each control does where is read from the
// mod's own code, named at each row; docs/research/prompt-words.md is the whole list: every prompt and tip of the campaign's levels, its text, its word.
//
// Where the words go in (addresses of the original build; kPlaces has the 2026-12-10 update's beside them), besides gripprompts.h's own places:
//   0093B1EA  the prompt in the world asks its key's name and reads it through the answer's own pointer, not the string it lent: the answer is a constant
//             of the mod's (OnName), so a prompt remade each frame asks the game's memory for nothing, and a word of any length has room. The game copies it
//             into the prompt's own 128 bytes (0093AEB0) and its clip sizes the box to the text (InteractionTag; 23 wide at least), what's right of it after.
//   0093B21A  whether that prompt says HOLD or PRESS before the box: the flag only picks the word (the clip's HoldButton), so it's put right for the
//             control (HoldShown): prone is the stick held down, a crouch a flick of it, whatever the pad's or the keyboard's way is.
//   00926FA7  the ammunition's reload hint, likewise read through the answer.
//   00931930  a tip built (thiscall, two words: the second's +0x28 the message's data): its first row's text (+0x0C) and action (+0x1C), the others' behind
//             +0x10. It asks 00930560 for each row's key in that order; the row's text id is told by it, for the few whose action isn't what they mean.
//   0040CBF0  the game's own string's assign: a tip's word past its string's room goes in through it (a tip is built once as it comes, not each frame).
//   The tip's clip (TooltipMessage) sizes each box to its text and hangs from its right end: a longer word moves its left edge out.
// The loading screen's hints that name a control in their sentence (three in the campaign) are answered whole by the interface's translator, only where the
// text it found is the very English one they were written for: another language keeps its own.
// This header is the rules alone, no call of the game's: tools/controlwordstest.cpp runs it and checks kPlaces against both images. controlwords.cpp hooks.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "gamebuild.h"
#include "gripprompts.h"
#include "qtelist.h"
#include "weaponwords.h"

namespace controlwords {

constexpr bool kOnByDefault = true;  // no "controlwords" line in weapon.txt

// weapon.txt's whole text before its reader goes line by line: "controlwords 0" off, "1" on, "2" on with every prompt said in the log as it comes, those
// left alone too. No line: the default; no number: on. The last line stands. Its lines are blanked out, so no other word of the reader's finds itself in
// them. No text (no file): the default.
inline int TakeLines(char* text) {
    int mode = kOnByDefault ? 1 : 0;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "controlwords")) {
            at += std::strlen("controlwords");
            while (*at == ' ' || *at == '\t')
                ++at;
            mode = *at == '0' ? 0 : *at == '2' ? 2 : 1;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    return mode;
}

// ---- The places ----
enum class Place : int {
    kFoot = 0,  // on foot, his own soldier and gun (a ride with them too)
    kJetBack,   // the jet's back seat (jetseat::Kind::kBack)
    kPod,       // its targeting pod's seat (jetseat::Kind::kPod)
    kTank,      // driving the tank (tankrun::Driving)
    kGun,       // a mounted gun by the hands (mountseat::Seated, weapon.txt "mountgun 1")
    kSeat,      // any other seat: the roof gun without that, the tank's drone
    kCount
};
constexpr int kPlaceKinds = static_cast<int>(Place::kCount);
inline const char* PlaceName(Place p) {
    static constexpr const char* kNames[kPlaceKinds] = {"on foot", "the jet's back seat", "the jet's pod", "the tank", "a mounted gun", "another seat"};
    return p < Place::kCount ? kNames[static_cast<int>(p)] : "?";
}
// jet: jetseat::Kind (0 none, 1 the back seat, 2 the pod); onFoot: input::OnFoot (1, 0, -1 not known).
inline Place PlaceOf(int jet, bool tank, bool gun, bool vehicle, int onFoot) {
    return jet == 1 ? Place::kJetBack : jet == 2 ? Place::kPod : tank ? Place::kTank : gun ? Place::kGun : vehicle || onFoot == 0 ? Place::kSeat : Place::kFoot;
}

// ---- The game's actions (EntryInputActionEnum) ----
enum Action : int {
    kThrottle = 0, kStrafe = 1, kBrake = 2, kSwitchPrimaryInventory = 3, kYaw = 4, kPitch = 5, kRoll = 6, kFire = 7, kCameraPitch = 8, kCameraYaw = 9,
    kFireCountermeasure = 10, kZoom = 11, kJump = 12, kChangePose = 13, kProne = 14, kReload = 15, kSelectWeapon1 = 16, kSelectWeapon2 = 17,
    kSelectWeapon3 = 18, kSelectWeapon5 = 20, kSelectWeapon7 = 22, kSwitchPrimaryWeapon = 25, kDynamicGadget1 = 28, kDynamicGadget2 = 29, kMeleeAttack = 30,
    kThrowGrenade = 31, kSprint = 32, kInteract = 35, kToggleCamera = 38, kWeaponLight = 40, kClutch = 42, kBreathControl = 45,
    kActionCount = 0x3C  // (0x3C to 0x41 the quick-time six: gripprompts.h's; 0x80 no input: a row with no box)
};

// ---- The controls ----
enum Control : uint8_t {
    kAsIs = 0,     // not the table's: the game's own key stays
    kNothing,      // no control of the mod's does it there
    kTrigger,      // the trigger of the hand the gun is in
    kRightTrigger, kLeftTrigger,
    kLeftStick, kLeftStickUp, kLeftStickDown, kLeftStickLeft, kLeftStickRight, kLeftStickClick,
    kRightStick, kRightStickDown, kRightStickHeldDown, kRightStickClick,
    kMagazine,     // X
    kMagazineHeld,
    kUse,          // Y
    kSwitch,       // Y held: the other gun, the launcher
    kA,            // the right A
    kGrip,
    kToTheEye,     // the gun, the launcher's sight brought up to the eye: there's no aim button
    kGrenade,      // a grip at the left chest
    kKnife,        // a grip at the left ribs
    kLight,        // the free hand's trigger at the gun's own light
    kControlCount
};

// The controllers whose buttons have other names (input.cpp's SuggestBindings, xrprofiles.h): the profile's path as the runtime gives it. Any other profile
// is mapped as the Touch's.
enum class Family : int { kTouch = 0, kIndex, kFrame, kMixed, kVive, kCount };
constexpr int kFamilies = static_cast<int>(Family::kCount);
inline const char* FamilyName(Family f) {
    static constexpr const char* kNames[kFamilies] = {"the Touch's names", "the Index's names", "the Frame's names", "Windows Mixed Reality's names",
                                                      "the Vive wands' names"};
    return f < Family::kCount ? kNames[static_cast<int>(f)] : "?";
}
// False: no profile (the controller asleep): the last one known stays.
inline bool FamilyOf(const char* profile, Family& f) {
    if (!profile || std::strncmp(profile, "/interaction_profiles/", 22) != 0)
        return false;
    const char* const p = profile + 22;
    f = std::strcmp(p, "valve/index_controller") == 0       ? Family::kIndex
        : std::strcmp(p, "valve/frame_controller") == 0     ? Family::kFrame
        : std::strcmp(p, "microsoft/motion_controller") == 0 ? Family::kMixed
        : std::strcmp(p, "htc/vive_controller") == 0        ? Family::kVive
                                                            : Family::kTouch;
    return true;
}

// The words, as each controller has them: Latin capitals, in the fonts of every language the game ships (its own key names are). Not translated, as
// gripprompts.h's aren't.
constexpr const char* kNoControl = "NOT IN VR";
inline constexpr const char* kWords[kControlCount][kFamilies] = {
    // the Touch and all mapped as it, the Index, the Frame, Windows Mixed Reality, the Vive's wands
    {nullptr, nullptr, nullptr, nullptr, nullptr},                                                                            // kAsIs
    {kNoControl, kNoControl, kNoControl, kNoControl, kNoControl},                                                             // kNothing
    {"TRIGGER", "TRIGGER", "TRIGGER", "TRIGGER", "TRIGGER"},                                                                  // kTrigger
    {"RIGHT TRIGGER", "RIGHT TRIGGER", "RIGHT TRIGGER", "RIGHT TRIGGER", "RIGHT TRIGGER"},                                    // kRightTrigger
    {"LEFT TRIGGER", "LEFT TRIGGER", "LEFT TRIGGER", "LEFT TRIGGER", "LEFT TRIGGER"},                                         // kLeftTrigger
    {"LEFT STICK", "LEFT STICK", "LEFT STICK", "LEFT STICK", "LEFT PAD"},                                                     // kLeftStick
    {"LEFT STICK UP", "LEFT STICK UP", "LEFT STICK UP", "LEFT STICK UP", "LEFT PAD UP"},                                      // kLeftStickUp
    {"LEFT STICK DOWN", "LEFT STICK DOWN", "LEFT STICK DOWN", "LEFT STICK DOWN", "LEFT PAD DOWN"},                            // kLeftStickDown
    {"LEFT STICK LEFT", "LEFT STICK LEFT", "LEFT STICK LEFT", "LEFT STICK LEFT", "LEFT PAD LEFT"},                            // kLeftStickLeft
    {"LEFT STICK RIGHT", "LEFT STICK RIGHT", "LEFT STICK RIGHT", "LEFT STICK RIGHT", "LEFT PAD RIGHT"},                       // kLeftStickRight
    {"LEFT STICK CLICK", "LEFT STICK CLICK", "LEFT STICK CLICK", "LEFT STICK CLICK", "LEFT PAD CLICK"},                       // kLeftStickClick
    {"RIGHT STICK", "RIGHT STICK", "RIGHT STICK", "RIGHT STICK", "RIGHT PAD"},                                                // kRightStick
    {"RIGHT STICK DOWN", "RIGHT STICK DOWN", "RIGHT STICK DOWN", "RIGHT STICK DOWN", "RIGHT PAD DOWN"},                       // kRightStickDown
    {"HOLD RIGHT STICK DOWN", "HOLD RIGHT STICK DOWN", "HOLD RIGHT STICK DOWN", "HOLD RIGHT STICK DOWN", "HOLD RIGHT PAD DOWN"},  // kRightStickHeldDown
    {"RIGHT STICK CLICK", "RIGHT STICK CLICK", "RIGHT STICK CLICK", "RIGHT STICK CLICK", "RIGHT PAD CLICK"},                  // kRightStickClick
    {"X", "LEFT A", "X", "LEFT PAD CLICK", "LEFT MENU"},                                                                      // kMagazine
    {"HOLD X", "HOLD LEFT A", "HOLD X", "HOLD LEFT PAD CLICK", "HOLD LEFT MENU"},                                             // kMagazineHeld
    {"Y", "LEFT B", "Y", "LEFT MENU", "RIGHT MENU"},                                                                          // kUse
    {"HOLD Y", "HOLD LEFT B", "HOLD Y", "HOLD LEFT MENU", "HOLD RIGHT MENU"},                                                 // kSwitch
    {"A", "RIGHT A", "A", "RIGHT PAD CLICK", kNoControl},                                                                     // kA (the wands bind none)
    {"GRIP", "GRIP", "GRIP", "GRIP", "GRIP"},                                                                                 // kGrip
    {"RAISE TO EYE", "RAISE TO EYE", "RAISE TO EYE", "RAISE TO EYE", "RAISE TO EYE"},                                         // kToTheEye
    {"GRIP AT LEFT CHEST", "GRIP AT LEFT CHEST", "GRIP AT LEFT CHEST", "GRIP AT LEFT CHEST", "GRIP AT LEFT CHEST"},           // kGrenade
    {"GRIP AT LEFT RIBS", "GRIP AT LEFT RIBS", "GRIP AT LEFT RIBS", "GRIP AT LEFT RIBS", "GRIP AT LEFT RIBS"},                // kKnife
    {"TRIGGER AT LIGHT", "TRIGGER AT LIGHT", "TRIGGER AT LIGHT", "TRIGGER AT LIGHT", "TRIGGER AT LIGHT"},                     // kLight
};
inline const char* Word(Control c, Family f) { return c < kControlCount && f < Family::kCount ? kWords[c][static_cast<int>(f)] : nullptr; }

// ---- The table: what answers an action in a place ----
constexpr Control ControlAt(Place p, int action) {
    switch (p) {
    case Place::kFoot:
        switch (action) {
        case kFire: return kTrigger;                    // input.cpp FireButton: the hand the gun is in
        case kZoom: return kToTheEye;                   // (input.cpp: the left trigger is no aim button with the mod's hands on; OnAction without them)
        case kJump: return kRightStickClick;            // ejectkey.h JumpMappingDown: the only jump
        case kChangePose: case kClutch: return kRightStickDown;  // stance.h: a flick (at a prompt on Left Ctrl held it holds that itself: ClutchHeld)
        case kProne: return kRightStickHeldDown;        // stance.h: down and held 0.45 s
        case kReload: return kMagazine;                 // X: a tap drops the magazine, held the game's own R
        case kSwitchPrimaryInventory: case kSwitchPrimaryWeapon: case kSelectWeapon1: case kSelectWeapon2: case kSelectWeapon5: case kDynamicGadget2:
            return kSwitch;                             // input.cpp kHoldToSwap: Y held 0.7 s; at a tip that asks for one gun, that one (SlotOfTip)
        case kDynamicGadget1: return kNothing;          // the gadget of slot 4 (the game's SoldierWeaponSwitching): no pick of the mod's goes there
        case kSelectWeapon7: case kMeleeAttack: return kKnife;  // knifehip.h
        case kThrowGrenade: return kGrenade;            // grenades.h (OnAction: nothing with it off)
        case kSprint: case kBreathControl: return kLeftStickClick;  // Left Shift, both
        case kInteract: return kUse;                    // (a grip where the grips answer: gripprompts.h, first)
        case kWeaponLight: return kNothing;             // T: on no control, but with "lightbutton" (OnAction)
        default: return kAsIs;
        }
    case Place::kJetBack:
    case Place::kPod:
        // jetseat.h RouteButtons, both seats. The zoom and the infrared are the pod's alone and only it is ever asked them: the same word a moment before
        // its seat is told.
        switch (action) {
        case kFire: return kRightTrigger;
        case kFireCountermeasure: return p == Place::kJetBack ? kLeftTrigger : kAsIs;
        case kZoom: return kLeftTrigger;
        case kToggleCamera: return kLeftStickClick;
        case kSelectWeapon1: return kLeftStickLeft;     // jetseat.h WeaponKeyOf: a flick
        case kSelectWeapon2: return kLeftStickRight;
        case kSelectWeapon3: return kLeftStickDown;
        case kSwitchPrimaryInventory: return kLeftStick;
        case kInteract: return kUse;
        default: return kAsIs;
        }
    case Place::kTank:
        // tankseat.h RouteButtons, tankrun::Sticks.
        switch (action) {
        case kFire: return kRightTrigger;
        case kFireCountermeasure: return kNothing;      // (this tank has no smoke of the player's: docs/research/tank.md)
        case kThrottle: return kLeftStickUp;
        case kBrake: return kLeftStickDown;
        case kYaw: case kStrafe: return kLeftStick;
        case kRoll: case kPitch: case kCameraYaw: case kCameraPitch: return kRightStick;
        case kSelectWeapon1: case kSelectWeapon2: case kSwitchPrimaryWeapon: case kSwitchPrimaryInventory: return kA;  // the cannon, the coax and back
        case kSprint: return kLeftStickClick;           // the boost, one click (tankboost.h)
        case kToggleCamera: return kRightStickClick;    // the thermal camera
        case kZoom: return kLeftTrigger;                // tankzoom.h, while held
        case kReload: return kMagazineHeld;
        case kInteract: return kUse;
        default: return kAsIs;
        }
    case Place::kGun:   // mountgun.h FireStep: either trigger, its grip on the handle; Quiet: every other button but use does nothing there
    case Place::kSeat:
        switch (action) {
        case kFire: return kTrigger;
        case kZoom: return kNothing;                    // mountgun.h kZoom: held quiet
        case kInteract: return kUse;                    // (the drone's strike too)
        case kReload: return p == Place::kSeat ? kMagazine : kNothing;  // (mountgun.h kReloadKey: X quiet at a mounted gun's handles only)
        case kSprint: case kBreathControl: return p == Place::kSeat ? kLeftStickClick : kNothing;
        case kFireCountermeasure: case kToggleCamera: case kChangePose: case kProne: case kClutch: case kWeaponLight: case kDynamicGadget1:
            return kNothing;                            // (input.cpp: the flares' and the camera's keys only from the jet and the tank, no stance in a seat)
        case kJump: case kSwitchPrimaryInventory: case kSwitchPrimaryWeapon: case kSelectWeapon1: case kSelectWeapon2: case kSelectWeapon3:
        case kSelectWeapon5: case kSelectWeapon7: case kDynamicGadget2: case kMeleeAttack: case kThrowGrenade:
            return p == Place::kGun ? kNothing : kAsIs;  // (another seat's: not known, and no prompt of the campaign's asks one)
        default: return kAsIs;                          // (moving and looking: no prompt of the campaign's asks one there)
        }
    default:
        return kAsIs;
    }
}
struct Table {
    Control at[kPlaceKinds][kActionCount] = {};
};
constexpr Table MakeTable() {
    Table t;
    for (int p = 0; p < kPlaceKinds; ++p)
        for (int a = 0; a < kActionCount; ++a)
            t.at[p][a] = ControlAt(static_cast<Place>(p), a);
    return t;
}
inline constexpr Table kTable = MakeTable();  // (made by the compiler: a prompt's word is one read of it)

// What of the player's settings the words need beyond gripprompts::Answers (controlwords.cpp's OnFrame).
struct Has {
    bool hands = true;     // the mod's own hands are on (hands::On)
    bool grenades = true;  // ... and grenades by hand (grenades::On)
    bool light = false;    // the free hand's trigger at the gun's light presses T (lightbutton.h, in a build that has it, and on)
    bool tankZoom = true;  // the tank's left trigger is its zoom (weapon.txt "tankzoom"; 0: the smoke's key, as before)
};
inline Control OnAction(Place p, int action, const Has& has) {
    if (action < 0 || action >= kActionCount || p >= Place::kCount)
        return kAsIs;
    const Control c = kTable.at[static_cast<int>(p)][action];
    if (action == kWeaponLight && p == Place::kFoot && has.light)
        return kLight;
    if (p == Place::kTank && !has.tankZoom && (action == kZoom || action == kFireCountermeasure))
        return action == kZoom ? kNothing : kLeftTrigger;
    if (c == kToTheEye && !has.hands)
        return kLeftTrigger;  // (the game's own aim, as it was)
    if (c == kGrenade && !has.grenades)
        return kNothing;
    return c;
}

// ---- The prompt in the world ----
// What answers it; kAsIs: the game's own key stays. a: "on" whatever weapon.txt's "gripprompts" says.
inline Control TagControl(const gripprompts::Tag& t, const gripprompts::Answers& a, Place p, const Has& has) {
    namespace gp = gripprompts;
    if (t.icon == gp::kIconUse && t.kind != usepoint::kFlagKind && t.action == kFire && p != Place::kFoot)
        return OnAction(p, kFire, has);  // (a seat's own trigger, by its side)
    if (const char* word = gp::TagWord(t, a))
        return word[0] == 'G' ? kGrip : kTrigger;  // (its two words)
    switch (t.icon) {
    case gp::kIconUse:
        return t.kind == usepoint::kFlagKind ? kAsIs : OnAction(p, t.action, has);
    case gp::kIconVehicle:
        return kUse;
    case gp::kIconGun:
    case gp::kIconGun2:
        return kMagazineHeld;  // (the game's own pickup)
    default:
        return kAsIs;
    }
}
// Whether it says HOLD (else PRESS) before the box: the control's own way, else the game's. On foot X, Y (as the other gun's) and the stick for prone are
// held; the crouch is a flick of the stick, though its key is held (Left Ctrl, 1 s: stance.h holds it).
inline bool HoldShown(const gripprompts::Tag& t, Control c, Place p) {
    if (p != Place::kFoot)
        return t.hold || c == kMagazineHeld;  // (the tank's reload: tankseat.h, X held)
    return c == kMagazine || c == kMagazineHeld || c == kSwitch || c == kRightStickHeldDown ? true : c == kRightStickDown && t.action == kClutch ? false : t.hold;
}
// ... so the box doesn't say it a second time.
constexpr Control AfterHold(Control c) { return c == kMagazineHeld ? kMagazine : c == kSwitch ? kUse : c == kRightStickHeldDown ? kRightStickDown : c; }
inline const char* TagText(const gripprompts::Tag& t, const gripprompts::Answers& a, Place p, const Has& has, Family f) {
    return Word(AfterHold(TagControl(t, a, p, has)), f);
}

// ---- A tip's row ----
// The rows whose action isn't what they mean: the text id's own control.
struct Meant {
    const char* sid;
    int action;
    Control control;
};
inline constexpr Meant kMeant[] = {
    {"ID_H_MES_SP_FINALE_FIRE", kZoom, kTrigger},                 // the train's "FIRE", asked with the aim button
    {"ID_H_MES_SP_FINALE_HOLD_TO_PICKUP_WEAPON", kReload, kGrip},  // "TO PICK UP WEAPON": a gun on the floor is taken by hand
};
// A tip of a seat's own comes as the seat is taken, perhaps a moment before it's told: its text id says which seat it is for.
inline Place PlaceOfTip(Place now, const char* sid) {
    if (!sid || (now != Place::kFoot && now != Place::kSeat))
        return now;
    if (std::strncmp(sid, "ID_H_MES_SP_TANK_", 17) == 0)
        return Place::kTank;
    if (std::strncmp(sid, "ID_H_MES_SP_JET_", 16) == 0)
        return Place::kJetBack;
    return std::strcmp(sid, "ID_H_MES_SP_EARTHQUAKE2_ZOOM_GUN") == 0 ? Place::kSeat : now;
}
// What answers a row; kAsIs: the game's own key stays (0x80, no input: a row with no box).
inline Control HintControl(int action, const char* sid, const gripprompts::Answers& a, Place now, const Has& has) {
    if (action >= gripprompts::kActionQuickTime && action <= gripprompts::kActionQuickTimeLast)
        return gripprompts::HintWord(action, a) ? kGrip : kAsIs;
    if (action < 0 || action >= kActionCount)
        return kAsIs;
    if (sid)
        for (const Meant& m : kMeant)
            if (m.action == action && std::strcmp(m.sid, sid) == 0)
                return m.control == kGrip && !a.guns ? kMagazineHeld : m.control;
    const Place p = PlaceOfTip(now, sid);
    if (p == Place::kFoot && action == kInteract && gripprompts::HintWord(action, a))
        return kGrip;
    return OnAction(p, action, has);
}
inline const char* HintText(int action, const char* sid, const gripprompts::Answers& a, Place now, const Has& has, Family f) {
    return Word(HintControl(action, sid, a, now, has), f);
}
// The ammunition's reload hint: a box alone, no HOLD before it, so the word says it itself: X on foot, HOLD X driving the tank.
inline const char* ReloadText(Place p, const Has& has, Family f) { return Word(OnAction(p, kReload, has), f); }

// ---- Y held at a tip that asks for one gun ----
// The slot whose key a tip on foot asks for (the game's SoldierWeaponSwitching: its direct picks 1, 2 and 5, and the pad's pick of the last); -1: none. The
// levels show such a tip only with that gun carried and another one up. Y held goes from gun to gun, and with three carried not always to that one first
// (slotkeys.h SwapSlot: Operation Guillotine's plaza, from the 870 to the M4A1 while the tip asks for the Javelin), so while the tip is up Y held raises
// the very gun it names (input.cpp PickAsked).
constexpr int SlotOfTip(int action) {
    return action == kSelectWeapon1 ? 0 : action == kSelectWeapon2 ? 1 : action == kSelectWeapon5 || action == kDynamicGadget2 ? 5 : -1;
}
constexpr unsigned long long kTipUpMs = 6000;  // such a tip stands 5 s (its DisplayTime in every level), and Y held from its last second on counts too
// slot: the last such tip's, sinceMs after it came up; gameSlot: the gun up now. -1: Y held as ever.
constexpr int TipPick(int slot, unsigned long long sinceMs, int gameSlot) { return slot >= 0 && sinceMs < kTipUpMs && gameSlot != slot ? slot : -1; }

// ---- The quick-time box of a plain jump ----
// The Great Destroyer's jump onto the train (SP_Finale's Street_SCM F0932DC8) shows the quick-time box, SPACE, with play's own Jump awaited behind it and no
// quick-time event's key. The grips answer play's own keys only in a scripted moment (qtelist.h Gated), so there it is the right stick's click that jumps.
// Every other quick-time box of the campaign on SPACE has a quick-time trigger behind it, alone or beside play's.
constexpr uint32_t kJumpClimb = 0x40;  // (qtelist.h: the quick-time events' own SPACE)
constexpr unsigned long long kJumpBoxMs = 15000;
struct JumpBox {
    bool stick = false;         // the last box was the stick's
    unsigned long long at = 0;  // ... last borne out then
};
// Asked as the box's text is (at its start, and again as it turns to its success or its failure, the trigger gone by then: the word stays). scripted: a
// cutscene's; gripsJump: the grips answer the game's jump prompts too (weapon.txt "jumpgrips").
inline Control JumpWord(JumpBox& box, const qtelist::List& live, bool scripted, bool gripsJump, unsigned long long now) {
    bool jump = false, quick = false;
    if (live.status == qtelist::Status::kOk)
        for (int i = 0; i < live.count; ++i)
            jump |= live.at[i].action == static_cast<uint32_t>(kJump), quick |= live.at[i].action == kJumpClimb;
    if (scripted || gripsJump || quick)
        box.stick = false;
    else if (jump)
        box = {true, now};
    else if (box.stick && now - box.at >= kJumpBoxMs)
        box.stick = false;
    return box.stick ? kRightStickClick : kGrip;
}

// Whether a name the game wrote is a string of its own as it should be, an empty one (a key taken away: its one static zero) with them: its assign may
// write a longer word there.
inline bool Whole(const gripprompts::GameString& s) {
    const auto b = reinterpret_cast<uintptr_t>(s.begin), e = reinterpret_cast<uintptr_t>(s.end), r = reinterpret_cast<uintptr_t>(s.room);
    return b && e >= b && r > e && r - b <= 4096;
}

// ---- The loading screen's sentences ----
struct Sentence {
    const wchar_t* id;
    const wchar_t* english;  // the game's own text: another there (another language) stays
    const wchar_t* words[kFamilies];
};
inline constexpr const wchar_t* kEquip = L"Equip weapons by walking close to them and squeezing the grip.";
inline constexpr const wchar_t* kPause = L"You can always hold B to access your objectives menu for more information.";
inline constexpr const wchar_t* kPauseIndex = L"You can always hold the right B to access your objectives menu for more information.";
inline constexpr Sentence kSentences[] = {
    {L"ID_M_HINT_SP10", L"Equip weapons by walking close to them and holding RELOAD.", {kEquip, kEquip, kEquip, kEquip, kEquip}},
    // (pausemenu.h: B held 1.5 s; Windows Mixed Reality's and the Vive's controllers have no B.)
    {L"ID_M_HINT_SP16", L"You can always press Pause to access your objectives menu for more information.", {kPause, kPauseIndex, kPause, nullptr, nullptr}},
    {L"ID_M_HINT_SPQB03", L"You can always press pause to access your objectives menu for more information.", {kPause, kPauseIndex, kPause, nullptr, nullptr}},
};
inline bool SameWide(const wchar_t* a, const wchar_t* b) {
    if (!a || !b)
        return false;
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}
// The sentence a text id is, or null. The first letters turn nearly every other id away.
inline const Sentence* SentenceOf(const wchar_t* id) {
    if (!id || id[0] != L'I' || id[1] != L'D' || id[2] != L'_' || id[3] != L'M' || id[4] != L'_' || id[5] != L'H' || id[6] != L'I')
        return nullptr;
    for (const Sentence& s : kSentences)
        if (SameWide(id, s.id))
            return &s;
    return nullptr;
}
// What it says instead of the text the game found for it (now), or null: that text stays.
inline const wchar_t* SentenceText(const Sentence& s, const wchar_t* now, const gripprompts::Answers& a, Family f) {
    if (f >= Family::kCount || !SameWide(now, s.english) || (s.words[0] == kEquip && !a.guns))
        return nullptr;
    return s.words[static_cast<int>(f)];
}

// ---- The places in both builds, beside gripprompts.h's: one that isn't as read, and nothing of this is on ----
enum : int {
    kTipAt, kTipFirstAt, kTipActionAt, kTipMoreAt, kTipMoreActionAt, kTagReadsAt, kTagHoldAt, kTipAskedAt, kNothingShownAt, kReloadReadsAt, kAssignAt,
    kPlaceCount
};
inline constexpr gripprompts::Place kPlaces[kPlaceCount] = {
    {"a tip built", 0x00931930, 0x00A0F8F0,
     "81 EC FC 00 00 00 55 56 8B E9 33 F6 39 75 7C 75 10 5E B8 10 00 00 00 5D 81 C4 FC 00 00 00 C2 08 00 8B 4D 7C 8B 01 8B 50 0C FF D2 85 C0 74 E2 8B 84 24 0C "
     "01 00 00 53 57 8B 78 28"},
    {"a tip's first text", 0x009319A6, 0x00A0F966, "8B 57 0C 52 68"},
    {"a tip's first action", 0x009319B8, 0x00A0F978, "8B 47 1C 50 8D 4C 24 5C 51 8B CD E8"},
    {"a tip's other texts", 0x00931A1E, 0x00A0F9DE, "8B 04 F0 50 68"},
    {"a tip's other actions", 0x00931A30, 0x00A0F9F0, "8B 4F 10 8B 54 F1 04 52 8D 44 24 6C 50 8B CD E8"},
    {"the world prompt's reading of its key", 0x0093B1EF, 0x00A191BF, "8B 00 83 C4 08 50 8B CB E8"},
    {"the world prompt's hold", 0x0093B21A, 0x00A191EA, "8A 4D 30 8D 54 24 50 88 8B 94 04 00 00"},
    {"a tip asked for, its answer back", 0x00933F57, 0x00A11F17, "E8 ?? ?? ?? ?? E9 65 FD FF FF"},
    {"nothing to show for a message", 0x00933CC6, 0x00A11C86, "8B F8 83 FF 10 0F 84"},  // (10h: tipsonce.h's own way out)
    {"the reload hint's reading of its key", 0x00926FAC, 0x00A04F8C, "8B 00 8B 16 8B 52 48 83 C4 08 6A 02 6A 00 50 68 1C 93 47 32"},
    {"the string's assign", 0x0040CBF0, 0x0040CBF0,
     "53 55 8B 6C 24 10 56 8B F1 8B 06 8B 4E 04 57 8B 7C 24 14 8B DD 2B DF 2B C8 3B D9 77 36 53 57 50 FF 15 ?? ?? ?? ?? 8B 3E 8B 6E 04 03 FB 83 C4 0C 3B FD 74 "
     "3B 8B C5 2B C5 40 50 55 57 FF 15 ?? ?? ?? ?? 83 C4 0C 2B FD 01 7E 04 5F 8B C6 5E 5D 5B C2 08 00 51 57 50 FF 15 ?? ?? ?? ?? 8B 4E 04 2B 0E 83 C4 0C 03 CF "
     "55 51 8B CE E8 ?? ?? ?? ?? 5F 8B C6 5E 5D 5B C2 08 00"},
};
// Calls to gripprompts.h's places (from; to one of its own).
inline constexpr gripprompts::Call kCalls[] = {
    {0x009319C3, 0x00A0F983, gripprompts::kHintAt},  // a tip's first row asks its key
    {0x00931A3F, 0x00A0F9FF, gripprompts::kHintAt},  // the others
    {0x00926FA7, 0x00A04F87, gripprompts::kNameAt},  // the reload hint
};
constexpr uint32_t kTipDataAt = 0x28;                                            // the message's data behind the tip's second word
constexpr uint32_t kTipSidAt = 0x0C, kTipRowsAt = 0x10, kTipInputAt = 0x1C;      // in it: the text id, the other rows (8 bytes each: id, action), the action
constexpr uint32_t kMostRows = 8;

inline uint32_t At(gamebuild::Build b, int place) { return gripprompts::At(b, kPlaces[place].old, kPlaces[place].now); }

template <class Read>
const char* NotAsRead(gamebuild::Build b, Read&& read, uint32_t* at = nullptr) {
    uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes], is[gamebuild::kMostBytes];
    for (const gripprompts::Place& p : kPlaces) {
        const uint32_t va = gripprompts::At(b, p.old, p.now);
        const size_t n = gamebuild::ParseHex(p.code, want, mask, sizeof(want));
        if (at)
            *at = va;
        if (!va || !n || !read(va, is, n))
            return p.what;
        for (size_t i = 0; i < n; ++i)
            if ((is[i] & mask[i]) != want[i])
                return p.what;
    }
    for (const gripprompts::Call& c : kCalls) {
        const uint32_t va = gripprompts::At(b, c.old, c.now);
        if (at)
            *at = va;
        int32_t distance = 0;
        if (!va || !read(va, is, 5) || is[0] != 0xE8)
            return "a call between them";
        std::memcpy(&distance, is + 1, 4);
        if (va + 5 + static_cast<uint32_t>(distance) != gripprompts::At(b, c.to))
            return "a call between them";
    }
    return nullptr;
}

}  // namespace controlwords
