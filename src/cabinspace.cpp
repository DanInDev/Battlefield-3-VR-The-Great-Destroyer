// The tank's inside as something solid (cabinspace.h).
//
// HOW A BALL STAYS OUT. A triangle has no dents: the plane through its point nearest to the ball's middle, square to the way from there to the middle, has the
// whole triangle on its far side. A ball that keeps its own size off such a plane, one for every face near it, touches none of these faces: not at the end of a
// move and not on the straight way there, and that holds for a move as long as the faces were looked for (`reach`). So one step is: the planes laid from where the
// ball is; the place among them nearest to where it is wanted, exactly (three planes at the most decide it); there, and the planes laid anew. When a step takes it
// no nearer any more, that is where it rests, and from there the same question has the same answer: no trembling. No step goes through a face, so no hand is
// too fast; cracks between faces, doubled ones and ones turned the wrong way make no difference, each face keeps the ball off by itself, on whichever side it is.
//
// A plane too many is a wall that isn't there (over a flat panel of many triangles each would hold the ball back a little at the next one's edge). So the
// nearest face lays its plane first, every face wholly behind that needs none, then the nearest of the rest, and so on.

#include "cabinspace.h"

#include <emmintrin.h>

#include <algorithm>
#include <cmath>
#include <cstring>

namespace cabinspace {
namespace {

using cabin::V3;

constexpr float kSkin = 1e-4f;        // a ball rests this much over its size from a face: room for the numbers' own rounding, too little to be seen
constexpr float kStill = 2e-6f;       // a step no longer than this is none
constexpr float kGraze = 2e-5f;       // a face that a ball on its way comes no nearer than by this is only grazed: a flat wall's next triangle, all along it
constexpr float kFlat = 3e-6f;        // a face standing out no further from a plane lies in it
constexpr float kLargest = 0.5f;      // the largest ball there's any sense in
constexpr int kMostNear = 512;        // the faces one step looks at (more: it looks less far)
constexpr int kMostPlanes = 40;
constexpr int kMostSteps = 24;
constexpr float kQuickest = 2.5f;       // metres a second: a ball making up for what it lags behind its hand

struct P3 {
    float x, y, z;
    P3() = default;
    P3(float a, float b, float c) : x(a), y(b), z(c) {}
    explicit P3(const V3& v) : x(v.x), y(v.y), z(v.z) {}
    V3 Plain() const { V3 v; v.x = x, v.y = y, v.z = z; return v; }
};
inline P3 operator+(const P3& a, const P3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline P3 operator-(const P3& a, const P3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline P3 operator*(const P3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(const P3& a, const P3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float Length(const P3& a) { return std::sqrt(Dot(a, a)); }
inline bool Sound(const P3& a) { return std::fabs(a.x) < 1e4f && std::fabs(a.y) < 1e4f && std::fabs(a.z) < 1e4f; }  // (false for what isn't a number too)
inline float Between(float v, float least, float most) { return v < least ? least : v > most ? most : v; }
inline float Ease(float from, float to, float v) {
    if (to <= from)
        return v > from ? 1.0f : 0.0f;
    const float t = Between((v - from) / (to - from), 0.0f, 1.0f);
    return t * t * (3.0f - 2.0f * t);
}

struct D3 {
    double x, y, z;
};
inline D3 operator+(const D3& a, const D3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline D3 operator*(const D3& a, double s) { return {a.x * s, a.y * s, a.z * s}; }
inline double Dot(const D3& a, const D3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline D3 Cross(const D3& a, const D3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

inline __m128 Dot4(__m128 ax, __m128 ay, __m128 az, __m128 bx, __m128 by, __m128 bz) {
    return _mm_add_ps(_mm_add_ps(_mm_mul_ps(ax, bx), _mm_mul_ps(ay, by)), _mm_mul_ps(az, bz));
}
inline __m128 Pick(__m128 mask, __m128 yes, __m128 no) { return _mm_or_ps(_mm_and_ps(mask, yes), _mm_andnot_ps(mask, no)); }

// A plane that keeps the ball off a face: its middle goes no lower than n . x = c, seen from where it is.
struct Plane {
    D3 n;
    double c;
};

// The place nearest to `t` that no plane has below it. False: there is none. Plane after plane: one that the best place so far lies below decides the place
// together with the ones before it: on that plane, then on the line it shares with another, then at a point of that line.
bool Nearest(const Plane* h, int count, const D3& t, D3& x) {
    constexpr double kBelow = 1e-9;
    x = t;
    for (int i = 0; i < count; ++i) {
        if (Dot(h[i].n, x) >= h[i].c - kBelow)
            continue;
        const double lackI = h[i].c - Dot(h[i].n, t);
        x = t + h[i].n * lackI;
        for (int j = 0; j < i; ++j) {
            if (Dot(h[j].n, x) >= h[j].c - kBelow)
                continue;
            const double g = Dot(h[i].n, h[j].n), off = 1.0 - g * g;
            if (off < 1e-10) {
                if (g > 0.0)
                    continue;  // the same plane but for the rounding
                return false;  // face to face, and no room between them
            }
            const double lackJ = h[j].c - Dot(h[j].n, t);
            const D3 on = t + h[i].n * ((lackI - g * lackJ) / off) + h[j].n * ((lackJ - g * lackI) / off);
            const D3 along = Cross(h[i].n, h[j].n);
            double least = -1e9, most = 1e9;
            for (int k = 0; k < j; ++k) {
                const double slope = Dot(h[k].n, along), lack = h[k].c - Dot(h[k].n, on);
                if (slope > 1e-9)
                    least = std::max(least, lack / slope);
                else if (slope < -1e-9)
                    most = std::min(most, lack / slope);
                else if (lack > 1e-7)
                    return false;
            }
            if (least > most) {
                if ((least - most) * std::sqrt(off) > 1e-7)
                    return false;
                least = most = 0.5 * (least + most);
            }
            x = on + along * (least > 0.0 ? least : most < 0.0 ? most : 0.0);
        }
    }
    return true;
}

// The way of a ball as it was drawn over the steel, corner by corner; free: straight through the air, touching nothing.
struct Trail {
    int count = 0;
    P3 at[kMostSteps + 2];
    bool free[kMostSteps + 2];
    float length = 0.0f;
    void Add(const P3& p, float len, bool f) {
        if (count < kMostSteps + 2)
            at[count] = p, free[count] = f, ++count;
        length += len;
    }
};

}  // namespace

struct Steel {
    using Node = Space::Node;
    using Four = Space::Four;

    // ---- the tree

    struct Corners {
        float p[3][3];
        int section;
    };
    struct Piece {
        float least[3], most[3], middle[3];
        uint32_t face;
    };

    static uint32_t Hash(const Corners& c, const int order[3]) {
        uint32_t h = 2166136261u;
        for (int k = 0; k < 3; ++k)
            for (int i = 0; i < 3; ++i) {
                uint32_t bits;
                std::memcpy(&bits, &c.p[order[k]][i], 4);
                h = (h ^ bits) * 16777619u;
                h ^= h >> 15;
            }
        return h;
    }
    static void Order(const Corners& c, int order[3]) {
        order[0] = 0, order[1] = 1, order[2] = 2;
        std::sort(order, order + 3, [&c](int a, int b) { return std::lexicographical_compare(c.p[a], c.p[a] + 3, c.p[b], c.p[b] + 3); });
    }

    // A face given twice (many of the game's are, once for either side) is kept once: either side of it counts anyway.
    static void Once(std::vector<Corners>& faces) {
        size_t size = 64;
        while (size < faces.size() * 2)
            size *= 2;
        std::vector<uint32_t> table(size, 0);
        size_t kept = 0;
        for (size_t f = 0; f < faces.size(); ++f) {
            int order[3];
            Order(faces[f], order);
            size_t slot = Hash(faces[f], order) & (size - 1);
            bool known = false;
            for (; table[slot]; slot = (slot + 1) & (size - 1)) {
                const Corners& other = faces[table[slot] - 1];
                int theirs[3];
                Order(other, theirs);
                known = true;
                for (int k = 0; k < 3 && known; ++k)
                    known = std::memcmp(other.p[theirs[k]], faces[f].p[order[k]], sizeof(other.p[0])) == 0;
                if (known)
                    break;
            }
            if (known)
                continue;
            faces[kept] = faces[f];
            table[slot] = static_cast<uint32_t>(++kept);
        }
        faces.resize(kept);
    }

    static float Skin(const float least[3], const float most[3]) {
        const float x = most[0] - least[0], y = most[1] - least[1], z = most[2] - least[2];
        return x < 0.0f ? 0.0f : x * y + y * z + z * x;
    }
    static void Empty(float least[3], float most[3]) {
        for (int i = 0; i < 3; ++i)
            least[i] = 1e30f, most[i] = -1e30f;
    }
    static void Take(float least[3], float most[3], const float l[3], const float m[3]) {
        for (int i = 0; i < 3; ++i)
            least[i] = std::min(least[i], l[i]), most[i] = std::max(most[i], m[i]);
    }

    // Where a run of pieces is best cut in two (the boxes' skins weighed with what's in them); false: no cut is any good, by halves then.
    static bool Cut(const Piece* pieces, uint32_t count, const float least[3], const float most[3], int& axis, float& at) {
        constexpr int kBins = 14;
        float best = 1e30f;
        axis = -1;
        for (int a = 0; a < 3; ++a) {
            const float wide = most[a] - least[a];
            if (!(wide > 1e-6f))
                continue;
            struct Bin {
                float least[3], most[3];
                uint32_t count;
            } bin[kBins];
            for (Bin& b : bin)
                Empty(b.least, b.most), b.count = 0;
            const float scale = kBins * 0.9999f / wide;
            for (uint32_t i = 0; i < count; ++i) {
                Bin& b = bin[static_cast<int>((pieces[i].middle[a] - least[a]) * scale)];
                Take(b.least, b.most, pieces[i].least, pieces[i].most);
                ++b.count;
            }
            float right[kBins], l[3], m[3];
            Empty(l, m);
            uint32_t n = 0;
            for (int i = kBins - 1; i > 0; --i) {
                Take(l, m, bin[i].least, bin[i].most);
                n += bin[i].count;
                right[i] = Skin(l, m) * static_cast<float>((n + 3) / 4);
            }
            Empty(l, m);
            n = 0;
            for (int i = 0; i + 1 < kBins; ++i) {
                Take(l, m, bin[i].least, bin[i].most);
                n += bin[i].count;
                const float cost = Skin(l, m) * static_cast<float>((n + 3) / 4) + right[i + 1];
                if (n && n < count && cost < best)
                    best = cost, axis = a, at = least[a] + static_cast<float>(i + 1) / scale;
            }
        }
        return axis >= 0;
    }

    static void Fill(Four& four, const std::vector<Corners>& faces, const Piece* pieces, uint32_t count) {
        for (uint32_t k = 0; k < 4; ++k) {
            // A place not used holds a face so far off that nothing ever comes near it.
            double a[3] = {1e6, 1e6, 1e6}, b[3] = {1.0, 0.0, 0.0}, c[3] = {0.0, 1.0, 0.0};
            four.section[k] = -1;
            if (k < count) {
                const Corners& f = faces[pieces[k].face];
                for (int i = 0; i < 3; ++i)
                    a[i] = f.p[0][i], b[i] = double(f.p[1][i]) - a[i], c[i] = double(f.p[2][i]) - a[i];
                four.section[k] = f.section;
            }
            const double n[3] = {b[1] * c[2] - b[2] * c[1], b[2] * c[0] - b[0] * c[2], b[0] * c[1] - b[1] * c[0]};
            const double length = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]);
            const double bb = b[0] * b[0] + b[1] * b[1] + b[2] * b[2], cc = c[0] * c[0] + c[1] * c[1] + c[2] * c[2];
            const double bc = b[0] * c[0] + b[1] * c[1] + b[2] * c[2], dd = bb + cc - 2.0 * bc;
            for (int i = 0; i < 3; ++i) {
                four.a[i][k] = static_cast<float>(a[i]), four.b[i][k] = static_cast<float>(b[i]), four.c[i][k] = static_cast<float>(c[i]);
                four.n[i][k] = static_cast<float>(n[i] / length);
            }
            four.bb[k] = static_cast<float>(bb), four.bc[k] = static_cast<float>(bc), four.cc[k] = static_cast<float>(cc);
            four.whole[k] = static_cast<float>(1.0 / (length * length));
            four.perB[k] = static_cast<float>(1.0 / bb), four.perC[k] = static_cast<float>(1.0 / cc), four.perD[k] = static_cast<float>(1.0 / dd);
        }
    }

    static bool Make(Space& s, const char* corners, size_t stride, uint32_t cornerCount, const uint32_t* index, uint32_t indexCount, const std::vector<int>& sectionOf) {
        s.nodes_.clear(), s.fours_.clear();
        std::vector<Corners> faces;
        faces.reserve(indexCount / 3);
        for (uint32_t t = 0; t + 2 < indexCount; t += 3) {
            Corners f;
            bool good = true;
            for (int k = 0; k < 3 && good; ++k) {
                good = index[t + k] < cornerCount;
                if (!good)
                    break;
                std::memcpy(f.p[k], corners + size_t(index[t + k]) * stride, sizeof(f.p[k]));
                for (float& v : f.p[k])
                    good = good && std::fabs(v) < 1e4f, v += 0.0f;
            }
            if (!good)
                continue;
            double b[3], c[3], bb = 0.0, cc = 0.0, dd = 0.0;
            for (int i = 0; i < 3; ++i) {
                b[i] = double(f.p[1][i]) - f.p[0][i], c[i] = double(f.p[2][i]) - f.p[0][i];
                bb += b[i] * b[i], cc += c[i] * c[i], dd += (c[i] - b[i]) * (c[i] - b[i]);
            }
            const double n[3] = {b[1] * c[2] - b[2] * c[1], b[2] * c[0] - b[0] * c[2], b[0] * c[1] - b[1] * c[0]};
            const double whole = std::sqrt(n[0] * n[0] + n[1] * n[1] + n[2] * n[2]), longest = std::sqrt(std::max(std::max(bb, cc), dd));
            if (!(whole > 1e-6 * longest) || !(bb > 0.0 && cc > 0.0 && dd > 0.0))
                continue;  // under a thousandth of a millimetre wide: a line, and its neighbours have it for an edge
            f.section = t / 3 < sectionOf.size() ? sectionOf[t / 3] : -1;
            faces.push_back(f);
        }
        Once(faces);
        const uint32_t count = static_cast<uint32_t>(faces.size());
        if (!count)
            return false;
        std::vector<Piece> pieces(count);
        for (uint32_t f = 0; f < count; ++f) {
            Piece& p = pieces[f];
            Empty(p.least, p.most);
            for (int k = 0; k < 3; ++k)
                Take(p.least, p.most, faces[f].p[k], faces[f].p[k]);
            for (int i = 0; i < 3; ++i)
                p.middle[i] = 0.5f * (p.least[i] + p.most[i]);
            p.face = f;
        }
        s.nodes_.reserve(count), s.fours_.reserve(count / 2 + 1);
        struct Todo {
            uint32_t node, first, count;
            int deep;
        };
        std::vector<Todo> todo;
        s.nodes_.emplace_back();
        todo.push_back({0, 0, count, 0});
        while (!todo.empty()) {
            const Todo now = todo.back();
            todo.pop_back();
            Piece* const run = pieces.data() + now.first;
            Node node{};
            float least[3], most[3];
            Empty(node.least, node.most), Empty(least, most);
            for (uint32_t i = 0; i < now.count; ++i)
                Take(node.least, node.most, run[i].least, run[i].most), Take(least, most, run[i].middle, run[i].middle);
            if (now.count <= 4) {
                node.first = static_cast<uint32_t>(s.fours_.size()), node.count = now.count;
                s.fours_.emplace_back();
                Fill(s.fours_.back(), faces, run, now.count);
                s.nodes_[now.node] = node;
                continue;
            }
            int axis = -1;
            float at = 0.0f;
            uint32_t left = 0;
            if (now.deep < 28 && Cut(run, now.count, least, most, axis, at))
                left = static_cast<uint32_t>(std::partition(run, run + now.count, [axis, at](const Piece& p) { return p.middle[axis] < at; }) - run);
            if (!left || left == now.count) {
                // All in one place, or a tree grown too deep for the questions' own lists: by halves.
                axis = 0;
                for (int i = 1; i < 3; ++i)
                    if (most[i] - least[i] > most[axis] - least[axis])
                        axis = i;
                left = now.count / 2;
                std::nth_element(run, run + left, run + now.count, [axis](const Piece& a, const Piece& b) { return a.middle[axis] < b.middle[axis]; });
            }
            node.first = static_cast<uint32_t>(s.nodes_.size()), node.count = 0;
            s.nodes_[now.node] = node;
            s.nodes_.emplace_back(), s.nodes_.emplace_back();
            todo.push_back({node.first, now.first, left, now.deep + 1});
            todo.push_back({node.first + 1, now.first + left, now.count - left, now.deep + 1});
        }
        return true;
    }

    // ---- questions

    static constexpr int kStack = 64;  // 28 cuts and then halves: 28 + 18 deep at the most, one left waiting at each

    static __m128 Load(const P3& p) { return _mm_setr_ps(p.x, p.y, p.z, 0.0f); }
    static __m128 Three(const float* f) {  // the box's three numbers, without the fourth (a count, which read as a number would be a very slow one)
        return _mm_and_ps(_mm_loadu_ps(f), _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0)));
    }
    static float Sum(__m128 v) {
        const __m128 s = _mm_add_ps(v, _mm_movehl_ps(v, v));
        return _mm_cvtss_f32(_mm_add_ss(s, _mm_shuffle_ps(s, s, 1)));
    }
    // The square of the way from p to a box; 0 inside it.
    static float Away2(const Node& n, __m128 p) {
        const __m128 d = _mm_max_ps(_mm_max_ps(_mm_sub_ps(Three(n.least), p), _mm_sub_ps(p, Three(n.most))), _mm_setzero_ps());
        return Sum(_mm_mul_ps(d, d));
    }

    // Where each of the four faces is nearest to p, seen from p, and the square of how far.
    struct Met {
        __m128 x, y, z, away2;
    };
    static void Closest(const Four& f, const P3& p, Met& m) {
        const __m128 zero = _mm_setzero_ps(), one = _mm_set1_ps(1.0f);
        const __m128 px = _mm_sub_ps(_mm_set1_ps(p.x), _mm_loadu_ps(f.a[0])), py = _mm_sub_ps(_mm_set1_ps(p.y), _mm_loadu_ps(f.a[1])),
                     pz = _mm_sub_ps(_mm_set1_ps(p.z), _mm_loadu_ps(f.a[2]));
        const __m128 bx = _mm_loadu_ps(f.b[0]), by = _mm_loadu_ps(f.b[1]), bz = _mm_loadu_ps(f.b[2]);
        const __m128 cx = _mm_loadu_ps(f.c[0]), cy = _mm_loadu_ps(f.c[1]), cz = _mm_loadu_ps(f.c[2]);
        const __m128 bb = _mm_loadu_ps(f.bb), bc = _mm_loadu_ps(f.bc), cc = _mm_loadu_ps(f.cc);
        const __m128 b = Dot4(px, py, pz, bx, by, bz), c = Dot4(px, py, pz, cx, cy, cz);
        // Its edges first: the nearest point of each, and the nearest of the three.
        const __m128 s = _mm_min_ps(_mm_max_ps(_mm_mul_ps(b, _mm_loadu_ps(f.perB)), zero), one);
        __m128 x = _mm_sub_ps(_mm_mul_ps(bx, s), px), y = _mm_sub_ps(_mm_mul_ps(by, s), py), z = _mm_sub_ps(_mm_mul_ps(bz, s), pz);
        __m128 best = Dot4(x, y, z, x, y, z);
        const __m128 t = _mm_min_ps(_mm_max_ps(_mm_mul_ps(c, _mm_loadu_ps(f.perC)), zero), one);
        const __m128 ux = _mm_sub_ps(_mm_mul_ps(cx, t), px), uy = _mm_sub_ps(_mm_mul_ps(cy, t), py), uz = _mm_sub_ps(_mm_mul_ps(cz, t), pz);
        const __m128 u2 = Dot4(ux, uy, uz, ux, uy, uz), nearer = _mm_cmplt_ps(u2, best);
        x = Pick(nearer, ux, x), y = Pick(nearer, uy, y), z = Pick(nearer, uz, z), best = _mm_min_ps(best, u2);
        const __m128 along = _mm_add_ps(_mm_sub_ps(c, b), _mm_sub_ps(bb, bc));  // (p - a - b) . (c - b)
        const __m128 w = _mm_min_ps(_mm_max_ps(_mm_mul_ps(along, _mm_loadu_ps(f.perD)), zero), one), v = _mm_sub_ps(one, w);
        const __m128 wx = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bx, v), _mm_mul_ps(cx, w)), px), wy = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(by, v), _mm_mul_ps(cy, w)), py),
                     wz = _mm_sub_ps(_mm_add_ps(_mm_mul_ps(bz, v), _mm_mul_ps(cz, w)), pz);
        const __m128 w2 = Dot4(wx, wy, wz, wx, wy, wz), third = _mm_cmplt_ps(w2, best);
        x = Pick(third, wx, x), y = Pick(third, wy, y), z = Pick(third, wz, z), best = _mm_min_ps(best, w2);
        // Over the face itself: straight down onto it.
        const __m128 whole = _mm_loadu_ps(f.whole);
        const __m128 k = _mm_mul_ps(_mm_sub_ps(_mm_mul_ps(cc, b), _mm_mul_ps(bc, c)), whole), l = _mm_mul_ps(_mm_sub_ps(_mm_mul_ps(bb, c), _mm_mul_ps(bc, b)), whole);
        const __m128 over = _mm_and_ps(_mm_and_ps(_mm_cmpge_ps(k, zero), _mm_cmpge_ps(l, zero)), _mm_cmple_ps(_mm_add_ps(k, l), one));
        const __m128 nx = _mm_loadu_ps(f.n[0]), ny = _mm_loadu_ps(f.n[1]), nz = _mm_loadu_ps(f.n[2]);
        const __m128 h = _mm_sub_ps(zero, Dot4(px, py, pz, nx, ny, nz));
        m.x = Pick(over, _mm_mul_ps(nx, h), x), m.y = Pick(over, _mm_mul_ps(ny, h), y), m.z = Pick(over, _mm_mul_ps(nz, h), z);
        m.away2 = Pick(over, _mm_mul_ps(h, h), best);
    }

    static int Lanes(const Node& n) { return (1 << n.count) - 1; }

    static bool Near(const Space& s, const P3& at, float most, Hit& hit) {
        if (s.nodes_.empty() || !Sound(at) || !(most > 0.0f))
            return false;
        const __m128 p = Load(at);
        struct Wait {
            uint32_t node;
            float away2;
        } wait[kStack];
        int waiting = 0;
        float best = most * most;
        const Four* found = nullptr;
        int lane = 0;
        P3 to(0.0f, 0.0f, 0.0f);
        wait[waiting++] = {0, Away2(s.nodes_[0], p)};
        while (waiting) {
            const Wait now = wait[--waiting];
            if (now.away2 > best)
                continue;
            const Node& n = s.nodes_[now.node];
            if (n.count) {
                Met m;
                const Four& f = s.fours_[n.first];
                Closest(f, at, m);
                int mask = _mm_movemask_ps(_mm_cmple_ps(m.away2, _mm_set1_ps(best))) & Lanes(n);
                if (!mask)
                    continue;
                float away2[4], x[4], y[4], z[4];
                _mm_storeu_ps(away2, m.away2), _mm_storeu_ps(x, m.x), _mm_storeu_ps(y, m.y), _mm_storeu_ps(z, m.z);
                for (int k = 0; k < 4; ++k)
                    if (((mask >> k) & 1) && (away2[k] < best || (!found && away2[k] <= best)))
                        best = away2[k], found = &f, lane = k, to = P3(x[k], y[k], z[k]);
                continue;
            }
            const float one = Away2(s.nodes_[n.first], p), two = Away2(s.nodes_[n.first + 1], p);
            const bool swap = one < two;  // the nearer one on top
            if ((swap ? two : one) <= best)
                wait[waiting++] = {n.first + (swap ? 1u : 0u), swap ? two : one};
            if ((swap ? one : two) <= best)
                wait[waiting++] = {n.first + (swap ? 0u : 1u), swap ? one : two};
        }
        if (!found)
            return false;
        P3 normal(found->n[0][lane], found->n[1][lane], found->n[2][lane]);
        if (Dot(normal, to) > 0.0f)
            normal = normal * -1.0f;
        hit.away = std::sqrt(best), hit.at = (at + to).Plain(), hit.normal = normal.Plain(), hit.section = found->section[lane];
        return true;
    }

    // One over a direction's number, never without end: a way along an axis would make 0 times that otherwise, which is no number.
    static float Over(float v) { return 1.0f / (std::fabs(v) < 1e-9f ? (v < 0.0f ? -1e-9f : 1e-9f) : v); }

    // Where a way comes into a box made thicker by `more` on every side; false: not at all, or not before `most`.
    static bool Enters(const Node& n, __m128 p, __m128 over, __m128 more, float most, float& in) {
        const __m128 one = _mm_mul_ps(_mm_sub_ps(_mm_sub_ps(Three(n.least), more), p), over), two = _mm_mul_ps(_mm_sub_ps(_mm_add_ps(Three(n.most), more), p), over);
        float a[4], b[4];
        _mm_storeu_ps(a, _mm_min_ps(one, two)), _mm_storeu_ps(b, _mm_max_ps(one, two));
        in = std::max(std::max(a[0], a[1]), std::max(a[2], 0.0f));
        return in <= std::min(std::min(b[0], b[1]), std::min(b[2], most));
    }

    static bool Ray(const Space& s, const P3& from, const P3& way, float most, Hit* hit, float& away) {
        if (s.nodes_.empty() || !Sound(from) || !(most > 0.0f))
            return false;
        const __m128 p = Load(from), over = _mm_setr_ps(Over(way.x), Over(way.y), Over(way.z), 0.0f), none = _mm_setzero_ps();
        const __m128 dx = _mm_set1_ps(way.x), dy = _mm_set1_ps(way.y), dz = _mm_set1_ps(way.z);
        const __m128 ox = _mm_set1_ps(from.x), oy = _mm_set1_ps(from.y), oz = _mm_set1_ps(from.z);
        const __m128 edge = _mm_set1_ps(-1e-5f), beyond = _mm_set1_ps(1.0f + 1e-5f);  // a hair past the edge still counts: no way slips between two faces
        struct Wait {
            uint32_t node;
            float in;
        } wait[kStack];
        int waiting = 0;
        float best = most, in = 0.0f;
        const Four* found = nullptr;
        int lane = 0;
        if (!Enters(s.nodes_[0], p, over, none, best, in))
            return false;
        wait[waiting++] = {0, in};
        while (waiting) {
            const Wait now = wait[--waiting];
            if (now.in > best)
                continue;
            const Node& n = s.nodes_[now.node];
            if (n.count) {
                const Four& f = s.fours_[n.first];
                const __m128 bx = _mm_loadu_ps(f.b[0]), by = _mm_loadu_ps(f.b[1]), bz = _mm_loadu_ps(f.b[2]);
                const __m128 cx = _mm_loadu_ps(f.c[0]), cy = _mm_loadu_ps(f.c[1]), cz = _mm_loadu_ps(f.c[2]);
                const __m128 qx = _mm_sub_ps(_mm_mul_ps(dy, cz), _mm_mul_ps(dz, cy)), qy = _mm_sub_ps(_mm_mul_ps(dz, cx), _mm_mul_ps(dx, cz)),
                             qz = _mm_sub_ps(_mm_mul_ps(dx, cy), _mm_mul_ps(dy, cx));
                const __m128 det = Dot4(bx, by, bz, qx, qy, qz);
                const __m128 per = _mm_div_ps(_mm_set1_ps(1.0f), Pick(_mm_cmpeq_ps(det, _mm_setzero_ps()), _mm_set1_ps(1e-30f), det));
                const __m128 tx = _mm_sub_ps(ox, _mm_loadu_ps(f.a[0])), ty = _mm_sub_ps(oy, _mm_loadu_ps(f.a[1])), tz = _mm_sub_ps(oz, _mm_loadu_ps(f.a[2]));
                const __m128 u = _mm_mul_ps(Dot4(tx, ty, tz, qx, qy, qz), per);
                const __m128 rx = _mm_sub_ps(_mm_mul_ps(ty, bz), _mm_mul_ps(tz, by)), ry = _mm_sub_ps(_mm_mul_ps(tz, bx), _mm_mul_ps(tx, bz)),
                             rz = _mm_sub_ps(_mm_mul_ps(tx, by), _mm_mul_ps(ty, bx));
                const __m128 v = _mm_mul_ps(Dot4(dx, dy, dz, rx, ry, rz), per), t = _mm_mul_ps(Dot4(cx, cy, cz, rx, ry, rz), per);
                const __m128 good = _mm_and_ps(_mm_and_ps(_mm_and_ps(_mm_cmpge_ps(u, edge), _mm_cmpge_ps(v, edge)), _mm_cmple_ps(_mm_add_ps(u, v), beyond)),
                                               _mm_and_ps(_mm_cmpge_ps(t, _mm_setzero_ps()), _mm_cmple_ps(t, _mm_set1_ps(best))));
                const int mask = _mm_movemask_ps(good) & Lanes(n);
                if (!mask)
                    continue;
                float at[4];
                _mm_storeu_ps(at, t);
                for (int k = 0; k < 4; ++k)
                    if (((mask >> k) & 1) && at[k] <= best)
                        best = at[k], found = &f, lane = k;
                continue;
            }
            float one = 0.0f, two = 0.0f;
            const bool first = Enters(s.nodes_[n.first], p, over, none, best, one), second = Enters(s.nodes_[n.first + 1], p, over, none, best, two);
            if (first && second) {
                const bool swap = one < two;
                wait[waiting++] = {n.first + (swap ? 1u : 0u), swap ? two : one};
                wait[waiting++] = {n.first + (swap ? 0u : 1u), swap ? one : two};
            } else if (first || second) {
                wait[waiting++] = {n.first + (first ? 0u : 1u), first ? one : two};
            }
        }
        if (!found)
            return false;
        away = best;
        if (hit) {
            P3 normal(found->n[0][lane], found->n[1][lane], found->n[2][lane]);
            if (Dot(normal, way) > 0.0f)
                normal = normal * -1.0f;
            hit->away = best, hit->at = (from + way * best).Plain(), hit->normal = normal.Plain(), hit->section = found->section[lane];
        }
        return true;
    }

    // ---- a ball

    // How far a ball of that size goes from p along `way` (a unit) before it touches a face, `most` at the most. A face's distance from something that moves
    // straight on falls and then rises, never the other way: so going on by the distance left over how fast it falls never comes too far, and is there after
    // a few times. What it touches already and moves away from, or along, doesn't stop it.
    static float Sweep(const Space& s, const P3& at, const P3& way, float most, float size) {
        const __m128 p = Load(at), over = _mm_setr_ps(Over(way.x), Over(way.y), Over(way.z), 0.0f), more = _mm_setr_ps(size, size, size, 0.0f);
        struct Wait {
            uint32_t node;
            float in;
        } wait[kStack];
        int waiting = 0;
        float best = most, in = 0.0f;
        if (!Enters(s.nodes_[0], p, over, more, best, in))
            return best;
        wait[waiting++] = {0, in};
        while (waiting) {
            const Wait now = wait[--waiting];
            if (now.in > best)
                continue;
            const Node& n = s.nodes_[now.node];
            if (n.count) {
                const Four& f = s.fours_[n.first];
                Met m;
                Closest(f, at + way * now.in, m);
                float away2[4], x[4], y[4], z[4];
                _mm_storeu_ps(away2, m.away2), _mm_storeu_ps(x, m.x), _mm_storeu_ps(y, m.y), _mm_storeu_ps(z, m.z);
                for (int k = 0; k < static_cast<int>(n.count); ++k) {
                    float t = now.in, away = std::sqrt(away2[k]), toward = x[k] * way.x + y[k] * way.y + z[k] * way.z, touched = -1.0f;
                    for (int turn = 0; turn < 20; ++turn) {
                        if (toward <= 1e-6f * away)
                            break;  // away from it, or along it
                        float left = away - size;
                        if (left <= kStill && touched < 0.0f)
                            touched = t;
                        if (touched >= 0.0f)
                            left += kGraze;  // it touches there; is that all, though, or would it go in?
                        if (left <= kStill || turn == 19) {
                            best = std::min(best, touched < 0.0f ? t : touched);
                            break;
                        }
                        t += left * away / toward;
                        if (t >= best)
                            break;
                        Closest(f, at + way * t, m);
                        float a[4], u[4], v[4], w[4];
                        _mm_storeu_ps(a, m.away2), _mm_storeu_ps(u, m.x), _mm_storeu_ps(v, m.y), _mm_storeu_ps(w, m.z);
                        away = std::sqrt(a[k]), toward = u[k] * way.x + v[k] * way.y + w[k] * way.z;
                    }
                }
                continue;
            }
            float one = 0.0f, two = 0.0f;
            const bool first = Enters(s.nodes_[n.first], p, over, more, best, one), second = Enters(s.nodes_[n.first + 1], p, over, more, best, two);
            if (first && second) {
                const bool swap = one < two;
                wait[waiting++] = {n.first + (swap ? 1u : 0u), swap ? two : one};
                wait[waiting++] = {n.first + (swap ? 0u : 1u), swap ? one : two};
            } else if (first || second) {
                wait[waiting++] = {n.first + (first ? 0u : 1u), first ? one : two};
            }
        }
        return best;
    }

    // The faces near a place, all seen from it: how far, the nearest point, a corner and the two edges from it.
    struct List {
        int count;
        float away[kMostNear + 4];
        float q[3][kMostNear + 4], a[3][kMostNear + 4], b[3][kMostNear + 4], c[3][kMostNear + 4];
    };
    // False: more than there's room for.
    static bool Gather(const Space& s, const P3& at, float reach, List& list) {
        list.count = 0;
        const __m128 p = Load(at), reach2 = _mm_set1_ps(reach * reach);
        uint32_t wait[kStack];
        int waiting = 0;
        if (Away2(s.nodes_[0], p) > reach * reach)
            return true;
        wait[waiting++] = 0;
        while (waiting) {
            const Node& n = s.nodes_[wait[--waiting]];
            if (n.count) {
                const Four& f = s.fours_[n.first];
                Met m;
                Closest(f, at, m);
                const int mask = _mm_movemask_ps(_mm_cmple_ps(m.away2, reach2)) & Lanes(n);
                if (!mask)
                    continue;
                if (list.count + 4 > kMostNear)
                    return false;
                float away2[4], q[3][4];
                _mm_storeu_ps(away2, m.away2), _mm_storeu_ps(q[0], m.x), _mm_storeu_ps(q[1], m.y), _mm_storeu_ps(q[2], m.z);
                const float o[3] = {at.x, at.y, at.z};
                for (int k = 0; k < 4; ++k)
                    if ((mask >> k) & 1) {
                        const int i = list.count++;
                        list.away[i] = std::sqrt(away2[k]);
                        for (int e = 0; e < 3; ++e)
                            list.q[e][i] = q[e][k], list.a[e][i] = f.a[e][k] - o[e], list.b[e][i] = f.b[e][k], list.c[e][i] = f.c[e][k];
                        if (list.away[i] < 1e-6f) {
                            // Its middle in the very face: no way from there to it. Out by the face's front.
                            for (int e = 0; e < 3; ++e)
                                list.q[e][i] = -1e-6f * f.n[e][k];
                            list.away[i] = 1e-6f;
                        }
                    }
                continue;
            }
            if (Away2(s.nodes_[n.first], p) <= reach * reach)
                wait[waiting++] = n.first;
            if (Away2(s.nodes_[n.first + 1], p) <= reach * reach)
                wait[waiting++] = n.first + 1;
        }
        return true;
    }

    // The planes that keep a ball of that size off the faces listed. reach: how far they are good for; less than it was if there are more than there's room
    // for. The list's distances are used up. The nearest face's distance, or reach + size.
    static float Lay(List& list, float size, float& reach, Plane* planes, int& count) {
        count = 0;
        if (!list.count)
            return reach + size;
        const __m128 none = _mm_set1_ps(1e30f), zero = _mm_setzero_ps();
        for (int i = list.count; i & 3; ++i) {  // the last four filled up
            list.away[i] = 1e30f;
            for (int e = 0; e < 3; ++e)
                list.q[e][i] = list.a[e][i] = list.b[e][i] = list.c[e][i] = 0.0f;
        }
        int pick = 0;
        for (int i = 1; i < list.count; ++i)
            if (list.away[i] < list.away[pick])
                pick = i;
        const float least = list.away[pick];
        for (;;) {
            const float away = list.away[pick];
            D3 n = {-double(list.q[0][pick]), -double(list.q[1][pick]), -double(list.q[2][pick])};
            n = n * (1.0 / std::sqrt(Dot(n, n)));
            planes[count++] = {n, double(size) - double(away) - 1e-7};
            list.away[pick] = 1e30f;
            const __m128 nx = _mm_set1_ps(float(n.x)), ny = _mm_set1_ps(float(n.y)), nz = _mm_set1_ps(float(n.z)), level = _mm_set1_ps(kFlat - away);
            __m128 lowest = none;
            for (int i = 0; i < list.count; i += 4) {
                const __m128 a = Dot4(nx, ny, nz, _mm_loadu_ps(list.a[0] + i), _mm_loadu_ps(list.a[1] + i), _mm_loadu_ps(list.a[2] + i));
                const __m128 b = Dot4(nx, ny, nz, _mm_loadu_ps(list.b[0] + i), _mm_loadu_ps(list.b[1] + i), _mm_loadu_ps(list.b[2] + i));
                const __m128 c = Dot4(nx, ny, nz, _mm_loadu_ps(list.c[0] + i), _mm_loadu_ps(list.c[1] + i), _mm_loadu_ps(list.c[2] + i));
                const __m128 top = _mm_add_ps(a, _mm_max_ps(_mm_max_ps(b, c), zero));
                const __m128 left = _mm_max_ps(_mm_loadu_ps(list.away + i), _mm_and_ps(_mm_cmple_ps(top, level), none));
                _mm_storeu_ps(list.away + i, left);
                lowest = _mm_min_ps(lowest, left);
            }
            lowest = _mm_min_ps(lowest, _mm_movehl_ps(lowest, lowest));
            const float next = std::min(_mm_cvtss_f32(lowest), _mm_cvtss_f32(_mm_shuffle_ps(lowest, lowest, 1)));
            if (next > 1e29f)
                return least;
            if (count == kMostPlanes) {
                reach = std::min(reach, std::max(next - size, 0.0f));
                return least;
            }
            for (pick = 0; list.away[pick] != next;)
                ++pick;
        }
    }

    // One step of a ball at p, wanted at p + v. size: how far its middle keeps from every face; where it is nearer than that already it is let out, not further
    // in. reach: no longer a step (made shorter where the faces are crowded). d: the step. False: nothing to be done from here.
    static bool Step(const Space& s, const P3& p, const P3& v, float size, float& reach, P3& d, bool& held) {
        List list;
        while (!Gather(s, p, size + reach, list)) {
            reach *= 0.5f;
            if (reach < 1e-4f)
                return false;
        }
        Plane planes[kMostPlanes];
        int count = 0;
        Lay(list, size, reach, planes, count);
        const D3 want = {v.x, v.y, v.z};
        D3 x;
        if (!Nearest(planes, count, want, x)) {
            // Between two faces with no room for all of its size: no deeper into any of them, then.
            for (int i = 0; i < count; ++i)
                planes[i].c = std::min(planes[i].c, -1e-7);
            if (!Nearest(planes, count, want, x))
                return false;
        }
        // The rounding may have left it a hair under a plane: back along its way till it isn't.
        double part = 1.0;
        for (int i = 0; i < count; ++i) {
            const double there = Dot(planes[i].n, x);
            if (there < planes[i].c - 1e-7 && there < 0.0)
                part = std::min(part, std::max(0.0, std::min(planes[i].c, 0.0) / there));
        }
        const double length = std::sqrt(Dot(x, x)) * part;
        if (length > reach)
            part *= reach / length;
        x = x * part;
        held = false;
        for (int i = 0; i < count && !held; ++i)
            held = Dot(planes[i].n, x) < planes[i].c + 1e-6;
        d = P3(float(x.x), float(x.y), float(x.z));
        return true;
    }

    // A ball drawn from p to `to`: straight on through free air, and over what it touches by the way that takes it nearest, till nothing takes it nearer or
    // the way is `most` long. No face comes nearer than r on all of it, but for those that are nearer to begin with, and they come no nearer.
    static P3 Draw(const Space& s, P3 p, const P3& to, float r, float most, int steps, Trail* trail) {
        const float size = r + kSkin, longest = std::max(0.06f, r);
        float reach = Between(0.3f * r, 0.006f, 0.03f);
        bool touching = false;
        for (int k = 0; k < steps && most > kStill; ++k) {
            const P3 v = to - p;
            const float left = Length(v);
            if (left <= kStill)
                break;
            if (!touching) {
                touching = true;
                const float want = std::min(left, most), gone = Sweep(s, p, v * (1.0f / left), want, size);
                if (gone > kStill) {
                    p = gone >= left ? to : p + v * (gone / left);
                    most -= gone;
                    if (trail)
                        trail->Add(p, gone, true);
                }
                if (gone >= want)
                    break;
                continue;
            }
            P3 d(0.0f, 0.0f, 0.0f);
            bool held = false;
            if (!Step(s, p, v, size, reach, d, held))
                break;
            float gone = Length(d);
            if (gone <= kStill)
                break;
            const bool cut = gone > 0.98f * reach;
            if (gone > most)
                d = d * (most / gone), gone = most;
            const P3 rest = v - d;
            p = Dot(rest, rest) <= kStill * kStill ? to : p + d;
            most -= gone;
            if (trail)
                trail->Add(p, gone, false);
            touching = held;
            reach = cut ? std::min(2.0f * reach, longest) : Between(1.5f * gone, 0.004f, longest);
        }
        return p;
    }

    // How far the nearest face is; `most` if none is nearer.
    static float Room(const Space& s, const P3& p, float most) {
        Hit hit;
        return Near(s, p, most, hit) ? hit.away : most;
    }

    // Straight out from between the faces a ball at p is in, each to its own side, as long as there's room for that: true, and p where no face is nearer than r.
    static bool Push(const Space& s, P3& p, float r) {
        P3 at = p;
        for (int k = 0; k < 12; ++k) {
            if (Room(s, at, r) >= r)
                return p = at, true;
            float reach = std::max(0.02f, 0.5f * r);
            List list;
            while (!Gather(s, at, r + kSkin + reach, list)) {
                reach *= 0.5f;
                if (reach < 1e-3f)
                    return false;
            }
            Plane planes[kMostPlanes];
            int count = 0;
            Lay(list, r + kSkin, reach, planes, count);
            D3 x;
            if (reach < 1e-4f || !Nearest(planes, count, {0.0, 0.0, 0.0}, x))
                return false;
            const double length = std::sqrt(Dot(x, x));
            if (length > reach)
                x = x * (reach / length);
            at = at + P3(float(x.x), float(x.y), float(x.z));
        }
        return Room(s, at, r) >= r ? (p = at, true) : false;
    }

    // The nearest free place to p for a ball: by Push; or the nearest one looked for all round, first of all where no face lies between.
    static bool Free(const Space& s, P3& p, float r) {
        if (Push(s, p, r))
            return true;
        static const float kShell[] = {0.01f, 0.02f, 0.03f, 0.045f, 0.06f, 0.08f, 0.10f, 0.13f, 0.16f, 0.20f, 0.25f, 0.30f, 0.36f, 0.43f, 0.51f, 0.60f};
        constexpr int kRound = 60;
        for (int hidden = 0; hidden < 2; ++hidden)
            for (const float out : kShell) {
                P3 best(0.0f, 0.0f, 0.0f);
                float least = 1e30f;
                for (int k = 0; k < kRound; ++k) {
                    // Evenly round a ball: each one a little further down and a golden part of a turn on.
                    const float y = 1.0f - (2.0f * k + 1.0f) / kRound, flat = std::sqrt(1.0f - y * y), turn = 2.3999632f * k;
                    const P3 way(flat * std::cos(turn), y, flat * std::sin(turn));
                    const P3 there = p + way * out;
                    float met = 0.0f;
                    if (Room(s, there, r + kSkin) < r + kSkin || (!hidden && Ray(s, p, way, out, nullptr, met)))
                        continue;
                    const P3 back = Draw(s, there, p, r, out, 6, nullptr);
                    const float left = Length(back - p);
                    if (left < least)
                        least = left, best = back;
                }
                if (least < 1e29f)
                    return p = best, true;
            }
        return false;
    }

    // begun: where it really began, a free place.
    static P3 Slide(const Space& s, P3 p, const P3& to, float radius, P3& begun, Trail* trail) {
        begun = to;
        if (s.nodes_.empty() || !Sound(p) || !Sound(to) || !(radius > 0.0f))
            return to;
        float r = std::min(radius, kLargest);
        const float room = Room(s, p, r + kSkin);
        if (room < r - 2e-4f && !Free(s, p, r))
            r = std::max(room - kSkin, 1e-3f);  // nowhere for all of it: what fits here, and no deeper in
        begun = p;
        return Draw(s, p, to, r, Length(to - p), kMostSteps, trail);
    }

    // What of a hand's move `m` leads it back out of what holds its ball: that much of it only makes the hand less deep, the ball has nothing to do for it. The
    // hand lies `deep` beyond the ball (from hand to ball).
    static P3 Eased(const Space& s, const P3& p, const P3& deep, P3 m, float r) {
        if (Dot(m, deep) <= 0.0f || Dot(deep, deep) < 1e-10f)
            return m;
        List list;
        float reach = 1e-3f;
        if (!Gather(s, p, r + kSkin + 2e-4f, list) || !list.count)
            return m;
        Plane planes[kMostPlanes];
        int count = 0;
        Lay(list, r + kSkin, reach, planes, count);
        count = std::min(count, 8);
        P3 n[8];
        float press[8] = {}, used[8] = {};
        for (int i = 0; i < count; ++i)
            n[i] = P3(float(planes[i].n.x), float(planes[i].n.y), float(planes[i].n.z));
        // How hard each holds it: the way from the hand to the ball made of the faces' own directions.
        P3 rest = deep;
        for (int turn = 0; turn < 10; ++turn)
            for (int i = 0; i < count; ++i) {
                const float was = press[i];
                press[i] = std::max(0.0f, was + Dot(rest, n[i]));
                rest = rest - n[i] * (press[i] - was);
            }
        for (int turn = 0; turn < 4; ++turn)
            for (int i = 0; i < count; ++i) {
                const float was = used[i];
                used[i] = Between(was + Dot(m, n[i]), 0.0f, press[i]);
                m = m - n[i] * (used[i] - was);
            }
        return m;
    }

    // Nothing in a ball's way straight from one place to another. share: of the skin. Half of it where a crumb is laid, less where one is gone back to: what was
    // seen by a hair then must be seen now.
    static constexpr float kLaid = 0.5f, kAgain = 0.2f;
    static bool Clear(const Space& s, const P3& from, const P3& to, float r, float share) {
        const P3 way = to - from;
        const float length = Length(way);
        return length <= kStill || Sweep(s, from, way * (1.0f / length), length, r + share * kSkin) >= length;
    }

    // ---- the way a ball is on: back over its crumbs from `back` down to `goal` (-1: not that), then by its corners, straight from each to the next. It is kept
    // from picture to picture: reckoned anew from a little further on, at the top of a ridge, it might lead down the wrong side again.

    static bool Going(const Ball& ball) { return ball.back >= 0 || ball.step < ball.corners; }
    static P3 Next(const Ball& ball) { return P3(ball.back >= 0 ? ball.crumb[ball.back] : ball.corner[ball.step]); }
    static P3 Out(const Ball& ball) { return P3(ball.corners ? ball.corner[ball.corners - 1] : ball.crumb[ball.goal]); }  // where it ends
    // The place after the next one. False: there's none.
    static bool After(const Ball& ball, P3& place) {
        const int step = ball.back >= 0 ? 0 : ball.step + 1;
        if (ball.back > ball.goal)
            return place = P3(ball.crumb[ball.back - 1]), true;
        return step < ball.corners ? (place = P3(ball.corner[step]), true) : false;
    }
    // Past the next one. (The last crumb kept is always one that can be seen from where the ball is: what came after it is gone back.)
    static void Passed(Ball& ball) {
        if (ball.back < 0)
            ++ball.step;
        else if (ball.back > ball.goal)
            ball.crumbs = ball.back--;
        else
            ball.back = -1;
    }
    static void Keep(Ball& ball, int back, int goal, const Trail* first, const Trail* then) {
        ball.back = back, ball.goal = goal, ball.corners = ball.step = 0;
        for (const Trail* t : {first, then})
            for (int k = 0; t && k < t->count && ball.corners < Ball::kCorners; ++k)
                ball.corner[ball.corners++] = t->at[k].Plain();
    }
    // What is left of it into `trail`; surely free as far as `most`, which is all it goes in this picture. each: every piece of it ends at the next of its
    // places. False: it can't get on by it.
    static bool Rest(const Space& s, Ball& ball, const P3& p, float r, float most, Trail& trail, bool& each) {
        trail = Trail{};
        for (P3 after; After(ball, after) && (Length(Next(ball) - p) < 1e-3f || Clear(s, p, after, r, kAgain));)
            Passed(ball);
        each = Clear(s, p, Next(ball), r, kAgain);
        if (!each) {  // not quite free: along what it grazes, then
            const P3 end = Draw(s, p, Next(ball), r, 1e3f, 8, &trail);
            return trail.length > 2.0f * kStill && Length(Next(ball) - end) < 1e-3f;
        }
        P3 at = p;
        for (int back = ball.back, step = ball.step; back >= 0 || step < ball.corners;) {
            const P3 to(back >= 0 ? ball.crumb[back] : ball.corner[step]);
            if (trail.count && trail.length < most && !Clear(s, at, to, r, kAgain))
                break;
            trail.Add(to, Length(to - at), true);
            at = to;
            if (back < 0)
                ++step;
            else
                back = back > ball.goal ? back - 1 : -1;
        }
        return trail.length > 2.0f * kStill;
    }

    // Held well away from the hand, with nothing nearer to be had from there. Two things may be (a few looks in each picture, true once one is found):
    //   The hand came back out of the steel, and its ball had slid off to somewhere it can't come straight back from: back by the way it came, then.
    //   The hand has gone on behind a pipe or a box, and its ball hangs at the near side: over it, off to one side and to the hand from there. Only if that is
    //   hardly longer than straight through: a hand pushed square at a plate stays before it, however hard, and doesn't slip round its edge.
    static bool Look(const Space& s, Ball& ball, const P3& p, const P3& hand, float r, float still) {
        constexpr float kLonger = 1.4f, kLag = 0.12f;
        constexpr int kEach = 3, kOuts = 4, kAll = 26 * kOuts, kSteps = 36;  // (kSteps: what all looks of a picture may take together, more or less)
        static const float kOut[kOuts] = {0.05f, 0.08f, 0.14f, 0.25f};
        if (still < 0.02f)
            return ball.ways = 0, false;
        // While hand and ball are still all of them once, for about a second, and that's all: the same questions have the same answers. And no more than so many
        // ways for one place of the hand, whatever they led to: a ball never goes to and fro before a still hand.
        if (ball.ways && Length(hand - P3(ball.asked)) > 0.01f)
            ball.ways = 0;
        if (!ball.same)
            ball.done = 0;
        if ((ball.done >= kAll && ball.same > std::max(15, ball.crumbs)) || ball.same > 80 || ball.ways >= 4)
            return false;
        const float lack = Length(hand - p);
        const unsigned tried = ball.looked++;
        int steps = 0;
        // Worth going where it is `left` from the hand: half as far off; or it makes up for 12 cm of what it lags behind. (How deep the hand is can't be made
        // up for: as deep as that, the way to the side of what it is deep in is all there is to gain.)
        const auto worth = [still](float left) { return left < 0.5f * still || still * still - left * left > kLag * kLag; };
        if (const int last = ball.crumbs - 1; last >= 0) {
            const int k = last - int(tried % unsigned(ball.crumbs));
            float back = Length(p - P3(ball.crumb[last]));
            for (int i = last; i > k; --i)
                back += Length(P3(ball.crumb[i]) - P3(ball.crumb[i - 1]));
            Trail on;
            const float left = Length(hand - Draw(s, P3(ball.crumb[k]), hand, r, 1e3f, 14, &on));
            steps += on.count;
            if (worth(left) && (left < 0.01f || back + on.length < kLonger * lack)) {  // (a hand that is free is gone to by any way there is)
                Keep(ball, last, k, nullptr, &on);
                return ball.asked = hand.Plain(), ++ball.ways, true;
            }
        }
        if (still < 0.08f)
            return ball.done = kAll, false;
        float least = kLonger * lack;
        const auto by = [&](P3 way, float out) {
            way = way * (out / Length(way));
            Trail off, on;
            const P3 turn = Draw(s, p, p + way, r, 1.2f * out, 6, &off);
            steps += off.count;
            if (Dot(turn - p, way) < 0.6f * out * out)
                return;  // (something is there)
            const float left = Length(hand - Draw(s, turn, hand, r, 2.0f * lack, 14, &on));
            steps += on.count;
            if (worth(left) && off.length + on.length < least)
                least = off.length + on.length, Keep(ball, -1, -1, &off, &on);
        };
        // The likely ones first and often: away from each thing that holds it, and from all of them.
        List list;
        float reach = 1e-3f;
        if (Gather(s, p, r + kSkin + 2e-4f, list) && list.count) {
            Plane planes[kMostPlanes];
            int count = 0;
            Lay(list, r + kSkin, reach, planes, count);
            P3 way[5], all(0.0f, 0.0f, 0.0f);
            int ways = 1;
            for (int i = 0; i < count; ++i) {
                const P3 n(float(planes[i].n.x), float(planes[i].n.y), float(planes[i].n.z));
                all = all + n;
                if (ways < 5)
                    way[ways++] = n;
            }
            way[0] = all;
            for (unsigned j = 0; j < 2; ++j)
                if (const P3& w = way[(2 * tried + j) % ways]; Length(w) > 0.1f)
                    by(w, kOut[(2 * tried + j) / ways % 3]);
        }
        for (int j = 0; j < kEach && (!j || steps < kSteps); ++j, ++ball.done, ball.tried = (ball.tried + 1) % kAll) {
            const int k = ball.tried, cell = (k % 26 + 14) % 27;  // the 26 ways out of a cube's middle; never 13, the middle itself
            by(P3(float(cell % 3 - 1), float(cell / 3 % 3 - 1), float(cell / 9 - 1)), kOut[k / 26]);
        }
        return least < kLonger * lack ? (ball.asked = hand.Plain(), ++ball.ways, true) : false;
    }

    // The ball went straight from `start` to `at`: its way kept in mind, no longer than it need be.
    static void Mind(const Space& s, Ball& ball, const P3& start, const P3& at, float r) {
        if (!ball.crumbs)
            ball.crumb[ball.crumbs++] = start.Plain();
        const int look = ball.crumbs > 1 ? (ball.look = (ball.look + 1) % (ball.crumbs - 1)) : 0;
        if (ball.crumbs > 1 && Clear(s, P3(ball.crumb[look]), at, r, kLaid)) {
            ball.crumbs = look + 1;  // seen from there: what lay between was a detour
        } else if (!Clear(s, P3(ball.crumb[ball.crumbs - 1]), at, r, kLaid)) {
            if (ball.crumbs == Ball::kCrumbs) {
                // No room for more: without one whose neighbours see each other; else without the oldest.
                int out = 1;
                while (out < Ball::kCrumbs - 1 && !Clear(s, P3(ball.crumb[out - 1]), P3(ball.crumb[out + 1]), r, kLaid))
                    ++out;
                for (int k = out < Ball::kCrumbs - 1 ? out + 1 : 1; k < Ball::kCrumbs; ++k)
                    ball.crumb[k - 1] = ball.crumb[k];
                --ball.crumbs;
            }
            ball.crumb[ball.crumbs++] = start.Plain();
        }
    }

    // hand: where it is; and then where it is taken to be.
    static P3 Follow(const Space& s, Ball& ball, P3& hand, float r, float seconds) {
        const P3 start(ball.at), was(ball.hand);
        P3 p = start;
        // A real hand is never quite still, and a ball held off by the steel would creep along under its trembling: so held off a hand has a little play, and
        // what it moves within that is nothing. (In free air there's none: the ball is the hand.)
        const float play = std::min(0.2f * Length(was - start), 0.0008f), drawn = Length(hand - was);
        hand = drawn <= play ? was : hand - (hand - was) * (play / drawn);
        // Its size: what fits, growing as there's more room, and pushed out by that much.
        const float room = Room(s, p, r + kSkin);
        if (room < r) {
            const float want = std::min(r, std::max(room, 0.004f) + 0.6f * seconds);
            P3 out = p;
            if (Push(s, out, want) && Length(out - p) < 3.0f * (want - room) + 0.002f)
                p = out, r = want;
            else
                r = std::max(room - kSkin, 0.002f);
        }
        ball.radius = r;
        // Along with the hand (unless it has found a way of its own to go).
        const P3 move = hand - was;
        const float moved = Length(move);
        ball.same = moved > kStill ? 0 : ball.same + 1;
        if (moved > kStill && !ball.own) {
            const P3 m = Eased(s, p, p - was, move, r);
            const float length = Length(m);
            if (length > kStill) {
                Trail along;
                const P3 end = Draw(s, p, p + m, r, 1.5f * length + 0.005f, 10, &along);
                for (int k = 0; k < along.count; ++k)
                    Mind(s, ball, p, along.at[k], r), p = along.at[k];
                p = end;
            }
        }
        // What it lacks to the hand.
        const float lack = Length(hand - p);
        if (lack <= 2.0f * kStill) {
            ball.back = -1, ball.corners = ball.step = ball.ways = 0, ball.own = false;
            return hand;
        }
        Trail trail, rest;
        const P3 end = Draw(s, p, hand, r, 2.0f * lack + 0.05f, 12, &trail);
        const float still = Length(hand - end), gain = lack - still, most = 1.1f * moved + kQuickest * seconds;
        // By that way; but by the one it is on already as long as that one leads nearer; or by one looked for, where none leads near.
        bool each = false, on = Going(ball) && Length(hand - Out(ball)) < still - (ball.own ? 2e-4f : 0.01f) && Rest(s, ball, p, r, most, rest, each);
        if (!on) {
            ball.own = on = Look(s, ball, p, hand, r, still) && Rest(s, ball, p, r, most, rest, each);
            if (!on)
                Keep(ball, -1, -1, nullptr, &trail);
        }
        if (on)
            trail = rest;
        // Where it can get to the hand it goes there; where something holds it off, it stays as long as going on would bring it little nearer (the deeper the
        // hand, the harder it's pressed on, up to 12 mm nearer): so a bolt under it doesn't draw it back into the dent before it.
        const float pressed = Between(still * 25.0f, 0.0f, 1.0f), own = moved / seconds, catches = Between(20.0f * trail.length, 0.4f, kQuickest), fast = catches + own;
        float glides = on || still <= 1e-5f ? fast : fast * Ease(0.012f * pressed, 0.05f * pressed, gain);
        if (glides < 0.03f)
            glides = 0.0f;  // at rest, not ever slower
        const float slow = glides + 0.2f * own, furthest = 1.1f * moved + catches * seconds;  // (furthest: from where it was a picture ago)
        float time = seconds;
        P3 at = p;
        for (int k = 0; k < trail.count && time > 0.0f; ++k) {
            const P3 way = trail.at[k] - at;
            const float length = Length(way), speed = trail.free[k] ? fast : slow;
            float part = length < 1e-7f ? 1.0f : std::min(1.0f, speed * time / length);
            // No further from where it was than that.
            const P3 off = at - start;
            const float b = Dot(off, way), a = length * length, c = Dot(off, off) - furthest * furthest;
            if (part * length > 0.0f && Dot(off + way * part, off + way * part) > furthest * furthest)
                part = c >= 0.0f ? 0.0f : std::min(part, (-b + std::sqrt(std::max(b * b - a * c, 0.0f))) / a);
            const P3 next = part >= 1.0f ? trail.at[k] : at + way * part;
            if (Length(next - at) > kStill && !(on && ball.back >= 0))  // (not where it goes back over its crumbs)
                Mind(s, ball, at, next, r);
            at = next;
            if (part < 1.0f)
                break;
            if (on ? each : true)
                Passed(ball);
            if (speed > 0.0f)
                time -= length / speed;
        }
        if (Length(at - start) <= kStill)
            return start;
        ball.same = 0;
        return at;
    }
};

