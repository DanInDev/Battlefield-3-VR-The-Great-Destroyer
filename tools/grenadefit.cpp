// The M67 fitted into the hand that holds it, and its pulled ring onto the other hand's index: the numbers of src\grenaderows.h
// (docs/research/grenade-hand.md). Offline, never the game: it reads the M67's mesh and the record of the game's own hold (build\m67), the Marines'
// gloves (build\mesh_13755_15051_*) and Dima's hands (build\gamemesh\arms1p_rus_mesh), as grenadefit.h says.
//
//   grenadefit                          the rows as they're shipped, measured exactly: every hand, every part (0: nothing deeper than 1.5 mm, every
//                                       finger touching; else how many are not)
//   grenadefit --game                   the game's own hold in the record: its steady frames, their spread, and how deep the game's own hand is in it
//   grenadefit --fit right|left|upright [tries]   a hold fitted anew from the game's own, for both meshes, its rows printed
//   grenadefit --ring                   the pulled ring on the pin hand's index, its rows printed
//   grenadefit --wrist                  the rows with the wrist bent every way its range lets it: how near the glove's cuff comes (0: as without a word)
//   grenadefit --letgo                  the hand opening as the M67 leaves it, frame by frame, by the way it goes: a drop with the hand any way round, a throw
//                                       (how many ways not clean, and hands with a finger in another)
//   grenadefit --look <folder> [size]   the pictures: each hand from the player's own eye and six sides, the pin in, half out and out; letting it go; the pin hand
// Anywhere: "in <folder>" another build folder, "threads N" (4).
//
// A hold's fit: the M67 starts where the game's own right hand has it (grenaderows.h kGameHold), for the left hand turned over as a left-handed thrower holds
// one ("left": the spoon under the hand, the ring towards the free hand) or that hand's mirror image ("upright"). Then the seat (three moves, three
// turns, shared by both meshes of that side) and each mesh's own 22 joints are moved together, Levenberg-Marquardt on: any point of the hand's skin in
// the M67 or of the M67's in the hand (past 0.7 mm, dear), each finger's last two parts off it, the palm nearer than 2 mm or further than 6, a finger in
// another, and how far each joint is from a hand round a ball that size. Begun again from a little off the best so many times (tries), then once more
// with points half as far apart.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <random>
#include <string>
#include <vector>

#include "../src/armik.h"
#include "../src/grenaderows.h"
#include "grenadefit.h"
#include "grenadelook.h"

using namespace grenadefit;

namespace {

double Now() { return std::chrono::duration<double>(std::chrono::steady_clock::now().time_since_epoch()).count(); }

struct Set {
    std::string dir;
    M67 m;
    std::vector<HoldFrame> record;
    Hand hands[2][2];  // [0 a left, 1 a right][grenaderows::kMarines, kDima]
    Hand forearms[2][2];  // ... and the forearm past each one's cuff (--letgo's; none without its dump)
};
bool Load(const std::string& dir, Set& s) {
    s.dir = dir;
    bool ok = LoadM67(dir + "\\m67", s.m);
    if (!ok)
        std::printf("the M67's mesh not read (%s\\m67\\mesh_7065_0_*)\n", dir.c_str());
    if (!LoadRecord(dir + "\\m67\\record.txt", s.record))
        std::printf("the game's own hold not read (%s\\m67\\record.txt)\n", dir.c_str());
    for (int side = 0; side < 2; ++side) {
        const bool marine = LoadMarine(dir, side, s.hands[side][grenaderows::kMarines]);
        const bool dima = LoadDima(dir + "\\gamemesh\\arms1p_rus_mesh", side, s.hands[side][grenaderows::kDima]);
        if (!marine || !dima)
            std::printf("a hand not read: %s %d, %s %d\n", s.hands[side][0].name.c_str(), marine, s.hands[side][1].name.c_str(), dima);
        ok = ok && marine && dima;
        LoadForearm(dir, side, false, s.forearms[side][grenaderows::kMarines]);
        LoadForearm(dir + "\\gamemesh\\arms1p_rus_mesh", side, true, s.forearms[side][grenaderows::kDima]);
    }
    return ok;
}

// ---------------------------------------------------------------- what's said

void SayRow(const char* name, const float* m) {
    std::printf("%s{%.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff, %.6ff},\n", name, m[0], m[1], m[2], m[3], m[4], m[5], m[6], m[7], m[8], m[9], m[10], m[11]);
}
void SayPose(const char* name, const handpose::JointPose& p) {
    std::printf("%s{{", name);
    for (int f = 0; f < 4; ++f)
        std::printf("{%.1ff, %.1ff, %.1ff}%s", p.finger[f][0], p.finger[f][1], p.finger[f][2], f < 3 ? ", " : "}, ");
    std::printf("{%.1ff, %.1ff, %.1ff, %.1ff}, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff, %.1ff},\n", p.fingerApart[0], p.fingerApart[1], p.fingerApart[2], p.fingerApart[3], p.thumbSpread, p.thumbOut, p.thumbRoll, p.thumbBase,
                p.thumbKnuckle, p.thumbLast);
}
// Each part's nearest (mm, + off it, - in it: its deepest), and those deeper than 1 mm either way, where.
void SayMeasured(const Measured& m) {
    std::printf("    cuff %5.2f | palm %5.2f |", m.gap[kCuff], m.gap[0]);
    for (int f = 0; f < 5; ++f)
        std::printf(" %s %5.2f %5.2f %5.2f |", kFingerName[f], m.gap[SetOf(f, 1)], m.gap[SetOf(f, 2)], m.gap[SetOf(f, 3)]);
    std::printf("\n    deeper than 1 mm:");
    int n = 0;
    for (int s = 0; s < kSets; ++s)
        if (s != kCuff && m.Most(s) > 1.0f) {
            const Deep& d = m.body[s].mm > m.skin[s].mm ? m.body[s] : m.skin[s];
            std::printf("%s %s %.2f (in the %s, %s)", n++ ? "," : "", kSetName[s], d.mm, kPieceName[d.piece >= 0 ? d.piece : 0], m.body[s].mm > m.skin[s].mm ? "its edge in the skin" : "the skin in it");
        }
    std::printf("%s\n", n ? "" : " nothing");
}
bool SayHold(const Hand& h, const HoldCheck& c) {
    const bool ok = c.Most() <= 1.5f && c.Farthest() <= 0.3f;
    char fingers[96] = "no finger in another";
    if (c.fingers > 0.0f)
        std::snprintf(fingers, sizeof(fingers), "a finger %.2f mm in another (%s, %s)", c.fingers, kFingerName[c.which[0]], kFingerName[c.which[1]]);
    std::printf("  %s: deepest %.2f mm; the fingers' last two parts and the thumb's none further than %.2f mm off it; the ring %.1f mm from the nearest part; the pin and ring on their way out %.2f mm deep at most; %s: %s\n",
                h.name.c_str(), c.body.Most(), c.Farthest(), [&] {
                    float closest = 1e9f;
                    for (int s = 0; s < kSets; ++s)
                        if (s != kCuff)
                            closest = std::min(closest, c.ring.gap[s]);
                    return closest;
                }(),
                c.slid, fingers, ok ? "clean" : "NOT CLEAN");
    SayMeasured(c.body);
    return ok;
}

// ---------------------------------------------------------------- pictures

// A hand's own axes in its own bind space: along its fingers, towards its thumb, out of its palm.
void Axes(int side, float* along, float* thumb, float* palm) {
    for (int k = 0; k < 3; ++k)
        along[k] = meshdump::kAlong[k], thumb[k] = -meshdump::kAcross[k], palm[k] = meshdump::kPalm[k];
    if (side == 1)
        along[0] = -along[0], thumb[0] = -thumb[0], palm[0] = -palm[0];
    Unit(along), Unit(thumb), Unit(palm);
}
// A hand posed (its table in the left's layout), the M67's body at body, its pin and ring at pulled (its mesh space moved; null: not drawn), all in the
// hand's own bind space.
void SceneOf(const Hand& h, const float (*bones)[12], const M67& m, const float* body, const float* pulled, const float* ringRest, grenadelook::Scene& s) {
    std::vector<float> at(h.v.size() * 3), sum(h.v.size() * 3, 0.0f);
    for (size_t i = 0; i < h.v.size(); ++i) {
        PoseVertex(h.v[i], bones, &at[i * 3]);
        if (h.side)
            at[i * 3] = -at[i * 3];
    }
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        float e1[3], e2[3], x[3];
        const float* a = &at[static_cast<size_t>(h.tris[t]) * 3];
        Sub(&at[static_cast<size_t>(h.tris[t + 1]) * 3], a, e1), Sub(&at[static_cast<size_t>(h.tris[t + 2]) * 3], a, e2), Cross(e1, e2, x);
        for (size_t c = 0; c < 3; ++c)
            for (size_t k = 0; k < 3; ++k)
                sum[static_cast<size_t>(h.weld[static_cast<size_t>(h.tris[t + c])]) * 3 + k] += h.side ? -x[k] : x[k];
    }
    for (size_t t = 0; t < h.tris.size(); t += 3) {
        const float* p[3];
        float n[3][3];
        for (size_t c = 0; c < 3; ++c) {
            const size_t v = static_cast<size_t>(h.tris[t + c]);
            p[c] = &at[v * 3];
            std::memcpy(n[c], &sum[static_cast<size_t>(h.weld[v]) * 3], 12), Unit(n[c]);
        }
        static const uint8_t kGlove[2][3] = {{150, 128, 96}, {74, 78, 72}}, kSkin[3] = {206, 160, 132};
        const bool dima = h.name[0] == 'D', bare = h.bareSkin[static_cast<size_t>(h.tris[t])] != 0;
        s.Add(p[0], p[1], p[2], n[0], n[1], n[2], bare ? kSkin : kGlove[dima ? 1 : 0], 0.05f);
    }
    static const uint8_t kM67[kPieces][3] = {{88, 104, 62}, {120, 126, 104}, {150, 146, 128}, {190, 190, 186}, {205, 204, 196}};
    static const float kShine[kPieces] = {0.12f, 0.25f, 0.3f, 0.5f, 0.5f};
    float ring[12];
    if (pulled)
        grenadedraw::Compose(pulled, ringRest, ring);
    for (size_t t = 0; t < m.tris.size(); t += 3) {
        const int piece = m.piece[t / 3];
        const float* on = piece == kRing ? (pulled ? ring : nullptr) : piece == kPin ? pulled : body;
        if (!on)
            continue;
        float p[3][3], n[3][3];
        for (size_t c = 0; c < 3; ++c) {
            const size_t v = static_cast<size_t>(m.tris[t + c]);
            grenadedraw::Transform(on, &m.pos[v * 3], p[c]), grenadedraw::Turn(on, &m.normal[v * 3], n[c]);
        }
        s.Add(p[0], p[1], p[2], n[0], n[1], n[2], kM67[piece], kShine[piece]);
    }
}
// Where the player's own eye is (the hand held up in front of him, the fingers ahead and up, the palm towards the middle), and with the palm turned up.
void EyeOf(int side, const float* middle, bool palmUp, float* eye, float* at, float* up) {
    float f[3], t[3], n[3];
    Axes(side, f, t, n);
    const float from[2][3] = {{-0.30f, 0.26f, 0.14f}, {-0.16f, 0.16f, 0.34f}}, above[2][3] = {{0.45f, 1.0f, 0.0f}, {1.0f, 0.3f, 0.0f}};
    const float* e = from[palmUp ? 1 : 0];
    const float* a = above[palmUp ? 1 : 0];
    for (int k = 0; k < 3; ++k) {
        at[k] = middle[k] - 0.01f * f[k];
        eye[k] = at[k] + e[0] * f[k] + e[1] * t[k] + e[2] * n[k];
        up[k] = a[0] * f[k] + a[1] * t[k] + a[2] * n[k];
    }
}
// One sheet: the player's own eye, his eye with the palm turned up, and six sides; size a tile.
bool Sheet(int side, const grenadelook::Scene& s, const float* middle, int size, const std::string& path, const std::string& what) {
    float f[3], t[3], n[3], at[3], eye[3], up[3];
    Axes(side, f, t, n);
    grenadelook::Picture sheet(size * 4, size * 2);
    auto put = [&](grenadelook::Picture p, int i) { sheet.Blit(p, (i % 4) * size, (i / 4) * size); };
    EyeOf(side, middle, false, eye, at, up);
    put(grenadelook::Draw(s, grenadelook::Look(eye, at, up, 0.20f), size, "the player's eye, " + what), 0);
    EyeOf(side, middle, true, eye, at, up);
    put(grenadelook::Draw(s, grenadelook::Look(eye, at, up, 0.20f), size, "his eye, the palm turned up"), 1);
    constexpr float kSpan = 0.17f;
    float back[3], wrist[3], little[3];
    for (int k = 0; k < 3; ++k)
        back[k] = -n[k], wrist[k] = -f[k], little[k] = -t[k];
    put(grenadelook::Draw(s, grenadelook::Flat(at, back, t, kSpan), size, "from the back of the hand"), 2);
    put(grenadelook::Draw(s, grenadelook::Flat(at, n, t, kSpan), size, "from the palm's side"), 3);
    put(grenadelook::Draw(s, grenadelook::Flat(at, t, f, kSpan), size, "from the thumb's side"), 4);
    put(grenadelook::Draw(s, grenadelook::Flat(at, little, f, kSpan), size, "from the little finger's side"), 5);
    put(grenadelook::Draw(s, grenadelook::Flat(at, f, t, kSpan), size, "from the fingertips"), 6);
    put(grenadelook::Draw(s, grenadelook::Flat(at, wrist, t, kSpan), size, "from the wrist"), 7);
    return sheet.Save(path);
}
// The pin and ring's own place, out by slide of the pin's length (the M67's mesh space moved).
void Slid(const float* body, float slide, float* out) {
    float t[12];
    grenadedraw::Identity(t);
    for (int i = 0; i < 3; ++i)
        t[i * 4 + 3] = grenaderows::kMesh.pinAxis[i] * grenaderows::kMesh.pinLength * slide;
    grenadedraw::Compose(body, t, out);
}

