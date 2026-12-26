// Dima's sleeves closed at the shoulder (src/dimasleeve.h, weapon.txt "dimasleeve 1", as skin.cpp's DrawDimaArms and DrawIndexed run it) without the game: his own
// mesh (build\gamemesh\arms1p_rus_mesh: gamesounds --mesh; SKIP without it) posed as hands.cpp's PlaceForearms poses it (src/armik.h's solver, the chest turned by the
// hands, the collar drawn in as today) and looked at from both eyes (dimaview.h). Each check prints PASS, FAIL or SKIP with its numbers; the exit code is the number
// failed.
//   z1  the end's triangles (kColourEnd) on the mesh: its points are the two open rings' own; welded to the cloth they leave no open edge at either shoulder, each of
//       their edges runs the other way than the cloth's (wound alike, so the side facing out is the one drawn), and each faces away from the arm
//   z2  the depth passes: every triangle of theirs is one of the colour's, the same three places with the same weights on the same bones of the skeleton, wound alike,
//       and each of the colour's is in one of the two, once: what's seen has its depth, and nothing has a depth that isn't seen
//   z3  what the collar's rule moves: in each of his seven draws only vertices on the collar's bones (44, 80, 117, and 9's one), all of them the sleeves' own cloth, none
//       further than 14 cm down the arm from the shoulder's joint (the elbow is at 30): every other vertex of every draw to the bit; an arm folded away, a palette with
//       no arm and a draw
//       without the collar are left as they are
//   z4  the rule's numbers: whole within 12 cm brought along, 0.3 of its size from 26 cm, never less, falling all the way between; the collar's piece rigid with the
//       upper arm about the shoulder's joint; the right the left's mirror
//   z5  the grid: each arm, its hand from the chest to 27 cm beyond the arm's reach all round, the chest turned either way, the head level to 85 degrees down and to
//       either side, both eyes: how many views see the inside of a sleeve (the hole: the road through it, since back faces aren't drawn). Today: many. With the fix:
//       none, but where the eye is in the arm (within 3 cm of its cloth, inside the sleeve, or 8.5 cm from the upper arm's line: the arm through the head, left out of
//       every count). The ends' triangles
//       alone, the collar left as today, are counted too: what the collar's rule is for
//   z6  no long points: how far each ring's points are from the shoulder's joint against the mesh at rest, over the same hands: today some stay out whole while others
//       are drawn in to 0.03 (the points); with the fix they come in together, and never to less than 0.3
//   z7  no limit to flicker at: the hand carried out from the shoulder a millimetre at a time, 0.40 to 0.85 m: the most a point of the ring moves on the upper arm
//       between two steps; the triangles are drawn at every one of them
//   z8  the game's own poses (the wire cut's kind, where no bone of his may be touched): its recordings (build\survey or the folder named: the ending's, the guns'
//       carries and reloads of 2026-12-09; SKIP without them), each shoulder looked at from all round: open today, closed by the same triangles with the game's own
//       bones, and with the collar on the arm there too ("dimasleeve 2")
//   z9  the wiring in src\skin.cpp (beside the build folder or in the working folder; SKIP without it): the word read standing alone, off without a line and with no
//       file, said when it changes; the collar's rule and the triangles only behind it; after the mod's draws and after the game's; all its buffers or none, the colour's
//       from its own points, the game's vertices and indices put back
//   z10 the end's cloth (kEndPoints): the rings' points to the byte but for their places on the texture, the same ten triangles; shown on them the middle of the
//       sleeve's own piece, 40 texels and more from its edge and from the gloves', the watch's and the fingers', at the cloth's own scale, the second places as the sleeve has them there.
//       With the mesh's own places there (as first drawn in the game, 2026-12-16 08:54: his watch's rim, a black gap) it must not pass. The left sleeve's edge (kEdge):
//       the sleeve's own triangles at its ring, every one of them, in their own order, every byte of their points the mesh's but the ring's six's places on the
//       texture, moved 5 to 25 texels onto the sleeve's own piece
//   z11 the same against the game's own texture ("texture <file>"; SKIP without it): what's drawn at the shoulders shows nothing but cloth, nor does anything else come
//       within 3 texels of it; with the mesh's own places it shows the white rim and the black gap
//   z12 "dimasleeve 2" in those recordings, a picture's three draws with the sleeves: only vertices on the collar's bones moved, every other to the bit, the other four
//       draws' bones untouched; the depth passes' copies of the sleeves' points where the colour's are, to the bit; the end as the mesh has it, its ring's points at
//       their own distance from the joint and the end as square to the arm as at rest, where the game's own collar lays it across the arm and folds it; nothing of it
//       with 0 or 1
// "draw <folder>" writes the pictures (PNG) the rule was chosen and checked by: each hold's row as today over the same with the fix, the head down 45, 60, 75 and 85
// degrees, the left eye's picture as the headset has it.
// "texture <file>", with it: the cloth as the game has it, from its own texture (gamesounds --ui arms1p_ru_dima_c --out <folder> writes it as a .bmp; not kept here),
// and the ends from close by, with the mesh's own places on it over the end's; with the recordings as well, both ends in the game's own poses, from over the
// shoulder: as today, with "dimasleeve 1", with "dimasleeve 2".
// Usage: dimasleevetest [<folder with the recordings>] [grid] [draw <folder>] [texture <file.bmp>]   (grid: z5 over the whole fine grid, minutes)

#include "../src/armik.h"
#include "../src/dimaarms.h"
#include "../src/dimasleeve.h"
#include "dimaview.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

using dimaview::Eye;
using dimaview::Section;
using dimaview::Vertex;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
void Skip(const char* id, const char* what, const char* why) {
    std::printf("%-4s SKIP  %s | %s\n", id, what, why);
    ++g_skipped;
}

constexpr float kDeg = armik::kDeg;
constexpr float kHeadset = 49.8f;  // degrees each way from straight ahead (the Steam Frame's as the log has it)

// The folder above this program's (the worktree's own, its build folder beside its sources).
std::string Above() {
    char self[MAX_PATH] = {};
    const DWORD n = GetModuleFileNameA(nullptr, self, MAX_PATH);
    std::string dir(self, n < MAX_PATH ? n : 0);
    for (int i = 0; i < 2; ++i) {
        const size_t at = dir.find_last_of("\\/");
        if (at == std::string::npos)
            return {};
        dir.resize(at);
    }
    return dir + "\\";
}

// ---- His seven draws ----
Section g_draw[dimaarms::kDrawCount];
float g_out[dimaarms::kDrawCount];  // (b - a) x (c - a) out of the cloth: +1; the depth draws have no normals: the sleeves' (z2 checks it)
bool LoadMesh() {
    for (const std::string& folder : {Above() + "build\\gamemesh\\arms1p_rus_mesh", std::string("build\\gamemesh\\arms1p_rus_mesh")}) {
        bool all = true;
        for (int d = 0; d < dimaarms::kDrawCount && all; ++d)
            all = dimaview::Load(folder, dimaarms::kDraws[d].count, dimaarms::kDraws[d].start, g_draw[d]);
        if (!all)
            continue;
        for (int d = 0; d < dimaarms::kDrawCount; ++d)
            g_out[d] = g_draw[d].stride == 48 ? dimaview::Outward(g_draw[d]) : g_out[dimasleeve::kSleeves];
        return true;
    }
    return false;
}

// ---- The arms as hands.cpp's PlaceForearms has them ----
enum Part { kElbowEnd, kTwistA, kTwistB, kUpperArm, kCollar, kHand, kBody };
Part PartOf(int bone, int& side) {
    side = bone >= 117 ? 1 : 0;
    switch (bone) {
    case 47: case 77: case 120: case 150: return kElbowEnd;
    case 48: case 121: return kTwistA;
    case 49: case 122: return kTwistB;
    case 45: case 46: case 118: case 119: return kUpperArm;
    case 44: case 80: case 117: return kCollar;
    }
    return (bone >= 50 && bone <= 74) || bone >= 123 ? kHand : kBody;
}
struct Arm {
    bool have = false;
    float m[6][12] = {};
    float estimated[3] = {}, shoulder[3] = {};
    float brought = 0;
};
struct Pose {
    Arm arm[2];
    float chest[3] = {};
};
// Two wrists in the body's axes (right, up, back) from the neck's point, NAN for a hand not there; blade: the chest's turn in degrees (NAN: as the hands turn it).
Pose Place(const float wrist[2][3], float blade = NAN) {
    const float toLeft[3] = {-1, 0, 0}, up[3] = {0, 1, 0}, back[3] = {0, 0, 1};
    Pose s;
    const bool both = !std::isnan(wrist[0][0]) && !std::isnan(wrist[1][0]);
    const float turned = !std::isnan(blade) ? blade * kDeg : both ? std::clamp((wrist[1][2] - wrist[0][2]) * 100.0f * kDeg, -45 * kDeg, 45 * kDeg) : 0.0f;
    const float c = std::cos(turned), n = std::sin(turned);
    float chestLeft[3], chestBack[3], shoulders[2][3];
    for (int i = 0; i < 3; ++i)
        chestLeft[i] = toLeft[i] * c - back[i] * n, chestBack[i] = toLeft[i] * n + back[i] * c;
    for (int side = 0; side < 2; ++side) {
        Arm& a = s.arm[side];
        float out[3];
        for (int i = 0; i < 3; ++i) {
            out[i] = side == 0 ? toLeft[i] : -toLeft[i];
            a.estimated[i] = (side == 0 ? chestLeft[i] : -chestLeft[i]) * 0.164f - up[i] * 0.16f + chestBack[i] * 0.02f;
            a.shoulder[i] = shoulders[side][i] = a.estimated[i];
        }
        a.have = !std::isnan(wrist[side][0]);
        if (!a.have)
            continue;
        armik::Params p;
        if (side == 1)
            p.poleOut = 0.9f;
        p.flex = 100.0f, p.ext = 95.0f, p.radial = 45.0f, p.ulnar = 60.0f;
        p.share[0] = 0.5f, p.share[1] = 0.8f, p.share[2] = 1.0f;
        // The hand held straight on from the forearm.
        float hand[12] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0};
        const float at[3] = {side ? -armik::kWrist[0] : armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
        for (int i = 0; i < 3; ++i)
            hand[i * 4 + 3] = wrist[side][i] - (hand[i * 4] * at[0] + hand[i * 4 + 1] * at[1] + hand[i * 4 + 2] * at[2]);
        armik::Neutral(hand, a.estimated, out, up, back, side == 1, p);
        armik::State state;
        armik::Result r;
        armik::Solve(hand, a.estimated, out, up, back, side == 1, p, state, r);
        std::memcpy(a.m[kElbowEnd], r.frame, sizeof(r.frame));
        std::memcpy(a.m[kUpperArm], r.upper, sizeof(r.upper));
        std::memcpy(a.m[kHand], hand, sizeof(hand));
        std::memcpy(a.shoulder, r.shoulder, sizeof(a.shoulder));
        std::memcpy(shoulders[side], r.shoulder, sizeof(a.shoulder));
        a.brought = std::sqrt((r.shoulder[0] - a.estimated[0]) * (r.shoulder[0] - a.estimated[0]) + (r.shoulder[1] - a.estimated[1]) * (r.shoulder[1] - a.estimated[1]) +
                              (r.shoulder[2] - a.estimated[2]) * (r.shoulder[2] - a.estimated[2]));
        armik::Collar(chestLeft, up, chestBack, r.shoulder, side == 1, armik::CollarKeep(a.brought), a.m[kCollar]);
    }
    for (int i = 0; i < 3; ++i)
        s.chest[i] = (shoulders[0][i] + shoulders[1][i]) / 2;
    return s;
}
// One of his draws' palettes in that pose, as dimaarms::FromRows leaves it: an arm not there and the body folded on a point.
std::vector<float> PaletteOf(int d, const Pose& s, bool fixed) {
    const dimaarms::Draw& draw = dimaarms::kDraws[d];
    std::vector<float> p(dimaarms::kPaletteBones * 12, 0.0f);
    for (int k = 0; k < draw.boneCount; ++k) {
        int side = 0;
        const Part part = PartOf(draw.bones[k], side);
        float* m = &p[k * 12];
        if (part == kBody || !s.arm[side].have) {
            const float* at = part == kBody ? s.chest : s.arm[side].shoulder;
            m[3] = at[0], m[7] = at[1], m[11] = at[2];
        } else {
            std::memcpy(m, s.arm[side].m[part], sizeof(s.arm[side].m[part]));
        }
    }
    if (fixed)
        dimasleeve::CollarsWithArm(draw, p.data());
    return p;
}

