// A hand round a ladder's bars (src/laddergrips.h), on both meshes of the hands: seated on a piece of the bar and the fingers and the thumb closed round
// it with the M67's own solver and measures (tools/grenadefit.cpp, tools/grenadefit.h), every row measured again, pictures from every side
// (tools/grenadelook.h). The bars are the game's ladders' own, measured from their meshes (docs/research/ladders.md). A fitting tool, not run by the
// self-test.
//   laddergripfit [in <folder with the hands' meshes>] [threads N] [bare] --fit <bar 0-3> [tries]   prints the rows
//   laddergripfit ... --polish <bar 0-3> [tries [hand 0-3]]   that bar's rows of laddergrips.h once more, denser, each hand alone (one named: its seat too)
//   laddergripfit ... --check                      every row of laddergrips.h measured (exit 0: clean)
//   laddergripfit ... --look <folder> [tile's size]   the check pictures
// (bare: Blackburn's bare hands in the Marines' gloves' place, by their rows: The Great Destroyer's ladder is climbed with them.)
#define main grenadefit_main
#include "grenadefit.cpp"
#undef main

#include "../src/barehold.h"
#include "../src/laddergrips.h"

namespace {

// A bar's piece in the ladder's own axes (x across it, y up, z towards the climber), its middle at 0, as the M67's struct has its mesh.
void MakeBar(const laddergrips::Bar& bar, float half, M67& m) {
    float ring[4][2];
    for (int i = 0; i < 4; ++i) {  // (the section's corners, round it: a flat one's corners, or a square standing on its corner)
        const float u = i == 0 || i == 3 ? 1.0f : -1.0f, v = i < 2 ? 1.0f : -1.0f;
        if (bar.turned)
            ring[i][0] = i == 0 ? bar.half[0] : i == 2 ? -bar.half[0] : 0.0f, ring[i][1] = i == 1 ? bar.half[1] : i == 3 ? -bar.half[1] : 0.0f;
        else
            ring[i][0] = u * bar.half[0], ring[i][1] = v * bar.half[1];
    }
    // (u, v, along) for a rail (x, z, y), for a rung (y, z, x).
    const auto put = [&](const float* s, float along, float* p) {
        if (bar.rail)
            p[0] = s[0], p[2] = s[1], p[1] = along;
        else
            p[1] = s[0], p[2] = s[1], p[0] = along;
    };
    const auto tri = [&](const float* a, const float* b, const float* c) {
        float e1[3], e2[3], n[3], mid[3];
        Sub(b, a, e1), Sub(c, a, e2), Cross(e1, e2, n), Unit(n);
        for (int k = 0; k < 3; ++k)
            mid[k] = (a[k] + b[k] + c[k]) / 3.0f;
        mid[bar.rail ? 1 : 0] *= std::fabs(n[bar.rail ? 1 : 0]) > 0.5f ? 1.0f : 0.0f;  // (outwards of its middle line, or its ends)
        const bool out = Dot(n, mid) > 0.0f;
        const float* p[3] = {a, out ? b : c, out ? c : b};
        for (const float* q : p) {
            m.tris.push_back(static_cast<int>(m.pos.size() / 3));
            m.pos.insert(m.pos.end(), q, q + 3);
            for (float v : n)
                m.normal.push_back(out ? v : -v);
        }
        m.piece.push_back(static_cast<uint8_t>(kBody));
        m.body.Add(p[0], p[1], p[2], kBody);
    };
    constexpr int kLong = 24;
    for (int i = 0; i < 4; ++i)
        for (int k = 0; k < kLong; ++k) {
            float p[4][3];
            const float a = -half + 2.0f * half * static_cast<float>(k) / kLong, b = -half + 2.0f * half * static_cast<float>(k + 1) / kLong;
            put(ring[i], a, p[0]), put(ring[(i + 1) % 4], a, p[1]), put(ring[(i + 1) % 4], b, p[2]), put(ring[i], b, p[3]);
            tri(p[0], p[1], p[2]), tri(p[0], p[2], p[3]);
        }
    for (float end : {-half, half}) {
        float p[4][3];
        for (int i = 0; i < 4; ++i)
            put(ring[i], end, p[i]);
        tri(p[0], p[1], p[2]), tri(p[0], p[2], p[3]);
    }
    m.body.Build();
    Exposed(m.body, m.bodyBare);
}

struct All {
    M67 bar[laddergrips::kBars];
    Hand hands[2][2];
};
// Blackburn's bare hands (one draw of 52 bones, each drawn as the gloves' one barehold.h gives it).
bool LoadBareHand(const std::string& dir, int side, Hand& h) {
    const std::string base = dir + "\\mesh_18108_16053_";
    const auto vb = meshdump::ReadAll(base + "vb0.bin"), ib = meshdump::ReadAll(base + "ib.bin");
    size_t offset = 0;
    std::ifstream text(base + "dump.txt");
    for (std::string line; std::getline(text, line);) {
        std::istringstream in(line);
        std::string w, x, y;
        int slot = 0, stride = 0;
        if (in >> w && w == "vb")
            in >> slot >> x >> stride >> y >> offset;
    }
    std::vector<int> entry;
    for (const int e : barehold::kBareGlove)
        entry.push_back(side ? (e >= handpose::kRightFirst ? handpose::kLeftOfRight[e - handpose::kRightFirst] : -1) : e < handpose::kBones ? e : -1);
    h = Hand{};
    h.name = side ? "the bare right" : "the bare left", h.side = side;
    if (!detail::AddHandDraw(vb, offset, ib, 16053, 18108, entry, side == 1, true, h) || h.tris.empty())
        return false;
    detail::Finish(h);
    return true;
}
bool g_bareHands = false;
bool LoadAll(const std::string& dir, All& a) {
    for (int b = 0; b < laddergrips::kBars; ++b)
        MakeBar(laddergrips::kBar[b], 0.13f, a.bar[b]);
    bool ok = true;
    for (int side = 0; side < 2; ++side)
        ok = (g_bareHands ? LoadBareHand(dir, side, a.hands[side][0]) : LoadMarine(dir, side, a.hands[side][0])) && LoadDima(dir + "\\gamemesh\\arms1p_rus_mesh", side, a.hands[side][1]) && ok;
    if (!ok)
        std::printf("the hands' meshes not read from %s\n", dir.c_str());
    return ok;
}

// Measured whole (the left's layout: the right hand's mesh is its mirror image there already).
bool Judge(const M67& bar, const Hand& h, const float* on, const handpose::JointPose& pose, bool say) {
    float bones[handpose::kBones][12], place[12];
    handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Measured me;
    Measure(posed, bar.body, bar.bodyBare, 0.0005f, me);
    int which[2] = {};
    const float fingers = FingersInEachOther(h, bones, 0.0005f, which), deepest = std::max(me.Most(), fingers);
    float worst = 0.0f;
    for (int f = 0; f < 5; ++f)
        worst = std::max(worst, std::min(me.gap[SetOf(f, 2)], me.gap[SetOf(f, 3)]));
    const bool ok = deepest <= 1.5f && worst <= 1.0f && me.gap[0] <= 1.0f && me.gap[kCuff] > 0.0f;
    if (say) {
        std::printf("  %s: deepest %.2f mm (%.2f in the bar, %.2f a finger in another), the palm %.2f and no finger further than %.2f mm off it: %s\n", h.name.c_str(), deepest, me.Most(), fingers, me.gap[0],
                    worst, ok ? "clean" : "NOT CLEAN");
        SayMeasured(me);
    }
    return ok;
}

// The rows of laddergrips.h once more, denser and each hand's own fingers alone, on the seat the four share (that first a little nearer, where a palm stands
// off): from where they are, and from a little beside that.
int Polish(const All& a, int b, int tries, int only) {
    const double t0 = Now();
    const M67& m = a.bar[b];
    float on[12], f[3], t[3], n[3];
    std::memcpy(on, laddergrips::kOn[b][0][0], sizeof(on));  // (the four's own begin from the first's)
    Axes(0, f, t, n);
    Grid body;
    body.Build(m.body, m.bodyBare, 0.015f, 0.0005f);
    std::vector<Model> models(4);
    double q[4][kJoints];
    for (int k = 0; k < 4; ++k) {
        models[static_cast<size_t>(k)].Make(a.hands[k / 2][k % 2], 0.0030f);
        const handpose::JointPose& p = laddergrips::kFingers[b][k / 2][k % 2];
        int i = 0;
        for (const auto& finger : p.finger)
            for (float v : finger)
                q[k][i++] = v;
        for (float v : p.fingerApart)
            q[k][i++] = v;
        for (float v : {p.thumbSpread, p.thumbOut, p.thumbRoll, p.thumbBase, p.thumbKnuckle, p.thumbLast})
            q[k][i++] = v;
    }
    const auto palms = [&](const float* at, float& least) {
        float place[12], most = -1.0f;
        grenadedraw::Invert(at, place);
        least = 1.0f;
        for (int k = 0; k < 4; ++k) {
            float bones[handpose::kBones][12], nearest = 1.0f;
            handpose::PoseJoints(PoseOf(q[k]), 1.0f, bones, 1.0f);
            for (const Model::Sample& s : models[static_cast<size_t>(k)].samples) {
                float p[3] = {}, l[3], v[3];
                if (s.set != 0)
                    continue;
                for (int c = 0; c < 3; ++c) {
                    PoseVertex(a.hands[k / 2][k % 2].v[static_cast<size_t>(s.v[c])], bones, v);
                    for (int j = 0; j < 3; ++j)
                        p[j] += s.w[c] * v[j];
                }
                grenadedraw::Transform(place, p, l);
                nearest = std::min(nearest, body.At(l));
            }
            most = std::max(most, nearest), least = std::min(least, nearest);
        }
        return most * 1000.0f;
    };
    float least = 0.0f, most = palms(on, least);
    for (int step = 0; step < 60 && most > 0.60f && least > -0.0011f; ++step)
        for (float way : {-0.00005f, 0.00005f}) {
            float next[12];
            std::memcpy(next, on, sizeof(next));
            for (int k = 0; k < 3; ++k)
                next[k * 4 + 3] += way * n[k];
            float low;
            if (const float now = palms(next, low); now < most) {
                most = now, least = low, std::memcpy(on, next, sizeof(on));
                break;
            }
        }
    std::printf("the palms %.2f to %.2f mm off\ndet %.4f\n", least * 1000.0f, most, grenadedraw::Det3(on));
    SayRow("    ", on);
    for (double& v : kSeatUnit)
        v = only < 0 ? 1e-4 : 2.5;  // (the seat stays, or with one hand asked for alone goes with it)
    kApart = 6.0, kPairAllow = 0.0002, kPalmLeast = -0.0006, kPalmMost = 0.0004;
    int bad = 0;
    std::mt19937 random(311);
    std::normal_distribution<double> off(0.0, 1.0);
    for (int k = 0; k < 4; ++k) {
        if (only >= 0 && k != only)
            continue;
        Fit fit;
        fit.models.push_back(&models[static_cast<size_t>(k)]);
        fit.m67 = &body, fit.ring = &body;
        Surface none;
        std::vector<std::array<float, 3>> all;
        M67Points(m, none, 0.0035f, 0.0035f, all);
        for (const auto& p : all)
            if (std::fabs(p[laddergrips::kBar[b].rail ? 1 : 0]) < 0.08f)
                fit.points.push_back(p);
        std::memcpy(fit.base, on, sizeof(on));
        handpose::JointPose kept;
        float keptOn[12];
        std::memcpy(keptOn, on, sizeof(on));
        bool clean = false;
        for (int go = 0; go <= tries && !clean; ++go) {
            Params p(fit.Size(), 0.0);
            for (size_t i = 0; i < kJoints; ++i)
                p[kSeat + i] = q[k][i] + (go ? off(random) * (go % 2 ? 2.0 : 5.0) : 0.0);
            const double cost = fit.Solve(p, 14);
            for (size_t i = 0; i < kJoints; ++i)
                p[kSeat + i] = std::round(p[kSeat + i] * 10.0) * 0.1;
            const handpose::JointPose pose = PoseOf(&p[kSeat]);
            float seat[12], rigid[12];
            fit.Seat(p, seat);
            grenadedraw::Rigid(seat, rigid);
            clean = Judge(m, a.hands[k / 2][k % 2], rigid, pose, false);
            if (clean || !go)
                kept = pose, std::memcpy(keptOn, rigid, sizeof(keptOn));
            std::fprintf(stderr, "bar %d hand %d go %d: %.1f %s (%.0f s)\n", b, k, go, cost, clean ? "clean" : "not clean", Now() - t0);
        }
        std::printf("hand %d\n", k);
        SayRow("    ", keptOn);
        SayPose("    ", kept);
        bad += Judge(m, a.hands[k / 2][k % 2], keptOn, kept, true) ? 0 : 1;
    }
    return bad;
}

int FitBar(const All& a, int b, int tries) {
    const double t0 = Now();
    const laddergrips::Bar& bar = laddergrips::kBar[b];
    const M67& m = a.bar[b];
    kPalmLeast = -0.0004, kPalmMost = 0.0003;
    Grid body;
    body.Build(m.body, m.bodyBare, 0.015f, 0.0007f);
    std::vector<Model> models(4);
    Fit fit;
    for (int k = 0; k < 4; ++k) {
        models[static_cast<size_t>(k)].Make(a.hands[k / 2][k % 2], 0.008f);
        fit.models.push_back(&models[static_cast<size_t>(k)]);
    }
    fit.m67 = &body, fit.ring = &body;
    const auto points = [&](float step) {
        Surface none;
        M67Points(m, none, step, step, fit.points);
        std::vector<std::array<float, 3>> near;
        for (const auto& p : fit.points)
            if (std::fabs(p[bar.rail ? 1 : 0]) < 0.09f)
                near.push_back(p);
        fit.points.swap(near);
    };
    points(0.008f);
    // A fist round a pole.
    static const double kFist[kJoints] = {62, 74, 45, 62, 74, 45, 62, 74, 45, 62, 74, 45, 4, 1, -3, -6, 5, 40, 10, 15, 25, 30};
    std::memcpy(kStart, kFist, sizeof(kFist));
    float grip[12], held[3], f[3], t[3], n[3];
    InLayout(1, grenaderows::kHold[grenaderows::kRight], grip);
    grenadedraw::Transform(grip, grenaderows::kMesh.centre, held);  // (where a fist's middle is)
    Axes(0, f, t, n);
    // The hand on the ladder: which way its fingers, its thumb and its palm go there. A rail: the fingers ahead past its outer side, the thumb up, the palm
    // on it from outside (the left hand on the left rail). A rung: from above and from before, the palm down and ahead, the thumb towards the middle.
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    Params best;
    float bestBase[12] = {};
    double bestCost = 1e30;
    // (Along the fingers from where a fist's middle is, mm; turned about the bar, degrees. Then the bar is laid onto the open hand's palm, and the hand closes.)
    static const float kGo[][2] = {{-10, 0}, {-16, 0}, {-4, 0}, {-22, 0}, {-10, 20}, {-10, -20}, {-16, 15}, {-4, -15}, {-30, 0}, {2, 10}};
    static const double kOpen[kJoints] = {25, 25, 15, 25, 25, 15, 25, 25, 15, 25, 25, 15, 4, 1, -3, -6, 5, 25, 10, 0, 5, 5};
    for (const auto& go : kGo) {
        const float w = (go[1] + bar.lean) * 0.01745329f;  // (turned about the bar)
        float F[3], T[3], N[3];
        if (bar.rail) {
            T[0] = 0, T[1] = 1, T[2] = 0;
            N[0] = std::cos(w), N[1] = 0, N[2] = -std::sin(w);
            Cross(T, N, F);  // (n = f x t: f = t x n)
        } else {
            T[0] = 1, T[1] = 0, T[2] = 0;
            N[0] = 0, N[1] = -std::cos(w), N[2] = -std::sin(w);  // (0 the palm down on it, 90 the palm ahead)
            Cross(T, N, F);
        }
        float base[12];
        for (int k = 0; k < 3; ++k)
            for (int c = 0; c < 3; ++c)
                base[k * 4 + c] = f[k] * F[c] + t[k] * T[c] + n[k] * N[c];
        // (Down onto the palm: the open hand's points no nearer the bar than its skin.)
        float bones[handpose::kBones][12], out = 0.06f;
        handpose::PoseJoints(PoseOf(kOpen), 1.0f, bones, 1.0f);
        for (; out > -0.06f; out -= 0.0005f) {
            for (int k = 0; k < 3; ++k)
                base[k * 4 + 3] = held[k] + 0.001f * go[0] * f[k] + out * n[k];
            float place[12], nearest = 1.0f;
            grenadedraw::Invert(base, place);
            for (const Model::Sample& s : models[0].samples) {
                float at[3][3], q[3] = {}, l[3];
                if (s.set != 0 && (s.set - 1) % 4 != 0)
                    continue;
                for (int c = 0; c < 3; ++c) {
                    PoseVertex(a.hands[0][0].v[static_cast<size_t>(s.v[c])], bones, at[c]);
                    for (int k = 0; k < 3; ++k)
                        q[k] += s.w[c] * at[c][k];
                }
                grenadedraw::Transform(place, q, l);
                nearest = std::min(nearest, body.At(l));
            }
            if (nearest < 0.0002f)
                break;
        }
        std::memcpy(fit.base, base, sizeof(base));
        Params p(fit.Size(), 0.0);
        for (size_t h = 0; h < 4; ++h)
            std::memcpy(&p[kSeat + kJoints * h], kOpen, sizeof(kOpen));
        const double cost = fit.Solve(p, 30);
        std::printf("  start %.0f mm along, %.0f degrees, laid %.0f mm out (det %.2f): %.1f (%.0f s)\n", go[0], go[1], out * 1000.0f, grenadedraw::Det3(base), cost, Now() - t0);
        if (cost < bestCost)
            bestCost = cost, best = p, std::memcpy(bestBase, base, sizeof(base));
    }
    std::memcpy(fit.base, bestBase, sizeof(bestBase));
    for (int k = 0; k < tries; ++k) {
        Params p = best;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < p.size(); ++i)
            p[i] += off(random) * by * (i < 3 ? 1.5 : i < 6 ? 2.5 : 6.0);
        const double cost = fit.Solve(p, 30);
        if (cost < bestCost)
            bestCost = cost, best = p;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, cost, bestCost, Now() - t0);
    }
    for (Model& model : models)
        model.Points(0.0045f);
    points(0.005f);
    bestCost = fit.Solve(best, 30);
    std::printf("  with points less than half as far apart: %.2f (%.0f s)\n", bestCost, Now() - t0);
    float on[12], hold[12];
    fit.Seat(best, on);
    grenadedraw::Rigid(on, hold);
    std::printf("det %.4f\n", grenadedraw::Det3(hold));
    SayRow("    ", hold);
    int bad = 0;
    for (int k = 0; k < 4; ++k) {
        handpose::JointPose pose = PoseOf(&best[kSeat + kJoints * static_cast<size_t>(k)]);
        for (auto& finger : pose.finger)
            for (float& v : finger)
                v = std::round(v * 10.0f) * 0.1f;
        for (float* v : {&pose.fingerApart[0], &pose.fingerApart[1], &pose.fingerApart[2], &pose.fingerApart[3], &pose.thumbSpread, &pose.thumbOut, &pose.thumbRoll, &pose.thumbBase, &pose.thumbKnuckle, &pose.thumbLast})
            *v = std::round(*v * 10.0f) * 0.1f;
        SayPose("    ", pose);
        bad += Judge(m, a.hands[k / 2][k % 2], hold, pose, true) ? 0 : 1;
    }
    return bad;
}