// ---------------------------------------------------------------- the solver

struct Grid {  // signed distances to a surface (m; - inside), read between its cells
    float lo[3] = {}, cell = 0.0005f;
    int n[3] = {};
    std::vector<float> v;
    size_t Index(int x, int y, int z) const { return (static_cast<size_t>(z) * static_cast<size_t>(n[1]) + static_cast<size_t>(y)) * static_cast<size_t>(n[0]) + static_cast<size_t>(x); }
    void Build(const Surface& all, const Surface& bare, float margin, float c) {
        cell = c;
        for (int k = 0; k < 3; ++k) {
            lo[k] = all.nodes[0].lo[k] - margin;
            n[k] = static_cast<int>(std::ceil((all.nodes[0].hi[k] + margin - lo[k]) / c)) + 1;
        }
        v.assign(static_cast<size_t>(n[0]) * static_cast<size_t>(n[1]) * static_cast<size_t>(n[2]), 1.0f);
        ParallelFor(static_cast<size_t>(n[1]) * static_cast<size_t>(n[2]), [&](size_t row) {
            const int y = static_cast<int>(row % static_cast<size_t>(n[1])), z = static_cast<int>(row / static_cast<size_t>(n[1]));
            for (int x = 0; x < n[0]; ++x) {
                const float p[3] = {lo[0] + static_cast<float>(x) * cell, lo[1] + static_cast<float>(y) * cell, lo[2] + static_cast<float>(z) * cell};
                const float d = bare.Nearest(p, 0.2f);
                v[Index(x, y, z)] = all.In(p) ? -d : d;
            }
        });
    }
    bool Holds(const float* p) const {
        for (int k = 0; k < 3; ++k)
            if (p[k] < lo[k] || p[k] > lo[k] + static_cast<float>(n[k] - 1) * cell)
                return false;
        return true;
    }
    float At(const float* p) const {
        float f[3], off = 0.0f;
        int i[3];
        for (int k = 0; k < 3; ++k) {
            f[k] = (p[k] - lo[k]) / cell;
            const float most = static_cast<float>(n[k] - 1);
            if (f[k] < 0.0f)
                off += f[k] * f[k], f[k] = 0.0f;
            else if (f[k] > most)
                off += (f[k] - most) * (f[k] - most), f[k] = most;
            i[k] = std::min(static_cast<int>(f[k]), n[k] - 2);
            f[k] -= static_cast<float>(i[k]);
        }
        const float* a = &v[Index(i[0], i[1], i[2])];
        const size_t sy = static_cast<size_t>(n[0]), sz = sy * static_cast<size_t>(n[1]);
        auto mix = [](float p0, float p1, float t) { return p0 + (p1 - p0) * t; };
        const float c0 = mix(mix(a[0], a[1], f[0]), mix(a[sy], a[sy + 1], f[0]), f[1]), c1 = mix(mix(a[sz], a[sz + 1], f[0]), mix(a[sz + sy], a[sz + sy + 1], f[0]), f[1]);
        const float c = mix(c0, c1, f[2]);
        return off > 0.0f ? c + std::sqrt(off) * cell : c;
    }
};

