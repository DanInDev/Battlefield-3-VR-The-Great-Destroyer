#pragma once
// The hands fitted again on 2026-12-21, after every fitted hand was measured on every hand the game draws on a gun (tools/holdsweep.cpp: the Marines'
// gloves, Dima's and Blackburn's bare hands, the left's skin and the right's own, both ways: the hand in the gun and the gun in the hand). Each one here is
// for a table that went deeper than the glove's 1.5 mm somewhere, or was made anew from its gun's own recorded reload. On without a line since 2026-12-23
// (the owner on their pictures, 2026-12-22: "they're good for now"); weapon.txt "fits1221 0" gives back, live, the hands every gun had, to the pointer.
//
// How it's given: a gun's row (handmag::Gun) is handed on as it is, or, with the word on, as a copy of it with its tables swapped (Of); a front hand's row
// likewise (Front). A table is known by where it lies, so a gun whose tables aren't in the list below is the same row on or off.
//
// Pure but for the one log line: tools/fits1221test.cpp.

#include <atomic>
#include <cstddef>
#include <cstdio>
#include <iterator>
#include <mutex>

#include "fronthold.h"
#include "handmag.h"
#include "handpose.h"
#include "log.h"
#include "scarhrows.h"
#include "weaponwords.h"

#include "fits1221_tables.h"  // kSwaps and kFronts

namespace fits1221 {

inline constexpr bool kOnByDefault = true;

inline std::atomic<bool>& State() {
    static std::atomic<bool> on{false};  // (none till the words are first read: Read gives the default)
    return on;
}
inline bool On() { return State().load(std::memory_order_relaxed); }

// weapon.txt's word: its line's number (none: 1, as the other words), the default with no line. The whole of the file's text, before its lines are cut.
inline bool Said(const char* text) {
    const char* at = weaponwords::WordAt(text, "fits1221");
    if (!at)
        return kOnByDefault;
    int on = 1;
    sscanf_s(at + 8, " %d", &on);
    return on != 0;
}
// How many hands there are in the list: on the guns' magazines, handles and lids, and on front grips.
inline constexpr int Swaps() {
    int n = kScarhMag.hold ? 1 : 0;
    for (const Swap& s : kSwaps)
        n += s.was != nullptr;
    return n;
}
inline constexpr int Fronts() {
    int n = 0;
    for (const fronthold::Fitted& f : kFronts)
        n += f.gunBody != 0;
    return n;
}
inline void Read(const char* text) {
    const bool on = Said(text);
    if (State().exchange(on, std::memory_order_relaxed) == on)
        return;
    if (on)
        Log("Hands: %d of the hands on the guns' magazines, handles and lids as fitted again on 2026-12-21, where they went into the gun, and %d on front grips where those are given "
            "(weapon.txt fits1221 1%s: src/fits1221.h; the front grips' with fronthold 1, the 870's with pump870 1)", Swaps(), Fronts(), kOnByDefault ? ", the default" : "");
    else
        Log("Hands: the hands on the guns as before 2026-12-21 (weapon.txt fits1221 0%s)", kOnByDefault ? "" : ", or no line: the default");
}

// The table that stands in for this one, or null.
inline constexpr const Swap* For(const float* hold) {
    if (hold)
        for (const Swap& s : kSwaps)
            if (s.was == hold)
                return &s;
    return nullptr;
}

// A row's copy with its tables swapped. False: none of its tables is in the list.
inline bool Swapped(const handmag::Gun& from, handmag::Gun& to, handmag::BeltGun& belt) {
    to = from;
    bool any = false;
    auto give = [&](const float*& hold, const float (*&fingers)[12]) {
        if (const Swap* s = For(hold))
            hold = s->hold, fingers = s->fingers, any = true;
    };
    give(to.hold, to.fingers);
    give(to.leverHold, to.leverFingers);
    give(to.leverUnderHold, to.leverUnderFingers);
    for (handmag::LeverHand& r : to.rightLever)
        give(r.hold, r.fingers);
    if (to.belt) {
        belt = *to.belt;
        if (const Swap* s = For(belt.lidHold)) {
            belt.lidHold = s->hold, belt.lidFingers = s->fingers, any = true;
            if (s->lidSlideMost > 0.0f)
                belt.lidSlideMost = s->lidSlideMost;
            to.belt = &belt;
        }
    }
    // (The SCAR-H's magazine has no table of its own yet: the M416's hand moved onto it.)
    if (&from == &scarhrows::kMag && kScarhMag.hold)
        to.hold = kScarhMag.hold, to.fingers = kScarhMag.fingers, any = true;
    return any;
}

struct Copy {
    const handmag::Gun* from = nullptr;
    const handmag::Gun* give = nullptr;  // (the row itself where nothing of it is swapped)
    handmag::Gun gun{};
    handmag::BeltGun belt{};
};
inline Copy (&Copies())[48] {
    static Copy s_copies[48];
    return s_copies;
}
// The row a gun handed on by Of is of (itself, if it's no copy): the same gun whichever way the word is, for what goes with the gun and not with its hands
// (hands.cpp's chamber: switched with the magazine out of a gun run dry, it would have counted as another gun, its chamber full).
inline const handmag::Gun* RowOf(const handmag::Gun* gun) {
    const char* const first = reinterpret_cast<const char*>(&Copies()[0]);
    const size_t at = static_cast<size_t>(reinterpret_cast<const char*>(gun) - first);
    return gun && at < sizeof(Copies()) ? Copies()[at / sizeof(Copy)].from : gun;
}

// The gun's row as its hands are to be: itself with the word off. Any thread; a gun's copy is made once and stays.
inline const handmag::Gun* Of(const handmag::Gun* gun) {
    if (!gun || !On())
        return gun;
    Copy(&s_copies)[48] = Copies();
    static std::atomic<int> s_count{0};
    static std::mutex s_mutex;
    const auto find = [&]() -> const handmag::Gun* {
        for (int i = 0, n = s_count.load(std::memory_order_acquire); i < n; ++i)
            if (s_copies[i].from == gun)
                return s_copies[i].give;
        return nullptr;
    };
    if (const handmag::Gun* had = find())
        return had;
    std::lock_guard<std::mutex> lock(s_mutex);
    if (const handmag::Gun* had = find())
        return had;
    const int n = s_count.load(std::memory_order_relaxed);
    if (n >= static_cast<int>(std::size(s_copies)))
        return gun;
    Copy& c = s_copies[n];
    c.from = gun;
    c.give = Swapped(*gun, c.gun, c.belt) ? &c.gun : gun;
    s_count.store(n + 1, std::memory_order_release);
    return c.give;
}

// A front hand's row (fronthold.h) likewise, by the gun: one of the list's stands in for it, or is given where the gun has none (the SCAR-H's). The 870's
// only in place of its own (skin.cpp's FittedFrontNow, by "pump870"): asked by "fronthold", which has no row for it, there's none here either, so its hold
// point stays its row's, which its pump goes by (skin.cpp's HoldLeftPalm).
inline const fronthold::Fitted* Front(const fronthold::Fitted* row, unsigned gunBody) {
    if (On())
        for (const fronthold::Fitted& f : kFronts)
            if (f.gunBody && f.gunBody == gunBody && (row || gunBody != fronthold::kR870.gunBody))
                return &f;
    return row;
}

}  // namespace fits1221
