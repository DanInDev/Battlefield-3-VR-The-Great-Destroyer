#pragma once
// Two rifle holsters, never more (weapon.txt "twoholsters 0/1"; on without a line since 2026-12-22, the owner's word: kOnByDefault).
//
// The owner's design of 2026-12-17: a gun picked up off the floor stays in the hand and never touches the shoulders; a gun let go of falls to the
// floor; a gun goes onto a shoulder only if that holster is empty; to free a holster its gun is taken out and dropped by hand.
//
// The game itself carries a soldier's guns in slots, and three of them have a key: 0 (key 1), 1 (key 2) and 5 (key 4, the launcher's). Its own take
// of a dropped gun (008AB870, read 2026-12-21) picks the slot so (Natural below): a dead soldier's gun names slot 0 with 1 as its other choice; it
// goes into 0 when 0 is empty, else into 1 when 1 is empty, else into the slot of the gun in the hands, and the gun that was there goes into the
// pickup. So a rifle at the shoulder left with every other pickup. With the word on the take is given a slot of its own (Plan): never that of a gun at
// a shoulder while another of the three is free. An entry whose other choice (+0xAC) is -1 is put into the slot it names (+0xA8), nothing else asked;
// that is all the redirect writes (pickups.cpp), right before the game's own take.
//
// A gun let go of stays in its slot as the game has it, whatever the player draws next (nothing is ever lost: the D-pad and Y still bring it), and the
// mod draws it where it lies (hostrules.h's hosting) till a hand takes it up again: Owned keeps which body is which slot's gun.
//
// Pure and header only: tools/twoholsterstest.cpp runs it.

#include <atomic>
#include <cstdint>
#include <cstdio>

#include "togetherpolicy.h"
#include "weaponwords.h"

