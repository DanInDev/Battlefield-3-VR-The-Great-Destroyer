// Dima's body left out of the ending's picture (src/dimabody.h, weapon.txt "dimabody 1", as skin.cpp's LockBody, DimaBodyOut and DrawIndexed run it) without the
// game: his own mesh (build\gamemesh\arms1p_rus_mesh: gamesounds --mesh; SKIP without it) posed by the bones recorded in Comrades' last seconds and looked at with
// both eyes from where they were in the headset's pictures of the same seconds (dimabodytest_poses.inc, dimaview.h). Each check prints PASS, FAIL or SKIP with its
// numbers; the exit code is the number failed.
//   b1  what stays of each draw (KeptOf): of the body's depth pass exactly the triangles of the gloves, the fingers and the sleeves, each found in one colour draw by
//       its three places with the same weights; every triangle of the gear and of the legs among those left out, and none of theirs in the hands' depth pass
//   b2  the spine's entry (SpineEntry): where the mesh's own palettes have bone 6, none in the others
//   b3  why behind his chest: the gear's shell looked at from places round his neck, all round: how much of it is met from its inside and from its outside
//   b4  the way of the ending, picture by picture: where the game's camera stands in the spine's axes, how far his chest faces the ground, and the word: the raised
//       arm and the throw with the body, from the first picture with the pieces on without it, one change
//   b5  the pieces: from each of the pictures after it, both eyes, the head level, turned, down and leant 10 cm: how many pixels show the gear and the legs, and how
//       many look into his clothes; with the word none, and every pixel of his arms as it was
//   b6  the raised arm and the throw: the very same draws with the word on as off, and the arm there
//   b7  the depth passes in step with the colour: with the word, a depth under every pixel of colour and no depth without one; were the colour alone left out, as many
//       pixels dark in the air as the pieces had
//   b8  one word a picture: the same for every draw of both eyes whatever comes between them, steady with the camera shaking 4 cm about either limit, held three
//       pictures without a camera or a spine, given up after; never without a scripted camera, never in a fist fight's run; never where the camera is before his chest or his chest isn't facing
//       the ground: in play, sitting in the car, leaning back, on his back with his boots ahead, wherever the camera stands; a folded spine and no number are no place
//   b9  the whole recording, 1267 pictures (build\survey or the folder named; SKIP without it): one change in all of it, the throw's end, till the fade-out; and
//       nothing seen to go: with the head level none of his gear or legs in either eye's last picture with them, and there had they stayed in the next
//   b10 the wiring in src\skin.cpp (beside the build folder or in the working folder; SKIP without it): the word read standing alone, off without a line and with no
//       file, said when it changes; with it off nothing worked out and every draw as it was
//   b11 the platform's fight, by its own log's times through the mod's own fight-run step (qte.h): his body stays as the game draws it in the 40 pictures the word left
//       it out of before it knew of the fight, and the ending is as it was
//   b12 his arms with it, where no hand of his is before the camera (StepArms): in the recorded moments nothing of him in either eye's picture nor in its depth from the
//       throw's end on, where his left sleeve alone would be; the raised arm as it was; the palms' places by the two bones within 5 mm of the gloves' own; a hand brought
//       before the camera brings them back; one word a picture, steady about either limit, held three pictures, never with his body in. Over the whole recording (SKIP
//       without it): gone in the very picture his body goes, once, till the black, and none of it seen to go: by then all but the last of his sleeve has left the picture by itself
// "draw <folder>" writes the pictures (PNG) the rule was checked by: six moments, both eyes, as today over with the word; and for the recorded ones beside them, the
// left eye's alone as the game's own picture has it (105.9 degrees across).
// Usage: dimabodytest [<folder with the recordings>] [draw <folder>]

#include "../src/dimaarms.h"
#include "../src/dimabody.h"
#include "../src/dimasleeve.h"
#include "../src/qte.h"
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

#include "dimabodytest_poses.inc"

