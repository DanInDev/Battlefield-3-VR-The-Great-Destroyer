// The hands on the things of the tank's cabin (src/cabinholds.h): on a control stick (the index finger on the trigger, and off it), on a grab handle of the
// upper monitor, on the toy dinosaur. Seated and closed onto the player's own meshes (data\cabin.bin as tools/cabindata.py makes it: the gloves, the sticks,
// the toy, the tank with its handles) with the measures the M67's hold has (tools/grenadefit.h) and a solver after its fitter's (tools/grenadefit.cpp), every
// hold measured again on both gloves, pictures from every side. A fitting tool, not run by the self-test; tools/cabinhandstest.cpp measures the same rows.
//   cabinholdfit <cabin.bin> [threads N] --fit stick|ready|handle|toy [tries]   prints the rows (handle: kGripOn; kHandleOn is it turned 22 degrees, 58 mm down the bar)
//   cabinholdfit <cabin.bin> --check                                            every row of cabinholds.h measured (exit 0: clean)
//   cabinholdfit <cabin.bin> [size N] --look <folder>                           the check pictures (N: a view's pixels)
//   cabinholdfit <cabin.bin> --start                                            the jet's own recorded hand on a stick as joints (where the stick's fit starts)
// One hand is fitted, both sides have it: everything is in the LEFT hand's layout (the right glove mirrored into it, as the right stick is the left one's
// mirror image), one seat and one set of joints for both gloves' meshes.
#define main grenadefit_main
#include "grenadefit.cpp"
#undef main

#include <memory>

#include "../src/jetgripposes.h"
#include "../src/toyrows.h"
#include "cabinhandfit.h"

namespace {

using namespace cabinhandfit;

void SayJudged(const Hand& h, const Judged& j) {
    std::printf("  %s: deepest %.2f mm (%.2f in the thing, %.2f %s in %s, %.2f %s in the palm)\n", h.name.c_str(), j.Deepest(), j.me.Most(), j.fingers, kFingerName[j.which[0]],
                kFingerName[j.which[1]], j.palm, kFingerName[j.tip]);
    SayMeasured(j.me);
}

// ---------------------------------------------------------------- the solver: as grenadefit.cpp's, one set of joints for both gloves, and what a hold wants

struct Pad {  // the middle of a finger's last part's pad, and which way it faces, in the bind space
    float at[3] = {}, out[3] = {};
    int bone = 0;
};
Pad PadOf(const Hand& h, int f) {
    float joint[5][4][3];
    handpose::Joints(joint);
    Pad p;
    float along[3], mid[3];
    Sub(joint[f][3], joint[f][2], along);
    for (int k = 0; k < 3; ++k)
        mid[k] = joint[f][2][k] + 0.55f * along[k];
    Unit(along);
    for (int k = 0; k < 3; ++k)
        p.out[k] = meshdump::kPalm[k] + (f == 0 ? meshdump::kAcross[k] : 0.0f);
    const float d = Dot(p.out, along);
    for (int k = 0; k < 3; ++k)
        p.out[k] -= d * along[k];
    Unit(p.out);
    float most = 0.0f;
    for (size_t i = 0; i < h.v.size(); ++i) {
        if (h.setOf[i] != SetOf(f, 3))
            continue;
        float q[3], side[3];
        Sub(h.v[i].pos, mid, q);
        const float a = Dot(q, along), o = Dot(q, p.out);
        for (int k = 0; k < 3; ++k)
            side[k] = q[k] - a * along[k] - o * p.out[k];
        if (std::fabs(a) < 0.006f && Length(side) < 0.005f)
            most = std::max(most, o);
    }
    for (int k = 0; k < 3; ++k)
        p.at[k] = mid[k] + p.out[k] * most;
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == f && handpose::DepthOf(b) == 3)
            p.bone = b;
    return p;
}

// The back of a finger's part, so far along it (0..1): where the thumb of a closed fist lies.
Pad BackOf(const Hand& h, int f, int part, float so) {
    float joint[5][4][3];
    handpose::Joints(joint);
    Pad p;
    float along[3], mid[3];
    Sub(joint[f][part], joint[f][part - 1], along);
    for (int k = 0; k < 3; ++k)
        mid[k] = joint[f][part - 1][k] + so * along[k];
    Unit(along);
    const float d = Dot(meshdump::kPalm, along);
    for (int k = 0; k < 3; ++k)
        p.out[k] = d * along[k] - meshdump::kPalm[k];
    Unit(p.out);
    float most = 0.0f;
    for (size_t i = 0; i < h.v.size(); ++i) {
        if (h.setOf[i] != SetOf(f, part))
            continue;
        float q[3];
        Sub(h.v[i].pos, mid, q);
        if (std::fabs(Dot(q, along)) < 0.010f)
            most = std::max(most, Dot(q, p.out));
    }
    for (int k = 0; k < 3; ++k)
        p.at[k] = mid[k] + p.out[k] * most;
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == f && handpose::DepthOf(b) == part)
            p.bone = b;
    return p;
}

// The skin at the bottom of the web between the thumb and the index finger.
int WebOf(const Hand& h) {
    constexpr float kWeb[3] = {0.5078f, 1.1006f, 0.2416f};
    float best = 1.0f;
    int which = 0;
    for (size_t i = 0; i < h.v.size(); ++i) {
        float d[3];
        Sub(h.v[i].pos, kWeb, d);
        if (Length(d) < best)
            best = Length(d), which = static_cast<int>(i);
    }
    return which;
}

// Which way the forearm runs with the wrist straight, in the bind space (armik.h kElbow to kWrist).
constexpr float kForeRest[3] = {0.5219f, -0.5345f, 0.6649f};

struct Want {
    double pull[5][4] = {{0, 0, 3, 5}, {0, 0.6, 5, 5}, {0, 0.6, 5, 5}, {0, 0.6, 5, 5}, {0, 0.6, 5, 5}};  // a millimetre that part hangs off it (thumb .. little; parts 1..3)
    double palmLeast = -0.0006, palmMost = 0.0004, palm = 3.0;  // m: the palm's nearest between these; a millimetre past them
    double facing[5] = {6, 6, 6, 6, 6};       // a pad not turned to the surface (1 - cosine)
    struct Aim {
        int finger = 0;
        float at[3] = {};
        double freely = 0.0, unit = 0.001;    // m: this far off costs nothing; a unit's worth past it
    };
    std::vector<Aim> aims;                    // pads to places of the thing (finger -1: the web between the thumb and the index finger)
    float fore[3] = {0, 0, -1};               // the forearm's way in the thing's axes
    double foreFree = 10.0, foreUnit = 4.0;   // degrees
    double wallUnit = 0.0;                    // m: a unit's worth past the wall (0: there's none)
    double start[kJoints] = {}, unit[kJoints] = {}, least[kJoints] = {}, most[kJoints] = {};
    double seatUnit[kSeat] = {15, 15, 15, 12, 12, 12};
    bool still[kSeat + kJoints] = {};         // held where it is
    double tendon = 10.0, alike = 14.0, limit = 1.0;
    double off = 0.0;                         // m: the index finger's last two parts this far off the thing (the trigger let go), 0: on it
    double tips[5] = {};                      // a closed fist: a millimetre the finger's last part hangs off the palm or the ball of the thumb
    double over = 0.0, overFree = 0.006, overUnit = 0.002;  // ... the thumb's last part off the index and the middle finger; m: its pad from the backs of their last joints
    double overFacing = 0.0;                  // ... its pad not turned to them (1 - cosine)
    double webbed = 0.0, webFree = 0.003;     // a millimetre the web between the thumb and the index finger is further off the thing than this (m)
    double rise = -90.0, riseUnit = 0.5;      // degrees: the straight wrist's forearm rises at least so much along the thing's y
};

struct Solver {
    const M67* thing = nullptr;
    Grid grid;
    std::vector<Model*> models;
    std::vector<std::vector<Model::Sample>> cuffs;
    std::vector<std::array<Pad, 5>> pads;
    std::vector<int> web;       // each hand's vertex there
    std::vector<std::array<Pad, 2>> backs;  // of the index finger and the middle one
    std::vector<std::array<float, 3>> points;
    Fit seat;   // (its base and centre, and how the seat's six move it)
    Want want;

