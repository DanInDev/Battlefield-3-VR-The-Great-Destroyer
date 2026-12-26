#pragma once

// A gun's collision shape computed from its own mesh, inside the mod (shapemake.cpp, since 2026-12-22; until then build\gunshape.exe did it, a program
// started for it): the file's bytes are bit for bit that program's (tools/gunshape.cpp stays as the developer's tool, and as what tools/shapemaketest.cpp
// holds this to). Pure: no game, no window, no file; its memory comes from Host.
//
// What it does, as tools/meshdump.h (LoadDraw, AddDraw, Solid, DistanceField) and tools/gunshape.cpp do it: the draw's triangles posed by its palette
// into its frame bone's space without the bones left out, their surface into voxels of 2 mm with 5 cm of air round it, the air flooded from the grid's
// faces, each voxel's nearest surface voxel spread out from all of them at once, and that field read once a cell of the shape.
//
// Another way with the memory, for this runs in the game's own 32 bits: the program held 16 bytes a voxel and a list of every voxel it ever visited (516 MB
// for the Javelin); here 4 bytes a voxel (the nearest surface voxel and whether it's air; the distance follows from the two places), in pieces of 4 MB at the
// most, and a list that gives back what it's done with. The distances are compared as whole numbers of voxels squared: the program compared their roots
// with a margin of 1/10000 of a voxel, and two that differ are at least 1/1000 apart up to 500 voxels off, so every comparison comes out as its did.
//
// The heavy part (Cut) takes no memory from the heap and no lock: it runs on a thread of the lowest priority, which may be kept waiting at any moment,
// and must never hold what a thread of the game's waits for.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "shaperecipes.h"

