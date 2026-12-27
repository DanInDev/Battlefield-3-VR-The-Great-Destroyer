// The MP7's extended magazine by hand (src/mp7xrows.h) on the two magazines' own meshes and the gloves' (tools/handinmesh.h), without the game. PASS,
// FAIL, or SKIP with what makes the missing file; the exit code is the number failed. Reads only.
//   X1  the rows: the regular magazine's block but for its grab and its hold; a turn and a move; the grab 7.4 cm further down the grip's rake
//   X2  the seat: the game's own extended magazine in build\survey\MP7X_partial.bin and MP7X_empty.bin where the regular one is in MP7R_*.bin (0.2 mm,
//       0.05 degrees), its count 41 full; its push home from the same mouth (8.8 cm down against 9.1, tilted 8 degrees against 10) as kMp7WayOn has it
//   X3  the hand on it, the Marines' gloves and Dima's, the left and the right itself: its skin in the magazine or the magazine in it 1.5 mm at the most;
//       the thumb, the index, the middle finger and the palm as near it as they are to the regular one in the hand the owner liked (3 mm)
//   X4  the gun over the magazine's whole way off and on (kWay's rows, the hand and the magazine moved together): 1.5 mm at the most in the hand
//   X6  drawn out by hand (heldtest 1's pull, 16 cm down, its base swung forward as a wrist does), through handmag.cpp: free, in together mode's block
//   X5  skin.cpp's, loose.cpp's and ammo.cpp's lines that carry it
// Usage: mp7xtest [build folder [src folder]]
//        mp7xtest --fit [build folder]   (fits the hold from the regular one's, prints it as magposes/mp7x.h has it)
//        mp7xtest --draw <out.bmp> [build folder]   (the hand on it, eight views: the Marines' left and right, from the left, the right, below, behind)

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <thread>
#include <vector>

#include "../src/mp7xrows.h"
#include "handinmesh.h"
#include "streetrec.h"

