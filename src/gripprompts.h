#pragma once
// The game's prompts name what a VR player presses (weapon.txt "gripprompts 1"; off by default, kOnByDefault): the key boxes the grips answer read GRIP
// instead of E, R, SPACE, Z or F, a quick-time event's mouse picture becomes a key box that reads GRIP, and a prompt the trigger answers reads TRIGGER.
// Nothing of the game's files is touched: the words are changed as the running game hands them to its interface, so it is the same in every language it
// ships (GRIP and TRIGGER themselves aren't translated, as the controllers' makers don't; capitals every one of its fonts has, the key names' own).
//
// Where (addresses of the original build, bf3_mem.exe; kPlaces has the 2026-12-10 update's beside them):
//   0093AF20  the prompt in the world at a door, a gun, a seat ([E] BREACH): thiscall, 12 words: the entity, its id, ..., word 6 the kind of prompt (its
//             icon: kIcon*), word 8 the key's list, word 10 whether it's a hold. It asks 0090C550 for the key's name once.
//   0090C550  a key list's name (cdecl: the string it fills in, the list): "ID_IDK_E", "ID_IDB_...", the interface translates it as it draws. The
//             string is the caller's, freed by its room (its third word): a shorter word is written over it in place, no memory asked for or given.
//   00930560  the hint rows' key name (thiscall: the string, the action): by the action alone.
//   01005D90  the interface's data set to a string (thiscall: the key's hash, the text, two words). kQteKey is the quick-time event's: "<what>;<state>",
//             the 25 texts of UI/Flow/Graph/Ingame/SP's two graphs and "Reset". The film clip picks the key box or the mouse picture by <what>.
//             Play's own Jump is shown by it too (The Great Destroyer's jump onto the train): a grip is no answer there (Box, below).
//   01756290  the interface's translator (thiscall: a record, its first word the text): while a quick-time event shows, the key name its key box
//             asks for is answered GRIP by 0142C9D0 (the record's own setter).
// This header is the rules alone, no call of the game's: tools/gripprompttest.cpp runs it, and checks kPlaces against both images. gripprompts.cpp hooks.

#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "gamebuild.h"
#include "usepoint.h"
#include "weaponwords.h"

