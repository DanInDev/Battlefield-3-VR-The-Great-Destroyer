// The toy dinosaur held in either hand (src/toyrows.h), on both meshes of the hands: by its stand, the index under it, the thumb on its rim, the others curled
// below, seated and closed onto it with the solver and the measures the M67 and the claymore have (tools/grenadefit.cpp, tools/chargefit.cpp), every row
// measured again, pictures from the player's eye and every side. A fitting tool, not run by the self-test. The toy's own mesh isn't in the repository: tools\meshtris.py
// reads it from the player's own game files ("objects/toydino/toydino_sp_sniper_mesh"), its triangles 44 bytes each.
//   toyfit in <build folder> mesh <toy.tri> [threads N] --fit <right|left> [tries]   prints the rows (--again: from those toyrows.h has), held by its stand
//   toyfit ... --over <right|left> [tries]     as it was held at first: the hand over its back
//   toyfit ... --check                         every row of toyrows.h measured (exit 0: clean)
//   toyfit ... --look <folder> [tile's size]   the check pictures
//   toyfit ... --hull                          the points it lands on (toyrows.h kHull)
#define CHARGEFIT_NO_MAIN
#include "chargefit.cpp"

#include "../src/toyrows.h"

namespace {

bool LoadToy(const std::string& path, M67& m) {
    const auto b = meshdump::ReadAll(path);
    constexpr size_t kTriangles = 7530 / 3;  // (its colour draw at its nearest; the shadows' and depth's own follow it)
    if (b.size() < kTriangles * 44)
        return false;
    std::map<std::array<int, 3>, int> cell;
    for (size_t t = 0; t < kTriangles; ++t)
        for (size_t c = 0; c < 3; ++c) {
            float p[3];
            std::memcpy(p, &b[t * 44 + c * 12], 12);
            const auto had = cell.insert({{{static_cast<int>(std::lround(p[0] * 2e4f)), static_cast<int>(std::lround(p[1] * 2e4f)), static_cast<int>(std::lround(p[2] * 2e4f))}}, static_cast<int>(m.pos.size() / 3)});
            if (had.second)
                m.pos.insert(m.pos.end(), p, p + 3);
            m.tris.push_back(had.first->second);
        }
    std::vector<int> tris;
    for (size_t t = 0; t < m.tris.size(); t += 3)
        if (m.tris[t] != m.tris[t + 1] && m.tris[t + 1] != m.tris[t + 2] && m.tris[t] != m.tris[t + 2])
            tris.insert(tris.end(), m.tris.begin() + static_cast<std::ptrdiff_t>(t), m.tris.begin() + static_cast<std::ptrdiff_t>(t) + 3);
    m.tris.swap(tris);
    m.normal.assign(m.pos.size(), 0.0f);
    m.piece.assign(m.tris.size() / 3, static_cast<uint8_t>(kBody));
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        const float *p0 = &m.pos[static_cast<size_t>(m.tris[t]) * 3], *p1 = &m.pos[static_cast<size_t>(m.tris[t + 1]) * 3], *p2 = &m.pos[static_cast<size_t>(m.tris[t + 2]) * 3];
        float e1[3], e2[3], x[3];
        Sub(p1, p0, e1), Sub(p2, p0, e2), Cross(e1, e2, x);
        for (size_t k = 0; k < 3; ++k)
            for (size_t j = 0; j < 3; ++j)
                m.normal[static_cast<size_t>(m.tris[t + k]) * 3 + j] += x[j];
        m.body.Add(p0, p1, p2, kBody);
    }
    for (size_t i = 0; i < m.normal.size(); i += 3)
        Unit(&m.normal[i]);
    m.body.Build();
    Exposed(m.body, m.bodyBare);
    return true;
}

// The middle of its trunk, which the hand closes about (its mesh: x its right to its left, y up, z its head's way).
constexpr float kTrunk[3] = {0.0f, 0.008f, 0.004f};
// Its stand's middle, underneath: a disc 10.8 mm thick, 47 mm from its middle to its rim there, 42 on top; the feet within 3 cm of its middle to either side and
// 2 before and behind, nothing else of it lower than 2.3 cm over the disc.
constexpr float kStand[3] = {0.0f, -0.0533f, 0.0f};