namespace {

using namespace streetrec;
using mp7rows::kMagRest;
using mp7rows::kMagSeat;

const char* const kGlove[2] = {"the Marines' gloves", "Dima's"};

// One of the game's draws as gamesounds --mesh wrote it, its magazine's vertices put on the frame by seat, the rounds' by theirs.
bool Load(const std::string& dir, int count, int start, const float* seat, meshdump::Mesh& to) {
    meshdump::Mesh m;
    if (!meshdump::LoadDraw(dir + "\\gamemesh\\mp7_1p_mesh", count, 0, {}, m, -1, 0, start))
        return false;
    const int first = static_cast<int>(to.pos.size() / 3);
    for (size_t v = 0; v + 2 < m.pos.size(); v += 3) {
        float p[3];
        meshdump::Apply(seat, &m.pos[v], p);
        to.pos.insert(to.pos.end(), p, p + 3);
    }
    for (int t : m.tris)
        to.tris.push_back(first + t);
    return true;
}
// The body at its bones' rests: its dump's palette is the identity (gamesounds --mesh), each vertex put by its own bone's rest.
bool LoadBody(const std::string& dir, meshdump::Mesh& m) {
    if (!meshdump::LoadDraw(dir + "\\gamemesh\\mp7_1p_mesh", mp7rows::kBody, 0, {}, m, -1, 0, mp7rows::kBodyStart))
        return false;
    for (size_t v = 0; v * 3 + 2 < m.pos.size(); ++v) {
        float* p = &m.pos[v * 3];
        const int b = m.part[v];
        if (b == mp7rows::kStockBone) {
            float q[3];
            meshdump::Apply(mp7rows::kStockRest, p, q);
            std::memcpy(p, q, sizeof(q));
        } else if (b == mp7rows::kHandleBone || b == mp7rows::kTriggerBone) {
            for (int k = 0; k < 3; ++k)
                p[k] += b == mp7rows::kHandleBone ? mp7rows::kHandleRest[k] : mp7rows::kTriggerRest[k];
        }
    }
    return true;
}

struct World {
    handinmesh::Glove gloves[2][2];  // [glove][left, right]
    bool have[2] = {};
    handinmesh::Piece regular, extended, body;
    meshdump::Mesh extendedMesh, regularMesh;
    bool mags = false, gun = false;
} g;

void LoadAll(const std::string& dir) {
    g.have[0] = handinmesh::LoadMarines(dir, g.gloves[0][0]) && handinmesh::LoadMarines(dir, g.gloves[0][1], true);
    for (const std::string& build : {dir, std::string("build")}) {  // (his may be in the working folder's own build)
        const std::string his = build + "\\gamemesh\\arms1p_rus_mesh";
        if (!g.have[1])
            g.have[1] = handinmesh::LoadDimas(his, g.gloves[1][0]) && handinmesh::LoadDimas(his, g.gloves[1][1], true);
    }
    g.mags = Load(dir, mp7rows::kMagCount, mp7rows::kMagStart, kMagSeat, g.regularMesh) && Load(dir, mp7rows::kExtMagCount, mp7rows::kExtMagStart, kMagSeat, g.extendedMesh);
    if (g.mags)
        g.regular = handinmesh::PieceOf(g.regularMesh), g.extended = handinmesh::PieceOf(g.extendedMesh);
    meshdump::Mesh body;
    g.gun = LoadBody(dir, body);
    if (g.gun)
        g.body = handinmesh::PieceOf(body);
}

constexpr float kStill[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

// How each of the four hands lies on a magazine with that hold (the regular one's fingers), step mm apart.
struct Four {
    handinmesh::Depth on[2][2];
};
Four On(const handinmesh::Piece& magazine, const float* hold, float step, float reach) {
    Four out;
    std::vector<std::thread> threads;
    for (int glove = 0; glove < 2; ++glove)
        for (int side = 0; side < 2; ++side)
            if (g.have[glove])
                threads.emplace_back([&, glove, side] {
                    const handinmesh::Posed hand = handinmesh::Pose(g.gloves[glove][side], magposes::kMp7Fingers, hold, side == 1);
                    out.on[glove][side] = handinmesh::Between(hand, magazine, kStill, step, reach);
                });
    for (std::thread& t : threads)
        t.join();
    return out;
}

// ---- The fit ----
// The start: the regular one's hold with this base brought to where that one's is in the hand (the bases' back lower corners and their back edges' slopes
// from the meshes' slices: 9.5 degrees). Then a search over the six numbers of a move of the magazine in the hand: nothing deeper than 0.9 mm, each
// finger as near as on the regular one.
void MovedHold(const float* hold, const float* about, const float x[6], float* out) {  // x: mm, degrees; the gun's frame moved by it before the hold
    const float a = x[3] * kDegree, b = x[4] * kDegree, c = x[5] * kDegree;
    const float rx[12] = {1, 0, 0, 0, 0, std::cos(a), -std::sin(a), 0, 0, std::sin(a), std::cos(a), 0};
    const float ry[12] = {std::cos(b), 0, std::sin(b), 0, 0, 1, 0, 0, -std::sin(b), 0, std::cos(b), 0};
    const float rz[12] = {std::cos(c), -std::sin(c), 0, 0, std::sin(c), std::cos(c), 0, 0, 0, 0, 1, 0};
    float t[12], r[12], from[12] = {1, 0, 0, -about[0], 0, 1, 0, -about[1], 0, 0, 1, -about[2]}, m[12];
    Compose(ry, rx, t), Compose(rz, t, r), Compose(r, from, m);
    for (int i = 0; i < 3; ++i)
        m[i * 4 + 3] += about[i] + x[i] * 0.001f;
    Compose(hold, m, out);
}
float Cost(const Four& now, const Four& was) {
    float cost = 0.0f;
    for (int gl = 0; gl < 2; ++gl)
        for (int s = 0; s < 2; ++s) {
            if (!g.have[gl])
                continue;
            const handinmesh::Depth &n = now.on[gl][s], &w = was.on[gl][s];
            for (int p = 0; p < 7; ++p) {
                const float deep = std::max(0.0f, std::max(n.skin[p], n.gun[p]) * 1000.0f - 0.9f);
                cost += 40.0f * deep * deep;
            }
            for (int p : {0, 1, 2, 5}) {
                const float d = (n.off[p] - w.off[p]) * 1000.0f;
                const float past = std::max(0.0f, std::fabs(d) - 2.0f);
                cost += d * d + 6.0f * past * past;
            }
        }
    return cost;
}
int Fit(const std::string& dir) {
    LoadAll(dir);
    if (!g.mags || !g.have[0] || !g.have[1]) {
        std::printf("the meshes or the gloves aren't in %s\n", dir.c_str());
        return 1;
    }
    const Four was = On(g.regular, magposes::kMp7Hold, 0.003f, 0.03f);
    float start[12], best[12];
    // The bases on the frame: the regular one's middle, this one's brought onto it.
    float x[6] = {0, (mp7rows::kGrab[1] - mp7xrows::kGrab[1]) * 1000.0f, (mp7rows::kGrab[2] - mp7xrows::kGrab[2]) * 1000.0f, 0, 0, 0};
    float cost = 1e9f;
    for (float lean : {-12.0f, -9.0f, -6.0f, -3.0f, 0.0f, 3.0f, 6.0f, 9.0f, 12.0f})
        for (float z : {-6.0f, 0.0f, 6.0f}) {
            float y[6];
            std::memcpy(y, x, sizeof(y));
            y[2] += z, y[3] = lean;
            MovedHold(magposes::kMp7Hold, mp7xrows::kGrab, y, start);
            const float c = Cost(On(g.extended, start, 0.004f, 0.03f), was);
            std::printf("lean %.0f z %.0f: %.1f\n", lean, z, c);
            if (c < cost)
                cost = c, std::memcpy(best, y, sizeof(best) / 2);
        }
    std::memcpy(x, best, sizeof(x));
    float stride[6] = {2, 2, 2, 4, 4, 4};
    for (int round = 0; round < 40 && stride[0] > 0.05f; ++round) {
        bool any = false;
        for (int k = 0; k < 6; ++k)
            for (float s : {1.0f, -1.0f}) {
                float y[6];
                std::memcpy(y, x, sizeof(y));
                y[k] += s * stride[k];
                MovedHold(magposes::kMp7Hold, mp7xrows::kGrab, y, start);
                const float c = Cost(On(g.extended, start, 0.003f, 0.03f), was);
                if (c < cost - 0.01f) {
                    cost = c, std::memcpy(x, y, sizeof(x)), any = true;
                    break;
                }
            }
        std::printf("round %d: %.2f  (%.2f %.2f %.2f mm, %.2f %.2f %.2f degrees)\n", round, cost, x[0], x[1], x[2], x[3], x[4], x[5]);
        std::fflush(stdout);
        if (!any)
            for (float& s : stride)
                s *= 0.5f;
    }
    MovedHold(magposes::kMp7Hold, mp7xrows::kGrab, x, best);
    std::printf("inline constexpr float kMp7xHold[12] = {");
    for (int i = 0; i < 12; ++i)
        std::printf("%s%.5ff", i ? ", " : "", best[i]);
    std::printf("};\n");
    for (const auto& [name, four] : {std::pair<const char*, Four>{"regular", was}, {"extended", On(g.extended, best, 0.001f, 0.03f)}})
        for (int gl = 0; gl < 2; ++gl)
            for (int s = 0; s < 2; ++s) {
                std::printf("%s %s %s:", name, kGlove[gl], s ? "right" : "left");
                for (int p = 0; p < 7; ++p)
                    std::printf(" %s in %.2f/%.2f off %.1f;", handinmesh::kPartName[p], four.on[gl][s].skin[p] * 1000, four.on[gl][s].gun[p] * 1000, four.on[gl][s].off[p] * 1000);
                std::printf("\n");
            }
    return 0;
}

// ---- The picture: a plain depth-tested, lit drawing, eight views ----
int Draw(const char* out, const std::string& dir) {
    LoadAll(dir);
    if (!g.mags || !g.have[0])
        return 1;
    constexpr int kSide = 520, kWide = kSide * 4, kHigh = kSide * 4;
    std::vector<float> depth(static_cast<size_t>(kWide) * kHigh, 1e9f);
    std::vector<uint8_t> image(static_cast<size_t>(kWide) * kHigh * 3, 235);
    // The views' axes: right, up on the picture; forward into it.
    const float axes[4][3][3] = {{{0, 0, 1}, {0, 1, 0}, {-1, 0, 0}}, {{0, 0, -1}, {0, 1, 0}, {1, 0, 0}}, {{-1, 0, 0}, {0, 0, 1}, {0, 1, 0}}, {{-1, 0, 0}, {0, 1, 0}, {0, 0, 1}}};
    const auto triangle = [&](int col, int row, int view, const float* middle, const float* t, const float colour[3]) {
        float s[3][3];
        for (int v = 0; v < 3; ++v)
            for (int k = 0; k < 3; ++k) {
                s[v][k] = 0;
                for (int i = 0; i < 3; ++i)
                    s[v][k] += axes[view][k][i] * (t[v * 3 + i] - middle[i]);
            }
        for (auto& p : s)
            p[0] = kSide * 0.5f + p[0] * 2300.0f, p[1] = kSide * 0.5f - p[1] * 2300.0f;
        float e1[3], e2[3], n[3];
        handinmesh::Less(t + 3, t, e1), handinmesh::Less(t + 6, t, e2);
        meshdump::Cross(e1, e2, n), meshdump::Normalize(n);
        float light = 0.0f;
        for (int i = 0; i < 3; ++i)
            light += n[i] * axes[view][2][i];
        light = 0.35f + 0.6f * std::fabs(light);
        const float area = (s[1][0] - s[0][0]) * (s[2][1] - s[0][1]) - (s[2][0] - s[0][0]) * (s[1][1] - s[0][1]);
        if (std::fabs(area) < 1e-6f)
            return;
        const int x0 = std::max(0, static_cast<int>(std::min({s[0][0], s[1][0], s[2][0]}))), x1 = std::min(kSide - 1, static_cast<int>(std::max({s[0][0], s[1][0], s[2][0]})) + 1);
        const int y0 = std::max(0, static_cast<int>(std::min({s[0][1], s[1][1], s[2][1]}))), y1 = std::min(kSide - 1, static_cast<int>(std::max({s[0][1], s[1][1], s[2][1]})) + 1);
        for (int y = y0; y <= y1; ++y)
            for (int x = x0; x <= x1; ++x) {
                const float a = ((s[1][0] - x) * (s[2][1] - y) - (s[2][0] - x) * (s[1][1] - y)) / area, b = ((s[2][0] - x) * (s[0][1] - y) - (s[0][0] - x) * (s[2][1] - y)) / area, c = 1 - a - b;
                if (a < 0 || b < 0 || c < 0)
                    continue;
                const float z = a * s[0][2] + b * s[1][2] + c * s[2][2];
                const size_t at = static_cast<size_t>(row * kSide + y) * kWide + col * kSide + x;
                if (z < depth[at]) {
                    depth[at] = z;
                    for (int k = 0; k < 3; ++k)
                        image[at * 3 + k] = static_cast<uint8_t>(255.0f * colour[2 - k] * light);
                }
            }
    };
    const float skin[3] = {0.80f, 0.62f, 0.45f}, thumb[3] = {0.85f, 0.45f, 0.40f}, metal[3] = {0.45f, 0.55f, 0.75f};
    for (int row = 0; row < 4; ++row) {  // the regular one's left and right, then the extended one's
        const bool ext = row >= 2;
        const int side = row % 2;
        const handinmesh::Posed hand = handinmesh::Pose(g.gloves[0][side], magposes::kMp7Fingers, ext ? magposes::kMp7xHold : magposes::kMp7Hold, side == 1);
        const handinmesh::Piece& mag = ext ? g.extended : g.regular;
        const float* grab = ext ? mp7xrows::kGrab : mp7rows::kGrab;
        for (int view = 0; view < 4; ++view) {
            for (size_t t = 0; t < mag.all.Count(); ++t)
                triangle(view, row, view, grab, mag.all.Tri(t), metal);
            for (size_t t = 0; t < hand.all.Count(); ++t)
                if (hand.all.label[t] < handinmesh::kShut)
                    triangle(view, row, view, grab, hand.all.Tri(t), hand.all.label[t] == 0 ? thumb : skin);
        }
    }
    BITMAPFILEHEADER f{0x4D42, static_cast<DWORD>(54 + image.size()), 0, 0, 54};
    BITMAPINFOHEADER h{40, kWide, -kHigh, 1, 24, BI_RGB, 0, 0, 0, 0, 0};
    FILE* file = nullptr;
    if (fopen_s(&file, out, "wb") || !file)
        return 1;
    std::fwrite(&f, 14, 1, file), std::fwrite(&h, 40, 1, file), std::fwrite(image.data(), 1, image.size(), file);
    std::fclose(file);
    return 0;
}

// ---------------------------------------------------------------- the checks

void X1() {
    const handmag::Gun &a = mp7rows::kMag, &b = mp7xrows::kMag;
    const float moved = Distance(a.grab, b.grab);
    const bool same = a.fingers == b.fingers && a.way == b.way && a.mouth == b.mouth && a.button == b.button && a.noKnock == b.noKnock && a.seatChambers == b.seatChambers &&
                      !std::memcmp(a.top, b.top, 12) && !std::memcmp(a.hook, b.hook, 12) && !std::memcmp(a.lever, b.lever, 12) && !std::memcmp(a.paddle, b.paddle, 12) &&
                      a.leverHold == b.leverHold && a.rightLever[0].hold == b.rightLever[0].hold;
    const bool rigid = std::fabs(Determinant(b.hold) - 1.0f) < 1e-3f && OffTurn(b.hold) < 1e-3f;
    char what[300];
    std::snprintf(what, sizeof(what), "the regular magazine's block but for its grab and its hold %d; the hold rigid %d; the grab %.1f mm further down (74.2 the boxes')", same, rigid, moved * 1000.0f);
    Check(same && rigid && std::fabs(moved - (mp7rows::kBoxMin[1] - mp7rows::kExtBoxMin[1])) < 0.002f, "X1", what);
}

// A recording's magazine on the frame: its seat (the median-like first still frame), its fullest count, its last place before home.
struct Seen {
    bool ok = false;
    float seat[12] = {};
    int fullest = 0;
    float mouthDown = 0.0f, mouthTurn = 0.0f;  // the lowest it waits at the mouth in the last 0.25 s before it's home, its turn there
};
Seen Read(const std::string& path, int count, int start) {
    Seen s;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f)
        return s;
    dimagloves::Record r;
    float frame[12] = {};
    int frameNo = -1, home = -1;
    struct At { int ms; float on[12]; };
    std::vector<At> way;
    while (dimagloves::Read(f, r)) {
        if (r.head[0] == static_cast<int>(mp7rows::kBody) && r.head[3] == 0 && r.head[7] >= 4)
            std::memcpy(frame, &r.bones[mp7rows::kFrameBone * 12], sizeof(frame)), frameNo = r.head[1];
        else if (r.head[0] == count && r.head[3] == start && r.head[1] == frameNo) {
            At at{r.head[6], {}};
            Relative(frame, r.bones.data(), at.on);
            if (!s.ok)
                std::memcpy(s.seat, at.on, sizeof(s.seat)), s.ok = true;
            s.fullest = std::max(s.fullest, r.head[4]);
            way.push_back(at);
        }
    }
    std::fclose(f);
    for (size_t i = 1; i < way.size(); ++i)  // home: the last time it comes onto its seat from away
        if (PlaceApart(way[i].on, s.seat) < 0.001f && PlaceApart(way[i - 1].on, s.seat) >= 0.001f)
            home = static_cast<int>(i);
    for (int i = home; i >= 0 && way[static_cast<size_t>(home)].ms - way[static_cast<size_t>(i)].ms <= 250; --i) {
        const float down = PlaceApart(way[static_cast<size_t>(i)].on, s.seat);
        if (down < 0.1f && down > s.mouthDown)
            s.mouthDown = down, s.mouthTurn = TurnBetween(s.seat, way[static_cast<size_t>(i)].on) / kDegree;
    }
    return s;
}
void X2(const std::string& dir) {
    for (const char* reload : {"partial", "empty"}) {
        const std::string r = dir + "\\survey\\MP7R_" + reload + ".bin", x = dir + "\\survey\\MP7X_" + reload + ".bin";
        const Seen a = Read(r, mp7rows::kMagCount, mp7rows::kMagStart), b = Read(x, mp7rows::kExtMagCount, mp7rows::kExtMagStart);
        if (!a.ok || !b.ok) {
            Skip("X2", "no recording " + (a.ok ? x : r) + " (the main checkout's build\\survey: docs/research/street-guns.md 4.10)");
            continue;
        }
        const float apart = PlaceApart(a.seat, b.seat) * 1000.0f, turn = TurnBetween(a.seat, b.seat) / kDegree, rows = PlaceApart(b.seat, kMagSeat) * 1000.0f;
        char what[400];
        std::snprintf(what, sizeof(what), "%s: the extended one's seat %.2f mm and %.3f degrees off the regular one's, %.2f mm off the rows' kMagSeat; %d rounds full (41); "
                                          "it waits at the mouth %.1f mm down, turned %.1f degrees (the regular one %.1f, %.1f)",
                      reload, apart, turn, rows, b.fullest, b.mouthDown * 1000.0f, b.mouthTurn, a.mouthDown * 1000.0f, a.mouthTurn);
        Check(apart <= 0.2f && turn <= 0.05f && rows <= 0.5f && b.fullest == mp7xrows::kRounds + 1 && std::fabs(b.mouthDown - a.mouthDown) < 0.02f && b.mouthTurn < 11.0f, "X2", what);
    }
}

void X3X4() {
    if (!g.mags) {
        Skip("X3", "no magazines' dumps (gamesounds --mesh weapons/mp7/mp7_regularmag_1p_mesh and mp7_extendedmag_1p_mesh --out build\\gamemesh\\mp7_1p_mesh)");
        return;
    }
    if (!g.have[0] && !g.have[1]) {
        Skip("X3", "no gloves' dumps (mesh_13755_15051_*: weapon.txt \"dump 13755 15051\"; gamemesh\\arms1p_rus_mesh: gamesounds --mesh)");
        return;
    }
    const Four was = On(g.regular, magposes::kMp7Hold, 0.001f, 0.03f), now = On(g.extended, magposes::kMp7xHold, 0.001f, 0.03f);
    for (int gl = 0; gl < 2; ++gl)
        for (int s = 0; s < 2; ++s) {
            if (!g.have[gl])
                continue;
            const handinmesh::Depth &n = now.on[gl][s], &w = was.on[gl][s];
            int part = 0;
            const float deep = n.Most(&part) * 1000.0f;
            float apart = 0.0f;
            for (int p : {0, 1, 2, 5})
                apart = std::max(apart, std::fabs(n.off[p] - w.off[p]) * 1000.0f);
            char what[500];
            std::snprintf(what, sizeof(what), "%s, the %s: %.2f mm in at the most (the %s; the regular one's hand %.2f); off it the thumb %.1f, index %.1f, middle %.1f, palm %.1f mm "
                                              "(on the regular one %.1f, %.1f, %.1f, %.1f)",
                          kGlove[gl], s ? "right" : "left", deep, handinmesh::kPartName[part], w.Most() * 1000.0f, n.off[0] * 1000, n.off[1] * 1000, n.off[2] * 1000, n.off[5] * 1000,
                          w.off[0] * 1000, w.off[1] * 1000, w.off[2] * 1000, w.off[5] * 1000);
            Check(deep <= 1.5f && apart <= 3.0f, "X3", what);
        }
    if (!g.gun) {
        Skip("X4", "no body's dump (gamesounds --mesh weapons/mp7/mp7_1p_mesh --out build\\gamemesh\\mp7_1p_mesh)");
        return;
    }
    for (int gl = 0; gl < 2; ++gl)
        for (int s = 0; s < 2; ++s) {
            if (!g.have[gl])
                continue;
            const handinmesh::Posed hand = handinmesh::Pose(g.gloves[gl][s], magposes::kMp7Fingers, magposes::kMp7xHold, s == 1);
            handinmesh::Depth all;
            int rows = 0;
            for (const auto& row : magposes::kMp7WayOff)
                if (row[0] <= magposes::kMp7WayFree)
                    all.Add(handinmesh::Between(hand, g.body, row + 1, 0.002f, 0.0f)), ++rows;
            for (const auto& row : magposes::kMp7WayOn)
                all.Add(handinmesh::Between(hand, g.body, row + 1, 0.002f, 0.0f)), ++rows;
            int part = 0;
            const float deep = all.Most(&part) * 1000.0f;
            char what[300];
            std::snprintf(what, sizeof(what), "%s, the %s: the gun %.2f mm in the hand at the most over the way's %d places off and on (the %s)", kGlove[gl], s ? "right" : "left",
                          deep, rows, handinmesh::kPartName[part]);
            Check(deep <= 1.5f && rows >= 12, "X4", what);
        }
}

// heldtest 1's own pull (hands.cpp's keys): 16 cm down and forward cm along in 0.7 s, the magazine tilted about its top; true once it's out.
bool DrawnOut(const handmag::Gun& gun, float forward, float tilt) {
    constexpr float kMiddle[3] = {0.5363f, 1.0976f, 0.2092f}, kUnit[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    handmag::Clear();
    handmag::Frame f;
    f.gun = &gun;
    f.gunTracked = f.left = f.handFree = f.spare = true;
    f.dt = 1.0f / 72.0f;
    std::memcpy(f.gunPose, kUnit, sizeof(kUnit));
    std::memcpy(f.frontGrip, mp7rows::kLeftPalm, sizeof(f.frontGrip));
    float seated[12], hand[3];
    handmag::GloveFor(gun, kUnit, seated, 0);
    meshdump::Apply(seated, kMiddle, hand);
    for (float t = 0.9f; t < 2.2f; t += f.dt) {
        float s = std::clamp((t - 1.3f) / 0.7f, 0.0f, 1.0f);
        s = s * s * (3.0f - 2.0f * s);
        const float c = std::cos(tilt * s), sn = std::sin(tilt * s), turned[12] = {1, 0, 0, 0, 0, c, sn, 0, 0, -sn, c, 0};
        const float y = hand[1] - gun.top[1], z = hand[2] - gun.top[2];
        const float want[3] = {hand[0], gun.top[1] + c * y + sn * z - 0.16f * s, gun.top[2] - sn * y + c * z + forward * s};
        float at[3];
        handmag::GloveFor(gun, turned, f.glove, 0);
        meshdump::Apply(f.glove, kMiddle, at);
        for (int a = 0; a < 3; ++a)
            f.glove[a * 4 + 3] += want[a] - at[a];
        f.squeeze = t >= 1.1f ? 1.0f : 0.0f;
        if (handmag::Update(f).pulledOut)
            return true;
    }
    return false;
}

void X6() {
    const bool script = DrawnOut(mp7xrows::kTogether, 0.03f, 0.2f), straight = DrawnOut(mp7xrows::kTogether, 0.0f, 0.0f), back = DrawnOut(mp7xrows::kTogether, -0.03f, -0.2f);
    char what[300];
    std::snprintf(what, sizeof(what), "together mode's long magazine drawn out by hand: its base swung forward %d, straight down %d, swung back %d (the original's, forward: %d)", script,
                  straight, back, DrawnOut(mp7xrows::kMag, 0.03f, 0.2f));
    Check(script && straight && back, "X6", what);
}

void X5(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp"), loose = ReadText(src + "\\loose.cpp"), ammo = ReadText(src + "\\ammo.cpp");
    if (skin.empty() || loose.empty() || ammo.empty()) {
        Skip("X5", "no sources in " + src);
        return;
    }
    const bool row = Has(skin, ".altGun = &mp7xrows::kMag"), rule = Has(skin, "return TogetherAlt(mag->altGun);  // (the extended one"), box = Has(skin, "MagBoxMin(mag)"),
               spec = Has(loose, "{\"mp7x\", {-0.0117f, -0.2527f, 0.0725f}, {0.0117f, -0.0936f, 0.1313f}") && Has(skin, "held ? skin::HeldMagExtended() ? \"mp7x\""),
               count = Has(ammo, "skin::HeldMagExtended() ? mp7xrows::kRounds + 1");
    char what[300];
    std::snprintf(what, sizeof(what), "skin.cpp: the MP7's altGun %d, HeldMagGun gives it while its draws come %d, its box the falling one's %d; loose.cpp's row and its pick %d; "
                                      "ammo.cpp's count of forty %d", row, rule, box, spec, count);
    Check(row && rule && box && spec && count, "X5", what);
}

}  // namespace

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), BELOW_NORMAL_PRIORITY_CLASS);
    if (argc > 1 && !std::strcmp(argv[1], "--fit"))
        return Fit(argc > 2 ? argv[2] : "build");
    if (argc > 2 && !std::strcmp(argv[1], "--draw"))
        return Draw(argv[2], argc > 3 ? argv[3] : "build");
    const std::string dir = argc > 1 ? argv[1] : "build", src = argc > 2 ? argv[2] : "src";
    X1();
    X2(dir);
    LoadAll(dir);
    X3X4();
    X6();
    X5(src);
    return Totals("mp7xtest");
}