    void Cuff(const Hand& h, float step) {
        cuffs.push_back({});
        std::map<std::array<int, 3>, int> had;
        for (size_t t = 0; t < h.tris.size(); t += 3) {
            if (h.triSet[t / 3] != kCuff)
                continue;
            for (size_t c = 0; c < 3; ++c) {
                const int v = h.weld[static_cast<size_t>(h.tris[t + c])];
                std::array<int, 3> key{};
                for (size_t k = 0; k < 3; ++k)
                    key[k] = static_cast<int>(std::lround(h.v[static_cast<size_t>(v)].pos[k] / step));
                if (had.insert({key, 1}).second)
                    cuffs.back().push_back({{v, v, v}, {1, 0, 0}, kCuff});
            }
        }
    }
    void Residuals(const Params& x, size_t which, std::vector<float>& r) const {
        const Model& model = *models[which];
        const double* joints = &x[kSeat];
        float bones[handpose::kBones][12], back[handpose::kBones][12], on[12], place[12];
        handpose::PoseJoints(PoseOf(joints), 1.0f, bones, 1.0f);
        for (int b = 0; b < handpose::kBones; ++b)
            grenadedraw::Invert(bones[b], back[b]);
        seat.Seat(x, on);
        grenadedraw::Invert(on, place);
        std::vector<float> at(model.h->v.size() * 3);
        for (size_t i = 0; i < model.h->v.size(); ++i)
            PoseVertex(model.h->v[i], bones, &at[i * 3]);
        double nearest[kSets], soft[kSets] = {}, count[kSets] = {};
        for (double& n : nearest)
            n = 0.1;
        double tip[5] = {0.1, 0.1, 0.1, 0.1, 0.1}, over[2] = {0.1, 0.1};
        std::vector<std::pair<int, double>> all;
        all.reserve(model.samples.size());
        double wall = 1.0;
        for (const Model::Sample& s : model.samples) {
            float p[3], q[3];
            for (size_t k = 0; k < 3; ++k)
                p[k] = s.w[0] * at[static_cast<size_t>(s.v[0]) * 3 + k] + s.w[1] * at[static_cast<size_t>(s.v[1]) * 3 + k] + s.w[2] * at[static_cast<size_t>(s.v[2]) * 3 + k];
            grenadedraw::Transform(place, p, q);
            const double d = grid.At(q);
            nearest[s.set] = std::min(nearest[s.set], d);
            all.push_back({s.set, d});
            r.push_back(static_cast<float>(kIn * std::max(0.0, -d - kAllow) * 1000.0));
            wall = std::min(wall, static_cast<double>(ToWall(q)));
            const int f = (s.set - 1) / 4, part = s.set == 0 ? 0 : (s.set - 1) % 4;
            if (part == 0)
                continue;
            if (part == 3 && (want.tips[f] > 0.0 || (f == 0 && want.over > 0.0))) {
                float local[3];
                const auto to = [&](int g, int e) {
                    grenadedraw::Transform(back[model.boneOf[g][e]], p, local);
                    return static_cast<double>(model.part[g][e].At(local));
                };
                if (f > 0)
                    tip[f] = std::min({tip[f], static_cast<double>(model.palm.At(p)), to(0, 1)});
                else
                    for (int g = 1; g < 3; ++g)
                        over[g - 1] = std::min({over[g - 1], to(g, 2), to(g, 3)});
            }
            double deep = 0.0;
            for (int g = 0; g < 5; ++g) {
                if (g == f || (f > 0 && g > 0 && std::abs(f - g) != 1))
                    continue;
                for (int e = 1; e < 4; ++e) {
                    if (part == 1 && e == 1 && f > 0 && g > 0)
                        continue;
                    float local[3];
                    grenadedraw::Transform(back[model.boneOf[g][e]], p, local);
                    if (model.part[g][e].Holds(local))
                        deep = std::max(deep, -static_cast<double>(model.part[g][e].At(local)) - 0.0002);
                }
            }
            if ((f > 0 && part > 1) || part == 3)  // (and in the palm)
                deep = std::max(deep, model.palm.Holds(p) ? -static_cast<double>(model.palm.At(p)) - 0.0002 : 0.0);
            r.push_back(static_cast<float>(4.0 * deep * 1000.0));
        }
        for (const Model::Sample& s : cuffs[which]) {
            float q[3];
            grenadedraw::Transform(place, &at[static_cast<size_t>(s.v[0]) * 3], q);
            r.push_back(static_cast<float>(kIn * std::max(0.0, 0.001 - static_cast<double>(grid.At(q))) * 1000.0));
            wall = std::min(wall, static_cast<double>(ToWall(q)));
        }
        r.push_back(want.wallUnit > 0.0 ? static_cast<float>(std::max(0.0, 0.002 - wall) / want.wallUnit) : 0.0f);
        for (const auto& m : points) {
            float p[3], local[3];
            grenadedraw::Transform(on, m.data(), p);
            double deep = model.palm.Holds(p) ? -static_cast<double>(model.palm.At(p)) : 0.0;
            for (int f = 0; f < 5; ++f)
                for (int s = 1; s < 4; ++s) {
                    grenadedraw::Transform(back[model.boneOf[f][s]], p, local);
                    if (model.part[f][s].Holds(local))
                        deep = std::max(deep, -static_cast<double>(model.part[f][s].At(local)));
                }
            r.push_back(static_cast<float>(kIn * std::max(0.0, deep - kAllow) * 1000.0));
        }
        // (Each part's nearest taken over its few nearest points, weighed by how near: no jump from one to the next as it turns.)
        for (const auto& a : all) {
            const double k = std::exp(-(a.second - nearest[a.first]) / 0.0003);
            soft[a.first] += k * a.second, count[a.first] += k;
        }
        for (int k = 0; k < kSets; ++k)
            if (count[k] > 0.0)
                nearest[k] = soft[k] / count[k];
        for (int f = 0; f < 5; ++f)
            for (int s = 1; s < 4; ++s) {
                const double off = f == 1 && want.off > 0.0 && s == 3 ? std::fabs(nearest[SetOf(f, s)] - want.off) : std::max(0.0, nearest[SetOf(f, s)] + (s == 1 ? 0.0 : kTouchDepth));
                r.push_back(static_cast<float>(want.pull[f][s] * off * 1000.0));
            }
        r.push_back(static_cast<float>(want.palm * (std::max(0.0, want.palmLeast - nearest[0]) + std::max(0.0, nearest[0] - want.palmMost)) * 1000.0));
        // The pads: turned to the surface, and at their places.
        float padAt[5][3];
        for (int f = 0; f < 5; ++f) {
            const Pad& pad = pads[which][static_cast<size_t>(f)];
            float p[3], o[3], q[3], out[3], n[3];
            grenadedraw::Transform(bones[pad.bone], pad.at, p), grenadedraw::Turn(bones[pad.bone], pad.out, o);
            grenadedraw::Transform(place, p, q), grenadedraw::Turn(place, o, out);
            std::memcpy(padAt[f], q, sizeof(q));
            for (int k = 0; k < 3; ++k) {
                float a[3] = {q[0], q[1], q[2]}, b[3] = {q[0], q[1], q[2]};
                a[k] += 0.003f, b[k] -= 0.003f;
                n[k] = grid.At(a) - grid.At(b);
            }
            Unit(n);
            r.push_back(static_cast<float>(want.facing[f] * std::max(0.0, 0.94 + static_cast<double>(Dot(n, out)))));  // (20 degrees off are free)
        }
        for (int f = 1; f < 5; ++f)
            if (want.tips[f] > 0.0)
                r.push_back(static_cast<float>(want.tips[f] * std::max(0.0, tip[f] - 0.0003) * 1000.0));
        if (want.webbed > 0.0) {
            float q[3];
            grenadedraw::Transform(place, &at[static_cast<size_t>(web[which]) * 3], q);
            r.push_back(static_cast<float>(want.webbed * std::max(0.0, static_cast<double>(grid.At(q)) - want.webFree) * 1000.0));
        }
        if (want.over > 0.0) {
            for (const double o : over)
                r.push_back(static_cast<float>(want.over * std::max(0.0, o - 0.0003) * 1000.0));
            float a[3], b[3], pad[3], ab[3], ap[3], off[3];
            grenadedraw::Transform(bones[backs[which][0].bone], backs[which][0].at, a), grenadedraw::Transform(bones[backs[which][1].bone], backs[which][1].at, b);
            grenadedraw::Transform(bones[pads[which][0].bone], pads[which][0].at, pad);
            Sub(b, a, ab), Sub(pad, a, ap);
            const float t = std::clamp(Dot(ap, ab) / Dot(ab, ab), 0.0f, 1.0f);
            for (int k = 0; k < 3; ++k)
                off[k] = ap[k] - t * ab[k];
            r.push_back(static_cast<float>(std::max(0.0, static_cast<double>(Length(off)) - want.overFree) / want.overUnit));
            float o[3], n1[3], n2[3], n[3];
            grenadedraw::Turn(bones[pads[which][0].bone], pads[which][0].out, o);
            grenadedraw::Turn(bones[backs[which][0].bone], backs[which][0].out, n1), grenadedraw::Turn(bones[backs[which][1].bone], backs[which][1].out, n2);
            for (int k = 0; k < 3; ++k)
                n[k] = n1[k] + n2[k];
            Unit(n), Unit(o);
            r.push_back(static_cast<float>(want.overFacing * std::max(0.0, 0.94 + static_cast<double>(Dot(n, o)))));
        }
        for (const Want::Aim& aim : want.aims) {
            float d[3], q[3];
            if (aim.finger < 0)
                grenadedraw::Transform(place, &at[static_cast<size_t>(web[which]) * 3], q);
            else
                std::memcpy(q, padAt[aim.finger], sizeof(q));
            Sub(q, aim.at, d);
            r.push_back(static_cast<float>(std::max(0.0, static_cast<double>(Length(d)) - aim.freely) / aim.unit));
        }
        {
            float way[3];
            grenadedraw::Turn(place, kForeRest, way);
            Unit(way);
            const double off = std::acos(std::clamp(static_cast<double>(Dot(way, want.fore)), -1.0, 1.0)) * 57.29577951;
            r.push_back(static_cast<float>(std::max(0.0, off - want.foreFree) / want.foreUnit));
            r.push_back(static_cast<float>(std::max(0.0, want.rise - std::asin(std::clamp(static_cast<double>(way[1]), -1.0, 1.0)) * 57.29577951) / want.riseUnit));
        }
        for (size_t i = 0; i < kJoints; ++i) {
            r.push_back(static_cast<float>((joints[i] - want.start[i]) / want.unit[i]));
            r.push_back(static_cast<float>(want.limit * (std::max(0.0, want.least[i] - joints[i]) + std::max(0.0, joints[i] - want.most[i]))));
        }
        for (size_t f = 0; f < 4; ++f)
            r.push_back(static_cast<float>((joints[f * 3 + 2] - 0.7 * joints[f * 3 + 1]) / want.tendon));
        for (size_t f = 1; f < 3; ++f)  // (middle, ring and little alike; the index has its own to do)
            for (size_t j = 0; j < 3; ++j)
                r.push_back(static_cast<float>((joints[f * 3 + j] - joints[f * 3 + 3 + j]) / want.alike));
    }
    void All(const Params& x, std::vector<float>& r) const {
        r.clear();
        for (size_t i = 0; i < models.size(); ++i)
            Residuals(x, i, r);
        for (size_t i = 0; i < kSeat; ++i)
            r.push_back(static_cast<float>(x[i] / want.seatUnit[i]));
    }
    static double Sum(const std::vector<float>& r) {
        double s = 0.0;
        for (float v : r)
            s += static_cast<double>(v) * v;
        return s;
    }
    // Levenberg-Marquardt, the differences taken about x. The cost where it ends.
    double Solve(Params& x, int steps) const {
        std::vector<size_t> of;
        for (size_t i = 0; i < kSeat + kJoints; ++i)
            if (!want.still[i])
                of.push_back(i);
        const size_t n = of.size();
        std::vector<float> r;
        All(x, r);
        double cost = Sum(r), damp = 1e-2;
        for (int step = 0; step < steps; ++step) {
            std::vector<std::vector<float>> col(n);
            std::atomic<size_t> next{0};
            std::vector<std::thread> pool;
            for (int t = 0; t < std::max(1, g_threads); ++t)
                pool.emplace_back([&]() {
                    for (size_t c; (c = next.fetch_add(1)) < n;) {
                        const double e = of[c] < 3 ? 0.04 : 0.12;
                        Params a = x, b = x;
                        a[of[c]] += e, b[of[c]] -= e;
                        std::vector<float> ra, rb;
                        All(a, ra), All(b, rb);
                        for (size_t k = 0; k < ra.size(); ++k)
                            ra[k] = static_cast<float>((static_cast<double>(ra[k]) - rb[k]) / (2 * e));
                        col[c].swap(ra);
                    }
                });
            for (auto& t : pool)
                t.join();
            std::vector<double> A(n * n, 0.0), g(n, 0.0);
            for (size_t a = 0; a < n; ++a) {
                for (size_t k = 0; k < r.size(); ++k)
                    g[a] += static_cast<double>(col[a][k]) * r[k];
                for (size_t b = a; b < n; ++b) {
                    double s = 0.0;
                    for (size_t k = 0; k < r.size(); ++k)
                        s += static_cast<double>(col[a][k]) * col[b][k];
                    A[a * n + b] = A[b * n + a] = s;
                }
            }
            bool better = false, done = false;
            for (int go = 0; go < 8 && !better; ++go) {
                std::vector<double> M(n * (n + 1));
                for (size_t i = 0; i < n; ++i) {
                    for (size_t j = 0; j < n; ++j)
                        M[i * (n + 1) + j] = A[i * n + j];
                    M[i * (n + 1) + i] += damp * (A[i * n + i] + 1e-3);
                    M[i * (n + 1) + n] = -g[i];
                }
                for (size_t i = 0; i < n; ++i)
                    for (size_t j = i + 1; j < n; ++j) {
                        const double q = M[j * (n + 1) + i] / M[i * (n + 1) + i];
                        if (q != 0.0)
                            for (size_t k = i; k <= n; ++k)
                                M[j * (n + 1) + k] -= q * M[i * (n + 1) + k];
                    }
                std::vector<double> d(n);
                double most = 0.0;
                for (size_t i = n; i-- > 0;) {
                    double s = M[i * (n + 1) + n];
                    for (size_t j = i + 1; j < n; ++j)
                        s -= M[i * (n + 1) + j] * d[j];
                    d[i] = s / M[i * (n + 1) + i], most = std::max(most, std::fabs(d[i]));
                }
                const double cut = most > 6.0 ? 6.0 / most : 1.0;
                Params y = x;
                for (size_t i = 0; i < n; ++i)
                    y[of[i]] += d[i] * cut;
                std::vector<float> ry;
                All(y, ry);
                const double c = Sum(ry);
                if (c < cost - 1e-7) {
                    better = true, done = cost - c < 2e-5 * cost && most < 0.05;
                    x = y, cost = c, damp = std::max(1e-5, damp * 0.4), r.swap(ry);
                } else {
                    damp *= 4.0;
                }
            }
            if (!better || done)
                break;
        }
        return cost;
    }
    // The thing moved along the palm's normal till it lies on the open hand's palm. How far out of where it was.
    float LayOn(const double* joints) {
        float bones[handpose::kBones][12], f[3], t[3], n[3], was[3] = {seat.base[3], seat.base[7], seat.base[11]};
        handpose::PoseJoints(PoseOf(joints), 1.0f, bones, 1.0f);
        Axes(0, f, t, n);
        float out = 0.07f;
        for (; out > -0.07f; out -= 0.0005f) {
            for (int k = 0; k < 3; ++k)
                seat.base[k * 4 + 3] = was[k] + out * n[k];
            float place[12], nearest = 1.0f;
            grenadedraw::Invert(seat.base, place);
            for (size_t m = 0; m < models.size(); ++m)
                for (const Model::Sample& s : models[m]->samples) {
                    float at[3], q[3] = {}, l[3];
                    if (s.set != 0 && (s.set - 1) % 4 != 0)
                        continue;
                    for (int c = 0; c < 3; ++c) {
                        PoseVertex(models[m]->h->v[static_cast<size_t>(s.v[c])], bones, at);
                        for (int k = 0; k < 3; ++k)
                            q[k] += s.w[c] * at[k];
                    }
                    grenadedraw::Transform(place, q, l);
                    nearest = std::min(nearest, grid.At(l));
                }
            if (nearest < 0.0004f)
                break;
        }
        return out;
    }
    void Points(float step, float over) {
        for (Model* m : models)
            m->Points(step);
        Surface none;
        M67Points(*thing, none, over, over, points);
    }
};

