#pragma once
// Triangles under a tree of boxes: the nearest triangle, the 26 rays' parity, and the winding number (how many times the surface goes round a point: whole for
// a closed mesh, right for an open one and for solids overlapping).
#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <thread>
#include <vector>

inline void Sub(const float* a, const float* b, float* o) { o[0] = a[0] - b[0], o[1] = a[1] - b[1], o[2] = a[2] - b[2]; }
inline float Dot3(const float* a, const float* b) { return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]; }
inline void Cross3(const float* a, const float* b, float* o) {
    o[0] = a[1] * b[2] - a[2] * b[1], o[1] = a[2] * b[0] - a[0] * b[2], o[2] = a[0] * b[1] - a[1] * b[0];
}

// Ericson's closest point on a triangle; the squared distance.
inline float PointTri2(const float* p, const float* a, const float* b, const float* c) {
    float ab[3], ac[3], ap[3];
    Sub(b, a, ab), Sub(c, a, ac), Sub(p, a, ap);
    auto dist = [&](const float* x) {
        const float d[3] = {p[0] - x[0], p[1] - x[1], p[2] - x[2]};
        return Dot3(d, d);
    };
    const float d1 = Dot3(ab, ap), d2 = Dot3(ac, ap);
    float q[3];
    if (d1 <= 0 && d2 <= 0)
        return dist(a);
    float bp[3];
    Sub(p, b, bp);
    const float d3 = Dot3(ab, bp), d4 = Dot3(ac, bp);
    if (d3 >= 0 && d4 <= d3)
        return dist(b);
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0) {
        const float den = d1 - d3, v = den > 0 ? d1 / den : 0.0f;
        for (int k = 0; k < 3; ++k)
            q[k] = a[k] + v * ab[k];
        return dist(q);
    }
    float cp[3];
    Sub(p, c, cp);
    const float d5 = Dot3(ab, cp), d6 = Dot3(ac, cp);
    if (d6 >= 0 && d5 <= d6)
        return dist(c);
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0) {
        const float den = d2 - d6, w = den > 0 ? d2 / den : 0.0f;
        for (int k = 0; k < 3; ++k)
            q[k] = a[k] + w * ac[k];
        return dist(q);
    }
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && (d4 - d3) >= 0 && (d5 - d6) >= 0) {
        const float den = (d4 - d3) + (d5 - d6), w = den > 0 ? (d4 - d3) / den : 0.0f;
        for (int k = 0; k < 3; ++k)
            q[k] = b[k] + w * (c[k] - b[k]);
        return dist(q);
    }
    const float den = va + vb + vc;
    if (!(den > 0))
        return std::min({dist(a), dist(b), dist(c)});
    const float v = vb / den, w = vc / den;
    for (int k = 0; k < 3; ++k)
        q[k] = a[k] + ab[k] * v + ac[k] * w;
    return dist(q);
}

inline bool RayTri(const float* o, const float* d, const float* a, const float* b, const float* c) {
    float e1[3], e2[3], p[3], s[3], q[3];
    Sub(b, a, e1), Sub(c, a, e2);
    Cross3(d, e2, p);
    const float det = Dot3(e1, p);
    if (std::fabs(det) < 1e-14f)
        return false;
    const float inv = 1.0f / det;
    Sub(o, a, s);
    const float u = Dot3(s, p) * inv;
    if (u < 0.0f || u > 1.0f)
        return false;
    Cross3(s, e1, q);
    const float v = Dot3(d, q) * inv;
    if (v < 0.0f || u + v > 1.0f)
        return false;
    return Dot3(e2, q) * inv > 0.0f;
}

inline const std::vector<std::array<float, 3>>& Directions() {
    static const std::vector<std::array<float, 3>> dirs = [] {
        std::vector<std::array<float, 3>> out;
        for (int x = -1; x <= 1; ++x)
            for (int y = -1; y <= 1; ++y)
                for (int z = -1; z <= 1; ++z) {
                    if (!x && !y && !z)
                        continue;
                    float d[3] = {x + 0.0137f, y - 0.0071f, z + 0.0193f};
                    const float n = std::sqrt(Dot3(d, d));
                    out.push_back({d[0] / n, d[1] / n, d[2] / n});
                }
        return out;
    }();
    return dirs;
}

template <typename F>
void ParallelFor(size_t n, F f) {
    static const int threads = std::max(1, std::atoi(std::getenv("UNCLIP_THREADS") ? std::getenv("UNCLIP_THREADS") : "8"));
    if (n < 64 || threads == 1) {
        for (size_t i = 0; i < n; ++i)
            f(i);
        return;
    }
    std::atomic<size_t> next{0};
    std::vector<std::thread> pool;
    for (int t = 0; t < threads; ++t)
        pool.emplace_back([&]() {
            for (;;) {
                const size_t from = next.fetch_add(32);
                if (from >= n)
                    return;
                for (size_t i = from; i < std::min(n, from + 32); ++i)
                    f(i);
            }
        });
    for (std::thread& t : pool)
        t.join();
}