// A hand as the fit takes it: points over its skin, and each finger part and the palm as a solid of its own, unposed (its bone's move carries it).
struct Model {
    const Hand* h = nullptr;
    struct Sample {
        int v[3];
        float w[3];
        int set;
    };
    std::vector<Sample> samples;
    Grid part[5][4], palm;
    int boneOf[5][4] = {};

    static void Solid(const Hand& hand, const std::vector<int>& tris, Grid& out) {
        Hand piece;
        piece.v = hand.v, piece.tris = tris;
        detail::Finish(piece);
        float id[handpose::kBones][12], same[12];
        for (auto& m : id)
            grenadedraw::Identity(m);
        grenadedraw::Identity(same);
        Posed posed;
        PoseHand(piece, id, same, posed);
        out.Build(posed.all, posed.bare, 0.004f, 0.001f);
    }
    // The points no further apart than step, each place once (to half of it).
    void Points(float step) {
        samples.clear();
        std::map<std::array<int, 4>, int> had;
        const Hand& hand = *h;
        for (size_t t = 0; t < hand.tris.size(); t += 3) {
            const int set = hand.triSet[t / 3];
            if (set == kCuff)
                continue;
            const int v[3] = {hand.weld[static_cast<size_t>(hand.tris[t])], hand.weld[static_cast<size_t>(hand.tris[t + 1])], hand.weld[static_cast<size_t>(hand.tris[t + 2])]};
            float longest = 0.0f;
            for (int k = 0; k < 3; ++k) {
                float e[3];
                Sub(hand.v[static_cast<size_t>(v[(k + 1) % 3])].pos, hand.v[static_cast<size_t>(v[k])].pos, e);
                longest = std::max(longest, Length(e));
            }
            const int steps = std::clamp(static_cast<int>(std::ceil(longest / step)), 1, 16);
            for (int i = 0; i <= steps; ++i)
                for (int j = 0; i + j <= steps; ++j) {
                    const float n = static_cast<float>(steps), q[3] = {1.0f - static_cast<float>(i + j) / n, static_cast<float>(i) / n, static_cast<float>(j) / n};
                    std::array<int, 4> key{};
                    for (size_t k = 0; k < 3; ++k)
                        key[k] = static_cast<int>(std::lround((q[0] * hand.v[static_cast<size_t>(v[0])].pos[k] + q[1] * hand.v[static_cast<size_t>(v[1])].pos[k] + q[2] * hand.v[static_cast<size_t>(v[2])].pos[k]) * (4.0f / step)));
                    key[3] = set;
                    if (had.insert({key, 1}).second)
                        samples.push_back({{v[0], v[1], v[2]}, {q[0], q[1], q[2]}, set});
                }
        }
    }
    void Make(const Hand& hand, float step) {
        h = &hand;
        std::vector<int> of[kSets];
        for (size_t t = 0; t < hand.tris.size(); t += 3)
            if (hand.triSet[t / 3] != kCuff) {
                std::vector<int>& to = of[hand.triSet[t / 3]];
                to.insert(to.end(), {hand.tris[t], hand.tris[t + 1], hand.tris[t + 2]});
            }
        Points(step);
        for (int b = 0; b < handpose::kBones; ++b)
            if (handpose::FingerOf(b) >= 0)
                boneOf[handpose::FingerOf(b)][handpose::DepthOf(b)] = b;
        std::vector<int> flat = of[0];
        for (int f = 0; f < 5; ++f) {
            flat.insert(flat.end(), of[SetOf(f, 0)].begin(), of[SetOf(f, 0)].end());
            for (int s = 1; s < 4; ++s)
                Solid(hand, of[SetOf(f, s)], part[f][s]);
        }
        Solid(hand, flat, palm);
    }
};

constexpr int kSeat = 6, kJoints = 22;  // the seat: mm along the hand's fingers, towards its thumb, out of its palm, then degrees about the same three;
                                        // a hand's joints: the fingers' three each, their four turns, the thumb's six
using Params = std::vector<double>;     // the seat, then each hand's joints

handpose::JointPose PoseOf(const double* x) {
    handpose::JointPose p;
    for (int f = 0; f < 4; ++f) {
        for (int j = 0; j < 3; ++j)
            p.finger[f][j] = static_cast<float>(x[f * 3 + j]);
        p.fingerApart[f] = static_cast<float>(x[12 + f]);
    }
    p.thumbSpread = static_cast<float>(x[16]), p.thumbOut = static_cast<float>(x[17]), p.thumbRoll = static_cast<float>(x[18]);
    p.thumbBase = static_cast<float>(x[19]), p.thumbKnuckle = static_cast<float>(x[20]), p.thumbLast = static_cast<float>(x[21]);
    return p;
}

// What each thing costs (squared, summed).
constexpr double kAllow = 0.0007;                        // m: how deep a point may be for nothing
constexpr double kIn = 6.0;                              // a millimetre past it, each point
constexpr double kTouch[4] = {0, 0.6, 5, 5};             // a millimetre a finger's part hangs off it
constexpr double kThumbTouch[4] = {0, 0, 3, 5};          // ... the thumb's
constexpr double kTouchDepth = 0.0004;                   // m: how deep a touching part is to be at its deepest
double kPalmLeast = 0.002, kPalmMost = 0.006;            // m: the palm's nearest between these (tools/laddergripfit.cpp sets its own)
double kPulls[5] = {1, 1, 1, 1, 1};                      // a finger's share of the above, thumb to little (tools/toyfit.cpp: two of them have it by its stand)
constexpr double kPalm = 2.0;                            // a millimetre past them
double kApart = 2.0, kPairAllow = 0.0003;                // a millimetre a finger is in another past it (m), each point
double kSeatUnit[kSeat] = {4, 4, 15, 6, 6, 6};            // mm, degrees as dear as one unit (out of the palm the cheapest: the game's own hand has the body in it)
constexpr double kTendon = 10.0, kAlike = 18.0;          // degrees: the last joint off its share of the middle one's; neighbours bent unlike each other
// A hand round a ball of 34 mm with fingers 8 mm thick: 44 degrees at the middle joint, 31 at the last (its links' lengths on that circle). Where the fit
// starts, how far from there costs one unit, and what no joint goes past.
double kStart[kJoints] = {40, 44, 31, 42, 44, 31, 42, 44, 31, 42, 44, 31, 8, 1, -5, -12, 0, 35, 15, 10, 18, 22};
constexpr double kUnit[kJoints] = {12, 8, 8, 12, 8, 8, 12, 8, 8, 12, 8, 8, 5, 4, 4, 5, 15, 15, 12, 12, 8, 8};
constexpr double kLeast[kJoints] = {0, 5, 0, 0, 5, 0, 0, 5, 0, 0, 5, 0, -5, -8, -14, -22, -30, -10, -30, -20, -5, -5};
constexpr double kMost[kJoints] = {85, 100, 65, 85, 100, 65, 85, 100, 65, 85, 100, 65, 18, 10, 8, 8, 50, 75, 70, 45, 55, 65};

struct Fit {
    std::vector<const Model*> models;  // one side's
    const Grid* m67 = nullptr;
    const Grid* ring = nullptr;
    std::vector<std::array<float, 3>> points;  // over the M67's bare skin
    float base[12] = {};                       // the M67 in a hand of the left's layout before the seat's moves
    float centre[3] = {};

