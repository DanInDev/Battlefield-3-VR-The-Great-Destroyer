#pragma once
// The fire selector (weapon.txt "fireselect 1"; the owner's list, mechanic 17: a button, not a touch): B tapped, the game's own fire-mode key. Pure,
// header only (tools/gundetailtest.cpp); input.cpp feeds it at B's mapping and sends the key (keybind.h's kFireMode: V, or the player's own).
//
// Why B: it is on every controller with a B or its place (Quest 3 and 2, the Index, the Steam Frame), on the hand that most often has the pistol grip,
// next to where a real selector's thumb is, and a TAP of it does nothing in the layout as it is. What B does have:
//   - held 1.5 s: the game's pause menu (pausemenu.h). A tap here is let go within kTapMs, so the two never meet.
//   - with "slotkeys 1" (off by default): a tap is the knife. Then B's tap stays the knife's and this does nothing, said once.
// A is the magazine's on Quest and Index and never anything else; X and Y are the left hand's (magazine, use and the swap); the sticks' clicks are the
// jump, the recenter and the sprint; both triggers and both grips are the hands'. With the gun in the left hand it's the right hand's B all the same.
// The game changes its own mode, shows it on its HUD and plays its own click: nothing of the mode is kept or written by the mod.

#include <cstdint>
#include <cstdio>
#include <cstring>

