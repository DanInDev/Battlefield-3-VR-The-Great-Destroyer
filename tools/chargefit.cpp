// The claymore held in either hand (src/chargerows.h), on both meshes of the hands: seated by its end between the fingers and the thumb and the fingers
// closed onto it the exact way the M67's hold is (tools/grenadefit.cpp's own solver and measures, tools/grenadefit.h), every row measured again, pictures
// from the player's eye and every side (tools/grenadelook.h). A fitting tool, not run by the self-test.
//   chargefit [in <build folder>] [mesh <folder of mesh_8124_0_*>] [threads N] --fit <right|left> [tries]   prints the rows
//   chargefit ... --check                         every row of chargerows.h measured (exit 0: clean)
//   chargefit ... --look <folder> [tile's size]   the check pictures
//   chargefit ... --own <rows>                    the game's own hands (tools/chargeposes.py's rows) measured as they are
//   chargefit ... --ease <rows> <header>          ... eased where deeper than 1.5 mm, as little as does it, written as src/chargeposes.h
//   chargefit ... --checkown                      every row of src/chargeposes.h measured (exit 0: clean)
//   chargefit ... --lookown <folder> [tile's size]   its check pictures
#define main grenadefit_main
#include "grenadefit.cpp"
#undef main

#include <utility>

#include "../src/chargeposes.h"
#include "../src/chargerows.h"
#include "../src/chargerules.h"

namespace {

// A colour draw as the M67's struct has its mesh (all of it one piece: the body): count indices from start, its vertices from offset in the buffer; parts:
// its bones' places on its frame (the clacker's ten), null all of it as it is (the claymore, the C4's block: one bone).
bool LoadThing(const std::string& dir, int count, int start, size_t offset, const float (*parts)[12], int partCount, M67& m) {
    const std::string name = dir + "\\mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_";
    const auto vb = meshdump::ReadAll(name + "vb0.bin"), ib = meshdump::ReadAll(name + "ib.bin");
    if (vb.empty() || ib.size() < static_cast<size_t>(start + count) * 2)
        return false;
    std::vector<int> index(65536, -1);
    for (int j = start; j < start + count; ++j) {
        uint16_t i;
        std::memcpy(&i, &ib[static_cast<size_t>(j) * 2], 2);
        const size_t at = offset + static_cast<size_t>(i) * 48;
        if (at + 48 > vb.size())
            return false;
        if (index[i] < 0) {
            uint16_t h[3];
            std::memcpy(h, &vb[at], 6);
            index[i] = static_cast<int>(m.pos.size() / 3);
            float p[3] = {meshdump::Half(h[0]), meshdump::Half(h[1]), meshdump::Half(h[2])};
            if (parts) {
                // (Skinned: up to four bones, a byte's weight each. Its wire bends between two.)
                float sum[3] = {}, whole = 0.0f;
                for (size_t k = 0; k < 4; ++k) {
                    const float w = static_cast<float>(vb[at + 12 + k]);
                    if (w <= 0.0f)
                        continue;
                    if (vb[at + 8 + k] >= partCount)
                        return false;
                    float q[3];
                    grenadedraw::Transform(parts[vb[at + 8 + k]], p, q);
                    whole += w;
                    for (size_t j = 0; j < 3; ++j)
                        sum[j] += w * q[j];
                }
                for (size_t j = 0; j < 3; ++j)
                    p[j] = sum[j] / whole;
            }
            m.pos.insert(m.pos.end(), p, p + 3);
        }
        m.tris.push_back(index[i]);
    }
    const size_t n = m.pos.size() / 3;
    std::vector<int> weld(n);
    std::map<std::array<int, 3>, int> cell;
    for (size_t i = 0; i < n; ++i)
        weld[i] = cell.insert({{static_cast<int>(std::lround(m.pos[i * 3] * 2e4f)), static_cast<int>(std::lround(m.pos[i * 3 + 1] * 2e4f)), static_cast<int>(std::lround(m.pos[i * 3 + 2] * 2e4f))}, static_cast<int>(i)}).first->second;
    std::vector<float> sum(n * 3, 0.0f);
    m.piece.assign(m.tris.size() / 3, static_cast<uint8_t>(kBody));
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        const float *a = &m.pos[static_cast<size_t>(m.tris[t]) * 3], *b = &m.pos[static_cast<size_t>(m.tris[t + 1]) * 3], *c = &m.pos[static_cast<size_t>(m.tris[t + 2]) * 3];
        float e1[3], e2[3], x[3];
        Sub(b, a, e1), Sub(c, a, e2), Cross(e1, e2, x);
        for (size_t k = 0; k < 3; ++k)
            for (size_t j = 0; j < 3; ++j)
                sum[static_cast<size_t>(weld[static_cast<size_t>(m.tris[t + k])]) * 3 + j] += x[j];
        m.body.Add(a, b, c, kBody);
    }
    m.normal.resize(n * 3);
    for (size_t i = 0; i < n; ++i)
        std::memcpy(&m.normal[i * 3], &sum[static_cast<size_t>(weld[i]) * 3], 12), Unit(&m.normal[i * 3]);
    m.body.Build();
    Exposed(m.body, m.bodyBare);
    return true;
}

struct Claymore {
    M67 m;
    Hand hands[2][2];
};
bool LoadAll(const std::string& build, const std::string& mesh, Claymore& c) {
    if (!LoadThing(mesh, 8124, 0, 0, nullptr, 0, c.m)) {
        std::printf("the claymore's mesh not read: %s\\mesh_8124_0_*\n", mesh.c_str());
        return false;
    }
    bool ok = true;
    for (int side = 0; side < 2; ++side)
        ok = LoadMarine(build, side, c.hands[side][0]) && LoadDima(build + "\\gamemesh\\arms1p_rus_mesh", side, c.hands[side][1]) && ok;
    if (!ok)
        std::printf("the hands' dumps not read from %s\n", build.c_str());
    return ok;
}

// The middle of the end the hand has, in the claymore's mesh: the right hand its -x end (the player's right with its front away from him), the left +x.
constexpr float kEndIn = 0.030f, kEndUp = 0.012f;
void HeldAt(int side, float out[3]) { out[0] = (side == 1 ? -1.0f : 1.0f) * (0.108f - kEndIn), out[1] = kEndUp, out[2] = 0.008f; }