    size_t Size() const { return kSeat + kJoints * models.size(); }
    // The M67 in the hand with the seat's moves: about its body's middle, along the hand's own axes.
    void Seat(const Params& x, float* out) const {
        const float a[3][3] = {{meshdump::kAlong[0], meshdump::kAlong[1], meshdump::kAlong[2]}, {-meshdump::kAcross[0], -meshdump::kAcross[1], -meshdump::kAcross[2]}, {meshdump::kPalm[0], meshdump::kPalm[1], meshdump::kPalm[2]}};
        float c[3], turn[12], w3[3] = {}, t[3] = {}, rc[3];
        grenadedraw::Transform(base, centre, c);
        for (size_t i = 0; i < 3; ++i)
            for (int k = 0; k < 3; ++k)
                t[k] += static_cast<float>(x[i] * 0.001) * a[i][k], w3[k] += static_cast<float>(x[3 + i] * 3.14159265358979 / 180.0) * a[i][k];
        grenadedraw::SpinTurn(w3, 1.0f, turn);
        grenadedraw::Turn(turn, c, rc);
        for (int k = 0; k < 3; ++k)
            turn[k * 4 + 3] = c[k] - rc[k] + t[k];
        grenadedraw::Compose(turn, base, out);
    }
    // One hand's: its skin in the M67, the M67's in it, its parts off it, its fingers in each other, its joints off a natural hand's.
    void HandResiduals(const Params& x, size_t which, std::vector<float>& r) const {
        const Model& model = *models[which];
        const double* joints = &x[kSeat + kJoints * which];
        float bones[handpose::kBones][12], back[handpose::kBones][12], on[12], place[12];
        handpose::PoseJoints(PoseOf(joints), 1.0f, bones, 1.0f);
        for (int b = 0; b < handpose::kBones; ++b)
            grenadedraw::Invert(bones[b], back[b]);
        Seat(x, on);
        grenadedraw::Invert(on, place);
        std::vector<float> at(model.h->v.size() * 3);
        for (size_t i = 0; i < model.h->v.size(); ++i)
            PoseVertex(model.h->v[i], bones, &at[i * 3]);
        double nearest[kSets], soft[kSets] = {}, count[kSets] = {};
        for (double& n : nearest)
            n = 0.1;
        std::vector<std::pair<int, double>> all;
        all.reserve(model.samples.size());
        for (const Model::Sample& s : model.samples) {
            float p[3], q[3];
            for (size_t k = 0; k < 3; ++k)
                p[k] = s.w[0] * at[static_cast<size_t>(s.v[0]) * 3 + k] + s.w[1] * at[static_cast<size_t>(s.v[1]) * 3 + k] + s.w[2] * at[static_cast<size_t>(s.v[2]) * 3 + k];
            grenadedraw::Transform(place, p, q);
            double d = m67->At(q);
            nearest[s.set] = std::min(nearest[s.set], d);
            all.push_back({s.set, d});
            d = std::min(d, static_cast<double>(ring->At(q)));
            r.push_back(static_cast<float>(kIn * std::max(0.0, -d - kAllow) * 1000.0));
            const int f = (s.set - 1) / 4, part = s.set == 0 ? 0 : (s.set - 1) % 4;
            if (part == 0)
                continue;
            double deep = 0.0;
            for (int g = 0; g < 5; ++g) {
                if (g == f || (f > 0 && g > 0 && std::abs(f - g) != 1))
                    continue;
                for (int e = 1; e < 4; ++e) {
                    if (part == 1 && e == 1 && f > 0 && g > 0)
                        continue;  // (side by side at their knuckles, as the mesh has them)
                    float local[3];
                    grenadedraw::Transform(back[model.boneOf[g][e]], p, local);
                    if (model.part[g][e].Holds(local))
                        deep = std::max(deep, -static_cast<double>(model.part[g][e].At(local)) - kPairAllow);
                }
            }
            r.push_back(static_cast<float>(kApart * deep * 1000.0));
        }
        // The M67's skin in the hand's parts: what a thin edge (the spoon's) does that no point of the hand's skin shows.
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
                const double off = nearest[SetOf(f, s)] + (s == 1 ? 0.0 : kTouchDepth);
                r.push_back(static_cast<float>(kPulls[f] * (f == 0 ? kThumbTouch[s] : kTouch[s]) * std::max(0.0, off) * 1000.0));
            }
        r.push_back(static_cast<float>(kPalm * (std::max(0.0, kPalmLeast - nearest[0]) + std::max(0.0, nearest[0] - kPalmMost)) * 1000.0));
        for (size_t i = 0; i < kJoints; ++i) {
            r.push_back(static_cast<float>((joints[i] - kStart[i]) / kUnit[i]));
            r.push_back(static_cast<float>(std::max(0.0, kLeast[i] - joints[i]) + std::max(0.0, joints[i] - kMost[i])));
        }
        for (size_t f = 0; f < 4; ++f)
            r.push_back(static_cast<float>((joints[f * 3 + 2] - 0.7 * joints[f * 3 + 1]) / kTendon));
        for (size_t f = 0; f < 3; ++f)
            for (size_t j = 0; j < 3; ++j)
                r.push_back(static_cast<float>((joints[f * 3 + j] - joints[f * 3 + 3 + j]) / kAlike));
    }
    double Cost(const Params& x) const {
        double s = 0.0;
        std::vector<float> r;
        for (size_t i = 0; i < models.size(); ++i)
            HandResiduals(x, i, r);
        for (float v : r)
            s += static_cast<double>(v) * v;
        for (size_t i = 0; i < kSeat; ++i)
            s += x[i] * x[i] / (kSeatUnit[i] * kSeatUnit[i]);
        return s;
    }
    // Levenberg-Marquardt, the differences taken about x. The cost where it ends.
    double Solve(Params& x, int steps) const {
        const size_t n = Size();
        double cost = Cost(x), damp = 1e-2;
        for (int step = 0; step < steps; ++step) {
            std::vector<double> A(n * n, 0.0), g(n, 0.0);
            for (size_t h = 0; h < models.size(); ++h) {
                std::vector<float> r;
                HandResiduals(x, h, r);
                std::vector<size_t> of;
                for (size_t i = 0; i < kSeat; ++i)
                    of.push_back(i);
                for (size_t i = 0; i < kJoints; ++i)
                    of.push_back(kSeat + kJoints * h + i);
                std::vector<std::vector<float>> col(of.size());
                std::atomic<size_t> next{0};
                std::vector<std::thread> pool;
                for (int t = 0; t < std::max(1, g_threads); ++t)
                    pool.emplace_back([&]() {
                        for (size_t c; (c = next.fetch_add(1)) < of.size();) {
                            const double e = of[c] < 3 ? 0.04 : 0.12;
                            Params a = x, b = x;
                            a[of[c]] += e, b[of[c]] -= e;
                            std::vector<float> ra, rb;
                            HandResiduals(a, h, ra), HandResiduals(b, h, rb);
                            for (size_t k = 0; k < ra.size(); ++k)
                                ra[k] = static_cast<float>((static_cast<double>(ra[k]) - rb[k]) / (2 * e));
                            col[c].swap(ra);
                        }
                    });
                for (auto& t : pool)
                    t.join();
                for (size_t a = 0; a < of.size(); ++a) {
                    for (size_t k = 0; k < r.size(); ++k)
                        g[of[a]] += static_cast<double>(col[a][k]) * r[k];
                    for (size_t b = a; b < of.size(); ++b) {
                        double s = 0.0;
                        for (size_t k = 0; k < r.size(); ++k)
                            s += static_cast<double>(col[a][k]) * col[b][k];
                        A[of[a] * n + of[b]] += s;
                        if (a != b)
                            A[of[b] * n + of[a]] += s;
                    }
                }
            }
            for (size_t i = 0; i < kSeat; ++i)
                A[i * n + i] += 1.0 / (kSeatUnit[i] * kSeatUnit[i]), g[i] += x[i] / (kSeatUnit[i] * kSeatUnit[i]);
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
                    d[i] = s / M[i * (n + 1) + i];
                    most = std::max(most, std::fabs(d[i]));
                }
                const double cut = most > 6.0 ? 6.0 / most : 1.0;
                Params y = x;
                for (size_t i = 0; i < n; ++i)
                    y[i] += d[i] * cut;
                const double c = Cost(y);
                if (c < cost - 1e-7) {
                    better = true, done = cost - c < 2e-5 * cost && most < 0.05;
                    x = y, cost = c, damp = std::max(1e-5, damp * 0.4);
                } else {
                    damp *= 4.0;
                }
            }
            if (!better || done)
                break;
        }
        return cost;
    }
};

// The points of the M67's bare skin no further apart than body (its body's) and thin (its other pieces'), each place once.
void M67Points(const M67& m, const Surface& ringBare, float body, float thin, std::vector<std::array<float, 3>>& out) {
    std::map<std::array<int, 3>, int> had;
    out.clear();
    for (const Surface* f : {&m.bodyBare, &ringBare})
        for (size_t t = 0; t < f->Count(); ++t) {
            const float step = f->label[t] == kBody ? body : thin;
            OverTriangle(f->Tri(t), step, [&](const float* q) {
                const float per = 2.0f / step;
                if (had.insert({{static_cast<int>(std::lround(q[0] * per)), static_cast<int>(std::lround(q[1] * per)), static_cast<int>(std::lround(q[2] * per))}, 1}).second)
                    out.push_back({q[0], q[1], q[2]});
            });
        }
}

