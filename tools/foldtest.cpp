// No finger of a fitted hand folded into its own palm. What was seen (2026-12-16, Comrades, the films of the AS Val's, the AKS-74u's, the MP7's and the
// AEK-971's handles drawn from below): where the ring and the little finger should have been, a jagged stub of skin. The holds' free fingers were an old fist
// made for the Marines' gloves, bent so far that their last parts lay inside the palm; Dima's gloves end at the middle of the fingers, so nothing was left of
// them to see but the edge at the glove's hem. Every check before had measured the hand against the gun, and finger against finger, never against its own palm.
//   F1  every table of fingers in src\magposes on Dima's left hand (build\gamemesh\arms1p_rus_mesh, by gamesounds --mesh; SKIP without it): how deep the bare
//       skin of each finger's last two parts goes into his own glove, beyond what it does as the hand is made: 5.5 mm at the most. The skin by the glove's hem
//       goes 2 to 4 mm in on any bent finger and is hidden there; the stubs were 5.0 to 18.9 at the last part
//   F2  the tables still folded (guns the Marines carry, whose full gloves show less of it) are the ones named below and no other: one that's put right, or a
//       new one that's folded, fails
// Usage: foldtest [a header or a folder] [build]: run from the worktree's root. Prints PASS or FAIL per check; the exit code is the failures.

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <set>
#include <string>
#include <vector>

#include "../src/handpose.h"
#include "handinmesh.h"
#include "meshdump.h"
#include "refit.h"

namespace {

constexpr float kMost = 5.5f;  // mm

// Folded as they were made, to be opened when their guns' turn comes (each opened by the least that clears both gloves, as those of Comrades were).
// The M40A5's bolt (bolt40.h): Night Shift's rifle alone, in Blackburn's full gloves, its ring and little finger closed as in the game's own clip of the bolt.
std::set<std::string> Still() {
    std::set<std::string> all = {"Mk11Lever",     "M4a1Lever",     "M16a4Lever",    "G3a3Lever",      "Saiga12kLever",  "Saiga12kLeverUnder", "M240LeverOver", "M240LeverUnder",
                                 "RpkLeverOver",  "RpkLeverUnder", "M249LeverOver", "M249LeverUnder", "An94LeverUnder", "An94Lever",          "M16a4Base",     "M240LeverRightUnder"};
    for (const char* hand : {"M40a5BoltLeft", "M40a5BoltLeftUnder", "M40a5BoltRight"})
        for (int turned = 0; turned <= 8; ++turned)
            all.insert(turned ? hand + std::to_string(turned) : std::string(hand));
    return all;
}
const std::set<std::string> kStill = Still();

struct Point {
    size_t corner[3];
    float weight[3];
    int finger, part;
};

// A glove's vertices posed by a table, in the gloves' bind space.
std::vector<float> Posed(const handinmesh::Glove& g, const float (*fingers)[12]) {
    std::vector<float> at(g.v.size() * 3);
    for (size_t i = 0; i < g.v.size(); ++i)
        for (int s = 0; s < 4; ++s)
            if (g.v[i].weight[s] > 0.0f && g.v[i].bone[s] < handpose::kBones) {
                float p[3];
                meshdump::Apply(fingers[g.v[i].bone[s]], g.v[i].pos, p);
                for (int k = 0; k < 3; ++k)
                    at[i * 3 + static_cast<size_t>(k)] += g.v[i].weight[s] * p[k];
            }
    return at;
}

// How deep each point of the bare fingers (posed) is in the glove (posed, its openings shut), mm; 0 outside.
void Into(const handinmesh::Glove& glove, const handinmesh::Glove& skin, const std::vector<Point>& points, const float (*fingers)[12], std::vector<float>& out) {
    const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    const handinmesh::Posed hand = handinmesh::Pose(glove, fingers, still, false);
    const std::vector<float> at = Posed(skin, fingers);
    out.assign(points.size(), 0.0f);
    for (size_t i = 0; i < points.size(); ++i) {
        float q[3] = {};
        for (int c = 0; c < 3; ++c)
            for (int k = 0; k < 3; ++k)
                q[k] += points[i].weight[c] * at[points[i].corner[c] * 3 + static_cast<size_t>(k)];
        if (hand.all.In(q))
            out[i] = hand.all.Nearest(q, 0.05f) * 1000.0f;
    }
}

}  // namespace

