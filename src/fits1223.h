#pragma once
// The hands on the magazines redone on 2026-12-23, after they were seen in the headset: on the M4A1 the thumb stood off its side and the fingers hardly came
// round its front; on the AEK-971 the thumb was folded over its own palm; on the MP7 the thumb and the index stood off its magazine; on the G3A3 and the KH2002
// the fingers lay straight along it. On without a line since the owner's yes to their pictures (2026-12-23, 13:45: "yeah the guns are good"; the G3A3's to be
// polished further some day), whichever way "fits1221" (fits1221.h) is; weapon.txt "fits1223 0" gives back, live, the hands every gun had, to the pointer. Gun by gun:
// "fits1223 1 -g3a3 -kh2002" all but those, "fits1223 1 m4a1 mp7" those alone (kGuns' names); one the owner doesn't want stays out for good by its name in kLeftOut.
//
// How it's given: a gun's row as "fits1221" gives it is handed on as it is, or, with the word on, as a copy of it with its magazine's hand swapped (Of): a hand is
// known by where its table lies. The MP7's and the KH2002's get a second hand beside their own, for the magazine
// carried (handmag::Gun::carryFingers: magclose.h). The M416's magazine is pouch.cpp's, its hand not a row's: pouchfit.h.
//
// Pure but for the one log line: tools/fits1223test.cpp. How each was made and how it measures: docs/research/maghands-1223.md.

#include <atomic>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <iterator>
#include <mutex>

#include "fits1221.h"
#include "handleap.h"
#include "handmag.h"
#include "handpose.h"
#include "log.h"
#include "mp7rows.h"
#include "mp7xrows.h"
#include "pouchfit.h"
#include "weaponwords.h"

#include "fits1223_tables.h"  // kSwaps, kCarries, kPouchHold and kPouchFingers