void Prepare(Solver& s, const File& f, const M67& thing, float cell, float step, float over, int only = -1) {
    static Model models[2];
    s.thing = &thing;
    s.grid.Build(thing.body, thing.bodyBare, 0.02f, cell);
    for (int k = 0; k < 2; ++k) {
        if (only >= 0 && k != only)
            continue;
        if (!models[k].h)
            models[k].Make(f.hand[k], step);
        s.models.push_back(&models[k]);
        s.Cuff(f.hand[k], 0.006f);
        std::array<Pad, 5> pads;
        for (int g = 0; g < 5; ++g)
            pads[static_cast<size_t>(g)] = PadOf(f.hand[k], g);
        s.pads.push_back(pads);
        s.web.push_back(WebOf(f.hand[k]));
        s.backs.push_back({BackOf(f.hand[k], 1, 3, 0.2f), BackOf(f.hand[k], 2, 3, 0.2f)});
    }
    s.Points(step, over);
    std::memcpy(s.want.least, kLeast, sizeof(kLeast)), std::memcpy(s.want.most, kMost, sizeof(kMost)), std::memcpy(s.want.unit, kUnit, sizeof(kUnit));
}

// ---------------------------------------------------------------- the jet's own recorded hand on a stick, as joints

// The joints whose bones lie nearest a table of moves (after each finger's first, second and third joint, the left's layout), by places of each part. The
// farthest any of them is off (mm).
double JointsOf(const float (*held)[3][12], double* out) {
    float joint[5][4][3];
    handpose::Joints(joint);
    std::vector<std::array<float, 3>> want;
    std::vector<std::pair<int, std::array<float, 3>>> from;
    for (int f = 0; f < 5; ++f)
        for (int d = 1; d < 4; ++d) {
            int bone = 0;
            for (int b = 0; b < handpose::kBones; ++b)
                if (handpose::FingerOf(b) == f && handpose::DepthOf(b) == d)
                    bone = b;
            for (int e = 0; e < 3; ++e) {
                std::array<float, 3> p{}, q{};
                for (size_t k = 0; k < 3; ++k)
                    p[k] = joint[f][e == 1 ? d : d - 1][k] + (e == 2 ? 0.015f * meshdump::kPalm[k] : 0.0f);
                grenadedraw::Transform(held[f][d - 1], p.data(), q.data());
                from.push_back({bone, p}), want.push_back(q);
            }
        }
    const auto residuals = [&](const Params& x, std::vector<double>& r) {
        float bones[handpose::kBones][12];
        handpose::PoseJoints(PoseOf(x.data()), 1.0f, bones, 1.0f);
        r.clear();
        for (size_t i = 0; i < want.size(); ++i) {
            float q[3];
            grenadedraw::Transform(bones[from[i].first], from[i].second.data(), q);
            for (size_t k = 0; k < 3; ++k)
                r.push_back(1000.0 * (q[k] - want[i][k]));
        }
        for (size_t i = 0; i < kJoints; ++i)
            r.push_back(0.02 * (x[i] - kStart[i]));
    };
    Params x(kStart, kStart + kJoints);
    std::vector<double> r, a, b;
    residuals(x, r);
    double cost = 0.0, damp = 1e-2;
    for (double v : r)
        cost += v * v;
    constexpr size_t n = kJoints;
    for (int step = 0; step < 300; ++step) {
        std::vector<std::vector<double>> col(n);
        for (size_t i = 0; i < n; ++i) {
            Params y = x;
            y[i] += 0.1, residuals(y, a), y[i] -= 0.2, residuals(y, b);
            for (size_t k = 0; k < a.size(); ++k)
                a[k] = (a[k] - b[k]) / 0.2;
            col[i] = a;
        }
        std::vector<double> M(n * (n + 1), 0.0), d(n);
        for (size_t i = 0; i < n; ++i) {
            for (size_t j = 0; j < n; ++j)
                for (size_t k = 0; k < r.size(); ++k)
                    M[i * (n + 1) + j] += col[i][k] * col[j][k];
            M[i * (n + 1) + i] *= 1.0 + damp;
            for (size_t k = 0; k < r.size(); ++k)
                M[i * (n + 1) + n] -= col[i][k] * r[k];
        }
        for (size_t i = 0; i < n; ++i)
            for (size_t j = i + 1; j < n; ++j) {
                const double q = M[j * (n + 1) + i] / M[i * (n + 1) + i];
                for (size_t k = i; k <= n; ++k)
                    M[j * (n + 1) + k] -= q * M[i * (n + 1) + k];
            }
        for (size_t i = n; i-- > 0;) {
            double s = M[i * (n + 1) + n];
            for (size_t j = i + 1; j < n; ++j)
                s -= M[i * (n + 1) + j] * d[j];
            d[i] = s / M[i * (n + 1) + i];
        }
        Params y = x;
        for (size_t i = 0; i < n; ++i)
            y[i] += std::clamp(d[i], -15.0, 15.0);
        residuals(y, a);
        double c = 0.0;
        for (double v : a)
            c += v * v;
        if (c < cost)
            damp = std::max(1e-6, damp * 0.4), x = y, r = a, cost = c;
        else if ((damp *= 4.0) > 1e6)
            break;
    }
    std::copy(x.begin(), x.end(), out);
    double most = 0.0;
    for (size_t i = 0; i < want.size() * 3; ++i)
        most = std::max(most, std::fabs(r[i]));
    return most;
}

