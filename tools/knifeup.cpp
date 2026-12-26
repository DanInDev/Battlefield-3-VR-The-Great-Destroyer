// knifeup: the knife held the other way round, its blade up out of the fist at the thumb's side ("knifefree"'s second hold; docs/research/knife.md 12). From the
// machete's fist with the knife in it, turned half round (src/knifeup.h kFrom), the hand moved on it and its joints turned by tools/fistcheck.h's RelFrom and
// HandFrom, as that fist was made: nothing of a hand deeper in the knife than the glove's give, nothing of it past the guard, and the palm or the ball of the
// thumb, the thumb's end and every finger's end on the handle, on the Marines' two hands and Dima's two at once (the rule is held to on the Marines':
// knifeup.h).
//
//   knifeup                    src/knifeup.h's rows measured exactly (the exit code 2: they don't hold)
//   knifeup --fit [n] [seed]   the turns searched for (a covariance search over the knife's own distance field), then measured; its rows printed
//   knifeup --bmp <file>       both holds, the first and the second, on the Marines' right and left hand, from four sides
//   [--gloves build] [--knife build\knife] [--hand build\gamemesh\arms1p_rus_mesh]

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "../src/knifeup.h"
#include "knifegripfit.h"
#include "magbase.h"

#include "knifeupcheck.h"

