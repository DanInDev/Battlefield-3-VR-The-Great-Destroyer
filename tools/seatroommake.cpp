// Makes the tables of src/seatroomtables.h: how much room a vehicle's own mesh leaves the eyes about a seat (src/seatroom.h, docs/research/seat-rooms.md).
//
//   seatroommake make <mesh.tri> <Name> "<the log's name>" <seat x y z> <half> <out.txt> [-section]...
//     the Room's text appended to out.txt: its walls, within a box of `half` metres each way about the seat's eye
//   seatroommake check <mesh.tri> <Name> <seat x y z> <how many> [-section]...
//     random heads up to 60 cm from the seat put through seatroom::Hold: the eyes' least distance from the mesh, and whether any of it lies nearer than the
//     near plane's piece in the picture (a cut), in pictures of 90 to 116 degrees
//   seatroommake near <mesh.tri> <x y z> [-section]...
//     how near each section of the mesh is, and what each way out from there meets
//
// mesh.tri is what tools/meshtris.py writes out of the game's own files: a triangle's nine numbers, its section, its part. -N leaves section N out (what
// isn't glass, metal or cloth there: the helmet's sight, the shadow's own copy).

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <thread>
#include <vector>

#include "../src/seatroom.h"
#include "../src/seatroomtables.h"