// How a hand has it: deepest anything of it is in the hand (mm), how far each finger's last part is off it.
struct Judged {
    Measured me;
    float fingers = 0.0f;
    int which[2] = {};
    float Deepest() const { return std::max(me.Most(), fingers); }
};
void Judge(const Claymore& c, const Hand& h, const float* hold, const handpose::JointPose& pose, float step, Judged& out) {
    float bones[handpose::kBones][12], on[12], place[12];
    handpose::PoseJoints(pose, 1.0f, bones, 1.0f);
    InLayout(h.side, hold, on);
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Measure(posed, c.m.body, c.m.bodyBare, step, out.me);
    out.fingers = FingersInEachOther(h, bones, step, out.which);
}
bool SayJudged(const Hand& h, const Judged& j) {
    int touching = 0;
    for (int f = 0; f < 5; ++f)
        touching += std::min(j.me.gap[SetOf(f, 2)], j.me.gap[SetOf(f, 3)]) <= 0.5f;
    const bool ok = j.Deepest() <= 1.5f && touching >= 4 && j.me.gap[SetOf(0, 3)] <= 0.5f;
    std::printf("  %s: deepest %.2f mm (%.2f in the thing, %.2f a finger in another), %d of its five fingers on it: %s\n", h.name.c_str(), j.Deepest(), j.me.Most(), j.fingers, touching, ok ? "clean" : "NOT CLEAN");
    SayMeasured(j.me);
    return ok;
}

int FitClaymore(const Claymore& c, int side, int tries) {
    const double t0 = Now();
    Grid body;
    body.Build(c.m.body, c.m.bodyBare, 0.015f, 0.0006f);
    Model models[2];
    for (int k = 0; k < 2; ++k)
        models[k].Make(c.hands[side][k], 0.008f);
    Fit fit;
    fit.models = {&models[0], &models[1]};
    fit.m67 = &body, fit.ring = &body;
    HeldAt(side, fit.centre);
    const auto points = [&](float step) {
        Surface none;
        M67Points(c.m, none, step, step, fit.points);
        std::vector<std::array<float, 3>> near;
        for (const auto& p : fit.points)  // (only the end within a hand's reach)
            if ((side == 1 ? -p[0] : p[0]) > -0.02f)
                near.push_back(p);
        fit.points.swap(near);
    };
    points(0.009f);
    // A plate held by its end: the fingers round its front edge and across its front, the thumb across its back.
    static const double kPlate[kJoints] = {32, 62, 28, 32, 62, 28, 32, 62, 28, 32, 62, 28, 6, 1, -4, -9, 5, 30, 10, 15, 15, 15};
    std::memcpy(kStart, kPlate, sizeof(kPlate));
    // The hand's middle, where the M67's body sits in it (its hold's own number), the claymore's end there: its top towards the thumb, its front where the
    // fingers point, its length out of the palm.
    float grip[12], held[3], f[3], t[3], n[3];
    InLayout(side, grenaderows::kHold[side == 1 ? grenaderows::kRight : grenaderows::GripOf(0, false)], grip);
    grenadedraw::Transform(grip, c.m.centre, held);
    grenadedraw::Transform(grip, grenaderows::kMesh.centre, held);
    Axes(0, f, t, n);  // (the left's layout: the right's hand is mirrored into it)
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    Params best;
    float bestBase[12] = {};
    double bestCost = 1e30;
    bool first = true;
    static const float kGo[][4] = {{0, 0, 0, 0}, {-8, 0, 0, 0}, {4, 0, -6, 0}, {0, 8, 0, 0}, {0, -8, 0, 0}, {0, 0, 0, 15}, {0, 0, 0, -15}};
    for (const auto& go : kGo) {
        // (The mesh's axes in the hand: y the thumb's way, z the fingers' turned by go[3] degrees towards the palm's side, x what's left: out of the palm
        // for the end the hand has inward. In the mirrored layout of the right hand the claymore is mirrored too, across its own middle: the same mesh.)
        float y[3], z[3], x[3];
        const float a = go[3] * 0.01745329f;
        std::memcpy(y, t, 12);
        const float d0 = Dot(f, y);
        for (int k = 0; k < 3; ++k)
            z[k] = f[k] - d0 * y[k];
        Unit(z);
        Cross(y, z, x);
        const float out = Dot(x, n) > 0.0f ? 1.0f : -1.0f;  // (x out of the palm or into it)
        for (int k = 0; k < 3; ++k)
            z[k] = z[k] * std::cos(a) + x[k] * out * std::sin(a);
        Unit(z);
        Cross(y, z, x);
        // The held end's inward way (from the end to the middle) out of the palm: the left hand has +x, so its -x is out of the palm; the right's layout is
        // mirrored, its x the mirror's.
        float base[12];
        const float want = side == 1 ? 1.0f : -1.0f;  // the sign x must have along the palm's normal
        const float s = Dot(x, n) * want > 0.0f ? 1.0f : -1.0f;
        for (int k = 0; k < 3; ++k)
            base[k * 4] = x[k] * s, base[k * 4 + 1] = y[k], base[k * 4 + 2] = z[k];
        if (std::exchange(first, false))
            std::printf("the claymore's axes in the hand: its length %s, det %.3f (the right's layout is mirrored: -1 there)\n", s > 0 ? "as a turn" : "mirrored", grenadedraw::Det3(base));
        float at[3], r[3];
        for (int k = 0; k < 3; ++k)
            at[k] = held[k] + 0.001f * (go[0] * f[k] + go[1] * t[k] + go[2] * n[k]);
        for (int k = 0; k < 3; ++k)
            r[k] = base[k * 4] * fit.centre[0] + base[k * 4 + 1] * fit.centre[1] + base[k * 4 + 2] * fit.centre[2], base[k * 4 + 3] = at[k] - r[k];
        std::memcpy(fit.base, base, sizeof(base));
        Params p(fit.Size(), 0.0);
        for (size_t h = 0; h < 2; ++h)
            std::memcpy(&p[kSeat + kJoints * h], kStart, sizeof(kPlate));
        double cost = fit.Solve(p, 40);
        std::printf("  start %.0f %.0f %.0f mm, %.0f degrees: %.1f (%.0f s)\n", go[0], go[1], go[2], go[3], cost, Now() - t0);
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
    points(0.004f);
    bestCost = fit.Solve(best, 40);
    std::printf("  with points less than half as far apart: %.2f (%.0f s)\n", bestCost, Now() - t0);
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

int CheckAll(const Claymore& c) {
    int bad = 0;
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            Judged j;
            Judge(c, c.hands[side][skin], chargerows::kHold[side], chargerows::kFingers[side][skin], 0.0005f, j);
            bad += SayJudged(c.hands[side][skin], j) ? 0 : 1;
        }
    return bad;
}

int LookAll(const Claymore& c, const std::string& folder, int size) {
    static const char* const kFile[2] = {"marines", "dima"};
    int saved = 0;
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = c.hands[side][skin];
            float bones[handpose::kBones][12], middle[3], end[3];
            handpose::PoseJoints(chargerows::kFingers[side][skin], 1.0f, bones, 1.0f);
            HeldAt(side, end);
            grenadedraw::Transform(chargerows::kHold[side], end, middle);
            grenadelook::Scene scene;
            SceneOf(h, bones, c.m, chargerows::kHold[side], nullptr, grenaderows::kRingRest, scene);
            const std::string name = folder + "\\claymore_" + (side ? "right" : "left") + "_" + kFile[skin], what = h.name + ", the claymore";
            saved += Sheet(side, scene, middle, size, name + "_sheet.bmp", what) ? 1 : 0;
            float eye[3], at[3], up[3];
            EyeOf(side, middle, false, eye, at, up);
            saved += grenadelook::Draw(scene, grenadelook::Look(eye, at, up, 0.32f), size * 2, what + ", the player's eye").Save(name + "_eye.bmp") ? 1 : 0;
        }
    std::printf("%d pictures saved into %s\n", saved, folder.c_str());
    return saved ? 0 : 1;
}