namespace twoholsters {

constexpr bool kOnByDefault = true;
inline std::atomic<bool> g_on{kOnByDefault};
inline bool On() { return togetherpolicy::On(togetherpolicy::Feature::kFloorGuns) && g_on.load(std::memory_order_relaxed); }

// weapon.txt's reader: a "twoholsters N" line is this file's (true). value starts at the default each read (no line: the default).
inline bool ParseWord(const char* line, int& value) {
    const char* at = weaponwords::WordAt(line, "twoholsters");
    if (!at)
        return false;
    int n = 1;
    if (sscanf_s(at + 11, "%d", &n) == 1 && n >= 0)
        value = n != 0;
    else
        value = 1;
    return true;
}

constexpr int kSlots = 10;       // as pickups::kMostSlots
constexpr int kMostEntries = 4;  // as pickups::kMostContent
// The slots a key reaches, in the order a taken gun is given one.
constexpr int kKeyed[3] = {0, 1, 5};

struct Entry {
    bool gun = false;  // a weapon in it (else a null entry: it empties the slot it names)
    int slot = -1;     // +0xA8
    int alt = -1;      // +0xAC (-1 none)
    int linked = -1;   // +0xB0 (-1 none: a gun; else the entry follows that slot's gun)
};
struct PlanIn {
    bool on = false;
    Entry entry[kMostEntries];
    int entries = 0, entriesAll = 0;
    bool plain = false;         // a soldier's drop: neither unspawned on its pickup, nor static, nor replacing all
    bool placed = false;        // the level's own, likewise none of the three: moved out of a shoulder's slot where it can be, never refused
    bool launcher = false;      // its gun is a launcher: the game's way (its own slot is the launchers')
    unsigned carried = 0;       // bit k: slot k holds a weapon
    unsigned shoulder = 0;      // bit k: ... and it hangs at a shoulder (or the launcher's place)
    int current = -1;           // the game's own current slot
};
enum class How : uint8_t {
    kGame,      // as the game has it: nothing written, and it moves no gun at a shoulder
    kEmpty,     // into an empty slot
    kLying,     // into the slot of a gun on no shoulder (one that lies on the floor): that gun goes into the pickup, where the taken one lay
    kShoulder,  // it could only go where a gun at a shoulder is: nothing written, and hands.cpp takes nothing (TakeFull): a holster is emptied by hand only
};
struct PlanOut {
    How how = How::kGame;
    bool write = false;              // the entries are written before the take: slot[] with no other choice
    int slot[kMostEntries] = {-1, -1, -1, -1};  // each entry's slot, as it will go
    int gunSlot = -1;                // its gun's
    const char* why = "";
};

// Where the game itself puts an entry's gun (00894EE0, called first thing by its take): slot and other choice sorted, the lower one unless it's full and
// the higher is empty or is the gun in the hands.
inline int Natural(const Entry& e, unsigned carried, int current) {
    if (e.slot < 0 || e.slot >= kSlots)
        return e.slot;
    if (e.alt < 0 || e.alt >= kSlots)
        return e.slot;
    const int lo = e.slot < e.alt ? e.slot : e.alt, hi = e.slot < e.alt ? e.alt : e.slot;
    if (((carried >> lo) & 1u) && (!((carried >> hi) & 1u) || current == hi))
        return hi;
    return lo;
}

inline PlanOut Plan(const PlanIn& in) {
    PlanOut out;
    const int n = in.entries < 0 ? 0 : in.entries > kMostEntries ? kMostEntries : in.entries;
    int gun = -1, guns = 0;
    for (int i = 0; i < n; ++i)
        if (in.entry[i].gun) {
            ++guns;
            if (gun < 0)
                gun = i;
        }
    // As the game does it, entry by entry: a linked one (the launcher under a rifle: slot 2, or 3 under slot 1's) follows its gun.
    const int natural = gun >= 0 ? Natural(in.entry[gun], in.carried, in.current) : -1;
    for (int i = 0; i < n; ++i) {
        const Entry& e = in.entry[i];
        if (e.linked >= 0 && e.alt >= 0 && e.alt < kSlots && e.slot >= 0) {
            const int lo = e.slot < e.alt ? e.slot : e.alt, hi = e.slot < e.alt ? e.alt : e.slot;
            out.slot[i] = natural == 1 ? hi : lo;
        } else {
            out.slot[i] = Natural(e, in.carried, in.current);
        }
    }
    out.gunSlot = natural;
    if (!in.on) {
        out.why = "twoholsters 0";
        return out;
    }
    const auto full = [&](int s) { return ((in.carried >> s) & 1u) != 0; };
    const auto hangs = [&](int s) { return full(s) && ((in.shoulder >> s) & 1u) != 0; };
    // The game's own way, unless that would put a shoulder's gun into the pickup.
    const auto game = [&](const char* why) {
        out.why = why;
        for (int i = 0; i < n && !in.placed; ++i)
            if (out.slot[i] >= 0 && out.slot[i] < kSlots && hangs(out.slot[i])) {
                out.how = How::kShoulder;
                out.why = "it can only go into the game's slot of a gun that hangs at a holster";
            }
        return out;
    };
    bool takesOne = false;
    for (int i = 0; i < n; ++i)
        takesOne = takesOne || (out.slot[i] >= 0 && out.slot[i] < kSlots && hangs(out.slot[i]));
    if (!in.plain && !(in.placed && takesOne)) {
        out.why = "the level's own pickup";
        return out;
    }
    if (in.entriesAll > n || guns != 1 || in.entry[gun].linked >= 0) {
        return game(in.entriesAll > n ? "more in it than is read" : guns == 1 ? "a part of another gun" : "not one gun");
    }
    if (in.launcher)
        return game("a launcher: its own slot");
    if (natural != 0 && natural != 1 && natural != 5)
        return game("its slot has no key");
    int to = -1;
    How how = How::kEmpty;
    if (!full(natural))
        to = natural;
    for (int k = 0; k < 3 && to < 0; ++k)
        if (!full(kKeyed[k]))
            to = kKeyed[k];
    if (to < 0) {
        how = How::kLying;
        if (!hangs(natural))
            to = natural;
        for (int k = 0; k < 3 && to < 0; ++k)
            if (!hangs(kKeyed[k]))
                to = kKeyed[k];
    }
    if (to < 0 && in.placed)
        return game("the level's own pickup, and all three of the game's slots with a key hang at the holsters");
    if (to < 0) {
        out.how = How::kShoulder;
        out.why = "all three of the game's slots with a key hang at the holsters";
        return out;
    }
    // A null entry empties the slot it names: pointed at one that is empty already, so the launcher under a rifle at the shoulder stays.
    int spare = -1;
    const int spares[] = {3, 2, 8};
    for (const int s : spares)
        if (!full(s) && s != to && spare < 0)
            spare = s;
    bool nulls = false;
    for (int i = 0; i < n; ++i)
        nulls = nulls || !in.entry[i].gun;
    if (nulls && spare < 0)
        return game("no empty slot for its empty entry");
    out.how = how;
    out.write = true;
    for (int i = 0; i < n; ++i)
        out.slot[i] = in.entry[i].gun ? to : spare;
    out.gunSlot = to;
    out.why = how == How::kEmpty ? "an empty slot" : "a gun on no shoulder gives its slot";
    return out;
}

// The game's own take of it (X held: R), nothing written: the slot of a gun at a shoulder it would put into the pickup, or -1 (off, or the level's own).
inline int TakesOffShoulder(PlanIn in) {
    if (!in.on || !in.plain)
        return -1;
    in.on = false;
    const PlanOut p = Plan(in);
    for (int i = 0; i < in.entries && i < kMostEntries; ++i)
        if (const int s = p.slot[i]; s >= 0 && s < kSlots && ((in.carried & in.shoulder) >> s) & 1u)
            return s;
    return -1;
}

// ---- The slot of the gun in the hands, past the first two (ammo.cpp's UpdateHandSlot): a rifle taken into slot 5 ----
// The game's own current weapon is slot 5, with a gun the hands count there, and the gun drawn is that one by its row (or nothing is drawn and it was
// that one before): 5. Else as pickrules::HandSlot has it.
inline int HandSlot(int found, int current, bool gunInFive, bool drawn, bool drawnIsFive, int was) {
    if (!On() || current != 5 || !gunInFive)
        return found;
    if (drawn)
        return drawnIsFive ? 5 : found;
    return was == 5 ? 5 : found;
}

// ---- The guns on the floor that are still in the game's slots ----
struct Mine {
    int looseId = 0;     // its body (hosted)
    int slot = -1;       // the slot its gun is in
    uint32_t id = 0;     // that slot's weapon as it was let go of (its identity)
    uint32_t kind = 0;   // its profile's id
    unsigned long long unreadSince = 0;  // ms: its slot reads empty, or not at all, since then (0: it reads)
    unsigned long long swapAt = 0, adoptedAt = 0;  // ms: a take last changed its slot; its gun last became another object of its kind
    unsigned long long takenAt = 0;      // ms: a hand took it up, its key sent (0: it lies)
};
constexpr int kMostMine = 3;
struct Owned {
    Mine m[kMostMine];
    int n = 0;
};
inline int FindBody(const Owned& o, int looseId) {
    for (int i = 0; i < o.n; ++i)
        if (looseId && o.m[i].looseId == looseId)
            return i;
    return -1;
}
inline int FindSlot(const Owned& o, int slot) {
    for (int i = 0; i < o.n; ++i)
        if (o.m[i].slot == slot)
            return i;
    return -1;
}
inline void Drop(Owned& o, int i) {
    if (i < 0 || i >= o.n)
        return;
    for (int k = i; k + 1 < o.n; ++k)
        o.m[k] = o.m[k + 1];
    o.m[--o.n] = Mine{};
}
// A gun with a key, a body and its slot's weapon known, one record a slot; false: no room or not one.
inline bool Note(Owned& o, const Mine& m) {
    if (!m.looseId || !m.id || !m.kind || (m.slot != 0 && m.slot != 1 && m.slot != 5) || FindSlot(o, m.slot) >= 0 || FindBody(o, m.looseId) >= 0 ||
        o.n >= kMostMine)
        return false;
    o.m[o.n++] = m;
    return true;
}
enum class End : uint8_t {
    kNone,   // it lies on
    kGone,   // its slot holds another weapon, or none: the gun isn't the soldier's any more (it went into the pickup taken, or the scene took it)
    kDrawn,  // the game draws it: it is in the hands (or lies as the game's current gun): never two
};
struct SlotNow {
    uint32_t id = 0;     // its slot's weapon (0 none, or not read this frame)
    uint32_t kind = 0;   // ... its kind (0 not known)
    bool taken = false;  // a take changed that slot since the last frame
};
constexpr unsigned long long kUnreadMs = 500;   // a slot empty this long has no gun; less is a frame or two of the game's that couldn't be read
constexpr unsigned long long kSwapMs = 1000;    // a take and its slot's new gun are told this near each other
// drawnKind: the kind of the gun the game draws; current: the game's own current slot. The game making the same gun afresh (another object of its kind
// with no take) is no end: the record goes on with it.
inline End EndOf(Mine& m, const SlotNow& s, uint32_t drawnKind, int current, unsigned long long now) {
    if (s.taken) {
        if (m.adoptedAt && now - m.adoptedAt < kSwapMs)
            return End::kGone;  // (the new gun was read a frame before its take was told)
        m.swapAt = now;
    }
    if (!s.id || (s.id != m.id && !s.kind)) {
        if (!m.unreadSince)
            m.unreadSince = now;
        return now - m.unreadSince >= kUnreadMs ? End::kGone : End::kNone;
    }
    m.unreadSince = 0;
    if (s.id != m.id) {
        if (s.kind != m.kind || (m.swapAt && now - m.swapAt < kSwapMs))
            return End::kGone;
        m.id = s.id, m.adoptedAt = now;
    }
    return current == m.slot && drawnKind == m.kind ? End::kDrawn : End::kNone;
}
// A gun taken (off the ground at landedAt, into slot, its key sent): the game may let that key pass, in the middle of a switch of its own. Pressed once more,
// as a holster's draw is, a take once (pressedFor keeps which).
constexpr unsigned long long kPressAgainMs = 600;
inline bool PressAgain(unsigned long long landedAt, unsigned long long& pressedFor, int current, int slot, bool canPress, unsigned long long now) {
    if (!On() || !landedAt || pressedFor == landedAt || now - landedAt < kPressAgainMs || !canPress || current < 0 || current == slot ||
        (slot != 0 && slot != 1 && slot != 5))
        return false;
    pressedFor = landedAt;
    return true;
}
// One of the player's own taken up that never came to be drawn: it lies on, a hand's to take again (true, once).
constexpr unsigned long long kRetakeMs = 1700;
inline bool LiesAgain(Mine& m, unsigned long long now) {
    if (!m.takenAt || now - m.takenAt < kRetakeMs)
        return false;
    m.takenAt = 0;
    return true;
}
// A gun taken of the very kind the game still draws, into another slot: what's drawn is the other one till the game's slot is the taken one's. Its arrival
// waits for that (else the gun on the floor came into the hand, and its record ended with it).
inline bool SwitchAwaited(uint32_t wasKind, uint32_t takenKind, int current, int takenSlot) {
    return On() && wasKind && wasKind == takenKind && (takenSlot == 0 || takenSlot == 1 || takenSlot == 5) && current != takenSlot;
}
// The pickup a hand takes gives its gun this slot (Plan): the record whose gun leaves with it, or -1.
inline int LeavesWith(const Owned& o, int slot) { return FindSlot(o, slot); }

}  // namespace twoholsters
