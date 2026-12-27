// The skin of the six hands the game draws (the Marines' gloves, Dima's, Blackburn's bare hands; the left and the right of each), as few points of it as
// say where it touches anything: src/palmskin.h, which src/palmflat.h lays a hand on a wall by. Only WHICH vertices of the game's they are is written there: the
// running mod takes the rest from the game's own buffer (src/palmskinread.h, whose sums are used here too), the tests from the local files this writes besides. From each hand's own mesh (tools/handinmesh.h; a right
// hand as the left hand it's the mirror image of), posed flat, relaxed, bent back and as a fist: for every direction the furthest point of each part of it
// is to be one of these to within kError (kFine on the palm's side of a hand that's flat). And how a flat hand lies: on its heel and the pads under its
// index's and little finger's knuckles.
//   palmskin <build folder> [src\palmskin.h [build\survey]]      (without a file: only the numbers; the folder: palmskin.bin and palmskin_hands.bin into it)
// The face a flat hand lies on and its middle there stay as src\palmskin.h has them, what the rule was tuned on (the hand it's measured by, palmflat.h's laid one, has
// changed a little since); "face" as the last word measures them anew.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/palmflat.h"
#include "../src/palmskinread.h"
#include "handinmesh.h"
#include "holdsweep/hand.h"
#include "palmskinfile.h"