// ---------------------------------------------------------------- the game's own hands (tools/chargeposes.py's rows), measured, eased, written

// What's held, as src/chargeposes.h has them.
enum Thing { kTheClaymore, kTheBlock, kTheClacker, kTheClackerIn, kThings };
const char* const kThing[kThings] = {"claymore", "c4", "clacker", "clackerin"};
struct Held {
    bool have = false;
    float on[12] = {};                       // the thing on that hand's palm bone
    float fingers[handpose::kBones][12] = {};  // the hand's bones on its palm, the left's layout
};
constexpr int kBetween = 3;  // the clacker's lever a quarter, half and three quarters in: eased with its two ends, as charges.cpp draws the hand between them
constexpr float Between(int k) { return static_cast<float>(k + 1) / static_cast<float>(kBetween + 1); }
struct OwnSet {
    Held game[kThings + kBetween][2];
    float parts[2][10][12] = {};  // the clacker's, let be and squeezed
    M67 m[kThings + kBetween];
    Hand hands[2][2];
};
// The hand's mirror image on a thing its own mirror image across the plane at: its place on the other palm (a turn again).
void Mirrored(const float* on, int axis, float at, float* out) {
    float turned[12], flip[12];
    grenadedraw::Identity(flip);
    flip[axis * 5] = -1.0f, flip[axis * 4 + 3] = 2.0f * at;
    grenadedraw::Compose(on, flip, turned);
    for (int c = 0; c < 4; ++c)
        turned[c] = -turned[c];
    std::memcpy(out, turned, sizeof(turned));
}
bool LoadOwn(const std::string& build, const std::string& rows, OwnSet& s) {
    std::ifstream in(rows);
    int parts[2] = {}, fingers[kThings][2] = {};
    for (std::string line; std::getline(in, line);) {
        std::istringstream words(line);
        std::string who, what;
        float m[12];
        words >> who >> what;
        for (float& v : m)
            words >> v;
        const size_t cut = who.find('_');
        if (!words || cut == std::string::npos)
            continue;
        int t = 0;
        while (t < kThings && who.substr(0, cut) != kThing[t])
            ++t;
        if (t == kThings)
            continue;
        const int side = who.substr(cut + 1) == "right" ? 1 : 0;
        Held& h = s.game[t][side];
        if (what == "on")
            std::memcpy(h.on, m, sizeof(m)), h.have = true;
        else if (what == "finger" && fingers[t][side] < handpose::kBones)
            std::memcpy(h.fingers[fingers[t][side]++], m, sizeof(m));
        else if (what == "part" && t >= kTheClacker && parts[t - kTheClacker] < 10)
            std::memcpy(s.parts[t - kTheClacker][parts[t - kTheClacker]++], m, sizeof(m));
    }
    const std::string c4 = build + "\\charges\\c4_1p_mesh";
    if (parts[0] != 10 || parts[1] != 10 || !LoadThing(build + "\\charges\\claymore", 8124, 0, 0, nullptr, 0, s.m[kTheClaymore]) ||
        !LoadThing(c4, 7239, 0, 0, nullptr, 0, s.m[kTheBlock]) || !LoadThing(c4, 8070, 7239, 96288, s.parts[0], 10, s.m[kTheClacker]) ||
        !LoadThing(c4, 8070, 7239, 96288, s.parts[1], 10, s.m[kTheClackerIn]))
        return false;
    for (int k = 0; k < kBetween; ++k) {
        float way[10][12];
        for (int p = 0; p < 10; ++p)
            charge::PartWay(s.parts[0][p], s.parts[1][p], Between(k), way[p]);
        if (!LoadThing(c4, 8070, 7239, 96288, way, 10, s.m[kThings + k]))
            return false;
    }
    // The left hand's on the C4 and its clacker, which the game never has there: the right's mirror image, each thing mirrored where it's most alike (the
    // block across its middle left to right, the clacker across its middle front to back: its lever stays under the fingers).
    for (int t = kTheBlock; t < kThings; ++t) {
        const Held& r = s.game[t][1];
        Held& l = s.game[t][0];
        if (!r.have)
            return false;
        l = r;
        Mirrored(r.on, t == kTheBlock ? 0 : 2, t == kTheBlock ? 0.0124f : 0.005f, l.on);
    }
    bool ok = s.game[kTheClaymore][0].have && s.game[kTheClaymore][1].have;
    for (int side = 0; side < 2; ++side)
        ok = LoadMarine(build + "\\charges\\hands", side, s.hands[side][0]) && LoadDima(build + "\\charges\\hands\\gamemesh\\arms1p_rus_mesh", side, s.hands[side][1]) && ok;
    return ok;
}
void JudgeBones(const M67& m, const Hand& h, const float* hold, const float (*bones)[12], float step, Judged& out) {
    float on[12], place[12];
    InLayout(h.side, hold, on);
    grenadedraw::Invert(on, place);
    Posed posed;
    PoseHand(h, bones, place, posed);
    Measure(posed, m.body, m.bodyBare, step, out.me);
    out.fingers = FingersInEachOther(h, bones, step, out.which);
}
// The game's own hold eased: the thing moved in the hand (mm and degrees about the hand's axes, x 0-5), each finger bent at its three joints (degrees, 6-20)
// and swung sideways (21-25) till nothing is deeper than kAllow and what touched it still does, each as little as does it.
constexpr size_t kEase = 26;
struct Easing {
    const Model* model = nullptr;
    const Grid* thing = nullptr;
    std::vector<std::array<float, 3>> points;  // over the thing's skin
    float centre[3] = {};                      // its middle by the hand
    int side = 0;
    const Held* from = nullptr;
    Easing* also = nullptr;  // the same hand on the same thing the other way it is (the clacker squeezed): one seat and one easing for both
    bool seatFixed = false, fingersFixed = false;
    // How deep anything is (mm): the skin in the thing, the thing in the hand, a finger in another; by the points alone.
    struct Depths {
        float skin = 0.0f, edge = 0.0f, fingers = 0.0f;
        int skinSet = 0;
    };
    double touch[kSets] = {};  // each part's nearest as the game has it (m)
    double allow = 0.0010;        // how deep a point may be for nothing (m)
    double pull = 1.0;            // what a part off it costs a millimetre
    double more[2] = {};          // how much deeper than the points have it the whole skin was measured (m): the thing's edge in the hand, a finger in another

