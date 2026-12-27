// The tank's steel (src/cabinspace.h), judged by a plain look at every triangle with twice the figures: nothing of the tree or of the ball's own reckoning is
// used to judge it.
//   R   rays and the nearest face, in made-up rooms, a soup of triangles and the real tank
//   S   Slide: thousands of strokes in made-up rooms at 0.1 to 10 m/s and 36 to 120 pictures a second; every corner of its way and every straight between them
//       off every face; never further from the hand than it was; a still hand's ball at rest, touching what holds it
//   F   Follow: the same strokes; no picture's move longer than the hand's own and a small share; at rest with a still hand; back at the hand as it comes back
//   H   a hand that trembles: its ball doesn't, and stays where it is
//   G   Follow's glide, a hand deep behind a panel drawn along it: over a flat wall, bolts, a rib and a pipe, a box, round a table's edge, into a corner; pushed
//       square at a plate; put into a slit too narrow for it, out of which it grows by itself; let go of a hold
//   T   the time: a tree over 40,000 faces, strokes through it; no memory taken by any question
//   and the real tank: its tree, R, S, F and H
// Usage: cabinspacetest [the cabin's file] [more: so many times the strokes]. Without a file: the one named by CABIN_FILE, else the one in build\cabin; none
// there: the tank's part is skipped.
#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "../src/cabinspace.h"

// Every piece of memory taken, counted: a question to the steel takes none.
static size_t g_taken = 0;
void* operator new(size_t n) {
    ++g_taken;
    if (void* p = std::malloc(n ? n : 1))
        return p;
    throw std::bad_alloc();
}
void operator delete(void* p) noexcept { std::free(p); }
void operator delete(void* p, size_t) noexcept { std::free(p); }