namespace {

using dimaview::Eye;
using dimaview::Section;
using dimaview::Vertex;

int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[4096];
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

constexpr float kDeg = 0.017453292f;
constexpr float kHeadset = 49.8f, kGamePicture = 52.94f;  // degrees each way from straight ahead: the headset's picture, the game's own for an eye (the log)
constexpr float kHalfEyes = 0.032f;                       // m, half the way between the eyes
constexpr float kNearPlane = 0.06f;                       // m, the game's (its own draws are cut there)
enum { kGear, kGloves, kFingers, kLegs, kSleeves, kBodyDepth, kHandsDepth, kEnds };  // dimaarms::DrawOf's numbers, and the sleeves' ends
static_assert(kGear == dimabody::kGear && kLegs == dimabody::kLegs && kBodyDepth == dimabody::kDepth && kSleeves == dimasleeve::kSleeves);

std::string Above() {  // the folder above this program's (the worktree's own, its build folder beside its sources)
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

Section g_draw[dimaarms::kDrawCount];
float g_out[dimaarms::kDrawCount];  // (b - a) x (c - a) out of the cloth: +1 (the depth draws have no normals: wound as the colour's, dimasleevetest z2)
bool LoadMesh() {
    for (const std::string& folder : {Above() + "build\\gamemesh\\arms1p_rus_mesh", std::string("build\\gamemesh\\arms1p_rus_mesh")}) {
        bool all = true;
        for (int d = 0; d < dimaarms::kDrawCount && all; ++d)
            all = dimaview::Load(folder, dimaarms::kDraws[d].count, dimaarms::kDraws[d].start, g_draw[d]);
        if (!all)
            continue;
        for (int d = 0; d < dimaarms::kDrawCount; ++d)
            g_out[d] = g_draw[d].stride == 48 ? dimaview::Outward(g_draw[d]) : dimaview::Outward(g_draw[kSleeves]);
        return true;
    }
    return false;
}

// ---- The recorded moments ----
constexpr int kWays = static_cast<int>(sizeof(kWay) / sizeof(kWay[0])), kPoseCount = static_cast<int>(sizeof(kPoses) / sizeof(kPoses[0]));
// His clothes placed at one of kPoses: every draw's points by that frame's bones.
struct Placed {
    const Way* way = nullptr;
    std::vector<float> at[dimaarms::kDrawCount], normal[dimaarms::kDrawCount];
};
Placed g_posed[kPoseCount];
void PlaceAll() {
    for (int i = 0; i < kPoseCount; ++i) {
        g_posed[i].way = &kWay[kPoses[i].way];
        for (int d = 0; d < dimaarms::kDrawCount; ++d) {
            std::vector<float> palette(dimaarms::kPaletteBones * 12, 0.0f);
            for (size_t k = 0; k < g_draw[d].skeleton.size(); ++k)
                if (const int b = dimaarms::IndexIn(kPoseBones, static_cast<int>(sizeof(kPoseBones)), g_draw[d].skeleton[k]); b >= 0)
                    for (int r = 0; r < 12; ++r)
                        palette[k * 12 + r] = kPoses[i].m[b][r] / 10000.0f;
            dimaview::Skin(g_draw[d], palette.data(), g_posed[i].at[d]);
            if (g_draw[d].stride == 48)
                dimaview::SkinNormals(g_draw[d], palette.data(), g_posed[i].normal[d]);
        }
    }
}
// The game's own camera in a picture: between its two eyes.
void CameraOf(const Way& w, double* camera) {
    const float y = w.yaw * kDeg;
    camera[0] = w.eye[0] + std::cos(y) * kHalfEyes, camera[1] = w.eye[1], camera[2] = w.eye[2] - std::sin(y) * kHalfEyes;
}
// An eye there: the head turned (degrees, to the left) and down from the picture's level look, leant (m: right, up, back of that look); side: -1 the left, +1 the right.
struct Look {
    float turn = 0, down = 0, lean[3] = {};
};
Eye EyeOf(const Way& w, const Look& look, int side, float half) {
    double camera[3];
    CameraOf(w, camera);
    const float y0 = w.yaw * kDeg, y = (w.yaw + look.turn) * kDeg, p = look.down * kDeg;
    const float level[3][3] = {{std::cos(y0), 0, -std::sin(y0)}, {0, 1, 0}, {std::sin(y0), 0, std::cos(y0)}};
    const float right[3] = {std::cos(y), 0, -std::sin(y)}, back0[3] = {std::sin(y), 0, std::cos(y)};
    const float up[3] = {-back0[0] * std::sin(p), std::cos(p), -back0[2] * std::sin(p)}, back[3] = {back0[0] * std::cos(p), std::sin(p), back0[2] * std::cos(p)};
    float from[3];
    for (int i = 0; i < 3; ++i)
        from[i] = static_cast<float>(camera[i]) + right[i] * kHalfEyes * side + level[0][i] * look.lean[0] + level[1][i] * look.lean[1] + level[2][i] * look.lean[2];
    Eye e;
    const float* axis[3] = {right, up, back};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            e.view[r * 4 + c] = axis[r][c];
        e.view[r * 4 + 3] = -(axis[r][0] * from[0] + axis[r][1] * from[1] + axis[r][2] * from[2]);
    }
    e.tangent = std::tan(half * kDeg);
    e.nearCut = kNearPlane;
    return e;
}

// ---- What the hook draws ----
// One of his draws as DrawIndexed has it: whole, or what stays of it with his body left out (bodyOut).
template <class Each>
void TrianglesOf(int d, bool bodyOut, const Each& each) {
    const Section& s = g_draw[d];
    if (!bodyOut) {
        for (size_t i = 0; i + 2 < s.index.size(); i += 3)
            each(&s.index[i]);
        return;
    }
    for (const dimabody::Run& run : dimabody::KeptOf(d))
        for (uint32_t i = run.first; i + 2 < run.first + run.count; i += 3)
            each(&s.index[i]);
}
void Into(dimaview::Picture& pic, const Eye& eye, const Placed& p, int d, bool bodyOut, bool ends) {
    const std::vector<float>& at = p.at[d];
    TrianglesOf(d, bodyOut, [&](const uint16_t* t) { dimaview::Triangle(pic, eye, &at[t[0] * 3], &at[t[1] * 3], &at[t[2] * 3], g_out[d], d); });
    if (const dimasleeve::End end = dimasleeve::EndOf(d); bodyOut || ends)
        for (int i = 0; i + 2 < end.count; i += 3)
            dimaview::Triangle(pic, eye, &at[end.index[i] * 3], &at[end.index[i + 1] * 3], &at[end.index[i + 2] * 3], g_out[d], kEnds);
}
dimaview::Picture ColourOf(const Placed& p, const Eye& eye, bool bodyOut, int size) {
    dimaview::Picture pic(size);
    for (int d : {kGear, kGloves, kLegs, kFingers, kSleeves})
        Into(pic, eye, p, d, bodyOut, false);
    return pic;
}
dimaview::Picture DepthOf(const Placed& p, const Eye& eye, bool bodyOut, bool passOut, int size) {  // passOut: the pass itself without the gear and the legs
    dimaview::Picture pic(size);
    for (int d : {kBodyDepth, kHandsDepth})
        Into(pic, eye, p, d, passOut, bodyOut);
    return pic;
}
// The word at a picture of the way, not left out before it.
bool WordAt(const Way& w) {
    double camera[3];
    CameraOf(w, camera);
    dimabody::Place p;
    return dimabody::PlaceOf(w.spine, camera, p) && dimabody::Out(false, p);
}

// ---- b1, b2 ----
using Spot = std::array<int, 3>;
using Three = std::array<std::pair<Spot, std::map<int, int>>, 3>;  // a triangle by its places, each with its weights by the skeleton's bones, in no order
Three ThreeOf(const Section& s, const uint16_t* t) {
    Three three;
    for (int k = 0; k < 3; ++k) {
        const Vertex& v = s.v[t[k]];
        three[k].first = {static_cast<int>(std::lround(v.p[0] * 1e5f)), static_cast<int>(std::lround(v.p[1] * 1e5f)), static_cast<int>(std::lround(v.p[2] * 1e5f))};
        for (int i = 0; i < 4; ++i)
            if (v.weight[i])
                three[k].second[s.skeleton[v.bone[i]]] += v.weight[i];
    }
    std::sort(three.begin(), three.end());
    return three;
}
void WhatStays() {
    std::map<Three, unsigned> whose;  // which colour draws have it
    int have[dimaarms::kDrawCount] = {};
    for (int d : {kGear, kGloves, kFingers, kLegs, kSleeves})
        for (size_t i = 0; i + 2 < g_draw[d].index.size(); i += 3)
            whose[ThreeOf(g_draw[d], &g_draw[d].index[i])] |= 1u << d, ++have[d];
    const Section& depth = g_draw[kBodyDepth];
    std::vector<uint8_t> stays(depth.index.size() / 3, 0);
    uint32_t last = 0;
    bool runs = true;
    for (const dimabody::Run& run : dimabody::KeptOf(kBodyDepth)) {
        runs = runs && run.first % 3 == 0 && run.count % 3 == 0 && run.first >= last && run.first + run.count <= depth.index.size();
        last = run.first + run.count;
        for (uint32_t i = run.first / 3; runs && i < (run.first + run.count) / 3; ++i)
            stays[i] = 1;
    }
    int kept[dimaarms::kDrawCount] = {}, left[dimaarms::kDrawCount] = {}, none = 0, more = 0, hands = 0;
    for (size_t i = 0; i < stays.size(); ++i) {
        const auto at = whose.find(ThreeOf(depth, &depth.index[i * 3]));
        if (at == whose.end()) {
            ++none;
            continue;
        }
        int d = 0;
        while (!(at->second >> d & 1u))
            ++d;
        more += (at->second >> d) != 1u;
        ++(stays[i] ? kept : left)[d];
    }
    for (size_t i = 0; i + 2 < g_draw[kHandsDepth].index.size(); i += 3)
        if (const auto at = whose.find(ThreeOf(g_draw[kHandsDepth], &g_draw[kHandsDepth].index[i])); at != whose.end())
            hands += (at->second & (1u << kGear | 1u << kLegs)) != 0;
    bool others = true;
    for (int d : {kGloves, kFingers, kSleeves, kHandsDepth}) {
        const dimabody::Runs r = dimabody::KeptOf(d);
        others = others && r.count == 1 && r.run[0].first == 0 && r.run[0].count == dimaarms::kDraws[d].count;
    }
    Report("b1", "what stays: of the body's depth pass the gloves', fingers' and sleeves' triangles to the last one, the gear's and the legs' left out to the last one; the gear and "
                 "the legs nothing, the other four draws whole",
           runs && none == 0 && more == 0 && kept[kGear] == 0 && kept[kLegs] == 0 && left[kGloves] + left[kFingers] + left[kSleeves] == 0 && left[kGear] == have[kGear] &&
               left[kLegs] == have[kLegs] && hands == 0 && others && dimabody::KeptOf(kGear).count == 0 && dimabody::KeptOf(kLegs).count == 0,
           "%zu triangles: kept %d of the gloves', %d of the fingers', %d of the sleeves', %d of the gear's, %d of the legs'; left out %d of the gear's %d, %d of the legs' %d, %d of the "
           "arms'; %d in no colour draw, %d in two; the hands' depth pass has %d of the gear's or the legs'",
           stays.size(), kept[kGloves], kept[kFingers], kept[kSleeves], kept[kGear], kept[kLegs], left[kGear], have[kGear], left[kLegs], have[kLegs],
           left[kGloves] + left[kFingers] + left[kSleeves], none, more, hands);

    bool right = true;
    std::string entries;
    for (int d = 0; d < dimaarms::kDrawCount; ++d) {
        int at = -1;
        for (size_t k = 0; k < g_draw[d].skeleton.size(); ++k)
            if (g_draw[d].skeleton[k] == dimabody::kSpine)
                at = static_cast<int>(k);
        right = right && at == dimabody::SpineEntry(d);
        entries += (d ? ", " : "") + std::to_string(dimabody::SpineEntry(d));
    }
    bool alone = true;  // (the gear on nothing else)
    for (size_t i = 0; i < g_draw[kGear].v.size(); ++i)
        for (int k = 0; k < 4; ++k)
            alone = alone && (!g_draw[kGear].used[i] || !g_draw[kGear].v[i].weight[k] || g_draw[kGear].skeleton[g_draw[kGear].v[i].bone[k]] == dimabody::kSpine);
    Report("b2", "the spine's entry where the mesh's own palettes have bone 6, and the gear on that bone alone", right && alone, "by draw: %s", entries.c_str());
}

// ---- b3: the shell round his neck ----
// How much of it is met from its inside and from its outside, all round from a place in the spine's axes (the share of everything seen from there, a full turn 1).
void ShellFrom(const float* from, double& inside, double& outside) {
    const Section& s = g_draw[kGear];
    inside = outside = 0;
    constexpr int kSize = 40;
    for (int face = 0; face < 6; ++face) {
        const int a = face / 2;
        const float sign = face & 1 ? -1.0f : 1.0f;
        float axis[3][3] = {};
        axis[2][a] = sign, axis[1][(a + 1) % 3] = 1.0f, axis[0][(a + 2) % 3] = -sign;  // (right x up = back)
        Eye e;
        for (int r = 0; r < 3; ++r) {
            for (int c = 0; c < 3; ++c)
                e.view[r * 4 + c] = axis[r][c];
            e.view[r * 4 + 3] = -(axis[r][0] * from[0] + axis[r][1] * from[1] + axis[r][2] * from[2]);
        }
        e.tangent = 1.0f;
        e.nearCut = 0.002f;
        dimaview::Picture pic(kSize);
        for (size_t i = 0; i + 2 < s.index.size(); i += 3)
            dimaview::Triangle(pic, e, s.v[s.index[i]].p, s.v[s.index[i + 1]].p, s.v[s.index[i + 2]].p, g_out[kGear], 0);
        for (int y = 0; y < kSize; ++y)
            for (int x = 0; x < kSize; ++x) {
                const dimaview::Pixel& px = pic.px[static_cast<size_t>(y) * kSize + x];
                if (px.first < 0)
                    continue;
                const double u = (x + 0.5) * 2 / kSize - 1, v = (y + 0.5) * 2 / kSize - 1;
                (px.inside ? inside : outside) += std::pow(1 + u * u + v * v, -1.5) * 4 / (kSize * kSize) / (4 * 3.14159265358979);
            }
    }
}
void Shell() {
    std::string table;
    bool behind = true, before = true;
    int more = 0, places = 0;
    for (float z : {-0.25f, -0.20f, -0.15f, -0.10f, -0.08f, dimabody::kBehind, 0.0f, dimabody::kBehindStill, 0.06f, 0.12f, 0.20f}) {
        double in = 0, out = 0;
        int n = 0;
        for (float y : {1.60f, 1.65f, 1.70f, 1.75f})
            for (float x : {-0.08f, 0.0f, 0.08f}) {
                const float from[3] = {x, y, z};
                double a, b;
                ShellFrom(from, a, b);
                in += a, out += b, ++n;
                if (z <= -0.08f)
                    ++places, more += a > b;
            }
        if (z <= -0.08f)
            behind = behind && in > out;
        if (z == dimabody::kBehind)
            behind = behind && in > 0.6 * out;
        if (z >= dimabody::kBehindStill)
            before = before && in < 0.05 * out;
        char line[64];
        std::snprintf(line, sizeof(line), "%s%+.0f cm %.0f/%.0f", table.empty() ? "" : ", ", z * 100, in / n * 100, out / n * 100);
        table += line;
    }
    Report("b3", "why behind his chest: round his neck, where his body is left out about as much of the gear is met from its inside as from its outside, from 8 cm back on more, and from where "
                 "it's drawn again next to none",
           behind && before, "percent of all round met from the inside/from the outside: %s; from 8 cm back on the inside is the more at %d of %d places", table.c_str(), more, places);
}

// ---- b4: the way ----
void TheWay() {
    dimabody::Watch w;
    uint32_t frame = 100;
    int firstOut = -1, wrong = 0, changes = 0;
    float leastLying = 1e9f, mostLying = -1e9f, nearest = 1e9f, farthest = 0, leastBefore = 1e9f, leastDown = 1e9f, mostDown = -1e9f, mostBefore = -1e9f;
    std::printf("     the picture        the camera in the spine's axes (m)   his chest below level  from the neck\n");
    for (int i = 0; i < kWays; ++i) {
        double camera[3];
        CameraOf(kWay[i], camera);
        dimabody::Place p;
        bool changed = false;
        const bool placed = dimabody::PlaceOf(kWay[i].spine, camera, p), out = dimabody::Step(w, ++frame, true, false, kWay[i].spine, camera, changed);
        changes += changed;
        std::printf("     %-18s %+.3f %.3f %+.3f %+22.0f deg %12.2f m   %s\n", kWay[i].picture, p.at[0], p.at[1], p.at[2], std::asin(std::clamp(p.down, -1.0f, 1.0f)) / kDeg,
                    dimabody::FromNeck(p), out ? "his body left out" : "as it was");
        const bool lying = std::strcmp(kWay[i].picture, "f0926") >= 0;  // (from 14:34.4 on: the pieces)
        const bool gone = std::strncmp(kWay[i].picture, "f0925", 5) == 0;  // (nothing of his body in it: either will do)
        wrong += !placed || (out != lying && !gone);
        if (out && firstOut < 0)
            firstOut = i;
        if (lying)
            leastLying = std::min(leastLying, p.at[2]), mostLying = std::max(mostLying, p.at[2]), nearest = std::min(nearest, dimabody::FromNeck(p)),
            farthest = std::max(farthest, dimabody::FromNeck(p)), leastDown = std::min(leastDown, p.down), mostDown = std::max(mostDown, p.down);
        else
            leastBefore = std::min(leastBefore, p.at[2]), mostBefore = std::max(mostBefore, p.down);
    }
    Report("b4", "the way of the ending: the raised arm and the throw with his body, from the first picture with the pieces on without it, one change", wrong == 0 && changes == 1,
           "%d pictures, the first without it %s; before it the camera no further back than %+.0f cm before his chest, his chest up to %.0f degrees below level; from it on "
           "%+.0f to %+.0f cm, %.0f to %.0f degrees below level, %.0f to %.0f cm from the neck",
           kWays, firstOut < 0 ? "none" : kWay[firstOut].picture, leastBefore * 100, std::asin(mostBefore) / kDeg, leastLying * 100, mostLying * 100, std::asin(leastDown) / kDeg,
           std::asin(mostDown) / kDeg, nearest * 100, farthest * 100);
}

// ---- b5, b6, b7: the pictures ----
std::vector<Look> Looks() {
    std::vector<Look> looks;
    for (float turn : {0.0f, -35.0f, 35.0f})
        for (float down : {0.0f, 25.0f, 50.0f})
            looks.push_back({turn, down, {}});
    for (int a = 0; a < 3; ++a)
        for (float by : {-0.10f, 0.10f}) {
            Look l;
            l.lean[a] = by;
            looks.push_back(l);
        }
    return looks;
}
void ThePieces() {
    constexpr int kSize = 240;
    long long today = 0, word = 0, intoToday = 0, intoWord = 0, cutOpen = 0, arms = 0, armsLost = 0, armsCovered = 0, gearIn = 0, gearOut = 0, legsIn = 0, legsOut = 0;
    int pictures = 0, least = 1 << 30, withPieces = 0, cutLooks = 0;
    std::string level;
    for (const Placed& p : g_posed) {
        if (!WordAt(*p.way))
            continue;
        for (const Look& look : Looks())
            for (int side : {-1, 1}) {
                const Eye eye = EyeOf(*p.way, look, side, kHeadset);
                const dimaview::Picture a = ColourOf(p, eye, false, kSize), b = ColourOf(p, eye, true, kSize);
                int pieces = 0;
                // (Looked into with nothing cut before the eye: the game's near plane, 6 cm, cuts a sleeve nearer than that open in any scene of its own.)
                Eye whole = eye;
                whole.nearCut = 0.001f;
                for (const dimaview::Pixel& y : ColourOf(p, whole, true, kSize).px)
                    intoWord += y.first >= 0 && y.inside && (y.front < 0 || y.frontZ - y.firstZ > 0.03f);
                long long cut = 0;
                for (size_t i = 0; i < a.px.size(); ++i) {
                    const dimaview::Pixel &x = a.px[i], &y = b.px[i];
                    pieces += x.front == kGear || x.front == kLegs;
                    word += y.front == kGear || y.front == kLegs;
                    intoToday += x.first >= 0 && x.inside && (x.front < 0 || x.frontZ - x.firstZ > 0.03f);
                    cut += y.first >= 0 && y.inside && (y.front < 0 || y.frontZ - y.firstZ > 0.03f);
                    if (x.first == kGear)
                        ++(x.inside ? gearIn : gearOut);
                    if (x.first == kLegs)
                        ++(x.inside ? legsIn : legsOut);
                    if (x.front == kGloves || x.front == kFingers || x.front == kSleeves) {
                        ++arms;
                        if (y.front == kEnds && y.frontZ <= x.frontZ)
                            ++armsCovered;  // (the sleeve's end before it)
                        else
                            armsLost += y.front != x.front || y.frontZ != x.frontZ;
                    }
                }
                today += pieces, ++pictures, withPieces += pieces > 0;
                cutOpen += cut, cutLooks += cut > 0;
                if (look.turn == 0 && look.down == 0 && look.lean[0] == 0 && look.lean[1] == 0 && look.lean[2] == 0) {
                    least = std::min(least, pieces);
                    level += (level.empty() ? "" : ", ") + std::string(p.way->picture).substr(6) + (side < 0 ? " left " : " right ") + std::to_string(pieces);
                }
            }
    }
    Report("b5", "the pieces: there today from every one of those moments in both eyes, with the word not a pixel of them in any look, nothing looked into, the arms as they were",
           pictures > 0 && least > 100 && withPieces > pictures / 2 && word == 0 && intoWord == 0 && cutLooks <= 2 && intoToday > 100 * pictures && armsLost == 0 && arms > 0,
           "%d looks, %d px square: today %lld px of the gear and the legs in all (in %d of the looks; the head level: %s), with the word %lld; looking into his clothes %lld px today, "
           "%lld with it (and %lld in %d look where the game's near plane cuts the sleeve open); met first from the inside: %lld of the gear's %lld px, %lld of the legs' %lld; the arms' "
           "%lld px: %lld another, %lld behind a sleeve's end",
           pictures, kSize, today, withPieces, level.c_str(), word, intoToday, intoWord, cutOpen, cutLooks, gearIn, gearIn + gearOut, legsIn, legsIn + legsOut, arms, armsLost, armsCovered);

    // The raised arm and the throw.
    int moments = 0, same = 0, armPixels = 1 << 30;
    for (const Placed& p : g_posed) {
        if (p.way->ms >= 6391)
            continue;
        ++moments;
        const bool out = WordAt(*p.way);
        bool alike = !out;
        for (int side : {-1, 1}) {
            const Eye eye = EyeOf(*p.way, {}, side, kHeadset);
            const dimaview::Picture a = ColourOf(p, eye, false, kSize), b = ColourOf(p, eye, out, kSize);
            int body = 0;
            for (size_t i = 0; i < a.px.size(); ++i) {
                alike = alike && a.px[i].front == b.px[i].front && a.px[i].frontZ == b.px[i].frontZ;
                body += a.px[i].front >= 0;
            }
            armPixels = std::min(armPixels, body);
        }
        same += alike;
    }
    Report("b6", "the raised arm and the throw: the same draws with the word on as off, to the pixel, and he's in them", moments >= 2 && same == moments && armPixels > 500,
           "%d moments, %d the same; at least %d px of him in each eye's picture", moments, same, armPixels);

    // The depth passes.
    long long dark = 0, bare = 0, off = 0, shown = 0, darkAlone = 0, darkToday = 0, bareToday = 0;
    for (const Placed& p : g_posed) {
        if (!WordAt(*p.way))
            continue;
        for (const Look& look : Looks())
            for (int side : {-1, 1}) {
                const Eye eye = EyeOf(*p.way, look, side, kHeadset);
                const dimaview::Picture c = ColourOf(p, eye, true, kSize), z = DepthOf(p, eye, true, true, kSize), alone = DepthOf(p, eye, true, false, kSize),
                                        c0 = ColourOf(p, eye, false, kSize), z0 = DepthOf(p, eye, false, false, kSize);
                for (size_t i = 0; i < c.px.size(); ++i) {
                    const bool colour = c.px[i].front >= 0, depth = z.px[i].front >= 0;
                    shown += colour;
                    dark += depth && !colour, bare += colour && !depth;
                    off += colour && depth && std::fabs(c.px[i].frontZ - z.px[i].frontZ) > 2e-4f;
                    darkAlone += alone.px[i].front >= 0 && (!colour || alone.px[i].frontZ < c.px[i].frontZ - 2e-4f);
                    darkToday += z0.px[i].front >= 0 && c0.px[i].front < 0, bareToday += z0.px[i].front < 0 && c0.px[i].front >= 0;
                }
            }
    }
    Report("b7", "the depth passes in step: with the word a depth under every pixel of colour, at its place, and none without one", dark == 0 && bare == 0 && off == 0 && shown > 0 && darkAlone > today / 2,
           "%lld px of colour: %lld with no depth, %lld with another, %lld px of depth with no colour (today %lld and %lld); the colour alone left out would have left %lld px dark", shown, bare,
           off, dark, bareToday, darkToday, darkAlone);
}

// ---- b8: one word a picture ----
void OneWord() {
    const Way* lying = nullptr;
    for (const Way& w : kWay)
        if (WordAt(w))
            lying = &w;
    if (!lying) {
        Report("b8", "one word a picture", false, "no picture of the way has his body left out");
        return;
    }
    double camera[3];
    CameraOf(*lying, camera);
    float spine[12];
    std::memcpy(spine, lying->spine, sizeof(spine));
    // The camera put at a distance behind his chest, where it is otherwise.
    auto at = [&](float z, double* out) {
        dimabody::Place p;
        dimabody::PlaceOf(spine, camera, p);
        for (int r = 0; r < 3; ++r)
            out[r] = camera[r] + spine[r * 4 + 2] * (z - p.at[2]);
    };
    bool changed = false;
    int failures = 0;
    std::string what;
    auto expect = [&](bool ok, const char* name) {
        if (!ok)
            ++failures, what += std::string(what.empty() ? "" : "; ") + name;
    };
    // The same through a picture: his draws as the game has them (the body's depth, the hands', the gear, the gloves, the legs, the fingers, the sleeves; twice), the
    // camera and the spine gone or elsewhere between them.
    {
        dimabody::Watch w;
        double elsewhere[3];
        at(0.3f, elsewhere);
        const bool first = dimabody::Step(w, 10, true, false, spine, camera, changed);
        bool same = first && changed;
        for (int d = 0; d < 13; ++d)
            same = same && dimabody::Step(w, 10, d % 3 != 0, d % 5 == 4, d % 2 ? spine : nullptr, d % 4 ? elsewhere : nullptr, changed) == first && !changed;
        expect(same && w.pictures == 1 && w.left == 1 && w.changes == 1, "a word changed inside a picture");
    }
    // The camera shaking 4 cm about either limit: one change at the most.
    for (float middle : {dimabody::kBehind, dimabody::kBehindStill}) {
        for (bool was : {false, true}) {
            dimabody::Watch w;
            uint32_t frame = 1;
            double c[3];
            if (was) {
                at(-0.2f, c);
                dimabody::Step(w, ++frame, true, false, spine, c, changed);
            }
            int changes = 0;
            for (int i = 0; i < 400; ++i) {
                at(middle + 0.04f * std::sin(i * 2.1f), c);
                dimabody::Step(w, ++frame, true, false, spine, c, changed);
                changes += changed;
            }
            expect(changes <= 1, "more than one change with the camera shaking about a limit");
        }
    }
    // Not known: held three pictures (the number itself here, not the header's), then given up; back when known again.
    {
        dimabody::Watch w;
        dimabody::Step(w, 1, true, false, spine, camera, changed);
        bool held = true;
        for (uint32_t f = 2; f <= 4; ++f)
            held = held && dimabody::Step(w, f, true, false, f % 2 ? spine : nullptr, f % 2 ? nullptr : camera, changed) && !changed;
        expect(held, "not held through three pictures without a camera or a spine");
        expect(!dimabody::Step(w, 5, true, false, nullptr, nullptr, changed) && changed, "still out on the fourth");
        expect(dimabody::Step(w, 6, true, false, spine, camera, changed) && changed, "not left out when known again");
        dimabody::Watch never;
        bool none = true;
        for (uint32_t f = 1; f < 20; ++f)
            none = none && !dimabody::Step(never, f, true, false, spine, nullptr, changed) && !changed;
        expect(none, "left out with no camera ever known");
    }
    // No scripted camera: his body at once, and never left out.
    {
        dimabody::Watch w;
        dimabody::Step(w, 1, true, false, spine, camera, changed);
        expect(!dimabody::Step(w, 2, false, false, spine, camera, changed) && changed, "left out with no scripted camera");
        bool none = true;
        for (uint32_t f = 3; f < 40; ++f)
            none = none && !dimabody::Step(w, f, false, false, spine, camera, changed) && !changed;
        expect(none && w.pictures == 1, "left out in play");
    }
    // A fist fight's run: his body at once and for all of it, with the camera and the spine known or not; left out again when it's over.
    {
        dimabody::Watch w;
        dimabody::Step(w, 1, true, false, spine, camera, changed);
        expect(!dimabody::Step(w, 2, true, true, spine, camera, changed) && changed, "still out as a fist fight's run begins");
        bool none = true;
        for (uint32_t f = 3; f < 40; ++f)
            none = none && !dimabody::Step(w, f, true, true, f % 3 ? spine : nullptr, camera, changed) && !changed;
        expect(none && w.pictures == 39 && w.left == 1 && w.fight > 20, "left out in a fist fight's run");
        expect(dimabody::Step(w, 40, true, false, spine, camera, changed) && changed, "not left out when the fight's run is over");
        dimabody::Watch gone;
        dimabody::Step(gone, 1, true, false, spine, camera, changed);
        expect(!dimabody::Step(gone, 2, true, true, nullptr, nullptr, changed) && changed, "held into a fist fight's run with the camera not known");
    }
    // Never with his chest facing less than 30 degrees below level (45 to begin), never with the camera 2 cm or more before it, never 60 cm or more from his neck.
    long long places = 0, wrong = 0, outs = 0;
    for (int below = -90; below <= 90; below += 5)
        for (int x = -8; x <= 8; ++x)
            for (int y = -8; y <= 8; ++y)
                for (int z = -8; z <= 8; ++z)
                    for (bool was : {false, true}) {
                        dimabody::Place p;
                        p.at[0] = x * 0.1f, p.at[1] = 1.65f + y * 0.1f, p.at[2] = z * 0.1f;
                        p.down = std::sin(below * kDeg);
                        const bool out = dimabody::Out(was, p);
                        ++places, outs += out;
                        wrong += out && (below < (was ? 30 : 45) || p.at[2] >= 0.02f || dimabody::FromNeck(p) >= 0.60f);
                        wrong += out && !was && !dimabody::Out(true, p);  // (what's left out now stays so)
                    }
    expect(wrong == 0 && outs > 0, "left out with his chest not facing the ground, the camera before it or far off");
    // His poses in the mission's other scenes, by their films: standing, as in play (his chest 25 degrees above level, recorded), sitting in the car (0 to 40 above),
    // leaning back by the lift (to 60), on his back with his boots ahead after the street's blast (to 90), stooping (to 25 below): turned any way, leaning to
    // either side, the game's camera anywhere within 80 cm of his neck. And on his chest, the same places, it does come on.
    long long poses = 0, poseOuts = 0, proneOuts = 0;
    for (int below : {-90, -75, -60, -40, -25, 0, 25, 60})
        for (int yaw = 0; yaw < 360; yaw += 45)
            for (int roll = -40; roll <= 40; roll += 20) {
                // x to his left, y up his back, z out of his chest: standing they are the world's own; pitched, rolled, turned.
                const float b = below * kDeg, y = yaw * kDeg, r = roll * kDeg;
                const float pitch[9] = {1, 0, 0, 0, std::cos(b), -std::sin(b), 0, std::sin(b), std::cos(b)};  // z to (0, -sin, cos): so far below level
                const float lean[9] = {std::cos(r), -std::sin(r), 0, std::sin(r), std::cos(r), 0, 0, 0, 1};   // about the way out of his chest
                const float turn[9] = {std::cos(y), 0, std::sin(y), 0, 1, 0, -std::sin(y), 0, std::cos(y)};
                float a[9], m[9], posed[12];
                auto times = [](const float* p, const float* q, float* out) {
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j)
                            out[i * 3 + j] = p[i * 3] * q[j] + p[i * 3 + 1] * q[3 + j] + p[i * 3 + 2] * q[6 + j];
                };
                times(pitch, lean, a), times(turn, a, m);
                for (int i = 0; i < 3; ++i) {
                    for (int j = 0; j < 3; ++j)
                        posed[i * 4 + j] = m[i * 3 + j];
                    posed[i * 4 + 3] = 0.3f * i;
                }
                for (int x = -2; x <= 2; ++x)
                    for (int u = -2; u <= 2; ++u)
                        for (int z = -2; z <= 2; ++z) {
                            const float from[3] = {x * 0.2f, 1.65f + u * 0.2f, z * 0.2f};  // (in his own axes)
                            double c[3];
                            for (int i = 0; i < 3; ++i)
                                c[i] = posed[i * 4] * from[0] + posed[i * 4 + 1] * from[1] + posed[i * 4 + 2] * from[2] + posed[i * 4 + 3];
                            dimabody::Watch w;
                            dimabody::Step(w, 1, true, false, posed, c, changed);
                            if (below <= 25)
                                ++poses, poseOuts += w.out;
                            else
                                proneOuts += w.out;
                        }
            }
    expect(poseOuts == 0 && proneOuts > 0, "left out standing, sitting, leaning back, on his back or stooping");
    // No place: a spine folded on a point, not a number, twice its size.
    {
        dimabody::Place p;
        float folded[12] = {0, 0, 0, spine[3], 0, 0, 0, spine[7], 0, 0, 0, spine[11]}, odd[12], twice[12];
        std::memcpy(odd, spine, sizeof(odd)), std::memcpy(twice, spine, sizeof(twice));
        odd[5] = NAN;
        for (int i = 0; i < 12; ++i)
            twice[i] *= i % 4 == 3 ? 1.0f : 2.0f;
        const double lost[3] = {NAN, 0, 0};
        expect(!dimabody::PlaceOf(folded, camera, p) && !dimabody::PlaceOf(odd, camera, p) && !dimabody::PlaceOf(twice, camera, p) && !dimabody::PlaceOf(spine, lost, p),
               "a place from a folded spine, no number or a bone twice its size");
    }
    Report("b8", "one word a picture, steady at both limits, held three pictures, only in a scripted picture, never in a fist fight's run, only on his chest with the camera behind it: never in play's pose, sitting, leaning "
                 "back, on his back or stooping",
           failures == 0, "%s; %lld places tried, his body left out at %lld of them, %lld wrongly; in the other scenes' poses at %lld of %lld, on his chest at %lld of the same places",
           failures ? what.c_str() : "all as they should be", places, outs, wrong, poseOuts, poses, proneOuts);
}

