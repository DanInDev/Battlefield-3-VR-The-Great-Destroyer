#pragma once
// The game's own tips once each on a PC (with weapon.txt "controlwords" on; "tipsonce 0": each every time, as the game has them). The owner, 2026-12-22: "it
// should all really be introduced in the first missions and then never should show up again, it's down to the player to remember". A tip comes the first time
// the game sends it, wherever that is: the crouch in Semper Fidelis, the flares in Going Hunting, the turret in Thunder Run. What it teaches is kept, not
// its text: "PRESS TO SPRINT" seen, "PRESS TO SPRINT PAST WINDOWS" isn't shown. A tip of several rows comes while one of them is new.
//
// Not a reminder, so always shown: the pushes' "REPEAT" and the drone's "LAUNCH AIRSTRIKE" (the game waits for that very key), "RESUPPLY AT AMMUNITION
// DEPOT" (the last rocket gone and the tank still there: it says where the mission goes on). A tip with a text that isn't listed here is always shown.
// Not shown in a later mission: a basic thing Semper Fidelis teaches (Text::basic): Uprising's crouch, and Swordbreaker's sprint in a build whose own tips
// teach the sprint there (taught.h). A player who begins with a later mission isn't told the basics there.
// Never shown: one whose every key is on no control of the mod's (the infrared gadget, the roof gun's zoom; the flashlight without "lightbutton"): it
// teaches nothing in VR.
//
// A tip that isn't shown is dropped the game's own way: with its option for hints off (HintSystem) it answers a tip's message with 10h, "nothing to show"
// (00933CC6), and so does the tip's builder with no interface up. The levels never wait for a tip on the screen: what follows one comes by the message
// entity's own clock (00FD8B20: OnDisplayMessageFinished after its DisplayTime), shown or not.
//
// This header is the rules alone: tools/controlwordstest.cpp runs it on every tip of the campaign. tipsonce.cpp keeps what's been shown.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "weaponwords.h"

