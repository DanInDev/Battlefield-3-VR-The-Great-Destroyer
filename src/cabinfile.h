#pragma once

// The cabin's data as it lies in memory and in its file (build\cabin\*.bin on the player's own PC, never in the repository): the inside of the tank, the toy
// dinosaur, and the player's gloves and arms of the two tank missions, cut from the player's own game files (cabinmake.cpp; tools/cabindata.py makes the same
// bytes for the tests on the developer's PC). Everything is in cabin space already (cabintypes.h).
//
// The file: Head, then the tables it names, then the names, vertices, indices and textures. Every offset counts from the file's first byte; everything lies on
// 16 bytes. Little endian.

#include <cstdint>
#include <cstring>

namespace cabinfile {

constexpr char kMagic[8] = {'B', 'F', '3', 'C', 'A', 'B', 'I', 'N'};
constexpr uint32_t kVersion = 1;

struct Vertex {             // 64 bytes
    float at[3];
    float normal[3];
    float tangent[4];       // along the texture's u; w: +1 or -1, the bitangent = cross(normal, tangent) * w, up the picture (a normal map's green)
    float uv[2];
    uint8_t bone[4];        // the arms: bones of the file's table; a stick: 0 leans with it, 1 stands (its boot's foot); else 0
    uint8_t weight[4];      // of 255, their sum 255 (a rigid mesh: 255 0 0 0)
    float open;             // 1 nothing round it, 0 deep in a corner (cabinao.h fills it in as the file is first read; 1 in the file)
    uint16_t uv2[2];        // a second place in the textures, two half floats (R16G16_FLOAT): the tank's inside has its painted light and its fine marks there
};
static_assert(sizeof(Vertex) == 64, "a vertex");

struct Section {            // a run of triangles with one material
    int32_t material;       // -1: none
    uint32_t firstIndex, indexCount;
    int32_t part;           // the game's own part of the tank they all hang on; -1: several
    uint32_t spare[4];
};
struct Mesh {
    char name[32];          // "tank", "toy", "arms"
    uint32_t vertexCount, indexCount, sectionCount, spare0;
    uint32_t vertices, indices, sections, spare1;   // offsets: Vertex, uint32_t (three a triangle, counterclockwise seen from outside in cabin space), Section
    float least[3], most[3];
    uint32_t spare2[2];
};
struct Material {
    char name[32];          // the game's own ("Interior_Main", "TopScreen1_Main", ...)
    int32_t colour, normal, gloss, light;   // textures, -1: none. gloss: whatever the game's shader takes for shine (its channels in "channels"); light: glows by itself
    float tint[4];
    char channels[16];      // which channel says what: "s=r g=0.2": the mirror's strength is gloss.r, the smoothness 0.2 all over
};                          // (A material "X+" behind an "X": what more the game's shader mixes into X, its tint the numbers for that: docs/research/tank-cabin.md.)
struct Texture {
    char name[64];
    uint32_t format;        // DXGI_FORMAT (BC1/BC3/BC5/BC4 or R8G8B8A8), as the bytes are; the colour's are sRGB, said by srgb
    uint32_t width, height, mips;
    uint32_t bytes, at;     // all mips one after another, the largest first
    uint32_t srgb, spare;
};
struct Bone {
    char name[32];
    int32_t parent;         // -1: a root
    uint32_t spare[3];
    float rest[12];         // the bone's rest in the mesh's space: rows of 3x4, the axes in the columns 0 to 2, the place in column 3
    float inverse[12];      // its inverse: a vertex into the bone's own axes
};
struct Head {
    char magic[8];
    uint32_t version, bytes;
    uint32_t meshes, meshAt, materials, materialAt, textures, textureAt, bones, boneAt;
    uint8_t made[20];       // SHA-1 of everything after the head
    uint32_t spare[3];
};

// A file's bytes looked at whole before anything is taken from them (a damaged or half-written file: false).
inline bool Good(const void* data, uint32_t bytes) {
    if (!data || bytes < sizeof(Head))
        return false;
    const Head& h = *static_cast<const Head*>(data);
    if (std::memcmp(h.magic, kMagic, sizeof(kMagic)) != 0 || h.version != kVersion || h.bytes != bytes)
        return false;
    const auto in = [bytes](uint64_t at, uint64_t count, uint64_t each) { return at <= bytes && count * each <= bytes - at; };
    if (!in(h.meshAt, h.meshes, sizeof(Mesh)) || !in(h.materialAt, h.materials, sizeof(Material)) || !in(h.textureAt, h.textures, sizeof(Texture)) ||
        !in(h.boneAt, h.bones, sizeof(Bone)))
        return false;
    const char* base = static_cast<const char*>(data);
    const Mesh* m = reinterpret_cast<const Mesh*>(base + h.meshAt);
    for (uint32_t i = 0; i < h.meshes; ++i) {
        if (!in(m[i].vertices, m[i].vertexCount, sizeof(Vertex)) || !in(m[i].indices, m[i].indexCount, 4) || !in(m[i].sections, m[i].sectionCount, sizeof(Section)))
            return false;
        const uint32_t* index = reinterpret_cast<const uint32_t*>(base + m[i].indices);
        for (uint32_t k = 0; k < m[i].indexCount; ++k)
            if (index[k] >= m[i].vertexCount)
                return false;
        const Section* s = reinterpret_cast<const Section*>(base + m[i].sections);
        for (uint32_t k = 0; k < m[i].sectionCount; ++k)
            if (uint64_t(s[k].firstIndex) + s[k].indexCount > m[i].indexCount || s[k].material >= int32_t(h.materials))
                return false;
    }
    const Texture* t = reinterpret_cast<const Texture*>(base + h.textureAt);
    for (uint32_t i = 0; i < h.textures; ++i)
        if (!in(t[i].at, t[i].bytes, 1) || !t[i].width || !t[i].height || !t[i].mips)
            return false;
    const Bone* b = reinterpret_cast<const Bone*>(base + h.boneAt);
    for (uint32_t i = 0; i < h.bones; ++i)
        if (b[i].parent >= int32_t(i))
            return false;
    return true;
}

// A good file's tables.
struct View {
    const char* base = nullptr;
    const Head& head() const { return *reinterpret_cast<const Head*>(base); }
    const Mesh* mesh(const char* name) const {
        const Mesh* m = reinterpret_cast<const Mesh*>(base + head().meshAt);
        for (uint32_t i = 0; i < head().meshes; ++i)
            if (std::strncmp(m[i].name, name, sizeof(m[i].name)) == 0)
                return m + i;
        return nullptr;
    }
    const Material* materials() const { return reinterpret_cast<const Material*>(base + head().materialAt); }
    const Texture* textures() const { return reinterpret_cast<const Texture*>(base + head().textureAt); }
    const Bone* bones() const { return reinterpret_cast<const Bone*>(base + head().boneAt); }
    const Vertex* vertices(const Mesh& m) const { return reinterpret_cast<const Vertex*>(base + m.vertices); }
    const uint32_t* indices(const Mesh& m) const { return reinterpret_cast<const uint32_t*>(base + m.indices); }
    const Section* sections(const Mesh& m) const { return reinterpret_cast<const Section*>(base + m.sections); }
};

}  // namespace cabinfile