// ---- The eyes ----
// The head turned pitch degrees down and yaw to the left of the body about the neck's point; side: -1 the left eye, +1 the right.
Eye EyeAt(float pitch, float yaw, float side) {
    const float cp = std::cos(pitch * kDeg), sp = std::sin(pitch * kDeg), cy = std::cos(yaw * kDeg), sy = std::sin(yaw * kDeg);
    const float axis[3][3] = {{cy, 0, -sy}, {sy * -sp, cp, cy * -sp}, {sy * cp, sp, cy * cp}};  // right, up, back
    float eye[3];
    for (int i = 0; i < 3; ++i)
        eye[i] = axis[0][i] * 0.032f * side + axis[1][i] * 0.075f - axis[2][i] * 0.08f;
    Eye e;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            e.view[r * 4 + c] = axis[r][c];
        e.view[r * 4 + 3] = -(axis[r][0] * eye[0] + axis[r][1] * eye[1] + axis[r][2] * eye[2]);
    }
    e.tangent = std::tan(kHeadset * kDeg);
    return e;
}
void PointOf(const Eye& e, float* p) {
    for (int i = 0; i < 3; ++i)
        p[i] = -(e.view[i] * e.view[3] + e.view[4 + i] * e.view[7] + e.view[8 + i] * e.view[11]);
}
bool LeftCloth(uint16_t v) { return g_draw[dimasleeve::kSleeves].v[v].p[0] > 0; }
// In the cloth: the nearest of a sleeve's points within 3 cm, or the closed sleeve round the eye (the solid angles of its triangles and its end).
bool InCloth(const std::vector<float>& at, int side, const float* eye) {
    const Section& s = g_draw[dimasleeve::kSleeves];
    double sum = 0;
    auto corner = [&](uint16_t i, double* d) {
        for (int r = 0; r < 3; ++r)
            d[r] = at[i * 3 + r] - eye[r];
        return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
    };
    auto add = [&](const uint16_t* t) {
        double a[3], b[3], c[3];
        const double la = corner(t[0], a), lb = corner(t[1], b), lc = corner(t[2], c);
        const double det = a[0] * (b[1] * c[2] - b[2] * c[1]) - a[1] * (b[0] * c[2] - b[2] * c[0]) + a[2] * (b[0] * c[1] - b[1] * c[0]);
        const double ab = a[0] * b[0] + a[1] * b[1] + a[2] * b[2], bc = b[0] * c[0] + b[1] * c[1] + b[2] * c[2], ca = c[0] * a[0] + c[1] * a[1] + c[2] * a[2];
        sum += 2 * std::atan2(det, la * lb * lc + ab * lc + bc * la + ca * lb);
        return std::min({la, lb, lc}) < 0.03;
    };
    for (size_t i = 0; i + 2 < s.index.size(); i += 3)
        if (LeftCloth(s.index[i]) == (side == 0) && add(&s.index[i]))
            return true;
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves);
    for (int i = 0; i + 2 < end.count; i += 3)
        if (LeftCloth(end.index[i]) == (side == 0) && add(end.index + i))
            return true;
    return std::fabs(sum) > 2 * 3.14159265358979;
}
// ... or in the arm: within 8.5 cm of its upper arm's line, shoulder to elbow (the sleeve is 6 to 9 cm round it; a fold of it run through itself can undo the count above).
bool InArm(const Arm& a, int side, const float* eye) {
    const float* u = a.m[kUpperArm];
    float along = 0, length = 0, d = 0, bone[3], to[3];
    for (int r = 0; r < 3; ++r) {
        bone[r] = u[r * 4] * (side ? -armik::kElbow[0] : armik::kElbow[0]) + u[r * 4 + 1] * armik::kElbow[1] + u[r * 4 + 2] * armik::kElbow[2] + u[r * 4 + 3] - a.shoulder[r];
        to[r] = eye[r] - a.shoulder[r];
        along += bone[r] * to[r], length += bone[r] * bone[r];
    }
    along = std::clamp(along / length, 0.0f, 1.0f);
    for (int r = 0; r < 3; ++r)
        d += (to[r] - bone[r] * along) * (to[r] - bone[r] * along);
    return d < 0.085f * 0.085f;
}
// How many pixels of an eye's picture see into a sleeve (with the end drawn or not): the first surface there its inside, and what's drawn, if anything is, 3 cm and
// more behind it. (A crease of the elbow's cloth, bent hard, turns a triangle or two inside out under the next fold, a centimetre off: the game's own, no hole, the
// same either way.)
int Holes(const std::vector<float>& at, const Eye& eye, bool end, int size, int side = -1) {
    const Section& s = g_draw[dimasleeve::kSleeves];
    dimaview::Picture pic(size);
    for (size_t i = 0; i + 2 < s.index.size(); i += 3)
        if (side < 0 || LeftCloth(s.index[i]) == (side == 0))
            dimaview::Triangle(pic, eye, &at[s.index[i] * 3], &at[s.index[i + 1] * 3], &at[s.index[i + 2] * 3], g_out[dimasleeve::kSleeves], 0);
    if (const dimasleeve::End e = dimasleeve::EndOf(dimasleeve::kSleeves); end)
        for (int i = 0; i + 2 < e.count; i += 3)
            if (side < 0 || LeftCloth(e.index[i]) == (side == 0))
                dimaview::Triangle(pic, eye, &at[e.index[i] * 3], &at[e.index[i + 1] * 3], &at[e.index[i + 2] * 3], g_out[dimasleeve::kSleeves], 1);
    int holes = 0;
    for (const dimaview::Pixel& p : pic.px)
        holes += p.first >= 0 && p.inside && (p.front < 0 || p.frontZ - p.firstZ > 0.03f);
    return holes;
}