bool Space::Make(const cabinfile::View& file, const char* mesh) {
    nodes_.clear(), fours_.clear();
    const cabinfile::Mesh* m = file.base ? file.mesh(mesh) : nullptr;
    if (!m)
        return false;
    std::vector<int> sectionOf(m->indexCount / 3, -1);
    const cabinfile::Section* sections = file.sections(*m);
    for (uint32_t i = 0; i < m->sectionCount; ++i)
        for (uint32_t t = sections[i].firstIndex / 3; t < (sections[i].firstIndex + sections[i].indexCount) / 3 && t < sectionOf.size(); ++t)
            sectionOf[t] = static_cast<int>(i);
    return Steel::Make(*this, reinterpret_cast<const char*>(file.vertices(*m)), sizeof(cabinfile::Vertex), m->vertexCount, file.indices(*m), m->indexCount, sectionOf);
}
bool Space::Make(const float* corners, uint32_t cornerCount, const uint32_t* indices, uint32_t indexCount) {
    return Steel::Make(*this, reinterpret_cast<const char*>(corners), 3 * sizeof(float), cornerCount, indices, indexCount, {});
}
bool Space::Ray(const cabin::V3& from, const cabin::V3& way, float most, Hit& hit) const {
    float away = 0.0f;
    return Steel::Ray(*this, P3(from), P3(way), most, &hit, away);
}
bool Space::Near(const cabin::V3& at, float most, Hit& hit) const { return Steel::Near(*this, P3(at), most, hit); }

