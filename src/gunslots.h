#pragma once

// Together mode (issue #30): the soldier's weapon slots as the game's client Lua (bfvr-sync) reads them from its own soldier and tells the
// VR mod on 127.0.0.1: GET /gun/slots/<current>/<name 0>|<name 1>|...|<name 9>. A VU client has no server soldier in its process (the
// campaign's way to the slots, god::ServerSoldier, is 0 there), but its Lua has the client soldier's weaponsComponent: which slot is in the
// hands and each slot's blueprint name ("Weapons/M16A4/M16A4"), an empty name for an empty slot. Header only: tools/gunslotstest.cpp.

#include <cstddef>
#include <cstdint>
#include <cstring>

namespace gunslots {

constexpr int kSlots = 10;     // the slots told, as pickups.h counts them (kMostSlots)
constexpr size_t kName = 48;   // a name's room with its end, as pickups.h's kName: a longer one is cut

struct Slots {
    int current = -1;                // the slot in the hands; -1 none (no soldier, or the Lua said "none")
    char name[kSlots][kName] = {};   // each slot's blueprint name, "" for an empty slot
};

// Which weapon each slot holds, not only its kind (#72): GET /gun/serials/<n 0>.<n 1>. ... .<n 9>, each VU's own number of the weapon (its instanceId),
// 0 none. A line of its own, so a DLL from before it still reads the names. The text up to the request line's space or end: ten numbers of
// 32 bits; anything else is refused, and all are 0.
struct Serials {
    uint32_t of[kSlots] = {};
};
inline bool ParseSerials(const char* p, Serials& out) {
    out = Serials{};
    if (!p)
        return false;
    Serials read;
    for (int slot = 0; slot < kSlots; ++slot) {
        if (*p < '0' || *p > '9')
            return false;
        uint64_t n = 0;
        for (; *p >= '0' && *p <= '9'; ++p)
            if ((n = n * 10 + static_cast<uint64_t>(*p - '0')) > 0xFFFFFFFFull)
                return false;
        read.of[slot] = static_cast<uint32_t>(n);
        if (slot + 1 < kSlots && *p++ != '.')
            return false;
    }
    if (*p != 0 && *p != ' ' && *p != '\r' && *p != '\n')
        return false;
    out = read;
    return true;
}

// The text after "GET /gun/slots/", up to the request line's space or end: "<current>/<names>" or "none". Each name printable ASCII
// without '|' or a space; at most kSlots names (more: refused); fewer: the rest empty. current from -1 to kSlots - 1. False, and out
// left as "none", for anything else.
// The path as it comes, percent-encoded ("%7C" for '|': VU's Net:GetHTTPAsync encodes it, the bench of 2026-12-02), decoded first; a '%'
// not followed by two hex digits refuses the line.
inline bool Parse(const char* raw, Slots& out) {
    out = Slots{};
    if (!raw)
        return false;
    auto end = [](char c) { return c == 0 || c == ' ' || c == '\r' || c == '\n'; };
    auto hex = [](char c) { return c >= '0' && c <= '9' ? c - '0' : c >= 'a' && c <= 'f' ? c - 'a' + 10 : c >= 'A' && c <= 'F' ? c - 'A' + 10 : -1; };
    char decoded[kSlots * kName * 2 + 16];
    size_t used = 0;
    for (const char* q = raw; !end(*q); ++q) {
        if (used + 1 >= sizeof(decoded))
            return false;
        if (*q == '%') {
            const int hi = hex(q[1]), lo = hi >= 0 ? hex(q[2]) : -1;
            if (lo < 0)
                return false;
            const char c = static_cast<char>(hi * 16 + lo);
            if (end(c))
                return false;
            decoded[used++] = c;
            q += 2;
        } else {
            decoded[used++] = *q;
        }
    }
    decoded[used] = 0;
    const char* text = decoded;
    if (text[0] == 'n' && text[1] == 'o' && text[2] == 'n' && text[3] == 'e' && end(text[4]))
        return true;
    const char* p = text;
    bool negative = false;
    if (*p == '-')
        negative = true, ++p;
    if (*p < '0' || *p > '9')
        return false;
    int current = 0;
    while (*p >= '0' && *p <= '9') {
        current = current * 10 + (*p - '0');
        if (current > 99)
            return false;
        ++p;
    }
    if (negative)
        current = -current;
    if (current < -1 || current >= kSlots || *p != '/')
        return false;
    ++p;
    Slots read;
    read.current = current;
    int slot = 0;
    size_t length = 0;
    for (;; ++p) {
        if (end(*p) || *p == '|') {
            if (slot >= kSlots)
                return false;
            read.name[slot][length < kName ? length : kName - 1] = 0;
            ++slot, length = 0;
            if (end(*p))
                break;
            continue;
        }
        if (*p < 0x21 || *p > 0x7E)
            return false;
        if (length + 1 < kName)
            read.name[slot < kSlots ? slot : 0][length] = *p;
        ++length;
    }
    out = read;
    return true;
}

// How long the same gun has been in the hands by the told slots (#116). The campaign's rifle takes its magazine from the pouch only once its firing
// state has been the one in the hands for 1.5 s (ammo.cpp RifleFiringInHand: a magazine in the hand goes with a switch); a server's client has no
// firing state, so the slot and its name stand for it. See: every frame, what is in the hands now; For: the same slot and name since at least ms.
struct Steady {
    int slot = -1;
    char name[kName] = {};
    unsigned long long since = 0;

    void See(int current, const char* now, unsigned long long at) {
        if (!now || current < 0)
            current = -1, now = "";
        if (current == slot && std::strncmp(name, now, kName - 1) == 0)
            return;
        slot = current;
        since = at;
        size_t i = 0;
        for (; i + 1 < kName && now[i]; ++i)
            name[i] = now[i];
        name[i] = 0;
    }
    bool For(unsigned long long at, unsigned long long ms) const { return slot >= 0 && name[0] && at - since >= ms; }
};

}  // namespace gunslots