namespace fireselect {

constexpr bool kOnByDefault = true;                 // on since 2026-12-23: tried in the game on 2026-12-21 and 22
constexpr unsigned long long kTapMs = 500;           // B let go within this: a tap (slotkeys' and Y's holds are 0.7 s, the pause menu's 1.5 s)
constexpr unsigned long long kKeyMs = 120;           // the key held this long: a few of the game's frames

// Each gun's modes, from the game's own data (docs/research/weapons-catalog.md 4.10), by its row's name in the guns' table (recoilguns.h).
constexpr unsigned kAuto = 1, kSingle = 2, kBurst2 = 4, kBurst3 = 8, kBurst = 16;  // (kBurst: a burst whose rounds the notes don't give)
struct Modes {
    const char* gun;
    unsigned modes;
};
inline constexpr Modes kModes[] = {
    {"M416", kAuto | kSingle},
    {"M16A4", kAuto | kSingle},
    {"M4A1", kAuto | kSingle},
    {"M27 IAR", kAuto | kSingle},
    {"AK-74M", kAuto | kSingle},
    {"AN-94", kBurst2 | kAuto | kSingle},
    {"AEK-971", kAuto | kSingle | kBurst3},
    {"RPK-74M", kAuto | kSingle},
    {"AKS-74u", kAuto | kSingle},
    {"AS Val", kAuto | kSingle},
    {"SG 553", kAuto | kBurst3 | kSingle},
    {"G3A3", kAuto | kSingle},
    {"UMP-45", kAuto | kSingle | kBurst},
    {"G36C", kAuto | kBurst2 | kSingle},
    {"SCAR-H", kAuto | kSingle},
    {"KH2002", kBurst3 | kSingle},
    {"F2000", kAuto | kSingle},
    {"PDW-R", kAuto | kSingle | kBurst},
    {"P90", kAuto | kSingle},
    {"MP7", kAuto | kSingle},
    {"PP-2000", kAuto | kSingle},
    {"USAS-12", kAuto | kSingle},
    // One mode each: B says so and sends nothing.
    {"Mk11 Mod 0", kSingle},
    {"SVD", kSingle},
    {"M39 EMR", kSingle},
    {"M82A3", kSingle},
    {"M40A5", kSingle},
    {"M98B", kSingle},
    {"SV-98", kSingle},
    {"M9", kSingle},
    {"MP-443", kSingle},
    {".44 Magnum", kSingle},
    {"Saiga 12K", kSingle},
    {"870 MCS", kSingle},
    {"M1014", kSingle},
    {"DAO-12", kSingle},
    {"M249", kAuto},
    {"M240B", kAuto},
    {"M60E4", kAuto},
    {"Type 88", kAuto},
    {"PKP", kAuto},
    {"SMAW", kSingle},
    {"Stinger", kSingle},
    {"Javelin", kSingle},
    {"AT4", kSingle},
    {"M320", kSingle},
    {"M320 (under the M416)", kSingle},
    {"RPG-7", kSingle},
};
// 0: not in the table (its modes not known: the key goes, and the game does what it does).
inline unsigned ModesOf(const char* gun) {
    if (gun)
        for (const Modes& m : kModes)
            if (std::strcmp(m.gun, gun) == 0)
                return m.modes;
    return 0;
}
inline bool OneMode(unsigned modes) {
    return modes && !(modes & (modes - 1));
}
// "auto, single, 3-round burst"
inline const char* Words(unsigned modes, char* out, size_t size) {
    static constexpr struct {
        unsigned bit;
        const char* word;
    } kWords[] = {{kAuto, "auto"}, {kSingle, "single"}, {kBurst2, "2-round burst"}, {kBurst3, "3-round burst"}, {kBurst, "burst"}};
    size_t used = 0;
    if (size)
        out[0] = 0;
    for (const auto& w : kWords)
        if ((modes & w.bit) && used < size) {
            const int n = std::snprintf(out + used, size - used, "%s%s", used ? ", " : "", w.word);
            used += n > 0 ? static_cast<size_t>(n) : 0;
        }
    return out;
}

enum class Why : uint8_t {
    kNone,
    kSlotKeys,  // weapon.txt "slotkeys 1": the tap is the knife's
    kScripted,  // a scripted moment
    kFight,     // a fist fight or a quick-time event
    kBusy,      // a pick's key down, or the grenade launcher's shot under way
    kNoGun,     // no gun in a hand (put away, on the ground, a knife or a gadget up)
    kOneMode,   // the gun has only one
};
inline const char* WhyWord(Why w) {
    switch (w) {
    case Why::kSlotKeys: return "B's tap is the knife's (weapon.txt \"slotkeys 1\")";
    case Why::kScripted: return "a scripted moment";
    case Why::kFight: return "a quick-time event or a fist fight runs";
    case Why::kBusy: return "a pick's key is still down, or the grenade launcher's shot is under way";
    case Why::kNoGun: return "no gun in a hand";
    case Why::kOneMode: return "it has one mode only";
    default: return "";
    }
}

struct In {
    unsigned long long nowMs = 0;
    bool on = false;
    bool b = false;          // B down, as read this frame
    bool tapNow = false;     // a test's tap (weapon.txt "fireselecttest"): as B tapped this frame
    bool slotKeys = false;   // weapon.txt "slotkeys 1"
    bool scripted = false, fight = false, busy = false;
    bool gunInHand = false;  // a gun of slot 0 or 1, or the third one (slot 5, twoholsters.h), in a hand
    unsigned modes = 0;      // its modes (0 not known)
};
struct State {
    bool down = false;
    bool dead = false;  // this press is no tap whatever comes (it began with the word off, or was let go of from outside)
    unsigned long long since = 0;
};
struct Out {
    bool tap = false;    // tapped, this frame
    bool press = false;  // ... and the key goes
    Why why = Why::kNone;
};
inline Out Step(State& s, const In& in) {
    Out o;
    if (in.b && !s.down) {
        s.down = true;
        s.dead = !in.on;
        s.since = in.nowMs;
    } else if (!in.b && s.down) {
        s.down = false;
        o.tap = !s.dead && in.on && in.nowMs >= s.since && in.nowMs - s.since <= kTapMs;
    }
    if (in.tapNow && in.on)
        o.tap = true;
    if (!o.tap)
        return o;
    o.why = in.slotKeys               ? Why::kSlotKeys
            : in.fight                ? Why::kFight
            : in.scripted             ? Why::kScripted
            : in.busy                 ? Why::kBusy
            : !in.gunInHand           ? Why::kNoGun
            : OneMode(in.modes)       ? Why::kOneMode
                                      : Why::kNone;
    o.press = o.why == Why::kNone;
    return o;
}
// Everything let go from outside (a seat, bf3 not in front, the headset off): a press under way is no tap.
inline void Stop(State& s) {
    s.dead = true;
}

}  // namespace fireselect