// ---- z1, z2: the triangles on the mesh ----
using Spot = std::array<int, 3>;  // a place to a hundredth of a millimetre... of the half floats the mesh has: the same number for the same point
Spot SpotOf(const Vertex& v) { return {static_cast<int>(std::lround(v.p[0] * 1e5f)), static_cast<int>(std::lround(v.p[1] * 1e5f)), static_cast<int>(std::lround(v.p[2] * 1e5f))}; }
std::map<int, int> WeightsOf(const Section& s, const Vertex& v) {  // by the skeleton's bones
    std::map<int, int> w;
    for (int k = 0; k < 4; ++k)
        if (v.weight[k])
            w[s.skeleton[v.bone[k]]] += v.weight[k];
    return w;
}
using Edge = std::pair<Spot, Spot>;
void EdgesOf(const Section& s, const uint16_t* t, std::map<Edge, int>& edges) {
    for (int k = 0; k < 3; ++k)
        ++edges[{SpotOf(s.v[t[k]]), SpotOf(s.v[t[(k + 1) % 3]])}];
}
bool AtShoulder(const Spot& p) { return p[1] > 130000; }  // (the sleeves' other ends, at the wrists, are 1.1 to 1.2 m up in the mesh at rest)
void TrianglesOnMesh() {
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves);
    std::map<Edge, int> cloth;
    for (size_t i = 0; i + 2 < s.index.size(); i += 3)
        EdgesOf(s, &s.index[i], cloth);
    auto open = [&](const std::map<Edge, int>& edges) {  // the edges with no other side, at the shoulders
        std::vector<Edge> o;
        for (const auto& [e, n] : edges)
            if (!edges.count({e.second, e.first}) && AtShoulder(e.first) && AtShoulder(e.second) && e.first != e.second)
                o.push_back(e);
        return o;
    };
    const std::vector<Edge> before = open(cloth);
    std::set<Spot> ring[2];
    for (const Edge& e : before)
        ring[e.first[0] > 0 ? 0 : 1].insert(e.first), ring[e.second[0] > 0 ? 0 : 1].insert(e.second);
    bool onRing = end.count == 30, used = true, alike = true, facesOut = true;
    std::map<Edge, int> both = cloth;
    for (int i = 0; i + 2 < end.count; i += 3) {
        const uint16_t* t = end.index + i;
        for (int k = 0; k < 3; ++k) {
            if (t[k] >= s.v.size() || !s.used[t[k]]) {
                used = false;
                continue;
            }
            onRing = onRing && ring[LeftCloth(t[k]) ? 0 : 1].count(SpotOf(s.v[t[k]])) > 0 && LeftCloth(t[k]) == LeftCloth(t[0]);
        }
        if (!used)
            break;
        for (int k = 0; k < 3; ++k)
            alike = alike && !cloth.count({SpotOf(s.v[t[k]]), SpotOf(s.v[t[(k + 1) % 3]])});  // (an edge of the ring: the cloth has it the other way round)
        EdgesOf(s, t, both);
        const Vertex &a = s.v[t[0]], &b = s.v[t[1]], &c = s.v[t[2]];
        float e1[3], e2[3], n[3], away[3];
        for (int r = 0; r < 3; ++r)
            e1[r] = b.p[r] - a.p[r], e2[r] = c.p[r] - a.p[r], away[r] = armik::kShoulder[r] - armik::kElbow[r];
        if (!LeftCloth(t[0]))
            away[0] = -away[0];
        armik::detail::Cross(e1, e2, n);
        facesOut = facesOut && armik::detail::Dot(n, away) * g_out[dimasleeve::kSleeves] > 0;
    }
    const std::vector<Edge> after = used ? open(both) : before;
    Report("z1", "the end's triangles on the mesh: on the two open rings, wound as the cloth, facing away from the arm, no open edge left at the shoulders",
           ring[0].size() == 7 && ring[1].size() == 7 && before.size() == 14 && used && onRing && alike && facesOut && after.empty(),
           "rings of %zu and %zu points, %zu open edges at the shoulders, %zu with the end's %d triangles; points of the ring %s, wound alike %s, facing out %s", ring[0].size(),
           ring[1].size(), before.size(), after.size(), end.count / 3, used && onRing ? "yes" : "NO", alike ? "yes" : "NO", facesOut ? "yes" : "NO");
}
// How far a place on the texture is from a triangle's there (0 on it), in the texture's width. (Places repeat past 0 and 1.)
float FromTriangle(const Vertex& a, const Vertex& b, const Vertex& c, float u, float v) {
    const float* t[3] = {a.uv, b.uv, c.uv};
    float least = 1e9f;
    int in = 0, out = 0;
    for (int k = 0; k < 3; ++k) {
        const float *p = t[k], *q = t[(k + 1) % 3];
        const float ex = q[0] - p[0], ey = q[1] - p[1], dx = u - p[0], dy = v - p[1], length = ex * ex + ey * ey;
        const float cross = ex * dy - ey * dx, along = length > 0 ? std::clamp((ex * dx + ey * dy) / length, 0.0f, 1.0f) : 0.0f;
        in += cross >= 0, out += cross <= 0;
        least = std::min(least, std::hypot(dx - ex * along, dy - ey * along));
    }
    return in == 3 || out == 3 ? 0.0f : least;
}
// The end's triangles on the texture: how far from the edge of the sleeve's own piece and from any other, and how large the cloth is shown.
struct Shown {
    int places = 0, off = 0, other = 0;  // looked at; off the sleeve's piece; on a piece of the gloves' (the watch with them) or the fingers', which are on the same texture
    float nearest = 1e9f;                // the nearest of them to that piece's edge or to another piece, in the texture's width
    float least = 1e9f, most = 0;        // of the texture a metre of the end, the least and the most any way on any triangle
};
Shown OnTexture(const Vertex* corners, int triangles) {
    const Section& s = g_draw[dimasleeve::kSleeves];
    std::map<std::pair<uint16_t, uint16_t>, int> edges;  // (by the vertices' numbers: the seam's twins are two)
    for (size_t t = 0; t + 2 < s.index.size(); t += 3)
        for (int k = 0; k < 3; ++k)
            ++edges[std::minmax(s.index[t + k], s.index[t + (k + 1) % 3])];
    Shown r;
    constexpr int kSteps = 16;
    for (int i = 0; i < triangles; ++i) {
        const Vertex &a = corners[i * 3], &b = corners[i * 3 + 1], &c = corners[i * 3 + 2];
        for (int x = 0; x <= kSteps; ++x)
            for (int y = 0; x + y <= kSteps; ++y) {
                const float p = static_cast<float>(x) / kSteps, q = static_cast<float>(y) / kSteps;
                const float u = a.uv[0] + (b.uv[0] - a.uv[0]) * p + (c.uv[0] - a.uv[0]) * q, v = a.uv[1] + (b.uv[1] - a.uv[1]) * p + (c.uv[1] - a.uv[1]) * q;
                bool on = false;
                for (size_t t = 0; t + 2 < s.index.size() && !on; t += 3)
                    on = FromTriangle(s.v[s.index[t]], s.v[s.index[t + 1]], s.v[s.index[t + 2]], u, v) == 0;
                float edge = on ? 1e9f : 0.0f;
                for (const auto& [e, n] : edges)
                    if (n == 1)
                        edge = std::min(edge, FromTriangle(s.v[e.first], s.v[e.second], s.v[e.second], u, v));
                float others = 1e9f;
                for (int d : {1, 2})
                    for (size_t t = 0; t + 2 < g_draw[d].index.size(); t += 3) {
                        const Vertex &e = g_draw[d].v[g_draw[d].index[t]], &f = g_draw[d].v[g_draw[d].index[t + 1]], &g = g_draw[d].v[g_draw[d].index[t + 2]];
                        others = std::min({others, FromTriangle(e, f, g, u, v), FromTriangle(e, f, g, u - 1, v)});  // (some of the gloves' are a texture to the side)
                    }
                ++r.places, r.off += !on, r.other += others == 0, r.nearest = std::min({r.nearest, edge, others});
            }
        // The triangle's way from the texture to the end: how long a step of the one is on the other, every way round.
        const float u1 = b.uv[0] - a.uv[0], v1 = b.uv[1] - a.uv[1], u2 = c.uv[0] - a.uv[0], v2 = c.uv[1] - a.uv[1], det = u1 * v2 - u2 * v1;
        for (int k = 0; k < 36; ++k) {
            const float du = std::cos(k * 5 * kDeg), dv = std::sin(k * 5 * kDeg), p = (du * v2 - u2 * dv) / det, q = (u1 * dv - du * v1) / det;
            float length = 0;
            for (int j = 0; j < 3; ++j) {
                const float m = (b.p[j] - a.p[j]) * p + (c.p[j] - a.p[j]) * q;
                length += m * m;
            }
            const float per = 1 / std::sqrt(length);
            r.least = std::min(r.least, per), r.most = std::max(r.most, per);
        }
    }
    return r;
}
constexpr int kPoints = static_cast<int>(sizeof(dimasleeve::kEndPoints) / sizeof(dimasleeve::kEndPoints[0]));
Vertex PointOfEnd(int p) {  // one of the end's own points, as a vertex of the mesh
    Vertex x = g_draw[dimasleeve::kSleeves].v[dimasleeve::kEndPointOf[p]];
    for (int k = 0; k < 2; ++k)
        x.uv[k] = dimaview::Half(dimasleeve::kEndPoints[p].cloth[0][k]), x.second[k] = dimaview::Half(dimasleeve::kEndPoints[p].cloth[1][k]);
    return x;
}
void EndsOnTheirCloth() {
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves), drawn = dimasleeve::DrawnAfter(dimasleeve::kSleeves);
    // Every byte the mesh's, but the eight of its places on the texture.
    bool bytes = s.stride == 48 && s.raw.size() == s.v.size() * 48, second = true;
    Vertex point[kPoints];
    float strayed = 0, furthest = 0, least = 1;
    std::set<uint16_t> moved;
    for (int p = 0; p < kPoints && bytes; ++p) {
        const uint16_t of = dimasleeve::kEndPointOf[p];
        uint8_t own[48];
        std::memcpy(own, &dimasleeve::kEndPoints[p], sizeof(own));
        bytes = bytes && std::memcmp(own, &s.raw[of * 48], 36) == 0 && std::memcmp(own + 44, &s.raw[of * 48 + 44], 4) == 0;
        point[p] = PointOfEnd(p);
        if (p >= dimasleeve::kEndsOwn) {  // (the edge's: the ring's points moved on the texture, the others' places the mesh's)
            if (std::memcmp(own + 36, &s.raw[of * 48 + 36], 8) == 0)
                continue;
            moved.insert(of);
            const float by = std::hypot(point[p].uv[0] - s.v[of].uv[0], point[p].uv[1] - s.v[of].uv[1]);
            furthest = std::max(furthest, by), least = std::min(least, by);
        }
        // The second places: the sleeve's own there, from the triangle of it that holds the first.
        bool found = false;
        for (size_t t = 0; t + 2 < s.index.size() && !found; t += 3) {
            const Vertex &a = s.v[s.index[t]], &b = s.v[s.index[t + 1]], &c = s.v[s.index[t + 2]];
            if (FromTriangle(a, b, c, point[p].uv[0], point[p].uv[1]) > 0)
                continue;
            const float u1 = b.uv[0] - a.uv[0], v1 = b.uv[1] - a.uv[1], u2 = c.uv[0] - a.uv[0], v2 = c.uv[1] - a.uv[1], det = u1 * v2 - u2 * v1;
            const float du = point[p].uv[0] - a.uv[0], dv = point[p].uv[1] - a.uv[1], i = (du * v2 - u2 * dv) / det, j = (u1 * dv - du * v1) / det;
            float off = 0;
            for (int k = 0; k < 2; ++k)
                off = std::max(off, std::fabs(a.second[k] + (b.second[k] - a.second[k]) * i + (c.second[k] - a.second[k]) * j - point[p].second[k]));
            strayed = std::max(strayed, off), found = true;
        }
        second = second && found;
    }
    // The same triangles, place by place, and what each way of laying them on the texture shows.
    bool same = bytes && drawn.index == dimasleeve::kEndIndices.index && drawn.count == static_cast<int>(sizeof(dimasleeve::kEndIndices.index) / sizeof(uint16_t)) && drawn.count > end.count;
    std::vector<Vertex> own, meshes;
    for (int i = 0; i < end.count && same; ++i) {
        const uint16_t p = dimasleeve::kEndIndices.index[i];
        same = p < kPoints && SpotOf(point[p]) == SpotOf(s.v[end.index[i]]);
        if (same)
            own.push_back(point[p]);
        meshes.push_back(s.v[end.index[i]]);
    }
    // The edge: the sleeve's own triangles at the moved points, each of them once, by the same points in the same order.
    std::multiset<std::array<uint16_t, 3>> edge, at;
    for (int i = end.count; i + 2 < drawn.count && same; i += 3) {
        std::array<uint16_t, 3> t;
        for (int k = 0; k < 3; ++k)
            t[k] = drawn.index[i + k] >= dimasleeve::kEndsOwn && drawn.index[i + k] < kPoints ? dimasleeve::kEndPointOf[drawn.index[i + k]] : uint16_t{0xFFFF};
        edge.insert(t);
    }
    for (size_t t = 0; t + 2 < s.index.size(); t += 3)
        if (moved.count(s.index[t]) || moved.count(s.index[t + 1]) || moved.count(s.index[t + 2]))
            at.insert({s.index[t], s.index[t + 1], s.index[t + 2]});
    bool ringsOnly = moved.size() == 6;
    for (uint16_t v : moved)
        ringsOnly = ringsOnly && LeftCloth(v) && std::any_of(end.index, end.index + end.count, [&](uint16_t r) { return SpotOf(s.v[r]) == SpotOf(s.v[v]); });
    const bool edges = same && ringsOnly && !edge.empty() && edge == at && furthest <= 25.0f / 2048 && least >= 5.0f / 2048;
    const Shown now = same ? OnTexture(own.data(), end.count / 3) : Shown{}, first = OnTexture(meshes.data(), static_cast<int>(meshes.size()) / 3);
    const auto clean = [](const Shown& r) { return r.places > 0 && r.off == 0 && r.other == 0 && r.nearest > 40.0f / 2048 && r.least > 0.6f && r.most < 1.1f; };
    Report("z10", "the end's cloth: the rings' points to the byte but for their places on the texture, laid in the middle of the sleeve's own piece at the cloth's scale; with the mesh's own places not so",
           bytes && same && second && strayed < 0.05f && clean(now) && !clean(first) && edges,
           "bytes %s, the same triangles %s; %d places: %d off the sleeve's piece, %d on another, the nearest edge %.0f texels of 2048 off, %.2f to %.2f of the texture a metre; the second places %.3f "
           "from the sleeve's at the most; with the mesh's own: %d of %d off it, %d on another piece, %.2f to %.2f a metre; the left sleeve's edge %s: %zu of its own %zu triangles at the %zu points "
           "moved, %.0f to %.0f texels",
           bytes ? "yes" : "NO", same ? "yes" : "NO", now.places, now.off, now.other, now.nearest * 2048, now.least, now.most, strayed, first.off, first.places, first.other, first.least, first.most,
           edges ? "yes" : "NO", edge.size(), at.size(), moved.size(), least * 2048, furthest * 2048);
}