namespace fits1223 {

inline constexpr bool kOnByDefault = true;
inline constexpr const char* kLeftOut = "";  // guns whose new hand isn't wanted, by kGuns' names ("g3a3 kh2002"): theirs only by their own name on the line

// The guns as the word names them (kSwaps' and kCarries' gun; the MP7's is both its magazines'), a bit each.
inline constexpr const char* kGuns[] = {"m4a1", "m16a4", "m416", "aek971", "ump45", "g3a3", "kh2002", "rpk", "saiga12k", "mp7"};
inline constexpr uint32_t kAll = (1u << std::size(kGuns)) - 1u;
// name's bit (its first length letters; capitals and dashes as they come, "AEK-971"); 0: none of them.
inline uint32_t BitOf(const char* name, size_t length) {
    char plain[16] = {};
    size_t n = 0;
    for (size_t i = 0; i < length && n + 1 < sizeof(plain); ++i)
        if (name[i] != '-')
            plain[n++] = static_cast<char>(std::tolower(static_cast<unsigned char>(name[i])));
    for (size_t i = 0; i < std::size(kGuns); ++i)
        if (!std::strcmp(plain, kGuns[i]))
            return 1u << i;
    return 0;
}
// What a list of names after the word's number asks for: none of them, all but kLeftOut's; names alone, those; -names, all but those as well.
inline uint32_t Asked(const char* list) {
    uint32_t only = 0, without = 0;
    const auto each = [](const char* text, auto take) {
        while (*text) {
            const size_t gap = std::strspn(text, " \t,"), length = std::strcspn(text + gap, " \t,\r\n");
            if (length)
                take(text + gap, length);
            text += gap + length;
            if (*text == '\r' || *text == '\n')
                return;
        }
    };
    each(kLeftOut, [&](const char* name, size_t length) { without |= BitOf(name, length); });
    each(list, [&](const char* name, size_t length) { (*name == '-' ? without : only) |= BitOf(name, length); });
    return only ? only : kAll & ~without;
}

inline std::atomic<uint32_t>& State() {
    static std::atomic<uint32_t> guns{0u};  // (none till the words are first read: Read gives the default, and the M416's magazine's hand with it)
    return guns;
}
inline bool On() { return State().load(std::memory_order_relaxed) != 0; }

// weapon.txt's word: its line's number (none: 1) and the names after it, the default with no line. text: the whole of the file's, before its lines are cut; its line is taken
// out of it. Null: no file.
inline void Read(char* text) {
    uint32_t guns = kOnByDefault ? Asked("") : 0u;
    for (char* line = text; line && *line;) {
        char* const end = line + std::strcspn(line, "\r\n");
        const char kept = *end;
        *end = 0;
        if (const char* at = weaponwords::WordAt(line, "fits1223")) {
            const char* const number = at + std::strlen("fits1223");
            char* after = nullptr;
            const long v = std::strtol(number, &after, 10);
            guns = after == number || v != 0 ? Asked(after) : 0u;
            std::memset(line, ' ', static_cast<size_t>(end - line));
        }
        *end = kept;
        line = end + std::strspn(end, "\r\n");
    }
    if (State().exchange(guns, std::memory_order_relaxed) == guns)
        return;
    const bool on = guns != 0;
    static const pouchfit::Hand s_pouch = [] {
        pouchfit::Hand h{};
        for (int i = 0; i < 12; ++i)
            h.hold[0][i] = kPouchHold[i], h.hold[1][i] = i == 1 || i == 2 || i == 3 || i == 4 || i == 8 ? -kPouchHold[i] : kPouchHold[i];
        h.fingers = kPouchFingers;
        return h;
    }();
    pouchfit::g_hand.store(guns & BitOf("m416", 4) ? &s_pouch : nullptr, std::memory_order_release);
    if (on) {
        char names[128] = {};
        for (size_t i = 0, n = 0; i < std::size(kGuns); ++i)
            if (guns & (1u << i))
                n += static_cast<size_t>(std::snprintf(names + n, sizeof(names) - n, " %s", kGuns[i]));
        Log("Hands: the hands on the guns' magazines as redone on 2026-12-23, the MP7's and the KH2002's closing on theirs once it's clear of the gun:%s (weapon.txt fits1223 1%s: src/fits1223.h)", names,
            kOnByDefault && guns == Asked("") ? ", the default" : "");
    } else
        Log("Hands: the hands on the guns' magazines as before 2026-12-23 (weapon.txt fits1223 0%s)", kOnByDefault ? "" : ", or no line: the default");
}

// A row's copy with its magazine's hand swapped: its gun's bit. 0: its hand isn't in the lists.
inline uint32_t Swapped(const handmag::Gun& from, handmag::Gun& to) {
    to = from;
    uint32_t any = 0;
    for (const Swap& s : kSwaps)
        if (from.hold && (from.hold == s.was || from.hold == s.was1221)) {
            to.hold = s.hold, to.fingers = s.fingers, to.takeByHold = true, any = BitOf(s.gun, std::strlen(s.gun));  // (taken where it's drawn: holdtake.h)
            break;
        }
    for (const Carry& c : kCarries)
        if (to.hold && to.hold == c.hold)
            to.carryFingers = c.fingers, to.carryOpen = c.open, to.carryShut = c.shut, any = BitOf(c.gun, std::strlen(c.gun));
    return any;
}

struct Copy {
    const handmag::Gun* from = nullptr;
    uint32_t bit = 0;  // its gun's; 0: nothing of it is swapped
    handmag::Gun gun{};
};
inline Copy (&Copies())[96] {  // (a gun's row and its "fits1221" copy are two)
    static Copy s_copies[96];
    return s_copies;
}
// The row a gun handed on by Of is of (itself, if it's no copy).
inline const handmag::Gun* RowOf(const handmag::Gun* gun) {
    const char* const first = reinterpret_cast<const char*>(&Copies()[0]);
    const size_t at = static_cast<size_t>(reinterpret_cast<const char*>(gun) - first);
    return gun && at < sizeof(Copies()) ? Copies()[at / sizeof(Copy)].from : gun;
}

// The gun's row as its hands are to be: itself with the word off or without its name. Any thread; a gun's copy is made once and stays.
inline const handmag::Gun* Of(const handmag::Gun* gun) {
    if (!gun || !On())
        return gun;
    Copy(&s_copies)[96] = Copies();
    static std::atomic<int> s_count{0};
    static std::mutex s_mutex;
    const auto find = [&]() -> const handmag::Gun* {
        for (int i = 0, n = s_count.load(std::memory_order_acquire); i < n; ++i)
            if (s_copies[i].from == gun)
                return s_copies[i].bit & State().load(std::memory_order_relaxed) ? &s_copies[i].gun : gun;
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
    c.bit = Swapped(*gun, c.gun);
    s_count.store(n + 1, std::memory_order_release);
    return find();
}

}  // namespace fits1223