// The hand's own ways (along its fingers, to its thumb) laid on two ways of the thing's, and the hand's place `held` on the thing's place `there`: the thing in
// the hand's bind space.
void Lay(const float* f, const float* t, const float* held, const float* there, float* base) {
    const auto frame = [](const float* a, const float* b, float (*o)[3]) {  // a, b made square to it, a x b
        std::memcpy(o[0], a, 12), std::memcpy(o[1], b, 12);
        Unit(o[0]);
        const float d = Dot(o[1], o[0]);
        for (int k = 0; k < 3; ++k)
            o[1][k] -= d * o[0][k];
        Unit(o[1]);
        Cross(o[0], o[1], o[2]);
    };
    float hf[3], ht[3], hn[3], h[3][3], o[3][3];
    Axes(0, hf, ht, hn);
    frame(hf, ht, h), frame(f, t, o);
    for (int k = 0; k < 3; ++k)
        for (int c = 0; c < 3; ++c)
            base[k * 4 + c] = h[0][k] * o[0][c] + h[1][k] * o[1][c] + h[2][k] * o[2][c];
    for (int k = 0; k < 3; ++k)
        base[k * 4 + 3] = held[k] - (base[k * 4] * there[0] + base[k * 4 + 1] * there[1] + base[k * 4 + 2] * there[2]);
}

handpose::JointPose Rounded(const double* x) {
    double y[kJoints];
    for (int i = 0; i < kJoints; ++i)
        y[i] = std::round(x[i] * 10.0) * 0.1;
    return PoseOf(y);
}
void JointsFrom(const handpose::JointPose& p, double* x) {
    for (int i = 0; i < 12; ++i)
        x[i] = p.finger[i / 3][i % 3];
    for (int i = 0; i < 4; ++i)
        x[12 + i] = p.fingerApart[i];
    x[16] = p.thumbSpread, x[17] = p.thumbOut, x[18] = p.thumbRoll, x[19] = p.thumbBase, x[20] = p.thumbKnuckle, x[21] = p.thumbLast;
}