// ---- z11: on the game's own texture ----
dimaview::Texture g_texture;  // "texture <file>": the game's own for his sleeves, gloves and fingers
// A texel that isn't this cloth: the white rim of his watch, the black gaps between the pieces, the strips of colour along them.
bool NotCloth(int x, int y) {
    const uint8_t* p = &g_texture.px[(static_cast<size_t>((y + g_texture.h) % g_texture.h) * g_texture.w + (x + g_texture.w) % g_texture.w) * 4];
    const int most = std::max({p[0], p[1], p[2]}), least = std::min({p[0], p[1], p[2]});
    return most > 105 || most < 12 || most - least > 28;
}
// How much of a triangle of the mesh shows that, in square centimetres, and the least way to any from the triangle, in texels, up to 8.
float ShowsOther(const Vertex& a, const Vertex& b, const Vertex& c, int& way) {
    float e1[3], e2[3], n[3];
    for (int r = 0; r < 3; ++r)
        e1[r] = b.p[r] - a.p[r], e2[r] = c.p[r] - a.p[r];
    armik::detail::Cross(e1, e2, n);
    constexpr int kSteps = 160;  // (the largest is 135 texels long)
    int places = 0, other = 0;
    for (int i = 0; i <= kSteps; ++i)
        for (int j = 0; i + j <= kSteps; ++j) {
            const float p = static_cast<float>(i) / kSteps, q = static_cast<float>(j) / kSteps;
            const int x = static_cast<int>(std::floor((a.uv[0] + (b.uv[0] - a.uv[0]) * p + (c.uv[0] - a.uv[0]) * q) * g_texture.w)),
                      y = static_cast<int>(std::floor((a.uv[1] + (b.uv[1] - a.uv[1]) * p + (c.uv[1] - a.uv[1]) * q) * g_texture.h));
            ++places, other += NotCloth(x, y);
            for (int r = 0; r < way; ++r) {  // (a ring of texels at a time, no further than the least so far)
                bool found = false;
                for (int k = -r; k <= r && !found; ++k)
                    found = NotCloth(x + k, y - r) || NotCloth(x + k, y + r) || NotCloth(x - r, y + k) || NotCloth(x + r, y + k);
                if (found)
                    way = r;
            }
        }
    return 0.5f * std::sqrt(armik::detail::Dot(n, n)) * 1e4f * other / places;
}
void OnTheGamesTexture() {
    if (!g_texture.w) {
        Skip("z11", "the shoulders on the game's own texture", "no \"texture <file>\" named (gamesounds --ui arms1p_ru_dima_c)");
        return;
    }
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves), drawn = dimasleeve::DrawnAfter(dimasleeve::kSleeves);
    std::set<std::array<uint16_t, 3>> again;
    float now = 0, ends = 0, edge = 0, rest = 0;
    int way = 8, ignored = 1;
    for (int i = 0; i + 2 < drawn.count; i += 3) {
        now += ShowsOther(PointOfEnd(drawn.index[i]), PointOfEnd(drawn.index[i + 1]), PointOfEnd(drawn.index[i + 2]), way);
        if (i >= end.count)
            again.insert({dimasleeve::kEndPointOf[drawn.index[i]], dimasleeve::kEndPointOf[drawn.index[i + 1]], dimasleeve::kEndPointOf[drawn.index[i + 2]]});
    }
    for (int i = 0; i + 2 < end.count; i += 3)
        ends += ShowsOther(s.v[end.index[i]], s.v[end.index[i + 1]], s.v[end.index[i + 2]], ignored);
    // The sleeve's own cloth down to 14 cm from the joint: the triangles drawn again, and the others, which must have nothing of it.
    int others = 0;
    for (size_t t = 0; t + 2 < s.index.size(); t += 3) {
        bool near14 = false;
        for (int k = 0; k < 3; ++k) {
            const float* p = s.v[s.index[t + k]].p;
            near14 = near14 || std::hypot(std::fabs(p[0]) - armik::kShoulder[0], p[1] - armik::kShoulder[1], p[2] - armik::kShoulder[2]) < 0.14f;
        }
        if (!near14)
            continue;
        const float shown = ShowsOther(s.v[s.index[t]], s.v[s.index[t + 1]], s.v[s.index[t + 2]], ignored);
        if (again.count({s.index[t], s.index[t + 1], s.index[t + 2]}))
            edge += shown;
        else
            rest += shown, ++others;
    }
    Report("z11", "on the game's own texture the shoulders show nothing but cloth, and nothing else is within 3 texels of it; with the mesh's own places the watch's rim and a black gap",
           now == 0 && way > 3 && ends > 10 && edge > 10 && others > 20 && rest < 0.05f,
           "of the ends and the left's edge %.2f square centimetres, the nearest %d texels off%s; with the mesh's own places %.1f of the ends and %.1f of the edge; of the sleeves' other %d triangles round the "
           "joints %.2f",
           now, way, way == 8 ? " or more" : "", ends, edge, others, rest);
}
using Corner = std::pair<Spot, std::map<int, int>>;
std::array<Corner, 3> Corners(const Section& s, const uint16_t* t) {  // from its least corner on, in its winding
    std::array<Corner, 3> c;
    for (int k = 0; k < 3; ++k)
        c[k] = {SpotOf(s.v[t[k]]), WeightsOf(s, s.v[t[k]])};
    std::rotate(c.begin(), std::min_element(c.begin(), c.end()), c.end());
    return c;
}
void DepthPasses() {
    using dimasleeve::EndOf;
    std::map<std::array<Corner, 3>, int> colour, depth;
    const Section& s = g_draw[dimasleeve::kSleeves];
    for (int i = 0; i + 2 < EndOf(dimasleeve::kSleeves).count; i += 3)
        ++colour[Corners(s, EndOf(dimasleeve::kSleeves).index + i)];
    bool used = true, wound = true;
    int triangles[2] = {}, sleeveTriangles = 0;
    std::map<std::array<Corner, 3>, int> cloth;
    for (size_t i = 0; i + 2 < s.index.size(); i += 3)
        ++cloth[Corners(s, &s.index[i])];
    for (int d : {dimasleeve::kBodyDepth, dimasleeve::kHandsDepth}) {
        const Section& z = g_draw[d];
        const dimasleeve::End end = EndOf(d);
        for (int i = 0; i + 2 < end.count; i += 3) {
            for (int k = 0; k < 3; ++k)
                used = used && end.index[i + k] < z.v.size() && z.used[end.index[i + k]];
            if (!used)
                break;
            ++depth[Corners(z, end.index + i)];
            ++triangles[d - dimasleeve::kBodyDepth];
        }
        // (The depth draws wound as the colour's: their copies of the sleeves' triangles are the colour's to the corner.)
        for (size_t i = 0; i + 2 < z.index.size(); i += 3)
            sleeveTriangles += cloth.count(Corners(z, &z.index[i])) > 0;
    }
    wound = sleeveTriangles == static_cast<int>(s.index.size() / 3);
    for (int d = 0; d < dimaarms::kDrawCount; ++d)
        if (d != dimasleeve::kSleeves && d != dimasleeve::kBodyDepth && d != dimasleeve::kHandsDepth)
            used = used && EndOf(d).count == 0;
    Report("z2", "the depth passes have the end's triangles: the same places, weights, bones and winding, each once in one of the two; no other draw has any",
           used && wound && colour.size() == 10 && depth == colour, "%zu in colour, %d in the body's depth pass, %d in the hands'; the two passes' copies of the sleeves' own triangles %d of %zu",
           colour.size(), triangles[0], triangles[1], sleeveTriangles, s.index.size() / 3);
}