namespace shapecut {

constexpr float kMargin = 0.05f;             // m of air round the gun
constexpr size_t kPiece = 4u << 20;          // bytes: the most the grid takes at once (a layer of it, if that's more)
constexpr size_t kLinks = 16383;             // voxels in a piece of the list (64 KB)
constexpr uint32_t kMostVoxels = 40000000;   // (the recipes' most: 26.1 million, tools/shapemaketest.cpp)

// Where the memory comes from and goes back to, and the pause: called every few thousand steps; false: stop at once.
struct Host {
    void* (*take)(void* self, size_t bytes);  // zeroed; null: none left
    void (*give)(void* self, void* at, size_t bytes);
    bool (*pause)(void* self);
    void* self;
};

enum class End {
    kDone,
    kNoMesh,   // a buffer shorter than its draw, or nothing left of it
    kPalette,  // a palette short of a bone the draw names
    kSize,     // out of all size for a gun (not numbers, metres long)
    kNoRoom,   // no memory left
    kStopped,
};

// One draw's buffers whole, as they're bound for it, and its palette.
struct Source {
    const uint8_t* ib = nullptr;
    size_t ibBytes = 0;
    const uint8_t* vb = nullptr;
    size_t vbBytes = 0;
    const uint8_t* bones = nullptr;
    size_t boneBytes = 0;
    size_t vbOffset = 0;
};

struct Mesh {
    std::vector<float> pos;  // xyz a vertex, in the first draw's frame bone's space
    std::vector<int> tris;
};

// ---- The mesh, posed (from the heap: before Cut) ----

inline float Half(uint16_t h) {
    const int s = (h >> 15) & 1, e = (h >> 10) & 0x1F, m = h & 0x3FF;
    const float v = e == 0 ? std::ldexp(m / 1024.0f, -14) : std::ldexp(1 + m / 1024.0f, e - 15);
    return s ? -v : v;
}
// m: 3 rows of turn | place.
inline void Apply(const float* m, const float* p, float* o) {
    for (int k = 0; k < 3; ++k)
        o[k] = m[k * 4] * p[0] + m[k * 4 + 1] * p[1] + m[k * 4 + 2] * p[2] + m[k * 4 + 3];
}
inline void Invert(const float* m, float* out) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            out[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        out[i * 4 + 3] = -(out[i * 4] * m[3] + out[i * 4 + 1] * m[7] + out[i * 4 + 2] * m[11]);
}
// A vertex posed by its palette's bones, and the bone with the most weight. False: it names one the palette doesn't have.
inline bool Pose(const uint8_t* o, const float* palette, int bones, float* sum, int& main) {
    uint16_t h[3];
    std::memcpy(h, o, 6);
    const float p[3] = {Half(h[0]), Half(h[1]), Half(h[2])};
    float wsum = 0.0f;
    int mainWeight = -1;
    main = 0;
    sum[0] = sum[1] = sum[2] = 0.0f;
    for (int s = 0; s < 4; ++s) {
        const int bone = o[8 + s], w = o[12 + s];
        if (!w)
            continue;
        if (bone >= bones)
            return false;
        float q[3];
        Apply(palette + bone * 12, p, q);
        for (int k = 0; k < 3; ++k)
            sum[k] += q[k] * w;
        wsum += static_cast<float>(w);
        if (w > mainWeight)
            mainWeight = w, main = bone;
    }
    if (wsum > 0)
        for (int k = 0; k < 3; ++k)
            sum[k] /= wsum;
    return true;
}

// The recipe's draws posed and put together. sources: one a draw of the recipe's.
inline End Load(const shaperecipes::Recipe& r, const Source* sources, Mesh& gun) {
    std::vector<int> leaveOut;
    for (const char* p = r.leaveOut; p && *p;) {
        leaveOut.push_back(std::atoi(p));
        while (*p && *p != ',')
            ++p;
        if (*p == ',')
            ++p;
    }
    std::vector<float> first;  // the first draw's palette
    float toFrame[12] = {};
    for (int d = 0; d < r.drawCount; ++d) {
        const shaperecipes::Draw& draw = r.draws[d];
        const Source& s = sources[d];
        const uint64_t end = static_cast<uint64_t>(draw.start) + draw.count;
        if (!s.ib || !s.vb || s.vbOffset >= s.vbBytes || s.ibBytes < end * 2)
            return End::kNoMesh;
        const int bones = static_cast<int>(s.boneBytes / 48);
        const int own = d == 0 ? r.frameBone : draw.ownBone;
        if (!s.bones || own < 0 || own >= bones)
            return End::kPalette;
        std::vector<float> palette(static_cast<size_t>(bones) * 12);
        std::memcpy(palette.data(), s.bones, palette.size() * 4);
        // From its own bone's space to the first draw's frame bone's: a further draw's bone is where the first draw has the bone it hangs from.
        float toOwn[12], ownOnFrame[12] = {};
        Invert(&palette[static_cast<size_t>(own) * 12], toOwn);
        if (d == 0) {
            first = palette;
            std::memcpy(toFrame, toOwn, sizeof(toFrame));
        } else {
            if (draw.firstBone < 0 || static_cast<size_t>(draw.firstBone) * 12 + 12 > first.size())
                return End::kPalette;
            const float* same = &first[static_cast<size_t>(draw.firstBone) * 12];
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 4; ++j)
                    ownOnFrame[i * 4 + j] = toFrame[i * 4] * same[j] + toFrame[i * 4 + 1] * same[4 + j] + toFrame[i * 4 + 2] * same[8 + j];
                ownOnFrame[i * 4 + 3] += toFrame[i * 4 + 3];
            }
        }
        const uint8_t* vb = s.vb + s.vbOffset;
        const size_t n = (s.vbBytes - s.vbOffset) / shaperecipes::kStride;
        std::vector<int> index(n, -1);  // its vertices' places in gun.pos
        std::vector<int> part(n, 0);
        for (uint64_t i = draw.start; i + 2 < end; i += 3) {
            int corner[3];
            bool keep = true;
            for (int c = 0; c < 3; ++c) {
                uint16_t v;
                std::memcpy(&v, s.ib + 2 * static_cast<size_t>(i + c), 2);
                if (v >= n) {
                    keep = false;
                    continue;
                }
                if (index[v] < 0) {
                    float sum[3], at[3];
                    if (!Pose(vb + static_cast<size_t>(v) * shaperecipes::kStride, palette.data(), bones, sum, part[v]))
                        return End::kPalette;
                    Apply(toOwn, sum, at);
                    if (d > 0) {
                        float onFrame[3];
                        Apply(ownOnFrame, at, onFrame);
                        std::memcpy(at, onFrame, sizeof(at));
                    }
                    index[v] = static_cast<int>(gun.pos.size() / 3);
                    gun.pos.insert(gun.pos.end(), at, at + 3);
                }
                corner[c] = index[v];
                if (d == 0 && std::find(leaveOut.begin(), leaveOut.end(), part[v]) != leaveOut.end())
                    keep = false;
            }
            if (keep)
                gun.tris.insert(gun.tris.end(), corner, corner + 3);
        }
        if (gun.tris.empty())
            return End::kNoMesh;
    }
    return End::kDone;
}

// ---- The grid ----

struct Plan {
    float from[3] = {}, to[3] = {};
    float fine = 0.002f, cell = 0.003f;  // a voxel's size and a shape's cell's (m)
    int voxels[3] = {}, cells[3] = {};
    size_t gridBytes = 0, fileBytes = 0;
};
constexpr size_t kHead = 36;  // the file's: "GSDF", 2, the cells, the origin, the cell's size