    void Seat(const Params& x, float* layout) const {
        float base[12];
        InLayout(side, from->on, base);
        Fit seat;
        std::memcpy(seat.base, base, sizeof(base)), std::memcpy(seat.centre, centre, sizeof(centre));
        Params p(x.begin(), x.begin() + 6);
        seat.Seat(p, layout);
    }
    void Bones(const Params& x, float (*bones)[12]) const {
        std::memcpy(bones, from->fingers, sizeof(from->fingers));
        for (int f = 0; f < 5; ++f) {
            const float bend[3] = {static_cast<float>(x[6 + static_cast<size_t>(f) * 3]), static_cast<float>(x[7 + static_cast<size_t>(f) * 3]), static_cast<float>(x[8 + static_cast<size_t>(f) * 3])};
            handpose::BendFingerJoints(bones, f, bend);
            handpose::SwingFinger(bones, f, static_cast<float>(x[21 + static_cast<size_t>(f)]));
        }
    }
    // What a point that deep costs: nothing to allow, then by the millimetre, and dear past the glove's own give at the end (no one point left too deep).
    float In(double deep) const {
        return static_cast<float>((kIn * std::max(0.0, deep - allow) + (allow < 0.0011 ? 50.0 * std::max(0.0, deep - 0.0010) : 0.0)) * 1000.0);
    }
    void Allow(double mm) {
        allow = mm * 0.001;
        if (also)
            also->Allow(mm);
    }
    void Residuals(const Params& x, std::vector<float>& r, double* nearestOut = nullptr, Depths* depths = nullptr) const {
        float bones[handpose::kBones][12], back[handpose::kBones][12], on[12], place[12];
        Bones(x, bones);
        for (int b = 0; b < handpose::kBones; ++b)
            grenadedraw::Invert(bones[b], back[b]);
        Seat(x, on);
        grenadedraw::Invert(on, place);
        {
            const Model& model = *this->model;
            std::vector<float> at(model.h->v.size() * 3);
            for (size_t i = 0; i < model.h->v.size(); ++i)
                PoseVertex(model.h->v[i], bones, &at[i * 3]);
            double nearest[kSets];
            for (double& n : nearest)
                n = 0.1;
            for (const Model::Sample& s : model.samples) {
                float p[3], q[3];
                for (size_t k = 0; k < 3; ++k)
                    p[k] = s.w[0] * at[static_cast<size_t>(s.v[0]) * 3 + k] + s.w[1] * at[static_cast<size_t>(s.v[1]) * 3 + k] + s.w[2] * at[static_cast<size_t>(s.v[2]) * 3 + k];
                grenadedraw::Transform(place, p, q);
                const double d = thing->At(q);
                nearest[s.set] = std::min(nearest[s.set], d);
                if (depths && -d * 1000.0 > depths->skin)
                    depths->skin = static_cast<float>(-d * 1000.0), depths->skinSet = s.set;
                r.push_back(In(-d));
                const int f = (s.set - 1) / 4, part = s.set == 0 ? 0 : (s.set - 1) % 4;
                if (part < 2)
                    continue;
                double deep = 0.0;
                for (int g = 0; g < 5; ++g)
                    for (int e = 1; e < 4 && g != f && (f == 0 || g == 0 || std::abs(f - g) == 1); ++e) {
                        float local[3];
                        grenadedraw::Transform(back[model.boneOf[g][e]], p, local);
                        if (model.part[g][e].Holds(local))
                            deep = std::max(deep, -static_cast<double>(model.part[g][e].At(local)));
                    }
                if (depths && deep > 0.0)
                    depths->fingers = std::max(depths->fingers, static_cast<float>(deep * 1000.0));
                r.push_back(In(deep + (deep > 0.0 ? more[1] : 0.0)));
            }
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
                if (depths)
                    depths->edge = std::max(depths->edge, static_cast<float>(deep * 1000.0));
                r.push_back(In(deep + (deep > 0.0 ? more[0] : 0.0)));
            }
            for (int k = 1; k < kSets; ++k) {  // (a part that touched it, or was in it, still on it; one off it no further off than it was)
                const double was = std::max(0.0002, touch[k]);
                r.push_back(k == kCuff || touch[k] > 0.012 ? 0.0f : static_cast<float>(pull * std::max(0.0, nearest[k] - was) * 1000.0));
            }
            if (nearestOut)
                std::memcpy(nearestOut, nearest, sizeof(nearest));
        }
        // (Each move dear from the first, dearer than any depth past what a hold like the game's can be off it by.)
        for (size_t i = 0; i < kEase; ++i) {
            const double most = i < 3 ? kMostSeat[0] : i < 6 ? kMostSeat[1] : i < 21 ? kMostBend : kMostSwing;
            r.push_back(static_cast<float>(x[i] / (i < 3 ? 1.0 : i < 6 ? 1.0 : 2.0)));
            r.push_back(static_cast<float>(40.0 * std::max(0.0, std::fabs(x[i]) - most)));
        }
        if (also)
            also->Residuals(x, r);
    }
    double Cost(const Params& x) const {
        std::vector<float> r;
        Residuals(x, r);
        double s = 0.0;
        for (float v : r)
            s += static_cast<double>(v) * v;
        return s;
    }
    // (From as deep as the game has it, less and less of it for nothing: straight from the end, a finger deep in it takes the first way out.)
    double SolveEased(Params& x) {
        const auto stage = [&](bool seat, bool fingers) {
            const bool was = seatFixed;
            seatFixed = seatFixed || !seat, fingersFixed = !fingers;
            for (const double mm : {12.0, 8.0, 5.0, 3.0, 2.0})
                Allow(mm), Solve(x, 6);
            seatFixed = was, fingersFixed = false;
        };
        if (!seatFixed)
            stage(true, false);  // (the thing out of the palm first ...)
        stage(false, true);      // (... then each finger off or onto it)
        for (const double mm : {1.6, 1.2})
            Allow(mm), Solve(x, 10);
        Allow(0.85);
        return Solve(x, 30);
    }
    // From another hand's own easing (the other skin's, the other side's: every hand in the left's layout), near its end already.
    double SolveFrom(Params& x) {
        for (const double mm : {3.0, 1.8, 1.2})
            Allow(mm), Solve(x, 8);
        Allow(0.85);
        return Solve(x, 25);
    }
    static constexpr double kMostSeat[2] = {24.0, 14.0}, kMostBend = 28.0, kMostSwing = 14.0;  // mm, degrees; degrees a joint
    double Solve(Params& x, int steps) const {
        double cost = Cost(x), damp = 1e-2;
        for (int step = 0; step < steps; ++step) {
            std::vector<float> r;
            Residuals(x, r);
            std::vector<std::vector<float>> col(kEase);
            ParallelEach(kEase, [&](size_t c) {
                if ((c < 6 && seatFixed) || (c >= 6 && fingersFixed))
                    return;
                const double e = c < 3 ? 0.04 : 0.12;
                Params a = x, b = x;
                a[c] += e, b[c] -= e;
                std::vector<float> ra, rb;
                Residuals(a, ra), Residuals(b, rb);
                for (size_t k = 0; k < ra.size(); ++k)
                    ra[k] = static_cast<float>((static_cast<double>(ra[k]) - rb[k]) / (2 * e));
                col[c].swap(ra);
            });
            std::vector<double> A(kEase * kEase, 0.0), g(kEase, 0.0);
            for (size_t i = 0; i < kEase; ++i)
                for (size_t k = 0; k < col[i].size(); ++k) {
                    g[i] += static_cast<double>(col[i][k]) * r[k];
                    if (col[i][k] != 0.0f)
                        for (size_t j = i; j < kEase; ++j)
                            if (!col[j].empty())
                                A[i * kEase + j] += static_cast<double>(col[i][k]) * col[j][k];
                }
            bool better = false;
            const double was = cost;
            for (int tries = 0; tries < 7 && !better; ++tries) {
                std::vector<double> m(kEase * (kEase + 1), 0.0);
                for (size_t i = 0; i < kEase; ++i) {
                    for (size_t j = 0; j < kEase; ++j)
                        m[i * (kEase + 1) + j] = A[std::min(i, j) * kEase + std::max(i, j)];
                    m[i * (kEase + 1) + i] += damp * (A[i * kEase + i] + 1.0) + 1e-9;
                    m[i * (kEase + 1) + kEase] = -g[i];
                }
                for (size_t i = 0; i < kEase; ++i)  // (positive definite: no pivots needed)
                    for (size_t k = 0; k < kEase; ++k)
                        if (k != i) {
                            const double by = m[k * (kEase + 1) + i] / m[i * (kEase + 1) + i];
                            for (size_t j = i; j <= kEase; ++j)
                                m[k * (kEase + 1) + j] -= by * m[i * (kEase + 1) + j];
                        }
                Params to = x;
                for (size_t i = 0; i < kEase; ++i)
                    to[i] += m[i * (kEase + 1) + kEase] / m[i * (kEase + 1) + i];
                const double c = Cost(to);
                if (c < cost)
                    x = to, cost = c, damp = std::max(1e-6, damp * 0.3), better = true;
                else
                    damp = std::max(1e-6, damp * 5.0);
            }
            if (!better || was - cost < 1e-4 * was)
                break;
        }
        return cost;
    }
    template <typename F>
    static void ParallelEach(size_t n, F f) {
        std::atomic<size_t> next{0};
        std::vector<std::thread> pool;
        for (int t = 0; t < std::max(1, g_threads); ++t)
            pool.emplace_back([&]() {
                for (size_t i; (i = next.fetch_add(1)) < n;)
                    f(i);
            });
        for (std::thread& t : pool)
            t.join();
    }
};

