#pragma once
// A made-up memory laid out as the running game's is (src/solidprops.h says what was read there): the client world's four lists of what's where, the things in them by their
// classes, the meshes with their names and boxes, the debris manager with its clusters and its tree of pages. Real memory, read by the mod's own guarded reads (guardread.h).
#include <windows.h>

#include <array>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../src/guardread.h"
#include "../src/solidprops.h"

namespace propsmemory {

using solidprops::Place;
namespace data = solidprops::data;

struct Boxed {  // a thing wanted in the world: its middle, its half sizes along its own axes
    float at[3], half[3], axis[3][3];
};
// The place that lays a part's box (or a mesh's) exactly over what's wanted.
inline Place Over(int part, const Boxed& b) {
    const solidprops::Box3 own = solidprops::BoxOf(data::kParts[part]);
    Place p;
    for (int k = 0; k < 3; ++k) {
        const float half = (own.hi[k] - own.lo[k]) * 0.5f;
        for (int c = 0; c < 3; ++c)
            p.m[3 * k + c] = b.axis[k][c] * b.half[k] / half;
    }
    for (int c = 0; c < 3; ++c) {
        p.m[9 + c] = b.at[c];
        for (int k = 0; k < 3; ++k)
            p.m[9 + c] -= (own.lo[k] + own.hi[k]) * 0.5f * p.m[3 * k + c];
    }
    return p;
}
inline int MeshNamed(const char* called) {
    for (int i = 0; i < static_cast<int>(std::size(data::kMeshes)); ++i)
        if (!std::strcmp(data::kMeshes[i].called, called))
            return i;
    return -1;
}

struct Memory {
    static constexpr uint32_t kSize = 24u << 20;
    uint8_t* base = static_cast<uint8_t*>(VirtualAlloc(nullptr, kSize, MEM_RESERVE | MEM_COMMIT, PAGE_READWRITE));
    uint32_t used = 64;
    Memory() = default;
    Memory(const Memory&) = delete;
    Memory& operator=(const Memory&) = delete;
    ~Memory() { VirtualFree(base, 0, MEM_RELEASE); }
    uint32_t New(uint32_t size) {
        const uint32_t at = used;
        used += (size + 31u) & ~15u;
        return static_cast<uint32_t>(reinterpret_cast<uintptr_t>(base)) + at;
    }
    template <class T>
    static void Put(uint32_t at, const T& v) {
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), &v, sizeof(v));
    }
    static uint32_t Word(uint32_t at) {
        uint32_t v = 0;
        std::memcpy(&v, reinterpret_cast<void*>(static_cast<uintptr_t>(at)), 4);
        return v;
    }
    uint32_t Text(const char* s) {
        const uint32_t at = New(static_cast<uint32_t>(std::strlen(s)) + 1);
        std::memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(at)), s, std::strlen(s) + 1);
        return at;
    }
};

struct World {
    Memory m;
    uint32_t lists = m.New(0x51370 + 0x5C00), manager = m.New(0x200);
    std::map<std::string, uint32_t> classes, meshes;
    int inCell[4] = {}, cellOf[4] = {};
    std::vector<uint32_t> things;
    std::vector<uint32_t> clusters;
    std::array<uint32_t, 3> pages{}, nodes{};
    int placed = 0;

