#pragma once
// For tools/closementest.cpp: the game's own soldiers (build\survey\men, made by tools/menshapes.py; never in the repository), dressed, posed and skinned as the game skins them, and how far a
// point is from what's drawn of them.
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/menshape.h"

namespace men {

struct V3 {
    float x = 0, y = 0, z = 0;
};
inline V3 operator+(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(V3 a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Len(V3 a) { return std::sqrt(Dot(a, a)); }
inline V3 Unit(V3 a) { return a * (1.0f / std::fmax(Len(a), 1e-9f)); }

using menshape::Bone;
inline V3 Turned(const Bone& b, V3 v) {
    return {v.x * b.at[0] + v.y * b.at[3] + v.z * b.at[6], v.x * b.at[1] + v.y * b.at[4] + v.z * b.at[7], v.x * b.at[2] + v.y * b.at[5] + v.z * b.at[8]};
}
inline V3 Placed(const Bone& b, V3 v) { return Turned(b, v) + V3{b.at[9], b.at[10], b.at[11]}; }
inline V3 Local(const Bone& b, V3 p) {
    const V3 d = p - V3{b.at[9], b.at[10], b.at[11]};
    return {Dot(d, {b.at[0], b.at[1], b.at[2]}), Dot(d, {b.at[3], b.at[4], b.at[5]}), Dot(d, {b.at[6], b.at[7], b.at[8]})};
}
inline Bone Then(const Bone& child, const Bone& parent) {  // the child in its parent's space -> in the parent's own
    Bone o;
    for (int r = 0; r < 3; ++r) {
        const V3 v = Turned(parent, {child.at[r * 3], child.at[r * 3 + 1], child.at[r * 3 + 2]});
        o.at[r * 3] = v.x, o.at[r * 3 + 1] = v.y, o.at[r * 3 + 2] = v.z;
    }
    const V3 p = Placed(parent, {child.at[9], child.at[10], child.at[11]});
    o.at[9] = p.x, o.at[10] = p.y, o.at[11] = p.z;
    return o;
}
inline Bone In(const Bone& b, const Bone& parent) {  // the world's b in its parent's space
    Bone o;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            o.at[r * 3 + c] = b.at[r * 3] * parent.at[c * 3] + b.at[r * 3 + 1] * parent.at[c * 3 + 1] + b.at[r * 3 + 2] * parent.at[c * 3 + 2];
    const V3 p = Local(parent, {b.at[9], b.at[10], b.at[11]});
    o.at[9] = p.x, o.at[10] = p.y, o.at[11] = p.z;
    return o;
}
inline Bone About(V3 axis, float degrees) {
    const float a = degrees * 3.14159265f / 180.0f, c = std::cos(a), s = std::sin(a);
    const V3 u = Unit(axis), of[3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
    Bone o;
    for (int r = 0; r < 3; ++r) {
        const V3 v = of[r] * c + Cross(u, of[r]) * s + u * (Dot(u, of[r]) * (1 - c));
        o.at[r * 3] = v.x, o.at[r * 3 + 1] = v.y, o.at[r * 3 + 2] = v.z;
    }
    return o;
}

struct Skeleton {
    std::vector<int> parent;
    std::vector<Bone> rest;
    bool Load(const std::string& folder) {
        FILE* f = std::fopen((folder + "\\skeleton.bin").c_str(), "rb");
        if (!f)
            return false;
        uint32_t n = 0;
        std::fread(&n, 4, 1, f);
        for (uint32_t i = 0; i < n && i < 1000; ++i) {
            int32_t p = 0;
            Bone b;
            std::fread(&p, 4, 1, f), std::fread(b.at, 4, 12, f);
            parent.push_back(p), rest.push_back(b);
        }
        std::fclose(f);
        return n == static_cast<uint32_t>(menshape::kBones);
    }
};
// A joint turned from the rest pose, about an axis of the model's (x his left, y up, z the way he faces).
struct Turn {
    int bone;
    V3 axis;
    float degrees;
};
enum { kHips = 4, kSpine = 5, kSpine1 = 6, kSpine2 = 7, kLArm = 9, kLFore = 11, kNeck = 43, kHead = 45, kRArm = 121, kRFore = 123, kLThigh = 181, kLShin = 183, kLFoot = 184, kRThigh = 196, kRShin = 198, kRFoot = 199 };
struct Pose {
    std::vector<Turn> turns;
    Bone hips;       // the whole of him turned, about his hips
    float down = 0;  // his hips lower
};
inline std::vector<Bone> Bones(const Skeleton& s, const Pose& p, V3 place, float yaw) {
    std::vector<Bone> o(s.rest.size());
    Bone world = About({0, 1, 0}, yaw);
    world.at[9] = place.x, world.at[10] = place.y, world.at[11] = place.z;
    for (size_t b = 0; b < o.size(); ++b) {
        const int up = s.parent[b];
        Bone l = up >= 0 ? In(s.rest[b], s.rest[up]) : s.rest[b];
        for (const Turn& t : p.turns)
            if (t.bone == static_cast<int>(b)) {
                // (Turned about its own place: the axis from the model's space into its parent's.)
                Bone turned = s.rest[b];
                const Bone by = About(t.axis, t.degrees);
                for (int r = 0; r < 3; ++r) {
                    const Bone now = up >= 0 ? Then(l, s.rest[up]) : l;
                    const V3 v = Turned(by, {now.at[r * 3], now.at[r * 3 + 1], now.at[r * 3 + 2]});
                    turned.at[r * 3] = v.x, turned.at[r * 3 + 1] = v.y, turned.at[r * 3 + 2] = v.z;
                }
                l = up >= 0 ? In(turned, s.rest[up]) : turned;
            }
        if (static_cast<int>(b) == kHips) {
            Bone at = s.rest[b];
            const V3 mid{at.at[9], at.at[10], at.at[11]};
            Bone turn = p.hips;
            const V3 moved = mid - Turned(turn, mid);
            turn.at[9] = moved.x, turn.at[10] = moved.y - p.down, turn.at[11] = moved.z;
            Bone now = Then(up >= 0 ? Then(l, s.rest[up]) : l, turn);
            o[b] = Then(now, world);
            continue;
        }
        o[b] = up >= 0 ? Then(l, o[up]) : Then(l, world);
    }
    return o;
}
inline Pose Straight() {
    Pose p;
    p.hips = About({0, 1, 0}, 0);
    return p;
}
inline Pose Standing() {  // a rifle at his chest
    Pose p = Straight();
    p.turns = {{kLArm, {1, 0, 0}, -35}, {kLArm, {0, 1, 0}, -25}, {kLFore, {1, 0, 0}, -50}, {kRArm, {1, 0, 0}, -10}, {kRFore, {0, 1, 0}, -40}, {kRFore, {1, 0, 0}, -30}};
    return p;
}
inline Pose Walking(float phase) {
    Pose p = Standing();
    const float s = std::sin(phase * 6.2831853f), c = std::cos(phase * 6.2831853f);
    for (const Turn& t : {Turn{kLThigh, {1, 0, 0}, -28 * s}, Turn{kRThigh, {1, 0, 0}, 28 * s}, Turn{kLShin, {1, 0, 0}, 10 + 25 * std::fmax(c, 0.0f)}, Turn{kRShin, {1, 0, 0}, 10 + 25 * std::fmax(-c, 0.0f)},
                          Turn{kSpine, {0, 1, 0}, 6 * s}, Turn{kSpine1, {1, 0, 0}, 5}})
        p.turns.push_back(t);
    p.down = 0.03f + 0.02f * std::fabs(s);
    return p;
}
inline Pose Kneeling() {
    Pose p = Standing();
    for (const Turn& t : {Turn{kLThigh, {1, 0, 0}, -85}, Turn{kLShin, {1, 0, 0}, 88}, Turn{kRThigh, {1, 0, 0}, 5}, Turn{kRShin, {1, 0, 0}, 85}, Turn{kSpine, {1, 0, 0}, 12}, Turn{kSpine1, {1, 0, 0}, 8}, Turn{kHead, {1, 0, 0}, -15}})
        p.turns.push_back(t);
    p.down = 0.43f;
    return p;
}
inline Pose Lying() {
    Pose p = Standing();
    p.hips = About({1, 0, 0}, 88);
    for (const Turn& t : {Turn{kLThigh, {0, 0, 1}, 14}, Turn{kRThigh, {0, 0, 1}, -10}, Turn{kRShin, {1, 0, 0}, 20}, Turn{kNeck, {1, 0, 0}, -35}})
        p.turns.push_back(t);
    p.down = 0.80f;
    return p;
}

struct Mesh {
    std::string name;
    int kind = 0;
    struct Vert {
        V3 at;
        uint16_t bone[4];
        float weight[4];
    };
    std::vector<Vert> verts;
    std::vector<uint32_t> tris;
    bool Load(const std::string& folder, const std::string& n) {
        name = n;
        FILE* f = std::fopen((folder + "\\" + n + ".bin").c_str(), "rb");
        if (!f)
            return false;
        uint32_t v = 0, t = 0;
        std::fread(&v, 4, 1, f), std::fread(&t, 4, 1, f);
        static_assert(sizeof(Vert) == 36);
        verts.resize(v), tris.resize(t * 3);
        const bool ok = std::fread(verts.data(), 36, v, f) == v && std::fread(tris.data(), 12, t, f) == t;
        std::fclose(f);
        return ok;
    }
};

// A soldier posed, his whole surface in the world, with a grid over it.
class Drawn {
public:
    std::vector<V3> at;
    std::vector<uint32_t> tris;
    void Skin(const Skeleton& s, const std::vector<const Mesh*>& on, const std::vector<Bone>& bones) {
        at.clear(), tris.clear();
        for (const Mesh* m : on) {
            const uint32_t base = static_cast<uint32_t>(at.size());
            for (const Mesh::Vert& v : m->verts) {
                V3 p;
                for (int k = 0; k < 4; ++k)
                    if (v.weight[k] > 0.0f)
                        p = p + Placed(bones[v.bone[k]], Local(s.rest[v.bone[k]], v.at)) * v.weight[k];
                at.push_back(p);
            }
            for (uint32_t i : m->tris)
                tris.push_back(base + i);
        }
        low = {1e9f, 1e9f, 1e9f}, high = {-1e9f, -1e9f, -1e9f};
        for (const V3& p : at)
            low = {std::fmin(low.x, p.x), std::fmin(low.y, p.y), std::fmin(low.z, p.z)}, high = {std::fmax(high.x, p.x), std::fmax(high.y, p.y), std::fmax(high.z, p.z)};
        nx = static_cast<int>((high.x - low.x) / kCell) + 1, ny = static_cast<int>((high.y - low.y) / kCell) + 1, nz = static_cast<int>((high.z - low.z) / kCell) + 1;
        grid.assign(static_cast<size_t>(nx) * ny * nz, {});
        seen.assign(tris.size() / 3, 0), stamp = 0;
        for (uint32_t t = 0; t < tris.size() / 3; ++t) {
            const V3 a = at[tris[3 * t]], b = at[tris[3 * t + 1]], c = at[tris[3 * t + 2]];
            const int x0 = Cell(std::fmin(a.x, std::fmin(b.x, c.x)), low.x, nx), x1 = Cell(std::fmax(a.x, std::fmax(b.x, c.x)), low.x, nx), y0 = Cell(std::fmin(a.y, std::fmin(b.y, c.y)), low.y, ny),
                      y1 = Cell(std::fmax(a.y, std::fmax(b.y, c.y)), low.y, ny), z0 = Cell(std::fmin(a.z, std::fmin(b.z, c.z)), low.z, nz), z1 = Cell(std::fmax(a.z, std::fmax(b.z, c.z)), low.z, nz);
            for (int x = x0; x <= x1; ++x)
                for (int y = y0; y <= y1; ++y)
                    for (int z = z0; z <= z1; ++z)
                        grid[(static_cast<size_t>(x) * ny + y) * nz + z].push_back(t);
        }
    }
    // The nearest of him: how far, and which triangle.
    float Nearest(V3 p, float most, int* which = nullptr) const {
        float best = most;
        for (int ring = 0; ring * kCell <= best + kCell && ring < 12; ++ring) {
            const int cx = static_cast<int>(std::floor((p.x - low.x) / kCell)), cy = static_cast<int>(std::floor((p.y - low.y) / kCell)), cz = static_cast<int>(std::floor((p.z - low.z) / kCell));
            for (int x = cx - ring; x <= cx + ring; ++x)
                for (int y = cy - ring; y <= cy + ring; ++y)
                    for (int z = cz - ring; z <= cz + ring; ++z) {
                        if (std::max({std::abs(x - cx), std::abs(y - cy), std::abs(z - cz)}) != ring || x < 0 || y < 0 || z < 0 || x >= nx || y >= ny || z >= nz)
                            continue;
                        for (uint32_t t : grid[(static_cast<size_t>(x) * ny + y) * nz + z])
                            if (const float d = ToTri(p, t); d < best) {
                                best = d;
                                if (which)
                                    *which = static_cast<int>(t);
                            }
                    }
        }
        return best;
    }
    // Is it in him? By what a line out of it goes through of his surface: his inside comes out through its outer side. Six ways, for his meshes aren't shut (a sleeve's end, a collar): most of them.
    bool Inside(V3 p) const {
        int in = 0;
        for (int way = 0; way < 6; ++way) {
            const int k = way / 2, a = (k + 1) % 3, b = (k + 2) % 3;
            const float dir = way & 1 ? -1.0f : 1.0f, at_[3] = {p.x + 1.3e-5f, p.y + 0.7e-5f, p.z - 1.1e-5f}, from[3] = {low.x, low.y, low.z};
            const int n[3] = {nx, ny, nz};
            int c[3];
            for (int i = 0; i < 3; ++i)
                c[i] = static_cast<int>(std::floor((at_[i] - from[i]) / kCell));
            if (c[a] < 0 || c[b] < 0 || c[a] >= n[a] || c[b] >= n[b])
                continue;
            ++stamp;
            int sum = 0;
            for (c[k] = std::clamp(c[k], 0, n[k] - 1); c[k] >= 0 && c[k] < n[k]; c[k] += way & 1 ? -1 : 1)
                for (uint32_t t : grid[(static_cast<size_t>(c[0]) * ny + c[1]) * nz + c[2]]) {
                    if (seen[t] == stamp)
                        continue;
                    seen[t] = stamp;
                    float v[3][3];
                    for (int i = 0; i < 3; ++i) {
                        const V3& q = at[tris[3 * t + i]];
                        v[i][0] = q.x - at_[0], v[i][1] = q.y - at_[1], v[i][2] = q.z - at_[2];
                    }
                    const float e0 = v[1][a] * v[2][b] - v[1][b] * v[2][a], e1 = v[2][a] * v[0][b] - v[2][b] * v[0][a], e2 = v[0][a] * v[1][b] - v[0][b] * v[1][a], e = e0 + e1 + e2;
                    if (!((e0 >= 0 && e1 >= 0 && e2 >= 0) || (e0 <= 0 && e1 <= 0 && e2 <= 0)) || std::fabs(e) < 1e-12f)
                        continue;
                    const float along = (e0 * v[0][k] + e1 * v[1][k] + e2 * v[2][k]) / e;
                    if (along * dir > 0.0f)
                        sum += (e > 0.0f) == (dir > 0.0f) ? 1 : -1;
                }
            in += sum >= 1;
        }
        return in >= 4;
    }
    V3 low, high;

private:
    static constexpr float kCell = 0.03f;
    int nx = 0, ny = 0, nz = 0;
    std::vector<std::vector<uint32_t>> grid;
    mutable std::vector<uint32_t> seen;
    mutable uint32_t stamp = 0;
    static int Cell(float v, float from, int n) { return std::clamp(static_cast<int>((v - from) / kCell), 0, n - 1); }
    float ToTri(V3 p, uint32_t t) const {
        const V3 a = at[tris[3 * t]], b = at[tris[3 * t + 1]], c = at[tris[3 * t + 2]];
        const V3 ab = b - a, ac = c - a, ap = p - a;
        const float d1 = Dot(ab, ap), d2 = Dot(ac, ap);
        if (d1 <= 0 && d2 <= 0) return Len(ap);
        const V3 bp = p - b;
        const float d3 = Dot(ab, bp), d4 = Dot(ac, bp);
        if (d3 >= 0 && d4 <= d3) return Len(bp);
        const float vc = d1 * d4 - d3 * d2;
        if (vc <= 0 && d1 >= 0 && d3 <= 0) return Len(p - (a + ab * (d1 / (d1 - d3))));
        const V3 cp = p - c;
        const float d5 = Dot(ab, cp), d6 = Dot(ac, cp);
        if (d6 >= 0 && d5 <= d6) return Len(cp);
        const float vb = d5 * d2 - d1 * d6;
        if (vb <= 0 && d2 >= 0 && d6 <= 0) return Len(p - (a + ac * (d2 / (d2 - d6))));
        const float va = d3 * d6 - d5 * d4;
        if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) return Len(p - (b + (c - b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)))));
        const float dn = 1.0f / (va + vb + vc);
        return Len(p - (a + ab * (vb * dn) + ac * (vc * dn)));
    }
};

}  // namespace men
