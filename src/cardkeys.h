#pragma once
// Which control each card (cardshow.h) shows on each controller, and its name there. The mod's own bindings are the source (input.cpp SuggestBindings,
// xrprofiles.h): A, B, X and Y are the mod's jobs of those names, on whatever button the controller in the hand has for them (controlwords.h names them alike):
//
//             A                B          X                 Y             the left stick, its click ...
//   Frame     A, right         B, right   X, right          Y, right      stick
//   Quest     A, right         B, right   X, left           Y, left       stick
//   Pico      as the Quest
//   Index     the right A      right B    the left A        the left B    stick
//   Vive      none             none       the left menu     right menu    trackpad
//   WMR       the right pad    none       the left pad      left menu     stick
//   any other as the Quest's names, and a picture that shows the one control alone, so that it says nothing wrong of where the others are
//
// Pure: tools/cardshowtest.cpp runs it.

#include <cstdint>
#include <cstring>

#include "cardshow.h"

namespace cardkeys {

using cardshow::Act;
constexpr int kActs = static_cast<int>(Act::kCount);

enum class Family : int { kFrame, kQuest, kIndex, kPico, kVive, kMixed, kPlain, kCount };
constexpr int kFamilies = static_cast<int>(Family::kCount);
inline const char* FamilyName(Family f) {
    static constexpr const char* kNames[kFamilies] = {"the Steam Frame's", "the Quest's", "the Index's", "the Pico's", "the Vive wands", "Windows Mixed Reality's", "a plain one"};
    return f < Family::kCount ? kNames[static_cast<int>(f)] : "?";
}
// By the profile's path as the runtime gives it. False: no profile (the controller asleep): the last one known stays.
inline bool FamilyOf(const char* profile, Family& f) {
    if (!profile || std::strncmp(profile, "/interaction_profiles/", 22) != 0)
        return false;
    const auto has = [&](const char* part) { return std::strstr(profile + 22, part) != nullptr; };
    f = has("valve/frame_controller")          ? Family::kFrame
        : has("valve/index_controller")        ? Family::kIndex
        : has("/touch_")                       ? Family::kQuest  // (oculus/touch_controller, Meta's touch_controller_plus, touch_plus_controller, _pro ...)
        : has("bytedance/pico")                ? Family::kPico
        : has("htc/vive_controller")           ? Family::kVive
        : has("microsoft/motion_controller")   ? Family::kMixed
                                               : Family::kPlain;  // (the Reverb G2, the Vive Cosmos and Focus 3, the simple one, any other)
    return true;
}

// What is worked, where it is on the controller, and how.
enum class Part : uint8_t { kNone, kStick, kPad, kTrigger, kGrip, kFaceA, kFaceB, kFaceX, kFaceY, kMenu, kThumb, kHead };
enum class How : uint8_t { kPress, kHold, kMove, kFlickLeft, kFlickRight, kFlickDown, kHoldDown, kPush, kPull };  // kPush, kPull: held, and both hands go away from the face, or to it
struct Key {
    Part part = Part::kNone;
    How how = How::kPress;
    bool left = false, both = false;
    char letter = 0;             // on a face button's cap
    const char* name = "";       // before the words: "PRESS Y", "LEFT STICK"
};
inline Key KeyOf(Family f, Act a) {
    Key k;
    const auto put = [&](Part part, How how, bool left, const char* name, char letter = 0) { k.part = part, k.how = how, k.left = left, k.name = name, k.letter = letter; };
    const bool pad = f == Family::kVive, frame = f == Family::kFrame, index = f == Family::kIndex, mixed = f == Family::kMixed;
    const Part stick = pad ? Part::kPad : Part::kStick;
    const bool hold = a == Act::kHoldA || a == Act::kHoldB || a == Act::kHoldX || a == Act::kHoldY;
    const How press = hold ? How::kHold : How::kPress;
    switch (a) {
    case Act::kLeftStickMove: put(stick, How::kMove, true, pad ? "LEFT PAD" : "LEFT STICK"); break;
    // (The wands' right pad turns only while it is pressed at its edge: xrprofiles.h PadTurn.)
    case Act::kRightStickMove: put(stick, How::kMove, false, pad ? "PRESS RIGHT PAD" : "RIGHT STICK"); break;
    case Act::kLeftTrigger: put(Part::kTrigger, How::kPress, true, "LEFT TRIGGER"); break;
    case Act::kRightTrigger: put(Part::kTrigger, How::kPress, false, "RIGHT TRIGGER"); break;
    case Act::kLeftGrip: put(Part::kGrip, How::kPress, true, "LEFT GRIP"); break;
    case Act::kRightGrip: put(Part::kGrip, How::kPress, false, "RIGHT GRIP"); break;
    case Act::kBothGrips: put(Part::kGrip, How::kPress, false, "BOTH GRIPS"), k.both = true; break;
    case Act::kLeftStickClick: put(stick, How::kPress, true, pad ? "PRESS LEFT PAD" : "PRESS LEFT STICK"); break;
    case Act::kRightStickClick: put(stick, How::kPress, false, pad ? "PRESS RIGHT PAD" : "PRESS RIGHT STICK"); break;
    case Act::kLeftStickFlickLeft: put(stick, How::kFlickLeft, true, pad ? "FLICK LEFT PAD LEFT" : "FLICK LEFT STICK LEFT"); break;
    case Act::kLeftStickFlickRight: put(stick, How::kFlickRight, true, pad ? "FLICK LEFT PAD RIGHT" : "FLICK LEFT STICK RIGHT"); break;
    case Act::kLeftStickFlickDown: put(stick, How::kFlickDown, true, pad ? "FLICK LEFT PAD DOWN" : "FLICK LEFT STICK DOWN"); break;
    case Act::kLeftStickHoldDown: put(stick, How::kHoldDown, true, pad ? "HOLD LEFT PAD DOWN" : "HOLD LEFT STICK DOWN"); break;
    case Act::kButtonA:
    case Act::kHoldA:
        if (mixed)
            put(Part::kPad, press, false, hold ? "HOLD RIGHT PAD" : "PRESS RIGHT PAD");
        else if (index)
            put(Part::kFaceA, press, false, hold ? "HOLD RIGHT A" : "PRESS RIGHT A", 'A');
        else if (!pad)
            put(Part::kFaceA, press, false, hold ? "HOLD A" : "PRESS A", 'A');
        break;
    case Act::kButtonB:
    case Act::kHoldB:
        if (index)
            put(Part::kFaceB, press, false, hold ? "HOLD RIGHT B" : "PRESS RIGHT B", 'B');
        else if (!pad && !mixed)
            put(Part::kFaceB, press, false, hold ? "HOLD B" : "PRESS B", 'B');
        break;
    case Act::kButtonX:
    case Act::kHoldX:
        if (pad)
            put(Part::kMenu, press, true, hold ? "HOLD LEFT MENU" : "PRESS LEFT MENU");
        else if (mixed)
            put(Part::kPad, press, true, hold ? "HOLD LEFT PAD" : "PRESS LEFT PAD");
        else if (index)
            put(Part::kFaceA, press, true, hold ? "HOLD LEFT A" : "PRESS LEFT A", 'A');
        else
            put(frame ? Part::kFaceX : Part::kFaceA, press, !frame, hold ? "HOLD X" : "PRESS X", 'X');  // (a Quest's X is its left controller's A)
        break;
    case Act::kButtonY:
    case Act::kHoldY:
        if (pad)
            put(Part::kMenu, press, false, hold ? "HOLD RIGHT MENU" : "PRESS RIGHT MENU");
        else if (mixed)
            put(Part::kMenu, press, true, hold ? "HOLD LEFT MENU" : "PRESS LEFT MENU");
        else if (index)
            put(Part::kFaceB, press, true, hold ? "HOLD LEFT B" : "PRESS LEFT B", 'B');
        else
            put(frame ? Part::kFaceY : Part::kFaceB, press, !frame, hold ? "HOLD Y" : "PRESS Y", 'Y');
        break;
    case Act::kThumbUp: put(Part::kThumb, How::kPress, false, "THUMBS UP"); break;
    // (The crouch, and held the prone. The wands' pad is pressed at its bottom for them.)
    case Act::kRightStickDown: put(stick, How::kFlickDown, false, pad ? "PRESS RIGHT PAD DOWN" : "RIGHT STICK DOWN"); break;
    case Act::kRightStickHoldDown: put(stick, How::kHoldDown, false, pad ? "HOLD RIGHT PAD DOWN" : "HOLD RIGHT STICK DOWN"); break;
    case Act::kTurnHead: put(Part::kHead, How::kMove, false, "TURN YOUR HEAD"); break;
    // (What it is for stands first here: a deed of two hands has no button's name.)
    case Act::kSitBack: put(Part::kGrip, How::kPush, false, "SIT BACK IN THE TANK"), k.both = true; break;
    case Act::kSitIn: put(Part::kGrip, How::kPull, false, "BACK TO THE FULL VIEW"), k.both = true; break;
    default: break;
    }
    return k;
}
// The controller has a button for it (the wands have none for A and B, Windows Mixed Reality's none for B): else no card.
inline bool Has(Family f, Act a) { return KeyOf(f, a).part != Part::kNone; }

inline const char* ActName(Act a) {
    static constexpr const char* kNames[kActs] = {"none", "left stick", "right stick", "left trigger", "right trigger", "left grip", "right grip", "both grips",
        "left stick click", "right stick click", "left stick flicked left", "left stick flicked right", "left stick flicked down", "left stick held down",
        "A", "B", "X", "Y", "A held", "B held", "X held", "Y held", "thumb up", "turn the head", "right stick down", "right stick held down", "both grips pushed away", "both grips pulled near"};
    return a >= Act::kNone && a < Act::kCount ? kNames[static_cast<int>(a)] : "?";
}

// Words for each to be looked at with: the test's (weapon.txt "cardtest") and the sheets'.
inline const char* Sample(Act a) {
    static constexpr const char* kWords[kActs] = {"", "DRIVE", "TURN THE GUN", "ZOOM", "FIRE", "HOLD ON", "HOLD ON", "HOLD THE GUN", "BOOST", "THERMAL VIEW", "SELECT GUN",
        "SELECT MISSILE", "SELECT BOMB", "BRAKE", "CHANGE GUN", "GO BACK", "MAGAZINE", "CLOSE CANOPY", "CLIMB OUT", "MENU", "RELOAD", "HELMET ON", "TAKE OFF",
        "LOOK LEFT, LOOK RIGHT", "CROUCH", "LIE DOWN", "HOLD BOTH GRIPS BESIDE YOUR FACE, PUSH AWAY", "GRIP THE SCREEN'S SIDES, PULL IT TO YOUR FACE"};
    return a >= Act::kNone && a < Act::kCount ? kWords[static_cast<int>(a)] : "";
}

// Where the head turns by the card's words: LOOK LEFT, LOOK RIGHT; with both, or neither, to both sides. -1, 1 or 0.
inline int SideOf(const char* words) {
    const bool l = words && std::strstr(words, "LEFT"), r = words && std::strstr(words, "RIGHT");
    return l == r ? 0 : l ? -1 : 1;
}

}  // namespace cardkeys
