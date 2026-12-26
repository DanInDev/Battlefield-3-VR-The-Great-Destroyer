// Makes the tables of src/turretmetaldata.h: a mounted gun's metal as a few dozen boxes in the gun's own frame (x left, y up, z to the muzzle, from its pivot), for the free hands beside it
// (src/turretmetal.h, docs/research/mounted_gun.md 20.14).
//
//   turretmetalmake <mesh.tri> <Name> <pivot x y z> <part,part,...> <from x y z> <to x y z> <most boxes> [-section]...
//
// mesh.tri: what tools/meshtris.py writes out of the game's own files (a triangle's nine numbers in the vehicle's frame, the gun straight ahead and level; its section; its part). -N leaves
// section N out (the shadow's own copy). The row's boxes go to the standard output, how near they are to the mesh to the error output.
//
// How: the mesh in cells of 3 mm; what a ball of 5 mm can reach from outside is air, the rest metal (so an open underside or a slot too narrow for a finger is none); then again and again the
// box of nothing but metal that covers the most of the surface not covered yet; at last each face moved to where the mesh really is there.
#include <algorithm>
#include <array>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

namespace {

struct V {
    float x, y, z;
    float operator[](int i) const { return i == 0 ? x : i == 1 ? y : z; }
};
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V Cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Length(V a) { return std::sqrt(Dot(a, a)); }
struct Tri {
    V a, b, c;
};

V Closest(V p, const Tri& t) {
    const V ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
    const float d1 = Dot(ab, ap), d2 = Dot(ac, ap);
    if (d1 <= 0 && d2 <= 0) return t.a;
    const V bp = p - t.b;
    const float d3 = Dot(ab, bp), d4 = Dot(ac, bp);
    if (d3 >= 0 && d4 <= d3) return t.b;
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) return t.a + ab * (d1 / (d1 - d3));
    const V cp = p - t.c;
    const float d5 = Dot(ab, cp), d6 = Dot(ac, cp);
    if (d6 >= 0 && d5 <= d6) return t.c;
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) return t.a + ac * (d2 / (d2 - d6));
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0) return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    const float w = 1.0f / (va + vb + vc);
    return t.a + ab * (vb * w) + ac * (vc * w);
}

constexpr float kCell = 0.003f, kBall = 0.005f, kBand = 0.011f, kPad = 0.024f;
struct Box {
    float lo[3], hi[3];
};
float Off(const Box& b, V p) {  // the signed distance
    float out = 0.0f, in = -1e9f;
    for (int i = 0; i < 3; ++i) {
        const float d = std::fmax(b.lo[i] - p[i], p[i] - b.hi[i]);
        out += d > 0 ? d * d : 0.0f, in = std::fmax(in, d);
    }
    return in > 0 ? std::sqrt(out) : in;
}

}  // namespace