namespace {

struct V {
    float x, y, z;
};
V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
float Dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
V Cross(V a, V b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }
float Length(V a) { return std::sqrt(Dot(a, a)); }
struct Tri {
    V a, b, c;
    int section, part;
};
static_assert(sizeof(Tri) == 44);

std::vector<Tri> Load(const char* file, const std::vector<int>& without) {
    std::vector<Tri> all;
    FILE* f = std::fopen(file, "rb");
    if (!f) {
        std::printf("no %s\n", file);
        std::exit(1);
    }
    Tri t;
    while (std::fread(&t, sizeof(t), 1, f) == 1)
        if (std::find(without.begin(), without.end(), t.section) == without.end())
            all.push_back(t);
    std::fclose(f);
    return all;
}

V Closest(V p, const Tri& t) {
    const V ab = t.b - t.a, ac = t.c - t.a, ap = p - t.a;
    const float d1 = Dot(ab, ap), d2 = Dot(ac, ap);
    if (d1 <= 0 && d2 <= 0)
        return t.a;
    const V bp = p - t.b;
    const float d3 = Dot(ab, bp), d4 = Dot(ac, bp);
    if (d3 >= 0 && d4 <= d3)
        return t.b;
    const float vc = d1 * d4 - d3 * d2;
    if (vc <= 0 && d1 >= 0 && d3 <= 0)
        return t.a + ab * (d1 / (d1 - d3));
    const V cp = p - t.c;
    const float d5 = Dot(ab, cp), d6 = Dot(ac, cp);
    if (d6 >= 0 && d5 <= d6)
        return t.c;
    const float vb = d5 * d2 - d1 * d6;
    if (vb <= 0 && d2 >= 0 && d6 <= 0)
        return t.a + ac * (d2 / (d2 - d6));
    const float va = d3 * d6 - d5 * d4;
    if (va <= 0 && d4 - d3 >= 0 && d5 - d6 >= 0)
        return t.b + (t.c - t.b) * ((d4 - d3) / ((d4 - d3) + (d5 - d6)));
    const float k = 1.0f / (va + vb + vc);
    return t.a + ab * (vb * k) + ac * (vc * k);
}

struct Mesh {
    std::vector<Tri> tris;
    std::vector<V> middle;
    std::vector<float> radius;
    void Keep(V at, float within) {
        std::vector<Tri> kept;
        for (const Tri& t : tris)
            if (Length(Closest(at, t) - at) < within)
                kept.push_back(t);
        tris = kept;
        middle.clear(), radius.clear();
        for (const Tri& t : tris) {
            const V m = (t.a + t.b + t.c) * (1.0f / 3.0f);
            middle.push_back(m);
            radius.push_back(std::max({Length(t.a - m), Length(t.b - m), Length(t.c - m)}));
        }
    }
    float Nearest(V p, float most) const {
        float best = most;
        for (size_t i = 0; i < tris.size(); ++i) {
            const V d = p - middle[i];
            const float r = best + radius[i];
            if (Dot(d, d) > r * r)
                continue;
            best = std::min(best, Length(Closest(p, tris[i]) - p));
        }
        return best;
    }
};

template <class F>
void Share(int n, F f) {
    std::atomic<int> next{0};
    std::vector<std::thread> all;
    for (int k = 0; k < 6; ++k)
        all.emplace_back([&] {
            for (int i; (i = next.fetch_add(1)) < n;)
                f(i);
        });
    for (std::thread& t : all)
        t.join();
}

// The walls: from a place in the room (its middle, tried here and there) the nearest triangle gets one, at right angles to the way there and kLeast short of it;
// all the triangles whole behind it are done with; then the nearest of the others; till none is left. "Nearest" is taken with the room stretched this way and
// that, some thousands of ways, and the room that lets the head's own moves through most is kept: the more, the shorter they are.
struct Room {
    std::vector<seatroom::Wall> walls;
    float score = -1.0f;
};
constexpr float kOver = 0.0003f;  // (the walls a little further than kLeast: rounding)
float Slack(const std::vector<seatroom::Wall>& w, V p) {
    float least = 9.0f;
    for (const seatroom::Wall& q : w)
        least = std::min(least, q.d - (q.n[0] * p.x + q.n[1] * p.y + q.n[2] * p.z));
    return least;
}

bool Lay(const Mesh& m, V seat, V from, V stretch, float half, float needs, std::vector<seatroom::Wall>& walls) {
    walls.clear();
    for (int i = 0; i < 6; ++i) {  // (as far as the head is let at all)
        seatroom::Wall w{};
        w.n[i / 2] = i & 1 ? -1.0f : 1.0f;
        const float at[3] = {seat.x, seat.y, seat.z};
        w.d = w.n[i / 2] * at[i / 2] + half;
        walls.push_back(w);
    }
    const auto to = [&](V p) { return V{(p.x - from.x) * stretch.x, (p.y - from.y) * stretch.y, (p.z - from.z) * stretch.z}; };
    std::vector<Tri> left;
    std::vector<std::pair<float, int>> order;
    left.reserve(m.tris.size());
    for (const Tri& t : m.tris) {
        left.push_back({to(t.a), to(t.b), to(t.c), t.section, t.part});
        order.push_back({Length(Closest({0, 0, 0}, left.back())), static_cast<int>(left.size()) - 1});
    }
    std::sort(order.begin(), order.end());
    for (const auto& [far1, i] : order) {
        const Tri& t = m.tris[static_cast<size_t>(i)];
        bool behind = false;
        for (const seatroom::Wall& w : walls) {
            const V n{w.n[0], w.n[1], w.n[2]};
            behind |= std::min({Dot(n, t.a), Dot(n, t.b), Dot(n, t.c)}) >= w.d + seatroom::kLeast;
        }
        if (behind)
            continue;
        const V q = Closest({0, 0, 0}, left[static_cast<size_t>(i)]);
        V n{q.x * stretch.x, q.y * stretch.y, q.z * stretch.z};
        const float l = Length(n);
        if (l < 1e-6f || walls.size() + 1 > seatroom::kMostWalls)
            return false;
        n = n * (1.0f / l);
        const seatroom::Wall w{{n.x, n.y, n.z}, std::min({Dot(n, t.a), Dot(n, t.b), Dot(n, t.c)}) - seatroom::kLeast - kOver};
        if (w.d - Dot(n, seat) < needs)
            return false;
        walls.push_back(w);
    }
    return true;
}

int Make(Mesh& m, const char* name, const char* said, V seat, float half, const char* out) {
    m.Keep(seat, half * 1.7321f + seatroom::kLeast + 0.01f);
    const float free = m.Nearest(seat, 9.0f);
    const float needs = std::min(0.045f, free - seatroom::kLeast - 0.001f);
    std::printf("%s: %zu triangles near, the seat's eye %.3f m from the nearest\n", name, m.tris.size(), free);
    if (needs <= 0.0f) {
        std::printf("  no room there\n");
        return 1;
    }
    std::vector<V> tried;  // the head's moves: every way, up to 35 cm, the short ones as many as the long ones
    std::mt19937 g(1);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    while (tried.size() < 4000) {
        const V d{u(g), u(g), u(g)};
        if (const float l = Length(d); l <= 1.0f && l > 0.05f)
            tried.push_back(seat + d * (0.35f * (0.5f + 0.5f * u(g)) / l));
    }
    std::vector<Room> best(6);
    std::atomic<int> laid{0};
    for (int round = 0; round < 2; ++round) {  // the first anywhere, the second about the first's best
        static V bestFrom{}, bestStretch{1, 1, 1};
        std::vector<std::pair<V, V>> of(6, {seat, V{1, 1, 1}});
        Share(6, [&](int k) {
            std::mt19937 r(static_cast<unsigned>(k + 1 + 6 * round));
            for (int i = 0; i < 600; ++i) {
                const float away = round ? 0.03f : 0.14f, wide = round ? 0.25f : 1.1f;
                const V from = (round ? bestFrom : seat) + V{u(r), u(r), u(r)} * away;
                const V s0 = round ? bestStretch : V{1, 1, 1};
                const V stretch{s0.x * std::exp(wide * u(r)), s0.y * std::exp(wide * u(r)), s0.z * std::exp(wide * u(r))};
                std::vector<seatroom::Wall> w;
                if (!Lay(m, seat, from, stretch, half, needs, w))
                    continue;
                ++laid;
                float score = 0.0f;
                for (const V& p : tried)
                    score += Slack(w, p) >= 0.0f ? 1.0f / static_cast<float>(tried.size()) : 0.0f;
                if (score > best[static_cast<size_t>(k)].score)
                    best[static_cast<size_t>(k)] = {w, score}, of[static_cast<size_t>(k)] = {from, stretch};
            }
        });
        int top = 0;
        for (int k = 1; k < 6; ++k)
            if (best[static_cast<size_t>(k)].score > best[static_cast<size_t>(top)].score)
                top = k;
        std::swap(best[0], best[static_cast<size_t>(top)]);
        if (!round)
            bestFrom = of[static_cast<size_t>(top)].first, bestStretch = of[static_cast<size_t>(top)].second;
    }
    std::vector<seatroom::Wall> w = best[0].walls;
    if (w.empty()) {
        std::printf("  no walls found\n");
        return 1;
    }
    // Those no triangle needs left out (but the six of the box).
    for (size_t i = w.size(); i-- > 6;) {
        std::vector<seatroom::Wall> o = w;
        o.erase(o.begin() + static_cast<long long>(i));
        bool all = true;
        for (const Tri& t : m.tris) {
            bool behind = false;
            for (const seatroom::Wall& q : o)
                behind |= std::min({q.n[0] * t.a.x + q.n[1] * t.a.y + q.n[2] * t.a.z, q.n[0] * t.b.x + q.n[1] * t.b.y + q.n[2] * t.b.z, q.n[0] * t.c.x + q.n[1] * t.c.y + q.n[2] * t.c.z}) >= q.d + seatroom::kLeast;
            all = all && behind;
            if (!all)
                break;
        }
        if (all)
            w = o;
    }
    V middle = seat;
    for (float step = 0.02f; step > 0.001f; step *= 0.5f)
        for (int i = 0; i < 400; ++i) {
            const V p = middle + V{u(g), u(g), u(g)} * step;
            if (Slack(w, p) > Slack(w, middle))
                middle = p;
        }
    std::printf("  %d rooms laid, the best of %zu walls lets %.0f of 100 heads through whole; the seat's eye %.3f m inside it, its middle (%.3f %.3f %.3f from the eye) %.3f\n",
                laid.load(), w.size(), best[0].score * 100.0f, Slack(w, seat), middle.x - seat.x, middle.y - seat.y, middle.z - seat.z, Slack(w, middle));
    for (const auto& [way, d] : {std::pair<const char*, V>{"right", {-1, 0, 0}}, {"left", {1, 0, 0}}, {"up", {0, 1, 0}}, {"down", {0, -1, 0}}, {"ahead", {0, 0, 1}}, {"back", {0, 0, -1}}, {"up and ahead", {0, 0.707f, 0.707f}}}) {
        float t = 0.0f;
        while (t < 1.0f && Slack(w, seat + d * t) >= 0.0f)
            t += 0.001f;
        std::printf("    %s %.2f m", way, t);
    }
    std::printf("\n");
    FILE* f = std::fopen(out, "ab");
    std::fprintf(f, "inline constexpr Wall kWalls%s[] = {\n", name);
    for (const seatroom::Wall& q : w)
        std::fprintf(f, "    {{%.6ff, %.6ff, %.6ff}, %.6ff},\n", q.n[0], q.n[1], q.n[2], q.d);
    std::fprintf(f, "};\ninline constexpr Room k%s{\"%s\", {%.4ff, %.4ff, %.4ff}, {%.4ff, %.4ff, %.4ff}, kWalls%s, %zu};\n\n", name, said, seat.x, seat.y, seat.z, middle.x, middle.y, middle.z, name, w.size());
    std::fclose(f);
    return 0;
}

// Whether any of the triangle lies in the picture nearer than the near plane (the eye's own space: x right, y up, z ahead).
bool Cut(const V* t, float across, float up, float nearPlane) {
    V p[12] = {t[0], t[1], t[2]};
    int n = 3;
    const auto clip = [&](auto side) {
        V o[12];
        int k = 0;
        for (int i = 0; i < n; ++i) {
            const V a = p[i], b = p[(i + 1) % n];
            const float da = side(a), db = side(b);
            if (da >= 0)
                o[k++] = a;
            if ((da >= 0) != (db >= 0))
                o[k++] = a + (b - a) * (da / (da - db));
        }
        n = k;
        for (int i = 0; i < k; ++i)
            p[i] = o[i];
    };
    clip([&](V a) { return a.z; });
    clip([&](V a) { return nearPlane - a.z; });
    clip([&](V a) { return a.z * across - a.x; });
    clip([&](V a) { return a.z * across + a.x; });
    clip([&](V a) { return a.z * up - a.y; });
    clip([&](V a) { return a.z * up + a.y; });
    return n >= 3;
}

int Check(Mesh& m, const seatroom::Room& room, V seat, int count) {
    m.Keep(seat, 1.4f);
    std::printf("%s: %zu triangles near\n", room.name, m.tris.size());
    std::vector<float> least(static_cast<size_t>(count), 9.0f), taken(least), inside(least);
    std::vector<uint8_t> cut(static_cast<size_t>(count));
    std::vector<float> wide(least);
    Share(count, [&](int i) {
        std::mt19937 g(static_cast<unsigned>(i) * 7919u + 13u);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        V d{};
        do
            d = {u(g), u(g), u(g)};
        while (Dot(d, d) > 1.0f || Dot(d, d) < 0.01f);
        d = d * ((0.5f + 0.5f * u(g)) * 0.60f / Length(d));
        const float yaw = u(g) * 3.14159f, pitch = u(g) * 1.5f, roll = u(g) * 0.7f;
        const V ahead{std::cos(pitch) * std::sin(yaw), std::sin(pitch), std::cos(pitch) * std::cos(yaw)}, side{std::cos(yaw), 0, -std::sin(yaw)}, over = Cross(ahead, side);
        const V right = side * std::cos(roll) + over * std::sin(roll), up = over * std::cos(roll) - side * std::sin(roll);
        seatroom::Eyes e;
        const float half = (45.0f + 13.0f * (0.5f + 0.5f * u(g))) * 0.0174533f;
        e.tanAcross = e.tanUp = std::tan(half);
        wide[static_cast<size_t>(i)] = half * 2.0f / 0.0174533f;
        e.along[1] = 0.030f + 0.005f * (0.5f + 0.5f * u(g));
        e.along[0] = -e.along[1];
        const V axes[3] = {right, up, ahead};
        float* const to[3] = {e.right, e.up, e.ahead};
        for (int k = 0; k < 3; ++k)
            to[k][0] = axes[k].x, to[k][1] = axes[k].y, to[k][2] = axes[k].z;
        const float s[3] = {seat.x, seat.y, seat.z}, move[3] = {d.x, d.y, d.z};
        seatroom::Held h;
        seatroom::Hold(room, e, s, move, h);
        taken[static_cast<size_t>(i)] = h.taken, inside[static_cast<size_t>(i)] = h.inside;
        for (const float a : e.along) {
            const V eye = seat + V{h.moved[0], h.moved[1], h.moved[2]} + right * a;
            least[static_cast<size_t>(i)] = std::min(least[static_cast<size_t>(i)], m.Nearest(eye, 1.0f));
            for (const Tri& t : m.tris) {
                const V w[3] = {t.a - eye, t.b - eye, t.c - eye};
                V q[3];
                for (int k = 0; k < 3; ++k)
                    q[k] = {Dot(w[k], right), Dot(w[k], up), Dot(w[k], ahead)};
                if (Cut(q, e.tanAcross, e.tanUp, e.nearPlane)) {
                    cut[static_cast<size_t>(i)] = 1;
                    break;
                }
            }
        }
    });
    float low = 9.0f, lowInside = 9.0f;
    int cuts = 0, under = 0, held = 0;
    for (int i = 0; i < count; ++i) {
        const size_t k = static_cast<size_t>(i);
        low = std::min(low, least[k]), lowInside = std::min(lowInside, inside[k]);
        cuts += cut[k], under += least[k] < seatroom::kLeast, held += taken[k] > 0.0f;
    }
    std::printf("  %d heads up to 60 cm away: the nearest an eye comes %.4f m, under %.2f m %d of them, cut open %d of them; held back %d, the least inside %.4f\n", count, low, seatroom::kLeast, under, cuts, held, lowInside);
    for (int i = 0, k = 0; i < count && k < 12; ++i)
        if (cut[static_cast<size_t>(i)])
            ++k, std::printf("    cut: head %d, a picture of %.0f degrees, the nearest %.4f m, inside %.4f, %.3f m of it held back\n", i, wide[static_cast<size_t>(i)], least[static_cast<size_t>(i)], inside[static_cast<size_t>(i)], taken[static_cast<size_t>(i)]);
    return cuts != 0;
}

int Near(Mesh& m, V p) {
    struct S {
        float d = 9.0f;
        V q{};
        int part = 0, n = 0;
    };
    std::vector<S> s(64);
    for (const Tri& t : m.tris) {
        S& x = s[static_cast<size_t>(std::clamp(t.section, 0, 63))];
        const V q = Closest(p, t);
        ++x.n;
        if (const float d = Length(q - p); d < x.d)
            x.d = d, x.q = q, x.part = t.part;
    }
    for (int i = 0; i < 64; ++i)
        if (const S& x = s[static_cast<size_t>(i)]; x.n)
            std::printf("  section %2d: %6d triangles, the nearest %.3f m at %.3f %.3f %.3f, part %d\n", i, x.n, x.d, x.q.x, x.q.y, x.q.z, x.part);
    for (int pitch = 90; pitch >= -75; pitch -= 15)
        for (int yaw = 0; yaw < (pitch == 90 ? 1 : 360); yaw += 30) {
            const float cp = std::cos(static_cast<float>(pitch) * 0.0174533f);
            const V d{cp * std::sin(static_cast<float>(yaw) * 0.0174533f), std::sin(static_cast<float>(pitch) * 0.0174533f), cp * std::cos(static_cast<float>(yaw) * 0.0174533f)};
            float best = 99.0f;
            int section = -1;
            for (const Tri& t : m.tris) {
                const V e1 = t.b - t.a, e2 = t.c - t.a, q = Cross(d, e2);
                const float det = Dot(e1, q);
                if (std::fabs(det) < 1e-12f)
                    continue;
                const V o = p - t.a, r = Cross(o, e1);
                const float a = Dot(o, q) / det, b = Dot(d, r) / det, k = Dot(e2, r) / det;
                if (a >= 0 && b >= 0 && a + b <= 1 && k > 0 && k < best)
                    best = k, section = t.section;
            }
            std::printf("%s%s%d:%.2f(%d)%s", yaw ? " " : "  up ", yaw ? "" : (std::to_string(pitch) + ", from the nose to +x ").c_str(), yaw, best, section, yaw == 330 || pitch == 90 ? "\n" : "");
        }
    return 0;
}

const seatroom::Room* RoomOf(const char* name) {
    for (const seatroom::Named& r : seatroom::kRooms)
        if (!std::strcmp(r.id, name))
            return r.room;
    std::printf("no room %s\n", name);
    std::exit(1);
}

}  // namespace