inline End PlanOf(const Mesh& gun, float cell, Plan& out) {
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
    for (int v : gun.tris)
        for (int k = 0; k < 3; ++k) {
            const float at = gun.pos[static_cast<size_t>(v) * 3 + k];
            if (!(std::fabs(at) < 10.0f))
                return End::kSize;
            lo[k] = std::min(lo[k], at), hi[k] = std::max(hi[k], at);
        }
    out.cell = cell;
    out.fine = cell > 0.0035f ? 0.6f * cell : 0.002f;
    for (int k = 0; k < 3; ++k) {
        out.from[k] = lo[k] - kMargin, out.to[k] = hi[k] + kMargin;
        if (!(out.to[k] - out.from[k] > 0.0f && out.to[k] - out.from[k] < 3.0f))
            return End::kSize;
        out.voxels[k] = static_cast<int>(std::ceil((out.to[k] - out.from[k]) / out.fine));
        out.cells[k] = static_cast<int>(std::floor((out.to[k] - out.from[k]) / cell)) + 1;
    }
    const uint64_t all = static_cast<uint64_t>(out.voxels[0]) * out.voxels[1] * out.voxels[2];
    if (out.voxels[0] > 1023 || out.voxels[1] > 1023 || out.voxels[2] > 2047 || all > kMostVoxels)
        return End::kSize;
    out.gridBytes = static_cast<size_t>(all) * 4;
    out.fileBytes = kHead + 2 * static_cast<size_t>(out.cells[0]) * out.cells[1] * out.cells[2];
    return End::kDone;
}

class Cutter {
public:
    Cutter(const Mesh& gun, const Plan& plan, const Host& host) : gun_(gun), p_(plan), host_(host) {
        // (All it needs of the heap, now.)
        perPiece_ = static_cast<int>(std::max<size_t>(1, kPiece / LayerBytes()));
        pieces_.assign(static_cast<size_t>((p_.voxels[2] + perPiece_ - 1) / perPiece_), nullptr);
        layer_.assign(static_cast<size_t>(p_.voxels[2]), nullptr);
    }
    ~Cutter() { LetGo(); }
    Cutter(const Cutter&) = delete;
    Cutter& operator=(const Cutter&) = delete;

    // The file's bytes into `file` (plan.fileBytes of them). No heap, no lock.
    End Cut(uint8_t* file) {
        const End end = Run(file);
        LetGo();
        return end;
    }
    size_t Most() const { return most_; }  // the most memory it held (bytes)

private:
    // A voxel: the top bit whether it's air; under it 0 (nothing known), kSurface, or its nearest surface voxel's place + 1.
    static constexpr uint32_t kAir = 0x80000000u, kLow = 0x7FFFFFFFu, kSurface = 0x7FFFFFFFu;
    static uint32_t Pack(int x, int y, int z) { return static_cast<uint32_t>(x) | static_cast<uint32_t>(y) << 10 | static_cast<uint32_t>(z) << 20; }
    static void Unpack(uint32_t p, int& x, int& y, int& z) { x = static_cast<int>(p & 1023), y = static_cast<int>(p >> 10 & 1023), z = static_cast<int>(p >> 20); }

    struct Link {
        Link* next;
        uint32_t at[kLinks];
    };

    size_t LayerBytes() const { return static_cast<size_t>(p_.voxels[0]) * p_.voxels[1] * 4; }
    size_t PieceBytes(size_t i) const {
        const int layers = std::min(perPiece_, p_.voxels[2] - static_cast<int>(i) * perPiece_);
        return LayerBytes() * layers;
    }
    void* Take(size_t bytes) {
        void* at = host_.take(host_.self, bytes);
        if (at && (held_ += bytes) > most_)
            most_ = held_;
        return at;
    }
    void Give(void* at, size_t bytes) {
        host_.give(host_.self, at, bytes);
        held_ -= bytes;
    }
    void LetGo() {
        for (size_t i = 0; i < pieces_.size(); ++i)
            if (pieces_[i])
                Give(pieces_[i], PieceBytes(i)), pieces_[i] = nullptr;
        for (Link** list : {&head_, &spare_})
            while (Link* l = *list) {
                *list = l->next;
                Give(l, sizeof(Link));
            }
        tail_ = nullptr;
    }