int MeshOf(int skin) {
    return skin ? laddergrips::kDima : g_bareHands ? laddergrips::kBareHands : laddergrips::kMarines;
}

int CheckAll(const All& a) {
    int bad = 0;
    for (int b = 0; b < laddergrips::kBars; ++b) {
        std::printf("%s\n", laddergrips::kBar[b].name);
        for (int side = 0; side < 2; ++side)
            for (int skin = 0; skin < 2; ++skin)
                bad += Judge(a.bar[b], a.hands[side][skin], laddergrips::On(b, side, MeshOf(skin)), laddergrips::Fingers(b, side, MeshOf(skin)), true) ? 0 : 1;
        // How far a hand reaches behind the bar's middle: the wall is where the ladders' own feet and brackets end (from that middle: 29 cm, 50, 29, 17).
        float behind = 0.0f;
        for (int side = 0; side < 2; ++side)
            for (int skin = 0; skin < 2; ++skin) {
                const Hand& h = a.hands[side][skin];
                float bones[handpose::kBones][12], place[12], v[3], l[3];
                handpose::PoseJoints(laddergrips::Fingers(b, side, MeshOf(skin)), 1.0f, bones, 1.0f);
                grenadedraw::Invert(laddergrips::On(b, side, MeshOf(skin)), place);
                for (const int i : h.tris)
                    PoseVertex(h.v[static_cast<size_t>(i)], bones, v), grenadedraw::Transform(place, v, l), behind = std::min(behind, l[2]);
            }
        std::printf("  the furthest behind its middle: %.1f cm\n", behind * -100.0f);
    }
    std::printf("%d not clean\n", bad);
    return bad;
}