namespace gripprompts {

constexpr bool kOnByDefault = false;  // no "gripprompts" line in weapon.txt
constexpr const char* kGrip = "GRIP";
constexpr const wchar_t* kGripWide = L"GRIP";
constexpr const char* kTrigger = "TRIGGER";

// weapon.txt's whole text: "gripprompts 0" off, "1" on, "2" on with every prompt said in the log each time it comes up, those left alone too. No line, no text or
// no number after it: the default, or on. The last line with it counts; a line with "gripprompts" in another word is not it.
inline int ModeOf(const char* text) {
    int mode = kOnByDefault ? 1 : 0;
    const char* at = text;
    while (at && (at = weaponwords::WordAt(at, "gripprompts")) != nullptr) {
        at += std::strlen("gripprompts");
        while (*at == ' ' || *at == '\t')
            ++at;
        mode = *at >= '0' && *at <= '9' ? (*at == '0' ? 0 : *at == '2' ? 2 : 1) : 1;
    }
    return mode;
}

// ---- What the player's settings let the grips answer (gripprompts.cpp's OnFrame, the drawing thread; read by the game's) ----
struct Answers {
    bool on = false;         // "gripprompts" on
    bool quickTime = false;  // the grips answer quick-time events (weapon.txt "qte", on by default)
    bool use = false;        // a prompt is used by a hand's grip (pickups.txt "use", its level 2; the game's use as read)
    bool anywhere = true;    // ... anywhere, or by reaching for it ("usereach 1"), usepoint.h's two reaches
    bool guns = false;       // guns are taken off the ground by hand (pickups at level 2)
    bool tap = false;        // a free grip's click is the interact key with no use prompt up (pickups.txt "interact")
    bool onFoot = true;      // ... on foot only, known to be (usepoint.h's TapBarOf)
    bool awake = true;       // the free hands awake (hands::FreeAwake): asleep (the train's pistol in hand, another gun, a seat) no gun is taken by hand,
                             // no free grip's click taps the key, and "usereach 1" uses nothing
};
constexpr uint32_t kOn = 1, kQuickTime = 2, kUse = 4, kAnywhere = 8, kGuns = 16, kTap = 32, kOnFoot = 64, kAwake = 128;
inline uint32_t Pack(const Answers& a) {
    return (a.on ? kOn : 0) | (a.quickTime ? kQuickTime : 0) | (a.use ? kUse : 0) | (a.anywhere ? kAnywhere : 0) | (a.guns ? kGuns : 0) | (a.tap ? kTap : 0) |
           (a.onFoot ? kOnFoot : 0) | (a.awake ? kAwake : 0);
}
inline Answers Unpack(uint32_t v) {
    return {(v & kOn) != 0, (v & kQuickTime) != 0, (v & kUse) != 0, (v & kAnywhere) != 0, (v & kGuns) != 0, (v & kTap) != 0, (v & kOnFoot) != 0,
            (v & kAwake) != 0};
}

// ---- The prompt in the world ----
// Its kind, by the icon number the game gives it.
constexpr uint32_t kIconUse = 0x79;      // a level's own use point (a door, a breach, the AT4, a seat, a knife's stab): its action in its data
constexpr uint32_t kIconVehicle = 0x09;  // a vehicle's way in
constexpr uint32_t kIconGun = 0x54;      // a gun on the ground
constexpr uint32_t kIconGun2 = 0x63;     // ... named by what lies there (the same key, the same hold)
// The use point's data (the entity's +0x14), as pickups.cpp reads it for the hands.
constexpr uint32_t kDataAt = 0x14, kRadiusAt = 0x60, kActionAt = 0x90, kKindAt = 0x98;

constexpr int kActionFire = 7, kActionReload = 15, kActionInteract = 35, kActionQuickTime = 0x3C, kActionQuickTimeLast = 0x41;

struct Tag {
    uint32_t icon = 0;
    bool hold = false;     // the prompt says to hold the key
    int action = -1;       // a use point's own (kIconUse; -1 its data not read)
    int kind = 0;          // likewise
    float radius = 0.0f;   // likewise
};

// The word for the prompt's key, or null: as the game has it.
inline const char* TagWord(const Tag& t, const Answers& a) {
    if (!a.on)
        return nullptr;
    switch (t.icon) {
    case kIconUse:
        if (t.action == kActionFire)
            return t.kind == usepoint::kFlagKind ? nullptr : kTrigger;  // (the knife's stab: the trigger always; a grip too with the knife up)
        return a.use && (a.anywhere || a.awake) && usepoint::ByHand(t.action, t.kind, t.hold ? 1.0f : 0.0f, t.radius, a.anywhere) ? kGrip : nullptr;
    case kIconVehicle:
        return a.tap && a.onFoot && a.awake && !t.hold ? kGrip : nullptr;
    case kIconGun:
    case kIconGun2:
        return a.guns && a.awake ? kGrip : nullptr;  // (a hold on the reload key there: the hand's own grip, held)
    default:
        return nullptr;
    }
}

// ---- The hint rows ----
inline const char* HintWord(int action, const Answers& a) {
    if (!a.on)
        return nullptr;
    if (action >= kActionQuickTime && action <= kActionQuickTimeLast)
        return a.quickTime ? kGrip : nullptr;
    if (action == kActionInteract)
        return a.tap && a.onFoot && a.awake ? kGrip : nullptr;
    if (action == kActionFire)
        return kTrigger;
    return nullptr;
}

// ---- The game's string (eastl's: where it starts, where it ends, where its room ends) ----
// Writes word over it in place: false (nothing written) for an empty one, one not as a string is, or too little room (a player's own key on a digit: "1").
struct GameString {
    char* begin;
    char* end;
    char* room;
};
inline bool Overwrite(GameString& s, const char* word) {
    const size_t n = word ? std::strlen(word) : 0;
    const auto b = reinterpret_cast<uintptr_t>(s.begin), e = reinterpret_cast<uintptr_t>(s.end), r = reinterpret_cast<uintptr_t>(s.room);
    if (!n || !b || e <= b || r <= e || r - b > 4096 || r - b < n + 1)
        return false;
    std::memcpy(s.begin, word, n + 1);
    s.end = s.begin + n;
    return true;
}

// ---- The quick-time event ----
constexpr uint32_t kQteKey = 0x7812E000;  // (2014502912 in the graphs)
constexpr uint32_t kQteMostMs = 30000;    // its key box's word is the grips' this long at most after "start", "mash" or "hold"
constexpr uint32_t kQteEndMs = 2000;      // ... and this long after "success" or "fail", its last text (the box flashes and goes). "Reset" is no end: the
                                          // graph sets it as the next event begins, before its first text

struct Qte {
    const char* text = nullptr;  // what the interface gets instead (null: the game's own)
    bool shown = false;          // a key box or a picture is up now
    bool grip = false;           // ... and it is to read GRIP (where a grip answers it: NextBox)
    bool closing = false;        // "success" or "fail": it is over
    int name = -1;               // which of kQteNames its key box asks for, what the interface gets instead taken in
};
constexpr const wchar_t* kQteNames[] = {L"ID_IDK_Space", L"ID_IDK_E", L"ID_IDK_Z", L"ID_IDK_F"};
constexpr int kQteSpace = 0, kQteE = 1, kQteZ = 2, kQteF = 3;
// A text of the event's data, as the game sets it.
inline Qte OnQte(const char* text, const Answers& a) {
    static constexpr const char* kStates[] = {"start", "mash", "hold", "success", "fail"};
    // The two mouse pictures, each given a key box of its own (the other keys' boxes: still two different prompts to the interface); constants, as the
    // game's own are: nothing to free, however long the interface keeps one.
    static constexpr const char* kLeft[] = {"EIAQuicktimeRightButton;start", "EIAQuicktimeRightButton;mash", "EIAQuicktimeRightButton;hold",
                                            "EIAQuicktimeRightButton;success", "EIAQuicktimeRightButton;fail"};
    static constexpr const char* kRight[] = {"EIAQuicktimeRightStick;start", "EIAQuicktimeRightStick;mash", "EIAQuicktimeRightStick;hold",
                                             "EIAQuicktimeRightStick;success", "EIAQuicktimeRightStick;fail"};
    static constexpr const char* kKeys[] = {"EIAQuicktimeDown", "EIAQuicktimeRight", "EIAQuicktimeRightStick", "EIAQuicktimeRightButton"};  // (kQteNames')
    Qte q;
    const char* semi = text ? std::strchr(text, ';') : nullptr;
    if (!semi)
        return q;  // ("Reset", an empty one: nothing up)
    int state = -1;
    for (int i = 0; i < 5; ++i)
        if (std::strcmp(semi + 1, kStates[i]) == 0)
            state = i;
    if (state < 0)
        return q;  // (nothing the graphs say: left alone)
    const auto is = [&](const char* what) { return std::strlen(what) == static_cast<size_t>(semi - text) && std::strncmp(text, what, semi - text) == 0; };
    const bool left = is("EIAQuicktimeRightTrigger"), right = is("EIAQuicktimeLeftTrigger");  // (the left mouse button's picture, the right's)
    for (int i = 0; i < 4; ++i)
        if (is(kKeys[i]))
            q.name = i;
    if (left || right)
        q.name = left ? kQteF : kQteZ;
    q.shown = q.name >= 0;
    q.closing = q.shown && state >= 3;
    q.grip = q.shown && a.on && a.quickTime;
    if (q.grip && left)
        q.text = kLeft[state];
    if (q.grip && right)
        q.text = kRight[state];
    return q;
}
// Whether a text the interface asks the translation of is that one of kQteNames.
inline bool IsQteName(const wchar_t* text, int name) {
    if (!text || name < 0 || name > 3)
        return false;
    const wchar_t* n = kQteNames[name];
    while (*n && *text == *n)
        ++text, ++n;
    return !*n && !*text;
}

// The event's box as the hooks keep it (one word for any thread: PackBox).
struct Box {
    uint64_t until = 0;  // GetTickCount64 ms: its key's name is asked till then (0: none up, or not the grips' to answer)
    int name = 0;        // which of kQteNames
    bool grip = false;   // it reads GRIP
};
inline uint64_t PackBox(const Box& b) { return b.until << 3 | static_cast<uint64_t>(b.name & 3) << 1 | (b.grip ? 1u : 0u); }
inline Box UnpackBox(uint64_t v) { return {v >> 3, static_cast<int>(v >> 1 & 3), (v & 1) != 0}; }
// The box after a text of the event's. live: the grips answer what the game awaits now (a quick-time trigger live, a fist fight, a key of theirs
// awaited: input::QteAnyLive; a scripted camera, where they answer play's own keys too). A SPACE with none of it is play's own Jump, the right stick's
// click (The Great Destroyer: the same sequence event enables the Jump trigger, no quick-time one, and shows the box; a grip presses nothing and the
// mission fails): left as the game has it. The other keys' boxes are only ever a quick-time event's. An end keeps what its box read.
inline Box NextBox(const Box& was, const Qte& q, bool live, uint64_t nowMs) {
    if (!q.shown || !q.grip)
        return {};
    if (q.closing)
        return was.until && was.grip && was.name == q.name ? Box{nowMs + kQteEndMs, q.name, true} : Box{};
    return {nowMs + kQteMostMs, q.name, q.name != kQteSpace || live};
}
// A text the interface asks the translation of: whether it's answered GRIP. b.grip is set as a SPACE box asked again has come to be the grips'.
inline bool AnswerName(Box& b, const wchar_t* text, bool live, uint64_t nowMs) {
    if (nowMs >= b.until || !IsQteName(text, b.name))
        return false;
    b.grip = b.grip || live;
    return b.grip;
}

// ---- The places, in both builds, and the code there: a build without all of it as read gets no hook at all ----
// The original build's address, the 2026-12-10 update's (each function found there whole, only the addresses inside it moved; its callers and vtable
// slots agree), and its first bytes, "??" the moved addresses'. Kept here, not in gamebuild1210.h: tools/gripprompttest.cpp checks it against both images.
struct Place {
    const char* what;
    uint32_t old, now;
    const char* code;
};
enum : int { kTagAt, kNameAt, kHintAt, kDataSetAt, kTranslateAt, kResultAt, kPlaceCount };
inline constexpr Place kPlaces[kPlaceCount] = {
    {"the world prompt", 0x0093AF20, 0x00A18EF0,
     "55 8B EC 83 E4 F0 81 EC 84 00 00 00 8B 45 24 53 56 57 8B F1 8B 4D 0C 50 51 8B CE 89 74 24 24 E8 ?? ?? ?? ?? 8B D8 8B 45 08 85 C0 0F 84 5E 04 00 00"},
    {"the key's name", 0x0090C550, 0x009EA690,
     "8B 4C 24 08 83 EC 14 33 C0 56 3B C8 0F 84 17 02 00 00 8B 11 3B 51 04 0F 84 0C 02 00 00 53 55 89 44 24 0C 57 8B 69 04 8B 39 83 F8 01 0F 94 C3"},
    {"the hint rows' key", 0x00930560, 0x00A0E520,
     "56 E8 ?? ?? ?? ?? 8B F0 33 C9 3B F1 74 2F 8B 44 24 0C 3D 80 00 00 00 74 24 50 8B CE E8 ?? ?? ?? ?? 50 8B CE E8 ?? ?? ?? ?? 8B 74 24 08 50 56 E8 ?? ?? "
     "?? ?? 83 C4 08 8B C6 5E C2 08 00"},
    {"the interface's data", 0x01005D90, 0x00D268E0,
     "83 EC 2C 53 8B 5C 24 34 56 8B F1 83 7E 28 00 57 8B 7C 24 40 74 3B 8D 4C 24 0C E8 ?? ?? ?? ?? 8D 44 24 0C 50 57 8D 4C 24 28 E8 ?? ?? ?? ?? 8B 56 28 8D "
     "4C 24 20 51 8B 4A 1C 53 E8 ?? ?? ?? ??"},
    {"the translator", 0x01756290, 0x017FE4B0,
     "81 EC 00 08 00 00 53 8B 9C 24 08 08 00 00 8B 03 56 8B F1 83 7E 10 00 0F 84 C4 00 00 00 0F B7 08 66 83 F9 49 75 77 66 83 78 02 44 75 70 66 83 78 04 5F "
     "75 69 57 50"},
    {"the translator's answer", 0x0142C9D0, 0x014D4D50,
     "55 8B 6C 24 08 56 8B F1 85 ED 74 39 53 8B 5C 24 14 57 83 FB FF 75 0B 55 E8 ?? ?? ?? ?? 83 C4 04 8B D8 8B 4E 04 8D 7B 01 57 E8 ?? ?? ?? ?? 8B 46 04 8B 08 "
     "53 55 57 51 E8 ?? ?? ?? ?? 83 C4 10 80 4E 0C 01 5F 5B 5E 5D C2 08 00"},
};
// Calls between them (from, to): the code that ties them together calls what the hooks think it does.
struct Call {
    uint32_t old, now;
    int to;
};
inline constexpr Call kCalls[] = {
    {0x0093B1EA, 0x00A191BA, kNameAt},    // the world prompt asks for its key's name
    {0x0093058F, 0x00A0E54F, kNameAt},    // the hint rows likewise
    {0x0175631D, 0x017FE53D, kResultAt},  // the translator gives its answer
    {0x01006330, 0x00D26E80, kDataSetAt}, // the interface's own "set a string" goes there (a jump)
};

inline uint32_t At(gamebuild::Build b, uint32_t old, uint32_t now) { return b == gamebuild::kOriginal ? old : b == gamebuild::kUpdate1210 ? now : 0; }
inline uint32_t At(gamebuild::Build b, int place) { return At(b, kPlaces[place].old, kPlaces[place].now); }

// Checks every place and call in the build through read(va, out, size) -> bool: null, or what isn't as read (at: where).
template <class Read>
const char* NotAsRead(gamebuild::Build b, Read&& read, uint32_t* at = nullptr) {
    uint8_t want[gamebuild::kMostBytes], mask[gamebuild::kMostBytes], is[gamebuild::kMostBytes];
    for (const Place& p : kPlaces) {
        const uint32_t va = At(b, p.old, p.now);
        const size_t n = gamebuild::ParseHex(p.code, want, mask, sizeof(want));
        if (at)
            *at = va;
        if (!va || !n || !read(va, is, n))
            return p.what;
        for (size_t i = 0; i < n; ++i)
            if ((is[i] & mask[i]) != want[i])
                return p.what;
    }
    for (const Call& c : kCalls) {
        const uint32_t va = At(b, c.old, c.now);
        if (at)
            *at = va;
        int32_t distance = 0;
        if (!va || !read(va, is, 5) || (is[0] != 0xE8 && is[0] != 0xE9))
            return "a call between them";
        std::memcpy(&distance, is + 1, 4);
        if (va + 5 + static_cast<uint32_t>(distance) != At(b, c.to))
            return "a call between them";
    }
    return nullptr;
}

}  // namespace gripprompts