int FitHold(const Set& s, const std::string& which, int tries) {
    GameHold g;
    if (!SteadyHold(s.record, s.m.centre, 0.5560f, 0.6190f, g)) {
        std::printf("no steady frame of the game's own hold in the record\n");
        return 1;
    }
    const int side = which == "right" ? 1 : 0;
    const double t0 = Now();
    Grid body, ringGrid;
    body.Build(s.m.body, s.m.bodyBare, 0.015f, 0.0005f);
    Surface ring, ringBare;
    RingSurface(s.m, g.ringRest, ring);
    Exposed(ring, ringBare);
    ringGrid.Build(ring, ringBare, 0.015f, 0.0005f);
    Model models[2];
    for (int k = 0; k < 2; ++k)
        models[k].Make(s.hands[side][k], 0.004f);
    Fit fit;
    fit.models = {&models[0], &models[1]};
    fit.m67 = &body, fit.ring = &ringGrid;
    std::memcpy(fit.centre, s.m.centre, 12);
    InLayout(1, g.hold, fit.base);  // (the game's own right hand's, mirrored with it)
    if (side == 0) {
        // The left's own M67 isn't a mirrored one: the mirrored hold put back a true turn by the M67's own near-symmetry, across its equator (upside
        // down: the spoon stays under the hand, the ring towards the free hand), or across its spoon's plane (upright: the ring away from it).
        const float spoon[3] = {0, 0, 1}, equator[3] = {0, 1, 0};
        float mirror[12];
        grenadedraw::MirrorAcross(which == "left" ? equator : spoon, s.m.centre, mirror);
        grenadedraw::Compose(fit.base, mirror, fit.base);
    }
    M67Points(s.m, ringBare, 0.004f, 0.0015f, fit.points);
    Params x(fit.Size(), 0.0);
    for (size_t h = 0; h < 2; ++h)
        std::memcpy(&x[kSeat + kJoints * h], kStart, sizeof(kStart));
    x[2] = 14.0;  // (the game's own hand has the body 14 mm in it)
    std::printf("the grids and the points made in %.0f s\n", Now() - t0);
    double cost = fit.Solve(x, 80);
    std::printf("the first go: %.2f (%.0f s)\n", cost, Now() - t0);
    std::mt19937 random(67);
    std::normal_distribution<double> off(0.0, 1.0);
    for (int k = 0; k < tries; ++k) {
        Params y = x;
        const double by = k % 3 == 0 ? 1.0 : k % 3 == 1 ? 0.5 : 0.25;
        for (size_t i = 0; i < y.size(); ++i)
            y[i] += off(random) * by * (i < 3 ? 1.0 : i < 6 ? 2.0 : 5.0);
        const double c = fit.Solve(y, 40);
        if (c < cost)
            cost = c, x = y;
        std::printf("  again %d: %.2f, the best %.2f (%.0f s)\n", k + 1, c, cost, Now() - t0);
    }
    for (Model& m : models)
        m.Points(0.002f);
    M67Points(s.m, ringBare, 0.002f, 0.00075f, fit.points);
    for (int k = 0; k < 3; ++k) {
        Params y = x;
        if (k)
            for (size_t i = 0; i < y.size(); ++i)
                y[i] += off(random) * 0.15 * (i < 3 ? 1.0 : i < 6 ? 2.0 : 5.0);
        const double c = fit.Solve(y, 40);
        if (k == 0 || c < cost)
            cost = c, x = y;
        std::printf("  with points half as far apart: %.2f, the best %.2f (%.0f s)\n", c, cost, Now() - t0);
    }
    std::printf("the seat moved %.2f %.2f %.2f mm (along the fingers, to the thumb, out of the palm), turned %.2f %.2f %.2f degrees about them\n", x[0], x[1], x[2], x[3], x[4], x[5]);
    float layout[12], on[12], hold[12];
    fit.Seat(x, layout);
    InLayout(side, layout, on);
    grenadedraw::Rigid(on, hold);
    SayRow("    ", hold);
    const float axis[3] = {grenaderows::kMesh.pinAxis[0], grenaderows::kMesh.pinAxis[1], grenaderows::kMesh.pinAxis[2]};
    int bad = 0;
    for (int k = 0; k < 2; ++k) {
        handpose::JointPose pose = PoseOf(&x[kSeat + kJoints * static_cast<size_t>(k)]);
        for (auto& f : pose.finger)
            for (float& v : f)
                v = std::round(v * 10.0f) * 0.1f;
        for (float* v : {&pose.fingerApart[0], &pose.fingerApart[1], &pose.fingerApart[2], &pose.fingerApart[3], &pose.thumbSpread, &pose.thumbOut, &pose.thumbRoll, &pose.thumbBase, &pose.thumbKnuckle, &pose.thumbLast})
            *v = std::round(*v * 10.0f) * 0.1f;
        SayPose("    ", pose);
        HoldCheck c;
        CheckHold(s.m, s.hands[side][k], hold, pose, g.ringRest, axis, grenaderows::kMesh.pinLength, 0.0005f, c);
        bad += SayHold(s.hands[side][k], c) ? 0 : 1;
    }
    return bad;
}

// The pin hand's fingers for the checks: its own by the controller (grip 0 open, 1 closed round nothing; the trigger pulled), its index hooked by share 1.
void PinHand(float grip, float thumb, float bones[handpose::kBones][12]) {
    handpose::Fingers f;
    f.curl[0] = 1.0f, f.curl[1] = f.curl[2] = f.curl[3] = grip, f.thumb = thumb * (0.6f + 0.4f * grip), f.spread = 0.0f, f.slim = 1.0f;
    handpose::Pose(f, 1.0f, bones);
    float hook[handpose::kBones][12];
    handpose::PoseJoints(grenaderows::kPinHand, 1.0f, hook, 1.0f);
    for (int b = 0; b < handpose::kBones; ++b)
        if (handpose::FingerOf(b) == 1)
            std::memcpy(bones[b], hook[b], sizeof(hook[b]));
}

