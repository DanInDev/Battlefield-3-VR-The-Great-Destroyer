#pragma once
// The game's own thrown grenade, found in its client world while it flies (2026-12-23): where it is each frame, and its mesh's hide time. Read in bf3_mem.exe
// and in the 2026-12-10 update's image; nothing of it is a fixed address but the client world's (gamebuild.h), so it's the same in both.
//
// The client world keeps its entities by class (pickups.cpp's lists: +0x820 the lists, +0x824 their end, +0x834 the first class id; each list {first
// segment, creator}; a segment +0 begin, +4 end, +0x18 next, +0x1C how many live). A grenade there is a ClientGrenadeEntity (class ids 0x285-0x286; in the
// update 0x2D4-0x2D5), and before the server's own has come a ClientProxyGrenadeEntity (0x281; 0x2D0). Its data is at +0x14: ProjectileEntityData, the
// very one the M67's shot names, which is how it's known here, not by its class id. What the class is, is read from its own code:
//   - vtable +0x0BC, its mesh: movss xmm0,[ecx+64h]; ucomiss xmm0,[0]; ...; xor eax,eax; ret; mov eax,[ecx+M]; ret: no mesh while the float at +0x64
//     isn't 0. That float is its data's InitMeshHideTime (+0x80), copied as it's made (010D860F), and each update takes its time off it (00FE4ED9,
//     010CB0F7). So a mesh is left out of every eye, shadow and pass by its own entity alone, and comes back by itself.
//   - vtable +0x110, where it's drawn: lea eax,[ecx+T]; ret: its transform, four rows of four, its place the last (T 0x170, the proxy's 0x120).
// An entity whose code reads otherwise is none of these: left alone.
//
// Pure: the reading is the caller's (tools/grenadeflighttest.cpp gives it a made-up memory, and the images' own code).

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace grenadereal {

constexpr uint32_t kLists = 0x820, kListsEnd = 0x824, kFirstClass = 0x834;
constexpr uint32_t kSegmentNext = 0x18, kSegmentLive = 0x1C;
constexpr uint32_t kEntityData = 0x14, kHideLeft = 0x64;
constexpr uint32_t kSlotMesh = 0xBC, kSlotPlace = 0x110;
constexpr uint32_t kDataHideTime = 0x80;                      // ProjectileEntityData.InitMeshHideTime (s)
constexpr uint16_t kClassFrom = 0x260, kClassTo = 0x300;      // where the projectiles' classes are looked for (both builds')
constexpr int kMost = 16;

// The classes' own code (above). False: not one of these.
inline bool MeshCode(const uint8_t* c, size_t n, uint32_t& mesh) {
    static constexpr int kWant[] = {0xF3, 0x0F, 0x10, 0x41, 0x64, 0x0F, 0x2E, 0x05, -1, -1, -1, -1, 0x9F, 0xF6, 0xC4, 0x44, 0x7B, 0x03, 0x33, 0xC0, 0xC3, 0x8B, 0x81};
    constexpr size_t kLong = sizeof(kWant) / sizeof(kWant[0]);
    if (n < kLong + 4)
        return false;
    for (size_t i = 0; i < kLong; ++i)
        if (kWant[i] >= 0 && c[i] != kWant[i])
            return false;
    std::memcpy(&mesh, c + kLong, 4);
    return mesh >= 0x68 && mesh < 0x400;
}
inline bool PlaceCode(const uint8_t* c, size_t n, uint32_t& at) {
    if (n < 7 || c[0] != 0x8D || c[1] != 0x81 || c[6] != 0xC3)
        return false;
    std::memcpy(&at, c + 2, 4);
    return at >= 0x68 && at < 0x400 && at % 16 == 0;
}

struct One {
    uint32_t entity = 0;
    uint32_t vtable = 0;
    float place[3] = {};
    float hideLeft = 0.0f;  // s till its mesh is drawn (0: it is)
    bool mesh = false;      // it has a mesh of its own (the proxy's goes to the grenade that takes over from it)
};
// The classes met (kept through a throw: read once).
struct Known {
    struct Class {
        uint32_t vtable = 0, mesh = 0, place = 0;
        bool ok = false;
    };
    Class cls[8];
    int n = 0;
    uint16_t from = kClassFrom, to = kClassTo;  // the class ids looked through: all till one is found, then its own few
};

// Every grenade of that data in the client world, at most kMost, into out: how many; -1: the world isn't there or isn't as it should be. read(at, to, n)
// reads the game's memory, false for a place not there.
template <class Read>
int Find(const Read& read, uint32_t worldAt, uint32_t worldVtable, uint32_t data, Known& known, One* out) {
    const auto u32 = [&](uint32_t at, uint32_t& v) { return read(at, &v, 4u); };
    uint32_t world = 0, vtable = 0, lists = 0, listsEnd = 0;
    uint16_t first = 0;
    if (!data || !u32(worldAt, world) || !world || !u32(world, vtable) || vtable != worldVtable || !read(world + kFirstClass, &first, 2u) ||
        !u32(world + kLists, lists) || !u32(world + kListsEnd, listsEnd) || !lists || listsEnd <= lists)
        return -1;
    struct List {
        uint32_t segment, creator;
    };
    static_assert(sizeof(List) == 8);
    List all[kClassTo - kClassFrom] = {};
    const uint32_t from = std::max<uint32_t>(known.from, first), to = std::min<uint32_t>(known.to, first + (listsEnd - lists) / 8u);
    if (from >= to || to - from > static_cast<uint32_t>(kClassTo - kClassFrom) || !read(lists + 8u * (from - first), all, 8u * (to - from)))
        return -1;
    int found = 0;
    uint16_t seenFrom = kClassTo, seenTo = kClassFrom;
    for (uint32_t k = 0; k < to - from; ++k) {
        uint32_t segment = all[k].segment;
        for (int guard = 0; segment && guard < 8; ++guard) {
            uint32_t head[8];
            if (!read(segment, head, sizeof(head)))
                break;
            const uint32_t room = head[1] >= head[0] && head[1] - head[0] <= 4u * 4096u ? (head[1] - head[0]) / 4u : 0u;
            const uint32_t live = std::min({head[kSegmentLive / 4], room, 64u});
            uint32_t entities[64];
            if (live && read(head[0], entities, 4u * live))
                for (uint32_t i = 0; i < live && found < kMost; ++i) {
                    uint32_t own[6];
                    if (!entities[i] || !read(entities[i], own, sizeof(own)) || own[kEntityData / 4] != data)
                        continue;
                    Known::Class* c = nullptr;
                    for (int j = 0; j < known.n; ++j)
                        if (known.cls[j].vtable == own[0])
                            c = &known.cls[j];
                    if (!c) {
                        if (known.n >= 8)
                            continue;
                        c = &known.cls[known.n++];
                        *c = Known::Class{};
                        c->vtable = own[0];
                        uint32_t meshFn = 0, placeFn = 0;
                        uint8_t meshCode[27], placeCode[7];
                        c->ok = u32(own[0] + kSlotMesh, meshFn) && u32(own[0] + kSlotPlace, placeFn) && read(meshFn, meshCode, sizeof(meshCode)) &&
                                read(placeFn, placeCode, sizeof(placeCode)) && MeshCode(meshCode, sizeof(meshCode), c->mesh) &&
                                PlaceCode(placeCode, sizeof(placeCode), c->place);
                    }
                    if (!c->ok)
                        continue;
                    One one;
                    one.entity = entities[i], one.vtable = own[0];
                    uint32_t mesh = 0;
                    if (!read(one.entity + c->place + 0x30, one.place, sizeof(one.place)) || !read(one.entity + kHideLeft, &one.hideLeft, 4u) ||
                        !u32(one.entity + c->mesh, mesh) || !std::isfinite(one.place[0]) || !std::isfinite(one.place[1]) || !std::isfinite(one.place[2]) ||
                        !std::isfinite(one.hideLeft))
                        continue;
                    one.mesh = mesh != 0;
                    out[found++] = one;
                    seenFrom = std::min(seenFrom, static_cast<uint16_t>(from + k));
                    seenTo = std::max(seenTo, static_cast<uint16_t>(from + k + 1));
                }
            segment = head[kSegmentNext / 4];
        }
    }
    if (found) {
        // (The proxy's class and the grenade's are five apart: both kept in the looking.)
        known.from = static_cast<uint16_t>(std::max<int>(kClassFrom, seenFrom - 8));
        known.to = static_cast<uint16_t>(std::min<int>(kClassTo, seenTo + 8));
    }
    return found;
}

// This throw's own among them, chosen once and kept to: the nearest ours of those not there before its key, and with it the one more that comes with it
// (the proxy and the grenade that takes over from it: within kPair of it, within kPairFor of the choice; later only in the place of one that went away
// before any fuse is out). Any other grenade of that data, however near it lands, is none of this throw's: never hidden, never followed.
constexpr float kPair = 1.5f;        // m
constexpr float kPairFor = 0.3f;     // s
constexpr float kNoFuse = 1.0f;      // s from the choice: sooner nothing goes off by itself (the M67's fuse is 3.6 s)
constexpr float kTakesOver = 0.15f;  // s without it, that soon: still waited for the one that takes over
struct Chosen {
    uint32_t entity[2] = {};
    int n = 0;
    float at[3] = {};  // where the one followed was last
};
struct Mine {
    int n = 0;
    One one[2];
    int seen = -1;  // of one[]: the one to be led onto (-1 none): the one with a mesh, else the first chosen
};
// near3: ours now; within: how far off it the choice may be; since: s since the choice (anything before it).
inline Mine Ours(const One* all, int count, const uint32_t* before, int beforeCount, const float near3[3], float within, Chosen& c, float since) {
    const auto apart = [](const float a[3], const float b[3]) {
        const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
        return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    };
    const auto isMine = [&](uint32_t e) { return (c.n > 0 && c.entity[0] == e) || (c.n > 1 && c.entity[1] == e); };
    const auto isNew = [&](uint32_t e) {
        for (int k = 0; k < beforeCount; ++k)
            if (before[k] == e)
                return false;
        return !isMine(e);
    };
    const auto nearest = [&](const float* a, const float* b, float most) {
        int best = -1;
        for (int i = 0; i < count; ++i) {
            const float d = b ? std::min(apart(all[i].place, a), apart(all[i].place, b)) : apart(all[i].place, a);
            if (isNew(all[i].entity) && d <= most)
                most = d, best = i;
        }
        return best;
    };
    if (!c.n) {
        const int k = nearest(near3, nullptr, within);
        if (k < 0)
            return Mine{};
        c.entity[c.n++] = all[k].entity;
        std::memcpy(c.at, all[k].place, sizeof(c.at));
        since = 0.0f;
    }
    if (c.n == 1) {
        bool there = false;
        for (int i = 0; i < count; ++i)
            there = there || all[i].entity == c.entity[0];
        if (since <= (there ? kPairFor : kNoFuse))
            if (const int k = nearest(c.at, near3, kPair); k >= 0)
                c.entity[c.n++] = all[k].entity;
    }
    Mine m;
    for (int j = 0; j < c.n; ++j)
        for (int i = 0; i < count; ++i)
            if (all[i].entity == c.entity[j]) {
                m.one[m.n] = all[i];
                if (m.seen < 0 || (all[i].mesh && !m.one[m.seen].mesh))
                    m.seen = m.n;
                ++m.n;
                break;
            }
    if (m.seen >= 0)
        std::memcpy(c.at, m.one[m.seen].place, sizeof(c.at));
    return m;
}
// None of them there: it went off (two frames running, a reading missed is none; so soon that no fuse is out, the one that takes over still to come).
inline bool WentOff(const Chosen& c, float since, int frames, float goneFor) {
    return frames >= 2 && !(c.n == 1 && since < kNoFuse && goneFor < kTakesOver);
}

}  // namespace grenadereal
