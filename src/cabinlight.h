#pragma once

// The light in the tank's cabin, worked out once as its picture is made (cabindraw.cpp Make; docs/research/tank-cabin.md): how much of each lamp reaches every
// place of the steel, straight and thrown back by the steel round it, with rays through the mesh itself. So the corners are dark, the lamps' shadows soft and
// the light warm or cold where it should be, and drawing it costs next to nothing. The lamps whose colour changes while playing (the upper monitor, daylight
// through the vision blocks, the red lamp) are kept apart and coloured as the frame is drawn. Pure: no game, no Direct3D. Offline test: cabindrawtest.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <thread>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <emmintrin.h>

#include "cabintypes.h"

namespace cabinlight {

using cabin::V3;

inline V3 operator+(const V3& a, const V3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 operator-(const V3& a, const V3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 operator*(const V3& a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Dot(const V3& a, const V3& b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline V3 Cross(const V3& a, const V3& b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
inline float Long(const V3& a) { return std::sqrt(Dot(a, a)); }
inline V3 Unit(const V3& a) {
    const float l = Long(a);
    return l > 1e-12f ? a * (1.0f / l) : V3{0.0f, 1.0f, 0.0f};
}

// ---- Rays through triangles

struct Hit {
    int face = -1;            // the triangle's number, -1 none
    float away = 0.0f, u = 0.0f, v = 0.0f;   // how far off, and where on it: its first corner + u, v of the ways to its second and third
    bool behind = false;      // from its back
};

class Tree {
public:
    // Three corners a triangle. False: no triangles.
    bool Make(const std::vector<V3>& corner, const std::vector<uint32_t>& index) {
        nodes_.clear(), faces_.clear();
        const uint32_t n = static_cast<uint32_t>(index.size() / 3);
        if (!n)
            return false;
        faces_.resize(n);
        std::vector<V3> middle(n);
        for (uint32_t i = 0; i < n; ++i) {
            const V3 &a = corner[index[3 * i]], &b = corner[index[3 * i + 1]], &c = corner[index[3 * i + 2]];
            faces_[i] = {a, b - a, c - a, i};
            middle[i] = (a + b + c) * (1.0f / 3.0f);
        }
        nodes_.reserve(n);
        nodes_.push_back({});
        Split(0, 0, n, middle, 0);
        return true;
    }
    // The nearest face the way goes through.
    bool Nearest(const V3& from, const V3& way, float most, Hit& hit) const { return Walk<false>(from, way, most, hit); }
    bool Blocked(const V3& from, const V3& way, float most) const {
        Hit hit;
        return Walk<true>(from, way, most, hit);
    }

private:
    struct Node {
        float least[3];
        uint32_t first;   // a leaf's faces; count 0: its two children stand at first and first + 1
        float most[3];
        uint32_t count;
    };
    struct Face {
        V3 a, e, f;
        uint32_t id;
    };
    std::vector<Node> nodes_;
    std::vector<Face> faces_;

    void Split(uint32_t at, uint32_t from, uint32_t to, std::vector<V3>& middle, int depth) {
        float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f}, cl[3] = {1e30f, 1e30f, 1e30f}, ch[3] = {-1e30f, -1e30f, -1e30f};
        const auto take = [](float* l, float* h, const V3& p) {
            l[0] = std::min(l[0], p.x), l[1] = std::min(l[1], p.y), l[2] = std::min(l[2], p.z);
            h[0] = std::max(h[0], p.x), h[1] = std::max(h[1], p.y), h[2] = std::max(h[2], p.z);
        };
        for (uint32_t i = from; i < to; ++i) {
            const Face& f = faces_[i];
            take(lo, hi, f.a), take(lo, hi, f.a + f.e), take(lo, hi, f.a + f.f), take(cl, ch, middle[i]);
        }
        for (int k = 0; k < 3; ++k)
            nodes_[at].least[k] = lo[k] - 1e-5f, nodes_[at].most[k] = hi[k] + 1e-5f;
        const uint32_t n = to - from;
        const auto leaf = [&] { nodes_[at].first = from, nodes_[at].count = n; };
        if (n <= 4 || depth > 40)
            return leaf();
        // Twelve slices along each axis, the cheapest cut by the boxes' faces.
        constexpr int kSlices = 12;
        float best = 1e30f;
        int axis = -1, cut = 0;
        for (int k = 0; k < 3; ++k) {
            const float wide = ch[k] - cl[k];
            if (wide < 1e-6f)
                continue;
            struct Slice {
                float lo[3] = {1e30f, 1e30f, 1e30f}, hi[3] = {-1e30f, -1e30f, -1e30f};
                uint32_t n = 0;
            } s[kSlices];
            for (uint32_t i = from; i < to; ++i) {
                const float m = (&middle[i].x)[k];
                Slice& q = s[std::clamp(static_cast<int>((m - cl[k]) / wide * kSlices), 0, kSlices - 1)];
                const Face& f = faces_[i];
                take(q.lo, q.hi, f.a), take(q.lo, q.hi, f.a + f.e), take(q.lo, q.hi, f.a + f.f);
                ++q.n;
            }
            const auto skin = [](const float* l, const float* h) {
                const float x = h[0] - l[0], y = h[1] - l[1], z = h[2] - l[2];
                return x < 0.0f ? 0.0f : x * y + y * z + z * x;
            };
            float right[kSlices] = {};
            Slice r;
            for (int i = kSlices - 1; i > 0; --i) {
                for (int j = 0; j < 3; ++j)
                    r.lo[j] = std::min(r.lo[j], s[i].lo[j]), r.hi[j] = std::max(r.hi[j], s[i].hi[j]);
                r.n += s[i].n;
                right[i] = r.n ? skin(r.lo, r.hi) * r.n : 1e30f;
            }
            Slice l;
            for (int i = 0; i + 1 < kSlices; ++i) {
                for (int j = 0; j < 3; ++j)
                    l.lo[j] = std::min(l.lo[j], s[i].lo[j]), l.hi[j] = std::max(l.hi[j], s[i].hi[j]);
                l.n += s[i].n;
                const float cost = l.n && l.n < n ? skin(l.lo, l.hi) * l.n + right[i + 1] : 1e30f;
                if (cost < best)
                    best = cost, axis = k, cut = i + 1;
            }
        }
        if (axis < 0)
            return leaf();
        const float wide = ch[axis] - cl[axis];
        uint32_t i = from, j = to;
        while (i < j) {
            const float m = (&middle[i].x)[axis];
            if (std::clamp(static_cast<int>((m - cl[axis]) / wide * kSlices), 0, kSlices - 1) < cut)
                ++i;
            else
                --j, std::swap(faces_[i], faces_[j]), std::swap(middle[i], middle[j]);
        }
        if (i == from || i == to)
            return leaf();
        const uint32_t child = static_cast<uint32_t>(nodes_.size());
        nodes_.push_back({}), nodes_.push_back({});
        nodes_[at].first = child, nodes_[at].count = 0;
        Split(child, from, i, middle, depth + 1);
        Split(child + 1, i, to, middle, depth + 1);
    }

    template <bool kAny>
    bool Walk(const V3& from, const V3& way, float most, Hit& hit) const {
        hit.face = -1;
        if (nodes_.empty())
            return false;
        const auto over = [](float d) { return std::fabs(d) > 1e-9f ? 1.0f / d : (d < 0.0f ? -1e9f : 1e9f); };
        const __m128 o = _mm_setr_ps(from.x, from.y, from.z, 0.0f), inv = _mm_setr_ps(over(way.x), over(way.y), over(way.z), 0.0f);
        const __m128 three = _mm_castsi128_ps(_mm_setr_epi32(-1, -1, -1, 0));
        const auto enter = [&](const Node& n, float limit) {
            const __m128 a = _mm_mul_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(n.least), three), o), inv);
            const __m128 b = _mm_mul_ps(_mm_sub_ps(_mm_and_ps(_mm_loadu_ps(n.most), three), o), inv);
            const __m128 l = _mm_min_ps(a, b), h = _mm_max_ps(a, b);
            const __m128 l2 = _mm_max_ss(_mm_max_ss(l, _mm_shuffle_ps(l, l, 1)), _mm_max_ss(_mm_shuffle_ps(l, l, 2), _mm_setzero_ps()));
            const __m128 h2 = _mm_min_ss(_mm_min_ss(h, _mm_shuffle_ps(h, h, 1)), _mm_min_ss(_mm_shuffle_ps(h, h, 2), _mm_set_ss(limit)));
            return _mm_comile_ss(l2, h2) ? _mm_cvtss_f32(l2) : -1.0f;
        };
        float best = most;
        uint32_t stack[64], at = 0;
        float when[64];
        int top = 0;
        if (enter(nodes_[0], best) < 0.0f)
            return false;
        for (;;) {
            const Node& n = nodes_[at];
            if (n.count) {
                for (uint32_t i = n.first; i < n.first + n.count; ++i) {
                    const Face& f = faces_[i];
                    const V3 p = Cross(way, f.f);
                    const float det = Dot(f.e, p);
                    if (std::fabs(det) < 1e-14f)
                        continue;
                    const float over_ = 1.0f / det;
                    const V3 s = from - f.a;
                    const float u = Dot(s, p) * over_;
                    if (u < 0.0f || u > 1.0f)
                        continue;
                    const V3 q = Cross(s, f.e);
                    const float v = Dot(way, q) * over_;
                    if (v < 0.0f || u + v > 1.0f)
                        continue;
                    const float t = Dot(f.f, q) * over_;
                    if (t > 0.0f && t < best) {
                        best = t, hit = {static_cast<int>(f.id), t, u, v, det < 0.0f};
                        if (kAny)
                            return true;
                    }
                }
            } else {
                float a = enter(nodes_[n.first], best), b = enter(nodes_[n.first + 1], best);
                uint32_t x = n.first, y = n.first + 1;
                if (b >= 0.0f && (a < 0.0f || b < a))
                    std::swap(a, b), std::swap(x, y);
                if (a >= 0.0f) {
                    if (b >= 0.0f && top < 64)
                        stack[top] = y, when[top++] = b;
                    at = x;
                    continue;
                }
            }
            do {
                if (!top)
                    return hit.face >= 0;
                at = stack[--top];
            } while (when[top] > best);
        }
    }
};

// ---- The steel with corners close enough together for light and shadow

struct Corner {
    V3 at, normal;
    float tangent[4];
    float uv[6];                   // the colour's place in its texture, the painted light's, the fine marks' (metres)
};
struct Mesh {
    std::vector<Corner> corner;
    std::vector<uint32_t> index;   // three a triangle
    std::vector<uint8_t> kind;     // a triangle's section, the caller's number
    std::vector<uint8_t> seen;     // ... and whether the player can ever see it
};

// Edges by the places of their two ends, whichever triangle asks and whichever corners it has there: cut on both sides or on none, so there is no gap.
class Edges {
public:
    void Add(const V3& a, const V3& b) { set_.insert(Key(a, b)); }
    bool Has(const V3& a, const V3& b) const { return set_.count(Key(a, b)) != 0; }
    size_t Count() const { return set_.size(); }

private:
    std::unordered_set<uint64_t> set_;
    static uint64_t One(const V3& p) {
        uint64_t h = 1469598103934665603ull;
        for (float f : {p.x + 0.0f, p.y + 0.0f, p.z + 0.0f}) {
            uint32_t w;
            std::memcpy(&w, &f, 4);
            h = (h ^ w) * 1099511628211ull, h ^= h >> 29;
        }
        return h;
    }
    static uint64_t Key(const V3& a, const V3& b) {
        const uint64_t x = One(a), y = One(b);
        return (std::min(x, y) * 0x9E3779B97F4A7C15ull) ^ std::max(x, y);
    }
};

// Those edges cut in half.
inline void Cut(Mesh& m, const Edges& edges) {
    std::unordered_map<uint64_t, uint32_t> middles;
    std::vector<uint32_t> index;
    std::vector<uint8_t> kind, seen;
    index.reserve(m.index.size() + edges.Count() * 6), kind.reserve(m.kind.size() + edges.Count() * 2), seen.reserve(m.kind.size() + edges.Count() * 2);
    const auto middle = [&](uint32_t a, uint32_t b) {
        const uint64_t key = (static_cast<uint64_t>(std::min(a, b)) << 32) | std::max(a, b);
        const auto [it, fresh] = middles.try_emplace(key, static_cast<uint32_t>(m.corner.size()));
        if (fresh) {
            const Corner p = m.corner[std::min(a, b)], q = m.corner[std::max(a, b)];
            Corner c;
            c.at = (p.at + q.at) * 0.5f;
            c.normal = Unit(p.normal + q.normal);
            const V3 t = Unit(V3{p.tangent[0] + q.tangent[0], p.tangent[1] + q.tangent[1], p.tangent[2] + q.tangent[2]});
            c.tangent[0] = t.x, c.tangent[1] = t.y, c.tangent[2] = t.z, c.tangent[3] = p.tangent[3];
            for (int i = 0; i < 6; ++i)
                c.uv[i] = (p.uv[i] + q.uv[i]) * 0.5f;
            m.corner.push_back(c);
        }
        return it->second;
    };
    for (size_t t = 0; t < m.kind.size(); ++t) {
        uint32_t v[3] = {m.index[3 * t], m.index[3 * t + 1], m.index[3 * t + 2]};
        const auto put = [&](uint32_t a, uint32_t b, uint32_t c) {
            index.push_back(a), index.push_back(b), index.push_back(c), kind.push_back(m.kind[t]), seen.push_back(m.seen[t]);
        };
        bool s[3];
        for (int e = 0; e < 3; ++e)
            s[e] = edges.Has(m.corner[v[e]].at, m.corner[v[(e + 1) % 3]].at);
        const int n = s[0] + s[1] + s[2];
        if (!n) {
            put(v[0], v[1], v[2]);
            continue;
        }
        // Turned so that with one cut it is the first edge, with two the third edge is the whole one.
        while (n == 1 ? !s[0] : n == 2 ? s[2] : false) {
            const uint32_t w = v[0];
            const bool q = s[0];
            v[0] = v[1], v[1] = v[2], v[2] = w, s[0] = s[1], s[1] = s[2], s[2] = q;
        }
        const uint32_t a = middle(v[0], v[1]);
        if (n == 1) {
            put(v[0], a, v[2]), put(a, v[1], v[2]);
            continue;
        }
        const uint32_t b = middle(v[1], v[2]);
        if (n == 2) {
            put(a, v[1], b), put(v[0], a, b), put(v[0], b, v[2]);
            continue;
        }
        const uint32_t c = middle(v[2], v[0]);
        put(v[0], a, c), put(a, v[1], b), put(c, b, v[2]), put(a, b, c);
    }
    m.index.swap(index), m.kind.swap(kind), m.seen.swap(seen);
}

// ---- The lamps

enum Group : int { kSteady = 0, kMonitor, kSky, kAlarm, kGroups };   // what is coloured together; kSteady's lamps bring their own colours
enum Seen : int { kSeeDome = 0, kSeeUpper, kSeeLower, kSeeSky, kSees, kSeeNone = -1 };

struct Lamp {
    V3 at, facing;            // its middle, and the way it shines (a unit)
    V3 right, up;             // half its width and height; a round one's two half axes
    float light[3] = {1.0f, 1.0f, 1.0f};   // how bright its face is (1: the white of a picture); a group's own lamps: the first number only
    int group = kSteady, see = kSeeNone;
    int across = 1, along = 1;             // how many pieces it is taken as
    float ball = 0.0f;        // 0 a flat face, 1 as bright from the side as from the front
    bool round = false;
};

// What reaches one place: of each group how much, and from where on the whole (the length says how much from one side alone: 1 all of it).
struct Lit {
    float steady[3] = {};
    float one[kGroups] = {};       // [kSteady] unused
    V3 way[kGroups];
    float see[kSees] = {};         // how much of a lamp can be seen from here, 0..1
    float open = 1.0f;             // how much is free round it within a hand's breadth or two
    bool buried = false;           // inside something: nothing of it is ever seen
};

// What throws light back: each of the steel's triangles in pieces of a hand's breadth or two, k along an edge, row by row; one found by where a ray hit.
struct Patches {
    std::vector<uint32_t> first;     // each triangle's first piece
    std::vector<uint8_t> along;
    std::vector<V3> at, normal;
    std::vector<float> albedo;       // three a piece
    std::vector<float> back;         // what it throws back, detail::kChannels a piece
    uint32_t Of(const Hit& h) const {
        const int k = along[h.face];
        const float a = h.u * k, b = h.v * k;
        const int j = std::clamp(static_cast<int>(b), 0, k - 1), i = std::clamp(static_cast<int>(a), 0, k - 1 - j);
        const int upper = i + j < k - 1 && (a - i) + (b - j) > 1.0f;
        return first[h.face] + j * (2 * k - j) + 2 * i + upper;
    }
};

struct Scene {
    Tree tree;                       // over the steel's triangles as the file has them
    std::vector<Lamp> lamps;
    Patches patches;
    float fill[3] = {};              // light from everywhere, whatever stands in its way: three times thrown back is not always enough for a corner
};

// The caller's: called by each thread of Spread's own as it begins (whose priority it takes), and asked now and then whether all of it is still wanted.
inline void (*g_threadBegins)() = nullptr;
inline bool (*g_givenUp)() = nullptr;

namespace detail {
constexpr int kWays = 96;            // rays all round, the same for every place: neighbours see alike, so nothing sparkles
constexpr int kChannels = 6;         // steady red, green, blue, monitor, sky, alarm

inline const V3* Ways() {
    static const std::vector<V3> ways = [] {
        std::vector<V3> w(kWays);
        for (int i = 0; i < kWays; ++i) {
            const float y = 1.0f - (2.0f * i + 1.0f) / kWays, r = std::sqrt(std::max(0.0f, 1.0f - y * y)), a = 2.39996323f * i;
            w[i] = {r * std::cos(a), y, r * std::sin(a)};
        }
        return w;
    }();
    return ways.data();
}

template <class Work>
void Spread(size_t count, int threads, const Work& work, size_t grain = 64) {
    std::atomic<size_t> next{0};
    const auto run = [&] {
        for (;;) {
            const size_t from = next.fetch_add(grain);
            if (from >= count || (g_givenUp && g_givenUp()))
                return;
            for (size_t i = from; i < std::min(count, from + grain); ++i)
                work(i);
        }
    };
    std::vector<std::thread> more;
    for (int t = 1; t < threads; ++t) {
        try {
            more.emplace_back([&] {
                if (g_threadBegins)
                    g_threadBegins();
                run();
            });
        } catch (...) {   // (no more threads to be had: this one does it all)
            break;
        }
    }
    run();
    for (std::thread& t : more)
        t.join();
}

// The straight light of every lamp at a place; normal null: from all round (a probe: the light of a face turned to it).
struct Sum {
    float c[kChannels] = {};
    V3 way[kGroups];
    float see[kSees] = {}, could[kSees] = {};
};
inline void Straight(const Scene& scene, const V3& at, const V3* normal, Sum& sum) {
    for (const Lamp& lamp : scene.lamps) {
        const float area = 4.0f * Long(lamp.right) * Long(lamp.up) * (lamp.round ? 0.785f : 1.0f) / (lamp.across * lamp.along);
        for (int i = 0; i < lamp.across; ++i)
            for (int j = 0; j < lamp.along; ++j) {
                float a = (2.0f * i + 1.0f) / lamp.across - 1.0f, b = (2.0f * j + 1.0f) / lamp.along - 1.0f;
                if (lamp.round) {  // (a square's points drawn in to a disc)
                    const float x = a, y = b;
                    a = x * std::sqrt(1.0f - 0.5f * y * y), b = y * std::sqrt(1.0f - 0.5f * x * x);
                }
                const V3 v = lamp.at + lamp.right * a + lamp.up * b - at;
                const float d2 = Dot(v, v), d = std::sqrt(d2);
                if (d < 1e-4f)
                    continue;
                const V3 way = v * (1.0f / d);
                const float here = normal ? Dot(*normal, way) : 1.0f, there = -Dot(lamp.facing, way);
                const float gives = there <= 0.0f ? 0.0f : there * (1.0f - lamp.ball) + lamp.ball * std::min(1.0f, there * 5.0f);
                if (here <= 0.0f || gives <= 0.0f)
                    continue;
                const float part = here * gives * area / (3.14159265f * d2 + area);
                const float strong = part * std::max({lamp.light[0], lamp.light[1], lamp.light[2]});
                if (lamp.see >= 0)
                    sum.could[lamp.see] += part;
                if (strong < 5e-5f || scene.tree.Blocked(at, way, d - 0.004f))
                    continue;
                if (lamp.see >= 0)
                    sum.see[lamp.see] += part;
                if (lamp.group == kSteady) {
                    for (int k = 0; k < 3; ++k)
                        sum.c[k] += part * lamp.light[k];
                    sum.way[kSteady] = sum.way[kSteady] + way * (part * (0.3f * lamp.light[0] + 0.6f * lamp.light[1] + 0.1f * lamp.light[2]));
                } else {
                    sum.c[2 + lamp.group] += part * lamp.light[0];
                    sum.way[lamp.group] = sum.way[lamp.group] + way * (part * lamp.light[0]);
                }
            }
    }
}
inline float Grey(const float* c) { return 0.3f * c[0] + 0.6f * c[1] + 0.1f * c[2]; }
}  // namespace detail

// What the steel throws back in the end: the lamps' light on each piece, and three times what comes from the others.
inline void ThrowBack(Scene& scene, int threads) {
    using namespace detail;
    Patches& p = scene.patches;
    const size_t n = p.at.size();
    const V3* ways = Ways();
    constexpr uint32_t kNone = 0xFFFFFFFFu;
    constexpr int kKept = kWays / 4 + 8;   // (every other way does here)
    std::vector<float> straight(n * kChannels, 0.0f), round(n * kChannels, 0.0f), all(n, 0.0f);
    std::vector<uint32_t> hits(n * kKept, kNone);
    std::vector<uint8_t> weight(n * kKept, 0), buried(n, 0);
    Spread(n, threads, [&](size_t i) {
        Sum s;
        Straight(scene, p.at[i], &p.normal[i], s);
        std::memcpy(&straight[i * kChannels], s.c, sizeof(s.c));
        float inside = 0.0f, sum = 0.0f;
        int kept = 0;
        for (int w = 0; w < kWays && kept < kKept; w += 2) {
            const float c = Dot(ways[w], p.normal[i]);
            if (c <= 0.02f)
                continue;
            Hit hit;
            sum += c;
            if (scene.tree.Nearest(p.at[i], ways[w], 6.0f, hit)) {
                if (hit.behind)
                    inside += c;
                else
                    hits[i * kKept + kept] = p.Of(hit), weight[i * kKept + kept] = static_cast<uint8_t>(std::lround(c * 255.0f));
            }
            ++kept;
        }
        all[i] = sum * 255.0f, buried[i] = inside > 0.45f * sum;
    });
    p.back.assign(n * kChannels, 0.0f);
    for (int pass = 0; pass < 4; ++pass) {
        for (size_t i = 0; i < n; ++i) {
            const float* a = &p.albedo[3 * i];
            const float grey = Grey(a);
            for (int k = 0; k < kChannels; ++k)
                p.back[i * kChannels + k] = buried[i] ? 0.0f : (straight[i * kChannels + k] + round[i * kChannels + k]) * (k < 3 ? a[k] : grey);
        }
        if (pass == 3)
            break;
        Spread(n, threads, [&](size_t i) {
            float sum[kChannels] = {};
            for (int q = 0; q < kKept; ++q) {
                const uint32_t h = hits[i * kKept + q];
                if (h == kNone)
                    continue;
                for (int k = 0; k < kChannels; ++k)
                    sum[k] += weight[i * kKept + q] * p.back[h * kChannels + k];
            }
            for (int k = 0; k < kChannels; ++k)
                round[i * kChannels + k] = sum[k] / std::max(all[i], 1.0f);
        }, 512);
    }
}

// The light at one place of the steel: the lamps' own, and what the steel round it throws back.
inline void LightAt(const Scene& scene, const V3& at, const V3& normal, Lit& lit) {
    using namespace detail;
    const V3* ways = Ways();
    Sum s;
    Straight(scene, at, &normal, s);
    for (int k = 0; k < kSees; ++k)
        lit.see[k] = s.could[k] > 0.0f ? s.see[k] / s.could[k] : 0.0f;
    float free = 0.0f, all = 0.0f, inside = 0.0f, sum[kChannels] = {};
    V3 way[kGroups];
    for (int w = 0; w < kWays; ++w) {
        const float c = Dot(ways[w], normal);
        if (c <= 0.02f)
            continue;
        all += c;
        Hit hit;
        if (!scene.tree.Nearest(at, ways[w], 6.0f, hit)) {
            free += c;
            continue;
        }
        free += c * std::min(1.0f, hit.away / 0.22f);
        if (hit.behind) {
            inside += c;
            continue;
        }
        const float* b = &scene.patches.back[scene.patches.Of(hit) * static_cast<size_t>(kChannels)];
        for (int k = 0; k < kChannels; ++k)
            sum[k] += c * b[k];
        way[kSteady] = way[kSteady] + ways[w] * (c * Grey(b));
        for (int g = 1; g < kGroups; ++g)
            way[g] = way[g] + ways[w] * (c * b[2 + g]);
    }
    const float over = 1.0f / std::max(all, 1e-6f);
    lit.open = all > 0.0f ? free * over : 1.0f;
    lit.buried = inside > 0.40f * all;   // (many of the boxes have no backs: from inside one, few ways end at a back)
    float c[kChannels];
    for (int k = 0; k < kChannels; ++k)
        c[k] = s.c[k] + sum[k] * over;
    for (int g = 0; g < kGroups; ++g) {
        const float whole = g ? c[2 + g] : Grey(c);
        if (g)
            lit.one[g] = whole;
        lit.way[g] = whole > 1e-7f ? (s.way[g] + way[g] * over) * (1.0f / whole) : V3{};
    }
    const float some = 0.32f + 0.68f * lit.open * std::sqrt(lit.open), was = Grey(c);
    for (int k = 0; k < 3; ++k)
        lit.steady[k] = c[k] + scene.fill[k] * some;
    lit.way[kSteady] = lit.way[kSteady] * (was / std::max(Grey(lit.steady), 1e-7f));
}

// How bright a place looks, about, 0..1 as a display's value: where it changes, corners are wanted.
inline float Bright(const Lit& l) {
    return std::sqrt(0.14f * (detail::Grey(l.steady) + 0.45f * l.one[kMonitor] + 0.40f * l.one[kSky]));
}

inline void Add(Lit& s, const Lit& a, float w) {
    for (int k = 0; k < 3; ++k)
        s.steady[k] += a.steady[k] * w;
    for (int g = 0; g < kGroups; ++g)
        s.one[g] += a.one[g] * w, s.way[g] = s.way[g] + a.way[g] * w;
    for (int k = 0; k < kSees; ++k)
        s.see[k] += a.see[k] * w;
    s.open += a.open * w;
}
inline Lit Nothing() {
    Lit l;
    l.open = 0.0f;
    return l;
}

// What's inside something takes its neighbours' light: the steel's faces run on into what stands before them, and their dark would creep out at its foot.
inline void Unbury(std::vector<Lit>& lit, const std::vector<uint32_t>& place) {
    const size_t n = lit.size();
    for (int pass = 0; pass < 6; ++pass) {
        std::vector<Lit> sum(n, Nothing());
        std::vector<float> many(n, 0.0f);
        const auto add = [&](uint32_t to, uint32_t from) {
            if (lit[to].buried && !lit[from].buried)
                Add(sum[to], lit[from], 1.0f), many[to] += 1.0f;
        };
        for (size_t t = 0; t + 2 < place.size(); t += 3)
            for (int e = 0; e < 3; ++e)
                add(place[t + e], place[t + (e + 1) % 3]), add(place[t + (e + 1) % 3], place[t + e]);
        bool any = false;
        for (size_t i = 0; i < n; ++i)
            if (many[i] > 0.0f)
                lit[i] = Nothing(), Add(lit[i], sum[i], 1.0f / many[i]), any = true;
        if (!any)
            break;
    }
}

// Light and shade between corners close together drawn a little into each other: where a shadow's edge runs across the triangles it would be a saw.
inline void Soften(std::vector<Lit>& lit, const std::vector<V3>& at, const std::vector<V3>& normal, const std::vector<uint32_t>& place, float reach, int passes) {
    const size_t n = lit.size();
    for (int pass = 0; pass < passes; ++pass) {
        std::vector<Lit> sum(n, Nothing());
        std::vector<float> many(n, 0.0f);
        for (size_t t = 0; t + 2 < place.size(); t += 3)
            for (int e = 0; e < 3; ++e) {
                const uint32_t a = place[t + e], b = place[t + (e + 1) % 3];
                const float l = Long(at[a] - at[b]);
                if (a == b || l > reach || Dot(normal[a], normal[b]) < 0.9f)
                    continue;
                const float w = 1.0f - l / reach;
                Add(sum[a], lit[b], w), many[a] += w, Add(sum[b], lit[a], w), many[b] += w;
            }
        for (size_t i = 0; i < n; ++i) {
            if (many[i] <= 0.0f)
                continue;
            const float part = 0.6f * std::min(1.0f, many[i]);
            Lit s = Nothing();
            Add(s, lit[i], 1.0f - part), Add(s, sum[i], part / many[i]);
            s.buried = lit[i].buried, lit[i] = s;
        }
    }
}

// The light in the air, for what moves (the hands, the sticks, the toy): on a grid, from all round. of each group: how much on the whole (the mean over all
// ways), and the first moment of where from; a face turned to n gets Face(mean, moment, n).
struct Probe {
    float steady[3] = {};
    float one[kGroups] = {};
    V3 moment[kGroups];
    float see[kSees] = {};
    bool bad = false;
};
struct Air {
    V3 least, step;
    int nx = 0, ny = 0, nz = 0;
    std::vector<Probe> probe;
};
inline void LightAir(const Scene& scene, Air& air, int threads) {
    using namespace detail;
    const V3* ways = Ways();
    air.probe.assign(static_cast<size_t>(air.nx) * air.ny * air.nz, {});
    Spread(air.probe.size(), threads, [&](size_t i) {
        const int x = static_cast<int>(i % air.nx), y = static_cast<int>(i / air.nx % air.ny), z = static_cast<int>(i / air.nx / air.ny);
        const V3 at{air.least.x + air.step.x * x, air.least.y + air.step.y * y, air.least.z + air.step.z * z};
        Probe& p = air.probe[i];
        Sum s;
        Straight(scene, at, nullptr, s);
        float inside = 0.0f, sum[kChannels] = {};
        V3 way[kGroups];
        for (int w = 0; w < kWays; ++w) {
            Hit hit;
            if (!scene.tree.Nearest(at, ways[w], 6.0f, hit))
                continue;
            if (hit.behind) {
                inside += 1.0f;
                continue;
            }
            const float* b = &scene.patches.back[scene.patches.Of(hit) * static_cast<size_t>(kChannels)];
            for (int k = 0; k < kChannels; ++k)
                sum[k] += b[k];
            way[kSteady] = way[kSteady] + ways[w] * Grey(b);
            for (int g = 1; g < kGroups; ++g)
                way[g] = way[g] + ways[w] * b[2 + g];
        }
        // (A lamp's light on a face turned to it, spread over all ways: a quarter of it.)
        float c[kChannels];
        for (int k = 0; k < kChannels; ++k)
            c[k] = 0.25f * s.c[k] + sum[k] / kWays;
        for (int k = 0; k < 3; ++k)
            p.steady[k] = c[k] + scene.fill[k];
        for (int g = 0; g < kGroups; ++g) {
            if (g)
                p.one[g] = c[2 + g];
            p.moment[g] = s.way[g] * 0.25f + way[g] * (1.0f / kWays);
        }
        for (int k = 0; k < kSees; ++k)
            p.see[k] = s.could[k] > 0.0f ? s.see[k] / s.could[k] : 0.0f;
        p.bad = inside > 0.30f * kWays;
    });
    // A place inside the steel takes the mean of the free ones round it: a hand near a wall isn't darkened by the wall's own inside.
    for (int pass = 0; pass < 6; ++pass) {
        const std::vector<Probe> was = air.probe;
        bool any = false;
        for (int z = 0; z < air.nz; ++z)
            for (int y = 0; y < air.ny; ++y)
                for (int x = 0; x < air.nx; ++x) {
                    const size_t i = (static_cast<size_t>(z) * air.ny + y) * air.nx + x;
                    if (!was[i].bad)
                        continue;
                    Probe s;
                    float many = 0.0f;
                    for (int k = 0; k < 6; ++k) {
                        const int q[3] = {x + (k == 0) - (k == 1), y + (k == 2) - (k == 3), z + (k == 4) - (k == 5)};
                        if (q[0] < 0 || q[1] < 0 || q[2] < 0 || q[0] >= air.nx || q[1] >= air.ny || q[2] >= air.nz)
                            continue;
                        const Probe& a = was[(static_cast<size_t>(q[2]) * air.ny + q[1]) * air.nx + q[0]];
                        if (a.bad)
                            continue;
                        many += 1.0f;
                        for (int c = 0; c < 3; ++c)
                            s.steady[c] += a.steady[c];
                        for (int g = 0; g < kGroups; ++g)
                            s.one[g] += a.one[g], s.moment[g] = s.moment[g] + a.moment[g];
                        for (int c = 0; c < kSees; ++c)
                            s.see[c] += a.see[c];
                    }
                    if (many <= 0.0f)
                        continue;
                    for (int c = 0; c < 3; ++c)
                        s.steady[c] /= many;
                    for (int g = 0; g < kGroups; ++g)
                        s.one[g] /= many, s.moment[g] = s.moment[g] * (1.0f / many);
                    for (int c = 0; c < kSees; ++c)
                        s.see[c] /= many;
                    air.probe[i] = s, any = true;
                }
        if (!any)
            break;
    }
}

// How open a moving thing's own shape leaves each of its corners (the folds of a sleeve, between the fingers), 0..1.
inline void OwnOpen(const Tree& tree, const std::vector<V3>& at, const std::vector<V3>& normal, float reach, std::vector<float>& open, int threads) {
    using namespace detail;
    const V3* ways = Ways();
    open.assign(at.size(), 1.0f);
    Spread(at.size(), threads, [&](size_t i) {
        float free = 0.0f, all = 0.0f;
        for (int w = 0; w < kWays; ++w) {
            const float c = Dot(ways[w], normal[i]);
            if (c <= 0.05f)
                continue;
            Hit hit;
            all += c, free += c * (tree.Nearest(at[i] + normal[i] * 0.0006f, ways[w], reach, hit) ? hit.away / reach : 1.0f);
        }
        open[i] = all > 0.0f ? free / all : 1.0f;
    });
}

}  // namespace cabinlight