// ---- z3, z4: the collar's rule ----
void CollarMoves() {
    const float wrist[2][3] = {{-0.10f, -0.30f, -0.72f}, {0.12f, -0.24f, -0.30f}};
    const Pose pose = Place(wrist);
    int moved = 0, others = 0, foreign = 0;
    float furthest = 0;
    const std::set<int> collar = {44, 80, 9, 117};
    std::set<Corner> sleevePoints;
    for (const Vertex& v : g_draw[dimasleeve::kSleeves].v)
        sleevePoints.insert({SpotOf(v), WeightsOf(g_draw[dimasleeve::kSleeves], v)});
    bool bones = true;
    for (int d = 0; d < dimaarms::kDrawCount; ++d) {
        const Section& s = g_draw[d];
        const dimaarms::Draw& draw = dimaarms::kDraws[d];
        bones = bones && static_cast<int>(s.skeleton.size()) == draw.boneCount && std::memcmp(s.skeleton.data(), draw.bones, s.skeleton.size()) == 0;
        std::vector<float> was, now;
        dimaview::Skin(s, PaletteOf(d, pose, false).data(), was);
        dimaview::Skin(s, PaletteOf(d, pose, true).data(), now);
        for (size_t i = 0; i < s.v.size(); ++i) {
            if (!s.used[i])
                continue;
            const std::map<int, int> w = WeightsOf(s, s.v[i]);
            const bool on = std::any_of(w.begin(), w.end(), [&](const auto& b) { return collar.count(b.first) > 0; });
            if (on) {
                ++moved;
                foreign += !sleevePoints.count({SpotOf(s.v[i]), w});
                // Down the arm from the joint, in the mesh at rest.
                const float side = s.v[i].p[0] > 0 ? 1.0f : -1.0f;
                float along = 0, length = 0;
                for (int r = 0; r < 3; ++r) {
                    const float m = r == 0 ? side : 1.0f, a = (armik::kElbow[r] - armik::kShoulder[r]) * m;
                    along += (s.v[i].p[r] - armik::kShoulder[r] * m) * a, length += a * a;
                }
                furthest = std::max(furthest, along / std::sqrt(length));
            } else {
                others += std::memcmp(&was[i * 3], &now[i * 3], 12) != 0;
            }
        }
    }
    Report("z3", "the collar's rule moves the shoulder's cloth alone: only vertices on the collar's bones, all the sleeves' own, every other of his seven draws to the bit",
           bones && others == 0 && foreign == 0 && moved > 0 && furthest < 0.14f, "%d vertices on the collar's bones (%d not the sleeves'), the furthest %.1f cm down the arm; %d others moved", moved,
           foreign, furthest * 100, others);
    // Nothing to do: an arm folded away, the whole of it or its collar; a palette of zeros; the draws without a collar.
    const float alone[2][3] = {{NAN, NAN, NAN}, {0.12f, -0.24f, -0.30f}};
    const dimaarms::Draw& draw = dimaarms::kDraws[dimasleeve::kSleeves];
    std::vector<float> p = PaletteOf(dimasleeve::kSleeves, Place(alone), false), q = p;
    const int one = dimasleeve::CollarsWithArm(draw, q.data());
    bool left = one == 2;
    for (int k = 0; k < draw.boneCount; ++k)
        if (draw.bones[k] < 117)
            left = left && std::memcmp(&p[k * 12], &q[k * 12], 48) == 0;
    std::vector<float> none(dimaarms::kPaletteBones * 12, 0.0f), still = none;
    left = left && dimasleeve::CollarsWithArm(draw, none.data()) == 0 && none == still;
    for (int d : {0, 1, 2, 3}) {
        std::vector<float> a = PaletteOf(d, pose, false), b = a;
        left = left && dimasleeve::CollarsWithArm(dimaarms::kDraws[d], b.data()) == 0 && a == b;
    }
    std::vector<float> bad = PaletteOf(dimasleeve::kSleeves, pose, false);
    for (int c = 0; c < 12; ++c)
        bad[dimaarms::IndexIn(draw.bones, draw.boneCount, 46) * 12 + c] = NAN;
    left = left && (dimasleeve::CollarsWithArm(draw, bad.data()) & 1) == 0;
    Report("z3", "an arm folded away, a palette with no arm, the draws without a collar and a matrix not finite are left as they are", left, "%s", left ? "yes" : "NO");
}
void CollarNumbers() {
    using namespace dimasleeve;
    bool falls = CollarSize(1.0f) == 1.0f && std::fabs(CollarSize(armik::kCollarKeep) - kLeast) < 1e-6f && std::fabs(CollarSize(0.0f) - kLeast) < 1e-6f;
    float last = 2, most = 0;
    for (float b = 0; b <= 0.40f; b += 0.001f) {
        const float size = CollarSize(armik::CollarKeep(b));
        falls = falls && size <= last + 1e-6f && size >= kLeast - 1e-6f && (b > 0.1195f || size == 1.0f);
        if (last < 2)
            most = std::max(most, last - size);
        last = size;
    }
    // The piece: rigid with the upper arm, about the joint; the right the left's mirror.
    bool rigid = true, mirror = true;
    float off = 0;
    for (const float out : {0.40f, 0.70f, 0.83f}) {
        const float wrist[2][3] = {{-0.164f - 0.1f, -0.16f, 0.02f - out}, {0.164f + 0.1f, -0.16f, 0.02f - out}};
        const std::vector<float> p = PaletteOf(kSleeves, Place(wrist, 0.0f), true);
        const dimaarms::Draw& d = dimaarms::kDraws[kSleeves];
        auto entry = [&](int bone) { return &p[dimaarms::IndexIn(d.bones, d.boneCount, bone) * 12]; };
        for (int side = 0; side < 2; ++side) {
            const float *u = entry(side ? 119 : 46), *c = entry(side ? 117 : 44), size = Column(c, 0);
            const float joint[3] = {side ? -armik::kShoulder[0] : armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
            for (int r = 0; r < 3; ++r) {
                float a = u[r * 4 + 3], b = c[r * 4 + 3];
                for (int k = 0; k < 3; ++k)
                    a += u[r * 4 + k] * joint[k], b += c[r * 4 + k] * joint[k], rigid = rigid && std::fabs(c[r * 4 + k] - u[r * 4 + k] * size) < 1e-5f;
                off = std::max(off, std::fabs(a - b));
            }
        }
        rigid = rigid && std::memcmp(entry(44), entry(80), 48) == 0 && std::memcmp(entry(44), entry(9), 48) == 0;
        mirror = mirror && std::fabs(Column(entry(44), 0) - Column(entry(117), 0)) < 0.02f;
    }
    Report("z4", "the collar's numbers: whole within 12 cm brought along, 0.3 of its size from 26 cm, falling between; one piece with the upper arm about the joint, both sides alike",
           falls && most < 0.01f && rigid && off < 1e-4f && mirror, "the most in a millimetre %.4f of its size; one piece %s, the joint %.3f mm off, both sides %s", most, rigid ? "yes" : "NO", off * 1000,
           mirror ? "alike" : "NOT alike");
}

// ---- z5, z6: the grid ----
struct Reach {
    float least = 1e9f, most = 0;  // a ring's point's distance from the joint against the mesh at rest
};
void RingReach(const std::vector<float>& at, const Arm& arm, int side, Reach& r, float& uneven) {
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves);
    const float joint[3] = {side ? -armik::kShoulder[0] : armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
    float least = 1e9f, most = 0;
    for (int i = 0; i < end.count; ++i) {
        const uint16_t v = end.index[i];
        if (LeftCloth(v) != (side == 0))
            continue;
        float a = 0, b = 0;
        for (int k = 0; k < 3; ++k)
            a += (at[v * 3 + k] - arm.shoulder[k]) * (at[v * 3 + k] - arm.shoulder[k]), b += (s.v[v].p[k] - joint[k]) * (s.v[v].p[k] - joint[k]);
        const float share = std::sqrt(a / b);
        least = std::min(least, share), most = std::max(most, share);
    }
    r.least = std::min(r.least, least), r.most = std::max(r.most, most);
    uneven = std::max(uneven, most / least);
}
// A hand at an azimuth (to the left), an elevation and a distance from its shoulder, the chest turned by blade.
void HandAt(int side, float blade, float azimuth, float elevation, float distance, float wrist[2][3]) {
    for (int s = 0; s < 2; ++s)
        for (int i = 0; i < 3; ++i)
            wrist[s][i] = NAN;
    const float b = blade * kDeg, a = azimuth * kDeg, e = elevation * kDeg;
    const float chestLeft[3] = {-std::cos(b), 0, -std::sin(b)}, chestBack[3] = {-std::sin(b), 0, std::cos(b)};
    const float way[3] = {std::sin(a) * std::cos(e), std::sin(e), -std::cos(a) * std::cos(e)};
    for (int i = 0; i < 3; ++i)
        wrist[side][i] = (side == 0 ? chestLeft[i] : -chestLeft[i]) * 0.164f - (i == 1 ? 0.16f : 0.0f) + chestBack[i] * 0.02f + way[i] * distance;
}
struct Steps {
    std::vector<float> blades, azimuths, elevations, distances, pitches, yaws;
    int size;
};
void Grid(const Steps& g, bool whole) {
    long views = 0, inCloth = 0, seen[3] = {}, pixels[3] = {};  // as today; with the fix; the ends alone, the collar as today (what the collar's rule is for)
    Reach reach[2];
    float uneven[2] = {};
    std::string worst;
    int worstPixels = 0;
    for (int side = 0; side < 2; ++side)
        for (float blade : g.blades)
            for (float az : g.azimuths)
                for (float el : g.elevations)
                    for (float out : g.distances) {
                        float wrist[2][3];
                        HandAt(side, blade, az, el, out, wrist);
                        const Pose pose = Place(wrist, blade);
                        std::vector<float> at[2];
                        for (int f = 0; f < 2; ++f) {
                            dimaview::Skin(g_draw[dimasleeve::kSleeves], PaletteOf(dimasleeve::kSleeves, pose, f == 1).data(), at[f]);
                            RingReach(at[f], pose.arm[side], side, reach[f], uneven[f]);
                        }
                        for (float pitch : g.pitches)
                            for (float yaw : g.yaws)
                                for (float ear : {-1.0f, 1.0f}) {
                                    const Eye eye = EyeAt(pitch, yaw, ear);
                                    float point[3];
                                    PointOf(eye, point);
                                    if (InArm(pose.arm[side], side, point) || InCloth(at[0], side, point) || InCloth(at[1], side, point)) {
                                        ++inCloth;
                                        continue;
                                    }
                                    ++views;
                                    for (int f = 0; f < 3; ++f) {
                                        const int holes = Holes(at[f == 1 ? 1 : 0], eye, f > 0, g.size, side);
                                        const bool hole = holes > g.size * g.size / 700;  // (20 of a 120 px picture's: less is an edge-on triangle's rim)
                                        seen[f] += hole, pixels[f] += holes;
                                        if (f == 1 && hole && holes > worstPixels) {
                                            char t[200];
                                            std::snprintf(t, sizeof(t), "; the worst with it: %s, the chest %.0f, the hand %.0f/%.0f at %.2f m, the head %.0f down %.0f aside, the %s eye: %d px",
                                                          side ? "right" : "left", blade, az, el, out, pitch, yaw, ear < 0 ? "left" : "right", holes);
                                            worst = t, worstPixels = holes;
                                        }
                                    }
                                }
                    }
    Report("z5", whole ? "the whole grid: no view sees into a sleeve with the fix; today many do" : "the grid: no view sees into a sleeve with the fix; today many do", seen[0] > views / 10 && seen[1] == 0,
           "%ld views (%ld more with the eye in the arm): today %ld see the hole (%ld px in all), with the fix %ld (%ld px)%s; the ends alone, the collar as today, %ld (%ld px)", views, inCloth,
           seen[0], pixels[0], seen[1], pixels[1], worst.c_str(), seen[2], pixels[2]);
    Report("z6", "no long points: the ring's points come in to the joint together, never to less than 0.3 of the mesh's own reach, never out past it",
           uneven[0] > 10 && uneven[1] < 3.5f && reach[1].least > 0.29f && reach[1].most < 1.01f,
           "against the mesh at rest: today %.2f to %.2f, a ring's furthest %.1f times its nearest at the worst; with the fix %.2f to %.2f, %.1f times", reach[0].least, reach[0].most, uneven[0],
           reach[1].least, reach[1].most, uneven[1]);
}

// ---- z7: a hand carried out ----
void NoLimit() {
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves);
    float most[2] = {};
    for (int side = 0; side < 2; ++side)
        for (float az : {-30.0f, 0.0f, 30.0f})
            for (float el : {-40.0f, 0.0f, 30.0f}) {
                std::vector<float> last[2];
                for (float out = 0.40f; out <= 0.85f; out += 0.001f) {
                    float wrist[2][3];
                    HandAt(side, 0.0f, az, el, out, wrist);
                    const Pose pose = Place(wrist, 0.0f);
                    for (int f = 0; f < 2; ++f) {
                        std::vector<float> at, on;
                        dimaview::Skin(s, PaletteOf(dimasleeve::kSleeves, pose, f == 1).data(), at);
                        const float* u = pose.arm[side].m[kUpperArm];
                        for (int i = 0; i < end.count; ++i) {  // on the upper arm: turned back by it, from its shoulder
                            const uint16_t v = end.index[i];
                            if (LeftCloth(v) != (side == 0))
                                continue;
                            for (int c = 0; c < 3; ++c)
                                on.push_back(u[c] * (at[v * 3] - u[3]) + u[4 + c] * (at[v * 3 + 1] - u[7]) + u[8 + c] * (at[v * 3 + 2] - u[11]));
                        }
                        for (size_t i = 0; i + 2 < on.size() && !last[f].empty(); i += 3)
                            most[f] = std::max(most[f], std::sqrt((on[i] - last[f][i]) * (on[i] - last[f][i]) + (on[i + 1] - last[f][i + 1]) * (on[i + 1] - last[f][i + 1]) +
                                                                  (on[i + 2] - last[f][i + 2]) * (on[i + 2] - last[f][i + 2])));
                        last[f] = on;
                    }
                }
            }
    Report("z7", "no limit to flicker at: the hand carried out a millimetre at a time, a ring's point moves on the upper arm by a millimetre or so at the most", most[1] < 0.0015f,
           "the most in one step %.2f mm with the fix (today %.2f)", most[1] * 1000, most[0] * 1000);
}