// By its stand the thumb and the index have it: both on it, nothing deeper than the glove gives.
bool SayStand(const Hand& h, const Judged& j) {
    const float thumb = j.me.gap[SetOf(0, 3)], index = std::min(j.me.gap[SetOf(1, 2)], j.me.gap[SetOf(1, 3)]);
    const bool ok = j.Deepest() <= 1.5f && thumb <= 0.5f && index <= 0.5f;
    std::printf("  %s: deepest %.2f mm (%.2f in the thing, %.2f a finger in another), the thumb %.2f mm off it, the index %.2f: %s\n", h.name.c_str(), j.Deepest(), j.me.Most(), j.fingers, thumb, index, ok ? "clean" : "NOT CLEAN");
    SayMeasured(j.me);
    return ok;
}

void SayPoints(const M67& m) {
    // Its lowest and farthest corners: what it can rest on. The base's rim below and above, the head, the tail, the claws, the back.
    struct Way { float d[3]; };
    std::vector<int> had;
    std::vector<Way> ways;
    for (int i = 0; i < 12; ++i)
        for (float y : {-1.0f, 0.15f})
            ways.push_back({{std::cos(static_cast<float>(i) * 0.5235988f), y, std::sin(static_cast<float>(i) * 0.5235988f)}});
    for (const Way w : {Way{{0, 1, 0.3f}}, Way{{0.4f, 1, 0.5f}}, Way{{-0.4f, 1, 0.5f}}, Way{{0, 0.2f, 1}}, Way{{0, 0, -1}}, Way{{1, 0.4f, 0.3f}}, Way{{-1, 0.4f, 0.3f}}, Way{{0, 1, -0.3f}}, Way{{0, 1, -1}}, Way{{0.5f, 0, 1}}, Way{{-0.5f, 0, 1}}})
        ways.push_back(w);
    for (const Way& w : ways) {
        int best = 0;
        float most = -1e9f;
        for (size_t i = 0; i < m.pos.size(); i += 3) {
            const float d = Dot(&m.pos[i], w.d);
            if (d > most)
                most = d, best = static_cast<int>(i / 3);
        }
        if (std::find(had.begin(), had.end(), best) == had.end())
            had.push_back(best);
    }
    std::printf("%d points\n", static_cast<int>(had.size()));
    for (int i : had)
        std::printf("    {%.4ff, %.4ff, %.4ff},\n", m.pos[static_cast<size_t>(i) * 3], m.pos[static_cast<size_t>(i) * 3 + 1], m.pos[static_cast<size_t>(i) * 3 + 2]);
}