    bool Push(uint32_t p) {
        if (!tail_ || pushed_ == kLinks) {
            Link* l = spare_;
            if (l)
                spare_ = l->next;
            else if (!(l = static_cast<Link*>(Take(sizeof(Link)))))
                return false;
            l->next = nullptr;
            (tail_ ? tail_->next : head_) = l;
            tail_ = l;
            pushed_ = 0;
        }
        tail_->at[pushed_++] = p;
        return true;
    }
    bool Pop(uint32_t& p) {
        if (!head_ || (head_ == tail_ && popped_ == pushed_))
            return false;
        if (popped_ == kLinks) {
            Link* l = head_;
            head_ = l->next;
            l->next = spare_, spare_ = l;
            popped_ = 0;
        }
        p = head_->at[popped_++];
        return true;
    }

    uint32_t& At(int x, int y, int z) { return layer_[static_cast<size_t>(z)][y * p_.voxels[0] + x]; }
    bool Cell(const float* p, int& x, int& y, int& z) const {
        x = static_cast<int>(std::floor((p[0] - p_.from[0]) / p_.fine));
        y = static_cast<int>(std::floor((p[1] - p_.from[1]) / p_.fine));
        z = static_cast<int>(std::floor((p[2] - p_.from[2]) / p_.fine));
        return x >= 0 && x < p_.voxels[0] && y >= 0 && y < p_.voxels[1] && z >= 0 && z < p_.voxels[2];
    }
    // `steps` more done; now and then the pause. False: stop.
    bool Going(uint32_t steps) {
        if ((done_ += steps) < 4096)
            return true;
        done_ = 0;
        return host_.pause(host_.self);
    }