std::string g_folder = ".";
int g_size = 520;
void Picture(const File& f, const M67& thing, int side, const float* on, const float (*bones)[12], const float* middle, float span, const std::string& name) {
    grenadelook::Scene s;
    float mid[3] = {side ? -middle[0] : middle[0], middle[1], middle[2]};
    HandScene(f.hand[side], bones, on, side == 1, s);
    ThingScene(thing, side == 1, kSteel, s);
    Shot shots[8];
    std::memcpy(shots, kRound, sizeof(shots));
    if (side)  // (the same views of the mirrored thing: from its own side)
        for (Shot& v : shots)
            v.from[0] = -v.from[0];
    Shots(s, mid, span, shots, 8, 4, g_size, g_folder + "\\" + name + ".bmp", (side ? "right, " : "left, ") + name);
}

// ---------------------------------------------------------------- the fits

int Said(const File& f, const M67* thing, const float* on, const handpose::JointPose& pose, float (*bones)[12]) {
    int bad = 0;
    handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
    for (int k = 0; k < 2; ++k) {
        Judged j;
        Judge(thing[k], f.hand[k], on, bones, 0.0005f, j);
        SayJudged(f.hand[k], j);
        bad += j.Deepest() <= 1.5f ? 0 : 1;
    }
    return bad;
}

// From many starts the best, then from beside it, then with the points closer together. Each start: the open hand with the thing laid on its palm, from which
// it closes (started closed about the thing, the skin is in it on both sides and never finds out).
constexpr double kOpenHand[kJoints] = {25, 25, 15, 25, 25, 15, 25, 25, 15, 25, 25, 15, 4, 1, -3, -6, 12, 20, 0, 0, 5, 5};
struct Go {
    float base[12] = {};
};
void Search(Solver& s, const std::vector<Go>& starts, int tries, float finer, float over, Params& best, float* bestBase) {
    const double t0 = Now();
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    double bestCost = 1e30;
    for (size_t i = 0; i < starts.size(); ++i) {
        std::memcpy(s.seat.base, starts[i].base, sizeof(s.seat.base));
        const float laid = s.LayOn(kOpenHand);
        Params p(kSeat + kJoints, 0.0);
        std::copy(kOpenHand, kOpenHand + kJoints, p.begin() + kSeat);
        const double cost = s.Solve(p, 40);
        std::printf("  start %d (laid %.0f mm out): %.1f, seat %.1f %.1f %.1f mm %.0f %.0f %.0f degrees (%.0f s)\n", static_cast<int>(i), laid * 1000.0f, cost, p[0], p[1], p[2], p[3], p[4], p[5], Now() - t0);
        if (cost < bestCost)
            bestCost = cost, best = p, std::memcpy(bestBase, s.seat.base, sizeof(s.seat.base));
    }
    std::memcpy(s.seat.base, bestBase, sizeof(s.seat.base));
    for (int k = 0; k < tries; ++k) {
        Params p = best;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < p.size(); ++i)
            if (!s.want.still[i])
                p[i] += off(random) * by * (i < 3 ? 2.0 : i < 6 ? 4.0 : 6.0);
        const double cost = s.Solve(p, 30);
        if (cost < bestCost)
            bestCost = cost, best = p;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, cost, bestCost, Now() - t0);
    }
    if (finer > 0.0f) {
        s.Points(finer, over);
        bestCost = s.Solve(best, 40);
        std::printf("  with the points closer together: %.2f (%.0f s)\n", bestCost, Now() - t0);
    }
}

// Where the middle of what a closed hand holds is (between the joints of its middle and ring fingers, their knuckles to their tips), in the bind space.
void HeldMiddle(const double* joints, float* out) {
    float bones[handpose::kBones][12], joint[5][4][3], p[3], sum[3] = {};
    handpose::PoseJoints(PoseOf(joints), 1.0f, bones, 1.0f);
    handpose::Joints(joint);
    int n = 0;
    for (int f = 2; f < 4; ++f)
        for (int d = 0; d < 4; ++d) {
            int bone = 0;
            for (int b = 0; b < handpose::kBones; ++b)
                if (handpose::FingerOf(b) == f && handpose::DepthOf(b) == std::max(1, d))
                    bone = b;
            grenadedraw::Transform(bones[bone], joint[f][d], p);
            for (int k = 0; k < 3; ++k)
                sum[k] += p[k];
            ++n;
        }
    for (int k = 0; k < 3; ++k)
        out[k] = sum[k] / static_cast<float>(n);
}

// The stick's own places, about its foot (measured in its mesh): the shaft's middle under the trigger, which way it leans, the trigger's front, the lower of
// the two buttons on the head's back.
constexpr float kShaft[3] = {0.0f, 0.052f, 0.004f};
constexpr float kShaftUp[3] = {0.0f, 0.985f, -0.174f};
constexpr float kTriggerFront[3] = {-0.0005f, 0.0945f, -0.0418f};
constexpr float kButton[3] = {0.0330f, 0.1270f, 0.0135f};

Want::Aim AimAt(int finger, float x, float y, float z, double freely, double unit) {
    Want::Aim a;
    a.finger = finger, a.at[0] = x, a.at[1] = y, a.at[2] = z, a.freely = freely, a.unit = unit;
    return a;
}
void StickWants(Solver& s, const double* jet) {
    std::copy(jet, jet + kJoints, s.want.start);
    for (int i = 0; i < kJoints; ++i)
        s.want.unit[i] = i < 12 ? 14.0 : i < 16 ? 5.0 : 12.0;
    s.want.aims = {AimAt(1, kTriggerFront[0], kTriggerFront[1], kTriggerFront[2], 0.004, 0.0015),
                   AimAt(2, 0.012f, 0.066f, -0.002f, 0.011, 0.003), AimAt(3, 0.012f, 0.048f, 0.000f, 0.011, 0.003), AimAt(4, 0.013f, 0.032f, 0.002f, 0.012, 0.003),
                   AimAt(0, 0.015f, 0.135f, 0.0105f, 0.007, 0.002), AimAt(-1, 0.0f, 0.096f, 0.0180f, 0.003, 0.0015)};
    s.want.least[18] = -15.0, s.want.least[19] = -8.0, s.want.least[20] = 6.0, s.want.least[21] = 6.0;  // (the thumb a little bent, as a resting one is)
    const float fore[3] = {0.0f, 0.06f, -0.998f};
    std::memcpy(s.want.fore, fore, sizeof(fore));
    s.want.foreFree = 10.0, s.want.foreUnit = 3.0;
    s.want.pull[1][2] = 1.0, s.want.pull[1][3] = 6.0;   // (the index finger's last part on the trigger; its middle one goes round the edge)
    s.want.pull[0][2] = 0.5, s.want.pull[0][3] = 5.0;
    std::memcpy(s.seat.centre, kShaft, sizeof(kShaft));
}
int FitStick(const File& f, int tries) {
    static M67 thing[2];
    for (int k = 0; k < 2; ++k)
        MakeStick(f, k, thing[k]);
    double jet[kJoints];
    std::printf("the jet's right hand as joints: %.1f mm off at most\n", JointsOf(jetgrips::kStickFingers, jet));
    static Solver s;
    Prepare(s, f, thing[0], 0.0007f, 0.006f, 0.005f);
    StickWants(s, jet);
    std::vector<Go> starts;
    float held[3];
    HeldMiddle(jet, held);
    for (float turn : {15.0f, 25.0f, 35.0f})      // the hand round the shaft: from straight behind towards its own side
        for (float up : {0.008f, 0.012f, 0.016f}) {
            const float a = turn * 0.01745329f, along[3] = {std::sin(a), 0.0f, -std::cos(a)}, there[3] = {kShaft[0], kShaft[1] + up, kShaft[2] - 0.17f * up};
            Go g;
            Lay(along, kShaftUp, held, there, g.base);
            starts.push_back(g);
        }
    Params best;
    float base[12], on[12], rigid[12], bones[handpose::kBones][12];
    Search(s, starts, tries, 0.0035f, 0.003f, best, base);
    s.seat.Seat(best, on), grenadedraw::Rigid(on, rigid);
    std::printf("det %.4f\n", grenadedraw::Det3(rigid));
    SayRow("kStickOn ", rigid);
    const handpose::JointPose pose = Rounded(&best[kSeat]);
    SayPose("kStickFingers ", pose);
    const int bad = Said(f, thing, rigid, pose, bones);
    const float middle[3] = {0.0f, 0.075f, 0.0f};
    for (int k = 0; k < 2; ++k)
        Picture(f, thing[k], k, rigid, bones, middle, 0.22f, k ? "stick_right" : "stick_left");
    return bad;
}