// By its stand (the hold toyrows.h has since 2026-12-24): the index under it, the thumb on its rim, the others curled below, the dinosaur upright over the fist
// of a hand held out thumb up: with the hand over its back (FitToy) nothing of it was seen but the stand's black underside.
int FitStand(const Claymore& c, int side, int tries, bool again) {
    const double t0 = Now();
    Grid body;
    body.Build(c.m.body, c.m.bodyBare, 0.012f, 0.0007f);
    Model models[2];
    for (int k = 0; k < 2; ++k)
        models[k].Make(c.hands[side][k], 0.007f);
    Fit fit;
    fit.models = {&models[0], &models[1]};
    fit.m67 = &body, fit.ring = &body;
    std::memcpy(fit.centre, kStand, sizeof(kStand));
    Surface none;
    M67Points(c.m, none, 0.005f, 0.005f, fit.points);
    std::printf("made in %.0f s, %d points over the toy\n", Now() - t0, static_cast<int>(fit.points.size()));
    kPulls[2] = 0.15, kPulls[3] = 0.0, kPulls[4] = 0.0;
    kPalmLeast = 0.0005, kPalmMost = 0.030;
    static const double kSeats[kSeat] = {9, 9, 12, 6, 6, 9};
    std::memcpy(kSeatUnit, kSeats, sizeof(kSeats));
    // The index bent under it, the others closing on themselves below; the thumb out over it.
    static const double kUnder[kJoints] = {42, 48, 26, 55, 60, 36, 62, 66, 42, 64, 68, 44, 6, 0, -5, -10, 8, 40, 5, 0, 12, 14};
    std::memcpy(kStart, kUnder, sizeof(kUnder));
    float f[3], t[3], n[3];
    Axes(0, f, t, n);  // (the left's layout: the right's hand is mirrored into it)
    // Where the index' upper side is with the start's joints, and its middle.
    float bones[handpose::kBones][12], top = -1e9f, mid[3] = {};
    int count = 0;
    {
        Params p(fit.Size(), 0.0);
        std::memcpy(&p[kSeat], kStart, sizeof(kUnder));
        handpose::PoseJoints(PoseOf(&p[kSeat]), 1.0f, bones, 1.0f);
        const Hand& h = c.hands[side][0];
        for (size_t i = 0; i < h.v.size(); ++i)
            if (h.setOf[i] == SetOf(1, 2) || h.setOf[i] == SetOf(1, 3)) {
                float at[3];
                PoseVertex(h.v[i], bones, at);
                top = std::max(top, Dot(at, t));
                for (int k = 0; k < 3; ++k)
                    mid[k] += at[k];
                ++count;
            }
        for (float& v : mid)
            v /= static_cast<float>(std::max(1, count));
    }
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    Params best;
    float bestBase[12] = {};
    double bestCost = 1e30;
    // Its head's way from the fingers' to out of the palm (degrees), its up leant from the thumb's way to out of the palm, its stand's middle off the index' middle: mm along the
    // fingers, out of the palm. (135: from a hand held out it looks back past the player's other side. None looks away from him.)
    static const float kGo[][4] = {{135, 0, 5, 12}, {135, 12, 5, 12}, {150, 0, 10, 8}, {110, 0, 0, 16}, {120, 0, 5, 12}, {120, 12, 5, 12}, {165, 0, 5, 12}, {135, 24, 5, 12}};
    if (again) {
        InLayout(side, toyrows::kHold[side], fit.base);
        std::memcpy(bestBase, fit.base, sizeof(bestBase));
        best.assign(fit.Size(), 0.0);
        for (size_t h = 0; h < 2; ++h) {
            const handpose::JointPose& j = toyrows::kFingers[side][h];
            double* to = &best[kSeat + kJoints * h];
            for (int i = 0; i < 12; ++i)
                to[i] = j.finger[i / 3][i % 3];
            for (int i = 0; i < 4; ++i)
                to[12 + i] = j.fingerApart[i];
            to[16] = j.thumbSpread, to[17] = j.thumbOut, to[18] = j.thumbRoll, to[19] = j.thumbBase, to[20] = j.thumbKnuckle, to[21] = j.thumbLast;
        }
        bestCost = fit.Solve(best, 40);
        std::printf("  from the rows: %.1f (%.0f s)\n", bestCost, Now() - t0);
    }
    for (const auto& go : kGo) {
        if (again)
            break;
        const float a = go[0] * 0.01745329f, l = go[1] * 0.01745329f;
        float x[3], y[3], z[3];
        for (int k = 0; k < 3; ++k)
            y[k] = std::cos(l) * t[k] + std::sin(l) * n[k], z[k] = std::cos(a) * f[k] + std::sin(a) * n[k];
        Unit(y);
        const float d = Dot(z, y);
        for (int k = 0; k < 3; ++k)
            z[k] -= d * y[k];
        Unit(z);
        Cross(y, z, x);
        const float s = side == 1 ? -1.0f : 1.0f;  // (the right's layout is a mirror: the toy in it is mirrored across its own middle)
        float base[12];
        for (int k = 0; k < 3; ++k)
            base[k * 4] = s * x[k], base[k * 4 + 1] = y[k], base[k * 4 + 2] = z[k];
        const float up = top - Dot(mid, t);
        for (int k = 0; k < 3; ++k)
            base[k * 4 + 3] = mid[k] + up * t[k] + 0.001f * (go[2] * f[k] + go[3] * n[k]) - (base[k * 4] * kStand[0] + base[k * 4 + 1] * kStand[1] + base[k * 4 + 2] * kStand[2]);
        std::memcpy(fit.base, base, sizeof(base));
        Params p(fit.Size(), 0.0);
        for (size_t h = 0; h < 2; ++h)
            std::memcpy(&p[kSeat + kJoints * h], kStart, sizeof(kUnder));
        const double cost = fit.Solve(p, 40);
        std::printf("  start %.0f %.0f degrees, %.0f %.0f mm: %.1f, seat %.1f %.1f %.1f mm %.0f %.0f %.0f degrees (%.0f s)\n", go[0], go[1], go[2], go[3], cost, p[0], p[1], p[2], p[3], p[4], p[5], Now() - t0);
        if (cost < bestCost)
            bestCost = cost, best = p, std::memcpy(bestBase, base, sizeof(base));
    }
    std::memcpy(fit.base, bestBase, sizeof(bestBase));
    for (int k = 0; k < tries; ++k) {
        Params p = best;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < p.size(); ++i)
            p[i] += off(random) * by * (i < 3 ? 1.5 : i < 6 ? 2.5 : 6.0);
        const double cost = fit.Solve(p, 40);
        if (cost < bestCost)
            bestCost = cost, best = p;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, cost, bestCost, Now() - t0);
    }
    for (Model& m : models)
        m.Points(0.003f);
    M67Points(c.m, none, 0.0025f, 0.0025f, fit.points);
    bestCost = fit.Solve(best, 40);
    std::printf("  with points half as far apart: %.2f (%.0f s)\n", bestCost, Now() - t0);
    float layout[12], on[12], hold[12];
    fit.Seat(best, layout);
    InLayout(side, layout, on);
    grenadedraw::Rigid(on, hold);
    std::printf("det %.4f\n", grenadedraw::Det3(hold));
    SayRow("    ", hold);
    int bad = 0;
    for (int k = 0; k < 2; ++k) {
        handpose::JointPose pose = PoseOf(&best[kSeat + kJoints * static_cast<size_t>(k)]);
        for (auto& finger : pose.finger)
            for (float& v : finger)
                v = std::round(v * 10.0f) * 0.1f;
        for (float* v : {&pose.fingerApart[0], &pose.fingerApart[1], &pose.fingerApart[2], &pose.fingerApart[3], &pose.thumbSpread, &pose.thumbOut, &pose.thumbRoll, &pose.thumbBase, &pose.thumbKnuckle, &pose.thumbLast})
            *v = std::round(*v * 10.0f) * 0.1f;
        SayPose("    ", pose);
        Judged j;
        Judge(c, c.hands[side][k], hold, pose, 0.0005f, j);
        bad += SayStand(c.hands[side][k], j) ? 0 : 1;
    }
    return bad;
}