// The pulled ring on the index: its hole's middle so far along the last segment, the pin on the finger's back; moved and tilted there by the least that
// keeps the ring and the pin out of the skin, at each place along it; the place nearest its last joint that does.
int FitRing(const Set& s) {
    GameHold g;
    if (!SteadyHold(s.record, s.m.centre, 0.5560f, 0.6190f, g))
        return 1;
    const M67& m = s.m;
    float joints[5][4][3], middle[3], normal[3], eye[3] = {}, out[3];
    handpose::Joints(joints);
    grenadedraw::Transform(g.ringRest, m.ringMiddle, middle);
    grenadedraw::Turn(g.ringRest, m.ringNormal, normal);
    // Where the pin holds the ring: the pin's vertices within a millimetre of it, their middle.
    Surface ring, pulled, pulledBare;
    RingSurface(m, g.ringRest, ring);
    int by = 0;
    for (size_t t = 0; t < m.tris.size(); ++t)
        if (m.piece[t / 3] == kPin) {
            const float* p = &m.pos[static_cast<size_t>(m.tris[t]) * 3];
            if (ring.Nearest(p, 0.0012f) < 0.001f) {
                for (int k = 0; k < 3; ++k)
                    eye[k] += p[k];
                ++by;
            }
        }
    for (float& v : eye)
        v /= static_cast<float>(std::max(1, by));
    PulledSurface(m, g.ringRest, pulled);
    Exposed(pulled, pulledBare);
    Sub(eye, middle, out);
    const float along = Dot(out, normal);
    for (int k = 0; k < 3; ++k)
        out[k] -= along * normal[k];
    Unit(out);  // (in the ring's plane, from its middle to where the pin holds it)
    if (normal[2] > 0.0f)  // (the pin's legs, down -z, lean to the side the normal's on: that side the fingertip's)
        for (float& v : normal)
            v = -v;
    std::printf("the ring on the body: middle (%.2f %.2f %.2f) mm, normal (%.3f %.3f %.3f), the pin in it towards (%.3f %.3f %.3f), %d of the pin's corners by it\n", middle[0] * 1000, middle[1] * 1000, middle[2] * 1000, normal[0],
                normal[1], normal[2], out[0], out[1], out[2], by);
    std::vector<std::array<float, 3>> points;
    for (size_t t = 0; t < pulledBare.Count(); ++t)
        OverTriangle(pulledBare.Tri(t), 0.0007f, [&](const float* q) { points.push_back({q[0], q[1], q[2]}); });
    int bad = 0;
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = s.hands[side][skin];
            Model model;
            model.Make(h, 0.004f);
            float bones[handpose::kBones][12];
            PinHand(0.0f, 0.0f, bones);
            // The last segment's own axes in its bind space: along it, towards the palm, across.
            float d[3], u[3], w[3];
            Sub(joints[1][3], joints[1][2], d);
            Unit(d);
            const float lean = meshdump::kPalm[0] * d[0] + meshdump::kPalm[1] * d[1] + meshdump::kPalm[2] * d[2];
            for (int k = 0; k < 3; ++k)
                u[k] = meshdump::kPalm[k] - lean * d[k];
            Unit(u);
            Cross(d, u, w);
            // The pulled pin's space into the segment's: its ring's normal along the finger, the pin on the finger's back; a right hand's layout mirrored.
            auto place = [&](const double* x, float* to) {
                float n2[3], o2[3], a3[3], b3[3];
                const double tu = x[3] * 3.14159265358979 / 180.0, tw = x[4] * 3.14159265358979 / 180.0;
                for (int k = 0; k < 3; ++k)
                    n2[k] = static_cast<float>(d[k] + std::tan(tu) * u[k] + std::tan(tw) * w[k]);
                Unit(n2);
                const float k1 = -(u[0] * n2[0] + u[1] * n2[1] + u[2] * n2[2]);
                for (int k = 0; k < 3; ++k)
                    o2[k] = -u[k] - k1 * n2[k];
                Unit(o2);
                Cross(normal, out, a3), Cross(n2, o2, b3);
                if (side == 1)
                    for (float& v : b3)
                        v = -v;
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 3; ++j)
                        to[i * 4 + j] = n2[i] * normal[j] + o2[i] * out[j] + b3[i] * a3[j];
                    const float at = joints[1][2][i] + static_cast<float>(x[0] * 0.001) * d[i] + static_cast<float>(x[1] * 0.001) * u[i] + static_cast<float>(x[2] * 0.001) * w[i];
                    to[i * 4 + 3] = at - (to[i * 4] * middle[0] + to[i * 4 + 1] * middle[1] + to[i * 4 + 2] * middle[2]);
                }
            };
            float toMiddle[12], back[12];
            grenadedraw::Invert(bones[14], back);
            grenadedraw::Compose(back, bones[15], toMiddle);  // (the last segment's space into the middle one's)
            auto cost = [&](const double* x, double* deepest) {
                float to[12];
                place(x, to);
                double sum = 0.0, most = 0.0;
                for (const auto& p : points) {
                    float q[3], q2[3];
                    grenadedraw::Transform(to, p.data(), q);
                    grenadedraw::Transform(toMiddle, q, q2);
                    double deep = model.part[1][3].Holds(q) ? -static_cast<double>(model.part[1][3].At(q)) : 0.0;
                    if (model.part[1][2].Holds(q2))
                        deep = std::max(deep, -static_cast<double>(model.part[1][2].At(q2)));
                    most = std::max(most, deep);
                    const double past = std::max(0.0, deep * 1000.0 - 0.2);
                    sum += past * past;
                }
                if (deepest)
                    *deepest = most * 1000.0;
                return sum + most * most * 1e6 * 20.0 + 0.02 * (x[1] * x[1] + x[2] * x[2]) + 0.01 * (x[3] * x[3] + x[4] * x[4]);
            };
            std::printf("%s: the deepest the ring is in the index, its middle so far past the last joint:", h.name.c_str());
            double best[5] = {}, bestDeep = 1e9;
            for (double at = 12.0; at <= 30.01; at += 1.0) {
                double x[5] = {at, 5.0, 0.0, 0.0, 0.0}, step[5] = {0, 1.5, 1.5, 4.0, 4.0};
                double c = cost(x, nullptr);
                for (int go = 0; go < 40; ++go) {
                    bool moved = false;
                    for (int i = 1; i < 5; ++i)
                        for (double sign : {1.0, -1.0}) {
                            double y[5];
                            std::memcpy(y, x, sizeof(y));
                            y[i] += sign * step[i];
                            const double cy = cost(y, nullptr);
                            if (cy < c - 1e-9)
                                c = cy, std::memcpy(x, y, sizeof(y)), moved = true;
                        }
                    if (!moved)
                        for (double& v : step)
                            v *= 0.5;
                }
                double deep;
                cost(x, &deep);
                std::printf(" %.0f: %.2f", at, deep);
                if (bestDeep > 0.6 && deep < bestDeep - 0.02)
                    bestDeep = deep, std::memcpy(best, x, sizeof(best));
            }
            float to[12], layout[12], on[12];
            place(best, to);
            InLayout(side, to, layout);
            grenadedraw::Rigid(layout, on);
            std::printf("\n  %.0f mm past the last joint, moved %.2f towards the palm and %.2f across, tilted %.1f %.1f degrees; det %.4f\n", best[0], best[1], best[2], best[3], best[4], grenadedraw::Det3(layout));
            SayRow("    ", on);
            for (int k = 0; k < 4; ++k) {
                PinHand(k & 1 ? 1.0f : 0.0f, k & 2 ? 1.0f : 0.0f, bones);
                RingCheck c;
                CheckRing(m, h, on, bones, g.ringRest, 0.0005f, c);
                std::printf("  the other fingers %s, the thumb %s: %.2f mm deep at most, the index's nearest %.2f mm\n", k & 1 ? "closed" : "open", k & 2 ? "folded" : "out", c.Most(), c.Nearest());
                bad += c.Most() <= 1.5f && c.Nearest() <= 0.3f ? 0 : 1;
            }
        }
    return bad;
}

int GameOwn(const Set& s) {
    const M67& m = s.m;
    std::printf("the M67: %zu vertices, %zu triangles; its body's sphere: middle (%.2f %.2f %.2f) mm, radius %.2f mm\n", m.pos.size() / 3, m.tris.size() / 3, m.centre[0] * 1000, m.centre[1] * 1000, m.centre[2] * 1000, m.radius * 1000);
    for (int piece = 0; piece < kPieces; ++piece) {
        float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f};
        for (size_t t = 0; t < m.tris.size(); ++t)
            if (m.piece[t / 3] == piece)
                for (int k = 0; k < 3; ++k) {
                    const float v = m.pos[static_cast<size_t>(m.tris[t]) * 3 + static_cast<size_t>(k)];
                    lo[k] = std::min(lo[k], v), hi[k] = std::max(hi[k], v);
                }
        std::printf("  the %s: x %.1f to %.1f, y %.1f to %.1f, z %.1f to %.1f mm%s; in the index buffer:", kPieceName[piece], lo[0] * 1000, hi[0] * 1000, lo[1] * 1000, hi[1] * 1000, lo[2] * 1000, hi[2] * 1000,
                    piece == kRing ? " (its bone's own space)" : "");
        for (size_t t = 0; t < m.piece.size();) {
            size_t to = t;
            while (to < m.piece.size() && m.piece[to] == m.piece[t])
                ++to;
            if (m.piece[t] == piece)
                std::printf(" %zu from %zu", (to - t) * 3, t * 3);
            t = to;
        }
        std::printf("\n");
    }
    unsigned colour[2] = {}, depth[2] = {};
    const bool runs = PulledRuns(s.dir + "\\m67", m, colour, depth);
    std::printf("the cotter pin and the ring together among the indices: %u from %u in the colour draw, %u from %u in the depth pass's%s\n", colour[1], colour[0], depth[1], depth[0], runs ? "" : " (NOT one run each)");
    std::printf("the ring in its bone's space: middle (%.2f %.2f %.2f) mm, normal (%.3f %.3f %.3f), outer radius %.2f, its hole's %.2f, %.2f thick\n", m.ringMiddle[0] * 1000, m.ringMiddle[1] * 1000, m.ringMiddle[2] * 1000, m.ringNormal[0],
                m.ringNormal[1], m.ringNormal[2], m.ringOuter * 1000, m.ringHole * 1000, m.ringThick * 1000);
    const double spans[][2] = {{0.5601, 0.6189}, {0.5564, 0.6179}, {0.5560, 0.6190}, {0.7608, 0.8199}, {0.7567, 0.8102}};
    for (const auto& span : spans) {
        GameHold g;
        if (!SteadyHold(s.record, m.centre, static_cast<float>(span[0]) - 1e-4f, static_cast<float>(span[1]) + 1e-4f, g))
            continue;
        float at[3], ring[3];
        grenadedraw::Transform(g.hold, m.centre, at);
        grenadedraw::Transform(g.ringRest, m.ringMiddle, ring);
        std::printf("%.4f to %.4f s: %d frames; the M67 on the palm within %.3f mm and %.3f degrees of their mean, the ring on the body %.3f mm, the fingers %.2f mm; the body's middle on the palm (%.2f %.2f %.2f) mm, the ring's on the body "
                    "(%.2f %.2f %.2f) mm\n",
                    g.from, g.to, g.frames, g.placeSpread, g.turnSpread, g.ringSpread, g.fingerSpread, at[0] * 1000, at[1] * 1000, at[2] * 1000, ring[0] * 1000, ring[1] * 1000, ring[2] * 1000);
    }
    GameHold g;
    if (!SteadyHold(s.record, m.centre, 0.5560f, 0.6190f, g))
        return 1;
    SayRow("  its hold  ", g.hold);
    SayRow("  its ring's bone on its body's  ", g.ringRest);
    float table[handpose::kBones][12], on[12], place[12];
    handpose::RightToLeft(g.hand, table);
    InLayout(1, g.hold, on);
    grenadedraw::Invert(on, place);
    for (const Hand& h : s.hands[1]) {
        Posed posed;
        PoseHand(h, table, place, posed);
        Measured me;
        Measure(posed, m.body, m.bodyBare, 0.0005f, me);
        std::printf("the game's own hand there, %s: deepest %.2f mm\n", h.name.c_str(), me.Most());
        SayMeasured(me);
    }
    return 0;
}

