#pragma once

// The game's controller, made after its start (pad.cpp). BF3 looks for controllers once, as it starts, and with none found it never asks XInput: pad.cpp
// adds one in the middle of that look. In a VU client the mod comes in too late for it: the list is made, with the keyboard and the mouse alone (read in
// a running client, 2026-12-26: 2 devices, 0 controllers), so the walking stick was W/A/S/D there, whole or nothing, and the right stick reached nothing.
//
// What the game keeps (read in build\vu_mem.exe, VU's client; the campaign's build is the same there):
//   0x02385AD4  its device manager, a static object: +0x00 its vtable 0x02140814, +0x04 +0x08 +0x0C the devices (first, end, end of the room), +0x24 how
//               many are XInput's. Its getter 0x00FDA710 makes it and looks for the devices once, clearing the byte 0x022C2E40.
//   0x022C2CE8  its pad: +0x120 the device it reads, picked once: 0x00FDB620 (this pad to 0x00FDAD80) takes the first device that is neither the keyboard
//               nor the mouse and sets what each of its buttons and axes is.
//   0x00FCE490  the pad's update, each frame on the input's own thread: with no device at +0x120 it does nothing.
// So on the update's own thread, before one update: the device added by the game's own callback (pad.cpp's AddController), then its own pick run again.
// Nothing else reads the list after the start (a "how many" swapped for ours there was never called: the first try, 2026-12-26).
//
// Only with everything as read here. Pure: memory is read through the caller's reader; tools/globalpadtest.cpp.

#include <cstddef>
#include <cstdint>
#include <cstring>

#include "gamebuild.h"

namespace latepad {

constexpr gamebuild::Va kGetter = 0x00FDA710, kManager = 0x02385AD4, kLookWanted = 0x022C2E40, kVtable = 0x02140814;
constexpr gamebuild::Va kPad = 0x022C2CE8, kPick = 0x00FDB620, kPicking = 0x00FDAD80, kUpdate = 0x00FCE490;
constexpr uint32_t kPadDevice = 0x120;  // the pad's device

// The code, each from its start: the getter names its guard, the manager, its constructor and the byte; the pick names the pad; the picking calls the
// getter; the update as it's hooked, and its test of the pad's device.
constexpr uint8_t kGetterStart[] = {0xB8, 0x01, 0x00, 0x00, 0x00, 0x84, 0x05, 0xFC, 0x5A, 0x38, 0x02, 0x75, 0x1D, 0x09, 0x05, 0xFC, 0x5A, 0x38,
                                    0x02, 0xB9, 0xD4, 0x5A, 0x38, 0x02};
constexpr uint8_t kLookStart[] = {0x80, 0x3D, 0x40, 0x2E, 0x2C, 0x02, 0x00, 0x74, 0x24};
constexpr uint8_t kPickStart[] = {0xB9, 0xE8, 0x2C, 0x2C, 0x02, 0xE9, 0x56, 0xF7, 0xFF, 0xFF};
constexpr uint8_t kPickingStart[] = {0x83, 0xEC, 0x0C, 0x53, 0x55, 0x56, 0x57, 0x8B, 0xF1, 0xE8, 0x82, 0xF9, 0xFF, 0xFF};
constexpr uint8_t kUpdateStart[] = {0x83, 0xEC, 0x0C, 0x53, 0x55, 0x56, 0x8B, 0xF1, 0x8D, 0x6E, 0x04, 0x57};
constexpr uint8_t kUpdateTest[] = {0x83, 0x3D, 0x08, 0x2E, 0x2C, 0x02, 0x00, 0x0F, 0x95, 0xC0};
struct Code {
    gamebuild::Va at;
    uint32_t plus;
    const uint8_t* bytes;
    uint32_t size;
};
constexpr Code kCode[] = {
    {kGetter, 0, kGetterStart, sizeof(kGetterStart)},    {kGetter, 0x2A, kLookStart, sizeof(kLookStart)}, {kPick, 0, kPickStart, sizeof(kPickStart)},
    {kPicking, 0, kPickingStart, sizeof(kPickingStart)}, {kUpdate, 0, kUpdateStart, sizeof(kUpdateStart)}, {kUpdate, 0x6E, kUpdateTest, sizeof(kUpdateTest)},
};

struct Manager {
    uint32_t vtable, first, end, room, unused[5], pads;
};
static_assert(sizeof(Manager) == 0x28);

enum class Look : uint8_t {
    kUnknown,  // not the code read here (another build): nothing done
    kNotYet,   // the game hasn't looked for its devices: pad.cpp's own way adds one as it does
    kHasOne,   // a controller is there
    kOdd,      // the list isn't as expected: nothing done
    kAdd,      // looked, none found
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

inline uint32_t Now(const gamebuild::Va& v) { return static_cast<uint32_t>(static_cast<uintptr_t>(v)); }

// codeToo: the code's bytes looked at as well (not from inside the hook, which has changed the update's).
template <class Reader>
Look At(const Reader& read, Manager& m, bool codeToo = true) {
    // (The build these were read in alone: a later one has no rows for them, and its addresses are nowhere.)
    for (const Code& c : kCode) {
        uint8_t is[32];
        if (codeToo && (!read(Now(c.at) + c.plus, is, c.size) || std::memcmp(is, c.bytes, c.size) != 0))
            return Look::kUnknown;
    }
    uint8_t wanted = 1;
    uint32_t device = 0;
    if (!read(Now(kLookWanted), &wanted, 1) || !read(Now(kManager), &m, sizeof(m)) || !read(Now(kPad) + kPadDevice, &device, 4))
        return Look::kOdd;
    if (wanted || !m.vtable)
        return Look::kNotYet;
    if (m.vtable != Now(kVtable))
        return Look::kOdd;
    if (m.pads || device)
        return m.pads <= 4 ? Look::kHasOne : Look::kOdd;
    if (!m.first || m.end < m.first || m.room < m.end || (m.end - m.first) % 4 || m.room - m.first > 4 * 64)
        return Look::kOdd;
    return Look::kAdd;
}

// After the add and the pick: a controller counted and the pad's device there. (The pick's own answer is yes either way: bl is 1 from 0x00FDADAD on.)
template <class Read>
bool Picked(const Read& read) {
    Manager m{};
    uint32_t device = 0;
    return read(Now(kManager), &m, sizeof(m)) && read(Now(kPad) + kPadDevice, &device, 4) && m.pads >= 1 && m.pads <= 4 && device;
}

}  // namespace latepad