int FitToy(const Claymore& c, int side, int tries, bool again) {
    const double t0 = Now();
    Grid body;
    body.Build(c.m.body, c.m.bodyBare, 0.012f, 0.0007f);
    Model models[2];
    for (int k = 0; k < 2; ++k)
        models[k].Make(c.hands[side][k], 0.007f);
    Fit fit;
    fit.models = {&models[0], &models[1]};
    fit.m67 = &body, fit.ring = &body;
    std::memcpy(fit.centre, kTrunk, sizeof(kTrunk));
    Surface none;
    M67Points(c.m, none, 0.005f, 0.005f, fit.points);
    std::printf("made in %.0f s, %d points over the toy\n", Now() - t0, static_cast<int>(fit.points.size()));
    // Across its back: bent at the knuckles, the fingers straight down the flank; the thumb over against them.
    static const double kOver[kJoints] = {50, 38, 20, 50, 40, 20, 50, 40, 20, 48, 40, 20, 5, 1, -3, -8, 10, 45, 15, 8, 12, 12};
    std::memcpy(kStart, kOver, sizeof(kOver));
    float grip[12], held[3], f[3], t[3], n[3];
    InLayout(side, grenaderows::kHold[side == 1 ? grenaderows::kRight : grenaderows::GripOf(0, false)], grip);
    grenadedraw::Transform(grip, grenaderows::kMesh.centre, held);
    Axes(0, f, t, n);  // (the left's layout: the right's hand is mirrored into it)
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    Params best;
    float bestBase[12] = {};
    double bestCost = 1e30;
    // Its up into the palm (its back against it); its head to the thumb's side or away (go[0]); then mm along the fingers, to the thumb, out of the palm.
    static const float kGo[][5] = {{1, 0, 0, -4, 0}, {1, 6, -8, -4, 0}, {1, -8, 6, 0, 0}, {1, 0, 0, 4, 20}, {1, 0, 0, 4, -20}, {-1, 0, 0, -4, 0}, {-1, 6, 8, -4, 0}, {-1, 0, 0, 4, 20}};
    if (again) {  // (from the rows as they are)
        InLayout(side, toyrows::kHold[side], fit.base);
        std::memcpy(bestBase, fit.base, sizeof(bestBase));
        best.assign(fit.Size(), 0.0);
        for (size_t h = 0; h < 2; ++h) {
            const handpose::JointPose& j = toyrows::kFingers[side][h];
            double* to = &best[kSeat + kJoints * h];
            for (int i = 0; i < 12; ++i)
                to[i] = j.finger[i / 3][i % 3];
            for (int i = 0; i < 4; ++i)
                to[12 + i] = j.fingerApart[i];
            to[16] = j.thumbSpread, to[17] = j.thumbOut, to[18] = j.thumbRoll, to[19] = j.thumbBase, to[20] = j.thumbKnuckle, to[21] = j.thumbLast;
        }
        bestCost = fit.Solve(best, 40);
        std::printf("  from the rows: %.1f (%.0f s)\n", bestCost, Now() - t0);
    }
    for (const auto& go : kGo) {
        if (again)
            break;
        float x[3], y[3], z[3];
        for (int k = 0; k < 3; ++k)
            y[k] = -n[k];
        const float d0 = Dot(t, y), a = go[4] * 0.01745329f;
        for (int k = 0; k < 3; ++k)
            z[k] = go[0] * (t[k] - d0 * y[k]);
        Unit(z);
        float w[3];
        Cross(y, z, w);
        for (int k = 0; k < 3; ++k)
            z[k] = z[k] * std::cos(a) + w[k] * std::sin(a);
        Cross(y, z, x);
        // (The right's layout is a mirror: the toy in it is mirrored across its own middle.)
        const float s = side == 1 ? -1.0f : 1.0f;
        float base[12], r[3];
        for (int k = 0; k < 3; ++k)
            base[k * 4] = s * x[k], base[k * 4 + 1] = y[k], base[k * 4 + 2] = z[k];
        for (int k = 0; k < 3; ++k) {
            const float at = held[k] + 0.001f * (go[1] * f[k] + go[2] * t[k] + go[3] * n[k]);
            r[k] = base[k * 4] * kTrunk[0] + base[k * 4 + 1] * kTrunk[1] + base[k * 4 + 2] * kTrunk[2], base[k * 4 + 3] = at - r[k];
        }
        std::memcpy(fit.base, base, sizeof(base));
        Params p(fit.Size(), 0.0);
        for (size_t h = 0; h < 2; ++h)
            std::memcpy(&p[kSeat + kJoints * h], kStart, sizeof(kOver));
        const double cost = fit.Solve(p, 40);
        std::printf("  start %.0f %.0f %.0f %.0f mm, %.0f degrees: %.1f (%.0f s)\n", go[0], go[1], go[2], go[3], go[4], cost, Now() - t0);
        if (cost < bestCost)
            bestCost = cost, best = p, std::memcpy(bestBase, base, sizeof(base));
    }
    std::memcpy(fit.base, bestBase, sizeof(bestBase));
    for (int k = 0; k < tries; ++k) {
        Params p = best;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < p.size(); ++i)
            p[i] += off(random) * by * (i < 3 ? 1.5 : i < 6 ? 2.5 : 6.0);
        const double cost = fit.Solve(p, 40);
        if (cost < bestCost)
            bestCost = cost, best = p;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, cost, bestCost, Now() - t0);
    }
    for (Model& m : models)
        m.Points(0.003f);
    M67Points(c.m, none, 0.0025f, 0.0025f, fit.points);
    bestCost = fit.Solve(best, 40);
    std::printf("  with points half as far apart: %.2f (%.0f s)\n", bestCost, Now() - t0);
    float layout[12], on[12], hold[12];
    fit.Seat(best, layout);
    InLayout(side, layout, on);
    grenadedraw::Rigid(on, hold);
    std::printf("det %.4f\n", grenadedraw::Det3(hold));
    SayRow("    ", hold);
    int bad = 0;
    for (int k = 0; k < 2; ++k) {
        handpose::JointPose pose = PoseOf(&best[kSeat + kJoints * static_cast<size_t>(k)]);
        for (auto& finger : pose.finger)
            for (float& v : finger)
                v = std::round(v * 10.0f) * 0.1f;
        for (float* v : {&pose.fingerApart[0], &pose.fingerApart[1], &pose.fingerApart[2], &pose.fingerApart[3], &pose.thumbSpread, &pose.thumbOut, &pose.thumbRoll, &pose.thumbBase, &pose.thumbKnuckle, &pose.thumbLast})
            *v = std::round(*v * 10.0f) * 0.1f;
        SayPose("    ", pose);
        Judged j;
        Judge(c, c.hands[side][k], hold, pose, 0.0005f, j);
        bad += SayJudged(c.hands[side][k], j) ? 0 : 1;
    }
    return bad;
}