// ---- b9: the whole recording ----
void Recording(const std::string& folder) {
    std::vector<uint8_t> d;
    if (!dimaview::ReadFile(folder + "\\ending_1216\\ending_own_allrec.bin", d)) {
        Skip("b9", "the whole recording", "no ending_1216\\ending_own_allrec.bin in the folder");
        return;
    }
    struct Shot {
        int frame = -1, ms = 0;
        size_t at[dimaarms::kDrawCount] = {};  // each draw's bones in d (0: not there), the left eye's (the right's are the same)
    };
    std::vector<Shot> shots;
    for (size_t p = 0; p + 32 <= d.size();) {
        int32_t h[8];
        std::memcpy(h, &d[p], 32);
        const size_t n = h[7] > 0 && h[7] <= 60 ? static_cast<size_t>(h[7]) * 48 : 0;
        if (!n || p + 32 + n > d.size())
            break;
        if (const int draw = h[0] > 0 && h[3] >= 0 ? dimaarms::DrawOf(h[0], h[3], 0) : -1; draw >= 0) {
            if (shots.empty() || shots.back().frame != h[1])
                shots.push_back({h[1], h[6], {}});
            if (!shots.back().at[draw])
                shots.back().at[draw] = p + 32;
        }
        p += 32 + n;
    }
    // Where the eyes were: between the pictures they were measured in, the first's before them, the last's after. (Not from 14:31.7 to 14:33.7, the flash: no line of
    // the platform to be seen; there he must not lie, whatever the camera.)
    auto eyesAt = [](int ms, bool& known) {
        int i = 0;
        while (i + 1 < kWays && kWay[i + 1].ms <= ms)
            ++i;
        Way at = kWay[i];
        known = true;
        if (i + 1 < kWays && ms > kWay[i].ms) {
            const float t = static_cast<float>(ms - kWay[i].ms) / (kWay[i + 1].ms - kWay[i].ms);
            known = kWay[i + 1].ms - kWay[i].ms < 1200;
            for (int r = 0; r < 3; ++r)
                at.eye[r] += (kWay[i + 1].eye[r] - at.eye[r]) * t;
            at.yaw += (kWay[i + 1].yaw - at.yaw) * t;
        }
        return at;
    };
    // How much of his gear and legs is in either eye's picture of that shot as it is today, the head level.
    auto bodyIn = [&](const Shot& shot) {
        bool known = false;
        const Way way = eyesAt(shot.ms, known);
        Placed placed;
        for (int c = 0; c < dimaarms::kDrawCount; ++c) {
            if (!shot.at[c])
                return -1;
            std::vector<float> palette(dimaarms::kPaletteBones * 12, 0.0f);
            std::memcpy(palette.data(), &d[shot.at[c]], static_cast<size_t>(dimaarms::kDraws[c].boneCount) * 48);
            dimaview::Skin(g_draw[c], palette.data(), placed.at[c]);
        }
        int pixels = 0;
        for (int side : {-1, 1})
            for (const dimaview::Pixel& px : ColourOf(placed, EyeOf(way, {}, side, kHeadset), false, 240).px)
                pixels += px.front == kGear || px.front == kLegs;
        return pixels;
    };
    constexpr int kBlack = 13200;  // ms: 14:41.2, the headset's picture black (rec_own's f1008); the bones are drawn on in the dark till the next level moves him
    dimabody::Watch w;
    int changes = 0, changedAt = -1, blindLying = 0, seen = 0;
    bool last = false;
    float downBefore = -2, downAfter = 2;
    for (int i = 0; i < static_cast<int>(shots.size()) && shots[i].ms < kBlack; ++i) {
        float spine[12];
        std::memcpy(spine, &d[shots[i].at[kBodyDepth] + dimabody::SpineEntry(kBodyDepth) * 48], sizeof(spine));
        bool known = false, changed = false;
        double camera[3];
        CameraOf(eyesAt(shots[i].ms, known), camera);
        last = dimabody::Step(w, static_cast<uint32_t>(i + 1), true, false, spine, known ? camera : nullptr, changed);
        blindLying += !known && -spine[6] > dimabody::kLying;
        if (changed)
            ++changes, changedAt = i;
        (last ? downAfter : downBefore) = last ? std::min(downAfter, -spine[6]) : std::max(downBefore, -spine[6]);
        ++seen;
    }
    // Nothing seen to go, and what stays hidden: the last picture with his body, the next two had it stayed, every sixteenth from there.
    int before = -1, then = -1, next = -1, pieces = 0, looked = 0;
    if (changedAt > 0 && changedAt + 1 < static_cast<int>(shots.size())) {
        before = bodyIn(shots[changedAt - 1]), then = bodyIn(shots[changedAt]), next = bodyIn(shots[changedAt + 1]);
        for (int i = changedAt; i < seen; i += 16)
            ++looked, pieces += bodyIn(shots[i]) > 0;
    }
    Report("b9", "the whole recording: one change till the picture's black, at the end of the throw while nothing of his gear or legs is in either eye's picture, and none back", shots.size() > 1000 &&
               changes == 1 && changedAt > 0 && shots[changedAt].ms > 6297 && shots[changedAt].ms <= 6391 && last && blindLying == 0 && before == 0 && next > 0 && pieces == looked && looked > 20,
           "%zu pictures over %.1f s, %d of them till it's black (14:41.2): %d change, at 14:%.2f; his chest up to %.0f degrees below level before it, %.0f and more after; of his gear and legs "
           "%d px in the last picture with them, %d and %d in the next two had they stayed, some in %d of %d pictures looked at from there",
           shots.size(), shots.empty() ? 0.0 : shots.back().ms / 1000.0, seen, changes, changedAt < 0 ? 0.0 : 27.99 + shots[changedAt].ms / 1000.0,
           std::asin(std::clamp(downBefore, -1.0f, 1.0f)) / kDeg, std::asin(std::clamp(downAfter, -1.0f, 1.0f)) / kDeg, before, then, next, pieces, looked);
}