const char* const kGripName[grenaderows::kGrips] = {"the right", "the left, the M67 turned over", "the left, the M67 upright"};

int CheckRows(const Set& s) {
    int bad = 0;
    for (int grip = 0; grip < grenaderows::kGrips; ++grip) {
        std::printf("%s:\n", kGripName[grip]);
        const int side = grip == grenaderows::kRight ? 1 : 0;
        for (int skin = 0; skin < 2; ++skin) {
            HoldCheck c;
            CheckHold(s.m, s.hands[side][skin], grenaderows::kHold[grip], grenaderows::kFingers[grip][skin], grenaderows::kRingRest, grenaderows::kMesh.pinAxis, grenaderows::kMesh.pinLength, 0.0005f, c);
            bad += SayHold(s.hands[side][skin], c) ? 0 : 1;
        }
    }
    std::printf("the pulled ring on the pin hand's index, hooked:\n");
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            float most = 0.0f, nearest = -1e9f;
            for (int k = 0; k < 8; ++k) {  // (as far closed beside it as the hooked hand has them with its grip let go, 0.8, 0.9 and a fist: grenaderows.h PinHandCurl)
                const float curl = grenaderows::PinHandCurl(k / 2 ? 0.7f + 0.1f * static_cast<float>(k / 2) : 0.0f, 1.0f);
                float bones[handpose::kBones][12];
                PinHand(curl, k & 1 ? 1.0f : 0.0f, bones);
                RingCheck c;
                CheckRing(s.m, s.hands[side][skin], grenaderows::kRingOnIndex[side][skin], bones, grenaderows::kRingRest, 0.0005f, c);
                most = std::max(most, c.Most()), nearest = std::max(nearest, c.Nearest());
            }
            const bool ok = most <= 1.5f && nearest <= 0.3f;
            std::printf("  %s: the ring and the pin %.2f mm deep at most, the other fingers closed beside it however the grip is squeezed; the index's nearest %.2f mm: %s\n", s.hands[side][skin].name.c_str(), most, nearest, ok ? "clean" : "NOT CLEAN");
            bad += ok ? 0 : 1;
        }
    std::printf("%s\n", bad ? "NOT every row clean" : "every row clean: nothing deeper than 1.5 mm, every finger's last two parts and the thumb's touching");
    return bad;
}

// The rows with the wrist bent: the forearm draws the glove's cuff (bones 0, 4 and 5, the right's twins of them), so it turns about the wrist's joint
// while the hand holds the M67 as before (armik.h: that joint, its axes and its range, an ellipse of 70 degrees of flexion, 65 of extension, 25 radial
// and 40 ulnar, the right's 55). Twelve ways round at the range's end and half way there: the cuff's nearest to the M67, and the hand's own skin, the
// heel's shared with the cuff.
int BendRows(const Set& s) {
    using namespace grenaderows;
    int wrong = 0;
    for (int grip = 0; grip < kGrips; ++grip)
        for (int skin = 0; skin < kSkins; ++skin) {
            const int side = grip == kRight ? 1 : 0;
            const Hand& h = s.hands[side][skin];
            const armik::Params range;
            float bones[handpose::kBones][12], on[12], place[12];
            handpose::PoseJoints(kFingers[grip][skin], 1.0f, bones, 1.0f);
            InLayout(h.side, kHold[grip], on);
            grenadedraw::Invert(on, place);
            float nearest = 1e9f, nearestAt[2] = {}, deepest = 0.0f;
            for (int k = 0; k <= 24; ++k) {
                const float a = static_cast<float>(k % 12) * 0.5235988f, share = k == 24 ? 0.0f : k < 12 ? 1.0f : 0.5f;
                const float c = std::cos(a) * share, d = std::sin(a) * share;
                const float flex = c * (c > 0.0f ? range.flex : range.ext), ulnar = d * (d > 0.0f ? (side == 1 ? 55.0f : range.ulnar) : range.radial);
                float hand[12], forearm[12];
                grenadedraw::Identity(hand);
                armik::BendWrist(hand, false, flex, ulnar, 0.0f);  // (the left's layout, as the right hand is measured in it too)
                grenadedraw::Invert(hand, forearm);
                for (const int cuff : {0, 4, 5})
                    std::memcpy(bones[cuff], forearm, sizeof(forearm));
                Posed posed;
                PoseHand(h, bones, place, posed);
                Measured m;
                Measure(posed, s.m.body, s.m.bodyBare, 0.001f, m, 0.08f);
                deepest = std::max(deepest, std::max(m.Most(), m.Most(kCuff)));
                if (m.gap[kCuff] < nearest)
                    nearest = m.gap[kCuff], nearestAt[0] = flex, nearestAt[1] = ulnar;
            }
            const bool clean = nearest > 0.0f && deepest <= kDeepest;
            wrong += !clean;
            std::printf("%s%s: whatever the wrist's bend the cuff %.1f mm off the M67 at least (flexion %.0f, ulnar %.0f degrees), nothing deeper than %.2f mm in it: %s\n",
                        h.name.c_str(), grip == kRight ? "" : grip == kLeft ? ", turned over" : ", upright", nearest, nearestAt[0], nearestAt[1], deepest, clean ? "clean" : "NOT CLEAN");
        }
    return wrong;
}

// The frames after a let-go, 72 a second, till the body is clear of the hand or the hand's own fingers are back: how deep it and the opening hand are in
// each other, by the way it goes.
int LetGoRows(const Set& s) {
    using namespace grenaderows;
    int wrong = 0;
    for (int grip = 0; grip < kGrips; ++grip)
        for (int skin = 0; skin < kSkins; ++skin) {
            const Hand& h = s.hands[grip == kRight ? 1 : 0][skin];
            std::printf("%s%s, mm deep each 1/72 s from the let-go:\n", h.name.c_str(), grip == kRight ? "" : grip == kLeft ? ", turned over" : ", upright");
            for (const Way& way : kWay) {
                std::printf("  %-33s", way.name);
                float most = 0.0f;
                for (int k = 0; k < 18; ++k) {
                    const float t = static_cast<float>(k) / 72.0f;
                    if (GoneBy(way, t) > 0.19f || (way.gains == 0.0f && way.speed == 0.0f && k > 7))
                        break;  // (past the cuff; a hand that goes on with it a tenth of a second at most)
                    int which = 0;
                    const float deep = LetGoAt(s.m, h, kHold[grip], &kFingers[grip][skin], way, t, 0.001f, which);
                    most = std::max(most, deep);
                    if (deep > 1.0f)
                        std::printf(" %.1f %s", deep, kSetName[which]);
                    else if (deep > 0.0f)
                        std::printf(" %.1f", deep);
                    else
                        std::printf(" -");
                }
                wrong += most > kDeepest;
                std::printf(": %s\n", most > kDeepest ? "NOT CLEAN" : "clean");
            }
            // Past the cuff, down the forearm (the wrist straight), till the push off the palm is let go of (grenadedraw.h OffPalm: 0.25 s).
            for (int way : {4, 12, 20}) {
                const Hand& arm = s.forearms[h.side][skin];
                if (arm.tris.empty())
                    break;
                float most = 0.0f, nearest = 40.0f;
                for (int k = 6; k <= 18; ++k) {
                    int which = 0;
                    float gap = 40.0f;
                    most = std::max(most, LetGoAt(s.m, arm, kHold[grip], nullptr, kWay[way], static_cast<float>(k) / 72.0f, 0.0015f, which, &gap));
                    nearest = std::min(nearest, gap);
                }
                wrong += most > kDeepest;
                std::printf("  on past %s, %s, the wrist straight: %.1f mm off it at the nearest, %.1f in it: %s\n", arm.name.c_str(), kWay[way].name, nearest, most,
                            most > kDeepest ? "NOT CLEAN" : "clean");
            }
            // The fingers in each other as the hand opens, and as its own come back (a thumb down on the stick, the fingers loose).
            float each[2] = {};
            int at[2][2] = {};
            for (int k = 0; k < 18; ++k) {
                float bones[handpose::kBones][12];
                int which[2] = {};
                HandLeft(kFingers[grip][skin], static_cast<float>(k) / 72.0f, bones);
                const float deep = FingersInEachOther(h, bones, 0.001f, which);
                const int back = static_cast<float>(k) / 72.0f > grenadedraw::kOpenFor ? 1 : 0;
                if (deep > each[back])
                    each[back] = deep, at[back][0] = which[0], at[back][1] = which[1];
            }
            wrong += each[0] > kDeepest;
            std::printf("  a finger in another: %.2f mm at most while it opens and is held open (%s, %s), %.2f as the hand's own come back (%s, %s)\n", each[0], each[0] > 0.0f ? kFingerName[at[0][0]] : "none",
                        each[0] > 0.0f ? kFingerName[at[0][1]] : "none", each[1], each[1] > 0.0f ? kFingerName[at[1][0]] : "none", each[1] > 0.0f ? kFingerName[at[1][1]] : "none");
        }
    return wrong;
}