int CheckToy(const Claymore& c) {
    int bad = 0;
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            Judged j;
            Judge(c, c.hands[side][skin], toyrows::kHold[side], toyrows::kFingers[side][skin], 0.0005f, j);
            bad += SayStand(c.hands[side][skin], j) ? 0 : 1;
        }
    return bad;
}

int LookToy(const Claymore& c, const std::string& folder, int size) {
    static const char* const kFile[2] = {"marines", "dima"};
    int saved = 0;
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = c.hands[side][skin];
            float bones[handpose::kBones][12], middle[3];
            handpose::PoseJoints(toyrows::kFingers[side][skin], 1.0f, bones, 1.0f);
            grenadedraw::Transform(toyrows::kHold[side], kTrunk, middle);
            grenadelook::Scene scene;
            SceneOf(h, bones, c.m, toyrows::kHold[side], nullptr, grenaderows::kRingRest, scene);
            const std::string name = folder + "\\toy_" + (side ? "right" : "left") + "_" + kFile[skin], what = h.name + ", the toy dinosaur";
            saved += Sheet(side, scene, middle, size, name + "_sheet.bmp", what) ? 1 : 0;
        }
    std::printf("%d pictures saved into %s\n", saved, folder.c_str());
    return saved ? 0 : 1;
}

}  // namespace