namespace {

using fistcheck::Hand;
using fistcheck::kHands;
using fistcheck::kParts;
using fistcheck::Machete;
using fistcheck::PartOf;
using kniferows::Fist;

// ---- The knife's distance field (below 0 inside), 1 mm apart ----
struct Field {
    static constexpr float kCell = 0.001f, kRound = 0.012f;
    int n[3] = {};
    float lo[3] = {};
    std::vector<float> d;
    void Make(const Machete& m) {
        const auto& root = m.whole.nodes[0];
        for (int k = 0; k < 3; ++k)
            lo[k] = root.lo[k] - kRound, n[k] = static_cast<int>((root.hi[k] - root.lo[k] + 2 * kRound) / kCell) + 2;
        d.resize(static_cast<size_t>(n[0]) * static_cast<size_t>(n[1]) * static_cast<size_t>(n[2]));
        std::vector<std::thread> pool;
        for (int w = 0; w < 6; ++w)
            pool.emplace_back([&, w] {
                for (int y = w; y < n[1]; y += 6)
                    for (int x = 0; x < n[0]; ++x)
                        for (int z = 0; z < n[2]; ++z) {
                            const float p[3] = {lo[0] + kCell * x, lo[1] + kCell * y, lo[2] + kCell * z};
                            const float away = m.whole.Nearest(p, 0.03f);
                            d[At(x, y, z)] = m.whole.Inside(p) ? -away : away;
                        }
            });
        for (std::thread& t : pool)
            t.join();
    }
    size_t At(int x, int y, int z) const { return (static_cast<size_t>(y) * static_cast<size_t>(n[0]) + static_cast<size_t>(x)) * static_cast<size_t>(n[2]) + static_cast<size_t>(z); }
    float operator()(const float* p) const {
        int c[3];
        float f[3], outside = 0.0f;
        for (int k = 0; k < 3; ++k) {
            float v = (p[k] - lo[k]) / kCell;
            const float most = static_cast<float>(n[k] - 2);
            if (v < 0.0f)
                outside = std::max(outside, -v * kCell), v = 0.0f;
            if (v > most)
                outside = std::max(outside, (v - most) * kCell), v = most;
            c[k] = static_cast<int>(v), f[k] = v - static_cast<float>(c[k]);
        }
        float s = 0.0f;
        for (int i = 0; i < 8; ++i)
            s += (i & 1 ? f[0] : 1 - f[0]) * (i & 2 ? f[1] : 1 - f[1]) * (i & 4 ? f[2] : 1 - f[2]) * d[At(c[0] + (i & 1), c[1] + (i >> 1 & 1), c[2] + (i >> 2 & 1))];
        return s + outside;
    }
};

// A hand's skin as points, one a cell of 1.6 mm (of the hand as made), each three corners' share, the cuff's left out; the vertices they need alone are posed.
struct Points {
    struct P {
        int v[3];
        float w[3];
        int part;
    };
    std::vector<P> p;
    std::vector<knifegrip::Vertex> v;
};
void PointsOf(const Hand& h, Points& out) {
    std::set<std::array<int, 4>> taken;
    std::vector<int> index(h.v.size(), -1);
    for (size_t t = 0; t + 2 < h.tris.size(); t += 3) {
        const int v[3] = {h.tris[t], h.tris[t + 1], h.tris[t + 2]};
        const float *a = h.v[v[0]].pos, *b = h.v[v[1]].pos, *c = h.v[v[2]].pos;
        float most = 0.0f;
        for (int k = 0; k < 3; ++k) {
            const float *q = k == 0 ? a : k == 1 ? b : c, *r = k == 0 ? b : k == 1 ? c : a, e[3] = {q[0] - r[0], q[1] - r[1], q[2] - r[2]};
            most = std::max(most, std::sqrt(meshdump::Dot(e, e)));
        }
        const int n = std::max(1, static_cast<int>(std::ceil(most / 0.002f)));
        for (int i = 0; i <= n; ++i)
            for (int j = 0; i + j <= n; ++j) {
                Points::P p{{v[0], v[1], v[2]}, {static_cast<float>(i) / n, static_cast<float>(j) / n, static_cast<float>(n - i - j) / n}, 0};
                p.part = h.partOf[static_cast<size_t>(p.w[0] >= p.w[1] && p.w[0] >= p.w[2] ? v[0] : p.w[1] >= p.w[2] ? v[1] : v[2])];
                float at[3];
                for (int k = 0; k < 3; ++k)
                    at[k] = p.w[0] * a[k] + p.w[1] * b[k] + p.w[2] * c[k];
                if (p.part >= kParts - 1 || !taken.insert({static_cast<int>(std::floor(at[0] / 0.0016f)), static_cast<int>(std::floor(at[1] / 0.0016f)), static_cast<int>(std::floor(at[2] / 0.0016f)), p.part}).second)
                    continue;
                for (int& q : p.v) {
                    int& i2 = index[static_cast<size_t>(q)];
                    if (i2 < 0)
                        i2 = static_cast<int>(out.v.size()), out.v.push_back(h.v[static_cast<size_t>(q)]);
                    q = i2;
                }
                out.p.push_back(p);
            }
    }
}

struct Bench {
    Machete knife;
    Field field;
    Hand hand[kHands];
    Points points[kHands];
    float weight[kHands] = {1, 1, 1, 1};
    std::vector<magbase::GloveVertex> glove;  // the Marines' right, for its fingers into each other
    magbase::FingerSkins skin;
    bool skins = false;
};

constexpr float kBack = 20.0f;  // mm: the hand that much farther behind the guard than the machete's (at its own place the index had no room: its end lay in the middle's)
constexpr int kDims = 27;
using X = std::array<double, kDims>;
// (its scale: one step of the search each: mm, degrees)
constexpr double kStepOf[kDims] = {4, 4, 6, 8, 8, 8, 10, 8, 8, 10, 12, 8, 10, 10, 3, 8, 10, 10, 3, 8, 10, 10, 3, 8, 10, 10, 3};
Fist FistOf(const X& x) {
    Fist f{};
    for (int i = 0; i < 3; ++i)
        f.moved[i] = static_cast<float>(x[i] * kStepOf[i]), f.turned[i] = static_cast<float>(x[3 + i] * kStepOf[3 + i]) + (i == 0 ? 1e-4f : 0.0f);
    for (int i = 0; i < 5; ++i)
        f.thumb[i] = static_cast<float>(x[6 + i] * kStepOf[6 + i]);
    for (int i = 0; i < 16; ++i)
        f.finger[i / 4][i % 4] = static_cast<float>(x[11 + i] * kStepOf[11 + i]);
    return f;
}
X XOf(const Fist& f) {
    X x{};
    for (int i = 0; i < 3; ++i)
        x[i] = f.moved[i] / kStepOf[i], x[3 + i] = f.turned[i] / kStepOf[3 + i];
    for (int i = 0; i < 5; ++i)
        x[6 + i] = f.thumb[i] / kStepOf[6 + i];
    for (int i = 0; i < 16; ++i)
        x[11 + i] = f.finger[i / 4][i % 4] / kStepOf[11 + i];
    return x;
}

double Over(double v, double most) { return v > most ? (v - most) * (v - most) : 0.0; }
// How far from a good fist (mm squared, about): what goes in past 1.1 mm, what should touch farther than 0.5 mm off, the joints' turns from the first hold's
// firm fingers, the fingers' last bones standing off the handle.
double Cost(const Bench& b, const X& x, bool apart, bool say = false) {
    const Fist fist = FistOf(x);
    float rel[12], hand[handpose::kRightBones][12];
    fistcheck::RelFrom(knifeup::kFrom, fist, rel);
    fistcheck::HandFrom(kniferows::kMacheteFistHand, fist, hand);
    double cost = 0.0;
    std::vector<float> palette, at;
    for (int h = 0; h < kHands; ++h) {
        if (b.weight[h] <= 0.0f)
            continue;
        float onto[12], part[kParts];
        std::fill(part, part + kParts, 1.0f);
        double thumb[3] = {}, index[3] = {};  // (the thumb's last part and the index's: their middles across the flat and off it, and how many points)
        float past = 0.0f;  // (m: the farthest anything of it is past the guard's back)
        fistcheck::OntoMachete(b.hand[h].left, rel, onto);
        fistcheck::Palette(b.hand[h].left, hand, palette);
        fistcheck::Posed(b.points[h].v, palette, onto, at);
        for (const Points::P& p : b.points[h].p) {
            const float *q0 = &at[static_cast<size_t>(p.v[0]) * 3], *q1 = &at[static_cast<size_t>(p.v[1]) * 3], *q2 = &at[static_cast<size_t>(p.v[2]) * 3];
            const float q[3] = {q0[0] * p.w[0] + q1[0] * p.w[1] + q2[0] * p.w[2], q0[1] * p.w[0] + q1[1] * p.w[1] + q2[1] * p.w[2], q0[2] * p.w[0] + q1[2] * p.w[1] + q2[2] * p.w[2]};
            part[p.part] = std::min(part[p.part], b.field(q));
            if (p.part == PartOf(0, 3))
                thumb[0] += q[0], thumb[1] += q[2], thumb[2] += 1.0;
            if (p.part == PartOf(1, 3))
                index[1] += q[2], index[2] += 1.0;
            past = std::max(past, kniferows::kKnife.guard[1] - q[1]);
        }
        double c = 4.0 * Over(1000.0 * past, 0.0);
        // The thumb round the handle towards the face the fingers' ends lie on, not turned back beside it, nor under it in the palm.
        const double side = index[1] < 0.0 ? -1.0 : 1.0;
        c += 0.02 * Over(std::fabs(1000.0 * thumb[0] / std::max(thumb[2], 1.0)), 16.0) + 0.05 * Over(1.0 - side * 1000.0 * thumb[1] / std::max(thumb[2], 1.0), 0.0);
        for (int p = 0; p < kParts; ++p)
            c += 40.0 * Over(-1000.0 * part[p], 0.95);
        const double palm = 1000.0 * std::min(part[0], part[PartOf(0, 1)]);
        c += 8.0 * Over(palm, 0.5) + 1.0 * Over(1000.0 * part[0], 1.5);
        for (int f = 0; f < 5; ++f)
            c += (f ? 14.0 : 30.0) * Over(1000.0 * part[PartOf(f, 3)], 0.4) + 0.25 * Over(1000.0 * part[PartOf(f, 2)], 0.8);
        cost += c * b.weight[h];
    }
    // The Marines' fingers into each other (the right hand's; the left is its mirror image but for the glove).
    if (apart && b.skins) {
        static constexpr bool kPairs[5][5] = {{0, 1, 1, 0, 0}, {1, 0, 1, 0, 0}, {1, 1, 0, 1, 0}, {0, 0, 1, 0, 1}, {0, 0, 0, 1, 0}};
        float mirrored[handpose::kBones][12];
        std::vector<float> posed;
        handpose::RightToLeft(hand, mirrored);
        magbase::PoseByTable(b.glove, true, mirrored, posed);
        magbase::Into into;
        magbase::FingersInto(b.skin, posed, into, kPairs, true);
        cost += 60.0 * Over(into.Most(), 0.7);
    }
    // As the machete's fist, or near it; neighbours alike.
    double shape = 0.0;
    for (int f = 0; f < 4; ++f) {
        for (int j = 0; j < 3; ++j)
            shape += 0.002 * std::pow(fist.finger[f][j], 2);
        shape += 0.02 * std::pow(fist.finger[f][3], 2);
        if (f)
            shape += 0.03 * std::pow(fist.finger[f][3] - fist.finger[f - 1][3], 2) + 0.004 * std::pow(fist.finger[f][0] - fist.finger[f - 1][0], 2) + 0.004 * std::pow(fist.finger[f][1] - fist.finger[f - 1][1], 2);
    }
    shape += 0.0015 * (std::pow(fist.thumb[0], 2) + std::pow(fist.thumb[1], 2) + std::pow(fist.thumb[2], 2)) + 0.0008 * (std::pow(fist.thumb[3], 2) + std::pow(fist.thumb[4], 2));
    shape += 0.01 * (std::pow(fist.moved[0], 2) + std::pow(fist.moved[2], 2)) + 0.03 * std::pow(fist.moved[1] - kBack, 2);
    shape += 0.006 * (std::pow(fist.turned[0], 2) + std::pow(fist.turned[1], 2) * 0.5 + std::pow(fist.turned[2], 2));
    float last[4];
    fistcheck::LastBones(hand, rel, last);
    if (say)
        std::printf("cost: the hands %.2f, the shape %.2f; the last bones %.0f %.0f %.0f %.0f degrees off the flat\n", cost, shape, last[0], last[1], last[2], last[3]);
    return cost + shape;
}

// ---- The search (a covariance matrix adapted as it goes) ----
X Search(const Bench& b, const X& from, bool apart, double sigma, int rounds, unsigned seed, double* best, int threads = 1) {
    constexpr int kEach = 24, kBest = 12;
    std::mt19937 rng(seed);
    std::normal_distribution<double> normal;
    double weight[kBest], sum = 0.0, squares = 0.0;
    for (int i = 0; i < kBest; ++i)
        weight[i] = std::log(kBest + 0.5) - std::log(i + 1.0), sum += weight[i];
    for (double& w : weight)
        w /= sum, squares += w * w;
    const double N = kDims, mu = 1.0 / squares, cs = (mu + 2) / (N + mu + 5), ds = 1 + cs + 2 * std::max(0.0, std::sqrt((mu - 1) / (N + 1)) - 1);
    const double cc = (4 + mu / N) / (N + 4 + 2 * mu / N), c1 = 2 / ((N + 1.3) * (N + 1.3) + mu), cm = std::min(1 - c1, 2 * (mu - 2 + 1 / mu) / ((N + 2) * (N + 2) + mu));
    const double chi = std::sqrt(N) * (1 - 1 / (4 * N) + 1 / (21 * N * N));
    X mean = from, ps{}, pc{}, found = from;
    *best = Cost(b, from, apart);
    std::vector<X> C(kDims), A(kDims);
    for (int i = 0; i < kDims; ++i)
        C[i] = X{}, C[i][i] = 1.0;
    for (int g = 0; g < rounds; ++g) {
        for (int i = 0; i < kDims; ++i)  // C = A A'
            for (int j = 0; j <= i; ++j) {
                double s = C[i][j];
                for (int k = 0; k < j; ++k)
                    s -= A[i][k] * A[j][k];
                A[i][j] = i == j ? std::sqrt(std::max(s, 1e-12)) : s / A[j][j];
            }
        struct One {
            X z, y, x;
            double cost;
        };
        std::vector<One> all(kEach);
        for (One& o : all) {
            for (double& z : o.z)
                z = normal(rng);
            for (int i = 0; i < kDims; ++i) {
                o.y[i] = 0.0;
                for (int k = 0; k <= i; ++k)
                    o.y[i] += A[i][k] * o.z[k];
                o.x[i] = mean[i] + sigma * o.y[i];
            }
        }
        std::vector<std::thread> pool;
        for (int w = 0; w < threads; ++w)
            pool.emplace_back([&, w] {
                for (int k = w; k < kEach; k += threads)
                    all[k].cost = Cost(b, all[k].x, apart);
            });
        for (std::thread& t : pool)
            t.join();
        std::sort(all.begin(), all.end(), [](const One& p, const One& q) { return p.cost < q.cost; });
        if (all[0].cost < *best)
            *best = all[0].cost, found = all[0].x;
        X step{}, zs{};
        for (int k = 0; k < kBest; ++k)
            for (int i = 0; i < kDims; ++i)
                step[i] += weight[k] * all[k].y[i], zs[i] += weight[k] * all[k].z[i];
        double length = 0.0;
        for (int i = 0; i < kDims; ++i) {
            mean[i] += sigma * step[i];
            ps[i] = (1 - cs) * ps[i] + std::sqrt(cs * (2 - cs) * mu) * zs[i];
            length += ps[i] * ps[i];
        }
        length = std::sqrt(length);
        const bool h = length / std::sqrt(1 - std::pow(1 - cs, 2.0 * (g + 1))) < (1.4 + 2 / (N + 1)) * chi;
        for (int i = 0; i < kDims; ++i)
            pc[i] = (1 - cc) * pc[i] + (h ? std::sqrt(cc * (2 - cc) * mu) * step[i] : 0.0);
        for (int i = 0; i < kDims; ++i)
            for (int j = 0; j <= i; ++j) {
                double r = 0.0;
                for (int k = 0; k < kBest; ++k)
                    r += weight[k] * all[k].y[i] * all[k].y[j];
                C[i][j] = C[j][i] = (1 - c1 - cm) * C[i][j] + c1 * pc[i] * pc[j] + cm * r;
            }
        sigma *= std::exp(cs / ds * (length / chi - 1));
        if (sigma < 1e-4)
            break;
    }
    return found;
}

bool Holds(const Bench& b, const float* rel, const float (*hand)[12], const std::string& gloves, bool say, float deepest[4], float on[4][6]) {
    bool ok = true;
    for (int h = 0; h < kHands; ++h) {
        if (b.hand[h].v.empty())
            continue;
        const fistcheck::Measured m = fistcheck::Measure(b.hand[h], hand, rel, b.knife);
        if (say)
            fistcheck::Say("the second hold", b.hand[h], m);
        deepest[h] = m.Deepest() * 1000.0f;
        fistcheck::OnIt(m, on[h]);
        ok = ok && (h < 2 || deepest[h] <= kniferows::kFistGive);  // (Dima's said, not asked: knifeup.h)
        for (int k = 0; k < 6 && h >= 2; ++k)
            ok = ok && on[h][k] <= 1.0f && on[h][k] >= -kniferows::kFistGive;
    }
    fistcheck::Folders from;
    from.gloves = gloves;
    for (const bool left : {false, true}) {
        float most = 0.0f;
        int pair[2] = {};
        if (fistcheck::FingersInto(from, left, hand, &most, pair)) {
            ok = ok && most <= magbase::kIntoMost;
            if (say)
                std::printf("the Marines' %s fingers into each other: %.2f mm at most (%d and %d; %.1f allowed)\n", left ? "left" : "right", most, pair[0], pair[1], magbase::kIntoMost);
        }
    }
    return ok;
}
void Rows(const Fist& f, const float* rel, const float (*hand)[12], const float deepest[4], const float on[4][6]) {
    std::printf("constexpr kniferows::Fist kUp = {\n    {");
    for (int i = 0; i < 12; ++i)
        std::printf("%.6ff%s", rel[i], i < 11 ? ", " : "},\n");
    float onto[12], palm[3], tip[3];
    knifehand::Invert(rel, onto);
    knifehand::Transform(onto, knifehand::kRightPalm, palm), knifehand::Transform(rel, knifehand::kTip, tip);
    std::printf("    {%.4ff, %.4ff, %.4ff},\n    {%.4ff, %.4ff, %.4ff},\n    {%.3ff, %.3ff, %.3ff},\n    {%.3ff, %.3ff, %.3ff},\n    {%.3ff, %.3ff, %.3ff, %.3ff, %.3ff},\n    {",
                palm[0], palm[1], palm[2], tip[0], tip[1], tip[2], f.moved[0], f.moved[1], f.moved[2], f.turned[0], f.turned[1], f.turned[2], f.thumb[0], f.thumb[1], f.thumb[2], f.thumb[3], f.thumb[4]);
    for (int k = 0; k < 4; ++k)
        std::printf("{%.3ff, %.3ff, %.3ff, %.3ff}%s", f.finger[k][0], f.finger[k][1], f.finger[k][2], f.finger[k][3], k < 3 ? ", " : "},\n    {");
    for (int h = 0; h < 4; ++h)
        std::printf("%.2ff%s", deepest[h], h < 3 ? ", " : "},\n    {");
    for (int h = 0; h < 4; ++h)
        std::printf("{%.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff}%s", on[h][0], on[h][1], on[h][2], on[h][3], on[h][4], on[h][5], h < 3 ? ",\n     " : "},\n");
    std::printf("    \"\"};\ninline constexpr float kUpHand[22][12] = {\n");
    for (int b = 0; b < handpose::kRightBones; ++b) {
        std::printf("    {");
        for (int i = 0; i < 12; ++i)
            std::printf("%.6ff%s", hand[b][i], i < 11 ? ", " : "},");
        std::printf("  // %d\n", b + handpose::kRightFirst);
    }
    std::printf("};\n");
}

// ---- The picture: a row a hand and hold, from four sides ----
void Draw(meshdump::Image& img, int row, const Hand& h, const float (*table)[12], const float* rel, const knifegrip::Knife& k) {
    static constexpr float kIdentity[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    std::vector<float> palette, posed;
    fistcheck::Palette(h.left, table, palette);
    fistcheck::Posed(h.v, palette, kIdentity, posed);
    float at[12];
    knifehand::Place(h.left ? 0 : 1, kIdentity, rel, at);
    std::vector<float> knife(k.pos.size());
    for (size_t i = 0; i + 2 < k.pos.size(); i += 3)
        knifehand::Transform(at, &k.pos[i], &knife[i]);
    float centre[3];
    const float middle[3] = {0.0f, -0.03f, 0.0f};
    knifehand::Transform(at, middle, centre);
    // Up in every picture: the handle's line, the thumb's side of the hand up.
    float line[3] = {at[1], at[5], at[9]};
    const float s = rel[1] * kniferows::kHold.rel[1] + rel[5] * kniferows::kHold.rel[5] + rel[9] * kniferows::kHold.rel[9] < 0.0f ? -1.0f : 1.0f;
    for (float& c : line)
        c *= s;
    const float *x = at, shade[6][3] = {{0.92f, 0.74f, 0.58f}, {0.90f, 0.62f, 0.56f}, {0.62f, 0.86f, 0.62f}, {0.88f, 0.86f, 0.52f}, {0.78f, 0.62f, 0.90f}, {0.72f, 0.72f, 0.72f}};
    const float steel[3] = {0.40f, 0.58f, 1.0f};
    const float ways[4][3] = {{x[2], x[6], x[10]}, {-x[2], -x[6], -x[10]}, {x[0], x[4], x[8]}, {-x[0], -x[4], -x[8]}};
    for (int v = 0; v < 4; ++v) {
        const meshdump::View view = meshdump::MakeView(ways[v][0], ways[v][1], ways[v][2], -line[0], -line[1], -line[2]);
        const int tx = v * meshdump::kTile, ty = row * meshdump::kTile;
        for (size_t t = 0; t + 2 < h.tris.size(); t += 3) {
            const int f = h.v[h.tris[t]].finger;
            meshdump::DrawTriangle(img, tx, ty, view, centre, 1500.0f, &posed[h.tris[t] * 3], &posed[h.tris[t + 1] * 3], &posed[h.tris[t + 2] * 3], shade[f >= 0 && f < 5 ? f : 5]);
        }
        for (size_t t = 0; t + 2 < k.tris.size(); t += 3)
            meshdump::DrawTriangle(img, tx, ty, view, centre, 1500.0f, &knife[k.tris[t] * 3], &knife[k.tris[t + 1] * 3], &knife[k.tris[t + 2] * 3], steel);
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::string gloves = "build", knifeDir = "build\\knife", handDir = "build\\gamemesh\\arms1p_rus_mesh", bmp;
    int fit = 0;
    unsigned seed = 1;
    float dima = 1.0f;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "--fit") {
            fit = more && argv[i + 1][0] != '-' ? std::atoi(argv[++i]) : 400;
            seed = i + 1 < argc && argv[i + 1][0] != '-' ? static_cast<unsigned>(std::atoi(argv[++i])) : 1;
        } else if (a == "--gloves" && more) {
            gloves = argv[++i];
        } else if (a == "--knife" && more) {
            knifeDir = argv[++i];
        } else if (a == "--hand" && more) {
            handDir = argv[++i];
        } else if (a == "--bmp" && more) {
            bmp = argv[++i];
        } else if (a == "--dima" && more) {
            dima = static_cast<float>(std::atof(argv[++i]));
        }
    }
    Bench b;
    fistcheck::Folders from;
    from.gloves = gloves, from.dima = handDir;
    if (!knifeupcheck::LoadBlade(knifeDir, b.knife)) {
        std::printf("no dump of the knife in %s (gamesounds --mesh weapons/knife/knife_1p_mesh --out %s)\n", knifeDir.c_str(), knifeDir.c_str());
        return 1;
    }
    for (int h = 0; h < kHands; ++h) {
        if (!fistcheck::LoadHand(from, h, b.hand[h])) {
            std::printf("no dump of %s: left out\n", fistcheck::kHandName[h]);
            b.hand[h] = Hand{}, b.weight[h] = 0.0f;
            if (h >= 2)
                return 1;
            continue;
        }
        if (h < 2)
            b.weight[h] = dima;
        PointsOf(b.hand[h], b.points[h]);
    }
    std::vector<int> tris;
    b.skins = magbase::LoadRightGlove(gloves, b.glove, tris) && magbase::BuildSkins(b.glove, tris, true, b.skin);
    Fist fist = knifeup::kUp;
    float rel[12], hand[handpose::kRightBones][12];
    if (fit) {
        b.field.Make(b.knife);
        std::printf("the field made; the hands' points %zu %zu %zu %zu\n", b.points[0].p.size(), b.points[1].p.size(), b.points[2].p.size(), b.points[3].p.size());
        const int kThreads = seed >= 100 ? 1 : 6;  // (from 100 on: the rows in knifeup.h made better, one search, its fingers into each other from the first)
        std::vector<X> found(kThreads);
        std::vector<double> cost(kThreads);
        std::vector<std::thread> pool;
        for (int t = 0; t < kThreads; ++t)
            pool.emplace_back([&, t] {
                Fist start{};
                start.moved[1] = kBack;
                if (seed >= 100)
                    start = knifeup::kUp, start.moved[1] = std::max(start.moved[1], kBack);
                if (seed >= 100 && seed < 200)
                    for (int f = 0; f < 4; ++f)
                        start.finger[f][3] = 0.0f, start.finger[f][0] = f < 2 ? 0.5f * (start.finger[0][0] + start.finger[1][0]) : start.finger[f][0];
                if (seed >= 100) {
                    found[t] = Search(b, XOf(start), true, seed >= 300 ? 0.25 : seed >= 200 ? 0.05 : 0.15, fit, seed, &cost[t], 8);
                    return;
                }
                // (the knife first; then its own fingers into each other too)
                found[t] = Search(b, XOf(start), false, 0.35 + 0.1 * t, fit, seed * 17 + static_cast<unsigned>(t), &cost[t]);
                const double first = cost[t];
                found[t] = Search(b, found[t], true, 0.12, fit / 3, seed * 31 + static_cast<unsigned>(t), &cost[t]);
                std::printf("search %d: %.3f, then %.3f\n", t, first, cost[t]);
            });
        for (std::thread& t : pool)
            t.join();
        int best = 0;
        for (int t = 0; t < kThreads; ++t) {
            if (cost[t] < cost[best])
                best = t;
        }
        Cost(b, found[best], true, true);
        fist = FistOf(found[best]);
        fistcheck::RelFrom(knifeup::kFrom, fist, rel);
        fistcheck::HandFrom(kniferows::kMacheteFistHand, fist, hand);
    } else {
        std::memcpy(rel, knifeup::kUp.rel, sizeof(rel));
        std::memcpy(hand, knifeup::kUpHand, sizeof(hand));
    }
    float deepest[4] = {}, on[4][6] = {};
    const bool ok = Holds(b, rel, hand, gloves, true, deepest, on);
    std::printf("%s\n", ok ? "it holds" : "IT DOESN'T HOLD");
    Rows(fist, rel, hand, deepest, on);
    if (!bmp.empty()) {
        knifegrip::Knife k;
        knifegrip::LoadKnife(knifeDir, k);
        meshdump::Image img(4 * meshdump::kTile, 4 * meshdump::kTile);
        float firm[handpose::kRightBones][12];
        knifehand::FirmHand(kniferows::kHoldHand, firm);
        for (int s = 0; s < 2; ++s) {
            Draw(img, s, b.hand[2 + s], firm, kniferows::kHold.rel, k);
            Draw(img, 2 + s, b.hand[2 + s], hand, rel, k);
        }
        img.Save(bmp.c_str());
    }
    return ok ? 0 : 2;
}