int LookRows(const Set& s, const std::string& folder, int size) {
    static const char* const kFile[2] = {"marines", "dima"};
    static const char* const kGripFile[grenaderows::kGrips] = {"right", "left", "left_upright"};
    int saved = 0;
    for (int grip = 0; grip < grenaderows::kGrips; ++grip) {
        const int side = grip == grenaderows::kRight ? 1 : 0;
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = s.hands[side][skin];
            float bones[handpose::kBones][12], middle[3];
            handpose::PoseJoints(grenaderows::kFingers[grip][skin], 1.0f, bones, 1.0f);
            const float* hold = grenaderows::kHold[grip];
            grenadedraw::Transform(hold, s.m.centre, middle);
            for (int pin = 0; pin < 3; ++pin) {  // in, half out, gone
                float pulled[12];
                Slid(hold, pin == 1 ? 0.5f : 0.0f, pulled);
                grenadelook::Scene scene;
                SceneOf(h, bones, s.m, hold, pin == 2 ? nullptr : pulled, grenaderows::kRingRest, scene);
                const std::string name = std::string("m67_") + kGripFile[grip] + "_" + kFile[skin] + (pin == 0 ? "_pin_in" : pin == 1 ? "_pin_half_out" : "_pin_out");
                const std::string what = h.name + (grip == grenaderows::kLeftUpright ? ", upright" : "") + (pin == 0 ? ", the pin in" : pin == 1 ? ", the pin half out" : ", the pin out");
                if (pin != 1)
                    saved += Sheet(side, scene, middle, size, folder + "\\" + name + "_sheet.bmp", what) ? 1 : 0;
                float eye[3], at[3], up[3];
                EyeOf(side, middle, false, eye, at, up);
                saved += grenadelook::Draw(scene, grenadelook::Look(eye, at, up, 0.20f), size * 2, what + ", the player's eye").Save(folder + "\\" + name + "_eye.bmp") ? 1 : 0;
            }
        }
    }
    // The let-go, from the player's eye: the frames after it (72 a second), dropped with the palm down, with the fingers up, and thrown.
    for (int grip = 0; grip < grenaderows::kGrips - 1; ++grip)
        for (int skin = 0; skin < 2; ++skin)
            for (int how = 0; how < 3; ++how) {
                const int side = grip == grenaderows::kRight ? 1 : 0;
                const Hand& h = s.hands[side][skin];
                const Way& way = kWay[how == 0 ? 1 : how == 1 ? 4 : 7];
                constexpr int kAt[3][8] = {{0, 1, 2, 3, 5, 7, 9, 11}, {0, 2, 4, 5, 6, 8, 9, 11}, {0, 1, 2, 3, 4, 6, 13, 16}};
                static const char* const kHow[3] = {"dropped, the palm down", "dropped, the fingers up", "thrown"};
                static const char* const kHowFile[3] = {"_dropped", "_dropped_fingers_up", "_thrown"};
                grenadelook::Picture sheet(size * 4, size * 2);
                float f[3], t[3], n[3], middle[3], eye[3], at[3], up[3];
                Axes(side, f, t, n);
                grenadedraw::Transform(grenaderows::kHold[grip], s.m.centre, middle);
                EyeOf(side, middle, false, eye, at, up);
                for (int i = 0; i < 8; ++i) {
                    const float when = static_cast<float>(kAt[how][i]) / 72.0f;
                    float bones[handpose::kBones][12], body[12], gone[3];
                    HandLeft(grenaderows::kFingers[grip][skin], when, bones);
                    std::memcpy(body, grenaderows::kHold[grip], sizeof(body));
                    WayAt(way, when, gone);
                    for (int k = 0; k < 3; ++k)
                        body[k * 4 + 3] += f[k] * gone[0] + t[k] * gone[1] + n[k] * gone[2];
                    grenadelook::Scene scene;
                    SceneOf(h, bones, s.m, body, nullptr, grenaderows::kRingRest, scene);
                    char what[160];
                    std::snprintf(what, sizeof(what), "%s, %s, %d ms after", h.name.c_str(), kHow[how], static_cast<int>(std::lround(when * 1000.0f)));
                    grenadelook::Picture tile = grenadelook::Draw(scene, grenadelook::Look(eye, at, up, 0.26f), size, what);
                    sheet.Blit(tile, (i % 4) * size, (i / 4) * size);
                }
                saved += sheet.Save(folder + "\\letgo_" + kGripFile[grip] + "_" + kFile[skin] + kHowFile[how] + "_sheet.bmp") ? 1 : 0;
            }
    for (int side = 1; side >= 0; --side)
        for (int skin = 0; skin < 2; ++skin) {
            const Hand& h = s.hands[side][skin];
            float bones[handpose::kBones][12], finger[12], pulled[12], middle[3], ringAt[3];
            PinHand(grenaderows::PinHandCurl(0.0f, 1.0f), 0.0f, bones);  // (as it's drawn, its grip let go of)
            if (side == 1)
                handpose::Mirror(bones[15], finger);  // (the right's own bone 31: its twin's move mirrored)
            else
                std::memcpy(finger, bones[15], sizeof(finger));
            grenadedraw::Compose(finger, grenaderows::kRingOnIndex[side][skin], pulled);
            grenadedraw::Transform(grenaderows::kRingRest, s.m.ringMiddle, ringAt);
            grenadedraw::Transform(pulled, ringAt, middle);
            grenadelook::Scene scene;
            SceneOf(h, bones, s.m, nullptr, pulled, grenaderows::kRingRest, scene);
            saved += Sheet(side, scene, middle, size, folder + "\\ring_on_" + (side ? "right" : "left") + "_" + kFile[skin] + "_sheet.bmp", h.name + ", the ring pulled") ? 1 : 0;
        }
    std::printf("%d pictures saved into %s\n", saved, folder.c_str());
    return saved ? 0 : 1;
}

}  // namespace

int main(int argc, char** argv) {
    setvbuf(stdout, nullptr, _IONBF, 0);
    std::string dir = BuildFolder(argv[0]), mode, word, folder = ".";
    int tries = 12, size = 900;
    for (int i = 1; i < argc; ++i) {
        const std::string a = argv[i];
        const bool more = i + 1 < argc;
        if (a == "in" && more)
            dir = argv[++i];
        else if (a == "threads" && more)
            g_threads = std::max(1, std::atoi(argv[++i]));
        else if (a == "--game" || a == "--ring" || a == "--wrist" || a == "--letgo")
            mode = a;
        else if (a == "--fit" && more) {
            mode = a, word = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                tries = std::atoi(argv[++i]);
        } else if (a == "--look" && more) {
            mode = a, folder = argv[++i];
            if (i + 1 < argc && std::atoi(argv[i + 1]) > 0)
                size = std::clamp(std::atoi(argv[++i]), 200, 2400);
        } else {
            std::printf("not a word of grenadefit's: %s\n", a.c_str());
            return 1;
        }
    }
    if (mode == "--fit" && word != "right" && word != "left" && word != "upright") {
        std::printf("--fit right, left or upright\n");
        return 1;
    }
    Set s;
    if (!Load(dir, s))
        return 1;
    return mode == "--game" ? GameOwn(s) : mode == "--ring" ? FitRing(s) : mode == "--fit" ? FitHold(s, word, tries) : mode == "--look" ? LookRows(s, folder, size) : mode == "--wrist" ? BendRows(s) : mode == "--letgo" ? LetGoRows(s) : CheckRows(s);
}