int main(int argc, char** argv) {
    std::vector<const char*> a;
    std::vector<int> without;
    for (int i = 1; i < argc; ++i) {
        if (argv[i][0] == '-' && argv[i][1] == 's')  // (-s24: a number less than 0 is a place's)
            without.push_back(std::atoi(argv[i] + 2));
        else
            a.push_back(argv[i]);
    }
    const auto v = [&](size_t i) { return V{static_cast<float>(std::atof(a[i])), static_cast<float>(std::atof(a[i + 1])), static_cast<float>(std::atof(a[i + 2]))}; };
    Mesh m;
    if (a.size() == 9 && !std::strcmp(a[0], "make")) {
        m.tris = Load(a[1], without);
        return Make(m, a[2], a[3], v(4), static_cast<float>(std::atof(a[7])), a[8]);
    }
    if (a.size() == 7 && !std::strcmp(a[0], "check")) {
        m.tris = Load(a[1], without);
        return Check(m, *RoomOf(a[2]), v(3), std::atoi(a[6]));
    }
    if (a.size() == 5 && !std::strcmp(a[0], "near")) {
        m.tris = Load(a[1], without);
        return Near(m, v(2));
    }
    std::printf("make <mesh.tri> <Name> <log name> <x y z> <half> <out.txt> | check <mesh.tri> <Name> <x y z> <count> | near <mesh.tri> <x y z>   [-s<section> ...]\n");
    return 1;
}