    End Run(uint8_t* file) {
        const int nx = p_.voxels[0], ny = p_.voxels[1], nz = p_.voxels[2];
        for (size_t i = 0; i < pieces_.size(); ++i) {
            pieces_[i] = static_cast<uint32_t*>(Take(PieceBytes(i)));
            if (!pieces_[i])
                return End::kNoRoom;
        }
        for (int z = 0; z < nz; ++z)
            layer_[static_cast<size_t>(z)] = pieces_[static_cast<size_t>(z / perPiece_)] + static_cast<size_t>(z % perPiece_) * nx * ny;
        // The surface.
        for (size_t t = 0; t + 2 < gun_.tris.size(); t += 3) {
            const float* a = &gun_.pos[static_cast<size_t>(gun_.tris[t]) * 3];
            const float* b = &gun_.pos[static_cast<size_t>(gun_.tris[t + 1]) * 3];
            const float* c = &gun_.pos[static_cast<size_t>(gun_.tris[t + 2]) * 3];
            float span = 0.0f;
            for (int k = 0; k < 3; ++k)
                span = std::max({span, std::fabs(b[k] - a[k]), std::fabs(c[k] - a[k]), std::fabs(c[k] - b[k])});
            const int steps = std::max(1, static_cast<int>(span / (p_.fine * 0.4f)));
            for (int i = 0; i <= steps; ++i) {
                for (int j = 0; i + j <= steps; ++j) {
                    float p[3];
                    for (int k = 0; k < 3; ++k)
                        p[k] = a[k] + (b[k] - a[k]) * i / steps + (c[k] - a[k]) * j / steps;
                    int x, y, z;
                    if (Cell(p, x, y, z))
                        At(x, y, z) = kSurface;
                }
                if (!Going(static_cast<uint32_t>(steps - i + 1)))
                    return End::kStopped;
            }
        }
        // The air: from the grid's faces, through anything that isn't surface.
        const auto air = [&](int x, int y, int z) {
            uint32_t& v = At(x, y, z);
            if (v)
                return true;  // (surface, or air already)
            v = kAir;
            return Push(Pack(x, y, z));
        };
        for (int z = 0; z < nz; ++z)
            for (int y = 0; y < ny; ++y) {
                const bool face = z == 0 || y == 0 || z == nz - 1 || y == ny - 1;
                for (int x = 0; x < nx; x += face || x == nx - 1 ? 1 : nx - 1)
                    if (!air(x, y, z))
                        return End::kNoRoom;
            }
        for (uint32_t i; Pop(i);) {
            int x, y, z;
            Unpack(i, x, y, z);
            if ((x > 0 && !air(x - 1, y, z)) || (x + 1 < nx && !air(x + 1, y, z)) || (y > 0 && !air(x, y - 1, z)) || (y + 1 < ny && !air(x, y + 1, z)) ||
                (z > 0 && !air(x, y, z - 1)) || (z + 1 < nz && !air(x, y, z + 1)))
                return End::kNoRoom;
            if (!Going(1))
                return End::kStopped;
        }
        // The gun's outside: what isn't air beside what is. Each is its own nearest; the rest know none yet.
        for (int z = 0; z < nz; ++z)
            for (int y = 0; y < ny; ++y) {
                for (int x = 0; x < nx; ++x) {
                    uint32_t& v = At(x, y, z);
                    if (v & kAir)
                        continue;
                    const bool beside = (x > 0 && At(x - 1, y, z) & kAir) || (x + 1 < nx && At(x + 1, y, z) & kAir) || (y > 0 && At(x, y - 1, z) & kAir) ||
                                        (y + 1 < ny && At(x, y + 1, z) & kAir) || (z > 0 && At(x, y, z - 1) & kAir) || (z + 1 < nz && At(x, y, z + 1) & kAir);
                    v = beside ? Pack(x, y, z) + 1 : 0;
                    if (beside && !Push(Pack(x, y, z)))
                        return End::kNoRoom;
                }
                if (!Going(static_cast<uint32_t>(nx) / 4))
                    return End::kStopped;
            }
        // Every voxel's nearest of those, spread out from all of them at once: a neighbour's taken when it's nearer.
        for (uint32_t i; Pop(i);) {
            int x, y, z, sx, sy, sz;
            Unpack(i, x, y, z);
            const uint32_t site = At(x, y, z) & kLow;
            Unpack(site - 1, sx, sy, sz);
            for (int mz = std::max(0, z - 1); mz <= std::min(nz - 1, z + 1); ++mz)
                for (int my = std::max(0, y - 1); my <= std::min(ny - 1, y + 1); ++my) {
                    uint32_t* const row = &At(0, my, mz);
                    const int across = (my - sy) * (my - sy) + (mz - sz) * (mz - sz);
                    for (int mx = std::max(0, x - 1); mx <= std::min(nx - 1, x + 1); ++mx) {
                        uint32_t& v = row[mx];
                        const uint32_t had = v & kLow;
                        if (had == site)
                            continue;
                        if (had) {
                            int hx, hy, hz;
                            Unpack(had - 1, hx, hy, hz);
                            if ((mx - sx) * (mx - sx) + across >= (mx - hx) * (mx - hx) + (my - hy) * (my - hy) + (mz - hz) * (mz - hz))
                                continue;
                        }
                        v = (v & kAir) | site;
                        if (!Push(Pack(mx, my, mz)))
                            return End::kNoRoom;
                    }
                }
            if (!Going(4))
                return End::kStopped;
        }
        // The field read once a cell (tenths of a millimetre, negative inside; the surface voxels half a voxel in).
        const int32_t version = 2;
        std::memcpy(file, "GSDF", 4), std::memcpy(file + 4, &version, 4), std::memcpy(file + 8, p_.cells, 12);
        std::memcpy(file + 20, p_.from, 12), std::memcpy(file + 32, &p_.cell, 4);
        uint8_t* out = file + kHead;
        for (int z = 0; z < p_.cells[2]; ++z)
            for (int y = 0; y < p_.cells[1]; ++y) {
                for (int x = 0; x < p_.cells[0]; ++x) {
                    const float p[3] = {p_.from[0] + x * p_.cell, p_.from[1] + y * p_.cell, p_.from[2] + z * p_.cell};
                    int vx, vy, vz;
                    float d = kMargin;
                    if (Cell(p, vx, vy, vz)) {
                        const uint32_t v = At(vx, vy, vz);
                        d = 1e9f;
                        if (v & kLow) {
                            int sx, sy, sz;
                            Unpack((v & kLow) - 1, sx, sy, sz);
                            const float ex = static_cast<float>(vx - sx), ey = static_cast<float>(vy - sy), ez = static_cast<float>(vz - sz);
                            d = std::sqrt(ex * ex + ey * ey + ez * ez);
                        }
                        d = d * p_.fine;
                        if (!(v & kAir))
                            d = -d - 0.5f * p_.fine;
                    }
                    const auto cell = static_cast<int16_t>(std::clamp(std::lround(d * 10000.0f), -32767l, 32767l));
                    std::memcpy(out, &cell, 2);
                    out += 2;
                }
                if (!Going(static_cast<uint32_t>(p_.cells[0]) / 2))
                    return End::kStopped;
            }
        return End::kDone;
    }

    const Mesh& gun_;
    const Plan p_;
    const Host host_;
    int perPiece_ = 1;
    std::vector<uint32_t*> pieces_, layer_;
    Link *head_ = nullptr, *tail_ = nullptr, *spare_ = nullptr;
    size_t pushed_ = 0, popped_ = 0;
    size_t held_ = 0, most_ = 0;
    uint32_t done_ = 0;
};

}  // namespace shapecut
