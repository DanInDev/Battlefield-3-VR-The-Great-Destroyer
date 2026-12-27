#pragma once
// The game's own standing claymore, found in its world's lists (docs/research/charges.md, section 8): the entity whose data is the one the claymore's
// shot makes (its FiringFunctionData's ProjectileData), in the server's world (which counts it and sets it off) and in the client's (which is drawn).
// Read only, a few hundred entities a frame. Header only, every read through the caller's: src/whackrun.cpp's in the game, a made-up world's in
// tools/whackdowntest.cpp.
//
// The world's lists: 8 bytes a class {first segment, ...}; a segment: +0 its entities' pointers, +4 their end, +0x18 the next, +0x1C how many are live
// (pickups.cpp WalkWorld reads the pickups' own the same way). An entity: +0 its class's vtable, +8 flags, +0x1C its transform (bit 0x40000: one of an
// indexed row of them). The mine's class is learned from the first one found; after that only its own list is read.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>

namespace minefind {

constexpr uint32_t kLists = 0x820, kListsEnd = 0x824, kSegmentNext = 0x18, kSegmentLive = 0x1C;
constexpr uint32_t kTransform = 0x1C, kFlags = 8, kIndexed = 0x40000;
constexpr uint32_t kServerData = 0x14, kClientData = 0xF0;  // ExplosionPackEntity's data pointer, the server's and the client's
constexpr uint32_t kServerAttached = 0x100;                 // the server's: 1 once it's fixed to what it met
constexpr int kClassesMost = 4096, kSegmentsMost = 256;

struct Found {
    uint32_t entity = 0;
    float at[16] = {};  // rows: right, up, front, place
};
// One world's look: where it has got to, the class once learned.
struct Look {
    uint32_t world = 0;     // the world looked at; another one: from the start, nothing learned
    int learned = -1;       // the mine's class's list
    int list = 0, segments = 0;
    uint32_t segment = 0, at = 0;
    int left = 0;
    int entities = 0;       // read in this round
};

// read(address, out, bytes): false when it can't be read.
template <class Read>
bool TransformOf(const Read& read, uint32_t entity, float out[16]) {
    uint32_t at = 0, flags = 0;
    if (!read(entity + kTransform, &at, 4) || !at || !read(entity + kFlags, &flags, 4))
        return false;
    if (flags & kIndexed) {
        uint8_t index = 0;
        if (!read(at + 6, &index, 1))
            return false;
        at += 0x10 + 0x50u * index;
    }
    if (!read(at, out, 64))
        return false;
    for (int i = 0; i < 16; ++i)
        if (!std::isfinite(out[i]) || std::fabs(out[i]) > 1e6f)
            return false;
    return true;
}

// Reads on for up to `most` entities (and as many lists): found[] filled with those whose data is `data`, n of them more. True as a round is through
// (every list, or the learned one alone). worldAt: the address of the world's pointer; worldVt its vtable (another: nothing read).
template <class Read>
bool Step(const Read& read, Look& l, uint32_t worldAt, uint32_t worldVt, uint32_t dataAt, uint32_t data, int most, Found* found, int foundMost, int& n) {
    uint32_t world = 0, vt = 0, lists = 0, end = 0;
    if (!data || !read(worldAt, &world, 4) || !world || !read(world, &vt, 4) || vt != worldVt || !read(world + kLists, &lists, 4) || !read(world + kListsEnd, &end, 4) ||
        !lists || end <= lists) {
        l = Look{};
        return false;
    }
    if (world != l.world) {
        l = Look{};
        l.world = world;
    }
    const int classes = static_cast<int>(std::min<uint32_t>((end - lists) / 8, kClassesMost));
    if (l.learned >= classes)
        l.learned = -1;
    for (int budget = most; budget > 0;) {
        if (l.left <= 0 && !l.segment) {  // the next list
            if (l.learned >= 0 ? l.list == classes : l.list >= classes) {
                l.list = 0, l.entities = 0;
                return true;
            }
            const int list = l.learned >= 0 ? l.learned : l.list;
            l.list = l.learned >= 0 ? classes : l.list + 1;
            l.segments = 0;
            --budget;
            if (!read(lists + 8u * static_cast<uint32_t>(list), &l.segment, 4))
                l.segment = 0;
            continue;
        }
        if (l.left <= 0) {  // the next segment
            uint32_t head[8] = {};
            const uint32_t segment = l.segment;
            l.segment = 0;
            --budget;
            if (++l.segments > kSegmentsMost || !read(segment, head, sizeof(head)))
                continue;
            l.segment = head[kSegmentNext / 4];
            const uint32_t all = head[1] >= head[0] && head[1] - head[0] <= 4u * 65536 ? (head[1] - head[0]) / 4 : 0;
            l.at = head[0], l.left = static_cast<int>(std::min(all, static_cast<int32_t>(head[kSegmentLive / 4]) > 0 ? head[kSegmentLive / 4] : 0u));
            continue;
        }
        uint32_t entities[64] = {};
        const int now = std::min({l.left, budget, 64});
        if (!read(l.at, entities, static_cast<size_t>(now) * 4)) {
            l.left = 0;
            continue;
        }
        for (int i = 0; i < now; ++i) {
            uint32_t its = 0;
            if (!entities[i] || !read(entities[i] + dataAt, &its, 4) || its != data)
                continue;
            Found f;
            f.entity = entities[i];
            if (!TransformOf(read, f.entity, f.at) || n >= foundMost)
                continue;
            found[n++] = f;
            if (l.learned < 0)
                l.learned = l.list - 1;
        }
        l.at += 4u * static_cast<uint32_t>(now), l.left -= now, l.entities += now, budget -= now;
    }
    return false;
}

}  // namespace minefind