// ---- b12: his arms with his body out, no hand before the camera ----
// The two palm bones' matrices in a picture's palette of the body's depth pass, and the camera's way back (the pictures are level).
void BackOf(const Way& w, float* back) {
    const float y = w.yaw * kDeg;
    back[0] = std::sin(y), back[1] = 0, back[2] = std::cos(y);
}
int ArmPixels(const Placed& p, const Way& way, bool depth, int size, float* nearest = nullptr) {  // his gloves, fingers and sleeves in both eyes' pictures, the head level (with his body left out);
    int n = 0;                                                                                    // nearest: the degrees from a picture's middle to the nearest pixel of them
    for (int side : {-1, 1}) {
        const Eye eye = EyeOf(way, {}, side, kHeadset);
        dimaview::Picture pic(size);
        if (depth)
            for (int d : {kBodyDepth, kHandsDepth})
                Into(pic, eye, p, d, true, true);
        else
            for (int d : {kGloves, kFingers, kSleeves})
                Into(pic, eye, p, d, true, true);
        for (size_t i = 0; i < pic.px.size(); ++i)
            if (pic.px[i].front >= 0) {
                ++n;
                const float u = ((i % size) + 0.5f) * 2 / size - 1, v = ((i / size) + 0.5f) * 2 / size - 1;
                if (nearest)
                    *nearest = std::min(*nearest, std::atan(std::hypot(u, v) * eye.tangent) / kDeg);
            }
    }
    return n;
}
void TheArms(const std::string& folder) {
    const int entry[2] = {dimabody::PalmEntry(kBodyDepth, 0), dimabody::PalmEntry(kBodyDepth, 1)};
    int failures = 0;
    std::string what;
    auto expect = [&](bool ok, const char* name) {
        if (!ok)
            ++failures, what += std::string(what.empty() ? "" : "; ") + name;
    };
    expect(entry[0] >= 0 && entry[1] >= 0 && dimabody::PalmEntry(kGear, 0) < 0 && dimabody::PalmEntry(kGloves, 1) >= 0, "the palms' bones not where the mesh's palettes have them");
    if (failures) {
        Report("b12", "his arms with his body out", false, "%s", what.c_str());
        return;
    }
    // The palms by those bones against the gloves' own points round each, at the recorded moments.
    const Section& gloves = g_draw[kGloves];
    float worst = 0.0f;
    auto palette = [&](int pose, int draw, int at, float* m) {
        const int b = dimaarms::IndexIn(kPoseBones, static_cast<int>(sizeof(kPoseBones)), g_draw[draw].skeleton[at]);
        for (int r = 0; r < 12; ++r)
            m[r] = b >= 0 ? kPoses[pose].m[b][r] / 10000.0f : 0.0f;
    };
    int moments = 0, gone = 0, left = 0, sleeveToday = 0, raised = 0;
    float nearestOut = -1.0f, farthestIn = 1.0f;
    for (int i = 0; i < kPoseCount; ++i) {
        float bones[2][12];
        const float* palms[2] = {bones[0], bones[1]};
        for (int h = 0; h < 2; ++h) {
            palette(i, kBodyDepth, entry[h], bones[h]);
            double mean[3] = {}, rest[3] = {}, n = 0;
            for (size_t v = 0; v < gloves.v.size(); ++v)
                for (int k = 0; k < 4; ++k)
                    if (const int bone = gloves.v[v].weight[k] ? gloves.skeleton[gloves.v[v].bone[k]] : -1; h ? bone == 122 || bone == 123 : bone == 50) {
                        for (int c = 0; c < 3; ++c)
                            mean[c] += g_posed[i].at[kGloves][v * 3 + c], rest[c] += gloves.v[v].p[c];
                        ++n;
                        break;
                    }
            double off = 0;
            for (int r = 0; r < 3; ++r) {
                const double by = (bones[h][r * 4] * rest[0] + bones[h][r * 4 + 1] * rest[1] + bones[h][r * 4 + 2] * rest[2]) / n + bones[h][r * 4 + 3];
                off += (by - mean[r] / n) * (by - mean[r] / n);
            }
            worst = std::max(worst, static_cast<float>(std::sqrt(off)));
        }
        const Way& way = *g_posed[i].way;
        double camera[3];
        float back[3], ahead = 0.0f;
        CameraOf(way, camera), BackOf(way, back);
        expect(dimabody::NearerPalm(palms, camera, back, ahead), "a recorded hand's place not known");
        dimabody::Watch w;
        bool changed = false;
        const bool out = dimabody::Step(w, 1, true, false, way.spine, camera, changed), arms = dimabody::StepArms(w, 1, palms, camera, back, changed);
        if (out) {
            ++moments, gone += arms;
            nearestOut = std::max(nearestOut, ahead);
            left += arms ? 0 : ArmPixels(g_posed[i], way, false, 240) + ArmPixels(g_posed[i], way, true, 240);
            sleeveToday += ArmPixels(g_posed[i], way, false, 240);
        } else {
            expect(!arms, "his arms gone with his body in");
            if (ahead > dimabody::kHandBack)
                ++raised, farthestIn = std::min(farthestIn, ahead);
        }
    }
    expect(worst < 0.005f, "a palm by its bone more than 5 mm from the gloves' own");
    expect(moments >= 3 && gone == moments && left == 0 && sleeveToday > 0, "something of him left in a picture after the throw");
    expect(raised >= 1, "no raised hand among the moments before it");

    // Made hands: both bones put so that the palm stands at an angle off the camera's way, the other behind it.
    const Way* lying = nullptr;
    for (const Way& w : kWay)
        if (WordAt(w))
            lying = &w;
    long long words = 0, wrong = 0;
    if (lying) {
        double camera[3];
        float back[3];
        CameraOf(*lying, camera), BackOf(*lying, back);
        const float side[3] = {back[2], 0, -back[0]};  // (to the camera's right)
        auto put = [&](int hand, float degrees, float reach, float* m) {
            const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            std::memcpy(m, id, sizeof(id));
            for (int r = 0; r < 3; ++r) {
                const float way = -back[r] * std::cos(degrees * kDeg) + side[r] * std::sin(degrees * kDeg);
                m[r * 4 + 3] = static_cast<float>(camera[r]) + way * reach - dimabody::kPalm[hand][r];
            }
        };
        float m[2][12];
        const float* palms[2] = {m[0], m[1]};
        bool changed = false;
        auto run = [&](dimabody::Watch& w, uint32_t frame, float left0, float right0, bool known = true, bool fight = false) {
            put(0, left0, 0.6f, m[0]), put(1, right0, 0.7f, m[1]);
            bool body = false;
            dimabody::Step(w, frame, true, fight, lying->spine, camera, body);
            return dimabody::StepArms(w, frame, known ? palms : nullptr, camera, back, changed);
        };
        for (int hand : {0, 1})
            for (int a = 0; a <= 180; ++a) {
                dimabody::Watch w;
                const bool out = run(w, 1, hand ? 150.0f : static_cast<float>(a), hand ? static_cast<float>(a) : 150.0f);
                ++words, wrong += a < 70 ? out : a > 70 ? !out : 0;
            }
        expect(wrong == 0, "gone with a palm within 70 degrees of the camera's way, or drawn with none");
        // Steady: a palm shaking 3 degrees about either limit changes the word once at the most.
        for (float middle : {70.0f, 62.0f})
            for (bool was : {false, true}) {
                dimabody::Watch w;
                uint32_t frame = 1;
                run(w, ++frame, was ? 120.0f : 20.0f, 150.0f);
                int changes = 0;
                for (int i = 0; i < 400; ++i) {
                    run(w, ++frame, middle + 3.0f * std::sin(i * 2.1f), 150.0f);
                    changes += changed;
                }
                expect(changes <= 1, "more than one change with a palm shaking about a limit");
            }
        // A hand brought before the camera brings both back, and takes them again when it's gone; a picture's word the same whatever comes after it in it.
        dimabody::Watch w;
        expect(run(w, 1, 120, 140) && changed, "not gone with both palms far off");
        expect(dimabody::StepArms(w, 1, nullptr, nullptr, nullptr, changed) && !changed, "another word inside a picture");
        expect(run(w, 2, 64, 140) && !changed, "back with the nearer palm 64 degrees off");
        expect(!run(w, 3, 50, 140) && changed, "not back with a hand before the camera");
        expect(!run(w, 4, 66, 140) && !changed && run(w, 5, 75, 140) && changed, "not gone again with the hand gone");
        // Not known: held three pictures, then drawn; never in a fist fight's run (his body in), never in play.
        bool held = true;
        for (uint32_t f = 6; f <= 8; ++f)
            held = held && run(w, f, 120, 140, false) && !changed;
        expect(held && !run(w, 9, 120, 140, false) && changed, "not held three pictures, or longer");
        expect(run(w, 10, 120, 140) && !run(w, 11, 120, 140, true, true) && changed, "gone in a fist fight's run");
        dimabody::Watch play;
        bool body = false;
        dimabody::Step(play, 1, false, false, lying->spine, camera, body);
        put(0, 150, 0.6f, m[0]), put(1, 150, 0.6f, m[1]);
        expect(!dimabody::StepArms(play, 1, palms, camera, back, changed), "gone in play");
        // No place: a bone folded on a point, no number, none, a camera's way that isn't one long.
        float folded[12] = {0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1}, odd[12], ahead = 0.0f;
        std::memcpy(odd, m[0], sizeof(odd));
        odd[7] = NAN;
        const float* bad[3][2] = {{folded, m[1]}, {m[0], nullptr}, {odd, m[1]}};
        const float none[3] = {0, 0, 0};
        bool known = dimabody::NearerPalm(palms, camera, none, ahead);
        for (const auto& b : bad)
            known = known || dimabody::NearerPalm(b, camera, back, ahead);
        expect(!known, "a place from a folded bone, no number, no bone or no way to look");
    } else {
        expect(false, "no picture of the way has his body left out");
    }
    Report("b12", "his arms: after the throw not a pixel of him in either eye's picture or its depth, the raised arm as it was; a hand before the camera brings them back", failures == 0,
           "%s; the palms by their bones within %.1f mm; %d moments after the throw, his arms out in %d (the nearer palm %.0f degrees off at the least; today %d px of sleeve in them), %d "
           "before it with a hand up to %.0f degrees off and the arms in; made hands: %lld, %lld wrong",
           failures ? what.c_str() : "all as they should be", worst * 1000, moments, gone, std::acos(std::clamp(nearestOut, -1.0f, 1.0f)) / kDeg, sleeveToday, raised,
           std::acos(std::clamp(farthestIn, -1.0f, 1.0f)) / kDeg, words, wrong);

    // The whole recording.
    std::vector<uint8_t> d;
    if (!dimaview::ReadFile(folder + "\\ending_1216\\ending_own_allrec.bin", d)) {
        Skip("b12r", "the whole recording", "no ending_1216\\ending_own_allrec.bin in the folder");
        return;
    }
    struct Shot {
        int frame = -1, ms = 0;
        size_t at[dimaarms::kDrawCount] = {};
    };
    std::vector<Shot> shots;
    for (size_t p = 0; p + 32 <= d.size();) {
        int32_t h[8];
        std::memcpy(h, &d[p], 32);
        const size_t n = h[7] > 0 && h[7] <= 60 ? static_cast<size_t>(h[7]) * 48 : 0;
        if (!n || p + 32 + n > d.size())
            break;
        if (const int draw = h[0] > 0 && h[3] >= 0 ? dimaarms::DrawOf(h[0], h[3], 0) : -1; draw >= 0) {
            if (shots.empty() || shots.back().frame != h[1])
                shots.push_back({h[1], h[6], {}});
            if (!shots.back().at[draw])
                shots.back().at[draw] = p + 32;
        }
        p += 32 + n;
    }
    auto eyesAt = [](int ms, bool& known) {  // (b9's)
        int i = 0;
        while (i + 1 < kWays && kWay[i + 1].ms <= ms)
            ++i;
        Way at = kWay[i];
        known = true;
        if (i + 1 < kWays && ms > kWay[i].ms) {
            const float t = static_cast<float>(ms - kWay[i].ms) / (kWay[i + 1].ms - kWay[i].ms);
            known = kWay[i + 1].ms - kWay[i].ms < 1200;
            for (int r = 0; r < 3; ++r)
                at.eye[r] += (kWay[i + 1].eye[r] - at.eye[r]) * t;
            at.yaw += (kWay[i + 1].yaw - at.yaw) * t;
        }
        return at;
    };
    auto armsIn = [&](const Shot& shot, float* nearest) {
        bool known = false;
        const Way way = eyesAt(shot.ms, known);
        Placed placed;
        for (int c = 0; c < dimaarms::kDrawCount; ++c) {
            if (!shot.at[c])
                return -1;
            std::vector<float> pal(dimaarms::kPaletteBones * 12, 0.0f);
            std::memcpy(pal.data(), &d[shot.at[c]], static_cast<size_t>(dimaarms::kDraws[c].boneCount) * 48);
            dimaview::Skin(g_draw[c], pal.data(), placed.at[c]);
        }
        return ArmPixels(placed, way, false, 240, nearest);
    };
    dimabody::Watch w;
    int bodyAt = -1, armsAt = -1, changes = 0, seen = 0;
    bool last = false;
    for (int i = 0; i < static_cast<int>(shots.size()) && shots[i].ms < 13200; ++i, ++seen) {  // (b9's kBlack)
        float spine[12], m[2][12], back[3];
        const float* palms[2] = {m[0], m[1]};
        std::memcpy(spine, &d[shots[i].at[kBodyDepth] + dimabody::SpineEntry(kBodyDepth) * 48], sizeof(spine));
        for (int h = 0; h < 2; ++h)
            std::memcpy(m[h], &d[shots[i].at[kBodyDepth] + entry[h] * 48], sizeof(m[h]));
        bool known = false, changed = false;
        double camera[3];
        const Way way = eyesAt(shots[i].ms, known);
        CameraOf(way, camera), BackOf(way, back);
        dimabody::Step(w, static_cast<uint32_t>(i + 1), true, false, spine, known ? camera : nullptr, changed);
        if (changed && bodyAt < 0)
            bodyAt = i;
        last = dimabody::StepArms(w, static_cast<uint32_t>(i + 1), palms, known ? camera : nullptr, known ? back : nullptr, changed);
        changes += changed;
        if (changed && armsAt < 0)
            armsAt = i;
    }
    int before = -1, earlier = -1, pieces = 0, looked = 0, most = 0;
    float corner = 180.0f, in = 180.0f;  // (the headset's picture ends 50 degrees off at its sides, 59 in its corners)
    if (armsAt > 3) {
        before = armsIn(shots[armsAt - 1], &corner), earlier = armsIn(shots[armsAt - 3], nullptr);
        for (int i = armsAt; i < seen; i += 16) {
            const int px = armsIn(shots[i], &in);
            ++looked, pieces += px > 0, most = std::max(most, px);
        }
    }
    Report("b12r", "the whole recording: his arms go in the very picture his body goes, once, till the black; in the last picture with them they were leaving it by themselves, what's left in its corner",
           shots.size() > 1000 && armsAt > 3 && armsAt == bodyAt && changes == 1 && last && before >= 0 && before < earlier / 3 && before < 240 && corner > 55.0f && pieces > 10 && in < 45.0f,
           "%d pictures till the black, gone from 14:%.2f on (his body from 14:%.2f), %d change; of them %d px of the two pictures' 115200 in the last with them (%d two before it), %.0f "
           "degrees from the middle and more; of %d pictures looked at after it %d would have had his sleeve in them, up to %d px and to %.0f degrees from the middle; the nearer palm never under "
           "%.0f degrees off",
           seen, armsAt < 0 ? 0.0 : 27.99 + shots[armsAt].ms / 1000.0, bodyAt < 0 ? 0.0 : 27.99 + shots[bodyAt].ms / 1000.0, changes, before, earlier, corner, looked, pieces, most, in,
           std::acos(std::clamp(w.handMost, -1.0f, 1.0f)) / kDeg);
}