int LookAll(const All& a, const std::string& folder, int size) {
    int saved = 0;
    for (int b = 0; b < laddergrips::kBars; ++b)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = a.hands[0][skin];
            float bones[handpose::kBones][12], middle[3];
            handpose::PoseJoints(laddergrips::Fingers(b, 0, MeshOf(skin)), 1.0f, bones, 1.0f);
            const float centre[3] = {};
            grenadedraw::Transform(laddergrips::On(b, 0, MeshOf(skin)), centre, middle);
            grenadelook::Scene scene;
            SceneOf(h, bones, a.bar[b], laddergrips::On(b, 0, MeshOf(skin)), nullptr, grenaderows::kRingRest, scene);
            saved += Sheet(0, scene, middle, size, folder + "\\ladder_" + std::to_string(b) + (skin ? "_dima.bmp" : "_marines.bmp"), h.name + ", " + laddergrips::kBar[b].name) ? 1 : 0;
        }
    std::printf("%d pictures saved into %s\n", saved, folder.c_str());
    return saved ? 0 : 1;
}

}  // namespace

#ifndef LADDERGRIPFIT_NO_MAIN
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string dir = BuildFolder(argv[0]), mode, folder = ".";
    int bar = 0, tries = 4, size = 700, only = -1;
    for (int i = 1; i < argc; ++i) {
        const std::string w = argv[i];
        const bool more = i + 1 < argc;
        if (w == "in" && more)
            dir = argv[++i];
        else if (w == "bare")
            g_bareHands = true;
        else if (w == "threads" && more)
            g_threads = std::max(1, std::atoi(argv[++i]));
        else if (w == "--check")
            mode = w;
        else if (w == "--fit" && more) {
            mode = w, bar = std::clamp(std::atoi(argv[++i]), 0, laddergrips::kBars - 1);
            if (i + 1 < argc)
                tries = std::atoi(argv[++i]);
        } else if (w == "--polish" && more) {
            mode = w, bar = std::clamp(std::atoi(argv[++i]), 0, laddergrips::kBars - 1);
            if (i + 1 < argc)
                tries = std::atoi(argv[++i]);
            if (i + 1 < argc)
                only = std::atoi(argv[++i]);
        } else if (w == "--look" && more) {
            mode = w, folder = argv[++i];
            if (i + 1 < argc)
                size = std::clamp(std::atoi(argv[++i]), 200, 2400);
        } else {
            std::printf("not a word of laddergripfit's: %s\n", w.c_str());
            return 1;
        }
    }
    static All all;
    if (!LoadAll(dir, all))
        return 1;
    return mode == "--fit" ? FitBar(all, bar, tries) : mode == "--polish" ? Polish(all, bar, tries, only) : mode == "--look" ? LookAll(all, folder, size) : CheckAll(all);
}
#endif