namespace {

using cabin::V3;
using cabinspace::Ball;
using cabinspace::Hit;
using cabinspace::Space;

int g_checks = 0, g_failed = 0;
bool Check(bool good, const char* name, const char* format = "", ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks;
    if (!good)
        ++g_failed;
    printf(good ? "ok   %s%s%s\n" : "FAIL %s%s%s\n", name, *text ? ": " : "", text);
    fflush(stdout);
    return good;
}

// ---- numbers of its own

struct D {
    double x = 0.0, y = 0.0, z = 0.0;
};
D operator+(D a, D b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
D operator-(D a, D b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
D operator*(D a, double s) { return {a.x * s, a.y * s, a.z * s}; }
double Dot(D a, D b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
D Cross(D a, D b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
double Len(D a) { return std::sqrt(Dot(a, a)); }
D Unit(D a) { const double l = Len(a); return l > 1e-12 ? a * (1.0 / l) : D{0.0, 1.0, 0.0}; }
D Of(const V3& v) { return {v.x, v.y, v.z}; }
V3 To(D d) { V3 v; v.x = float(d.x), v.y = float(d.y), v.z = float(d.z); return v; }

uint64_t g_seed = 88172645463325252ull;
double Rand() {  // 0..1
    g_seed ^= g_seed << 13, g_seed ^= g_seed >> 7, g_seed ^= g_seed << 17;
    return double(g_seed >> 11) / 9007199254740992.0;
}
double Rand(double a, double b) { return a + (b - a) * Rand(); }
D AnyWay() {
    for (;;) {
        const D d = {Rand(-1, 1), Rand(-1, 1), Rand(-1, 1)};
        const double l = Len(d);
        if (l > 0.05 && l < 1.0)
            return d * (1.0 / l);
    }
}

struct Tri {
    D a, b, c, n;
    double least[3], most[3];
};
double SegPoint2(D p, D a, D b) {
    const D ab = b - a;
    const double l = Dot(ab, ab), t = l > 0.0 ? std::clamp(Dot(p - a, ab) / l, 0.0, 1.0) : 0.0;
    const D d = p - (a + ab * t);
    return Dot(d, d);
}
bool Over(D p, const Tri& t) {  // straight over the triangle: on the inner side of each edge
    return Dot(Cross(t.b - t.a, p - t.a), t.n) >= 0.0 && Dot(Cross(t.c - t.b, p - t.b), t.n) >= 0.0 && Dot(Cross(t.a - t.c, p - t.c), t.n) >= 0.0;
}
double Away2(D p, const Tri& t) {
    if (Over(p, t)) {
        const double h = Dot(p - t.a, t.n);
        return h * h;
    }
    return std::min(std::min(SegPoint2(p, t.a, t.b), SegPoint2(p, t.b, t.c)), SegPoint2(p, t.c, t.a));
}
double SegSeg2(D p, D q, D a, D b) {
    const D u = q - p, v = b - a, w = p - a;
    const double A = Dot(u, u), B = Dot(u, v), C = Dot(v, v), E = Dot(u, w), F = Dot(v, w), det = A * C - B * B;
    double best = std::min(std::min(SegPoint2(p, a, b), SegPoint2(q, a, b)), std::min(SegPoint2(a, p, q), SegPoint2(b, p, q)));
    if (det > 1e-18) {
        const double s = (B * F - C * E) / det, t = (A * F - B * E) / det;
        if (s >= 0.0 && s <= 1.0 && t >= 0.0 && t <= 1.0) {
            const D d = (p + u * s) - (a + v * t);
            best = std::min(best, Dot(d, d));
        }
    }
    return best;
}
bool Crosses(D p, D q, const Tri& t, double* at = nullptr) {
    const double h = Dot(p - t.a, t.n), k = Dot(q - t.a, t.n);
    if ((h > 0.0) == (k > 0.0) || h == k)
        return false;
    const double s = h / (h - k);
    if (at)
        *at = s;
    return Over(p + (q - p) * s, t);
}

struct Soup {
    std::vector<float> corner;
    std::vector<uint32_t> index;
    std::vector<Tri> tri;
    Space space;
    void Add(D a, D b, D c) {
        const uint32_t at = uint32_t(corner.size() / 3);
        for (const D& d : {a, b, c})
            corner.push_back(float(d.x)), corner.push_back(float(d.y)), corner.push_back(float(d.z));
        // Turned either way, as the game's are.
        const bool turned = Rand() < 0.5;
        index.push_back(at), index.push_back(at + (turned ? 2 : 1)), index.push_back(at + (turned ? 1 : 2));
    }
    // A flat piece from a along u and v, in so many by so many squares.
    void Flat(D a, D u, D v, int nu = 1, int nv = 1) {
        for (int i = 0; i < nu; ++i)
            for (int j = 0; j < nv; ++j) {
                const D p = a + u * (double(i) / nu) + v * (double(j) / nv), pu = u * (1.0 / nu), pv = v * (1.0 / nv);
                if ((i + j) & 1)
                    Add(p, p + pu, p + pv), Add(p + pu, p + pu + pv, p + pv);
                else
                    Add(p, p + pu, p + pu + pv), Add(p, p + pu + pv, p + pv);
            }
    }
    void Box(D least, D most, int cut = 1) {
        const D x = {most.x - least.x, 0, 0}, y = {0, most.y - least.y, 0}, z = {0, 0, most.z - least.z};
        Flat(least, x, y, cut, cut), Flat(least + z, x, y, cut, cut), Flat(least, x, z, cut, cut);
        Flat(least + y, x, z, cut, cut), Flat(least, y, z, cut, cut), Flat(least + x, y, z, cut, cut);
    }
    void Ball(D middle, double r, int rows) {
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < rows * 2; ++j) {
                const auto at = [&](int a, int b) {
                    const double v = 3.14159265358979 * a / rows, u = 3.14159265358979 * b / rows;
                    return middle + D{std::sin(v) * std::cos(u), std::cos(v), std::sin(v) * std::sin(u)} * r;
                };
                if (i)
                    Add(at(i, j), at(i, j + 1), at(i + 1, j));
                if (i + 1 < rows)
                    Add(at(i, j + 1), at(i + 1, j + 1), at(i + 1, j));
            }
    }
    void Pipe(D a, D b, double r, int round, int rows) {
        const D w = Unit(b - a), u = Unit(Cross(w, std::fabs(w.y) < 0.9 ? D{0, 1, 0} : D{1, 0, 0})), v = Cross(w, u);
        for (int i = 0; i < rows; ++i)
            for (int j = 0; j < round; ++j) {
                const auto at = [&](int k, int l) {
                    const double t = 6.28318530717959 * l / round;
                    return a + (b - a) * (double(k) / rows) + (u * std::cos(t) + v * std::sin(t)) * r;
                };
                Add(at(i, j), at(i + 1, j), at(i, j + 1)), Add(at(i, j + 1), at(i + 1, j), at(i + 1, j + 1));
            }
    }
    void Judge(D a, D b, D c) {
        Tri t = {a, b, c, Unit(Cross(b - a, c - a)), {}, {}};
        for (int i = 0; i < 3; ++i) {
            const auto v = [i](const D& d) { return i == 0 ? d.x : i == 1 ? d.y : d.z; };
            t.least[i] = std::min(std::min(v(a), v(b)), v(c)), t.most[i] = std::max(std::max(v(a), v(b)), v(c));
        }
        if (Len(Cross(b - a, c - a)) > 1e-14)
            tri.push_back(t);
    }
    bool Done() {
        const auto at = [this](uint32_t i) { return D{corner[index[i] * 3], corner[index[i] * 3 + 1], corner[index[i] * 3 + 2]}; };
        for (uint32_t i = 0; i < index.size(); i += 3)
            Judge(at(i), at(i + 1), at(i + 2));
        return space.Make(corner.data(), uint32_t(corner.size() / 3), index.data(), uint32_t(index.size()));
    }
    // The faces that can matter within `most` of the straight from p to q: all whose own box reaches into a cube round it, kept until a question leaves the cube
    // (all faces, looked at one by one, each time the cube is made: the only short cut in here).
    mutable std::vector<const Tri*> cube, whole;
    mutable D cubeAt;
    static constexpr double kCube = 0.30;
    const std::vector<const Tri*>& Within(D p, D q, double most) const {
        const D middle = (p + q) * 0.5;
        const double half[3] = {std::fabs(p.x - q.x) / 2 + most, std::fabs(p.y - q.y) / 2 + most, std::fabs(p.z - q.z) / 2 + most};
        if (std::max(std::max(half[0], half[1]), half[2]) >= kCube) {
            if (whole.size() != tri.size()) {
                whole.clear();
                for (const Tri& t : tri)
                    whole.push_back(&t);
            }
            return whole;
        }
        const D off = middle - cubeAt;
        if (cube.empty() || std::fabs(off.x) + half[0] > kCube || std::fabs(off.y) + half[1] > kCube || std::fabs(off.z) + half[2] > kCube) {
            cube.clear(), cubeAt = middle;
            const double at[3] = {middle.x, middle.y, middle.z};
            for (const Tri& t : tri) {
                bool in = true;
                for (int i = 0; i < 3; ++i)
                    in = in && t.least[i] <= at[i] + kCube && t.most[i] >= at[i] - kCube;
                if (in)
                    cube.push_back(&t);
            }
        }
        return cube;
    }
    // The nearest face within `most`, else most.
    double Away(D p, double most) const {
        double best = most * most;
        const double q[3] = {p.x, p.y, p.z};
        for (const Tri* one : Within(p, p, most)) {
            const Tri& t = *one;
            double box = 0.0;
            for (int i = 0; i < 3; ++i) {
                const double d = std::max(std::max(t.least[i] - q[i], q[i] - t.most[i]), 0.0);
                box += d * d;
            }
            if (box < best)
                best = std::min(best, Away2(p, t));
        }
        return std::sqrt(best);
    }
    // ... of a straight way from p to q; 0 if it goes through one.
    double AwayOnWay(D p, D q, double most) const {
        double best = most * most;
        const double l[3] = {std::min(p.x, q.x), std::min(p.y, q.y), std::min(p.z, q.z)}, m[3] = {std::max(p.x, q.x), std::max(p.y, q.y), std::max(p.z, q.z)};
        for (const Tri* one : Within(p, q, most)) {
            const Tri& t = *one;
            double box = 0.0;
            for (int i = 0; i < 3; ++i) {
                const double d = std::max(std::max(t.least[i] - m[i], l[i] - t.most[i]), 0.0);
                box += d * d;
            }
            if (box >= best)
                continue;
            if (Crosses(p, q, t))
                return 0.0;
            best = std::min(best, std::min(Away2(p, t), Away2(q, t)));
            best = std::min(best, std::min(SegSeg2(p, q, t.a, t.b), std::min(SegSeg2(p, q, t.b, t.c), SegSeg2(p, q, t.c, t.a))));
        }
        return std::sqrt(best);
    }
    double Ray(D p, D way, double most, const Tri** met = nullptr) const {
        double best = most;
        for (const Tri& t : tri) {
            double s = 0.0;
            if (Crosses(p, p + way * most, t, &s) && s * most < best) {
                best = s * most;
                if (met)
                    *met = &t;
            }
        }
        return best;
    }
};

// ---- the rooms

void Room(Soup& s, double half, int cut) { s.Box({-half, -half, -half}, {half, half, half}, cut); }

// A panel as the tank has them: a wall with bolts' heads, a rib, a box and a pipe before it.
void Panel(Soup& s) {
    s.Flat({-0.6, -0.4, 0.0}, {1.2, 0, 0}, {0, 0.8, 0}, 24, 16);
    for (int i = 0; i < 7; ++i)
        s.Pipe({-0.45 + 0.15 * i, 0.0, 0.0}, {-0.45 + 0.15 * i, 0.0, 0.012}, 0.012, 6, 1), s.Flat({-0.4584 + 0.15 * i, -0.0084, 0.012}, {0.0168, 0, 0}, {0, 0.0168, 0});
    s.Box({-0.6, 0.15, -0.002}, {0.6, 0.17, 0.02});
    s.Box({-0.2, -0.3, 0.0}, {0.0, -0.18, 0.06}, 3);
    s.Pipe({-0.6, -0.1, 0.03}, {0.6, -0.1, 0.03}, 0.012, 10, 12);
}

struct Named {
    const char* name;
    Soup soup;
    D from, to;  // the box its strokes begin in
    bool closed = false;
};
std::vector<Named> g_rooms;

void MakeRooms() {
    g_rooms.reserve(16);
    const auto add = [](const char* name, D from, D to, bool closed) -> Soup& {
        g_rooms.push_back({name, {}, from, to, closed});
        return g_rooms.back().soup;
    };
    Room(add("a box", {-0.3, -0.3, -0.3}, {0.3, 0.3, 0.3}, true), 0.45, 1);
    Room(add("a box of small faces", {-0.3, -0.3, -0.3}, {0.3, 0.3, 0.3}, true), 0.45, 18);
    {
        Soup& s = add("a thin plate across a box", {-0.3, 0.12, -0.3}, {0.3, 0.3, 0.3}, true);
        Room(s, 0.45, 2), s.Flat({-0.45, 0, -0.45}, {0.9, 0, 0}, {0, 0, 0.9}, 5, 5);
    }
    {
        Soup& s = add("a plate's edges, a post, a box in a box", {-0.35, -0.35, -0.35}, {0.35, 0.35, 0.35}, true);
        Room(s, 0.45, 3), s.Box({-0.15, -0.002, -0.2}, {0.2, 0.0, 0.2}, 4), s.Box({0.25, -0.45, 0.1}, {0.28, 0.45, 0.13}), s.Box({-0.45, -0.45, -0.45}, {-0.2, -0.25, 0.0}, 2);
    }
    {
        Soup& s = add("a slit and two plates", {-0.35, 0.2, -0.35}, {0.35, 0.35, 0.35}, true);
        Room(s, 0.45, 2);
        s.Box({-0.45, -0.3, -0.45}, {-0.01, 0.05, 0.45}, 3), s.Box({0.02, -0.3, -0.45}, {0.2, 0.05, 0.45}, 3);  // a slit 3 cm wide
        s.Flat({0.30, -0.3, -0.45}, {0, 0.35, 0}, {0, 0, 0.9}, 3, 3);                                       // one 10 cm wide beside it
    }
    {
        Soup& s = add("a ball of faces in a ball of faces", {-0.6, -0.6, -0.6}, {0.6, 0.6, 0.6}, true);
        s.Ball({0, 0, 0}, 0.7, 24), s.Ball({0.1, 0.05, 0}, 0.18, 16);
    }
    {
        Soup& s = add("a panel with bolts, ribs, a pipe", {-0.5, -0.35, 0.14}, {0.5, 0.35, 0.35}, true);
        Panel(s), s.Box({-0.6, -0.4, -0.0005}, {0.6, 0.4, 0.5}, 3);
    }
    {
        Soup& s = add("a soup of faces in a box", {-0.4, -0.4, -0.4}, {0.4, 0.4, 0.4}, true);
        Room(s, 0.45, 2);
        for (int i = 0; i < 260; ++i) {
            const D a = {Rand(-0.45, 0.45), Rand(-0.45, 0.45), Rand(-0.45, 0.45)};
            s.Add(a, a + AnyWay() * Rand(0.01, 0.1), a + AnyWay() * Rand(0.01, 0.1));
        }
    }
    {
        // Cracks of a tenth of a millimetre, faces twice, one within the other, needles.
        Soup& s = add("a box with cracks and doubled faces", {-0.3, -0.3, -0.3}, {0.3, 0.3, 0.3}, true);
        for (int i = 0; i < 9; ++i)
            for (int j = 0; j < 9; ++j)
                for (int side = 0; side < 2; ++side) {
                    const double e = 0.45 * (side ? 1 : -1), u = -0.45 + 0.1 * i, v = -0.45 + 0.1 * j, w = 0.0999;
                    s.Flat({u, v, e}, {w, 0, 0}, {0, w, 0}), s.Flat({u, e, v}, {w, 0, 0}, {0, 0, w}), s.Flat({e, u, v}, {0, w, 0}, {0, 0, w});
                    if ((i + j) % 3 == 0)
                        s.Flat({u, v, e}, {w, 0, 0}, {0, w, 0}), s.Flat({u + 0.02, e, v + 0.02}, {0.03, 0, 0}, {0, 0, 0.03});
                    s.Add({u, v, e}, {u + w, v + w, e}, {u + w + 1e-5, v + w, e});
                }
    }
    for (Named& r : g_rooms)
        if (!r.soup.Done())
            Check(false, "a room made", "%s", r.name);
}

bool FreePlace(const Soup& s, D from, D to, double r, D& at) {
    for (int k = 0; k < 400; ++k) {
        at = {Rand(from.x, to.x), Rand(from.y, to.y), Rand(from.z, to.z)};
        if (s.Away(at, r + 0.002) >= r + 0.001)
            return true;
    }
    return false;
}

// ---- R

void Rays(const char* name, const Soup& s, D from, D to, int count) {
    int wrongRay = 0, wrongNear = 0, wrongSide = 0, wrongNormal = 0, met = 0;
    double worst = 0.0;
    for (int k = 0; k < count; ++k) {
        const D p = {Rand(from.x, to.x), Rand(from.y, to.y), Rand(from.z, to.z)};
        D way = AnyWay();
        if (k % 7 == 0)
            way = k % 3 == 0 ? D{1, 0, 0} : k % 3 == 1 ? D{0, -1, 0} : D{0, 0, 1};
        const V3 fp = To(p), fw = To(way);
        const double most = Rand(0.05, 3.0);
        Hit hit;
        const Tri* t = nullptr;
        const double there = s.Ray(Of(fp), Unit(Of(fw)), most, &t);
        const bool any = s.space.Ray(fp, fw, float(most), hit);
        met += t != nullptr;
        // At an edge one of the two may just miss it: only a face missed that no hair's shift explains is wrong.
        if (any != (t != nullptr) || (any && std::fabs(hit.away - there) > 2e-5)) {
            bool hair = false;
            for (int j = 0; j < 24 && !hair; ++j) {
                const D q = Of(fp) + AnyWay() * 2e-5;
                const Tri* u = nullptr;
                const double d = s.Ray(q, Unit(Of(fw)), most, &u);
                hair = (any && u && std::fabs(hit.away - d) < 1e-4) || (!any && !u);
            }
            wrongRay += !hair;
        } else if (any) {
            wrongSide += Dot(Of(hit.normal), way) > 1e-6 || Len(Of(hit.at) - (Of(fp) + Unit(Of(fw)) * hit.away)) > 1e-5;
            wrongNormal += std::fabs(std::fabs(Dot(Of(hit.normal), t->n)) - 1.0) > 1e-3 && std::fabs(hit.away - there) > 1e-6;
        }
        const double reach = Rand(0.01, 0.6), away = s.Away(Of(fp), reach);
        const bool close = s.space.Near(fp, float(reach), hit);
        if (close != (away < reach) && std::fabs(away - reach) > 1e-6)
            ++wrongNear;
        else if (close) {
            worst = std::max(worst, std::fabs(hit.away - away));
            wrongNear += std::fabs(hit.away - away) > 2e-6 || std::fabs(Len(Of(hit.at) - Of(fp)) - away) > 2e-6;
            wrongSide += Dot(Of(hit.normal), Of(fp) - Of(hit.at)) < -1e-6;
        }
    }
    char line[96];
    snprintf(line, sizeof(line), "R %s", name);
    Check(!wrongRay && !wrongNear && !wrongSide && !wrongNormal && met > count / 20, line,
          "%d rays (%d met something) and nearest faces, %zu triangles: wrong %d, %d, side %d, normal %d; the nearest off by %.4f mm at the most", count, met,
          s.tri.size(), wrongRay, wrongNear, wrongSide, wrongNormal, worst * 1000.0);
}

// ---- a hand's strokes

struct Stroke {
    D at, way, bend;
    double speed, turn;
    int out, still, back;  // pictures: away, still, and the same way back
    double step;
    std::vector<D> hand;
};
Stroke NewStroke(D at, double speed, double rate, double length) {
    Stroke s;
    s.at = at, s.way = AnyWay(), s.bend = AnyWay(), s.speed = speed, s.turn = Rand(0.0, 5.0), s.step = 1.0 / rate;
    s.out = std::clamp(int(length / speed * rate), 2, 260), s.back = s.out;
    s.still = 60 + int(1.5 * rate);  // (long enough to find a way round something, and be there)
    D p = at, w = s.way;
    s.hand.push_back(p);
    for (int k = 0; k < s.out; ++k) {
        w = Unit(w + s.bend * (s.turn * s.speed * s.step));
        p = p + w * (speed * s.step);
        s.hand.push_back(p);
    }
    for (int k = 0; k < s.still; ++k)
        s.hand.push_back(p);
    for (int k = s.out - 1; k >= 0; --k)
        s.hand.push_back(s.hand[k]);
    for (int k = 0; k < int(1.0 * rate); ++k)
        s.hand.push_back(s.hand[0]);
    return s;
}

size_t g_tookMemory = 0;  // by all questions of all strokes
struct Result {
    int strokes = 0, pictures = 0, held = 0, notBack = 0, restless = 0, hovering = 0, further = 0;
    double deepest = 0.0, onWay = 0.0, over = 0.0, hover = 0.0, tremble = 0.0, creep = 0.0;
    double time = 0.0, slowest = 0.0;
    D worstAt;
};

double g_perTick = 0.0;
double Now() {
    LARGE_INTEGER t, f;
    if (g_perTick == 0.0)
        QueryPerformanceFrequency(&f), g_perTick = 1.0 / double(f.QuadPart);
    QueryPerformanceCounter(&t);
    return double(t.QuadPart) * g_perTick;
}

// One stroke by Slide or Follow, every picture judged. ways: the straights between the corners of Slide's way too.
void Run(const Soup& s, const Stroke& k, double r, bool follow, bool ways, Result& out) {
    V3 ball = To(k.hand[0]);
    Ball b;
    b.at = b.hand = ball, b.radius = float(r), b.known = true;
    D before = Of(ball), handBefore = k.hand[0];
    int quiet = 0;
    ++out.strokes;
    bool notBack = true;
    for (size_t i = 1; i < k.hand.size(); ++i) {
        const V3 hand = To(k.hand[i]);
        const size_t taken = g_taken;
        const double t0 = Now();
        const V3 next = follow ? s.space.Follow(b, hand, float(r), float(k.step)) : s.space.Slide(ball, hand, float(r));
        const double took = Now() - t0;
        g_tookMemory += g_taken - taken;
        out.time += took, out.slowest = std::max(out.slowest, took), ++out.pictures;
        const D p = Of(next);
        const double moved = Len(p - before), hisOwn = Len(k.hand[i] - handBefore);
        // Off every face, there and on its way.
        double away = s.Away(p, r + 0.02);
        if (r - away > out.deepest)
            out.deepest = r - away, out.worstAt = p;
        if (ways && !follow && moved > 1e-6) {
            V3 corner[40];
            const int n = s.space.Way(ball, hand, float(r), corner, 40);
            for (int c = 0; c + 1 < n; ++c)
                out.onWay = std::max(out.onWay, r - s.AwayOnWay(Of(corner[c]), Of(corner[c + 1]), r + 0.001));
            if (n < 1 || Len(Of(corner[n - 1]) - p) > 1e-6)
                out.onWay = 1.0;
        }
        if (follow) {
            out.over = std::max(out.over, moved - 1.1 * hisOwn - 2.5 * k.step);
        } else {
            out.further += Len(p - Of(hand)) > Len(before - Of(hand)) + 1e-6;
        }
        const double lack = Len(p - Of(hand));
        const bool stillNow = hisOwn < 1e-9;
        quiet = stillNow ? quiet + 1 : 0;
        if (int(i) == k.out + k.still) {
            // The hand has been still for a while: is the ball at rest, and does it touch what holds it?
            out.tremble = std::max(out.tremble, moved);
            out.restless += moved > 1e-5;
            if (lack > 0.001) {
                ++out.held;
                const double air = s.Away(p, r + 0.05) - r;
                out.hover = std::max(out.hover, air);
                out.hovering += air > 0.0005;
            }
        }
        if (int(i) > k.out + k.still + k.back && lack < 1e-5)
            notBack = false;
        ball = next, before = p, handBefore = k.hand[i];
    }
    out.notBack += notBack;
}

const double kSpeeds[] = {0.1, 0.3, 1.0, 3.0, 10.0};
const double kRates[] = {36.0, 72.0, 120.0};

void Strokes(const Named& room, int count, bool follow) {
    Result out;
    for (int k = 0; k < count; ++k) {
        const double r = Rand(0.02, 0.12), speed = kSpeeds[k % 5], rate = kRates[(k / 5) % 3];
        D at;
        if (!FreePlace(room.soup, room.from, room.to, r, at))
            continue;
        Run(room.soup, NewStroke(at, speed, rate, Rand(0.2, 0.9)), r, follow, true, out);
    }
    char line[96], what[200];
    snprintf(line, sizeof(line), "%s %s", follow ? "F" : "S", room.name);
    snprintf(what, sizeof(what), "%d strokes, %d pictures, held %d: deepest %.3f mm, not at rest %d (%.4f mm), over what holds it %.3f mm, not back %d",
             out.strokes, out.pictures, out.held, std::max(out.deepest, 0.0) * 1000, out.restless, out.tremble * 1000, out.hover * 1000, out.notBack);
    // (Slide alone knows no way back out of a pocket: it only never gets further from the hand. Follow has to be back.)
    const bool quick = out.time / out.pictures < 60e-6;
    if (follow)
        Check(out.strokes > count / 2 && out.deepest < 0.0005 && out.over < 0.0005 && !out.restless && !out.hovering && !out.notBack && quick, line,
              "%s, past the hand's own move %.2f mm; %.1f us (slowest %.0f)", what, std::max(out.over, 0.0) * 1000, out.time / out.pictures * 1e6, out.slowest * 1e6);
    else
        Check(out.strokes > count / 2 && out.deepest < 0.0005 && out.onWay < 0.0005 && !out.further && !out.restless && !out.hovering && quick, line,
              "%s, on its way %.3f mm, further from the hand %d; %.1f us (slowest %.0f)", what, std::max(out.onWay, 0.0) * 1000, out.further, out.time / out.pictures * 1e6,
              out.slowest * 1e6);
}

// A real hand is never quite still. Held where it is by the steel its ball mustn't tremble more than the hand does, nor wander off, from one dent to the next.
void Trembles(const Named& room, int count) {
    constexpr double kBy = 0.0003;
    int held = 0, wandered = 0;
    double furthest = 0.0, longest = 0.0;
    for (int k = 0; k < count; ++k) {
        const double r = k & 1 ? 0.04 : 0.032, rate = kRates[k % 3];
        D at;
        if (!FreePlace(room.soup, room.from, room.to, r, at))
            continue;
        const Stroke stroke = NewStroke(at, 1.0, rate, Rand(0.2, 0.9));
        Ball b;
        b.at = b.hand = To(at), b.radius = float(r), b.known = true;
        for (int i = 1; i <= stroke.out; ++i)
            room.soup.space.Follow(b, To(stroke.hand[i]), float(r), float(stroke.step));
        const D there = stroke.hand[stroke.out];
        const int settled = int(2.0 * rate);
        D from = there, before = there;
        double off = 0.0, move = 0.0;
        for (int i = 0; i <= settled + int(3.0 * rate); ++i) {
            const D now = Of(room.soup.space.Follow(b, To(there + D{Rand(-kBy, kBy), Rand(-kBy, kBy), Rand(-kBy, kBy)}), float(r), float(stroke.step)));
            if (i == settled)
                from = now;
            if (i > settled)
                off = std::max(off, Len(now - from)), move = std::max(move, Len(now - before));
            before = now;
        }
        if (Len(before - there) < 0.003)
            continue;  // free, or as good as that
        ++held, wandered += off > 0.002, furthest = std::max(furthest, off), longest = std::max(longest, move);
    }
    char line[96];
    snprintf(line, sizeof(line), "H %s", room.name);
    Check(!wandered && longest < 0.002, line,
          "%d hands held off, trembling by %.1f mm for 3 s: a ball moved %.2f mm in a picture and got %.2f mm from its place at the most (%d more than 2 mm)", held,
          kBy * 1000, longest * 1000, furthest * 1000, wandered);
}

// ---- gliding: a hand so deep behind a panel, drawn along it

struct Glide {
    double lag = 0.0, last = 0.0, leap = 0.0, over = 0.0, hover = 0.0, deepest = 0.0, stall = 0.0, back = 0.0;
};
// From `a` to `b` (both beyond the surface) at `speed`; begun at `begin`, free, and gone in from there straight to a; then out again. The way from a to b is the
// one that counts for how far the ball lags behind.
Glide Along(const Soup& s, D begin, D a, D b, double speed, double rate, double r) {
    Glide g;
    std::vector<D> hand;
    const auto to = [&](D p, D q, double v) {
        const int n = std::max(1, int(Len(q - p) / v * rate + 0.5));
        for (int i = 1; i <= n; ++i)
            hand.push_back(p + (q - p) * (double(i) / n));
    };
    to(begin, a, 0.8);
    const size_t first = hand.size();
    to(a, b, speed);
    const size_t last = hand.size();
    for (int i = 0; i < int(0.5 * rate); ++i)
        hand.push_back(b);
    const size_t still = hand.size();
    to(b, b + (begin - a), 0.8);
    for (int i = 0; i < int(0.5 * rate); ++i)
        hand.push_back(hand.back());
    Ball ball;
    ball.at = ball.hand = To(begin), ball.radius = float(r), ball.known = true;
    D before = begin, handBefore = begin;
    const D way = Unit(b - a);
    double stuck = 0.0;
    for (size_t i = 0; i < hand.size(); ++i) {
        const D at = Of(s.space.Follow(ball, To(hand[i]), float(r), float(1.0 / rate)));
        const double moved = Len(at - before), own = Len(hand[i] - handBefore), away = s.Away(at, r + 0.05);
        g.deepest = std::max(g.deepest, r - away), g.over = std::max(g.over, moved - 1.1 * own - 2.5 / rate);
        if (i >= first && i < still) {
            g.last = std::fabs(Dot(hand[i] - at, way)), g.hover = std::max(g.hover, away - r);
            if (i < last)
                g.lag = std::max(g.lag, g.last), g.leap = std::max(g.leap, moved - own);
            stuck = i < last && Dot(at - before, way) < 0.1 * own ? stuck + own : 0.0;
            g.stall = std::max(g.stall, stuck);
        }
        before = at, handBefore = hand[i];
    }
    g.back = Len(before - hand.back());
    return g;
}

void Glides() {
    Soup flat, panel, table;
    flat.Flat({-0.6, -0.4, 0.0}, {1.2, 0, 0}, {0, 0.8, 0}, 24, 16), flat.Done();
    Panel(panel), panel.Done();
    table.Box({-0.6, -0.4, -0.03}, {0.0, 0.4, 0.0}, 6), table.Done();
    // What is asked of each, in millimetres: how far behind the hand the ball may be on the way, and how far at its end; and how much further than the hand it may
    // go in one picture (nothing for the eye to see on a smooth wall; round a box the catching up). Before a thing that stands out by as much as the ball is big
    // it may hang while the hand goes on by 20 cm, or for a quarter of a second, and is over it then.
    const struct {
        const char* name;
        const Soup& soup;
        D a, b;
        double lag, last, leap;
        bool hangs;
    } ways[] = {{"G a flat wall of many faces", flat, {-0.5, 0.0, 0}, {0.5, 0.0, 0}, 1, 1, 1, false},
                {"G bolts' heads", panel, {-0.5, 0.0, 0}, {0.5, 0.0, 0}, 30, 30, 15, false},
                {"G a rib and a pipe before the wall", panel, {0.3, 0.3, 0}, {0.3, -0.3, 0}, 250, 80, 40, true},
                {"G a box 6 cm high", panel, {-0.35, -0.24, 0}, {0.15, -0.24, 0}, 250, 60, 40, true},
                {"G round a table's edge", table, {-0.3, 0.02, 0}, {0.2, 0.02, 0}, 90, 1, 40, true}};
    for (const auto& w : ways) {
        Glide all;
        double longest = 0.0;
        int hung = 0;
        for (const double depth : {0.02, 0.06, 0.15})
            for (const double speed : {0.1, 0.5, 2.0})
                for (const double r : {0.032, 0.040, 0.08}) {  // (the toy's, a hand's, a large one)
                    const D in = {0, 0, -depth}, begin = w.a + D{0, 0, 0.12};
                    const Glide g = Along(w.soup, begin, w.a + in, w.b + in, speed, 72, r);
                    for (double Glide::*m : {&Glide::lag, &Glide::last, &Glide::leap, &Glide::over, &Glide::hover, &Glide::deepest, &Glide::stall, &Glide::back})
                        all.*m = std::max(all.*m, g.*m);
                    if (g.stall > (w.hangs ? 0.20 : 0.005) && g.stall / speed > (w.hangs ? 0.25 : 0.0))
                        ++hung;
                    longest = std::max(longest, g.stall / speed);
                }
        const bool good = all.lag * 1000 < w.lag && all.last * 1000 < w.last && all.leap * 1000 < w.leap && !hung;
        Check(good && all.deepest < 0.0005 && all.over < 0.0005 && all.back < 1e-5, w.name,
              "27 ways, 2 to 15 cm deep: behind the hand by %.1f mm on the way, %.1f at its end; hung for %.1f mm of the hand's way or %.2f s at the most (%d too long); "
              "a picture's move longer than the hand's by %.1f; deepest %.3f, back at the hand to %.3f",
              all.lag * 1000, all.last * 1000, all.stall * 1000, longest, hung, all.leap * 1000, all.deepest * 1000, all.back * 1000);
    }

    // Into a room's corner, and up along it: at rest there against both walls.
    Soup room;
    Room(room, 0.45, 6), room.Done();
    Ball ball;
    ball.at = ball.hand = To({0.2, 0, 0.2}), ball.radius = 0.06f, ball.known = true;
    double wall = 0.0, off = 0.0, tremble = 0.0;
    for (int i = 1; i <= 200; ++i) {
        const double t = std::min(i / 40.0, 1.0), up = std::clamp((i - 60) / 80.0, 0.0, 1.0);
        const D before = Of(ball.at), at = Of(room.space.Follow(ball, To({0.2 + 0.4 * t, 0.3 * up, 0.2 + 0.45 * t}), 0.06f, 1.0f / 72));
        if (i > 48)
            wall = std::max({wall, std::fabs(at.x - 0.39), std::fabs(at.z - 0.39)});
        if (i > 60)
            off = std::max(off, std::fabs(at.y - 0.3 * up));
        if (i > 145)
            tremble = std::max(tremble, Len(at - before));
    }
    Check(wall < 0.0005 && off < 0.001 && tremble < 1e-6, "G into a corner and up along it",
          "off the two walls by %.3f mm, off the hand's height by %.3f, still to %.4f mm", wall * 1000, off * 1000, tremble * 1000);

    // Pushed square at a plate 40 cm wide, to 30 cm behind it, and held there: the ball stays before the plate's middle, it doesn't slip round the edge.
    Soup plate;
    plate.Flat({-0.2, -0.2, 0.0}, {0.4, 0, 0}, {0, 0.4, 0}, 8, 8), plate.Done();
    double aside = 0.0, behind = 1.0;
    for (const double speed : {0.2, 1.0, 4.0})
        for (const double r : {0.032, 0.040, 0.08}) {
            Ball b;
            b.at = b.hand = To({0.01, 0.02, 0.2}), b.radius = float(r), b.known = true;
            const int in = std::max(1, int(0.5 / speed * 72));
            for (int i = 1; i <= in + 180; ++i) {
                const D now = Of(plate.space.Follow(b, To({0.01, 0.02, 0.2 - 0.5 * std::min(double(i) / in, 1.0)}), float(r), 1.0f / 72));
                aside = std::max({aside, std::fabs(now.x - 0.01), std::fabs(now.y - 0.02)}), behind = std::min(behind, now.z - r);
            }
        }
    Check(aside < 0.001 && behind > 0.0, "G pushed square at a plate", "9 ways: aside by %.3f mm at the most, never nearer than its size and %.3f mm",
          aside * 1000, behind * 1000);

    // Put into a slit 6 cm wide with a ball of 9: as big as fits, and on the way out it grows to its own size, no quicker than the eye can follow.
    Soup slit;
    slit.Flat({-0.4, -0.4, -0.03}, {0.4, 0, 0}, {0, 0.8, 0}, 5, 5), slit.Flat({-0.4, -0.4, 0.03}, {0.4, 0, 0}, {0, 0.8, 0}, 5, 5), slit.Done();
    Ball put;
    put.at = put.hand = To({-0.25, 0.01, 0.012}), put.known = true;
    double deep = 0.0, most = 0.0, quickest = 0.0, over = 0.0;
    float size = 0.0f;
    D at;
    for (int i = 0; i <= 160; ++i) {
        const D hand = {-0.25 + 0.5 * std::clamp((i - 30) / 72.0, 0.0, 1.0), 0.01, 0.012};
        const D before = Of(put.at);
        const float was = put.radius;
        at = Of(slit.space.Follow(put, To(hand), 0.045f, 1.0f / 72));
        deep = std::max(deep, put.radius - slit.Away(at, 0.2));
        if (i > 1)
            quickest = std::max(quickest, double(put.radius - was) * 72), over = std::max(over, Len(at - before) - 1.1 * 0.5 / 72 - 2.5 / 72);
        if (i <= 30)
            most = std::max(most, double(put.radius));
        size = put.radius;
    }
    Check(deep < 0.0005 && most > 0.02 && most < 0.0305 && quickest < 1.0 && over < 0.0005 && size == 0.045f && Len(at - D{0.25, 0.01, 0.012}) < 1e-5,
          "G out of a slit too narrow for it", "%.1f mm big in it, grown by %.2f m/s at the most, its own size again and at the hand; deepest %.3f mm", most * 1000,
          quickest, deep * 1000);

    // Let go of a hold 40 cm from the hand: it comes by itself, at once and no quicker than told, and is there.
    Ball loose;
    loose.at = To({-0.2, 0.1, 0.2}), loose.hand = To({0.2, 0.1, 0.2}), loose.radius = 0.045f, loose.known = true;
    double longest = 0.0;
    int there = 0;
    for (int i = 1; i <= 72; ++i) {
        const D before = Of(loose.at), now = Of(room.space.Follow(loose, loose.hand, 0.045f, 1.0f / 72));
        longest = std::max(longest, Len(now - before));
        if (!there && Len(now - D{0.2, 0.1, 0.2}) < 1e-5)
            there = i;
    }
    Check(there > 0 && there <= 60 && longest < 2.5 / 72 + 0.0005, "G let go of a hold", "at the hand after %d pictures, the longest move %.1f mm", there, longest * 1000);
}

// ---- the time

void Times() {
    Soup s;
    Room(s, 0.45, 58), s.Done();
    double best = 1e9;
    for (int k = 0; k < 4; ++k) {
        const double t0 = Now();
        s.space.Make(s.corner.data(), uint32_t(s.corner.size() / 3), s.index.data(), uint32_t(s.index.size()));
        best = std::min(best, Now() - t0);
    }
    Result slide, follow;
    for (int k = 0; k < 120; ++k) {
        const double r = k & 2 ? 0.04 : 0.032;  // (as large as they are in the cabin)
        D at;
        if (FreePlace(s, {-0.3, -0.3, -0.3}, {0.3, 0.3, 0.3}, r, at))
            Run(s, NewStroke(at, kSpeeds[k % 5], 72, Rand(0.2, 0.6)), r, k & 1, false, k & 1 ? follow : slide);
    }
    const double one = slide.time / slide.pictures * 1e6, two = follow.time / follow.pictures * 1e6;
    Check(s.tri.size() > 40000 && best < 0.1 && one < 60 && two < 60, "T a tree over 40,000 faces, and strokes through it",
          "%zu faces, made in %.1f ms; Slide %.1f us, Follow %.1f us", s.tri.size(), best * 1000, one, two);
}

// ---- the real tank

std::vector<uint8_t> ReadFile(const char* name) {
    std::vector<uint8_t> out;
    if (FILE* f = name && *name ? fopen(name, "rb") : nullptr) {
        fseek(f, 0, SEEK_END);
        const long size = ftell(f);
        fseek(f, 0, SEEK_SET);
        out.resize(size > 0 ? size : 0);
        if (fread(out.data(), 1, out.size(), f) != out.size())
            out.clear();
        fclose(f);
    }
    return out;
}
std::vector<uint8_t> CabinFile(const char* given) {
    if (given)
        return ReadFile(given);
    if (const char* named = getenv("CABIN_FILE"); named && *named)
        return ReadFile(named);
    WIN32_FIND_DATAA found{};
    const HANDLE h = FindFirstFileA("build\\cabin\\*.bin", &found);
    if (h == INVALID_HANDLE_VALUE)
        return {};
    FindClose(h);
    return ReadFile((std::string("build\\cabin\\") + found.cFileName).c_str());
}

bool Tank(const char* given, Soup& s) {
    const std::vector<uint8_t> file = CabinFile(given);
    if (file.empty())
        return printf("SKIP the real tank: no cabin file\n"), false;
    if (!cabinfile::Good(file.data(), uint32_t(file.size())))
        return Check(false, "T the file", "not a good one"), false;
    cabinfile::View v;
    v.base = reinterpret_cast<const char*>(file.data());
    const cabinfile::Mesh* m = v.mesh("tank");
    if (!m)
        return Check(false, "T the file", "no tank in it"), false;
    const auto at = [&](uint32_t i) { const float* f = v.vertices(*m)[v.indices(*m)[i]].at; return D{f[0], f[1], f[2]}; };
    for (uint32_t i = 0; i + 2 < m->indexCount; i += 3)
        s.Judge(at(i), at(i + 1), at(i + 2));
    double best = 1e9;
    for (int k = 0; k < 5; ++k) {
        const double t0 = Now();
        s.space.Make(v);
        best = std::min(best, Now() - t0);
    }
    return Check(s.space.Ready() && best < 0.1, "T the tree", "%u triangles (%zu with a face), made in %.1f ms", m->indexCount / 3, s.tri.size(), best * 1000);
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IOLBF, 1024);
    const int more = argc > 2 ? std::max(1, atoi(argv[2])) : 1;
    MakeRooms();
    for (const Named& r : g_rooms)
        Rays(r.name, r.soup, {-0.8, -0.8, -0.8}, {0.8, 0.8, 0.8}, 3000);
    for (const Named& r : g_rooms)
        Strokes(r, 100 * more, false), Strokes(r, 100 * more, true), Trembles(r, 40 * more);
    Glides();
    Times();
    Named tank = {"the real tank", {}, {0.45, 1.6, -0.1}, {1.15, 2.4, 0.75}};
    if (Tank(argc > 1 ? argv[1] : nullptr, tank.soup)) {
        Rays(tank.name, tank.soup, {-1.0, 0.3, -1.2}, {1.2, 2.5, 1.3}, 2000);
        Strokes(tank, 400 * more, false), Strokes(tank, 400 * more, true), Trembles(tank, 200 * more);
    }
    Check(!g_tookMemory, "T no question took any memory", "%zu pieces", g_tookMemory);
    printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