// ---- b10: the wiring ----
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
        Skip("b10", "the wiring", "src\\skin.cpp not beside the build folder nor in the working folder");
        return;
    }
    const std::string hook = BodyOf(skin, "void DrawIndexed(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {"), out = BodyOf(skin, "\nDimaOut DimaBodyOut("),
                      lock = BodyOf(skin, "void LockBody(uint8_t* data, UINT size) {"), drawn = BodyOf(skin, "bool DrawDimaArms("), hanging = BodyOf(skin, "static bool SceneArmsOut(");
    const bool word = Count(skin, "weaponwords::WordAt(line, \"dimabody\")") == 1 && Count(skin, "int dimaBody = dimabody::kDefault;") == 1 &&
                      Count(skin, "g_dimaBody.store(dimabody::kDefault != 0, std::memory_order_relaxed);") == 1 &&
                      Count(skin, "if (g_dimaBody.exchange(dimaBody != 0, std::memory_order_relaxed) != (dimaBody != 0))\n        Log(\"Dima's body: %s\"") == 1 && dimabody::kDefault == 1;
    // Off: nothing worked out, the game's own draw as it was. (Asked at one more place, for his arms hanging idle in a scene, hangarms.h: his body drawn there
    // with his arms folded unless this leaves it out anyway, so off that draw is its own as without this word; and asked once a draw, there or here, never both.)
    const bool off = Count(out, "if (!g_dimaBody.load(std::memory_order_relaxed))\n        return DimaOut::kNone;") == 1 && out.find("if (!g_dimaBody.load(") < out.find("t_upload") &&
                     Count(hook, "const DimaOut bodyOut = dimaDraw >= 0 ? DimaBodyOut(ctx, dimaDraw) : DimaOut::kNone;\n        CollarsInScene collars(which, ctx, bodyOut == DimaOut::kAll ? -1 : dimaDraw);") == 1 &&
                     Count(hook, "        if (bodyOut == DimaOut::kNone)\n            g_origDrawIndexed[which](ctx, "
                                 "count, start, base);\n        else if (bodyOut == DimaOut::kBody)\n            for (const dimabody::Run& run : dimabody::KeptOf(dimaDraw))\n                "
                                 "g_origDrawIndexed[which](ctx, run.count, start + run.first, base);\n") == 1 &&
                     Count(hanging, "if (folded == hangarms::Folded::kNone)\n            return false;\n") == 1 &&
                     Count(hanging, "if (folded == hangarms::Folded::kSome && (dimaDraw < 0 || DimaBodyOut(ctx, dimaDraw) == DimaOut::kNone))\n            DrawWithPalette(") == 1 &&
                     hanging.find("return false;", hanging.find("DimaBodyOut(")) == std::string::npos && Count(skin, "DimaBodyOut(") == 3;
    // The ends after the draws with his body left out, "dimasleeve" on or not; none of it in the draws the mod places.
    const bool ends = Count(hook, "if (dimaDraw >= 0 && bodyOut != DimaOut::kAll && (bodyOut == DimaOut::kBody || g_dimaSleeve.load(std::memory_order_relaxed)) &&\n            "
                                  "DrawSleeveEnd(which, ctx, base, dimaDraw, nullptr))") == 1 &&
                      Count(drawn, "dimabody") == 0 && Count(drawn, "DimaBodyOut") == 0;
    // The game's camera noted only with the word, once a picture, the head's place off it, before either eye's.
    const size_t noted = lock.find("if (g_dimaBody.load(std::memory_order_relaxed) && g_dimaCamera.frame != std::max<uint32_t>(l.frame, 1)) {"), shifted = lock.find("viewturn::ShiftPerView(");
    const bool camera = noted != std::string::npos && shifted != std::string::npos && noted < shifted && Count(lock, "g_dimaCamera.eye[i] = v.eye[i] - build.move[i];") == 1 &&
                        noted > lock.find("case viewturn::kBodyTurned:");
    const bool scripted = Count(out, "const bool scripted = camera::BodyTurnWanted();") == 1 && Count(out, "const bool fight = input::QteFightLive();") == 1 &&
                          Count(out, "dimabody::Step(g_dimaWatch, frame, scripted, fight, spine, known ? g_dimaCamera.eye : nullptr, changed)") == 1;
    // His spine from the mod's own copy of the bones of this very draw, the player's own: never another palette's entry taken for it.
    const bool bones = Count(out, "const bool own = entry >= 0 && u.resource && u.bytes.size() == kGloveUploadSize && PlayersOwn(u.bytes) && BoundSlot(ctx, u.resource) >= 0;") == 1 &&
                       Count(out, "const float* spine = own ? ") == 1;
    // His arms' word straight after his body's, at the same draw, by the same camera's way; every draw of his left out with it, the sleeves' ends too.
    const bool arms = Count(out, "const float* const palms[2] = {own && left >= 0 ? bones + left * 12 : nullptr, own && right >= 0 ? bones + right * 12 : nullptr};") == 1 &&
                      Count(out, "arms = dimabody::StepArms(g_dimaWatch, frame, palms, known ? g_dimaCamera.eye : nullptr, known ? g_dimaCamera.rows + 6 : nullptr, armsChanged);") == 1 &&
                      out.find("dimabody::Step(g_dimaWatch") < out.find("dimabody::StepArms(g_dimaWatch") && Count(out, "return !out ? DimaOut::kNone : arms ? DimaOut::kAll : DimaOut::kBody;") == 1;
    Report("b10", "the wiring: the word alone, off without a line or a file, said when it changes; off, the draws as they were; the sleeves closed with his body left out; the game's own camera, only in a "
                  "scripted picture, the fist fight's run told",
           word && off && ends && camera && scripted && bones && arms, "his arms' word %s; word %s, off as before %s, the ends %s, the camera %s, scripted pictures only and the fight's run %s, that draw's own bones %s", arms ? "yes" : "NO", word ? "yes" : "NO",
           off ? "yes" : "NO", ends ? "yes" : "NO", camera ? "yes" : "NO", scripted ? "yes" : "NO", bones ? "yes" : "NO");
}