int main(int argc, char** argv) {
    const std::string from = argc > 1 ? argv[1] : "src\\magposes", folder = (argc > 2 ? argv[2] : std::string("build")) + "\\gamemesh\\arms1p_rus_mesh\\";
    constexpr int kSkeleton[handpose::kBones] = {49, 50, 74, 65, 48, 47, 52, 53, 67, 68, 60, 58, 57, 63, 62, 70, 64, 73, 72, 69, 59, 54, 55};
    handinmesh::Glove glove, skin;
    const auto twins = handinmesh::TwinsOf(kSkeleton, false);
    if (!handinmesh::LoadHand(folder + "mesh_9684_6759_", 9684, 6759, twins, false, glove) || !handinmesh::LoadHand(folder + "mesh_4890_16443_", 4890, 16443, twins, false, skin)) {
        std::printf("SKIP F1, F2: no %s (gamesounds --mesh characters/arms/arms1p_ru/arms1p_rus_mesh --out build\\gamemesh\\arms1p_rus_mesh)\n", folder.c_str());
        return 0;
    }
    handinmesh::Finish(glove);
    // Places on the bare skin of each finger's last two parts: each triangle's corners, its edges' middles and its own.
    std::vector<Point> points;
    for (size_t t = 0; t + 2 < skin.tris.size(); t += 3) {
        int finger = -1, part = 9;
        bool whole = true;
        for (size_t c = 0; c < 3; ++c) {
            const meshdump::GloveVertex& v = skin.v[static_cast<size_t>(skin.tris[t + c])];
            int best = 0;
            for (int s = 1; s < 4; ++s)
                if (v.weight[s] > v.weight[best])
                    best = s;
            const int bone = v.bone[best];
            whole = whole && v.finger >= 0 && bone < handpose::kBones && (finger < 0 || finger == v.finger);
            finger = v.finger;
            part = std::min(part, bone < handpose::kBones ? refit::kDepth[bone] : 0);
        }
        if (!whole || part < 2)
            continue;
        for (const auto& w : {std::array<float, 3>{1, 0, 0}, {0, 1, 0}, {0, 0, 1}, {0.5f, 0.5f, 0}, {0, 0.5f, 0.5f}, {0.5f, 0, 0.5f}, {0.334f, 0.333f, 0.333f}})
            points.push_back({{static_cast<size_t>(skin.tris[t]), static_cast<size_t>(skin.tris[t + 1]), static_cast<size_t>(skin.tris[t + 2])}, {w[0], w[1], w[2]}, finger, part});
    }
    std::vector<std::string> files;
    if (std::filesystem::is_directory(from)) {
        for (const auto& e : std::filesystem::directory_iterator(from))
            if (e.path().extension() == ".h")
                files.push_back(e.path().string());
    } else {
        files.push_back(from);
    }
    std::sort(files.begin(), files.end());
    float made[handpose::kBones][12];
    for (auto& b : made) {
        const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        std::memcpy(b, still, sizeof(still));
    }
    std::vector<float> asMade, now;
    Into(glove, skin, points, made, asMade);
    int tables = 0, folded = 0, failed = 0, still = 0;
    float deepest = 0.0f;
    std::string whose;
    std::set<std::string> seen;
    for (const std::string& file : files) {
        std::ifstream in(file, std::ios::binary);
        const std::string text{std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>()};
        for (size_t at = 0; (at = text.find("Fingers[handpose::kBones]", at)) != std::string::npos; at += 10) {
            size_t b = at;
            while (b > 0 && (std::isalnum(static_cast<unsigned char>(text[b - 1])) || text[b - 1] == '_'))
                --b;
            const std::string name = text.substr(b + 1, at - b - 1);
            float fingers[handpose::kBones][12];
            if (!refit::ReadNumbers(text, "k" + name + "Fingers", &fingers[0][0], handpose::kBones * 12))
                continue;
            ++tables;
            seen.insert(name);
            Into(glove, skin, points, fingers, now);
            float worst[5][4] = {}, most = 0.0f;
            for (size_t i = 0; i < points.size(); ++i)
                if (asMade[i] < 0.3f)  // (the skin under the glove's hem as the hand is made isn't counted)
                    worst[points[i].finger][points[i].part] = std::max(worst[points[i].finger][points[i].part], now[i]), most = std::max(most, now[i]);
            const bool known = kStill.count(name) != 0;
            if (most <= kMost && !known) {
                if (most > deepest)
                    deepest = most, whose = name;
                continue;
            }
            ++folded, still += known && most > kMost;
            const bool ok = known && most > kMost;
            failed += !ok;
            std::printf("%s %s: %.1f mm of bare skin in its own glove (", ok ? "     still folded:" : "FAIL F1", name.c_str(), most);
            for (int f = 0; f < 5; ++f)
                for (int p = 2; p < 4; ++p)
                    if (worst[f][p] > 3.0f)
                        std::printf(" %s%s %.1f", handinmesh::kPartName[f], p == 2 ? "'s middle part" : "'s end", worst[f][p]);
            std::printf(" )%s\n", known && most <= kMost ? ": it isn't folded any more: take it off kStill" : "");
        }
    }
    const bool all = std::filesystem::is_directory(from);
    std::printf("%s F1 %d tables on Dima's hand, %zu places on the bare fingers: no finger folded into the palm; the deepest %.1f mm (%s), %.1f allowed\n", failed ? "FAIL" : "PASS", tables, points.size(), deepest,
                whose.c_str(), kMost);
    if (all) {
        int gone = 0;
        for (const std::string& name : kStill)
            if (!seen.count(name))
                ++gone, std::printf("FAIL F2 %s isn't a table any more: take it off kStill\n", name.c_str());
        failed += gone;
        std::printf("%s F2 %d still folded as they were made, %zu named\n", gone || still != static_cast<int>(kStill.size()) ? "FAIL" : "PASS", still, kStill.size());
    }
    (void)folded;
    std::printf("%d failed\n", failed);
    return failed;
}