int main(int argc, char** argv) {
    if (argc < 13)
        return 1;
    const char* name = argv[2];
    const V pivot{float(atof(argv[3])), float(atof(argv[4])), float(atof(argv[5]))};
    std::vector<int> parts, skip;
    for (char* p = strtok(argv[6], ","); p; p = strtok(nullptr, ","))
        parts.push_back(atoi(p));
    float from[3], to[3];
    for (int i = 0; i < 3; ++i)
        from[i] = float(atof(argv[7 + i])) - kPad, to[i] = float(atof(argv[10 + i])) + kPad;
    const int most = argc > 13 ? atoi(argv[13]) : 80;
    for (int i = 14; i < argc; ++i)
        skip.push_back(-atoi(argv[i]));
    std::vector<Tri> tris;
    if (FILE* f = fopen(argv[1], "rb")) {
        struct Raw {
            float v[9];
            int section, part;
        } r;
        while (fread(&r, 44, 1, f) == 1)
            if (std::find(parts.begin(), parts.end(), r.part) != parts.end() && std::find(skip.begin(), skip.end(), r.section) == skip.end())
                tris.push_back({V{r.v[0], r.v[1], r.v[2]} - pivot, V{r.v[3], r.v[4], r.v[5]} - pivot, V{r.v[6], r.v[7], r.v[8]} - pivot});
        fclose(f);
    }
    int n[3];
    for (int i = 0; i < 3; ++i)
        n[i] = int((to[i] - from[i]) / kCell) + 1;
    const size_t cells = size_t(n[0]) * n[1] * n[2];
    const auto at = [&](int x, int y, int z) { return (size_t(z) * n[1] + y) * n[0] + x; };
    const auto centre = [&](int x, int y, int z) { return V{from[0] + (x + 0.5f) * kCell, from[1] + (y + 0.5f) * kCell, from[2] + (z + 0.5f) * kCell}; };
    fprintf(stderr, "%s: %zu triangles, %d x %d x %d cells\n", name, tris.size(), n[0], n[1], n[2]);
    // How far each cell's middle is from the mesh (tenths of a millimetre, at most the band).
    std::vector<uint8_t> dist(cells, 255);
    std::vector<std::vector<int>> bucket;
    constexpr float kBucket = 0.012f;
    int bn[3];
    for (int i = 0; i < 3; ++i)
        bn[i] = int((to[i] - from[i]) / kBucket) + 1;
    bucket.resize(size_t(bn[0]) * bn[1] * bn[2]);
    for (int k = 0; k < int(tris.size()); ++k) {
        const Tri& t = tris[k];
        int lo[3], hi[3], bl[3], bh[3];
        bool in = true;
        for (int i = 0; i < 3; ++i) {
            const float a = std::min({t.a[i], t.b[i], t.c[i]}), b = std::max({t.a[i], t.b[i], t.c[i]});
            lo[i] = std::max(0, int(std::floor((a - kBand - from[i]) / kCell))), hi[i] = std::min(n[i] - 1, int(std::floor((b + kBand - from[i]) / kCell)));
            bl[i] = std::max(0, int(std::floor((a - 0.005f - from[i]) / kBucket))), bh[i] = std::min(bn[i] - 1, int(std::floor((b + 0.005f - from[i]) / kBucket)));
            in = in && lo[i] <= hi[i];
        }
        if (!in)
            continue;
        for (int z = lo[2]; z <= hi[2]; ++z)
            for (int y = lo[1]; y <= hi[1]; ++y)
                for (int x = lo[0]; x <= hi[0]; ++x) {
                    const V p = centre(x, y, z);
                    const float d = Length(Closest(p, t) - p);
                    uint8_t& v = dist[at(x, y, z)];
                    if (d < kBand * 2)
                        v = std::min<uint8_t>(v, uint8_t(std::min(254.0f, d * 10000.0f)));
                }
        for (int z = bl[2]; z <= bh[2]; ++z)
            for (int y = bl[1]; y <= bh[1]; ++y)
                for (int x = bl[0]; x <= bh[0]; ++x)
                    bucket[(size_t(z) * bn[1] + y) * bn[0] + x].push_back(k);
    }
    // The air: from the corner behind and above, wherever a ball of 5 mm goes.
    const uint8_t ball = uint8_t(kBall * 10000.0f);
    std::vector<uint8_t> air(cells, 0);  // 1: the ball's middle can be there; 2: it covers it
    std::vector<std::array<int16_t, 3>> todo{{int16_t(n[0] - 2), int16_t(n[1] - 2), 1}};
    air[at(n[0] - 2, n[1] - 2, 1)] = 1;
    while (!todo.empty()) {
        const auto c = todo.back();
        todo.pop_back();
        for (int d = 0; d < 6; ++d) {
            const int x = c[0] + (d == 0) - (d == 1), y = c[1] + (d == 2) - (d == 3), z = c[2] + (d == 4) - (d == 5);
            if (x < 0 || y < 0 || z < 0 || x >= n[0] || y >= n[1] || z >= n[2])
                continue;
            uint8_t& a = air[at(x, y, z)];
            if (!a && dist[at(x, y, z)] > ball)
                a = 1, todo.push_back({int16_t(x), int16_t(y), int16_t(z)});
        }
    }
    const int reach = int(kBall / kCell) + 1;
    for (int z = 0; z < n[2]; ++z)
        for (int y = 0; y < n[1]; ++y)
            for (int x = 0; x < n[0]; ++x) {
                if (air[at(x, y, z)] != 1 || dist[at(x, y, z)] > ball + 90)
                    continue;
                for (int c = -reach; c <= reach; ++c)
                    for (int b = -reach; b <= reach; ++b)
                        for (int a = -reach; a <= reach; ++a)
                            if (float(a * a + b * b + c * c) * kCell * kCell <= kBall * kBall && x + a >= 0 && y + b >= 0 && z + c >= 0 && x + a < n[0] && y + b < n[1] && z + c < n[2])
                                if (uint8_t& v = air[at(x + a, y + b, z + c)]; !v)
                                    v = 2;
            }
    // Metal, its shell (metal with air within two cells) not covered yet.
    std::vector<uint8_t> shell(cells, 0);
    size_t metal = 0, left = 0;
    for (int z = 2; z < n[2] - 2; ++z)
        for (int y = 2; y < n[1] - 2; ++y)
            for (int x = 2; x < n[0] - 2; ++x) {
                if (air[at(x, y, z)])
                    continue;
                ++metal;
                bool open = false;
                for (int k = 1; k <= 2 && !open; ++k)
                    open = air[at(x + k, y, z)] || air[at(x - k, y, z)] || air[at(x, y + k, z)] || air[at(x, y - k, z)] || air[at(x, y, z + k)] || air[at(x, y, z - k)];
                shell[at(x, y, z)] = open;
                left += open;
            }
    const size_t whole = left;
    fprintf(stderr, "metal %zu cells, its shell %zu\n", metal, whole);
    const auto sums = [&](auto value) {
        std::vector<uint32_t> s(size_t(n[0] + 1) * (n[1] + 1) * (n[2] + 1), 0);
        for (int z = 0; z < n[2]; ++z)
            for (int y = 0; y < n[1]; ++y) {
                uint32_t row = 0;
                for (int x = 0; x < n[0]; ++x) {
                    row += value(at(x, y, z)) ? 1 : 0;
                    const auto S = [&](int a, int b, int c) -> uint32_t& { return s[(size_t(c) * (n[1] + 1) + b) * (n[0] + 1) + a]; };
                    S(x + 1, y + 1, z + 1) = row + S(x + 1, y, z + 1) + S(x + 1, y + 1, z) - S(x + 1, y, z);
                }
            }
        return s;
    };
    const auto count = [&](const std::vector<uint32_t>& s, const int* lo, const int* hi) {
        const auto S = [&](int a, int b, int c) { return int64_t(s[(size_t(c) * (n[1] + 1) + b) * (n[0] + 1) + a]); };
        return S(hi[0], hi[1], hi[2]) - S(lo[0], hi[1], hi[2]) - S(hi[0], lo[1], hi[2]) - S(hi[0], hi[1], lo[2]) + S(lo[0], lo[1], hi[2]) + S(lo[0], hi[1], lo[2]) + S(hi[0], lo[1], lo[2]) -
               S(lo[0], lo[1], lo[2]);
    };
    const std::vector<uint32_t> airs = sums([&](size_t i) { return air[i] != 0; });
    std::mt19937 rng(7);
    std::vector<Box> boxes;
    std::vector<std::array<int, 6>> taken;
    while (int(boxes.size()) < most && left > whole / 40) {
        std::vector<std::array<int16_t, 3>> open;
        for (int z = 0; z < n[2]; ++z)
            for (int y = 0; y < n[1]; ++y)
                for (int x = 0; x < n[0]; ++x)
                    if (shell[at(x, y, z)] == 1)
                        open.push_back({int16_t(x), int16_t(y), int16_t(z)});
        const std::vector<uint32_t> uncovered = sums([&](size_t i) { return shell[i] == 1; });
        // (where the hands are, its rear 25 cm, counts twelve times)
        const int rearTo = int((0.25f + kPad) / kCell);
        int best[6] = {};
        double bestGain = 0;
        for (int seed = 0; seed < 150; ++seed) {
            const auto s = open[rng() % open.size()];
            int axes[3] = {0, 1, 2};
            for (int way = 0; way < 7; ++way) {
                int b[6] = {s[0], s[1], s[2], s[0] + 1, s[1] + 1, s[2] + 1};
                const auto grow = [&](int axis, bool up) {
                    int lo[3] = {b[0], b[1], b[2]}, hi[3] = {b[3], b[4], b[5]};
                    if (up)
                        lo[axis] = hi[axis], ++hi[axis];
                    else
                        hi[axis] = lo[axis], --lo[axis];
                    if (lo[axis] < 0 || hi[axis] > n[axis] || count(airs, lo, hi))
                        return false;
                    b[up ? 3 + axis : axis] += up ? 1 : -1;
                    return true;
                };
                if (way < 6) {
                    for (int k = 0; k < 3; ++k) {
                        while (grow(axes[k], true)) {}
                        while (grow(axes[k], false)) {}
                    }
                    std::next_permutation(axes, axes + 3);
                } else {
                    for (bool any = true; any;) {
                        any = false;
                        for (int k = 0; k < 6; ++k)
                            any = grow(k % 3, k < 3) || any;
                    }
                }
                int rearHi[3] = {b[3], b[4], std::min(b[5], rearTo)};
                const double gain = double(count(uncovered, b, b + 3)) + (b[2] < rearTo ? 11.0 * double(count(uncovered, b, rearHi)) : 0.0) + 1e-6 * double(b[3] - b[0]) * (b[4] - b[1]) * (b[5] - b[2]);
                if (gain > bestGain)
                    bestGain = gain, std::memcpy(best, b, sizeof(best));
            }
        }
        if (bestGain < 6)
            break;
        for (int z = best[2]; z < best[5]; ++z)
            for (int y = best[1]; y < best[4]; ++y)
                for (int x = best[0]; x < best[3]; ++x)
                    if (uint8_t& v = shell[at(x, y, z)]; v == 1)
                        v = 2, --left;
        Box b;
        for (int i = 0; i < 3; ++i)
            b.lo[i] = from[i] + best[i] * kCell, b.hi[i] = from[i] + best[3 + i] * kCell;
        boxes.push_back(b);
        taken.push_back({best[0], best[1], best[2], best[3], best[4], best[5]});
    }
    fprintf(stderr, "%zu boxes, %.1f %% of the shell not in one\n", boxes.size(), 100.0 * double(left) / double(whole));
    const auto nearest = [&](V p, float within, V& out) {
        float least = within;
        int lo[3], hi[3];
        for (int i = 0; i < 3; ++i)
            lo[i] = std::clamp(int((p[i] - within - from[i]) / kBucket), 0, bn[i] - 1), hi[i] = std::clamp(int((p[i] + within - from[i]) / kBucket), 0, bn[i] - 1);
        for (int z = lo[2]; z <= hi[2]; ++z)
            for (int y = lo[1]; y <= hi[1]; ++y)
                for (int x = lo[0]; x <= hi[0]; ++x)
                    for (int k : bucket[(size_t(z) * bn[1] + y) * bn[0] + x]) {
                        const V c = Closest(p, tris[k]);
                        if (const float d = Length(c - p); d < least)
                            least = d, out = c;
                    }
        return least < within;
    };
    // Each face to where the mesh is.
    for (size_t k = 0; k < boxes.size(); ++k)
        for (int face = 0; face < 6; ++face) {
            const int axis = face % 3, u = (axis + 1) % 3, v = (axis + 2) % 3;
            const bool up = face >= 3;
            std::vector<float> off;
            int outer = 0;
            for (int a = taken[k][u]; a < taken[k][3 + u]; ++a)
                for (int b = taken[k][v]; b < taken[k][3 + v]; ++b) {
                    int c[3];
                    c[u] = a, c[v] = b, c[axis] = up ? taken[k][3 + axis] : taken[k][axis] - 1;
                    if (c[axis] < 0 || c[axis] >= n[axis] || !air[at(c[0], c[1], c[2])])
                        continue;
                    ++outer;
                    float q[3];
                    q[u] = from[u] + (a + 0.5f) * kCell, q[v] = from[v] + (b + 0.5f) * kCell, q[axis] = up ? boxes[k].hi[axis] : boxes[k].lo[axis];
                    V c2;
                    if (!nearest({q[0], q[1], q[2]}, 0.0045f, c2))
                        continue;
                    const V d = c2 - V{q[0], q[1], q[2]};
                    if (std::fabs(d[u]) < 0.0012f && std::fabs(d[v]) < 0.0012f)
                        off.push_back(d[axis]);
                }
            if (off.size() < 3 || off.size() * 5 < size_t(outer))
                continue;
            std::nth_element(off.begin(), off.begin() + off.size() / 2, off.end());
            const float m = std::clamp(off[off.size() / 2], -0.003f, 0.003f);
            (up ? boxes[k].hi[axis] : boxes[k].lo[axis]) += m;
        }
    // How near: the mesh's own outside from the boxes, the boxes' outside from the mesh.
    const auto unionOff = [&](V p, int but = -1) {
        float d = 1.0f;
        for (int k = 0; k < int(boxes.size()); ++k)
            if (k != but)
                d = std::min(d, Off(boxes[k], p));
        return d;
    };
    for (int zone = 0; zone < 2; ++zone) {
        const float rear = zone ? 1e9f : from[2] + kPad + 0.16f;
        std::vector<float> area;
        float sum = 0;
        for (const Tri& t : tris)
            area.push_back(sum += 0.5f * Length(Cross(t.b - t.a, t.c - t.a)));
        std::uniform_real_distribution<float> r01(0.0f, 1.0f);
        int hist[6] = {}, total = 0, outN = 0, outHist[6] = {};
        float worstIn = 0, worstOut = 0;
        V whereIn{}, whereOut{};
        for (int k = 0; k < 60000; ++k) {
            const Tri& t = tris[std::lower_bound(area.begin(), area.end(), r01(rng) * sum) - area.begin()];
            float a = r01(rng), b = r01(rng);
            if (a + b > 1)
                a = 1 - a, b = 1 - b;
            const V p = t.a + (t.b - t.a) * a + (t.c - t.a) * b;
            int c[3];
            bool in = p.z < rear;
            for (int i = 0; i < 3; ++i)
                c[i] = int(std::floor((p[i] - from[i]) / kCell)), in = in && c[i] >= 2 && c[i] < n[i] - 2;
            if (!in)
                continue;
            bool open = false;
            for (int d = 0; d < 27 && !open; ++d)
                open = air[at(c[0] + d % 3 - 1, c[1] + d / 3 % 3 - 1, c[2] + d / 9 - 1)] != 0;
            if (!open)
                continue;
            const float d = unionOff(p);
            ++total;
            const float e = std::fabs(d) * 1000.0f;
            ++hist[e < 1 ? 0 : e < 2 ? 1 : e < 3 ? 2 : e < 5 ? 3 : e < 8 ? 4 : 5];
            if (d > worstIn)
                worstIn = d, whereIn = p;
        }
        for (int k = 0; k < 60000; ++k) {
            const int b = int(rng() % boxes.size()), face = int(rng() % 6), axis = face % 3;
            float q[3];
            for (int i = 0; i < 3; ++i)
                q[i] = boxes[b].lo[i] + (boxes[b].hi[i] - boxes[b].lo[i]) * r01(rng);
            q[axis] = face >= 3 ? boxes[b].hi[axis] : boxes[b].lo[axis];
            const V p{q[0], q[1], q[2]};
            if (p.z >= rear || unionOff(p, b) < 0.0005f)
                continue;
            V c;
            const float d = nearest(p, 0.02f, c) ? Length(c - p) : 0.02f;
            ++outN;
            const float e = d * 1000.0f;
            ++outHist[e < 1 ? 0 : e < 2 ? 1 : e < 3 ? 2 : e < 5 ? 3 : e < 8 ? 4 : 5];
            if (d > worstOut)
                worstOut = d, whereOut = p;
        }
        fprintf(stderr, "%s: the mesh's outside from the boxes: under 1 mm %.1f %%, 2 %.1f, 3 %.1f, 5 %.1f, 8 %.1f, more %.1f; farthest outside them %.1f mm at %.3f %.3f %.3f\n", zone ? "all of it" : "its rear 16 cm",
                100.0 * hist[0] / total, 100.0 * hist[1] / total, 100.0 * hist[2] / total, 100.0 * hist[3] / total, 100.0 * hist[4] / total, 100.0 * hist[5] / total, worstIn * 1000, whereIn.x, whereIn.y,
                whereIn.z);
        fprintf(stderr, "   the boxes' outside from the mesh: under 1 mm %.1f %%, 2 %.1f, 3 %.1f, 5 %.1f, 8 %.1f, more %.1f; farthest %.1f mm at %.3f %.3f %.3f\n", 100.0 * outHist[0] / outN, 100.0 * outHist[1] / outN,
                100.0 * outHist[2] / outN, 100.0 * outHist[3] / outN, 100.0 * outHist[4] / outN, 100.0 * outHist[5] / outN, worstOut * 1000, whereOut.x, whereOut.y, whereOut.z);
    }
    printf("inline constexpr Box k%s[] = {\n", name);
    for (size_t k = 0; k < boxes.size(); ++k) {
        printf("%s{", k % 4 == 0 ? "    " : " ");
        for (int i = 0; i < 6; ++i)
            printf("%s%d", i ? ", " : "", int(std::lround((i < 3 ? boxes[k].lo[i] : boxes[k].hi[i - 3]) * 10000.0f)));
        printf("},%s", k % 4 == 3 || k + 1 == boxes.size() ? "\n" : "");
    }
    printf("};\n");
}