// ---- b11: the platform's fight stays the game's ----
// By the game's own log of 2026-12-16 (build\logs\bf3vr_1216_1200_ending_dimabody_loadeye.log: the fight and the ending with the word on, then without the fight
// in it), in ms from 11:55:31.694, the fight's triggers live: its three prompts and its Stop, and where the word came on and went in either scene.
void TheFight() {
    struct Logged {
        int ms;
        float below, at[3];  // his chest's degrees below level, the camera in the spine's axes
    };
    constexpr int kPrompts[3][2] = {{2512, 2895}, {10230, 10598}, {15204, 15569}}, kStop = 22362, kFightScene[2] = {400, 22700}, kEndingScene[2] = {24200, 58700};
    constexpr Logged kFightOn = {2900, 67, {-0.063f, 1.736f, -0.051f}}, kFightOff = {3670, 46, {0.141f, 1.704f, 0.021f}}, kEndingOn = {46128, 48, {-0.001f, 1.728f, -0.044f}},
                     kEndingOff = {57790, 10, {-0.008f, 1.666f, 0.007f}}, kElsewhere = {0, -20, {0.0f, 1.70f, 0.10f}};
    struct Tally {
        int fight = 0, ending = 0, changes = 0, first = -1;
        uint32_t kept = 0;
    } with, without;
    int lastLive = -1;
    for (const bool told : {true, false}) {
        Tally& c = told ? with : without;
        dimabody::Watch w;
        qte::FightLive run;
        uint32_t frame = 0;
        for (int ms = 0; ms < kEndingScene[1]; ms += 14) {
            bool prompt = false;
            for (const int* p : kPrompts)
                prompt = prompt || (ms >= p[0] && ms < p[1]);
            const bool live = qte::FightStep(run, prompt, false, ms < kStop ? 1 : 0, 1000000ull + ms);
            if (live)
                lastLive = std::max(lastLive, ms);
            const bool scripted = (ms >= kFightScene[0] && ms < kFightScene[1]) || ms >= kEndingScene[0];
            const Logged& l = ms >= kEndingOff.ms ? kEndingOff : ms >= kEndingOn.ms ? kEndingOn : ms >= kFightOff.ms && ms < kFightOff.ms + 14 ? kFightOff : ms >= kFightOn.ms && ms < kFightOff.ms ? kFightOn : kElsewhere;
            const float b = l.below * kDeg, spine[12] = {1, 0, 0, 0.2f, 0, std::cos(b), -std::sin(b), 3.0f, 0, std::sin(b), std::cos(b), 0.1f};
            double camera[3];
            for (int r = 0; r < 3; ++r)
                camera[r] = spine[r * 4] * l.at[0] + spine[r * 4 + 1] * l.at[1] + spine[r * 4 + 2] * l.at[2] + spine[r * 4 + 3];
            bool changed = false;
            const bool out = dimabody::Step(w, ++frame, scripted, told && live, spine, camera, changed);
            (ms < kFightScene[1] ? c.fight : c.ending) += out;
            c.changes += changed;
            if (out && c.first < 0)
                c.first = ms;
        }
        c.kept = w.fight;
    }
    const int filmed = (kFightOff.ms - kFightOn.ms) / 14, atEnd = (kEndingOff.ms - kEndingOn.ms) / 14;
    Report("b11", "the platform's fight by its own log's times: his body in all of it as the game draws it, in the ending left out as filmed",
           with.fight == 0 && with.kept >= static_cast<uint32_t>(filmed) && with.kept <= static_cast<uint32_t>(filmed) + 2 && std::abs(with.ending - atEnd) <= 2 && with.changes == 2 &&
               with.first >= kEndingOn.ms && with.first < kEndingOn.ms + 14 && without.fight >= filmed && without.ending == with.ending && without.changes == 4 && lastLive < kStop &&
               lastLive > kFightOff.ms + 3000 && kEndingOn.ms - lastLive > 20000,
           "of the fight's pictures out of %d (%d without the fight in it, as filmed; %u kept), of the ending's out of %d either way; the fight's run live till %.1f s after the last of them and over "
           "%.1f s before the ending's first",
           with.fight, without.fight, with.kept, with.ending, (kPrompts[0][1] + static_cast<int>(qte::kFightGap) - kFightOff.ms) / 1000.0, (kEndingOn.ms - lastLive) / 1000.0);
}