#ifndef TOYFIT_NO_MAIN
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string build = BuildFolder(argv[0]), mesh, mode, word, folder = ".";
    int tries = 6, size = 500;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "in" && more)
            build = argv[++i];
        else if (a == "mesh" && more)
            mesh = argv[++i];
        else if (a == "threads" && more)
            g_threads = std::max(1, std::atoi(argv[++i]));
        else if (a == "--check" || a == "--hull")
            mode = a;
        else if ((a == "--fit" || a == "--again" || a == "--over") && more) {
            mode = a, word = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                tries = std::atoi(argv[++i]);
        } else if (a == "--look" && more) {
            mode = a, folder = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                size = std::clamp(std::atoi(argv[++i]), 200, 2400);
        } else {
            std::printf("not a word of toyfit's: %s\n", a.c_str());
            return 1;
        }
    }
    static Claymore c;  // (the same struct: a thing and the four hands)
    if (!LoadToy(mesh, c.m)) {
        std::printf("the toy's mesh not read: %s\n", mesh.c_str());
        return 1;
    }
    if (mode == "--hull") {
        SayPoints(c.m);
        return 0;
    }
    for (int side = 0; side < 2; ++side)
        if (!LoadMarine(build, side, c.hands[side][0]) || !LoadDima(build + "\\gamemesh\\arms1p_rus_mesh", side, c.hands[side][1])) {
            std::printf("the hands' dumps not read from %s\n", build.c_str());
            return 1;
        }
    if (mode == "--over")
        return FitToy(c, word == "right" ? 1 : 0, tries, false);
    return mode == "--fit" || mode == "--again" ? FitStand(c, word == "right" ? 1 : 0, tries, mode == "--again") : mode == "--look" ? LookToy(c, folder, size) : CheckToy(c);
}
#endif