struct Surface {
    std::vector<float> p;    // nine floats a triangle
    std::vector<int> label, tag;  // each triangle's: whose it is; its connected piece
    struct Node {
        float lo[3], hi[3];
        int left = -1, right = -1, first = 0, count = 0;
        float centre[3] = {}, normal[3] = {}, radius = 0.0f;  // the triangles' area-weighted middle, their area vectors' sum, how far they reach from it
    };
    std::vector<Node> nodes;
    float sign = 1.0f;

    size_t Count() const { return label.size(); }
    void Add(const float* a, const float* b, const float* c, int l, int g = 0) {
        p.insert(p.end(), a, a + 3), p.insert(p.end(), b, b + 3), p.insert(p.end(), c, c + 3);
        label.push_back(l), tag.push_back(g);
    }
    const float* Tri(int t) const { return &p[static_cast<size_t>(t) * 9]; }

    void Build() {
        nodes.clear();
        if (label.empty())
            return;
        std::vector<int> order(label.size());
        for (size_t i = 0; i < order.size(); ++i)
            order[i] = static_cast<int>(i);
        nodes.reserve(order.size() * 2);
        BuildNode(order, 0, static_cast<int>(order.size()));
        std::vector<float> p2(p.size());
        std::vector<int> l2(label.size()), g2(label.size());
        for (size_t i = 0; i < order.size(); ++i) {
            std::memcpy(&p2[i * 9], &p[static_cast<size_t>(order[i]) * 9], 36);
            l2[i] = label[static_cast<size_t>(order[i])], g2[i] = tag[static_cast<size_t>(order[i])];
        }
        p.swap(p2), label.swap(l2), tag.swap(g2);
        for (int n = static_cast<int>(nodes.size()) - 1; n >= 0; --n)
            Moments(n);
        // Which way round its triangles are: the volume they enclose, about their own middle.
        double volume = 0.0;
        for (size_t t = 0; t < label.size(); ++t) {
            float a[3], b[3], d[3], c[3];
            Sub(Tri(static_cast<int>(t)), nodes[0].centre, a), Sub(Tri(static_cast<int>(t)) + 3, nodes[0].centre, b), Sub(Tri(static_cast<int>(t)) + 6, nodes[0].centre, d);
            Cross3(b, d, c);
            volume += Dot3(a, c) / 6.0;
        }
        sign = volume < 0 ? -1.0f : 1.0f;
        MakeCells();
    }
    int BuildNode(std::vector<int>& order, int from, int to) {
        const int me = static_cast<int>(nodes.size());
        nodes.push_back({});
        Node n;
        float clo[3] = {1e9f, 1e9f, 1e9f}, chi[3] = {-1e9f, -1e9f, -1e9f};
        for (int k = 0; k < 3; ++k)
            n.lo[k] = 1e9f, n.hi[k] = -1e9f;
        for (int i = from; i < to; ++i) {
            const float* t = Tri(order[static_cast<size_t>(i)]);
            for (int k = 0; k < 3; ++k) {
                const float lo = std::min({t[k], t[3 + k], t[6 + k]}), hi = std::max({t[k], t[3 + k], t[6 + k]}), mid = (t[k] + t[3 + k] + t[6 + k]) / 3.0f;
                n.lo[k] = std::min(n.lo[k], lo), n.hi[k] = std::max(n.hi[k], hi), clo[k] = std::min(clo[k], mid), chi[k] = std::max(chi[k], mid);
            }
        }
        n.first = from, n.count = to - from;
        int axis = 0;
        for (int k = 1; k < 3; ++k)
            if (chi[k] - clo[k] > chi[axis] - clo[axis])
                axis = k;
        if (to - from > 4 && chi[axis] - clo[axis] > 1e-7f) {
            const int mid = (from + to) / 2;
            std::nth_element(order.begin() + from, order.begin() + mid, order.begin() + to, [&](int a, int b) {
                const float* x = Tri(a);
                const float* y = Tri(b);
                return x[axis] + x[3 + axis] + x[6 + axis] < y[axis] + y[3 + axis] + y[6 + axis];
            });
            n.left = BuildNode(order, from, mid);
            n.right = BuildNode(order, mid, to);
        }
        nodes[static_cast<size_t>(me)] = n;
        return me;
    }
    void Moments(int index) {
        Node& n = nodes[static_cast<size_t>(index)];
        double area = 0.0, c[3] = {}, s[3] = {};
        for (int i = n.first; i < n.first + n.count; ++i) {
            const float* t = Tri(i);
            float e1[3], e2[3], x[3];
            Sub(t + 3, t, e1), Sub(t + 6, t, e2), Cross3(e1, e2, x);
            const double a = 0.5 * std::sqrt(static_cast<double>(Dot3(x, x)));
            area += a;
            for (int k = 0; k < 3; ++k)
                c[k] += a * (t[k] + t[3 + k] + t[6 + k]) / 3.0, s[k] += 0.5 * x[k];
        }
        for (int k = 0; k < 3; ++k)
            n.centre[k] = area > 0 ? static_cast<float>(c[k] / area) : 0.5f * (n.lo[k] + n.hi[k]), n.normal[k] = static_cast<float>(s[k]);
        float far2 = 0.0f;
        for (int i = n.first; i < n.first + n.count; ++i) {
            const float* t = Tri(i);
            for (int v = 0; v < 3; ++v) {
                float d[3];
                Sub(t + v * 3, n.centre, d);
                far2 = std::max(far2, Dot3(d, d));
            }
        }
        n.radius = std::sqrt(far2);
    }
    static float BoxDist2(const Node& n, const float* q) {
        float s = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float e = std::max(std::max(n.lo[k] - q[k], 0.0f), q[k] - n.hi[k]);
            s += e * e;
        }
        return s;
    }
    // The distance to the nearest triangle within farthest (metres), farthest if none; tri: which.
    float Nearest(const float* q, float farthest, int* tri = nullptr) const {
        if (tri)
            *tri = -1;
        if (nodes.empty())
            return farthest;
        float best = farthest * farthest;
        int stack[128], top = 0;
        stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            if (BoxDist2(n, q) >= best)
                continue;
            if (n.left < 0) {
                for (int i = n.first; i < n.first + n.count; ++i) {
                    const float* t = Tri(i);
                    const float d = PointTri2(q, t, t + 3, t + 6);
                    if (d < best) {
                        best = d;
                        if (tri)
                            *tri = i;
                    }
                }
                continue;
            }
            const float dl = BoxDist2(nodes[static_cast<size_t>(n.left)], q), dr = BoxDist2(nodes[static_cast<size_t>(n.right)], q);
            if (dl < dr)
                stack[top++] = n.right, stack[top++] = n.left;
            else
                stack[top++] = n.left, stack[top++] = n.right;
        }
        return std::sqrt(best);
    }
    // How many of the 26 directions' rays meet an odd number of triangles.
    int Odd(const float* q) const {
        int odd = 0;
        for (const auto& d : Directions()) {
            const float inv[3] = {1.0f / d[0], 1.0f / d[1], 1.0f / d[2]};
            int hits = 0, stack[128], top = 0;
            if (!nodes.empty())
                stack[top++] = 0;
            while (top) {
                const Node& n = nodes[static_cast<size_t>(stack[--top])];
                float t0 = 0.0f, t1 = 1e9f;
                for (int k = 0; k < 3; ++k) {
                    float a = (n.lo[k] - 1e-6f - q[k]) * inv[k], b = (n.hi[k] + 1e-6f - q[k]) * inv[k];
                    if (a > b)
                        std::swap(a, b);
                    t0 = std::max(t0, a), t1 = std::min(t1, b);
                }
                if (t0 > t1)
                    continue;
                if (n.left < 0) {
                    for (int i = n.first; i < n.first + n.count; ++i) {
                        const float* t = Tri(i);
                        hits += RayTri(q, d.data(), t, t + 3, t + 6) ? 1 : 0;
                    }
                    continue;
                }
                stack[top++] = n.left, stack[top++] = n.right;
            }
            odd += hits & 1;
        }
        return odd;
    }
    static double SolidAngle(const float* q, const float* t) {
        double a[3], b[3], c[3];
        for (int k = 0; k < 3; ++k)
            a[k] = t[k] - q[k], b[k] = t[3 + k] - q[k], c[k] = t[6 + k] - q[k];
        const double la = std::sqrt(a[0] * a[0] + a[1] * a[1] + a[2] * a[2]), lb = std::sqrt(b[0] * b[0] + b[1] * b[1] + b[2] * b[2]),
                     lc = std::sqrt(c[0] * c[0] + c[1] * c[1] + c[2] * c[2]);
        const double det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
        const double ab = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], bc = b[0] * c[0] + b[1] * c[1] + b[2] * c[2], ca = c[0] * a[0] + c[1] * a[1] + c[2] * a[2];
        const double den = la * lb * lc + ab * lc + bc * la + ca * lb;
        return 2.0 * std::atan2(det, den);
    }
    // The same by connected piece (its tag), each triangle exactly.
    std::vector<double> ByPiece(const float* q) const {
        int most = 0;
        for (int g : tag)
            most = std::max(most, g);
        std::vector<double> w(static_cast<size_t>(most) + 1, 0.0);
        for (size_t t = 0; t < tag.size(); ++t)
            w[static_cast<size_t>(tag[t])] += SolidAngle(q, Tri(static_cast<int>(t))) * sign / (4.0 * 3.14159265358979);
        return w;
    }
    // How many times the surface goes round q (outward 1), far groups by their area vectors.
    double Winding(const float* q) const {
        if (nodes.empty())
            return 0.0;
        double w = 0.0;
        int stack[128], top = 0;
        stack[top++] = 0;
        while (top) {
            const Node& n = nodes[static_cast<size_t>(stack[--top])];
            float d[3];
            Sub(n.centre, q, d);
            const float d2 = Dot3(d, d), reach = 3.0f * n.radius;
            if (d2 > reach * reach && d2 > 1e-12f) {
                w += Dot3(d, n.normal) / (static_cast<double>(d2) * std::sqrt(static_cast<double>(d2)));
                continue;
            }
            if (n.left < 0) {
                for (int i = n.first; i < n.first + n.count; ++i)
                    w += SolidAngle(q, Tri(i));
                continue;
            }
            stack[top++] = n.left, stack[top++] = n.right;
        }
        return sign * w / (4.0 * 3.14159265358979);
    }
    bool NearBox(const float* q, float margin) const { return !nodes.empty() && BoxDist2(nodes[0], q) <= margin * margin; }

    // Whether q is inside (the winding past a half). Asked of a great many places, nearly all of them in the air: the box is cut in 3 mm cells, each looked
    // at once, when first asked of; in one with no triangle near and the winding at its middle under 0.35, every place is outside. HOLDSWEEP_EXACT=1: every
    // place by itself (the two agree on every hold looked at both ways: docs/research/holdsweep-1221.md).
    static constexpr float kCell = 0.003f;
    struct Cells {
        int n[3];
        std::unique_ptr<std::atomic<uint8_t>[]> s;  // 0 not looked at, 1 outside, 2 look at each place
    };
    std::shared_ptr<Cells> cells;
    void MakeCells() {
        static const bool exact = std::getenv("HOLDSWEEP_EXACT") != nullptr;
        cells.reset();
        if (nodes.empty() || exact)
            return;
        cells = std::make_shared<Cells>();
        size_t all = 1;
        for (int k = 0; k < 3; ++k)
            cells->n[k] = static_cast<int>((nodes[0].hi[k] - nodes[0].lo[k]) / kCell) + 1, all *= static_cast<size_t>(cells->n[k]);
        cells->s.reset(new std::atomic<uint8_t>[all]);
        for (size_t i = 0; i < all; ++i)
            cells->s[i].store(0, std::memory_order_relaxed);
    }
    bool In(const float* q, float margin = 0.0f) const {
        if (!NearBox(q, margin))
            return false;
        if (cells) {
            size_t at = 0;
            float mid[3];
            for (int k = 2; k >= 0; --k) {
                const int c = std::clamp(static_cast<int>((q[k] - nodes[0].lo[k]) / kCell), 0, cells->n[k] - 1);
                mid[k] = nodes[0].lo[k] + (static_cast<float>(c) + 0.5f) * kCell;
                at = at * static_cast<size_t>(cells->n[k]) + static_cast<size_t>(c);
            }
            uint8_t s = cells->s[at].load(std::memory_order_relaxed);
            if (!s) {
                constexpr float kReach = kCell * 0.95f;  // (past the cell's own corner, 0.87 of it, and margin)
                s = Nearest(mid, kReach) < kReach || Winding(mid) > 0.35 ? 2 : 1;
                cells->s[at].store(s, std::memory_order_relaxed);
            }
            if (s == 1)
                return false;
        }
        return Winding(q) > 0.5;
    }
};

inline void InvertRigid(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11]);
    std::memcpy(out, r, sizeof(r));
}
inline void Mul(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] += a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
inline void ApplyM(const float* m, const float* p, float* o) {
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
    std::memcpy(o, r, 12);
}
// The game's own turns (handmag.cpp): y, the lever's swing through (x a, z b); x, LidTurn through (y a, z b); z through (x a, y b).
inline void Turn(char axis, float radians, float a, float b, float* out) {
    const float c = std::cos(radians), s = std::sin(radians);
    if (axis == 'y') {
        const float m[12] = {c, 0, s, a - (c * a + s * b), 0, 1, 0, 0, -s, 0, c, b - (-s * a + c * b)};
        std::memcpy(out, m, sizeof(m));
    } else if (axis == 'x') {
        const float m[12] = {1, 0, 0, 0, 0, c, -s, a - (c * a - s * b), 0, s, c, b - (s * a + c * b)};
        std::memcpy(out, m, sizeof(m));
    } else {
        const float m[12] = {c, -s, 0, a - (c * a - s * b), s, c, 0, b - (s * a + c * b), 0, 0, 1, 0};
        std::memcpy(out, m, sizeof(m));
    }
}
inline constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