// The signed distances to a thing round where a hand is on it alone (its skin's points in the thing's space, 12 mm further each way; cells of 1.2 mm; past
// far from its skin taken as that far): the whole claymore's would take a hundred times as long.
void GridBy(const M67& m, const std::vector<float>& reach, float far, Grid& out) {
    out.cell = 0.0012f;
    for (size_t k = 0; k < 3; ++k) {
        float lo = 1e9f, hi = -1e9f;
        for (size_t i = k; i < reach.size(); i += 3)
            lo = std::min(lo, reach[i]), hi = std::max(hi, reach[i]);
        lo = std::max(lo, m.body.nodes[0].lo[k]) - far, hi = std::min(hi, m.body.nodes[0].hi[k]) + far;
        out.lo[k] = lo, out.n[k] = std::max(2, static_cast<int>(std::ceil((hi - lo) / out.cell)) + 1);
    }
    out.v.assign(static_cast<size_t>(out.n[0]) * static_cast<size_t>(out.n[1]) * static_cast<size_t>(out.n[2]), far);
    ParallelFor(static_cast<size_t>(out.n[1]) * static_cast<size_t>(out.n[2]), [&](size_t row) {
        const int y = static_cast<int>(row % static_cast<size_t>(out.n[1])), z = static_cast<int>(row / static_cast<size_t>(out.n[1]));
        for (int x = 0; x < out.n[0]; ++x) {
            const float p[3] = {out.lo[0] + static_cast<float>(x) * out.cell, out.lo[1] + static_cast<float>(y) * out.cell, out.lo[2] + static_cast<float>(z) * out.cell};
            int tri = -1;
            const float d = m.bodyBare.Nearest(p, far, &tri);
            out.v[out.Index(x, y, z)] = (m.body.In(p) ? -1.0f : 1.0f) * (tri >= 0 ? d : far);
        }
    });
}
void WriteRow(std::ofstream& out, const char* before, const float* m, const char* after) {
    out << before << "{";
    char t[24];
    for (int i = 0; i < 12; ++i) {
        std::snprintf(t, sizeof(t), "%.6ff%s", static_cast<double>(m[i]), i < 11 ? ", " : "");
        out << t;
    }
    out << "}" << after;
}
// The C4's block brought to the palm: the game's pose has it at its bone's rest, 4 cm in front of the open hand (its own way there isn't in the package):
// straight along the palm's normal till it touches.
void Nearer(const M67& m, const Hand& h, Held& held) {
    float f[3], up[3], n[3], out[12];
    Axes(h.side, f, up, n);
    std::memcpy(out, held.on, sizeof(out));
    for (int mm = 0; mm < 90; ++mm) {
        float on[12], place[12];
        InLayout(h.side, out, on), grenadedraw::Invert(on, place);
        for (size_t i = 0; i < h.v.size(); ++i) {
            float p[3];
            PoseVertex(h.v[i], held.fingers, p), grenadedraw::Transform(place, p, p);
            if (h.setOf[i] != kCuff && m.body.In(p)) {
                std::printf("the block brought %d mm to the %s palm\n", mm - 1, h.side ? "right" : "left");
                return;
            }
        }
        std::memcpy(held.on, out, sizeof(out));
        for (int k = 0; k < 3; ++k)
            out[k * 4 + 3] -= 0.001f * n[k];
    }
}
// A hand's solids (Model's grids) kept in a file by it: made once, they take minutes.
bool Kept(const std::string& file, Model& m, bool save) {
    std::vector<Grid*> all{&m.palm};
    for (auto& finger : m.part)
        for (int s = 1; s < 4; ++s)
            all.push_back(&finger[s]);
    std::fstream f(file, std::ios::binary | (save ? std::ios::out : std::ios::in));
    const auto pass = [&](void* at, size_t n) { save ? static_cast<void>(f.write(static_cast<const char*>(at), static_cast<std::streamsize>(n))) : static_cast<void>(f.read(static_cast<char*>(at), static_cast<std::streamsize>(n))); };
    for (Grid* g : all) {
        pass(g->lo, sizeof(g->lo)), pass(&g->cell, sizeof(g->cell)), pass(g->n, sizeof(g->n));
        if (!f)
            return false;
        g->v.resize(static_cast<size_t>(g->n[0]) * static_cast<size_t>(g->n[1]) * static_cast<size_t>(g->n[2]));
        pass(g->v.data(), g->v.size() * sizeof(float));
    }
    return static_cast<bool>(f);
}
int EaseOwn(OwnSet& s, const std::string& header) {
    const double t0 = Now();
    for (int side = 0; side < 2; ++side)
        Nearer(s.m[kTheBlock], s.hands[side][0], s.game[kTheBlock][side]);
    Model models[2][2];
    for (int side = 0; side < 2; ++side)
        for (int skin = 0; skin < 2; ++skin)
        {
            Model& m = models[side][skin];
            const std::string file = header + ".hand" + std::to_string(side) + std::to_string(skin);
            m.h = &s.hands[side][skin];
            for (int b = 0; b < handpose::kBones; ++b)
                if (handpose::FingerOf(b) >= 0)
                    m.boneOf[handpose::FingerOf(b)][handpose::DepthOf(b)] = b;
            if (Kept(file, m, false))
                m.Points(0.0035f);
            else
                m.Make(s.hands[side][skin], 0.0035f), Kept(file, m, true);
        }
    std::printf("the hands: %.0f s\n", Now() - t0);
    Held eased[kThings][2][2];
    Params done[kThings][2][2];
    static Model fine[2][2];  // the same hands, their points closer: the last steps by them
    for (int side = 0; side < 2; ++side)
        for (int skin = 0; skin < 2; ++skin)
            fine[side][skin] = models[side][skin], fine[side][skin].Points(0.0013f);
    for (int hand = 3; hand >= 0; --hand) {
        const int side = hand / 2, skin = hand % 2;
        Easing easings[kThings + kBetween];
        Grid grid[kThings + kBetween];
        Params rest(kEase, 0.0);
        std::memcpy(s.game[kTheClackerIn][side].on, s.game[kTheClacker][side].on, sizeof(s.game[kTheClacker][side].on));  // (0.6 mm apart: the hand still)
        for (int k = 0; k < kBetween; ++k) {
            const Held &out = s.game[kTheClacker][side], &in = s.game[kTheClackerIn][side];
            Held& h = s.game[kThings + k][side];
            h = out;
            for (int b = 0; b < handpose::kBones; ++b)
                charge::PartWay(out.fingers[b], in.fingers[b], Between(k), h.fingers[b]);
        }
        // (Each one's grid, points and touch first: the clacker's are eased together.)
        for (int t = 0; t < kThings + kBetween; ++t) {
            Easing& e = easings[t];
            e.model = &models[side][skin], e.side = side, e.from = &s.game[t][side];
            // The thing's middle by the hand (what its turns are about), and its skin's points within a hand's reach.
            float on[12], place[12];
            InLayout(side, e.from->on, on);
            grenadedraw::Invert(on, place);
            std::vector<float> reach;
            for (size_t i = 0; i < s.hands[side][skin].v.size(); ++i) {
                if (s.hands[side][skin].setOf[i] == kCuff)
                    continue;
                float p[3];
                PoseVertex(s.hands[side][skin].v[i], e.from->fingers, p), grenadedraw::Transform(place, p, p);
                reach.insert(reach.end(), p, p + 3);
            }
            GridBy(s.m[t], reach, t == kTheBlock ? 0.03f : 0.012f, grid[t]);
            e.thing = &grid[t];
            Surface none;
            M67Points(s.m[t], none, 0.0017f, 0.0017f, e.points);
            std::vector<std::array<float, 3>> near;
            for (const auto& p : e.points) {
                bool by = false;
                for (size_t i = 0; i < reach.size() && !by; i += 3)
                    by = std::hypot(p[0] - reach[i], p[1] - reach[i + 1], p[2] - reach[i + 2]) < 0.035f;
                if (by)
                    near.push_back(p);
            }
            e.points.swap(near);
            for (const auto& p : e.points)
                for (size_t k = 0; k < 3; ++k)
                    e.centre[k] += p[k] / static_cast<float>(e.points.size());
            if (t >= kTheClackerIn)
                std::memcpy(e.centre, easings[kTheClacker].centre, sizeof(e.centre));
            Params x(kEase, 0.0);
            double nearest[kSets];
            std::vector<float> r;
            e.Residuals(x, r, nearest);
            std::memcpy(e.touch, nearest, sizeof(nearest));
            for (int k = 1; k < kSets && t == kTheBlock; ++k)  // (the open palm's fingers laid on it: Nearer)
                e.touch[k] = 0.0, e.pull = 0.3;
            for (int k = 1; k < kSets && t >= kThings; ++k)  // (on the way in the fingers follow the lever as they come)
                e.touch[k] = 0.1;
        }
        for (int t = 0; t < kThings; ++t) {
            Easing& e = easings[t];
            Params x(kEase, 0.0);
            std::vector<float> r;
            if (t == kTheClacker)
                e.also = &easings[kTheClackerIn];
            if (t == kTheClackerIn)  // (eased with the one before)
                x = rest;
            std::printf("%s, %s: %.0f thousand cells, %zu points by it (%.0f s)\n", kThing[t], s.hands[side][skin].name.c_str(), static_cast<double>(grid[t].v.size()) / 1000.0, e.points.size(), Now() - t0);
            Easing::Depths was, is;
            r.clear(), e.Residuals(x, r, nullptr, &was);
            const double before = e.Cost(x);
            double cost = before;
            if (t != kTheClackerIn) {
                cost = 1e30;
                for (const Params* from : {&done[t][side][1 - skin], &done[t][1 - side][skin], &done[t][1 - side][1 - skin]})
                    if (!from->empty()) {
                        Params y = *from;
                        const double c = e.SolveFrom(y);
                        std::printf("  from another hand's: %.1f (%.0f s)\n", c, Now() - t0);
                        if (c < cost)
                            cost = c, x = y;
                    }
                if (cost > 1500.0) {
                    Params y(kEase, 0.0);
                    const double c = e.SolveEased(y);
                    std::printf("  from the game's: %.1f (%.0f s)\n", c, Now() - t0);
                    if (c < cost)
                        cost = c, x = y;
                }
                for (int k = 0; k < kBetween && t == kTheClacker; ++k)
                    easings[t + 1 + k].also = &easings[t + 2 + k];
                for (Easing* one = &e; one; one = one->also)
                    one->model = &fine[side][skin];
                e.Allow(0.85);
                cost = e.Solve(x, 12);
                // Measured whole, as --checkown does: what the points don't see of it (the skin between two bones) counted deeper, and again.
                Params best = x;
                float least = 1e9f;
                for (int round = 0; round < 5; ++round) {
                    float deepest = 0.0f;
                    for (int k = 0; k < (t == kTheClacker ? 2 + kBetween : 1); ++k) {
                        Easing& one = easings[t + k];
                        float on[12], held[12], bones[handpose::kBones][12];
                        one.Seat(x, on), InLayout(side, on, held), one.Bones(x, bones);
                        if (k >= 2) {  // (as it's drawn: between the two eased)
                            float out[handpose::kBones][12], in[handpose::kBones][12];
                            e.Bones(x, out), easings[t + 1].Bones(x, in);
                            for (int b = 0; b < handpose::kBones; ++b)
                                charge::PartWay(out[b], in[b], Between(k - 2), bones[b]);
                        }
                        Judged j;
                        JudgeBones(s.m[t + k], s.hands[side][skin], held, bones, 0.0007f, j);
                        deepest = std::max(deepest, j.Deepest());
                        one.more[0] = std::min(0.0016, one.more[0] + std::max(0.0, j.me.Most() - 1.2) * 0.001);
                        one.more[1] = std::min(0.0016, one.more[1] + std::max(0.0, j.fingers - 1.2) * 0.001);
                    }
                    std::printf("  measured whole: %.2f mm (%.0f s)\n", deepest, Now() - t0);
                    if (deepest < least)
                        least = deepest, best = x;
                    if (deepest <= 1.35f)
                        break;
                    e.Solve(x, 12);
                }
                x = best, cost = e.Cost(x);
                done[t][side][skin] = rest = x;
            }
            r.clear(), e.Residuals(x, r, nullptr, &is);
            for (const auto& d : {was, is})
                std::printf("  the skin %.1f mm in it (%s), its edge %.1f in the skin, a finger %.1f in another\n", d.skin, kSetName[d.skinSet], d.edge, d.fingers);
            float layout[12], back[12];
            e.Seat(x, layout), InLayout(side, layout, back);
            Held& h = eased[t][side][skin];
            h.have = grenadedraw::Rigid(back, h.on);
            e.Bones(x, h.fingers);
            std::printf("%s, %s (%.0f s): cost %.1f -> %.1f; moved %.1f %.1f %.1f mm, turned %.1f %.1f %.1f degrees; bent", kThing[t], s.hands[side][skin].name.c_str(), Now() - t0, before, cost, x[0], x[1], x[2], x[3], x[4], x[5]);
            for (int f = 0; f < 5; ++f)
                std::printf(" %s %.1f %.1f %.1f (%.1f)", kFingerName[f], x[6 + static_cast<size_t>(f) * 3], x[7 + static_cast<size_t>(f) * 3], x[8 + static_cast<size_t>(f) * 3], x[21 + static_cast<size_t>(f)]);
            std::printf("\n");
        }
    }
    std::ofstream out(header, std::ios::binary);
    out << "#pragma once\n"
           "// The game's own hands on the claymore, the C4 and its clacker (docs/research/charges.md section 4), out of its own animation packages by\n"
           "// tools/chargeposes.py and eased by tools/chargefit.cpp --ease where they went deeper than 1.5 mm into it (made by it: change that, not this).\n"
           "// kOn: the thing's mesh on that hand's palm bone (the left's 1, the right's 32); kFingers, kClackerIn (the clacker squeezed): the hand's bones on its\n"
           "// palm, the left glove's layout (a right hand's mirrored); kPart: the clacker's ten bones (its colour draw's order) on kOn, let be and squeezed. The\n"
           "// left hand's on the C4 and its clacker, which the game never has there, are the right's mirrored. Each on the Marines' gloves, then on Dima's hands.\n\n"
           "namespace chargeposes {\n\n"
           "enum Thing { kClaymore, kC4, kClacker, kThings };  // (the first two as charge::Item)\n"
           "inline constexpr int kParts = 10;\n\n"
           "inline constexpr float kOn[kThings][2][2][12] = {\n";
    for (int t = 0; t < kTheClackerIn; ++t) {
        out << "    {\n";
        for (int side = 0; side < 2; ++side)
            WriteRow(out, "        {", eased[t][side][0].on, ", "), WriteRow(out, "", eased[t][side][1].on, "},\n");
        out << "    },\n";
    }
    out << "};\ninline constexpr float kFingers[kThings][2][2][23][12] = {\n";
    const auto hand = [&](const Held& h, const char* pad) {
        out << pad << "{\n";
        for (const auto& b : h.fingers)
            WriteRow(out, (std::string(pad) + "    ").c_str(), b, ",\n");
        out << pad << "},\n";
    };
    for (int t = 0; t < kTheClackerIn; ++t) {
        out << "    {\n";
        for (int side = 0; side < 2; ++side)
            out << "        {\n", hand(eased[t][side][0], "            "), hand(eased[t][side][1], "            "), out << "        },\n";
        out << "    },\n";
    }
    out << "};\ninline constexpr float kClackerIn[2][2][23][12] = {\n";
    for (int side = 0; side < 2; ++side)
        out << "    {\n", hand(eased[kTheClackerIn][side][0], "        "), hand(eased[kTheClackerIn][side][1], "        "), out << "    },\n";
    out << "};\ninline constexpr float kPart[2][kParts][12] = {\n";
    for (const auto& pose : s.parts) {
        out << "    {\n";
        for (const auto& p : pose)
            WriteRow(out, "        ", p, ",\n");
        out << "    },\n";
    }
    out << "};\n\n}  // namespace chargeposes\n";
    std::printf("%s written (%.0f s)\n", header.c_str(), Now() - t0);
    return out ? 0 : 1;
}