cabin::V3 Space::Slide(const cabin::V3& from, const cabin::V3& to, float radius) const {
    P3 begun;
    return Steel::Slide(*this, P3(from), P3(to), radius, begun, nullptr).Plain();
}
int Space::Way(const cabin::V3& from, const cabin::V3& to, float radius, cabin::V3* corner, int most) const {
    Trail trail;
    P3 begun;
    Steel::Slide(*this, P3(from), P3(to), radius, begun, &trail);
    int count = 0;
    if (count < most)
        corner[count++] = begun.Plain();
    for (int k = 0; k < trail.count && count < most; ++k)
        corner[count++] = trail.at[k].Plain();
    return count;
}

cabin::V3 Space::Follow(Ball& ball, const cabin::V3& hand, float radius, float seconds) const {
    P3 now(hand);
    if (nodes_.empty() || !Sound(now) || !(radius > 0.0f)) {
        if (Sound(now))
            ball.at = ball.hand = hand, ball.known = true, ball.radius = radius;
        return ball.at;
    }
    const float r = std::min(radius, kLargest);
    if (!ball.known || !Sound(P3(ball.at)) || !Sound(P3(ball.hand))) {
        ball = Ball{};  // (whatever way it had belonged to another place)
        ball.at = Slide(hand, hand, r), ball.radius = r, ball.known = true;
    } else
        ball.at = Steel::Follow(*this, ball, now, r, Between(seconds, 0.001f, 0.1f)).Plain();
    ball.hand = now.Plain();
    return ball.at;
}

}  // namespace cabinspace