namespace {

constexpr float kError = 0.0011f, kFine = 0.0005f;
constexpr float kCover = 0.0065f;  // and on the palm's side no skin further than this from one: an edge pressed between two
constexpr float kSame12[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};

struct Got {
    std::vector<palmflat::SkinPoint> points;
    std::vector<palmflat::SkinVertex> of;  // which vertices they are
    float down[3], centre[3], worst, up = 0.0f;
    std::vector<float> off;  // the heel, the index's pad, the little finger's: how far off the face it lies on
};

std::vector<std::array<float, 3>> Directions(int n) {  // (evenly over the ball)
    std::vector<std::array<float, 3>> d;
    for (int i = 0; i < n; ++i) {
        const float z = 1.0f - 2.0f * (static_cast<float>(i) + 0.5f) / static_cast<float>(n), r = std::sqrt(1.0f - z * z), a = 2.39996323f * static_cast<float>(i);
        d.push_back({r * std::cos(a), r * std::sin(a), z});
    }
    return d;
}

// The game's vertices of each draw the hands are in (palmskinread::kDraw), from its first.
std::vector<uint8_t> g_draw[palmskinread::kDraws];
bool LoadDraw(int d, const std::string& stem) {
    const auto vb = meshdump::ReadAll(stem + "vb0.bin");
    std::ifstream text(stem + "dump.txt");
    size_t offset = 0;
    for (std::string line; std::getline(text, line);) {
        std::istringstream in(line);
        std::string w, a, b;
        int n = 0, stride = 0;
        if (in >> w >> n && w == "vb")
            in >> a >> stride >> b >> offset;
    }
    if (vb.size() <= offset)
        return false;
    g_draw[d].assign(vb.begin() + static_cast<ptrdiff_t>(offset), vb.end());
    return true;
}

// A vertex as the mod reads it: its shares of the bones that move it.
palmflat::SkinVertex VertexOf(const HandMesh& h, int which, size_t i, int finger, int part) {
    const int draw = which / 2 == 0 ? palmskinread::kMarines : which / 2 == 2 ? palmskinread::kBare : palmskinread::kDimasGloves + (h.from[i] >> 16);
    return {static_cast<uint16_t>(h.from[i] & 0xFFFF), static_cast<uint8_t>(draw), static_cast<int8_t>(finger), static_cast<uint8_t>(part)};
}
palmflat::SkinPoint PointOf(const palmflat::SkinVertex& v, int which) {
    static palmskinread::Twins s_twins[palmskinread::kDraws][2];
    static const bool s_made = [] {
        for (int d = 0; d < palmskinread::kDraws; ++d)
            s_twins[d][0] = palmskinread::TwinsOf(d, false), s_twins[d][1] = palmskinread::TwinsOf(d, true);
        return true;
    }();
    (void)s_made;
    return palmskinread::Point(&g_draw[v.draw][v.at * static_cast<size_t>(palmskinread::kStride)], s_twins[v.draw][which % 2], which % 2 == 1, v.finger, v.part);
}

void PosesOf(std::vector<std::array<float, handpose::kBones * 12>>& out) {
    const auto add = [&](const handpose::JointPose& p) {
        out.emplace_back();
        handpose::PoseJoints(p, 1.0f, reinterpret_cast<float(*)[12]>(out.back().data()), 1.0f);
    };
    handpose::JointPose flat, back, bent;
    for (int f = 0; f < 4; ++f) {
        const float b[3] = {-22.0f, -4.0f, -6.0f}, c[3] = {40.0f, 45.0f, 30.0f};
        for (int d = 0; d < 3; ++d)
            back.finger[f][d] = b[d], bent.finger[f][d] = c[d];
    }
    back.thumbOut = -20.0f, bent.thumbOut = 15.0f, bent.thumbKnuckle = 25.0f, bent.thumbLast = 30.0f;
    add(flat), add(back), add(bent);
    for (const float curl : {0.0f, 1.0f}) {
        handpose::Fingers g;
        for (float& c : g.curl)
            c = curl;
        g.thumb = curl;
        out.emplace_back();
        handpose::Pose(g, 1.0f, reinterpret_cast<float(*)[12]>(out.back().data()));
    }
}

// Skin of a finger's first part that folds at its knuckle: it stays where it is, whatever the finger does.
bool Fold(const HandMesh& h, size_t i) {
    const int set = h.setOf[i];
    if (set < 5 || set == 21 || (set - 1) % 4 != 1)
        return false;
    float most = 0.0f, sum = 0.0f;
    for (const float w : h.v[i].weight)
        most = std::max(most, w), sum += w;
    return most < 0.79f * sum;
}

Got Measure(const HandMesh& h, int which) {
    Got g;
    std::vector<std::array<float, handpose::kBones * 12>> poses;
    PosesOf(poses);
    const auto ways = Directions(260);
    float palmSide[3];
    handpose::PalmNormal(palmSide);
    meshdump::Normalize(palmSide);
    g.worst = 0.0f;
    float joint[5][4][3], middle[3], towards[3];
    handpose::Joints(joint);
    Sub(joint[2][0], armik::kWrist, towards);
    meshdump::Normalize(towards);
    for (int k = 0; k < 3; ++k)  // (the middle: between the wrist and the middle and ring fingers' knuckles, a little nearer those)
        middle[k] = 0.45f * armik::kWrist[k] + 0.275f * (joint[2][0][k] + joint[3][0][k]);
    // (A few vertices of the buffer aren't of the hand at all.)
    std::vector<bool> drawn(h.v.size(), false);
    int strays = 0;
    for (const int i : h.tris)
        drawn[static_cast<size_t>(i)] = true;
    for (size_t i = 0; i < h.v.size(); ++i) {
        float d[3];
        Sub(h.v[i].pos, middle, d);
        if (drawn[i] && std::sqrt(Dot3(d, d)) > 0.25f && h.setOf[i] != 21)
            drawn[i] = false, ++strays;
    }
    std::printf("%s: %d vertices far from it left out\n", h.name.c_str(), strays);
    std::vector<float> normal(h.v.size() * 3);
    for (size_t t = 0; t + 2 < h.tris.size(); t += 3) {
        float e1[3], e2[3], c[3];
        const float* a = h.v[static_cast<size_t>(h.tris[t])].pos;
        Sub(h.v[static_cast<size_t>(h.tris[t + 1])].pos, a, e1), Sub(h.v[static_cast<size_t>(h.tris[t + 2])].pos, a, e2), Cross3(e1, e2, c);
        for (int k = 0; k < 3; ++k)
            for (int i = 0; i < 3; ++i)
                normal[static_cast<size_t>(h.tris[t + static_cast<size_t>(k)]) * 3 + static_cast<size_t>(i)] += c[i];
    }
    {
        // (Which way round its triangles go: out of the palm on the palm's side.)
        float sum = 0.0f;
        for (size_t i = 0; i < h.v.size(); ++i) {
            float d[3];
            Sub(h.v[i].pos, middle, d);
            meshdump::Normalize(&normal[i * 3]);
            if (drawn[i] && h.setOf[i] == 0)
                sum += Dot3(&normal[i * 3], palmSide) * (Dot3(d, palmSide) > 0.0f ? 1.0f : -1.0f);
        }
        if (sum < 0.0f)
            for (float& v : normal)
                v = -v;
    }
    for (int set = 0; set < 21; ++set) {
        std::vector<int> of;
        for (size_t i = 0; i < h.v.size(); ++i)
            if (h.setOf[i] == set && drawn[i])
                of.push_back(static_cast<int>(i));
        const int finger = set == 0 ? -1 : (set - 1) / 4, part = set == 0 ? 0 : (set - 1) % 4;
        if (of.empty())
            continue;
        // Its place in every pose, by the table's own shares (what rounding them leaves out shows in the error).
        std::vector<palmflat::SkinPoint> pts;
        std::vector<palmflat::SkinVertex> ids;
        std::vector<float> at(of.size() * poses.size() * 3), own(of.size() * poses.size() * 3);
        for (size_t i = 0; i < of.size(); ++i) {
            ids.push_back(VertexOf(h, which, static_cast<size_t>(of[i]), finger, part));
            pts.push_back(PointOf(ids.back(), which));
            for (size_t p = 0; p < poses.size(); ++p) {
                const auto bones = reinterpret_cast<const float(*)[12]>(poses[p].data());
                palmflat::Skinned(pts.back(), bones, &at[(i * poses.size() + p) * 3]);
                refit::Posed(h.v[static_cast<size_t>(of[i])], bones, kSame12, &own[(i * poses.size() + p) * 3]);
            }
        }
        const size_t cases = poses.size() * ways.size();
        std::vector<float> most(cases, -1e9f), have(cases, -1e9f);
        const auto along = [&](const std::vector<float>& a, size_t i, size_t c) { return Dot3(&a[(i * poses.size() + c / ways.size()) * 3], ways[c % ways.size()].data()); };
        for (size_t i = 0; i < of.size(); ++i)
            for (size_t c = 0; c < cases; ++c)
                most[c] = std::max(most[c], along(own, i, c));
        // (How far short of the furthest it may be: finer on the palm's side of the flat hand and the one bent back, the first two poses.)
        std::vector<float> scale(cases);
        for (size_t c = 0; c < cases; ++c) {
            const float d = Dot3(ways[c % ways.size()].data(), palmSide);
            scale[c] = c / ways.size() < 2 && d > 0.55f ? 1.0f / kFine : 1.0f / kError;
        }
        for (int n = 0; n < 60; ++n) {
            size_t worst = 0;
            float off = -1.0f;
            for (size_t c = 0; c < cases; ++c)
                if ((most[c] - have[c]) * scale[c] > off)
                    off = (most[c] - have[c]) * scale[c], worst = c;
            if (off <= 1.0f)
                break;
            size_t best = 0;
            float far_ = -1e9f;
            for (size_t i = 0; i < of.size(); ++i)
                if (const float d = along(at, i, worst); d > far_)
                    far_ = d, best = i;
            g.points.push_back(pts[best]), g.of.push_back(ids[best]);
            for (size_t c = 0; c < cases; ++c)
                have[c] = std::max(have[c], along(at, best, c));
        }
        for (size_t c = 0; c < cases; ++c)
            g.worst = std::max(g.worst, most[c] - have[c]);
        // The palm's side of it, covered.
        const auto gap = [&](size_t i) {
            float least = 1.0f;
            for (const auto& p : g.points)
                least = std::min(least, solid::Apart(p.at, pts[i].at));
            return least;
        };
        for (int n = 0; n < 80; ++n) {
            size_t worst = 0;
            float far_ = kCover;
            for (size_t i = 0; i < of.size(); ++i)
                if (Dot3(&normal[static_cast<size_t>(of[i]) * 3], palmSide) > 0.35f)
                    if (const float d = gap(i); d > far_)
                        far_ = d, worst = i + 1;
            if (!worst)
                break;
            g.points.push_back(pts[worst - 1]), g.of.push_back(ids[worst - 1]);
        }
    }
    const auto before = [](const auto& a, const auto& b) { return a.finger != b.finger ? a.finger < b.finger : a.part < b.part; };
    std::stable_sort(g.points.begin(), g.points.end(), before), std::stable_sort(g.of.begin(), g.of.end(), before);
    // How it lies: on its heel and the pads under the index's and the little finger's knuckles, tried again till they're the same three; as near as its
    // furthest skin lets it.
    const auto furthest = [&](const float* way, const std::vector<int>& of) {
        int best = of.front();
        for (const int i : of)
            if (Dot3(h.v[static_cast<size_t>(i)].pos, way) > Dot3(h.v[static_cast<size_t>(best)].pos, way))
                best = i;
        return h.v[static_cast<size_t>(best)].pos;
    };
    std::vector<int> heel, index, little, all;
    for (size_t i = 0; i < h.v.size(); ++i) {
        const int set = h.setOf[i];
        if (!drawn[i])
            continue;
        if (set == 5 || (set == 6 && Fold(h, i)))
            index.push_back(static_cast<int>(i));
        if (set == 17 || (set == 18 && Fold(h, i)))
            little.push_back(static_cast<int>(i));
        if (set == 0 || (set >= 5 && (set - 1) % 4 == 0))
            all.push_back(static_cast<int>(i));
        float d[3];
        Sub(h.v[i].pos, middle, d);
        if (set == 0 && Dot3(d, towards) < -0.02f)
            heel.push_back(static_cast<int>(i));
    }
    std::memcpy(g.down, palmSide, 12);
    for (int i = 0; i < 40; ++i) {
        const float *a = furthest(g.down, heel), *b = furthest(g.down, index), *c = furthest(g.down, little);
        float e1[3], e2[3], n[3];
        Sub(b, a, e1), Sub(c, a, e2), Cross3(e1, e2, n);
        meshdump::Normalize(n);
        if (Dot3(n, palmSide) < 0.0f)
            for (float& v : n)
                v = -v;
        for (int k = 0; k < 3; ++k)
            g.down[k] = 0.5f * (g.down[k] + n[k]);
        meshdump::Normalize(g.down);
    }
    // As it really comes to rest: of all the faces near that one with the whole of it on one side (its thumb out to the side as a laid hand's, the ball of it
    // too), the one its heel and those two pads are nearest to.
    {
        palmflat::Laid laid;
        laid.thumbOut = -28.0f;
        palmflat::Joints joints;
        palmflat::LaidJoints(laid, 0.0f, joints);
        float bones[handpose::kBones][12];
        handpose::PoseJoints(handpose::JointPose{}, 1.0f, bones, 1.0f);
        palmflat::MakeBones(joints, bones);
        std::vector<std::array<float, 3>> skin;
        for (size_t i = 0; i < h.v.size(); ++i) {
            const int set = h.setOf[i];
            if (!drawn[i] || !(set == 0 || set == 2 || (set >= 5 && (set - 1) % 4 == 0) || Fold(h, i)))
                continue;
            skin.emplace_back();
            refit::Posed(h.v[i], bones, kSame12, skin.back().data());
            if (set == 2)  // (the ball of the thumb gives a little)
                for (int k = 0; k < 3; ++k)
                    skin.back()[static_cast<size_t>(k)] -= palmflat::kBall * palmSide[k];
        }
        const auto most = [&](const float* way) {
            float best = -1e9f;
            for (const auto& p : skin)
                best = std::max(best, Dot3(p.data(), way));
            return best;
        };
        float x[3], y[3], first[3], least = 1e9f;
        const float any[3] = {0, 0, 1};
        std::memcpy(first, g.down, 12);
        Cross3(first, any, x), meshdump::Normalize(x), Cross3(first, x, y);
        for (int i = -24; i <= 24; ++i)
            for (int j = -24; j <= 24; ++j) {
                const float a = 0.5f * 0.0174533f * static_cast<float>(i), b = 0.5f * 0.0174533f * static_cast<float>(j);
                float d[3];
                for (int k = 0; k < 3; ++k)
                    d[k] = first[k] + x[k] * std::tan(a) + y[k] * std::tan(b);
                meshdump::Normalize(d);
                const float m = most(d);
                float gap = 0.0f;
                for (const auto* of : {&heel, &index, &little})
                    gap = std::max(gap, m - Dot3(furthest(d, *of), d));
                gap += 0.0001f * std::sqrt(static_cast<float>(i * i + j * j)) * 0.5f;
                if (gap < least)
                    least = gap, std::memcpy(g.down, d, 12);
            }
        g.up = most(g.down);
    }
    const float up = g.up - Dot3(middle, g.down);
    for (int k = 0; k < 3; ++k)
        g.centre[k] = middle[k] + g.down[k] * up;
    for (const auto* of : {&heel, &index, &little})
        g.off.push_back(Dot3(g.centre, g.down) - Dot3(furthest(g.down, *of), g.down));
    return g;
}

}  // namespace