// src/chargeposes.h's: a thing's (kThings' order) mesh, hold and fingers there.
Held OwnRow(int t, int side, int skin) {
    Held h;
    h.have = true;
    const int thing = t == kTheClackerIn ? static_cast<int>(chargeposes::kClacker) : t;
    std::memcpy(h.on, chargeposes::kOn[thing][side][skin], sizeof(h.on));
    std::memcpy(h.fingers, t == kTheClackerIn ? chargeposes::kClackerIn[side][skin] : chargeposes::kFingers[thing][side][skin], sizeof(h.fingers));
    return h;
}
bool LoadThings(const std::string& build, OwnSet& s) {
    const std::string c4 = build + "\\charges\\c4_1p_mesh";
    bool ok = LoadThing(build + "\\charges\\claymore", 8124, 0, 0, nullptr, 0, s.m[kTheClaymore]) && LoadThing(c4, 7239, 0, 0, nullptr, 0, s.m[kTheBlock]) &&
              LoadThing(c4, 8070, 7239, 96288, chargeposes::kPart[0], 10, s.m[kTheClacker]) && LoadThing(c4, 8070, 7239, 96288, chargeposes::kPart[1], 10, s.m[kTheClackerIn]);
    for (int side = 0; side < 2; ++side)
        ok = ok && LoadMarine(build + "\\charges\\hands", side, s.hands[side][0]) && LoadDima(build + "\\charges\\hands\\gamemesh\\arms1p_rus_mesh", side, s.hands[side][1]);
    return ok;
}
int LookOwn(const OwnSet& s, const std::string& folder, int size) {
    int saved = 0;
    for (int t = 0; t < kThings; ++t)
        for (int side = 1; side >= 0; --side)
            for (int skin = 0; skin < 2; ++skin) {
                const Hand& h = s.hands[side][skin];
                const Held held = OwnRow(t, side, skin);
                // (Its middle by the hand: the nearest to where a fist's middle is, along the palm's normal.)
                float middle[3] = {}, best = 1e9f, f[3], up[3], n[3], fist[3];
                Axes(side, f, up, n);
                grenadedraw::Transform(grenaderows::kHold[side == 1 ? grenaderows::kRight : grenaderows::GripOf(0, false)], grenaderows::kMesh.centre, fist);
                for (size_t i = 0; i < s.m[t].pos.size(); i += 3) {
                    float p[3], d[3];
                    grenadedraw::Transform(held.on, &s.m[t].pos[i], p), Sub(p, fist, d);
                    if (Length(d) < best)
                        best = Length(d), std::memcpy(middle, p, sizeof(middle));
                }
                grenadelook::Scene scene;
                SceneOf(h, held.fingers, s.m[t], held.on, nullptr, grenaderows::kRingRest, scene);
                const std::string name = folder + "\\game_" + kThing[t] + "_" + (side ? "right" : "left") + "_" + (skin ? "dima" : "marines"), what = h.name + ", the " + kThing[t];
                saved += Sheet(side, scene, middle, size, name + "_sheet.bmp", what) ? 1 : 0;
            }
    std::printf("%d pictures saved into %s\n", saved, folder.c_str());
    return saved ? 0 : 1;
}