    static void Matrix(uint32_t at, const Place& p) {
        float r[16] = {};
        for (int i = 0; i < 4; ++i)
            for (int c = 0; c < 3; ++c)
                r[4 * i + c] = p.m[3 * i + c];
        r[15] = 1.0f;
        Memory::Put(at, r);
    }
    uint32_t Class(const char* name) {
        uint32_t& vt = classes[name];
        if (!vt) {
            const uint32_t data = m.New(8), info = m.New(8), fn = m.New(16);
            vt = m.New(16);
            Memory::Put(data, m.Text(name)), Memory::Put(info, data), Memory::Put(vt, fn);
            uint8_t code[6] = {0xB8, 0, 0, 0, 0, 0xC3};
            std::memcpy(code + 1, &info, 4);
            Memory::Put(fn, code);
        }
        return vt;
    }
    // A mesh as the game holds it (its set of parts, or one): its box, its name. name: the game's whole one.
    uint32_t MeshSet(const char* name, const int16_t* cm) {
        uint32_t& at = meshes[name];
        if (!at) {
            at = m.New(0x60);
            for (int i = 0; i < 3; ++i)
                Memory::Put(at + 0x10 + 4 * i, cm[i] * 0.01f), Memory::Put(at + 0x20 + 4 * i, cm[3 + i] * 0.01f);
            Memory::Put(at + 0x58, m.Text(name));
        }
        return at;
    }
    void InList(uint32_t of, const float* middle, float radius, int list) {
        const uint32_t kLists[4] = {0x40180, 0x45CD0, 0x4B820, 0x51370};
        const uint32_t at = lists + kLists[list];
        if (inCell[list] >= 64 * 40)
            ++cellOf[list], inCell[list] = 0;
        const uint32_t cell = at + 0x120 + 0xA04u * static_cast<uint32_t>(cellOf[list]), chunk = static_cast<uint32_t>(inCell[list] / 64), slot = static_cast<uint32_t>(inCell[list] % 64);
        Memory::Put(at + 0x5B44, static_cast<uint32_t>(cellOf[list] + 1));
        if (!slot)
            Memory::Put(cell + 4 * chunk, m.New(0x400 + 12 * 64)), Memory::Put(cell + 0x800, chunk + 1);
        const uint32_t c = Memory::Word(cell + 4 * chunk);
        const float ball[4] = {middle[0], middle[1], middle[2], radius};
        Memory::Put(c + 16 * slot, ball), Memory::Put(c + 0x400 + 12 * slot, of);
        Memory::Put(cell + 0x804 + chunk, static_cast<uint8_t>(slot + 1));
        ++inCell[list];
    }
    // A thing of a class with a mesh, in the lists. cls: CompositeMeshEntity, RigidMeshEntity, MeshProxyEntity, ClientStaticModelEntity (another: a thing of no matter).
    uint32_t Add(const char* cls, const char* name, const int16_t* cm, const Place& p, float radius = 1.0f, int list = -1) {
        const uint32_t e = m.New(0x90);
        Memory::Put(e, Class(cls)), Memory::Put(e + 8, 0xA000u);
        const bool model = !std::strcmp(cls, "ClientStaticModelEntity"), proxy = !std::strcmp(cls, "MeshProxyEntity"), composite = !std::strcmp(cls, "CompositeMeshEntity");
        if (model) {
            const uint32_t own = m.New(0x80), asset = m.New(0x60), at = m.New(0x40);
            for (int i = 0; i < 3; ++i)
                Memory::Put(asset + 0x30 + 4 * i, cm[i] * 0.01f), Memory::Put(asset + 0x40 + 4 * i, cm[3 + i] * 0.01f);
            Memory::Put(asset + 8, m.Text(name)), Memory::Put(own + 0x74, asset), Memory::Put(e + 0x14, own), Memory::Put(e + 0x1C, at);
            Matrix(at, p);
        } else {
            const uint32_t resource = m.New(0x20);
            Memory::Put(resource + 0x10, MeshSet(name, cm));
            Matrix(e + (proxy ? 0x20 : 0x10), p);
            if (proxy) {
                Memory::Put(e + 0x60, resource);
            } else {
                const uint32_t holder = m.New(8);
                Memory::Put(holder, resource), Memory::Put(e + (composite ? 0x68 : 0x50), holder);
            }
        }
        float middle[3];
        for (int c = 0; c < 3; ++c) {
            middle[c] = p.m[9 + c];
            for (int k = 0; k < 3; ++k)
                middle[c] += (cm[k] + cm[3 + k]) * 0.005f * p.m[3 * k + c];
        }
        InList(e, middle, radius, list < 0 ? placed++ % 4 : list);
        things.push_back(e);
        return e;
    }
    // The manager's pages: three of them, the second at the root of their tree.
    void Pages() {
        if (pages[0])
            return;
        const uint32_t head = m.New(0x20);
        for (int i = 0; i < 3; ++i) {
            const uint32_t object = m.New(16);
            nodes[i] = m.New(0x20), pages[i] = m.New(0x60 * 600);
            Memory::Put(object + 4, pages[i]), Memory::Put(nodes[i] + 0x10, object);
        }
        Memory::Put(nodes[1] + 0, nodes[2]), Memory::Put(nodes[1] + 4, nodes[0]), Memory::Put(nodes[1] + 8, head | 1u);
        Memory::Put(nodes[0] + 8, nodes[1]), Memory::Put(nodes[2] + 8, nodes[1] | 1u);
        Memory::Put(manager + 0xBC, nodes[0]);
        Memory::Put(manager + 0x5C, m.New(4 * 2048)), Memory::Put(manager + 0x60, Memory::Word(manager + 0x5C));
    }
    int numbers = 0;
    uint32_t NodeAt(uint32_t number) const { return pages[(number >> 16) - 1] + 0x60u * (number & 0xFFFFu); }
    struct Piece {
        int part;     // of the mesh's
        Place place;  // its place's own
    };
    // A broken thing's parts, drawn. Its numbers go round the three pages.
    uint32_t Cluster(const char* name, int mesh, const std::vector<Piece>& pieces, std::vector<uint32_t>* numbered = nullptr) {
        Pages();
        const uint32_t c = m.New(0x230), parts = m.New(0x10 + 0x80 * static_cast<uint32_t>(pieces.size())), entity = m.New(0xB0), resource = m.New(0x20);
        Memory::Put(resource + 0x10, MeshSet(name, data::kMeshes[mesh].box)), Memory::Put(entity + 0x98, resource), Memory::Put(c + 0xD4, entity), Memory::Put(c + 0xD0, parts);
        Memory::Put(parts, static_cast<uint32_t>(pieces.size()));
        float lo[4] = {1e9f, 1e9f, 1e9f, 0}, hi[4] = {-1e9f, -1e9f, -1e9f, 0};
        for (size_t i = 0; i < pieces.size(); ++i) {
            const uint32_t number = static_cast<uint32_t>(numbers % 3 + 1) << 16 | static_cast<uint32_t>(numbers / 3);
            ++numbers;
            Matrix(NodeAt(number), pieces[i].place);
            const uint32_t at = parts + 0x10 + 0x80 * static_cast<uint32_t>(i);
            Memory::Put(at + 0x70, number), Memory::Put(at + 0x74, static_cast<uint32_t>(pieces[i].part));
            if (numbered)
                numbered->push_back(number);
            solidprops::Thing t;
            t.part = static_cast<uint16_t>(data::kMeshes[mesh].part + pieces[i].part);
            solidprops::Put(t, pieces[i].place);
            for (int k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], t.lo[k]), hi[k] = std::max(hi[k], t.hi[k]);
        }
        Memory::Put(c + 0x10, lo), Memory::Put(c + 0x20, hi);
        const uint32_t end = Memory::Word(manager + 0x60);
        Memory::Put(end, c), Memory::Put(manager + 0x60, end + 4);
        clusters.push_back(c);
        return c;
    }
};

struct Read {
    bool operator()(uint32_t at, void* out, size_t size) const { return guardread::Read(at, out, size); }
};

}  // namespace propsmemory
