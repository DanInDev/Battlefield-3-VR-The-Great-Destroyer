// The walls the levels never draw (src/unseenwall.h, header only, as src/ground.cpp's rays ask it), in a made-up memory laid out as the running game's was read from
// outside on 2026-12-22.
//   N   the names: the walls and the desert's blocks, not a rock's simple shape, a gate's or a road's, nor the small boxes
//   G   a group of meshes: its walls' parts are let through, every other part stops; a big one takes a second frame to read and stops till then
//   K   what keeps a thing solid: a gap in the numbering, another count, another material, an owner that isn't its own, a member list that can't be
//   L   a level let go of and another's group at the same place: never a part of the new one by the old one's names
//   S   a thing of its own
//   R   memory that can't be read, anywhere: solid, and nothing read past what's there
//   F   how much is read a frame
//   M   by the material alone: a wall's detail shape, whose hit has the shape's own number for its part (Night Shift's balcony); what's drawn never so
//   W   a ray's way on behind a wall, through one closed all round and through more than four; the word; the wiring read from src
// Usage: unseenwalltest. The exit code is the number of failed checks.
#include "../src/unseenwall.h"

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include <vector>

namespace {

int g_checks = 0, g_failed = 0;
void Check(bool ok, const char* what, const char* format = "", ...) {
    char more[300] = "";
    va_list args;
    va_start(args, format);
    std::vsnprintf(more, sizeof(more), format, args);
    va_end(args);
    ++g_checks;
    if (!ok)
        ++g_failed;
    std::printf("%s %s %s\n", ok ? "ok  " : "FAIL", what, more);
}

// The made-up memory: pieces by where they begin.
struct Memory {
    std::map<uint32_t, std::vector<uint8_t>> pieces;
    uint32_t next = 0x10000000;
    mutable int reads = 0, bad = 0;
    int failAt = 0;  // the so many-th read fails (0: none)
    bool edge = false;  // a name ends where what's there to read ends
    uint32_t Put(size_t size) {
        const uint32_t at = next;
        pieces[at].assign(size, 0);
        next += static_cast<uint32_t>((size + 0x3F) & ~size_t{0xF});
        return at;
    }
    uint8_t* At(uint32_t at, size_t size) {
        auto it = pieces.upper_bound(at);
        if (it == pieces.begin())
            return nullptr;
        --it;
        return at - it->first + size <= it->second.size() ? it->second.data() + (at - it->first) : nullptr;
    }
    void W(uint32_t at, uint32_t v) {
        if (uint8_t* p = At(at, 4))
            std::memcpy(p, &v, 4);
        else
            ++bad;
    }
    uint32_t Text(const char* s) {
        const uint32_t at = Put(std::strlen(s) + (edge ? 1 : 96));
        std::memcpy(At(at, 1), s, std::strlen(s) + 1);
        return at;
    }
    bool Read(uint32_t at, void* out, size_t size) {
        ++reads;
        if (failAt && reads == failAt)
            return false;
        const uint8_t* p = At(at, size);
        if (!p)
            return false;
        std::memcpy(out, p, size);
        return true;
    }
};
struct Reader {
    Memory* m;
    bool operator()(uint32_t at, void* out, size_t size) const { return m->Read(at, out, size); }
};

struct Member {
    const char* name;
    int parts;  // 0: it has none
    int material;
};
struct Made {
    uint32_t entity, owner, data, members, head, physics, materialsAt, which;
    std::vector<int> first;
};
uint32_t Prop(Memory& m, const char* name) {
    const uint32_t prop = m.Put(0x80), mesh = m.Put(0x20);
    m.W(prop + unseenwall::kPropsMesh, mesh), m.W(mesh + unseenwall::kMeshsName, m.Text(name));
    return prop;
}
// A group as the game has it; entity: where (0: somewhere new).
Made Group(Memory& m, const std::vector<Member>& list, uint32_t entity = 0) {
    Made g{};
    g.entity = entity ? entity : m.Put(0xE0), g.owner = m.Put(0x60), g.data = m.Put(0x90), g.physics = m.Put(0x40), g.head = m.Put(0x40);
    const uint32_t before = m.Put(0x10 + list.size() * unseenwall::kMember);
    g.members = before + 0x10;
    m.W(before + 0xC, static_cast<uint32_t>(list.size()));
    int part = 0;
    std::vector<uint8_t> which;
    std::vector<int> kinds;
    for (size_t i = 0; i < list.size(); ++i) {
        const uint32_t at = g.members + static_cast<uint32_t>(i) * unseenwall::kMember;
        m.W(at + unseenwall::kMembersProp, Prop(m, list[i].name));
        g.first.push_back(part);
        m.W(at + unseenwall::kMembersFirst, list[i].parts ? static_cast<uint32_t>(part) : unseenwall::kNoPart);
        m.W(at + unseenwall::kMembersLast, list[i].parts ? static_cast<uint32_t>(part + list[i].parts - 1) : unseenwall::kNoPart);
        part += list[i].parts;
        size_t k = 0;
        while (k < kinds.size() && kinds[k] != list[i].material)
            ++k;
        if (k == kinds.size())
            kinds.push_back(list[i].material);
        which.insert(which.end(), static_cast<size_t>(list[i].parts), static_cast<uint8_t>(k));
    }
    g.which = m.Put(which.size() + 1), g.materialsAt = m.Put(kinds.size() * 4 + 4);
    if (!which.empty())
        std::memcpy(m.At(g.which, 1), which.data(), which.size());
    for (size_t k = 0; k < kinds.size(); ++k)
        m.W(g.materialsAt + 4 * static_cast<uint32_t>(k), static_cast<uint32_t>(kinds[k]) | 0x2000000u);  // (flags over the index, as the game's)
    m.W(g.entity + unseenwall::kOwner, g.owner), m.W(g.owner + unseenwall::kOwner, g.entity), m.W(g.owner + unseenwall::kOwnersData, g.data), m.W(g.data + unseenwall::kMembers, g.members);
    m.W(g.entity + unseenwall::kPhysicsData, g.physics), m.W(g.physics + unseenwall::kHead, g.head), m.W(g.head + unseenwall::kHeadParts, static_cast<uint32_t>(part));
    m.W(g.head + unseenwall::kHeadIndices, static_cast<uint32_t>(part)), m.W(g.head + unseenwall::kHeadIndicesAt, g.which);
    m.W(g.head + unseenwall::kHeadMaterials, static_cast<uint32_t>(kinds.size())), m.W(g.head + unseenwall::kHeadMaterialsAt, g.materialsAt);
    return g;
}
const char* kWall = "props/sp01/invisiblewall_Mesh";
const std::vector<Member> kStreet = {{"props/streetprops/bigfencewithdoor_01/bigfencewithdoor_01_b_Mesh", 3, 1164}, {"architecture/pillar_Mesh", 9, 12044}, {kWall, 4, 9154},
                                     {"props/streetprops/litter_01_Mesh", 0, 0},                                          {"objects/bench_Mesh", 2, 1164}};

using W = unseenwall::Walls<Reader>;
constexpr auto kSolid = unseenwall::Is::kSolid;
constexpr auto kUnseen = unseenwall::Is::kUnseen;
constexpr auto kNotYet = unseenwall::Is::kNotYet;

void Names() {
    const char* yes[] = {"props/sp01/invisiblewall_Mesh", "props/sp01/invisiblewall", "levels/sp_earthquake/props/invisiblewalleq1/invisiblewalleq1_mesh",
                         "objects/invisiblecollision_02/block_10m_mesh", "Objects/InvisibleCollision_02/Block_40m_Mesh"};
    const char* no[] = {"props/sp01/seenwall_Mesh", "objects/rocks_01/rock_01wall_simplecollision_mesh", "levels/sp_earthquake2/architecture/middleeasterngatebig_collision/middleeasterngatebig_collision_mesh",
                        "props/ground/roadquakeirak_01/quakeroad_01_collision_mesh", "levels/sp_bank/architecture/invisiblebank/invisiblebank_mesh",
                        "objects/invisiblecollision_01/invisiblecollision_01_scalable_mesh", "levels/sp_paris/collisioncube_01/collisioncube_01_mesh", "objects/invisiblecollision_02/sphere_2m_mesh",
                        "props/block_20m_mesh", "architecture/invisiblewallpaper/wall_mesh", ""};
    bool a = true, b = true;
    for (const char* n : yes)
        a = a && unseenwall::Name(n);
    for (const char* n : no)
        b = b && !unseenwall::Name(n);
    Check(a, "N1 the walls' and the desert's blocks' names, in either case");
    Check(b, "N2 no other's: a rock's simple shape, a gate's, a road's, the bank's, the small boxes, a folder called so");
    std::string longest(400, 'x');
    Check(!unseenwall::Name((longest + "/invisiblewall").c_str()), "N3 a name longer than any: read no further than it's kept");
}

void Groups() {
    Memory m;
    const Made g = Group(m, kStreet);
    W w{Reader{&m}};
    Check(w.Of(g.entity, true, 12, 9154, 1000) == kUnseen, "G1 a wall's first part let through, in the frame it was met");
    int through = 0;
    for (int p = 0; p < 18; ++p) {
        const int material = p < 3 || p >= 16 ? 1164 : p < 12 ? 12044 : 9154;
        through += w.Of(g.entity, true, p, material, 1000) == kUnseen;
    }
    Check(through == 4 && w.Of(g.entity, true, 11, 12044, 1000) == kSolid && w.Of(g.entity, true, 16, 1164, 1000) == kSolid && w.Of(g.entity, true, 15, 9154, 1000) == kUnseen,
          "G2 its four parts and no other of the group's 18", "(%d)", through);
    Check(w.Of(g.entity, true, -1, 9154, 1000) == kSolid && w.Of(g.entity, true, 18, 9154, 1000) == kSolid && w.Of(g.entity, true, 12, -1, 1000) == kSolid,
          "G3 no part, a part past the last, no material: solid");
    char name[96];
    w.NameOf(g.entity, true, 13, name);
    const unseenwall::Group* k = w.Known(g.entity);
    Check(!std::strcmp(name, kWall) && k && k->parts == 18 && k->count == 5 && k->n == 1 && w.Tell().passed == 6 && w.Tell().other == 1, "G4 what's told: its name, the group's counts", "(%s, %u passed, %u other)",
          name, w.Tell().passed, w.Tell().other);
    // A big one, 181 members as the levels' greatest: its walls the last.
    std::vector<Member> big(180, Member{"objects/bench_Mesh", 7, 1164});
    big.push_back({"objects/invisiblecollision_02/block_20m_Mesh", 1, 0});
    const Made b = Group(m, big);
    const auto first = w.Of(b.entity, true, 1260, 0, 2000), second = w.Of(b.entity, true, 1260, 0, 2000), next = w.Of(b.entity, true, 1260, 0, 2014);
    Check(first == kNotYet && second == kNotYet && next == kUnseen, "G5 181 kinds of things: read in two frames, solid till then");
    // Two kinds of walls one after another, and three places.
    const Made t = Group(m, {{kWall, 2, 9154}, {"levels/x/invisiblewalleq1_Mesh", 2, 8590}, {"a/b_Mesh", 1, 5}, {kWall, 1, 9154}, {"a/c_Mesh", 1, 5}, {kWall, 3, 9154}});
    Check(w.Of(t.entity, true, 1, 9154, 3000) == kUnseen && w.Of(t.entity, true, 3, 8590, 3000) == kUnseen && w.Of(t.entity, true, 4, 5, 3000) == kSolid && w.Of(t.entity, true, 5, 9154, 3000) == kUnseen &&
              w.Of(t.entity, true, 6, 5, 3000) == kSolid && w.Of(t.entity, true, 9, 9154, 3000) == kUnseen && w.Known(t.entity)->n == 3,
          "G6 walls of two kinds side by side, and in three places");
    Memory last;
    last.edge = true;
    const Made e = Group(last, kStreet);
    W v{Reader{&last}};
    Check(v.Of(e.entity, true, 14, 9154, 1000) == kUnseen && v.Of(e.entity, true, 4, 12044, 1000) == kSolid, "G7 names at the very end of what's there to read");
}

void Kept() {
    const auto solid = [](const char* what, const std::vector<Member>& list, void (*change)(Memory&, const Made&), int part, int material) {
        Memory m;
        const Made g = Group(m, list);
        if (change)
            change(m, g);
        W w{Reader{&m}};
        bool ok = !m.bad;
        for (int i = 0; i < 5; ++i)
            ok = ok && w.Of(g.entity, true, part, material, 1000 + 700 * static_cast<unsigned>(i)) == kSolid;
        Check(ok, what);
    };
    solid("K1 a gap in the numbering", kStreet, [](Memory& m, const Made& g) { m.W(g.members + unseenwall::kMember + unseenwall::kMembersFirst, 4); }, 12, 9154);
    solid("K2 a member's last part before its first", kStreet, [](Memory& m, const Made& g) { m.W(g.members + unseenwall::kMember + unseenwall::kMembersLast, 2); }, 12, 9154);
    solid("K3 the physics data has another count of parts", kStreet, [](Memory& m, const Made& g) { m.W(g.head, 19); }, 12, 9154);
    solid("K4 the hit is of another material", kStreet, nullptr, 12, 1164);
    solid("K5 the part's own material another", kStreet, [](Memory& m, const Made& g) { m.At(g.which + 12, 1)[0] = 0; }, 12, 9154);
    solid("K6 an owner that isn't this one's", kStreet, [](Memory& m, const Made& g) { m.W(g.owner + unseenwall::kOwner, g.entity + 0x100); }, 12, 9154);
    solid("K7 no owner", kStreet, [](Memory& m, const Made& g) { m.W(g.entity + unseenwall::kOwner, 0); }, 12, 9154);
    solid("K8 a member list of a million", kStreet, [](Memory& m, const Made& g) { m.W(g.members - 4, 1000000); }, 12, 9154);
    solid("K9 no members", kStreet, [](Memory& m, const Made& g) { m.W(g.members - 4, 0); }, 12, 9154);
    solid("K10 a name with no letters", kStreet, [](Memory& m, const Made& g) {
        uint32_t prop = 0, mesh = 0, text = 0;
        m.Read(g.members + 2 * unseenwall::kMember + unseenwall::kMembersProp, &prop, 4), m.Read(prop + unseenwall::kPropsMesh, &mesh, 4), m.Read(mesh + unseenwall::kMeshsName, &text, 4);
        m.At(text + 5, 1)[0] = 0x07;
    }, 12, 9154);
    solid("K11 a wall's name on no part of the thing met", kStreet, nullptr, 3, 12044);
}

void Levels() {
    Memory m;
    const Made a = Group(m, kStreet);
    W w{Reader{&m}};
    const bool before = w.Of(a.entity, true, 12, 9154, 1000) == kUnseen;
    // The level's let go of; another's group stands at the same place, where part 12 is a pillar of the walls' own material and its walls are 1 and 2.
    const std::vector<Member> other = {{"a/b_Mesh", 1, 9154}, {kWall, 2, 9154}, {"architecture/pillar_Mesh", 20, 9154}};
    Group(m, other, a.entity);
    const auto at = w.Of(a.entity, true, 12, 9154, 1016);
    bool never = at == kSolid || at == kNotYet;
    for (int t = 0; t < 200; ++t)
        never = never && w.Of(a.entity, true, 12, 9154, 1030 + 14 * static_cast<unsigned>(t)) != kUnseen;
    Check(before && never, "L1 another level's group at the same place: a pillar of the same number and material never let through");
    Check(w.Of(a.entity, true, 1, 9154, 4000) == kUnseen && w.Of(a.entity, true, 2, 9154, 4000) == kUnseen && w.Of(a.entity, true, 0, 9154, 4000) == kSolid, "L2 ... and its own walls known within a second");
    // More groups than are kept: the oldest goes, and is read again when it's met.
    std::vector<Made> many;
    for (int i = 0; i < 20; ++i)
        many.push_back(Group(m, kStreet));
    bool all = true;
    for (int round = 0; round < 3; ++round)
        for (int i = 0; i < 20; ++i)
            all = all && w.Of(many[static_cast<size_t>(i)].entity, true, 13, 9154, 5000 + 14 * static_cast<unsigned>(round * 20 + i)) == kUnseen;
    Check(all, "L3 twenty groups one after another, more than are kept");
}

void Singles() {
    Memory m;
    const auto single = [&](const char* name, uint32_t entity = 0) {
        const uint32_t e = entity ? entity : m.Put(0xB0), owner = m.Put(0x60);
        m.W(e + unseenwall::kOwner, owner), m.W(owner + unseenwall::kOwner, e), m.W(owner + unseenwall::kOwnersData, Prop(m, name));
        return e;
    };
    W w{Reader{&m}};
    const uint32_t wall = single(kWall), car = single("props/vehicles/civiliancar_02/civiliancar_02_Mesh");
    Check(w.Of(wall, false, -1, 9154, 1000) == kUnseen && w.Of(car, false, -1, 9154, 1000) == kSolid, "S1 a wall of its own is let through, a car isn't");
    const int before = m.reads;
    for (int i = 0; i < 20; ++i)
        w.Of(wall, false, -1, 9154, 1000 + static_cast<unsigned>(i));
    Check(m.reads - before <= 40, "S2 known for a second: its owner alone looked at", "(%d reads for 20)", m.reads - before);
    single("props/streetprops/bench_Mesh", wall);
    bool never = true;
    for (int i = 0; i < 100; ++i)
        never = never && w.Of(wall, false, -1, 9154, 1020 + 14 * static_cast<unsigned>(i)) == kSolid;
    Check(never, "S3 another thing at the same place: never let through by the old one's name");
}

void Unreadable() {
    // Each single read of the whole failing in turn; then half of all of them at random.
    bool ok = true;
    int solid = 0, tries = 0;
    for (int at = 1; at < 60; ++at) {
        Memory m;
        const Made g = Group(m, kStreet);
        W w{Reader{&m}};
        m.failAt = at;
        for (int i = 0; i < 3; ++i) {
            const auto a = w.Of(g.entity, true, 12, 9154, 1000 + static_cast<unsigned>(i)), b = w.Of(g.entity, true, 3, 12044, 1000 + static_cast<unsigned>(i));
            ok = ok && b != kUnseen;
            solid += a == kSolid, ++tries;
        }
    }
    Check(ok, "R1 any one read failing: a pillar never let through", "(the wall solid %d of %d times)", solid, tries);
    std::mt19937 rng(7);
    Memory m;
    const Made g = Group(m, kStreet);
    struct Half {
        Memory* m;
        std::mt19937* rng;
        bool operator()(uint32_t at, void* out, size_t size) const { return ((*rng)() & 1) && m->Read(at, out, size); }
    };
    unseenwall::Walls<Half> h{Half{&m, &rng}};
    bool never = true;
    for (int i = 0; i < 20000; ++i) {
        const int part = static_cast<int>(rng() % 24) - 2, material = (rng() & 1) ? 9154 : 12044;
        if (h.Of(g.entity, true, part, material, 1000 + 14 * static_cast<unsigned>(i)) == kUnseen)
            never = never && part >= 12 && part <= 15 && material == 9154;
    }
    Check(never, "R2 half of all reads failing, 20,000 hits: nothing but the walls' own parts ever let through");
    unseenwall::Walls<Reader> w{Reader{&m}};
    Check(w.Of(0, true, 12, 9154, 1) == kSolid && w.Of(0xFFFFFFFFu, true, 12, 9154, 1) == kSolid && w.Of(0x12345678u, true, 12, 9154, 1) == kSolid && w.Of(3, false, 0, 0, 1) == kSolid,
          "R3 an address that's none: solid");
}

void Reads() {
    Memory m;
    std::vector<Member> big(181, Member{"objects/bench_Mesh", 7, 1164});
    big[100] = {kWall, 3, 9154};
    const Made g = Group(m, big);
    W w{Reader{&m}};
    int most = 0, held = 0;
    for (int f = 0; f < 200; ++f) {
        const int before = m.reads;
        for (int r = 0; r < 20; ++r)
            w.Of(g.entity, true, r < 10 ? 701 : 3, r < 10 ? 9154 : 1164, 1000 + 14 * static_cast<unsigned>(f));
        const int n = m.reads - before;
        (f < 3 ? most : held) = std::max(f < 3 ? most : held, n);
    }
    Check(most <= 96 * 4 + 250 && held <= 10 * 17 + 20, "F1 a fan of 20 rays, half of them at a wall", "(%d reads the first frames at most, %d a frame after)", most, held);
}

void Materials() {
    Memory m;
    const Made g = Group(m, kStreet);
    W w{Reader{&m}};
    // The balcony: the walls' detail is a packed mesh, its hit's part 262144 and more, its material the mesh's own (12416), not the group's (9154).
    bool all = true;
    for (const int key : {262144, 262145, 262144 + 77, 524288})
        for (int p = 12; p < 16; ++p)
            all = all && w.Of(g.entity, true, key + p, 12416, 1000) == kUnseen;
    Check(all && w.Tell().passed == 16 && w.Tell().byMaterial == 16 && w.Tell().other == 0, "M1 a wall's detail mesh met: let through by its material", "(%u of %u)", w.Tell().byMaterial, w.Tell().passed);
    Check(w.Of(g.entity, true, 262144 + 12, 9154, 1000) == kSolid && w.Of(g.entity, true, 262144 + 12, 12044, 1000) == kSolid, "M2 the same place with a material things drawn have: solid");
    // Materials of the levels' own logs and files: concrete, the street's groups, none, glass, wire fences, leaves, the strike's roof.
    bool kept = true;
    for (const int k : {0, 9154, 12108, 12044, 1164, 1173, 0x302B, 0x310A, 0x1603, 0x3024, 0x5843, 0x57F3, 0x3035, -1})
        kept = kept && !unseenwall::NeverDrawn(k) && w.Of(g.entity, true, 262144 + 20, k, 1000) == kSolid && w.Of(m.Put(0x40), false, -1, k, 1000) == kSolid;
    Check(kept, "M3 concrete, glass, wire, leaves, none: solid, in a group and alone");
    const uint32_t alone = m.Put(0x40);
    Check(w.Of(alone, false, -1, 12416, 1000) == kUnseen && w.Of(alone, false, -1, 8556, 1000) == kUnseen && w.Of(alone, false, -1, 8590, 1000) == kUnseen && w.Of(0, true, 1, 12416, 1000) == kSolid,
          "M4 a thing of its own by the three materials; nothing without a thing");
}

void Way() {
    // A ray along x from 0 to 1 m; walls as planes at given places.
    const auto run = [](const std::vector<float>& walls, float solid, float& where, int& casts) {
        const float from[3] = {0, 1, 0}, to[3] = {1, 1, 0};
        float at = 0.0f, begin[3] = {0, 1, 0};
        casts = 0;
        const auto cast = [&](float x0, float& along, bool& seen) {
            float best = 9.0f;
            ++casts;
            for (const float x : walls)
                if (x > x0 && x < best)
                    best = x, seen = false;
            if (solid > x0 && solid < best)
                best = solid, seen = true;
            along = (best - x0) / (1.0f - x0);
            return best <= 1.0f;
        };
        float along = 0.0f;
        bool seen = false, hit = cast(0.0f, along, seen);
        for (int i = 0; hit && !seen; ++i) {
            if (i >= unseenwall::kMost || !unseenwall::On(from, to, along, begin, at))
                return false;
            float rest = 0.0f;
            hit = cast(begin[0], rest, seen);
            along = unseenwall::Whole(at, rest);
        }
        where = along;
        return hit;
    };
    float where = 0.0f;
    int casts = 0;
    Check(run({0.4f}, 0.7f, where, casts) && std::fabs(where - 0.7f) < 1e-5f && casts == 2, "W1 a wall nobody sees, a real one behind it: met where it is", "(%.4f, %d casts)", static_cast<double>(where), casts);
    Check(!run({0.4f, 0.5f}, 2.0f, where, casts) && casts == 3, "W2 one closed all round, nothing behind: nothing met", "(%d casts)", casts);
    Check(run({0.2f, 0.3f, 0.5f, 0.6f}, 0.9f, where, casts) && std::fabs(where - 0.9f) < 1e-5f && casts == 5, "W3 two closed ones, then a real wall", "(%d casts)", casts);
    Check(!run({0.1f, 0.2f, 0.3f, 0.4f, 0.5f, 0.6f}, 0.9f, where, casts) && casts == 5, "W4 more than four: no more casts, nothing met", "(%d casts)", casts);
    Check(run({0.45f}, 0.50f, where, casts) && std::fabs(where - 0.50f) < 1e-5f && casts == 2, "W4b a wall 5 cm before a real parapet: the parapet's own face", "(%.4f)", static_cast<double>(where));
    Check(!run({0.995f}, 2.0f, where, casts) && casts == 1, "W5 nothing left of the way: no second cast");
    float next[3], at = 0.0f;
    const float p[3] = {1, 2, 3};
    Check(!unseenwall::On(p, p, 0.0f, next, at) && !unseenwall::On(p, p, 0.5f, next, at), "W6 a way of no length");
    char text[] = "hudeye 1\nunseenwalls 0 log\nunseenhands 1\n";
    const unseenwall::Word a = unseenwall::Take(text), none = unseenwall::Take(nullptr);
    char alone[] = "  unseenwalls\r\nx 1", one[] = "unseenwalls 1";
    const unseenwall::Word b = unseenwall::Take(alone), c = unseenwall::Take(one);
    Check(!a.on && a.log && std::strstr(text, "unseenhands 1") && std::strstr(text, "hudeye 1") && !std::strstr(text, "unseenwalls") && none.on && !none.log && b.on && !b.log && c.on,
          "W7 the word: off, on, alone, no file; its own line alone taken out");
}

std::string Source(const char* name) {
    for (const char* root : {"src/", "../src/", "../../src/", "../../../src/", "../../../../src/"}) {
        std::ifstream f(std::string(root) + name, std::ios::binary);
        if (!f)
            continue;
        std::stringstream s;
        s << f.rdbuf();
        std::string t = s.str();
        t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
        return t;
    }
    return {};
}
int Count(const std::string& t, const char* what) {
    int n = 0;
    for (size_t at = t.find(what); at != std::string::npos; at = t.find(what, at + 1))
        ++n;
    return n;
}
void Wiring() {
    const std::string g = Source("ground.cpp"), s = Source("skin.cpp");
    if (g.empty() || s.empty()) {
        std::printf("skip X1 the wiring: src isn't beside this\n");
        return;
    }
    Check(Count(g, "= CastDrawn(world, q)") >= 3 && Count(g, "loose ? CastDrawn(world, q) : CastOne(world, q)") == 1 && Count(g, "const Cast b = CastDrawn(world, k);") == 1 && Count(g, "    c.part = h.part[0];") == 1 &&
              Count(g, "    SayUnseen(now);") == 1,
          "X1 the fan's rays, the second question's and the loose things' go on; the feet's, the probe's and the sweeps' don't", "(%d)", Count(g, "CastDrawn(world, q)"));
    Check(Count(s, "ground::ReadUnseenWord(text);") == 1 && Count(s, "ground::ReadUnseenWord(nullptr);") == 1, "X2 the word is read, with a file and without");
}

}  // namespace

int main() {
    Names();
    Groups();
    Kept();
    Levels();
    Singles();
    Unreadable();
    Reads();
    Materials();
    Way();
    Wiring();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