// ---- z8: the game's own poses ----
Eye LookAt(const float* from, const float* to) {
    float back[3], up[3] = {0, 1, 0}, right[3];
    for (int i = 0; i < 3; ++i)
        back[i] = from[i] - to[i];
    armik::detail::Normalize(back);
    if (std::fabs(back[1]) > 0.95f)
        up[0] = 1, up[1] = 0;
    armik::detail::Cross(up, back, right);
    armik::detail::Normalize(right);
    armik::detail::Cross(back, right, up);
    Eye e;
    const float* axis[3] = {right, up, back};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            e.view[r * 4 + c] = axis[r][c];
        e.view[r * 4 + 3] = -armik::detail::Dot(axis[r], from);
    }
    e.tangent = std::tan(30 * kDeg);
    return e;
}
void GamePoses(const std::string& folder) {
    const char* files[] = {"ending_1216\\ending_own_allrec.bin", "ASVal_partial.bin", "F2000_partial.bin", "G36C_partial.bin", "SG553_partial.bin", "MP7R_partial.bin", "P90_partial.bin"};
    const Section& s = g_draw[dimasleeve::kSleeves];
    int recordings = 0, poses = 0, views[3] = {}, looked = 0;
    std::string names;
    for (const char* file : files) {
        std::vector<uint8_t> d;
        if (!dimaview::ReadFile(folder + "\\" + file, d))
            continue;
        std::vector<size_t> at;
        for (size_t p = 0; p + 32 <= d.size();) {
            int32_t h[8];
            std::memcpy(h, &d[p], 32);
            const size_t n = h[7] > 0 && h[7] <= 60 ? static_cast<size_t>(h[7]) * 48 : 0;
            if (!n || p + 32 + n > d.size())
                break;
            if (h[0] == 3882 && h[3] == 27372 && h[7] >= static_cast<int>(s.skeleton.size()))
                at.push_back(p + 32);
            p += 32 + n;
        }
        if (at.empty())
            continue;
        ++recordings, names += std::string(names.empty() ? "" : ", ") + file;
        for (size_t i = 0; i < at.size(); i += std::max<size_t>(1, at.size() / 40)) {
            std::vector<float> palette(60 * 12), placed;
            std::memcpy(palette.data(), &d[at[i]], s.skeleton.size() * 48);
            dimaview::Skin(s, palette.data(), placed);
            std::vector<float> with = palette, moved;  // ("dimasleeve 2")
            dimasleeve::ScenePalette(dimasleeve::kSleeves, with.data());
            dimaview::Skin(s, with.data(), moved);
            ++poses;
            for (int side = 0; side < 2; ++side) {
                const float* u = &palette[dimaarms::IndexIn(s.skeleton.data(), static_cast<int>(s.skeleton.size()), side ? 119 : 46) * 12];
                const float joint[3] = {side ? -armik::kShoulder[0] : armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
                float shoulder[3];
                for (int r = 0; r < 3; ++r)
                    shoulder[r] = u[r * 4] * joint[0] + u[r * 4 + 1] * joint[1] + u[r * 4 + 2] * joint[2] + u[r * 4 + 3];
                for (int way = 0; way < 14; ++way) {  // the six sides and the eight corners of a cube round it, half a metre off
                    float to[3] = {way < 6 ? (way / 2 == 0 ? (way & 1 ? -1.0f : 1.0f) : 0.0f) : ((way - 6) & 1 ? -1.0f : 1.0f), way < 6 ? (way / 2 == 1 ? (way & 1 ? -1.0f : 1.0f) : 0.0f) : ((way - 6) & 2 ? -1.0f : 1.0f),
                                   way < 6 ? (way / 2 == 2 ? (way & 1 ? -1.0f : 1.0f) : 0.0f) : ((way - 6) & 4 ? -1.0f : 1.0f)};
                    armik::detail::Normalize(to);
                    float from[3];
                    for (int r = 0; r < 3; ++r)
                        from[r] = shoulder[r] + to[r] * 0.5f;
                    if (InCloth(placed, side, from))
                        continue;
                    const Eye eye = LookAt(from, shoulder);
                    ++looked;
                    for (int f = 0; f < 2; ++f)
                        views[f] += Holes(placed, eye, f == 1, 100, side) > 20;
                    views[2] += !InCloth(moved, side, from) && Holes(moved, eye, true, 100, side) > 20;
                }
            }
        }
    }
    if (!recordings) {
        Skip("z8", "the game's own poses", "no recordings of his draws in the folder");
        return;
    }
    Report("z8", "the game's own poses, its bones as they are: the sleeves open from many sides today, closed from every side with the end's triangles, the collar the game's or on the arm",
           views[0] > looked / 4 && views[1] == 0 && views[2] == 0, "%d recordings (%s), %d poses, %d looks: %d into a sleeve today, %d with the end, %d with the collar on the arm too", recordings,
           names.c_str(), poses, looked, views[0], views[1], views[2]);
}

// ---- z12: the collar with the arm in the game's own poses ("dimasleeve 2") ----
// One recorded picture: his draws' bones as the game sent them (by dimaarms::DrawOf's number; empty: not in it).
struct Recorded {
    int frame = -1, ms = 0;
    std::vector<float> palette[dimaarms::kDrawCount];
};
bool ReadRecording(const std::string& path, std::vector<Recorded>& out) {
    std::vector<uint8_t> d;
    if (!dimaview::ReadFile(path, d))
        return false;
    Recorded now;
    const auto done = [&] {
        if (!now.palette[dimasleeve::kSleeves].empty())
            out.push_back(now);
    };
    for (size_t p = 0; p + 32 <= d.size();) {
        int32_t h[8];
        std::memcpy(h, &d[p], 32);
        const size_t n = h[7] > 0 && h[7] <= dimaarms::kPaletteBones ? static_cast<size_t>(h[7]) * 48 : 0;
        if (!n || p + 32 + n > d.size())
            break;
        const int draw = dimaarms::DrawOf(static_cast<uint32_t>(h[0]), static_cast<uint32_t>(h[3]), 0);
        if (draw >= 0 && n >= g_draw[draw].skeleton.size() * 48) {
            if (h[1] != now.frame) {
                done();
                now = Recorded{};
                now.frame = h[1], now.ms = h[6];
            }
            if (now.palette[draw].empty()) {
                now.palette[draw].assign(dimaarms::kPaletteBones * 12, 0.0f);
                std::memcpy(now.palette[draw].data(), &d[p + 32], n);
            }
        }
        p += 32 + n;
    }
    done();
    return !out.empty();
}
const char* const kRecordings[] = {"ending_1216\\ending_own_allrec.bin", "ASVal_partial.bin", "F2000_partial.bin", "G36C_partial.bin", "MP7R_partial.bin", "P90_partial.bin"};
// The shoulder's joint and the elbow where the sleeves' own upper arm has them.
void JointsOf(const std::vector<float>& palette, int side, float* shoulder, float* elbow) {
    const dimaarms::Draw& d = dimaarms::kDraws[dimasleeve::kSleeves];
    const float* u = &palette[dimaarms::IndexIn(d.bones, d.boneCount, side ? 119 : 46) * 12];
    for (int r = 0; r < 3; ++r) {
        const float m = side ? -1.0f : 1.0f;
        shoulder[r] = u[r * 4] * armik::kShoulder[0] * m + u[r * 4 + 1] * armik::kShoulder[1] + u[r * 4 + 2] * armik::kShoulder[2] + u[r * 4 + 3];
        elbow[r] = u[r * 4] * armik::kElbow[0] * m + u[r * 4 + 1] * armik::kElbow[1] + u[r * 4 + 2] * armik::kElbow[2] + u[r * 4 + 3];
    }
}
// An end as it's placed: its ring's points from the joint, the nearest and the furthest against the mesh at rest, and how far it lies from square to the upper arm.
struct EndShape {
    float least = 1e9f, most = 0, lean = 0;
};
EndShape ShapeOf(const std::vector<float>& placed, const std::vector<float>& palette, int side) {
    const Section& s = g_draw[dimasleeve::kSleeves];
    const dimasleeve::End end = dimasleeve::EndOf(dimasleeve::kSleeves);
    float shoulder[3], elbow[3], area[3] = {}, along[3];
    JointsOf(palette, side, shoulder, elbow);
    const float joint[3] = {side ? -armik::kShoulder[0] : armik::kShoulder[0], armik::kShoulder[1], armik::kShoulder[2]};
    EndShape shape;
    for (int i = 0; i + 2 < end.count; i += 3) {
        if (LeftCloth(end.index[i]) != (side == 0))
            continue;
        const float *a = &placed[end.index[i] * 3], *b = &placed[end.index[i + 1] * 3], *c = &placed[end.index[i + 2] * 3];
        float ab[3], ac[3], n[3];
        for (int r = 0; r < 3; ++r)
            ab[r] = b[r] - a[r], ac[r] = c[r] - a[r];
        armik::detail::Cross(ab, ac, n);
        for (int r = 0; r < 3; ++r)
            area[r] += n[r] * g_out[dimasleeve::kSleeves];
        for (int k = 0; k < 3; ++k) {
            const uint16_t v = end.index[i + k];
            float now = 0, rest = 0;
            for (int r = 0; r < 3; ++r)
                now += (placed[v * 3 + r] - shoulder[r]) * (placed[v * 3 + r] - shoulder[r]), rest += (s.v[v].p[r] - joint[r]) * (s.v[v].p[r] - joint[r]);
            shape.least = std::min(shape.least, std::sqrt(now / rest)), shape.most = std::max(shape.most, std::sqrt(now / rest));
        }
    }
    for (int r = 0; r < 3; ++r)
        along[r] = shoulder[r] - elbow[r];
    dimaview::Unit(along), dimaview::Unit(area);
    shape.lean = std::acos(std::clamp(armik::detail::Dot(along, area), -1.0f, 1.0f)) / kDeg;
    return shape;
}
void ScenesCollar(const std::string& folder) {
    using namespace dimasleeve;
    const bool word = kDefault == 1 && kMost == 2 && !CollarsInScenes(0) && !CollarsInScenes(1) && CollarsInScenes(2);
    const std::set<int> collar = {44, 80, 9, 117};
    // The sleeves' points in the colour's draw, by their place and weights, for the depth passes' copies of them.
    std::map<Corner, size_t> colour;
    const Section& s = g_draw[kSleeves];
    for (size_t i = 0; i < s.v.size(); ++i)
        if (s.used[i])
            colour[{SpotOf(s.v[i]), WeightsOf(s, s.v[i])}] = i;
    // At rest: the mesh's own lean.
    std::vector<float> rest(dimaarms::kPaletteBones * 12, 0.0f), still;
    for (int k = 0; k < dimaarms::kPaletteBones; ++k)
        rest[k * 12] = rest[k * 12 + 5] = rest[k * 12 + 10] = 1.0f;
    dimaview::Skin(s, rest.data(), still);
    const float own[2] = {ShapeOf(still, rest, 0).lean, ShapeOf(still, rest, 1).lean};
    int recordings = 0, poses = 0, others = 0, apart = 0, beside = 0, moved = 0, untouched = 0, across = 0;
    EndShape was, now;  // (over all of them: the nearest, the furthest, the most off the mesh's own lean)
    for (const char* file : kRecordings) {
        std::vector<Recorded> pictures;
        if (!ReadRecording(folder + "\\" + file, pictures))
            continue;
        ++recordings;
        for (size_t i = 0; i < pictures.size(); i += std::max<size_t>(1, pictures.size() / 120)) {
            const Recorded& picture = pictures[i];
            std::vector<float> at[3], before;
            ++poses;
            for (int d = 0; d < dimaarms::kDrawCount; ++d) {
                if (picture.palette[d].empty())
                    continue;
                std::vector<float> p = picture.palette[d];
                const bool changed = ScenePalette(d, p.data());
                if (!EndOf(d).count) {
                    untouched += !changed && p == picture.palette[d];
                    beside += changed || p != picture.palette[d];
                    continue;
                }
                const Section& z = g_draw[d];
                std::vector<float>& placed = at[d - kSleeves];
                dimaview::Skin(z, picture.palette[d].data(), before);
                dimaview::Skin(z, p.data(), placed);
                for (size_t v = 0; v < z.v.size(); ++v) {
                    if (!z.used[v])
                        continue;
                    const std::map<int, int> w = WeightsOf(z, z.v[v]);
                    const bool differs = std::memcmp(&before[v * 3], &placed[v * 3], 12) != 0;
                    if (std::any_of(w.begin(), w.end(), [&](const auto& b) { return collar.count(b.first) > 0; }))
                        moved += differs;
                    else
                        others += differs;
                }
                for (int side = 0; side < 2 && d == kSleeves; ++side) {
                    const EndShape a = ShapeOf(before, picture.palette[d], side), b = ShapeOf(placed, p, side);
                    was.least = std::min(was.least, a.least), was.most = std::max(was.most, a.most), was.lean = std::max(was.lean, std::fabs(a.lean - own[side]));
                    now.least = std::min(now.least, b.least), now.most = std::max(now.most, b.most), now.lean = std::max(now.lean, std::fabs(b.lean - own[side]));
                    across += std::fabs(a.lean - own[side]) > 15.0f || a.least < 0.7f || a.most > 1.1f;
                }
            }
            // The depth passes with the colour, every copy of a sleeve's point.
            for (int d : {kBodyDepth, kHandsDepth})
                for (size_t v = 0; !at[d - kSleeves].empty() && v < g_draw[d].v.size(); ++v) {
                    if (!g_draw[d].used[v])
                        continue;
                    const auto same = colour.find({SpotOf(g_draw[d].v[v]), WeightsOf(g_draw[d], g_draw[d].v[v])});
                    apart += same != colour.end() && std::memcmp(&at[d - kSleeves][v * 3], &at[0][same->second * 3], 12) != 0;
                }
        }
    }
    if (!recordings) {
        Skip("z12", "\"dimasleeve 2\" in the game's own poses", "no recordings of his draws in the folder");
        return;
    }
    Report("z12", "\"dimasleeve 2\" in the game's own poses: the collar's vertices alone, every other to the bit and the other draws' bones untouched; the depth passes with the colour to the bit; nothing "
                  "of it with 0 or 1",
           word && others == 0 && beside == 0 && untouched > 0 && moved > 0 && apart == 0, "%d recordings, %d poses: %d of the collar's vertices moved, %d others; %d places of the depth passes off the colour's; "
           "%d bones' blocks of the other draws as they were, %d not; the word %s", recordings, poses, moved, others, apart, untouched, beside, word ? "yes" : "NO");
    Report("z12", "... and the end as the mesh has it, where the game's own collar lays it across the arm", now.least > 0.88f && now.most < 1.05f && now.lean < 8.0f && across > poses / 10,
           "its ring's points %.2f to %.2f of their distance from the joint at rest, its lean within %.0f degrees of the mesh's (%.0f the left's, %.0f the right's); with the game's collar %.2f to %.2f, "
           "%.0f degrees, %d of %d ends off by 15 degrees or folded", now.least, now.most, now.lean, own[0], own[1], was.least, was.most, was.lean, across, poses * 2);
}

// ---- z9: the wiring ----
bool SlurpSource(const char* relative, std::string& out) {
    for (const std::string& path : {Above() + relative, std::string(relative)}) {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            continue;
        std::stringstream text;
        text << f.rdbuf();
        out.clear();
        for (char c : text.str())
            if (c != '\r')
                out += c;
        return true;
    }
    return false;
}
std::string BodyOf(const std::string& code, const char* head) {
    const size_t at = code.find(head);
    const size_t end = at == std::string::npos ? at : code.find("\n}\n", at);
    return end == std::string::npos ? std::string() : code.substr(at, end - at);
}
int Count(const std::string& text, const char* what) {
    int n = 0;
    for (size_t at = text.find(what); at != std::string::npos; at = text.find(what, at + 1))
        ++n;
    return n;
}
void Wiring() {
    std::string skin;
    if (!SlurpSource("src\\skin.cpp", skin)) {
        Skip("z9", "the wiring", "src\\skin.cpp not beside the build folder nor in the working folder");
        return;
    }
    const std::string drawn = BodyOf(skin, "bool DrawDimaArms("), hook = BodyOf(skin, "void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {"),
                      palette = BodyOf(skin, "bool DrawWithPalette("), end = BodyOf(skin, "bool DrawSleeveEnd(");
    const bool word = Count(skin, "weaponwords::WordAt(line, \"dimasleeve\")") == 1 && Count(skin, "int dimaSleeve = dimasleeve::kDefault;") == 1 &&
                      Count(skin, "g_dimaSleeve.store(dimasleeve::kDefault, std::memory_order_relaxed);") == 1 && Count(skin, "dimaSleeve = std::clamp(on, 0, dimasleeve::kMost);") == 1 &&
                      Count(skin, "if (g_dimaSleeve.exchange(dimaSleeve, std::memory_order_relaxed) != dimaSleeve)\n        Log(\"Dima's sleeves: %s\"") == 1 && dimasleeve::kDefault == 1;
    const bool ours = Count(drawn, "const bool closed = g_dimaSleeve.load(std::memory_order_relaxed) != 0;\n    if (closed)\n        dimasleeve::CollarsWithArm(draw, ") == 1 &&
                      Count(drawn, "false, 0, false, closed ? d : -1)") == 1 && Count(skin, "dimasleeve::CollarsWithArm(") == 1;
    const bool after = Count(palette, "int sleeveEnd = -1") == 1 && Count(palette, "if (sleeveEnd >= 0 && DrawSleeveEnd(which, ctx, base, sleeveEnd, hole))") == 1 &&
                       palette.find("DrawSleeveEnd(") > palette.find("        DrawGunIndexed(which, ctx, count, start, base);") &&
                       palette.find("DrawSleeveEnd(") < palette.find("ctx->VSSetConstantBuffers(slot, 1, &buffer);");
    // (... or with his body left out of the ending's picture, dimabody.h: dimabodytest has that; nor with nothing of him drawn.)
    const size_t theirs = hook.find("if (dimaDraw >= 0 && bodyOut != DimaOut::kAll && (bodyOut == DimaOut::kBody || g_dimaSleeve.load(std::memory_order_relaxed)) &&\n            "
                                    "DrawSleeveEnd(which, ctx, base, dimaDraw, nullptr))");
    const bool games = theirs != std::string::npos && Count(hook, "DrawSleeveEnd(") == 1 &&
                       hook.rfind("        if (bodyOut == DimaOut::kNone)\n            g_origDrawIndexed[which](ctx, count, start, base);\n        else if (bodyOut == DimaOut::kBody)\n", theirs) !=
                           std::string::npos;
    // The colour from its own points by their own numbers, the depth passes from that draw's vertices; what the game had bound put back after the draw.
    const size_t owns = end.find("ctx->IASetVertexBuffers(0, 1, &s_points, &size, &zero);"), done = end.find("g_origDrawIndexed[which](ctx, static_cast<UINT>(end.count), 0, base);"),
                 back = end.find("ctx->IASetVertexBuffers(0, 1, &vertices, &stride, &first);");
    const bool buffers = Count(end, "if (!s_points || !s_ends[dimasleeve::kSleeves] || !s_ends[dimasleeve::kBodyDepth] || !s_ends[dimasleeve::kHandsDepth])") == 1 &&
                         Count(end, "const dimasleeve::End end = dimasleeve::DrawnAfter(dimaDraw);") == 1 && Count(end, "const dimasleeve::End e = dimasleeve::DrawnAfter(d);") == 1 &&
                         Count(end, "data{e.index, 0, 0}") == 1 && Count(end, "data{dimasleeve::kEndPoints, 0, 0}") == 1 &&
                         Count(end, "const bool own = dimaDraw == dimasleeve::kSleeves;") == 1 && Count(end, "    if (own) {\n") == 2 && owns != std::string::npos && owns < done && done < back &&
                         back != std::string::npos && Count(end, "ctx->IASetIndexBuffer(indices, format, offset);") == 1;
    Report("z9", "the wiring: the word alone, off without a line or a file, said when it changes; the collar and the triangles only behind it, after the mod's draws with their bones and after the "
                 "game's with its own; all its buffers or none, the colour's from its own points, the game's vertices and indices put back",
           word && ours && after && games && buffers, "word %s, the mod's draws %s, with their bones %s, the game's draws %s, buffers %s", word ? "yes" : "NO", ours ? "yes" : "NO", after ? "yes" : "NO",
           games ? "yes" : "NO", buffers ? "yes" : "NO");
    // "dimasleeve 2": the game's draws with the mod's copy of their own bones.
    const size_t at = skin.find("class CollarsInScene {"), ends = at == std::string::npos ? at : skin.find("\n};\n", at);
    const std::string scene = ends == std::string::npos ? std::string() : skin.substr(at, ends - at);
    const bool behind = Count(scene, "    CollarsInScene(int which, ID3D11DeviceContext* ctx, int dimaDraw) {\n        if (dimaDraw < 0 || !dimasleeve::CollarsInScenes(g_dimaSleeve.load(std::memory_order_relaxed)) || "
                                     "!dimasleeve::EndOf(dimaDraw).count)\n            return;\n") == 1;
    const bool bones = Count(scene, "u.resource && u.bytes.size() == kGloveUploadSize ? BoundSlot(ctx, u.resource) : -1;\n        if (slot < 0) {") == 1 && Count(scene, "t_scene = u.bytes;") == 1 &&
                       Count(scene, "if (!dimasleeve::ScenePalette(dimaDraw, reinterpret_cast<float*>(t_scene.data())))\n            return;") == 1 && Count(skin, "dimasleeve::ScenePalette(") == 1;
    const bool copy = Count(scene, "Map[") == 1 && Count(scene, "FAILED(g_origMap[which](ctx, own, 0, D3D11_MAP_WRITE_DISCARD, 0, &mapped))") == 1 && Count(scene, "std::memcpy(") == 1 &&
                      Count(scene, "std::memcpy(mapped.pData, t_scene.data(), kGloveUploadSize);") == 1;
    const bool back2 = Count(scene, "~CollarsInScene() { PutBack(); }") == 1 && Count(scene, "if (m_ctx)\n            m_ctx->VSSetConstantBuffers(m_slot, 1, &m_game);\n        m_ctx = nullptr;") == 1;
    const size_t body = hook.find("const DimaOut bodyOut = "), put = hook.find("        CollarsInScene collars(which, ctx, bodyOut == DimaOut::kAll ? -1 : dimaDraw);"), gone = hook.find("        collars.PutBack();\n");
    const bool order = body != std::string::npos && body < put && put < hook.find("        if (bodyOut == DimaOut::kNone)\n") && theirs < gone && gone != std::string::npos && gone < hook.find("HostLying(which, ctx);", gone) &&
                       Count(skin, "CollarsInScene collars(") == 1 && hook.substr(gone, 120).find("HostLying(which, ctx);") != std::string::npos;
    Report("z9", "... \"dimasleeve 2\": only behind it, only his draws with the sleeves the game poses, from the bones sent for that very draw; the mod's own buffer written, never the game's; bound for that draw and "
                 "its ends alone, the game's put back",
           behind && bones && copy && back2 && order, "behind the word %s, that draw's bones %s, a copy %s, put back %s, in its place %s", behind ? "yes" : "NO", bones ? "yes" : "NO", copy ? "yes" : "NO",
           back2 ? "yes" : "NO", order ? "yes" : "NO");
}

// ---- The pictures ----
// His sleeves, gloves and fingers with those bones (by dimaarms::DrawOf's number). fixed: their ends closed; meshPlaces: the ends with the mesh's own places on the
// texture and the edge not drawn again, as first built.
void DrawWith(dimaview::Lit& pic, const Eye& eye, const std::vector<float>* palette, bool fixed, bool meshPlaces = false) {
    static const float kColours[3][3] = {{120, 150, 95}, {70, 72, 78}, {225, 175, 140}};
    static const float kLighter[3] = {2.6f, 2.6f, 2.6f};  // (his texture is dark: the game's light is stronger than this one)
    const dimaview::Texture* texture = g_texture.w ? &g_texture : nullptr;
    const int draws[3] = {dimasleeve::kSleeves, 1, 2};
    for (int k = 0; k < 3; ++k) {
        const Section& s = g_draw[draws[k]];
        const std::vector<float>& p = palette[draws[k]];
        if (p.empty())
            continue;
        std::vector<float> at, normal;
        dimaview::Skin(s, p.data(), at);
        dimaview::SkinNormals(s, p.data(), normal);
        float places[3][2];
        const float* colour = texture ? kLighter : kColours[k];
        // (The left sleeve's edge, which the game draws over the same triangles of the sleeve at the same depth: here first, since an equal depth stays.)
        if (const dimasleeve::End all = dimasleeve::DrawnAfter(draws[k]); fixed && !meshPlaces && k == 0)
            for (int i = dimasleeve::kColourEndCount; i + 2 < all.count; i += 3) {
                uint16_t t[3];
                for (int c = 0; c < 3; ++c) {
                    t[c] = dimasleeve::kEndPointOf[all.index[i + c]];
                    for (int r = 0; r < 2; ++r)
                        places[c][r] = PointOfEnd(all.index[i + c]).uv[r];
                }
                dimaview::LitTriangle(pic, eye, at, normal, t, g_out[draws[k]], colour, texture, places);
            }
        for (size_t i = 0; i + 2 < s.index.size(); i += 3) {
            for (int c = 0; c < 3; ++c)
                places[c][0] = s.v[s.index[i + c]].uv[0], places[c][1] = s.v[s.index[i + c]].uv[1];
            dimaview::LitTriangle(pic, eye, at, normal, &s.index[i], g_out[draws[k]], colour, texture, places);
        }
        if (const dimasleeve::End end = dimasleeve::EndOf(draws[k]); fixed)
            for (int i = 0; i + 2 < end.count; i += 3) {
                for (int c = 0; c < 3; ++c)
                    for (int r = 0; r < 2; ++r)
                        places[c][r] = meshPlaces || k ? s.v[end.index[i + c]].uv[r] : PointOfEnd(dimasleeve::kEndIndices.index[i + c]).uv[r];
                dimaview::LitTriangle(pic, eye, at, normal, end.index + i, g_out[draws[k]], colour, texture, places);
            }
    }
}
void DrawTo(dimaview::Lit& pic, const Eye& eye, const Pose& pose, bool fixed, bool meshPlaces = false) {
    std::vector<float> palette[dimaarms::kDrawCount];
    for (int d : {1, 2, dimasleeve::kSleeves})
        palette[d] = PaletteOf(d, pose, fixed);
    DrawWith(pic, eye, palette, fixed, meshPlaces);
}
// An eye looking onto a shoulder's end: from 34 cm past the joint on the upper arm's line, or from as far below and behind.
Eye OntoEnd(const Pose& pose, int side, bool below) {
    const Arm& a = pose.arm[side];
    const float* u = a.m[kUpperArm];
    float back[3], at[3], right[3], up[3];
    const float world[3] = {0, 1, 0};
    for (int r = 0; r < 3; ++r)
        back[r] = a.shoulder[r] - (u[r * 4] * (side ? -armik::kElbow[0] : armik::kElbow[0]) + u[r * 4 + 1] * armik::kElbow[1] + u[r * 4 + 2] * armik::kElbow[2] + u[r * 4 + 3]);
    dimaview::Unit(back);
    if (below)
        back[1] -= 0.7f, dimaview::Unit(back);
    armik::detail::Cross(world, back, right);
    dimaview::Unit(right);
    armik::detail::Cross(back, right, up);
    Eye e;
    for (int r = 0; r < 3; ++r) {
        at[r] = a.shoulder[r] + back[r] * 0.34f;
        e.view[r] = right[r], e.view[4 + r] = up[r], e.view[8 + r] = back[r];
    }
    for (int r = 0; r < 3; ++r)
        e.view[r * 4 + 3] = -(e.view[r * 4] * at[0] + e.view[r * 4 + 1] * at[1] + e.view[r * 4 + 2] * at[2]);
    e.tangent = std::tan(26 * kDeg);
    return e;
}
void Pictures(const std::string& folder) {
    struct Hold {
        const char* file;
        float wrist[2][3];
    };
    const Hold holds[] = {
        {"rifle", {{-0.02f, -0.22f, -0.42f}, {0.12f, -0.24f, -0.12f}}},      // a rifle held at the chest
        {"reload", {{0.02f, -0.30f, -0.28f}, {0.12f, -0.24f, -0.12f}}},      // the left at the magazine
        {"left_far", {{-0.10f, -0.30f, -0.78f}, {0.12f, -0.24f, -0.12f}}},   // the left far ahead, as the shell's push was filmed
        {"both_far", {{-0.15f, -0.25f, -0.80f}, {0.15f, -0.25f, -0.80f}}},   // both far ahead
        {"raised", {{-0.25f, 0.20f, -0.45f}, {0.25f, 0.20f, -0.45f}}},       // both raised
        {"aside", {{-0.60f, -0.15f, -0.25f}, {0.60f, -0.15f, -0.25f}}},      // both out to the sides
    };
    const bool cloth = g_texture.w != 0;
    const auto tile = [&](const Eye& eye, const Pose& pose, bool fixed, bool meshPlaces) {
        dimaview::Lit pic(cloth ? 960 : 480);
        DrawTo(pic, eye, pose, fixed, meshPlaces);
        return cloth ? dimaview::Halved(pic) : pic;
    };
    const float pitches[] = {0, 45, 60, 85};
    for (const Hold& hold : holds) {
        const Pose pose = Place(hold.wrist);
        dimaview::Sheet sheet(480, 4, 2);
        for (int f = 0; f < 2; ++f)
            for (int p = 0; p < 4; ++p)
                sheet.Put(p, f, tile(EyeAt(pitches[p], 0, -1), pose, f == 1, false));
        const std::string path = folder + "\\dimasleeve_" + hold.file + (cloth ? "_cloth" : "") + ".png";
        std::printf("     %s: %s (the left eye, the head down 0, 45, 60, 85 degrees; above as today, below with the fix; the left's shoulder brought along %.2f m, the right's %.2f)\n",
                    sheet.Save(path) ? "written" : "NOT written", path.c_str(), pose.arm[0].brought, pose.arm[1].brought);
    }
    if (!cloth)
        return;
    const Pose pose = Place(holds[3].wrist);
    dimaview::Sheet sheet(480, 4, 2);
    for (int f = 0; f < 2; ++f)
        for (int p = 0; p < 4; ++p)
            sheet.Put(p, f, tile(OntoEnd(pose, p / 2, p % 2 == 1), pose, true, f == 0));
    const std::string path = folder + "\\dimasleeve_ends_cloth.png";
    std::printf("     %s: %s (onto the left's end, from below and behind it, the same of the right's; above with the mesh's own places on the texture, below with the end's)\n",
                sheet.Save(path) ? "written" : "NOT written", path.c_str());
}

// Both ends in the game's own poses, from over either shoulder, as its camera stands in the railing fight.
void ScenePictures(const std::string& folder, const std::string& survey) {
    struct Shot {
        const char *recording, *name;
        int ms;
    };
    const Shot shots[] = {{kRecordings[0], "ending_a", 3500}, {kRecordings[0], "ending_b", 5500}, {kRecordings[0], "ending_c", 7400}, {kRecordings[0], "ending_d", 8200},
                          {kRecordings[1], "asval_a", 2000},  {kRecordings[1], "asval_b", 3500}};
    for (const Shot& shot : shots) {
        std::vector<Recorded> pictures;
        if (!ReadRecording(survey + "\\" + shot.recording, pictures))
            continue;
        const auto found = std::find_if(pictures.begin(), pictures.end(), [&](const Recorded& r) { return r.ms >= shot.ms; });
        const Recorded& picture = found == pictures.end() ? pictures.back() : *found;
        dimaview::Sheet sheet(480, 4, 3);
        for (int word = 0; word <= dimasleeve::kMost; ++word) {
            std::vector<float> palette[dimaarms::kDrawCount];
            for (int d = 0; d < dimaarms::kDrawCount; ++d) {
                palette[d] = picture.palette[d];
                if (dimasleeve::CollarsInScenes(word) && !palette[d].empty())
                    dimasleeve::ScenePalette(d, palette[d].data());
            }
            for (int v = 0; v < 4; ++v) {
                const int side = v / 2;
                float shoulder[3], elbow[3], other[3], unused[3], in[3], along[3], from[3], to[3];
                JointsOf(picture.palette[dimasleeve::kSleeves], side, shoulder, elbow), JointsOf(picture.palette[dimasleeve::kSleeves], 1 - side, other, unused);
                for (int r = 0; r < 3; ++r)
                    in[r] = other[r] - shoulder[r], along[r] = elbow[r] - shoulder[r];
                dimaview::Unit(in), dimaview::Unit(along);
                for (int r = 0; r < 3; ++r)
                    from[r] = shoulder[r] + in[r] * 0.16f - along[r] * (v % 2 ? 0.30f : 0.18f) + (r == 1 ? 0.20f : 0.0f), to[r] = shoulder[r] + along[r] * 0.08f;
                Eye eye = LookAt(from, to);
                eye.tangent = std::tan(36 * kDeg);
                dimaview::Lit pic(960);
                DrawWith(pic, eye, palette, word > 0);
                sheet.Put(v, word, dimaview::Halved(pic));
            }
        }
        const std::string path = folder + "\\dimasleeve_scene_" + shot.name + ".png";
        std::printf("     %s: %s (the game's own pose %.1f s into %s: over the left shoulder near and further off, over the right; as today, with \"dimasleeve 1\", with \"dimasleeve 2\")\n",
                    sheet.Save(path) ? "written" : "NOT written", path.c_str(), picture.ms / 1000.0, shot.recording);
    }
}

}  // namespace

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    std::string survey = "build\\survey", pictures;
    bool grid = false;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "draw") == 0 && i + 1 < argc)
            pictures = argv[++i];
        else if (std::strcmp(argv[i], "texture") == 0 && i + 1 < argc) {
            if (!dimaview::LoadBmp(argv[++i], g_texture))
                std::printf("     no texture in %s: drawn in plain colours\n", argv[i]);
        } else if (std::strcmp(argv[i], "grid") == 0)
            grid = true;
        else
            survey = argv[i];
    const bool mesh = LoadMesh();
    if (!mesh) {
        Skip("z1-8, z10-12", "his mesh", "no build\\gamemesh\\arms1p_rus_mesh beside the build folder nor in the working folder");
    } else {
        TrianglesOnMesh();
        DepthPasses();
        CollarMoves();
        CollarNumbers();
        if (grid)
            Grid({{-45, 0, 45}, {-75, -50, -25, 0, 25, 50, 75}, {-80, -60, -40, -20, 0, 20, 40, 60}, {0.18f, 0.30f, 0.42f, 0.54f, 0.62f, 0.70f, 0.83f}, {0, 15, 30, 45, 60, 75, 85}, {-40, 0, 40}, 120}, true);
        else
            Grid({{-30, 30}, {-60, -20, 20, 60}, {-80, -45, -10, 25, 60}, {0.20f, 0.45f, 0.62f, 0.83f}, {0, 20, 40, 55, 70, 85}, {-25, 25}, 90}, false);
        NoLimit();
        GamePoses(survey);
        ScenesCollar(survey);
        if (!pictures.empty())
            Pictures(pictures), ScenePictures(pictures, survey);
    }
    Wiring();
    if (mesh) {
        EndsOnTheirCloth();
        OnTheGamesTexture();
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