namespace tipsonce {

constexpr int kDefault = 1;          // no "tipsonce" line: once each
constexpr uint32_t kDropped = 0x10;  // the tip builder's own answer for nothing shown

// weapon.txt: "tipsonce 0" each tip every time, "1" once each, "2" the same with what's been shown so far forgotten as the word comes. The last line
// stands; the lines are blanked out (controlwords.h TakeLines does the same with its own).
inline int TakeLines(char* text) {
    int mode = kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "tipsonce")) {
            at += std::strlen("tipsonce");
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

// Each text of the campaign's tips and what it teaches; "": a heading over other rows; null: no reminder, always shown.
struct Text {
    const char* sid;
    const char* lesson;
    int basic = 0;  // taught in the first mission, this text in a later one: 1 by the game's own tip there, 2 by the mod's own tips
};
inline constexpr Text kTexts[] = {
    {"ID_H_MES_SP_NEW_YORK_WEAPON_CONTROLS", ""},
    {"ID_H_MES_SP_NEW_YORK_MOVEMENT_CONTROL", ""},
    {"ID_H_MES_SP_NEW_YORK_FIRE", "fire"},
    {"ID_H_MES_SP_FINALE_FIRE", "fire"},
    {"ID_H_MES_SP_NEW_YORK_ZOOM", "aim"},
    {"ID_H_MES_SP_FINALE_IRONSIGHT", "aim"},
    {"ID_H_MES_SP_NEW_YORK_RELOAD", "reload"},
    {"ID_H_MES_SP_FINALE_CROUCH", "crouch"},
    {"ID_H_INT_SP_EARTHQUAKE2_CROUCH", "crouch", 1},
    {"ID_H_MES_SP_FINALE_HOLD_TO_PICKUP_WEAPON", "pick up"},
    {"ID_H_MES_SP_EARTHQUAKE_TO_SPRINT", "sprint", 2},
    {"ID_H_MES_SP_EARTHQUAKE_SPRINT_PAST_WINDOWS", "sprint", 2},
    {"ID_H_MES_SP_EARTHQUAKE_THROW_GRENADE", "grenade"},
    {"ID_H_MES_SP_EARTHQUAKE_TO_SWITCH_PRIMARY_WEAPONS", "other gun"},
    {"ID_H_MES_SP_VILLA_SWITCH_TO_SVD", "other gun"},
    {"ID_P_WNAME_Javelin", "launcher"},
    {"ID_H_MES_SP_VALLEY_SWITCH_TO_AT4", "launcher"},
    {"ID_H_MES_SP_BANK_HOLD_AIM_ON_TARGET_TO_LOCK_ON", "lock on"},
    {"ID_H_MES_SP_SNIPER_STEADY_AIM", "steady aim"},
    {"ID_H_MES_SP_VILLA_HOLD_BREATH", "steady aim"},
    {"ID_H_MES_SP_VILLA_TOGGLE_FLASHLIGHT", "flashlight"},
    {"ID_H_MES_SP_VILLA_INFRA_RED", "infrared"},
    {"ID_H_MES_SP_EARTHQUAKE2_ZOOM_GUN", "roof gun zoom"},
    {"ID_H_MES_PREFABS_AMMO_CRATE_WALK_UP_CLOSE", "ammo crate"},
    {"ID_H_MES_SP_JET_TO_FIRE_CANNON", "jet gun"},
    {"ID_H_MES_SP_JET_AIM_AND_PRESS_FIRE_WHEN_LOCKED", "jet missile"},
    {"ID_H_MES_SP_JET_PRESS_TO_LAUNCH_COUNTERMEASURE", "jet flares"},
    {"ID_H_MES_SP_JET_ ZOOM_CAMERA", "pod zoom"},  // (the space is the game's)
    {"ID_H_MES_SP_TANK_THROTTLE", "tank throttle"},
    {"ID_H_MES_SP_TANK_STEER", "tank steer"},
    {"ID_H_MES_SP_TANK_REVERSE", "tank reverse"},
    {"ID_H_MES_SP_TANK_BOOST_SPEED", "tank boost"},
    {"ID_H_MES_SP_TANK_AIM_TURRET", "tank turret"},
    {"ID_H_MES_SP_TANK_FIRE_MAIN_GUN", "tank gun"},
    {"ID_H_MES_SP_TANK_TOGGLE_ZOOM", "tank zoom"},
    {"ID_H_MES_SP_TANK_TOGGLE_THERMAL_CAMERA", "tank thermal"},
    {"ID_H_MES_SP_TANK_762_MM_COAXIAL_MACHINEGUN", "tank weapons"},  // (one control goes from either to the other)
    {"ID_H_MES_SP_TANK_120_MM_CANNON", "tank weapons"},
    {"ID_H_MES_SP_EARTHQUAKE2_REPEAT", nullptr},
    {"ID_H_MES_SP_TANK_LASER_DESIGNATOR", nullptr},
    {"ID_H_MES_SP_VALLEY_RESUPPLY_AT_AMMUNITION_DEPOT", nullptr},
};
constexpr int kTextCount = static_cast<int>(sizeof(kTexts) / sizeof(kTexts[0]));
static_assert(kTextCount <= 64);

constexpr bool Same(const char* a, const char* b) {
    while (*a && *a == *b)
        ++a, ++b;
    return *a == *b;
}
// A lesson's bit in what's been shown: the place of its first text in the table.
constexpr uint64_t BitOf(const char* lesson) {
    if (lesson && *lesson)
        for (int i = 0; i < kTextCount; ++i)
            if (kTexts[i].lesson && Same(kTexts[i].lesson, lesson))
                return 1ull << i;
    return 0;
}
inline const Text* TextOf(const char* sid) {
    if (sid)
        for (const Text& t : kTexts)
            if (Same(t.sid, sid))
                return &t;
    return nullptr;
}

// What's been shown, asked of another keeper by the lessons' names there (their first texts' ids): the bits of these rows' lessons that know(id) says are known.
template <class Know>
uint64_t SeenBy(const uint64_t lessons, Know&& known) {
    uint64_t seen = 0;
    for (int i = 0; i < kTextCount; ++i)
        if ((lessons >> i & 1) && known(kTexts[i].sid))
            seen |= 1ull << i;
    return seen;
}

// ---- Whether a tip is shown ----
constexpr int kMostRows = 9;
struct Row {
    const char* sid;
    bool nothing;  // its key is on no control where the player is (its box would read NOT IN VR)
};
enum class Why : int { kNew, kStays, kNotListed, kSeen, kNoControl, kBasic };
struct Verdict {
    bool show;
    Why why;
    uint64_t teaches;  // what is new to the player in it, to be kept as shown
};
inline uint64_t LessonsOf(const Row* rows, int count) {
    uint64_t lessons = 0;
    for (int i = 0; i < count; ++i)
        if (const Text* const t = TextOf(rows[i].sid))
            lessons |= BitOf(t->lesson);
    return lessons;
}
// ownTips: the mod's own tips teach the basics in the first mission.
inline Verdict Decide(const Row* rows, int count, uint64_t seen, bool ownTips) {
    uint64_t lessons = 0;
    bool nothing = false, basic = false;
    for (int i = 0; i < count; ++i) {
        const Text* const t = TextOf(rows[i].sid);
        if (!t || !t->lesson)
            return {true, t ? Why::kStays : Why::kNotListed, 0};
        nothing |= rows[i].nothing;
        const bool first = t->basic == 1 || (t->basic == 2 && ownTips);
        basic |= first;
        if (!rows[i].nothing && !first)
            lessons |= BitOf(t->lesson);
    }
    if (lessons & ~seen)
        return {true, Why::kNew, lessons & ~seen};
    if (lessons)
        return {false, Why::kSeen, 0};
    if (basic)
        return {false, Why::kBasic, 0};
    return nothing ? Verdict{false, Why::kNoControl, 0} : Verdict{true, Why::kNotListed, 0};  // (no row, or a heading alone: as the game has it)
}

// ---- What's been shown, as the file has it: a lesson a line; a line that is none (the head's, a later build's) counts for nothing ----
inline constexpr char kHead[] =
    "# The game's own tips already shown on this PC, once each (the VR mod's). This file deleted, or \"tipsonce 2\" in weapon.txt: all of them again.\r\n";
inline uint64_t Parse(const char* text, size_t size) {
    uint64_t seen = 0;
    for (size_t at = 0; text && at < size;) {
        size_t end = at;
        while (end < size && text[end] != '\n')
            ++end;
        size_t n = end - at;
        while (n && (text[at + n - 1] == '\r' || text[at + n - 1] == ' '))
            --n;
        char line[32];
        if (n && n < sizeof(line)) {
            std::memcpy(line, text + at, n);
            line[n] = 0;
            seen |= BitOf(line);
        }
        at = end + 1;
    }
    return seen;
}
constexpr size_t kMostText = sizeof(kHead) + kTextCount * 34;
inline size_t Write(uint64_t seen, char (&out)[kMostText]) {
    size_t n = sizeof(kHead) - 1;
    std::memcpy(out, kHead, n);
    for (int i = 0; i < kTextCount; ++i)
        if (const char* lesson = kTexts[i].lesson; lesson && BitOf(lesson) == 1ull << i && (seen >> i & 1)) {
            const size_t l = std::strlen(lesson);
            std::memcpy(out + n, lesson, l);
            n += l;
            out[n++] = '\r', out[n++] = '\n';
        }
    return n;
}

}  // namespace tipsonce