// The trigger let go: the index finger alone, unbent till its pad is a good centimetre ahead of the trigger and out to the finger's own side.
int FitReady(const File& f) {
    static M67 thing[2];
    for (int k = 0; k < 2; ++k)
        MakeStick(f, k, thing[k]);
    static Solver s;
    Prepare(s, f, thing[0], 0.0007f, 0.0035f, 0.003f);
    double from[kJoints];
    JointsFrom(cabinholds::kStickFingers, from);
    StickWants(s, from);
    for (int i = 0; i < kSeat + kJoints; ++i)
        s.want.still[i] = !(i >= kSeat && (i < kSeat + 3 || i == kSeat + 12));
    s.want.aims = {AimAt(1, kTriggerFront[0] - 0.0155f, kTriggerFront[1] + 0.0015f, kTriggerFront[2] - 0.0095f, 0.0005, 0.0005)};
    s.want.pull[1][1] = s.want.pull[1][2] = s.want.pull[1][3] = 0.0, s.want.facing[1] = 2.0;
    s.want.tendon = 40.0;
    for (int i = 0; i < 3; ++i)
        s.want.unit[i] = 40.0;
    std::memcpy(s.seat.base, cabinholds::kStickOn, sizeof(s.seat.base));
    Params p(kSeat + kJoints, 0.0);
    std::copy(from, from + kJoints, p.begin() + kSeat);
    {   // (looked for all over first: between the finger beside it, the stick's head and the trigger there are several hollows)
        double best = 1e30;
        Params at = p;
        std::vector<float> r;
        for (double k = -9.0; k <= 27.0; k += 6.0)
            for (double m = 6.0; m <= 48.0; m += 7.0)
                for (double l = 2.0; l <= 18.0; l += 8.0)
                    for (double a = 9.0; a <= 15.0; a += 3.0) {
                        p[kSeat] = k, p[kSeat + 1] = m, p[kSeat + 2] = l, p[kSeat + 12] = a;
                        s.All(p, r);
                        if (const double c = Solver::Sum(r); c < best)
                            best = c, at = p;
                    }
        p = at;
        std::printf("  from %.0f %.0f %.0f, %.0f: %.2f\n", p[kSeat], p[kSeat + 1], p[kSeat + 2], p[kSeat + 12], best);
    }
    std::printf("  %.2f\n", s.Solve(p, 60));
    float was[3], is[3], place[12], moved[handpose::kBones][12];
    grenadedraw::Invert(cabinholds::kStickOn, place);
    const Pad& pad = s.pads[0][1];
    for (int k = 0; k < 2; ++k) {
        float q[3];
        handpose::PoseJoints(PoseOf(k ? &p[kSeat] : from), 1.0f, moved, 1.0f);
        grenadedraw::Transform(moved[pad.bone], pad.at, q), grenadedraw::Transform(place, q, k ? is : was);
    }
    std::printf("  the pad pulls %.1f mm (%.1f %.1f %.1f)\n", std::sqrt((is[0] - was[0]) * (is[0] - was[0]) + (is[1] - was[1]) * (is[1] - was[1]) + (is[2] - was[2]) * (is[2] - was[2])) * 1000.0f,
                (was[0] - is[0]) * 1000.0f, (was[1] - is[1]) * 1000.0f, (was[2] - is[2]) * 1000.0f);
    const handpose::JointPose pose = Rounded(&p[kSeat]);
    SayPose("kStickReady ", pose);
    float bones[handpose::kBones][12];
    const int bad = Said(f, thing, cabinholds::kStickOn, pose, bones);
    const float middle[3] = {0.0f, 0.075f, 0.0f};
    Picture(f, thing[0], 0, cabinholds::kStickOn, bones, middle, 0.22f, "ready_left");
    return bad;
}

// The mod's own closed fist (handpose.h's, the thumb folded over the fingers) as joints.
double FistJoints(double* out) {
    handpose::Fingers fist;
    for (float& c : fist.curl)
        c = 1.0f;
    fist.thumb = 1.0f;
    float bones[handpose::kBones][12], held[5][3][12];
    handpose::Pose(fist, 1.0f, bones);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) >= 0 && handpose::DepthOf(b) > 0)
            std::memcpy(held[handpose::FingerOf(b)][handpose::DepthOf(b) - 1], bones[b], sizeof(bones[b]));
    return JointsOf(held, out);
}
inline constexpr Shot kGripRound[8] = {{"from his eyes", {0.33f, 0.094f, 0.94f}, {0, 1, 0}}, {"from the left", {-1, 0, 0}, {0, 1, 0}},
                                       {"from the right", {1, 0, 0}, {0, 1, 0}},             {"from the screen", {0, 0, -1}, {0, 1, 0}},
                                       {"from above", {0, 1, 0.001f}, {0, 0, -1}},           {"from below", {0, -1, 0.001f}, {0, 0, 1}},
                                       {"from his eyes at the glass", {0.75f, 0.10f, 0.65f}, {0, 1, 0}}, {"from ahead and right", {0.7f, 0.3f, -0.65f}, {0, 1, 0}}};
