#pragma once

// The game's controller, made after its start (pad.cpp). BF3 looks for controllers once, as it starts, and with none found it never asks XInput: pad.cpp
// adds one in the middle of that look. In a VU client the mod comes in too late for it: the list is made, with the keyboard and the mouse alone (read in
// a running client, 2026-12-26: 2 devices, 0 controllers), so the walking stick was W/A/S/D there, whole or nothing, and the right stick reached nothing.
//
// The list is the game's one device manager, a static object (kManager; its getter 0x00FDA710, the only place that names it). Its fields:
//   +0x00 its vtable (0x02140814)   +0x04 +0x08 +0x0C the devices: first, end, end of the room   +0x24 how many XInput controllers
// (from the constructor 0x00FD7DD0, which makes room for 8, the add 0x00FD90F0 and the callback 0x00FD93F0, which counts at +0x24). The game walks it by
// index through two of its virtuals: how many (entry 1, 0x00FC7DF0) and the one at (entry 2, 0x00FC7E00). So the mod's controller is added inside a
// "how many": on the thread that is about to walk the list, before it's told the number. The manager's vtable pointer is pointed at a copy with that one
// entry the mod's, and back after the first call. No code of the game's is written.
//
// Only with room left in the list (a list that grew would move under another reader), and only with everything as read here. Pure: memory is read
// through the caller's reader; tools/globalpadtest.cpp.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "gamebuild.h"

namespace latepad {

constexpr gamebuild::Va kGetter = 0x00FDA710;    // the manager's getter: made at its first call, then the devices looked for once
constexpr gamebuild::Va kManager = 0x02385AD4;
constexpr gamebuild::Va kLookWanted = 0x022C2E40;  // the byte it clears as it looks for the devices: 1 till then
constexpr gamebuild::Va kVtable = 0x02140814;
constexpr gamebuild::Va kCount = 0x00FC7DF0;     // entry 1: how many devices
constexpr size_t kCountEntry = 1, kEntries = 17;  // (the entries as far as the table's own go; one before it is its type's)
// The getter's code from its start: it names its guard, the manager twice, its constructor and the byte.
constexpr uint8_t kGetterStart[] = {0xB8, 0x01, 0x00, 0x00, 0x00, 0x84, 0x05, 0xFC, 0x5A, 0x38, 0x02, 0x75, 0x1D, 0x09, 0x05, 0xFC, 0x5A, 0x38,
                                    0x02, 0xB9, 0xD4, 0x5A, 0x38, 0x02};
constexpr uint8_t kLookStart[] = {0x80, 0x3D, 0x40, 0x2E, 0x2C, 0x02, 0x00, 0x74, 0x24};  // at kGetter + 0x2A
constexpr size_t kLookAt = 0x2A;
constexpr uint8_t kCountStart[] = {0x8B, 0x41, 0x08, 0x2B, 0x41, 0x04, 0xC1, 0xF8, 0x02, 0xC3};  // (end - first) / 4

struct Manager {
    uint32_t vtable, first, end, room, unused[5], pads;
};
static_assert(sizeof(Manager) == 0x28);

enum class Look : uint8_t {
    kUnknown,  // not the code read here (another build): nothing done
    kNotYet,   // the game hasn't looked for its devices: pad.cpp's own way adds one as it does
    kHasOne,   // a controller is there
    kOdd,      // the list isn't as expected: nothing done
    kAdd,      // looked, none found, room for one
};
inline const char* Say(Look l) {
    switch (l) {
    case Look::kUnknown: return "its code isn't the one read";
    case Look::kNotYet: return "it hasn't looked for its devices yet";
    case Look::kHasOne: return "it has a controller";
    case Look::kOdd: return "its list of devices isn't as expected";
    case Look::kAdd: return "it looked and found none";
    }
    return "?";
}

template <class Reader>
Look At(const Reader& read, Manager& m) {
    uint8_t getter[sizeof(kGetterStart)], look[sizeof(kLookStart)], count[sizeof(kCountStart)], wanted = 1;
    const uint32_t code = static_cast<uint32_t>(static_cast<uintptr_t>(kGetter)), counts = static_cast<uint32_t>(static_cast<uintptr_t>(kCount));
    // (The build these were read in alone: a later one has no rows for them, and its addresses are nowhere.)
    if (!read(code, getter, sizeof(getter)) || std::memcmp(getter, kGetterStart, sizeof(getter)) != 0 ||
        !read(code + static_cast<uint32_t>(kLookAt), look, sizeof(look)) || std::memcmp(look, kLookStart, sizeof(look)) != 0 ||
        !read(counts, count, sizeof(count)) || std::memcmp(count, kCountStart, sizeof(count)) != 0)
        return Look::kUnknown;
    if (!read(static_cast<uint32_t>(static_cast<uintptr_t>(kLookWanted)), &wanted, 1) ||
        !read(static_cast<uint32_t>(static_cast<uintptr_t>(kManager)), &m, sizeof(m)))
        return Look::kOdd;
    if (wanted || !m.vtable)
        return Look::kNotYet;
    uint32_t entry = 0;
    if (m.vtable != static_cast<uint32_t>(static_cast<uintptr_t>(kVtable)) || !read(m.vtable + 4 * static_cast<uint32_t>(kCountEntry), &entry, 4) || entry != counts)
        return Look::kOdd;
    if (m.pads)
        return m.pads <= 4 ? Look::kHasOne : Look::kOdd;
    if (!m.first || m.end < m.first || m.room < m.end || (m.end - m.first) % 4 || m.room - m.end < 4 || m.room - m.first > 4 * 64)
        return Look::kOdd;
    return Look::kAdd;
}

}  // namespace latepad