int SayOwn(const OwnSet& s, bool own) {
    int bad = 0;
    for (int t = 0; t < kThings; ++t)
        for (int side = 1; side >= 0; --side)
            for (int skin = 0; skin < 2; ++skin) {
                Judged j;
                const Held h = own ? OwnRow(t, side, skin) : s.game[t][side];
                JudgeBones(s.m[t], s.hands[side][skin], h.on, h.fingers, 0.0007f, j);
                std::printf("%s\n", kThing[t]);
                SayJudged(s.hands[side][skin], j);  // (its word wants a grip's four fingers and the thumb: these lie as the game has them, so only the depth counts here)
                bad += j.Deepest() <= 1.5f ? 0 : 1;
            }
    return bad;
}

}  // namespace

#ifndef CHARGEFIT_NO_MAIN  // (tools/chargetest.cpp measures the rows with the same)
int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string build = BuildFolder(argv[0]), mesh, mode, word, folder = ".";
    int tries = 6, size = 700;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "in" && more)
            build = argv[++i];
        else if (a == "mesh" && more)
            mesh = argv[++i];
        else if (a == "threads" && more)
            g_threads = std::max(1, std::atoi(argv[++i]));
        else if (a == "--check")
            mode = a;
        else if (a == "--fit" && more) {
            mode = a, word = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                tries = std::atoi(argv[++i]);
        } else if (a == "--own" && more) {
            mode = a, word = argv[++i];
        } else if (a == "--ease" && i + 2 < argc) {
            mode = a, word = argv[++i], folder = argv[++i];
        } else if (a == "--checkown") {
            mode = a;
        } else if ((a == "--look" || a == "--lookown") && more) {
            mode = a, folder = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                size = std::clamp(std::atoi(argv[++i]), 200, 2400);
        } else {
            std::printf("not a word of chargefit's: %s\n", a.c_str());
            return 1;
        }
    }
    if (mesh.empty())
        mesh = build + "\\charges\\claymore";
    if (mode == "--fit" && word != "right" && word != "left") {
        std::printf("--fit right or left\n");
        return 1;
    }
    if (mode == "--checkown" || mode == "--lookown") {
        static OwnSet own;
        if (!LoadThings(build, own)) {
            std::printf("a mesh not read\n");
            return 1;
        }
        return mode == "--checkown" ? SayOwn(own, true) : LookOwn(own, folder, size);
    }
    if (mode == "--own" || mode == "--ease") {
        static OwnSet own;
        if (!LoadOwn(build, word, own)) {
            std::printf("the game's own holds, or a mesh, not read\n");
            return 1;
        }
        return mode == "--own" ? SayOwn(own, false) : EaseOwn(own, folder);
    }
    Claymore c;
    if (!LoadAll(build, mesh, c))
        return 1;
    return mode == "--fit" ? FitClaymore(c, word == "right" ? 1 : 0, tries) : mode == "--look" ? LookAll(c, folder, size) : CheckAll(c);
}
#endif