void GripPicture(const File& f, int side, const float* on, const float (*bones)[12], const std::string& name) {
    M67 bar;
    MakeHandle(bar, false);
    grenadelook::Scene s;
    HandScene(f.hand[side], bones, on, side == 1, s);
    ThingScene(bar, side == 1, kSteel, s);
    Shot shots[8];
    std::memcpy(shots, kGripRound, sizeof(shots));
    if (side)
        for (Shot& v : shots)
            v.from[0] = -v.from[0];
    const float mid[3] = {0.0f, -0.035f, 0.0f};
    Shots(s, mid, 0.20f, shots, 8, 4, g_size, g_folder + "\\" + name + ".bmp", (side ? "right, " : "left, ") + name);
}
struct GripTry {
    double tips = 1.0, over = 4.0, round = 1.0, last = 3.0, facing = 6.0, rise = 30.0, bent = 6.0, web = 2.0;
    double thumb[6] = {0, 25, 60, 15, 25, 55};  // spread, out, roll, base, knuckle, last: at ease
    double thumbUnit[6] = {12, 12, 4, 12, 6, 4};
};
GripTry g_grip;
// A power grip on a bar alone (no panel, no wall, no arm: how the hand then stands about the bar is chosen after it, by the table it prints).
int FitGrip(const File& f, int tries) {
    static M67 thing;
    AddRod(0.0f, 0.0f, g_bar.half, g_bar.faces, -0.16f, 0.16f, 0.002f, thing);
    Finished(thing);
    static Solver s;
    Prepare(s, f, thing, 0.0008f, 0.006f, 0.005f);
    double fist[kJoints];
    std::printf("the closed fist as joints: %.1f mm off at most\n", FistJoints(fist));
    std::copy(fist, fist + kJoints, s.want.start);
    for (int i = 0; i < kJoints; ++i)
        s.want.unit[i] = i < 12 ? 20.0 : i < 16 ? 5.0 : 14.0;
    for (int j = 0; j < 6; ++j)
        s.want.start[16 + j] = g_grip.thumb[j], s.want.unit[16 + j] = g_grip.thumbUnit[j];
    s.want.least[18] = -15.0, s.want.least[19] = -8.0, s.want.least[20] = 6.0, s.want.least[21] = 6.0;
    s.want.foreFree = 180.0, s.want.rise = g_grip.rise, s.want.overFacing = 0.0, s.want.limit = 4.0, s.want.tendon = 14.0, s.want.webbed = g_grip.web;
    for (int g = 0; g < 4; ++g)
        s.want.least[g * 3 + 2] = g_grip.bent;  // (no last joint straight in a fist)
    for (int g = 0; g < 5; ++g) {
        for (int e = 1; e < 4; ++e)
            s.want.pull[g][e] = g == 0 ? 0.0 : e == 1 ? 1.5 : e == 2 ? g_grip.round : g_grip.last;
        s.want.facing[g] = g ? 1.0 : 0.0;
    }
    float joint[5][4][3], hf[3], ht[3], hn[3];
    handpose::Joints(joint);
    Axes(0, hf, ht, hn);
    std::vector<Go> starts;
    for (float tilt : {10.0f, 20.0f, 30.0f})       // the bar's upper end leaning ahead in the hand
        for (float back : {0.010f, 0.018f}) {      // ... so far behind the knuckles of the middle finger and the ring finger
            const float a = tilt * 0.01745329f, along[3] = {0.0f, std::sin(a), -std::cos(a)}, thumb[3] = {0.0f, std::cos(a), std::sin(a)}, none[3] = {};
            float held[3];
            for (int k = 0; k < 3; ++k)
                held[k] = 0.5f * (joint[2][0][k] + joint[3][0][k]) - back * hf[k] + (0.024f + g_bar.half) * hn[k];
            Go g;
            Lay(along, thumb, held, none, g.base);
            starts.push_back(g);
        }
    const double t0 = Now();
    double bestCost = 1e30;
    Params best;
    float base[12] = {};
    for (size_t i = 0; i < starts.size(); ++i) {
        std::memcpy(s.seat.base, starts[i].base, sizeof(s.seat.base));
        s.LayOn(kOpenHand);
        Params p(kSeat + kJoints, 0.0);
        std::copy(kOpenHand, kOpenHand + kJoints, p.begin() + kSeat);
        // First the fingers round the bar with the thumb held away, then the thumb over them.
        s.want.over = s.want.overFacing = 0.0;
        for (int g = 1; g < 5; ++g)
            s.want.tips[g] = 0.0;
        for (int j = 16; j < kJoints; ++j)
            s.want.still[kSeat + j] = true;
        s.want.still[1] = true;  // (up and down the bar is all the same)
        p[kSeat + 16] = 25.0, p[kSeat + 17] = 40.0;
        const double open = s.Solve(p, 30);
        for (int j = 16; j < kJoints; ++j)
            s.want.still[kSeat + j] = false;
        s.want.over = g_grip.over, s.want.overFacing = g_grip.facing;
        for (int g = 1; g < 5; ++g)
            s.want.tips[g] = g_grip.tips;
        const double cost = s.Solve(p, 40);
        std::printf("  start %d: %.1f, %.1f, seat %.1f %.1f %.1f mm %.0f %.0f %.0f degrees (%.0f s)\n", static_cast<int>(i), open, cost, p[0], p[1], p[2], p[3], p[4], p[5], Now() - t0);
        if (cost < bestCost)
            bestCost = cost, best = p, std::memcpy(base, s.seat.base, sizeof(base));
    }
    std::memcpy(s.seat.base, base, sizeof(base));
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    for (int k = 0; k < tries; ++k) {
        Params p = best;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < p.size(); ++i)
            if (!s.want.still[i])
                p[i] += off(random) * by * (i < 3 ? 2.0 : i < 6 ? 4.0 : 6.0);
        const double cost = s.Solve(p, 30);
        if (cost < bestCost)
            bestCost = cost, best = p;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, cost, bestCost, Now() - t0);
    }
    s.Points(0.0035f, 0.003f);
    bestCost = s.Solve(best, 40);
    std::printf("  with the points closer together: %.2f (%.0f s)\n", bestCost, Now() - t0);
    float on[12], rigid[12], bones[handpose::kBones][12];
    s.seat.Seat(best, on), grenadedraw::Rigid(on, rigid);
    SayRow("kGripOn ", rigid);
    const handpose::JointPose pose = Rounded(&best[kSeat]);
    SayPose("kGripFingers ", pose);
    const M67 both[2] = {thing, thing};
    const int bad = Said(f, both, rigid, pose, bones);
    float place[12], reach[2] = {};
    grenadedraw::Invert(rigid, place);
    for (int k = 0; k < 2; ++k)
        for (const int v : f.hand[k].tris) {
            float p[3], q[3];
            PoseVertex(f.hand[k].v[static_cast<size_t>(v)], bones, p), grenadedraw::Transform(place, p, q);
            if (f.hand[k].setOf[static_cast<size_t>(v)] != kCuff && f.hand[k].setOf[static_cast<size_t>(v)] != 0)
                reach[k] = std::max(reach[k], std::hypot(q[0], q[2]));
        }
    std::printf("  the fingers' backs up to %.1f and %.1f mm from the bar's middle line\n", reach[0] * 1000.0f, reach[1] * 1000.0f);
    {   // The closed ring in numbers: each tip from the palm or the ball of the thumb, the thumb from the two fingers under it; the daylight; how the hand rises.
        float back[handpose::kBones][12], way[3];
        for (int b = 0; b < handpose::kBones; ++b)
            grenadedraw::Invert(bones[b], back[b]);
        grenadedraw::Turn(place, kForeRest, way), Unit(way);
        for (int k = 0; k < 2; ++k) {
            const Model& model = *s.models[static_cast<size_t>(k)];
            double tip[5] = {1, 1, 1, 1, 1}, thumbTo[2] = {1, 1}, mean = 0.0;
            for (const Model::Sample& q : model.samples) {
                const int g = (q.set - 1) / 4, part = q.set == 0 ? 0 : (q.set - 1) % 4;
                if (part != 3)
                    continue;
                float at[3], pt[3] = {}, local[3];
                for (int c = 0; c < 3; ++c) {
                    PoseVertex(f.hand[k].v[static_cast<size_t>(q.v[c])], bones, at);
                    for (int m = 0; m < 3; ++m)
                        pt[m] += q.w[c] * at[m];
                }
                const auto to = [&](int g2, int e) {
                    grenadedraw::Transform(back[model.boneOf[g2][e]], pt, local);
                    return static_cast<double>(model.part[g2][e].At(local));
                };
                if (g)
                    tip[g] = std::min({tip[g], static_cast<double>(model.palm.At(pt)), to(0, 1), to(0, 2)});
                else
                    for (int g2 = 1; g2 < 3; ++g2)
                        thumbTo[g2 - 1] = std::min({thumbTo[g2 - 1], to(g2, 2), to(g2, 3)});
            }
            float from[3] = {};
            const double light = DaylightRound(f.hand[k], bones, rigid, thing, from, &mean);
            std::printf("  %s: tips off the palm or the thumb's ball %.1f %.1f %.1f %.1f mm, the thumb off the index %.1f and the middle finger %.1f; daylight %.0f mm2 at the most (from %.2f %.2f %.2f), %.1f in the middle\n",
                        f.hand[k].name.c_str(), tip[1] * 1000, tip[2] * 1000, tip[3] * 1000, tip[4] * 1000, thumbTo[0] * 1000, thumbTo[1] * 1000, light, from[0], from[1], from[2], mean);
        }
        std::printf("  the straight wrist's forearm rises %.0f degrees\n", std::asin(way[1]) * 57.29578f);
    }
    // How it may stand about the bar: for every turn how far it keeps from the wall beside, and how far the bar's middle has to be before the panel.
    for (int turn = -60; turn <= 60; turn += 10) {
        const float a = static_cast<float>(turn) * 0.01745329f, c = std::cos(a), n = std::sin(a);
        float wall[2] = {1, 1}, ahead[2] = {}, way[3];
        for (int k = 0; k < 2; ++k)
            for (const int v : f.hand[k].tris) {
                float p[3], q[3];
                PoseVertex(f.hand[k].v[static_cast<size_t>(v)], bones, p), grenadedraw::Transform(place, p, q);
                const float t[3] = {c * q[0] + n * q[2], q[1] - 0.045f, c * q[2] - n * q[0]};
                wall[k] = std::min(wall[k], ToWall(t)), ahead[k] = std::max(ahead[k], -t[2]);
            }
        grenadedraw::Turn(place, kForeRest, way), Unit(way);
        std::printf("    turned %d: %.0f and %.0f mm from the wall, %.0f and %.0f ahead of the bar; the straight wrist's forearm %.2f %.2f %.2f\n", turn, wall[0] * 1000, wall[1] * 1000, ahead[0] * 1000, ahead[1] * 1000,
                    c * way[0] + n * way[2], way[1], c * way[2] - n * way[0]);
    }
    char name[64];
    std::snprintf(name, sizeof(name), "grip_%.0f_%.0f_%.0f", g_bar.half * 2000.0f, g_grip.rise, g_grip.web * 10);
    for (int k = 0; k < 2; ++k)
        GripPicture(f, k, rigid, bones, std::string(name) + (k ? "_r" : "_l"));
    return bad;
}