// ---- The pictures ----
void LitInto(dimaview::Lit& pic, const Eye& eye, const Placed& p, bool bodyOut) {
    static const float kColours[5][3] = {{205, 120, 70}, {70, 72, 78}, {225, 175, 140}, {95, 120, 185}, {120, 150, 95}};  // the gear orange, the legs blue, the sleeves green
    for (int d : {kGear, kGloves, kLegs, kFingers, kSleeves}) {
        TrianglesOf(d, bodyOut, [&](const uint16_t* t) { dimaview::LitTriangle(pic, eye, p.at[d], p.normal[d], t, g_out[d], kColours[d]); });
        if (const dimasleeve::End end = dimasleeve::EndOf(d); bodyOut)
            for (int i = 0; i + 2 < end.count; i += 3)
                dimaview::LitTriangle(pic, eye, p.at[d], p.normal[d], end.index + i, g_out[d], kColours[d]);
    }
}
void Pictures(const std::string& folder) {
    auto save = [&](const char* name, const Look& look) {
        dimaview::Sheet sheet(400, kPoseCount, 4);
        for (int i = 0; i < kPoseCount; ++i)
            for (int eye = 0; eye < 2; ++eye)
                for (int word = 0; word < 2; ++word) {
                    dimaview::Lit pic(400);
                    LitInto(pic, EyeOf(*g_posed[i].way, look, eye ? 1 : -1, kHeadset), g_posed[i], word && WordAt(*g_posed[i].way));
                    sheet.Put(i, word * 2 + eye, pic);
                }
        const std::string path = folder + "\\dimabody_" + name + ".png";
        std::printf("     %s: %s\n", sheet.Save(path) ? "written" : "NOT written", path.c_str());
    };
    std::printf("     columns:");
    for (const Placed& p : g_posed)
        std::printf(" %s;", p.way->picture);
    std::printf(" rows: the left and the right eye as today, the left and the right with the word\n");
    save("level", {});
    save("down35", {0, 35, {}});
    save("turned", {35, 20, {}});
    for (const Placed& p : g_posed)
        for (int word = 0; word < 2; ++word)
            for (int eye = 0; eye < 2; ++eye) {
                dimaview::Lit pic(480);
                LitInto(pic, EyeOf(*p.way, {}, eye ? 1 : -1, kGamePicture), p, word && WordAt(*p.way));
                const std::string path = folder + "\\beside_" + std::string(p.way->picture).substr(0, 5) + (eye ? "_right" : "_left") + (word ? "_word.png" : "_today.png");
                if (!dimaview::WritePng(path, 480, 480, pic.rgb))
                    std::printf("     NOT written: %s\n", path.c_str());
            }
}

}  // namespace

int main(int argc, char** argv) {
    SetPriorityClass(GetCurrentProcess(), IDLE_PRIORITY_CLASS);
    std::string survey = "build\\survey", pictures;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "draw") == 0 && i + 1 < argc)
            pictures = argv[++i];
        else
            survey = argv[i];
    if (!LoadMesh()) {
        Skip("b1-7", "his mesh", "no build\\gamemesh\\arms1p_rus_mesh beside the build folder nor in the working folder");
    } else {
        PlaceAll();
        WhatStays();
        Shell();
        TheWay();
        ThePieces();
        if (!pictures.empty())
            Pictures(pictures);
    }
    OneWord();
    if (g_draw[kBodyDepth].index.empty())
        Skip("b9", "the whole recording", "no mesh to draw");
    else
        Recording(survey);
    if (g_draw[kBodyDepth].index.empty())
        Skip("b12", "his arms", "no mesh to draw");
    else
        TheArms(survey);
    Wiring();
    TheFight();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