int main(int argc, char** argv) {
    const bool face = argc > 2 && std::string(argv[argc - 1]) == "face";
    argc -= face ? 1 : 0;
    if (argc < 2) {
        std::printf("palmskin <build folder> [src\\palmskin.h [build\\survey]] [face]\n");
        return 2;
    }
    const std::string build = argv[1];
    std::string text =
        "#pragma once\n"
        "// Written by tools/palmskin.cpp: which vertices of the hands' own meshes are the points of each hand's skin that ever touch something (each its number in its\n"
        "// draw's vertices, the draw: palmskinread::kDraw's, its finger, past how many joints); the checksum of the finished points; the face a flat hand lies on; its\n"
        "// middle there (both in the gloves' bind space, the right hands as the left hands they're the mirror images of). Where a point is and which bones move it the\n"
        "// running mod reads from the game's own vertices (src/palmskinread.h, src/palmskinrun.cpp): nothing of the game's meshes is in here.\n\n"
        "#include \"palmskinread.h\"\n\nnamespace palmflat {\n\n";
    std::string table = "// The Marines' gloves left and right, Dima's, Blackburn's bare hands.\ninline constexpr SkinTable kSkinTables[6] = {\n";
    const std::string dimas = build + "\\gamemesh\\arms1p_rus_mesh";
    if (!LoadDraw(palmskinread::kMarines, build + "\\mesh_13755_15051_") || !LoadDraw(palmskinread::kDimasGloves, dimas + "\\mesh_9684_6759_") ||
        !LoadDraw(palmskinread::kDimasFingers, dimas + "\\mesh_4890_16443_") || !LoadDraw(palmskinread::kBare, build + "\\mesh_18108_16053_")) {
        std::printf("a hand's vertices aren't there\n");
        return 1;
    }
    palmskinread::Bytes bytes[palmskinread::kDraws];
    for (int d = 0; d < palmskinread::kDraws; ++d)
        bytes[d] = {g_draw[d].data(), g_draw[d].size(), palmskinread::kStride};
    std::vector<std::vector<uint8_t>> finished;
    uint32_t needs[palmskinread::kDraws] = {};
    int wrong = 0;
    for (int which = 0; which < kHands; ++which) {
        HandMesh h;
        if (!LoadHandOf(build, build + "\\gamemesh\\arms1p_rus_mesh", which, h)) {
            std::printf("%s: no mesh\n", kHandName[which]);
            ++wrong;
            continue;
        }
        const Got g = Measure(h, which);
        float normal[3];
        handpose::PalmNormal(normal);
        meshdump::Normalize(normal);
        int per[5][4] = {}, palm = 0;
        for (const auto& p : g.points)
            ++(p.finger < 0 ? palm : per[p.finger][p.part]);
        std::printf("%s: %zu points (palm %d), at most %.2f mm short; lies on %.3f %.3f %.3f, %.1f degrees off the palm's normal, its middle %.4f %.4f %.4f\n", h.name.c_str(),
                    g.points.size(), palm, g.worst * 1000.0f, g.down[0], g.down[1], g.down[2], std::acos(std::min(1.0f, Dot3(g.down, normal))) * 57.29578f, g.centre[0], g.centre[1], g.centre[2]);
        std::printf("   its heel %.1f mm off that face, the index's pad %.1f, the little finger's %.1f\n", g.off[0] * 1000.0f, g.off[1] * 1000.0f, g.off[2] * 1000.0f);
        for (int f = 0; f < 5; ++f)
            std::printf("   %-7s %d %d %d %d\n", kFingerName[f], per[f][0], per[f][1], per[f][2], per[f][3]);
        if (static_cast<int>(g.points.size()) > palmflat::kPointsMost)
            std::printf("   MORE than palmflat.h has room for\n"), ++wrong;
        static const char* const kId[kHands] = {"MarineLeft", "MarineRight", "DimaLeft", "DimaRight", "BareLeft", "BareRight"};
        char line[256];
        std::snprintf(line, sizeof(line), "inline constexpr SkinVertex k%s[] = {", kId[which]);
        text += line;
        for (size_t i = 0; i < g.of.size(); ++i) {
            const palmflat::SkinVertex& v = g.of[i];
            std::snprintf(line, sizeof(line), "%s{%d, %d, %d, %d},", i % 10 ? " " : "\n    ", v.at, v.draw, v.finger, v.part);
            text += line;
        }
        text += "\n};\n";
        // (Finished as the running mod does it, by the same call.)
        palmflat::SkinTable t{g.of.data(), static_cast<int>(g.of.size())};
        std::vector<palmflat::SkinPoint> done(g.of.size());
        uint64_t sum = 0;
        palmskinread::Make(t, which % 2 == 1, bytes, done.data(), &sum);
        t.sum = sum;
        if (palmskinread::Make(t, which % 2 == 1, bytes, done.data()) != palmskinread::Got::kAsMeasured)
            std::printf("   its points don't come out of the vertices\n"), ++wrong;
        finished.emplace_back(reinterpret_cast<const uint8_t*>(done.data()), reinterpret_cast<const uint8_t*>(done.data() + done.size()));
        const palmflat::SkinTable& was = palmflat::kSkinTables[which];
        const float *const down = face || !was.count ? g.down : was.down, *const centre = face || !was.count ? g.centre : was.centre;
        for (int d = 0; d < palmskinread::kDraws; ++d)
            needs[d] = std::max(needs[d], palmskinread::Needs(t, d));
        std::snprintf(line, sizeof(line), "    {k%s, %zu, 0x%016llxull, {%.5ff, %.5ff, %.5ff}, {%.5ff, %.5ff, %.5ff}},\n", kId[which], g.of.size(), static_cast<unsigned long long>(sum), down[0], down[1], down[2],
                      centre[0], centre[1], centre[2]);
        table += line;
    }
    text += "\n" + table + "};\n\n}  // namespace palmflat\n";
    if (argc > 2 && !wrong) {
        FILE* f = nullptr;
        if (fopen_s(&f, argv[2], "wb") || !f)
            return 1;
        std::fwrite(text.data(), 1, text.size(), f);
        std::fclose(f);
        std::printf("written: %s\n", argv[2]);
    }
    if (argc > 3 && !wrong) {
        std::vector<std::vector<uint8_t>> hands;
        for (int d = 0; d < palmskinread::kDraws; ++d)
            hands.emplace_back(g_draw[d].begin(), g_draw[d].begin() + static_cast<ptrdiff_t>(needs[d] * palmskinread::kStride));
        const std::string to = std::string(argv[3]) + "\\";
        const bool ok = palmskinfile::Write(to + "palmskin.bin", palmskinfile::kPointsMark, finished) && palmskinfile::Write(to + "palmskin_hands.bin", palmskinfile::kHandsMark, hands);
        std::printf("%s: %spalmskin.bin and palmskin_hands.bin\n", ok ? "written" : "NOT written", to.c_str());
        wrong += ok ? 0 : 1;
    }
    return wrong ? 1 : 0;
}