// The toy: toyrows.h's hold of it (fitted on the toy a soldier finds, tools/toyfit.cpp), its thumb and index finger laid on the tank's own copy.
int FitToy(const File& f, int side) {
    M67 thing;
    MakeToy(f, side == 1, thing);
    const auto solver = std::make_unique<Solver>();  // (one for each glove: it is run for both, and Prepare only adds to it)
    Solver& s = *solver;
    Prepare(s, f, thing, 0.0007f, 0.0025f, 0.002f, side);
    double from[kJoints];
    JointsFrom(toyrows::kFingers[side][toyrows::kMarines], from);
    std::copy(from, from + kJoints, s.want.start);
    for (int i = 0; i < kSeat + kJoints; ++i)
        s.want.still[i] = i < kSeat || (i >= kSeat + 3 && i < kSeat + 12) || (i > kSeat + 12 && i < kSeat + 16);
    for (int i = 0; i < kJoints; ++i)
        s.want.unit[i] = 6.0, s.want.least[i] = -90.0, s.want.most[i] = 120.0;
    for (int g = 0; g < 5; ++g)
        for (int k = 1; k < 4; ++k)
            s.want.pull[g][k] = g < 2 && k == 3 ? 5.0 : 0.0;
    s.want.palmMost = 1.0, s.want.foreFree = 180.0, s.want.tendon = 1000.0, s.want.alike = 1000.0;
    for (double& w : s.want.facing)
        w = 0.0;
    float on[12], bones[handpose::kBones][12];
    std::memcpy(on, cabinholds::kToyOn[side], sizeof(on));
    if (side)
        handpose::Mirror(on, on);
    std::memcpy(s.seat.base, on, sizeof(on));
    Params p(kSeat + kJoints, 0.0);
    std::copy(from, from + kJoints, p.begin() + kSeat);
    std::printf("  %.2f\n", s.Solve(p, 60));
    const handpose::JointPose pose = Rounded(&p[kSeat]);
    SayPose("kToyFingers ", pose);
    handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
    Judged j;
    Judge(thing, f.hand[side], on, bones, 0.0005f, j);
    SayJudged(f.hand[side], j);
    return j.Deepest() <= 1.5f ? 0 : 1;
}

// Every row of cabinholds.h measured (and drawn, with a folder), each on both gloves.
int CheckRows(const File& f, bool look) {
    int bad = 0;
    const float stick[3] = {0.0f, 0.075f, 0.0f}, toy[3] = {0.0f, 0.035f, 0.0f};
    for (int what = 0; what < 4; ++what)
        for (int side = 0; side < 2; ++side) {
            static const char* const kWhat[4] = {"stick", "ready", "handle", "toy"};
            M67 thing;
            float on[12], bones[handpose::kBones][12];
            handpose::JointPose pose = what == 0 ? cabinholds::kStickFingers : what == 1 ? cabinholds::kStickReady : what == 2 ? cabinholds::kHandleFingers : cabinholds::kToyFingers[side];
            std::memcpy(on, what < 2 ? cabinholds::kStickOn : what == 2 ? cabinholds::kHandleOn : cabinholds::kToyOn[side], sizeof(on));
            if (what < 2)
                MakeStick(f, side, thing);
            else if (what == 2)
                MakeHandle(thing, true);
            else {
                MakeToy(f, side == 1, thing);
                if (side)
                    handpose::Mirror(on, on);
            }
            handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
            Judged j;
            Judge(thing, f.hand[side], on, bones, 0.0005f, j);
            std::printf("%s,", kWhat[what]);
            SayJudged(f.hand[side], j);
            bad += j.Deepest() <= 1.5f ? 0 : 1;
            if (look && what == 2)
                GripPicture(f, side, on, bones, side ? "handle_right" : "handle_left");
            else if (look)
                Picture(f, thing, side, on, bones, what < 2 ? stick : toy, 0.24f, std::string(kWhat[what]) + (side ? "_right" : "_left"));
        }
    std::printf("%d of 8 deeper than 1.5 mm\n", bad);
    return bad;
}

int Start() {
    double x[kJoints];
    std::printf("right: %.2f mm off at most\n", JointsOf(jetgrips::kStickFingers, x));
    SayPose("", PoseOf(x));
    std::printf("left: %.2f mm off at most\n", JointsOf(jetgrips::kStickLeftFingers, x));
    SayPose("", PoseOf(x));
    return 0;
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string path, mode, word;
    int tries = 4;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "threads" && more)
            g_threads = std::max(1, std::atoi(argv[++i]));
        else if (a == "into" && more)
            g_folder = argv[++i];
        else if (a == "want" && i + 2 < argc) {  // (the grip's own weights, tried by hand)
            const std::string w = argv[i + 1];
            const double v = std::atof(argv[i + 2]);
            (w == "tips" ? g_grip.tips : w == "over" ? g_grip.over : w == "round" ? g_grip.round : w == "facing" ? g_grip.facing : w == "rise" ? g_grip.rise
             : w == "web" ? g_grip.web : w == "last" ? g_grip.last : g_grip.bent) = v;
            i += 2;
        } else if ((a == "thumb" || a == "units") && i + 6 < argc) {  // (the thumb at ease and how freely it leaves that: spread, out, roll, base, knuckle, last)
            for (int j = 0; j < 6; ++j)
                (a == "thumb" ? g_grip.thumb : g_grip.thumbUnit)[j] = std::atof(argv[++i]);
        } else if (a == "bar" && i + 2 < argc)
            g_bar.half = 0.0005f * std::strtof(argv[i + 1], nullptr), g_bar.z = 0.001f * std::strtof(argv[i + 2], nullptr), i += 2;
        else if (a == "size" && more)
            g_size = std::clamp(std::atoi(argv[++i]), 200, 1600);
        else if (a == "--fit" && more) {
            mode = a, word = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                tries = std::atoi(argv[++i]);
        } else if (a == "--look" && more)
            mode = a, g_folder = argv[++i];
        else if (a == "--check" || a == "--start")
            mode = a;
        else
            path = a;
    }
    if (mode == "--start")
        return Start();
    static File f;
    if (!Load(path, f)) {
        std::printf("not read: %s\n", path.c_str());
        return 1;
    }
    std::printf("the gloves: %d and %d triangles\n", static_cast<int>(f.hand[0].tris.size() / 3), static_cast<int>(f.hand[1].tris.size() / 3));
    if (mode == "--fit" && word == "stick")
        return FitStick(f, tries);
    if (mode == "--fit" && word == "ready")
        return FitReady(f);
    if (mode == "--fit" && word == "handle")
        return FitGrip(f, tries);
    if (mode == "--fit" && word == "toy") {
        const int left = FitToy(f, 0);
        return left + FitToy(f, 1);
    }
    if (mode == "--check" || mode == "--look")
        return CheckRows(f, mode == "--look");
    return 0;
}
