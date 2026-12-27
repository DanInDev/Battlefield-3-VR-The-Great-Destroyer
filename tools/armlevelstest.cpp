// Every first-person arm mesh the campaign gives the player (src/armlevels.h), run through the mod's own recognition and posed as the mod poses its arms, without
// the game. Each check prints PASS, FAIL or SKIP with its numbers; the exit code is the number failed.
//   a1  the tables: every draw of every mesh one mesh's alone (but the strip both of Blackburn's have), twelve levels, each with a mesh of the five
//   (skin.cpp's text: beside the build folder or in the working folder)
//   a2  the mod's recognition of every draw: the Marines' by skin.cpp's kArmDraws (read from its text, beside the build folder or in the working folder), Dima's by
//       dimaarms.h, Blackburn's by barestate.h with the kind each is wanted as; the pilot's by none of them
//   a3  the game's files (build\gamemesh\<mesh>, gamesounds --mesh; SKIP without them): each mesh's sections are the table's, no more and no fewer
//   a4  the bones, by the files' own skeleton numbers: every bone a vertex uses is a hand's the fitted hands have, an arm's or the trunk's; barehold.h's tables
//       (the bare hands' numbers among the gloves', the forearms', the sleeves') name the very same bones
//   a5  the hands alike: every finger's length and thickness against the Marines' gloves' (the hands every hold was fitted on), said for each mesh
//   a6  the wrist: every mesh posed at nine bends and twists: no seam open, nothing stretched past what the Marines' own does
//   a7  "armsall": the sleeve's share and its goes by the numbers, the sleeve from frame to frame (its two limits, its time, the eyes)
//   a8  "armsall" on Blackburn's mesh (a8c: the handcuffed one): to the bit as before while the shoulder is brought along 12 cm or less; the sleeve's cloth from frame to
//       frame with a hand going out and back slowly, one flung out and one held out swaying (no more than 4 mm); no edge drawn out 8 cm; past the arm's reach, the sleeve on or
//       left out by the very eyes looking, next to nothing to see into from either (one pixel in 100, on the way or once let go). (The word off
//       has less to see into: no sleeve, a capped forearm.)
//   a9  the wiring in src: the word read, off without a line, with its line gone and with no file, the sleeve kept only with it
//   a10 "armsall": one hand all about the head and across the body, both eyes: the word never adds 35% of an eye's picture ("cover": the table it was set by)
//   a11 the Marines' and Dima's draws, the depth passes with them, placed by skin.cpp's own rows and maps (read from its text) and by the skeleton's numbers: the same places
//   a12 Dima's left wrist, whose two layers part 4.5 mm bent 60 degrees (a6): the gap there, between his watch's strap and the skin, looked at from all round and kept under 15 square millimetres
// Usage: armlevelstest [draw <folder>] [textures <folder of gamesounds --ui arms1p's .bmp>] [fingers] [cover]

#include "../src/armik.h"
#include "../src/armlevels.h"
#include "../src/barehold.h"
#include "../src/barestate.h"
#include "../src/dimaarms.h"
#include "../src/dimasleeve.h"
#include "../src/handpose.h"
#include "dimaview.h"

#include <windows.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdarg>
#include <fstream>
#include <map>
#include <set>
#include <sstream>
#include <string>
#include <vector>

namespace {

using armlevels::kMeshes;
using armlevels::Part;
using dimaview::Section;
constexpr float kDeg = armik::kDeg;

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
std::string Above() {  // the folder above this program's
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
bool Slurp(const char* relative, std::string& out) {
    for (const std::string& path : {Above() + relative, std::string(relative)}) {
        std::ifstream f(path, std::ios::binary);
        if (!f)
            continue;
        std::stringstream s;
        s << f.rdbuf();
        out.clear();
        for (char c : s.str())
            if (c != '\r')
                out += c;
        return true;
    }
    return false;
}
float Dist(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

// ---- The meshes from the game's files ----
struct Loaded {
    bool have = false;
    std::vector<Section> s;      // as armlevels' table has them
    std::vector<float> outward;  // (b - a) x (c - a) out of the surface: +1
    std::vector<std::pair<uint32_t, uint32_t>> files;
};
Loaded g_mesh[armlevels::kMeshCount];
// The pilot's vertices have their normal 16 bytes in and their place on the texture 32 (the others' colour comes first: 20 and 36, as dimaview.h reads them).
void PilotsLayout(Section& s) {
    if (s.stride != 48)
        return;
    for (size_t i = 0; i < s.v.size(); ++i) {
        uint16_t h[3], uv[2];
        std::memcpy(h, &s.raw[i * 48 + 16], sizeof(h));
        std::memcpy(uv, &s.raw[i * 48 + 32], sizeof(uv));
        for (int c = 0; c < 3; ++c)
            s.v[i].n[c] = dimaview::Half(h[c]);
        for (int c = 0; c < 2; ++c)
            s.v[i].uv[c] = dimaview::Half(uv[c]);
    }
}
void Load() {
    for (int m = 0; m < armlevels::kMeshCount; ++m)
        for (const std::string& root : {Above(), std::string()}) {
            const std::string folder = root + "build\\gamemesh\\" + kMeshes[m].name;
            Loaded l;
            WIN32_FIND_DATAA found;
            if (const HANDLE h = FindFirstFileA((folder + "\\mesh_*_dump.txt").c_str(), &found); h != INVALID_HANDLE_VALUE) {
                do {
                    unsigned count = 0, start = 0;
                    if (sscanf_s(found.cFileName, "mesh_%u_%u_", &count, &start) == 2)
                        l.files.push_back({count, start});
                } while (FindNextFileA(h, &found));
                FindClose(h);
            }
            l.have = !l.files.empty();
            for (int k = 0; k < kMeshes[m].count && l.have; ++k) {
                Section s;
                l.have = dimaview::Load(folder, kMeshes[m].sections[k].count, kMeshes[m].sections[k].start, s);
                if (l.have && m == armlevels::kPilots)
                    PilotsLayout(s);
                l.outward.push_back(l.have && s.stride == 48 ? dimaview::Outward(s) : 1.0f);
                l.s.push_back(std::move(s));
            }
            if (l.have) {
                g_mesh[m] = std::move(l);
                break;
            }
        }
}
bool OnArm(int m, int k) {
    const armlevels::Use u = kMeshes[m].sections[k].use;
    return u == armlevels::kHands || u == armlevels::kForearms || u == armlevels::kSleeves;
}

// ---- a1, a2, a3 ----
void Tables() {
    int twice = 0, strip = 0, unknown = 0, draws = 0;
    for (int m = 0; m < armlevels::kMeshCount; ++m)
        for (int k = 0; k < kMeshes[m].count; ++k) {
            const armlevels::Section& s = kMeshes[m].sections[k];
            ++draws;
            unknown += armlevels::MeshOf(s.count, s.start, 0) < 0 || armlevels::MeshOf(s.count, s.start, 1) >= 0;
            for (int n = m + 1; n < armlevels::kMeshCount; ++n)
                for (int j = 0; j < kMeshes[n].count; ++j)
                    if (kMeshes[n].sections[j].count == s.count && kMeshes[n].sections[j].start == s.start)
                        (s.count == barestate::kStrip.count ? strip : twice)++;
        }
    int levels = 0;
    std::set<std::string> names;
    for (const armlevels::Level& l : armlevels::kLevels)
        levels += l.mesh[0] >= 0 && l.mesh[0] < armlevels::kMeshCount && l.mesh[1] < armlevels::kMeshCount && names.insert(l.file).second;
    Report("a1", "the tables: the campaign's arm meshes, their draws and the levels", twice == 0 && strip == 1 && unknown == 0 && levels == 12,
           "%d meshes of %d draws, %d of two meshes (the strip %d); %d of 12 levels with a mesh", armlevels::kMeshCount, draws, twice, strip, levels);
}
void Recognised() {
    std::string skin;
    const bool text = Slurp("src\\skin.cpp", skin);
    const size_t from = skin.find("constexpr ArmDraw kArmDraws[] = {"), to = from == std::string::npos ? from : skin.find("\n};", from);
    const std::string rows = to == std::string::npos ? std::string() : skin.substr(from, to - from);
    if (!text || rows.empty()) {
        Skip("a2", "the mod's recognition of every draw", "no src\\skin.cpp beside the build folder nor in the working folder");
        return;
    }
    int by[6] = {}, wrong = 0;
    for (int m = 0; m < armlevels::kMeshCount; ++m)
        for (int k = 0; k < kMeshes[m].count; ++k) {
            const armlevels::Section& s = kMeshes[m].sections[k];
            char key[48];
            std::snprintf(key, sizeof(key), "{{%u, %u, 0}", s.count, s.start);
            const bool row = rows.find(key) != std::string::npos || (s.count == 2016 && s.start == 13035 && rows.find("{kBareForearms,") != std::string::npos &&
                                                                     skin.find("kBareForearms{2016, 13035, 0}") != std::string::npos);
            const bool dima = dimaarms::DrawOf(s.count, s.start, 0) >= 0;
            const barestate::Kind bare = barestate::KindOf(s.count, s.start, 0);
            const barestate::Part part = barestate::PartOf(s.count, s.start, 0);
            const barestate::Kind want = s.use == armlevels::kHands ? barestate::kArms : s.use == armlevels::kCuff ? barestate::kCuff : barestate::kBody;
            const bool sleeve = part == barestate::kTorso || part == barestate::kStripPart;
            const armlevels::Way way = kMeshes[m].way;
            const bool ok = way == armlevels::kRows   ? row && !dima && bare == barestate::kNone
                            : way == armlevels::kDima ? !row && dima && bare == barestate::kNone
                            : way == armlevels::kBare ? !row && !dima && bare == want && sleeve == (s.use == armlevels::kSleeves)
                                                      : !row && !dima && bare == barestate::kNone;
            wrong += !ok;
            by[way] += ok;
        }
    Report("a2", "the mod's own recognition of every arm mesh's draws",
           wrong == 0 && by[armlevels::kRows] == 6 && by[armlevels::kDima] == 7 && by[armlevels::kBare] == 13 && by[armlevels::kPilot] == 5,
           "the Marines' %d of 6 by the rows, Dima's %d of 7 by dimaarms.h, Blackburn's %d of 13 by barestate.h, each as what it is; the pilot's %d of 5 by none of them (left to the "
           "seat's own way); %d wrong",
           by[armlevels::kRows], by[armlevels::kDima], by[armlevels::kBare], by[armlevels::kPilot], wrong);
}
void Files() {
    int meshes = 0, wrong = 0;
    std::string missing;
    for (int m = 0; m < armlevels::kMeshCount; ++m) {
        if (!g_mesh[m].have) {
            missing += std::string(" ") + kMeshes[m].name;
            continue;
        }
        ++meshes;
        std::set<std::pair<uint32_t, uint32_t>> table, files(g_mesh[m].files.begin(), g_mesh[m].files.end());
        for (int k = 0; k < kMeshes[m].count; ++k)
            table.insert({kMeshes[m].sections[k].count, kMeshes[m].sections[k].start});
        wrong += table != files;
    }
    if (!meshes) {
        Skip("a3", "the game's files", "no build\\gamemesh\\arms1p_* beside the build folder nor in the working folder");
        return;
    }
    Report("a3", "the game's own meshes have the tables' sections and no other", wrong == 0, "%d of %d meshes there, %d with another section%s%s", meshes, armlevels::kMeshCount, wrong,
           missing.empty() ? "" : "; not there:", missing.c_str());
}

// ---- a4: the bones ----
int GloveBone(int bone) { return dimaarms::IndexIn(dimaarms::kMarineGloves, 45, bone); }
void Bones() {
    int meshes = 0, vertices = 0, odd = 0, hands = 0, arms = 0;
    for (int m = 0; m < armlevels::kMeshCount; ++m) {
        if (!g_mesh[m].have)
            continue;
        ++meshes;
        for (int k = 0; k < kMeshes[m].count; ++k) {
            const Section& s = g_mesh[m].s[k];
            if (!OnArm(m, k))
                continue;
            std::set<int> used;
            for (size_t i = 0; i < s.v.size(); ++i)
                if (s.used[i]) {
                    ++vertices;
                    for (int w = 0; w < 4; ++w)
                        if (s.v[i].weight[w])
                            used.insert(s.v[i].bone[w] < s.skeleton.size() ? s.skeleton[s.v[i].bone[w]] : 255);
                }
            for (int bone : used) {
                int side = 0;
                const Part p = bone == 255 ? armlevels::kTrunk : armlevels::PartOf(bone, side);
                if (p == armlevels::kHand)
                    ++hands, odd += GloveBone(bone) < 0;
                else if (p != armlevels::kTrunk)
                    ++arms;
                else
                    odd += bone > 44;  // (the trunk's and the legs' are all below the left collar's)
            }
        }
    }
    if (!meshes) {
        Skip("a4", "the bones", "no meshes");
        return;
    }
    // barehold.h's tables by the skeleton's numbers, on both of Blackburn's meshes.
    int bare = 0, wrong = 0;
    for (int m : {static_cast<int>(armlevels::kBareArms), static_cast<int>(armlevels::kBareCuffed)}) {
        if (!g_mesh[m].have)
            continue;
        for (int k = 0; k < kMeshes[m].count; ++k) {
            const Section& s = g_mesh[m].s[k];
            const armlevels::Section& t = kMeshes[m].sections[k];
            int side = 0;
            if (t.use == armlevels::kHands) {
                ++bare;
                wrong += s.skeleton.size() != static_cast<size_t>(barehold::kBareBones);
                for (int b = 0; b < barehold::kBareBones && b < static_cast<int>(s.skeleton.size()); ++b)
                    if (const int g = barehold::kBareGlove[b]; g >= 0)
                        wrong += dimaarms::kMarineGloves[g] != s.skeleton[b];
                const Part want[3] = {armlevels::kElbowEnd, armlevels::kTwistA, armlevels::kTwistB};
                for (int a = 0; a < 2; ++a)
                    for (int f = 0; f < barehold::kForearmBones; ++f) {
                        const Part p = armlevels::PartOf(s.skeleton[barehold::kForearm[a][f][0]], side);
                        const bool upper = f >= barehold::kRimFrom && f < barehold::kRimFrom + barehold::kUpperCount;
                        wrong += side != a || p != (upper ? armlevels::kUpperArm : want[barehold::kForearm[a][f][1]]);
                    }
            } else if (t.use == armlevels::kSleeves) {
                ++bare;
                const bool strip = t.count == barestate::kStrip.count;
                const char* roles = strip ? barehold::kSleeveStripRoles : barehold::kSleeveTorsoRoles;
                const int8_t* map = strip ? barehold::kSleeveStrip : barehold::kSleeveTorso;
                for (size_t b = 0; b < s.skeleton.size(); ++b) {
                    const Part p = armlevels::PartOf(s.skeleton[b], side);
                    const Part is = map[b] == barehold::kFrameUpper    ? armlevels::kUpperArm
                                    : map[b] == barehold::kFrameCollar ? armlevels::kCollar
                                    : map[b] == 0                      ? armlevels::kElbowEnd
                                                                       : armlevels::kTrunk;
                    wrong += p != is || (is != armlevels::kTrunk && (roles[b] == 'r') != (side == 1));
                }
            }
        }
    }
    Report("a4", "every bone of every arm mesh is one the mod's hands and arms have", odd == 0 && wrong == 0,
           "%d meshes, %d vertices of the draws on the arms: %d hand bones all among the fitted hands' 45, %d arm bones, %d odd; barehold.h's tables on %d of Blackburn's draws: %d entries another "
           "bone",
           meshes, vertices, hands, arms, odd, bare, wrong);
}

// ---- The arms as the mod has them ----
struct Arm {
    float m[6][12] = {};  // by armlevels::Part, kElbowEnd to kHand
    float estimated[3] = {}, shoulder[3] = {}, brought = 0, cap = 0;
};
struct Pose {
    Arm arm[2];
    float chest[3] = {};            // the point between the shoulders (Blackburn's sleeve gone or let go: that shoulder as estimated)
    bool sleeve[2] = {true, true};  // Blackburn's: on
    float share[2] = {};            // "armsall"
};
// Blackburn's sleeves on the arms placed: with the word off gone past the 12 cm; with it as armlevels::Step has them, the eyes there (null: nowhere near), going on
// from memory by seconds (null: as they settle).
void Sleeves(Pose& s, bool armsall, const float (*eyes)[3] = nullptr, armlevels::Sleeve* memory = nullptr, float seconds = 0) {
    constexpr float kNowhere[2][3] = {{0, 100, 0}, {0, 100, 0}};
    float shoulders[2][3];
    for (int side = 0; side < 2; ++side) {
        const Arm& a = s.arm[side];
        armlevels::Sleeve own;
        armlevels::Sleeve& m = memory ? memory[side] : own;
        s.sleeve[side] = armsall ? armlevels::Step(m, a.brought, a.m[armlevels::kUpperArm], side, eyes ? eyes : kNowhere, seconds, false) : a.brought <= barehold::kSleeveShoulderMost;
        s.share[side] = armsall ? m.share : 0.0f;
        armlevels::Between(a.shoulder, a.estimated, s.sleeve[side] ? s.share[side] : 1.0f, shoulders[side]);
    }
    for (int i = 0; i < 3; ++i)
        s.chest[i] = (shoulders[0][i] + shoulders[1][i]) / 2;
}
// Two wrists in the body's axes (right, up, back) from the neck's point; the hands straight on from their forearms, then bent. bare: Blackburn's (his collar never
// drawn in, his sleeves as above).
Pose Place(const float wrist[2][3], const float bend[3], bool bare, bool armsall) {
    const float toLeft[3] = {-1, 0, 0}, up[3] = {0, 1, 0}, back[3] = {0, 0, 1};
    Pose s;
    for (int side = 0; side < 2; ++side) {
        Arm& a = s.arm[side];
        float out[3];
        for (int i = 0; i < 3; ++i) {
            out[i] = side == 0 ? toLeft[i] : -toLeft[i];
            a.estimated[i] = out[i] * 0.164f - up[i] * 0.16f + back[i] * 0.02f;
        }
        armik::Params p;
        if (side == 1)
            p.poleOut = 0.9f;
        p.flex = 100.0f, p.ext = 95.0f, p.radial = 45.0f, p.ulnar = 60.0f;
        p.share[0] = 0.5f, p.share[1] = 0.8f, p.share[2] = 1.0f;
        float hand[12] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, -1, 0};
        const float at[3] = {side ? -armik::kWrist[0] : armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
        for (int i = 0; i < 3; ++i)
            hand[i * 4 + 3] = wrist[side][i] - (hand[i * 4] * at[0] + hand[i * 4 + 1] * at[1] + hand[i * 4 + 2] * at[2]);
        armik::Neutral(hand, a.estimated, out, up, back, side == 1, p);
        armik::BendWrist(hand, side == 1, bend[0], bend[1], bend[2]);
        armik::State state;
        armik::Result r;
        armik::Solve(hand, a.estimated, out, up, back, side == 1, p, state, r);
        std::memcpy(a.m[armlevels::kElbowEnd], r.frame, sizeof(r.frame));
        std::memcpy(a.m[armlevels::kUpperArm], r.upper, sizeof(r.upper));
        std::memcpy(a.m[armlevels::kHand], hand, sizeof(hand));
        std::memcpy(a.shoulder, r.shoulder, sizeof(a.shoulder));
        a.brought = Dist(r.shoulder, a.estimated);
        a.cap = armik::EndCap(r, a.estimated);
        armik::Collar(toLeft, up, back, r.shoulder, side == 1, bare ? 1.0f : armik::CollarKeep(a.brought), a.m[armlevels::kCollar]);
    }
    for (int i = 0; i < 3; ++i)
        s.chest[i] = (s.arm[0].shoulder[i] + s.arm[1].shoulder[i]) / 2;
    if (bare)
        Sleeves(s, armsall);
    return s;
}
// The hands' own bones on their hand, as the fitted hands bend them.
struct Fingers {
    float left[handpose::kBones][12], right[handpose::kRightBones][12];
};
Fingers Hands(const handpose::Fingers& f) {
    Fingers h;
    handpose::Pose(f, 1.0f, h.left);
    handpose::PoseRight(f, 1.0f, h.right);
    return h;
}
void Fold(float* m, const float* at) {
    std::memset(m, 0, 12 * sizeof(float));
    m[3] = at[0], m[7] = at[1], m[11] = at[2];
}
void FramesOf(const Pose& s, float frames[2][barehold::kArmFrames][12]) {
    for (int side = 0; side < 2; ++side) {
        for (int i = 0; i < 3; ++i)
            std::memcpy(frames[side][i], s.arm[side].m[i], sizeof(frames[side][i]));
        std::memcpy(frames[side][barehold::kFrameUpper], s.arm[side].m[armlevels::kUpperArm], sizeof(frames[side][0]));
        std::memcpy(frames[side][barehold::kFrameCollar], s.arm[side].m[armlevels::kCollar], sizeof(frames[side][0]));
    }
}
// ---- skin.cpp's own rows, read from its text: each row's roles, its left hand's map and its forearms' (kArmDraws and the maps it names) ----
struct RowMaps {
    std::string roles;
    std::vector<int> left, forearm;
};
std::vector<RowMaps> g_rows;      // (empty: skin.cpp not there or not read)
std::vector<int> g_forearmRight;  // kForearmRight: the bare forearms' from entry 10
bool ReadInts(const std::string& code, const std::string& name, std::vector<int>& out) {
    const std::string head = "constexpr int8_t " + name + "[] = {";
    const size_t at = code.find(head), end = at == std::string::npos ? at : code.find("};", at);
    if (end == std::string::npos)
        return false;
    out.clear();
    std::stringstream list(code.substr(at + head.size(), end - at - head.size()));
    for (std::string one; std::getline(list, one, ',');)
        if (one.find_first_of("0123456789") != std::string::npos)
            out.push_back(std::atoi(one.c_str()));
    return !out.empty();
}
void ReadRows() {
    std::string skin;
    if (!Slurp("src\\skin.cpp", skin))
        return;
    const size_t from = skin.find("constexpr ArmDraw kArmDraws[] = {"), to = from == std::string::npos ? from : skin.find("\n};", from);
    if (to == std::string::npos || !ReadInts(skin, "kForearmRight", g_forearmRight))
        return;
    std::vector<RowMaps> rows;
    for (size_t q = skin.find('"', from); q < to;) {
        const size_t e = skin.find('"', q + 1), next = std::min(skin.find('"', e + 1), to);
        RowMaps row;
        row.roles = skin.substr(q + 1, e - q - 1);
        const std::string rest = skin.substr(e, next - e);  // (the maps the row names: "k...Left" the left hand's, "k...Forearm" the arms')
        for (size_t i = 0; i < rest.size(); ++i) {
            if (rest[i] != 'k' || (i && std::isalnum(static_cast<unsigned char>(rest[i - 1]))))
                continue;
            size_t n = i;
            while (n < rest.size() && std::isalnum(static_cast<unsigned char>(rest[n])))
                ++n;
            const std::string name = rest.substr(i, n - i);
            const auto ends = [&name](const std::string& with) { return name.size() > with.size() && name.compare(name.size() - with.size(), with.size(), with) == 0; };
            std::vector<int>* map = ends("Left") ? &row.left : ends("Forearm") ? &row.forearm : nullptr;
            if (map && !ReadInts(skin, name, *map))
                return;
            i = n;
        }
        rows.push_back(row);
        q = next;
    }
    if (rows.size() == static_cast<size_t>(dimaarms::kRowCount))
        g_rows = rows;
}
// A row's palette as skin.cpp's DrawArms makes it with both hands the player's own (the left by its pose, the right glove skin::kRightOwn) and both arms solved. moved
// false: an entry left as the game sent it.
void RowPalette(int row, const Pose& s, const Fingers& f, float* bones, bool* moved) {
    const RowMaps& r = g_rows[row];
    for (size_t k = 0; k < r.roles.size(); ++k) {
        float* bone = bones + k * 12;
        const char role = r.roles[k];
        const int arm = k < r.forearm.size() ? r.forearm[k] : -1, side = role == 'R' || role == 'r';
        const float(*parts)[12] = s.arm[side].m;  // (Part's first five are the frames' order: elbow end, twists A and B, upper arm, collar)
        moved[k] = role != '-';
        if (role == '-')
            continue;
        if (role != 'c' && arm >= 0 && arm <= 4) {
            std::memcpy(bone, parts[arm], 12 * sizeof(float));
        } else if (role == 'L') {
            const int g = arm >= 10 && arm < 10 + handpose::kBones ? arm - 10 : r.left.empty() ? static_cast<int>(k) : k < r.left.size() ? r.left[k] : -1;
            barehold::detail::Compose(parts[armlevels::kHand], f.left[g >= 0 && g < handpose::kBones ? g : 0], bone);
        } else if (role == 'R') {  // (RightGloveBone)
            int g = -1;
            if (row == 0)
                g = static_cast<int>(k);
            else if (row == 1 && k < std::size(handpose::kGloveDepthRight))
                g = handpose::kGloveDepthRight[k];
            else if (row == 4 && k < std::size(handpose::kBodyDepthRight))
                g = handpose::kBodyDepthRight[k];
            else if (row == 2 && k >= 10 && k - 10 < g_forearmRight.size())
                g = g_forearmRight[k - 10];
            g = g >= handpose::kRightFirst && g < handpose::kRightFirst + handpose::kRightBones ? g : 37;
            barehold::detail::Compose(parts[armlevels::kHand], f.right[g - handpose::kRightFirst], bone);
        } else {  // the chest, and an arm's without a part: folded
            Fold(bone, s.chest);
        }
    }
}
// A draw's palette by the mod's own way for its mesh: the Marines' by its row, Dima's by the rows his bones are drawn by (dimaarms::FromRows); entries nothing moves stay
// as given. false: not by the rows (Blackburn's, the pilot's, or skin.cpp not there). closed: Dima's sleeves as "dimasleeve 1" has them.
bool ByRows(int m, int k, const Pose& s, const Fingers& f, std::vector<float>& p, bool closed = false) {
    const armlevels::Section& t = kMeshes[m].sections[k];
    if (g_rows.empty() || (kMeshes[m].way != armlevels::kRows && kMeshes[m].way != armlevels::kDima))
        return false;
    static float rows[dimaarms::kRowCount][dimaarms::kPaletteBones * 12];
    bool moved[dimaarms::kPaletteBones] = {};
    if (kMeshes[m].way == armlevels::kRows) {
        constexpr uint32_t kStart[dimaarms::kRowCount] = {15051, 49995, 13035, 0, 28806, 8529};  // (kArmDraws' order, a2 checks the keys)
        for (int r = 0; r < dimaarms::kRowCount; ++r) {
            if (kStart[r] != t.start)
                continue;
            RowPalette(r, s, f, rows[r], moved);
            for (size_t b = 0; b < g_rows[r].roles.size() && b * 12 < p.size(); ++b)
                if (moved[b])
                    std::memcpy(&p[b * 12], rows[r] + b * 12, 12 * sizeof(float));
            return true;
        }
        return false;
    }
    const int d = dimaarms::DrawOf(t.count, t.start, 0);
    if (d < 0)
        return false;
    const float* out[dimaarms::kRowCount] = {};
    const unsigned need = dimaarms::RowsOf(dimaarms::kDraws[d]);
    for (int r = 0; r < dimaarms::kRowCount; ++r)
        if (need >> r & 1)
            RowPalette(r, s, f, rows[r], moved), out[r] = rows[r];
    dimaarms::FromRows(dimaarms::kDraws[d], out, p.data());
    if (closed)
        dimasleeve::CollarsWithArm(dimaarms::kDraws[d], p.data());
    return true;
}
// ... and by its bones' own skeleton numbers (armlevels::PartOf), whatever the mod's tables say.
void ByBones(int m, int k, const Pose& s, const Fingers& f, std::vector<float>& p) {
    const Section& sec = g_mesh[m].s[k];
    for (size_t b = 0; b < sec.skeleton.size(); ++b) {
        int side = 0;
        const Part part = armlevels::PartOf(sec.skeleton[b], side);
        const int g = GloveBone(sec.skeleton[b]);
        if (part == armlevels::kTrunk)
            Fold(&p[b * 12], s.chest);
        else if (part == armlevels::kHand && g >= 0)
            barehold::detail::Compose(s.arm[side].m[armlevels::kHand], side ? f.right[g - handpose::kRightFirst] : f.left[g], &p[b * 12]);
        else
            std::memcpy(&p[b * 12], s.arm[side].m[part], 12 * sizeof(float));
    }
}

// Every draw on the arms, skinned: each go of it, with the palette the mod gives it. Blackburn's by barehold.h's and armlevels.h's own functions, the
// Marines' and Dima's by skin.cpp's rows (ByRows), the pilot's, which the mod doesn't draw, by its bones (ByBones).
struct Drawn {
    int k;
    int side;  // the one side a go of the sleeves draws, -1: both
    std::vector<float> at, normal;
};
void Skinned(const Section& s, const float* palette, bool normals, Drawn& d) {
    dimaview::Skin(s, palette, d.at);
    if (normals)
        dimaview::SkinNormals(s, palette, d.normal);
}
std::vector<Drawn> DrawArms(int m, const Pose& s, const Fingers& f, bool normals = false, bool closed = false) {
    std::vector<Drawn> all;
    float frames[2][barehold::kArmFrames][12];
    FramesOf(s, frames);
    const float (*const both[2])[12] = {frames[0], frames[1]};
    const bool bare = kMeshes[m].way == armlevels::kBare;
    for (int k = 0; k < kMeshes[m].count; ++k) {
        const bool cuff = kMeshes[m].sections[k].use == armlevels::kCuff;
        if (!OnArm(m, k) && !cuff)
            continue;
        const Section& sec = g_mesh[m].s[k];
        if (bare && kMeshes[m].sections[k].use == armlevels::kSleeves) {
            const bool strip = kMeshes[m].sections[k].count == barestate::kStrip.count;
            const armlevels::Goes goes = armlevels::GoesOf(s.sleeve, s.share, both, s.chest);
            for (int go = 0; go < goes.n; ++go) {
                float p[barehold::kSleeveTorsoBones * 12];
                armlevels::Place(goes, go, strip ? barehold::kSleeveStripRoles : barehold::kSleeveTorsoRoles, strip ? barehold::kSleeveStrip : barehold::kSleeveTorso,
                                 strip ? barehold::kSleeveStripBones : barehold::kSleeveTorsoBones, p);
                Drawn d{k, goes.on[go][0] == goes.on[go][1] ? -1 : goes.on[go][1] ? 1 : 0, {}, {}};
                Skinned(sec, p, normals, d);
                all.push_back(std::move(d));
            }
            continue;
        }
        std::vector<float> p(sec.skeleton.size() * 12, 0.0f);
        if (cuff)  // (round the right wrist, whole with the forearm's wrist end: skin.cpp DrawBareArms)
            for (size_t b = 0; b < sec.skeleton.size(); ++b)
                std::memcpy(&p[b * 12], frames[1][2], 12 * sizeof(float));
        else if (!ByRows(m, k, s, f, p, closed))
            ByBones(m, k, s, f, p);
        if (bare && !cuff)
            for (int side = 0; side < 2; ++side)
                barehold::PlaceForearmBones(side, frames[side], s.arm[side].cap, s.sleeve[side], p.data());
        Drawn d{k, -1, {}, {}};
        Skinned(sec, p.data(), normals, d);
        all.push_back(std::move(d));
    }
    return all;
}
handpose::Fingers Relaxed() {
    handpose::Fingers f;
    f.thumb = 0.15f;
    for (float& c : f.curl)
        c = 0.18f;
    return f;
}

// ---- a5: the hands against the Marines' ----
struct Hand {
    float thick[5][3] = {};  // the middle vertex's distance from each finger's joint line, by its three bones (metres)
    float tip[5] = {};       // how far past the last joint the finger goes
};
bool HandOf(int m, int side, Hand& h) {
    float joint[5][4][3];
    if (side)
        handpose::RightJoints(joint);
    else
        handpose::Joints(joint);
    std::vector<float> r[5][3];
    for (int k = 0; k < kMeshes[m].count; ++k) {
        if (kMeshes[m].sections[k].use != armlevels::kHands)
            continue;
        const Section& s = g_mesh[m].s[k];
        for (size_t i = 0; i < s.v.size(); ++i) {
            if (!s.used[i])
                continue;
            for (int w = 0; w < 4; ++w) {
                if (s.v[i].weight[w] < 153)
                    continue;
                const int g = GloveBone(s.skeleton[s.v[i].bone[w]]);
                if (g < 0 || (g >= handpose::kRightFirst) != (side == 1))
                    continue;
                const int l = side ? handpose::kLeftOfRight[g - handpose::kRightFirst] : g, f = handpose::FingerOf(l), depth = handpose::DepthOf(l);
                if (f < 0 || depth < 1)
                    continue;
                const float *a = joint[f][depth - 1], *b = joint[f][depth];
                float d[3] = {b[0] - a[0], b[1] - a[1], b[2] - a[2]};
                const float length = armik::detail::Normalize(d);
                const float to[3] = {s.v[i].p[0] - a[0], s.v[i].p[1] - a[1], s.v[i].p[2] - a[2]};
                const float t = armik::detail::Dot(to, d);
                const float q[3] = {a[0] + d[0] * t, a[1] + d[1] * t, a[2] + d[2] * t};
                if (depth == 3)
                    h.tip[f] = std::max(h.tip[f], t);
                if (depth < 3 || t < length * 0.7f)
                    r[f][depth - 1].push_back(Dist(s.v[i].p, q));
            }
        }
    }
    for (int f = 0; f < 5; ++f)
        for (int b = 0; b < 3; ++b) {
            if (r[f][b].empty())
                return false;
            std::sort(r[f][b].begin(), r[f][b].end());
            h.thick[f][b] = r[f][b][r[f][b].size() / 2];
        }
    return true;
}
void HandsAlike(bool all) {
    Hand marine[2];
    if (!g_mesh[armlevels::kMarines].have || !HandOf(armlevels::kMarines, 0, marine[0]) || !HandOf(armlevels::kMarines, 1, marine[1])) {
        Skip("a5", "the hands against the Marines'", "no Marines' mesh");
        return;
    }
    static const char* const kFingers[] = {"thumb", "index", "middle", "ring", "little"};
    bool pass = true;
    std::string said;
    for (int m = 1; m < armlevels::kMeshCount; ++m) {
        if (!g_mesh[m].have)
            continue;
        float thin = 0, thick = 0, tips = 0, sum = 0;
        for (int side = 0; side < 2; ++side) {
            Hand h;
            if (!HandOf(m, side, h)) {
                pass = false;
                continue;
            }
            const Hand& w = marine[side];
            for (int f = 0; f < 5; ++f) {
                const float tip = h.tip[f] - w.tip[f];
                tips = std::fabs(tip) > std::fabs(tips) ? tip : tips;
                float by[3];
                for (int b = 0; b < 3; ++b)
                    by[b] = h.thick[f][b] - w.thick[f][b], thin = std::min(thin, by[b]), thick = std::max(thick, by[b]), sum += by[b];
                if (all)
                    std::printf("     %-24s %s %-6s thickness %+.1f %+.1f %+.1f mm, its tip %+.1f mm against the Marines' (theirs %.1f %.1f %.1f, %.1f)\n", kMeshes[m].name, side ? "right" : "left ",
                                kFingers[f], by[0] * 1e3f, by[1] * 1e3f, by[2] * 1e3f, tip * 1e3f, w.thick[f][0] * 1e3f, w.thick[f][1] * 1e3f, w.thick[f][2] * 1e3f, w.tip[f] * 1e3f);
            }
        }
        // (No mesh's finger much thicker than what the holds were fitted with, or it would be in the guns.)
        pass = pass && thick < 0.003f && std::fabs(tips) < 0.008f;
        char line[256];
        std::snprintf(line, sizeof(line), "%s%s: %+.1f mm in the middle, %+.1f to %+.1f, a tip %+.1f at the most", said.empty() ? "" : "; ", kMeshes[m].whose, sum / 30 * 1e3f, thin * 1e3f,
                      thick * 1e3f, tips * 1e3f);
        said += line;
    }
    Report("a5", "the fingers' thickness against the Marines' gloves', which every hold was fitted on", pass, "%s", said.c_str());
}

// ---- a6: the wrists ----
constexpr float kReach[2][3] = {{-0.12f, -0.32f, -0.38f}, {0.16f, -0.34f, -0.34f}};
struct Stretch {
    float seam = 0, wrist = 0, forearm = 0, upper = 0;
    void Most(const Stretch& r) { seam = std::max(seam, r.seam), wrist = std::max(wrist, r.wrist), forearm = std::max(forearm, r.forearm), upper = std::max(upper, r.upper); }
};
Stretch StretchOf(int m, const std::vector<Drawn>& all) {
    Stretch r;
    std::map<std::array<int, 3>, const float*> place;
    for (const Drawn& d : all) {
        if (kMeshes[m].sections[d.k].use == armlevels::kCuff)
            continue;  // (steel, moved whole)
        const Section& s = g_mesh[m].s[d.k];
        for (size_t i = 0; i < s.v.size(); ++i) {
            if (!s.used[i])
                continue;
            const float* p = s.v[i].p;
            const auto [at, fresh] = place.insert({{static_cast<int>(std::lround(p[0] * 4000)), static_cast<int>(std::lround(p[1] * 4000)), static_cast<int>(std::lround(p[2] * 4000))}, &d.at[i * 3]});
            if (!fresh)
                r.seam = std::max(r.seam, Dist(at->second, &d.at[i * 3]));
        }
        for (size_t t = 0; t < s.index.size(); ++t) {
            const uint16_t a = s.index[t], b = s.index[t % 3 == 2 ? t - 2 : t + 1];
            bool trunk = false;
            for (uint16_t v : {a, b})
                for (int w = 0; w < 4; ++w) {
                    int side = 0;
                    trunk = trunk || (s.v[v].weight[w] && armlevels::PartOf(s.skeleton[s.v[v].bone[w]], side) == armlevels::kTrunk);
                }
            if (trunk)
                continue;
            const float longer = Dist(&d.at[a * 3], &d.at[b * 3]) - Dist(s.v[a].p, s.v[b].p);
            const float w[3] = {std::fabs(s.v[a].p[0]), s.v[a].p[1], s.v[a].p[2]};
            float& worst = Dist(w, armik::kWrist) < 0.07f ? r.wrist : w[0] > 0.38f ? r.forearm : r.upper;
            worst = std::max(worst, longer);
        }
    }
    return r;
}
void Wrists() {
    constexpr float kBends[][3] = {{0, 0, 0}, {60, 0, 0}, {-60, 0, 0}, {0, 30, 0}, {0, -20, 0}, {0, 0, 80}, {0, 0, -80}, {45, 0, 60}, {-45, 0, -60}};
    if (!g_mesh[armlevels::kMarines].have) {
        Skip("a6", "the wrists", "no Marines' mesh");
        return;
    }
    const Fingers f = Hands(Relaxed());
    Stretch worst[armlevels::kMeshCount];
    std::string said;
    bool pass = true;
    for (int m = 0; m < armlevels::kMeshCount; ++m) {
        if (!g_mesh[m].have)
            continue;
        for (const auto& bend : kBends)
            worst[m].Most(StretchOf(m, DrawArms(m, Place(kReach, bend, kMeshes[m].way == armlevels::kBare, false), f)));
        // (Dima's glove and sleeve are 4.5 mm apart at one place inside the left wrist, bent 60 degrees: the game's own weights, under the cuff.)
        pass = pass && worst[m].seam < 0.006f && worst[m].wrist < worst[0].wrist + 0.003f && worst[m].forearm < worst[0].forearm + 0.003f && worst[m].upper < worst[0].upper + 0.015f;
        char line[256];
        std::snprintf(line, sizeof(line), "%s%s: seams %.1f, wrist %.1f, forearm %.1f, elbow and up %.1f", said.empty() ? "" : "; ", kMeshes[m].whose, worst[m].seam * 1e3f, worst[m].wrist * 1e3f,
                      worst[m].forearm * 1e3f, worst[m].upper * 1e3f);
        said += line;
    }
    Report("a6", "every mesh at nine bends of the wrist (mm: the widest seam, the most an edge is longer than at rest)", pass, "%s", said.c_str());
}

// ---- a11: the mod's own maps against the bones ----
// Every vertex of the Marines' and Dima's draws (the depth passes and the body with them) placed by skin.cpp's rows as it draws them, and by the skeleton's own numbers: the
// same place.
void Maps() {
    if (g_rows.empty() || !g_mesh[armlevels::kMarines].have || !g_mesh[armlevels::kDimas].have) {
        Skip("a11", "skin.cpp's own rows on the Marines' and Dima's meshes", g_rows.empty() ? "src\\skin.cpp's kArmDraws and its maps not read" : "no meshes");
        return;
    }
    const float bend[3] = {40, 15, 50};
    const Fingers f = Hands(Relaxed());
    int draws = 0, vertices = 0, apart = 0, still = 0;
    float worst = 0;
    std::string where;
    for (int m : {static_cast<int>(armlevels::kMarines), static_cast<int>(armlevels::kDimas)}) {
        const Pose s = Place(kReach, bend, false, false);
        for (int k = 0; k < kMeshes[m].count; ++k) {
            const Section& sec = g_mesh[m].s[k];
            std::vector<float> rows(sec.skeleton.size() * 12, NAN), bones(sec.skeleton.size() * 12, 0.0f), a, b;
            if (!ByRows(m, k, s, f, rows))
                continue;
            ByBones(m, k, s, f, bones);
            dimaview::Skin(sec, rows.data(), a), dimaview::Skin(sec, bones.data(), b);
            ++draws;
            for (size_t v = 0; v < sec.v.size(); ++v) {
                if (!sec.used[v])
                    continue;
                ++vertices;
                const float off = Dist(&a[v * 3], &b[v * 3]);
                still += !std::isfinite(off);  // (a bone no row moves: left where the game has it)
                apart += off > 0.0005f;
                if (off > worst) {
                    char at[128];
                    std::snprintf(at, sizeof(at), "%s %u at %.2f %.2f %.2f", kMeshes[m].name, sec.count, sec.v[v].p[0], sec.v[v].p[1], sec.v[v].p[2]);
                    worst = off, where = at;
                }
            }
        }
    }
    Report("a11", "the Marines' and Dima's draws placed by skin.cpp's own rows and maps, against their bones' own numbers", draws == 13 && apart == 0 && still == 0,
           "%d draws of 13, %d vertices: %d more than half a millimetre apart, %.3f mm at the most%s%s, %d on a bone no row moves", draws, vertices, apart, worst * 1e3f, where.empty() ? "" : ": ",
           where.c_str(), still);
}

// ---- a7: the sleeve's share and its goes ----
void Shares() {
    using namespace armlevels;
    bool numbers = Share(0) == 0 && Share(kEndFrom) == 0 && Share(kEndTo + 1e-4f) == 1 && Share(1) == 1;
    float step = 0;
    for (float d = 0.1f; d < 0.3f; d += 0.001f)
        step = std::max(step, Share(d + 0.001f) - Share(d)), numbers = numbers && Share(d + 0.001f) >= Share(d);
    float frames[2][barehold::kArmFrames][12] = {};
    for (int side = 0; side < 2; ++side) {
        float* m = frames[side][barehold::kFrameUpper];
        m[0] = m[5] = m[10] = 1, m[3] = side ? 1.0f : -1.0f;
    }
    const float (*const both[2])[12] = {frames[0], frames[1]};
    const float chest[3] = {0.25f, -0.5f, 0.125f};
    float at[2][3], joint[2][3];
    EndOf(frames[0][barehold::kFrameUpper], 0, at[0], joint[0]), EndOf(frames[1][barehold::kFrameUpper], 1, at[1], joint[1]);
    const bool two[2] = {true, true}, left[2] = {true, false}, none[2] = {};
    const float nearby[2] = {0, 0}, farLeft[2] = {1, 0}, half[2] = {0.5f, 1};
    const Goes a = GoesOf(two, nearby, both, chest), b = GoesOf(two, farLeft, both, chest), c = GoesOf(left, half, both, chest), d = GoesOf(none, half, both, chest);
    const bool asBefore = a.n == 1 && a.on[0][0] && a.on[0][1] && std::memcmp(a.chest[0], chest, sizeof(chest)) == 0 && d.n == 1 && !d.on[0][0] && !d.on[0][1];
    const bool parted = b.n == 2 && b.on[0][0] && !b.on[0][1] && !b.on[1][0] && b.on[1][1] && Dist(b.chest[0], joint[0]) < 1e-6f && std::memcmp(b.chest[1], chest, sizeof(chest)) == 0;
    const bool one = c.n == 1 && c.on[0][0] && !c.on[0][1] && std::fabs(Dist(c.chest[0], joint[0]) - Dist(chest, joint[0]) / 2) < 1e-6f;
    // The sleeve from frame to frame, the eyes nowhere near and then at the arm: on past 12 cm and off within 10, over kLetGo; left out at the eyes past the reach only.
    const float upper[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, away[2][3] = {{0, 9, 0}, {0, 9, 0}};
    const float middle[3] = {(armik::kShoulder[0] + armik::kElbow[0]) / 2, (armik::kShoulder[1] + armik::kElbow[1]) / 2, (armik::kShoulder[2] + armik::kElbow[2]) / 2};
    const float close[2][3] = {{0, 9, 0}, {middle[0], middle[1], middle[2] + 0.01f}};
    constexpr float kFrame = 0.014f;
    Sleeve w;
    bool steps = Step(w, 0.11f, upper, 0, away, kFrame, false) && w.share == 0 && Step(w, 0.121f, upper, 0, away, kFrame, false) && w.share > 0 && w.share < 0.05f;
    int gone = 1;
    for (; gone < 100 && w.share < 1; ++gone)
        Step(w, 0.121f, upper, 0, away, kFrame, false);
    steps = steps && std::fabs(gone * kFrame - kLetGo) < 0.02f && Step(w, 0.105f, upper, 0, away, kFrame, false) && w.share == 1;  // (still let go within the 2 cm)
    for (int i = 0; i < 30; ++i)
        Step(w, 0.099f, upper, 0, away, kFrame, false);
    steps = steps && w.share == 0;
    Sleeve flung;
    Step(flung, 0.05f, upper, 0, away, kFrame, false);
    steps = steps && Step(flung, 0.30f, upper, 0, away, kFrame, false) && flung.share == 1 && Step(flung, 0.05f, upper, 0, away, kFrame, true) && flung.share == 0;
    Sleeve e;
    const bool eyes = Step(e, 0.05f, upper, 0, close, kFrame, false) && !Step(e, 0.2f, upper, 0, close, kFrame, false) && Step(e, 0.2f, upper, 0, away, kFrame, false) && e.share == 1 &&
                      FromArm(upper, 0, middle) < 1e-6f;
    Report("a7", "\"armsall\": the share, the sleeves' goes, the sleeve from frame to frame", numbers && step < 0.04f && asBefore && parted && one && steps && eyes,
           "nothing to %.0f cm brought along, all from %.0f, %.3f a millimetre at the most; no arm past it: one go, the chest's point as given %s; the left past it: two, its own where its sleeve closes "
           "%s; one arm: one go %s; let go of the chest in %.2f s past 12 cm and back within 10, at once when flung out or afresh %s; left out at the eyes past the reach alone, closed when it comes "
           "back %s; the default as built: %s",
           kEndFrom * 100, kEndTo * 100, step, asBefore ? "yes" : "NO", parted ? "yes" : "NO", one ? "yes" : "NO", gone * kFrame, steps ? "yes" : "NO", eyes ? "yes" : "NO", kOnByDefault ? "on" : "off");
}

// ---- The eyes ----
constexpr float kHeadset = 52.0f;  // half the widest view, degrees
// The head turned pitch degrees down and yaw to the left of the body about the neck's point; side: -1 the left eye, +1 the right.
dimaview::Eye EyeAt(float pitch, float yaw, float side) {
    const float cp = std::cos(pitch * kDeg), sp = std::sin(pitch * kDeg), cy = std::cos(yaw * kDeg), sy = std::sin(yaw * kDeg);
    const float axis[3][3] = {{cy, 0, -sy}, {sy * -sp, cp, cy * -sp}, {sy * cp, sp, cy * cp}};  // right, up, back
    float eye[3];
    for (int i = 0; i < 3; ++i)
        eye[i] = axis[0][i] * 0.032f * side + axis[1][i] * 0.075f - axis[2][i] * 0.08f;
    dimaview::Eye e;
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            e.view[r * 4 + c] = axis[r][c];
        e.view[r * 4 + 3] = -(axis[r][0] * eye[0] + axis[r][1] * eye[1] + axis[r][2] * eye[2]);
    }
    e.tangent = std::tan(kHeadset * kDeg);
    return e;
}
dimaview::Eye LookAt(const float* from, const float* at, float half) {
    float back[3] = {from[0] - at[0], from[1] - at[1], from[2] - at[2]};
    armik::detail::Normalize(back);
    float up[3] = {0, 1, 0}, right[3];
    if (std::fabs(back[1]) > 0.95f)
        up[1] = 0, up[2] = -1;
    armik::detail::Cross(up, back, right);
    armik::detail::Normalize(right);
    armik::detail::Cross(back, right, up);
    dimaview::Eye e;
    const float* const axis[3] = {right, up, back};
    for (int r = 0; r < 3; ++r) {
        for (int c = 0; c < 3; ++c)
            e.view[r * 4 + c] = axis[r][c];
        e.view[r * 4 + 3] = -armik::detail::Dot(axis[r], from);
    }
    e.tangent = std::tan(half * kDeg);
    return e;
}
// How many pixels of an eye's picture see into the arms: the first surface there its inside, and what's drawn, if anything, 3 cm and more behind it.
int Holes(int m, const std::vector<Drawn>& all, const dimaview::Eye& eye, int size) {
    dimaview::Picture pic(size);
    for (const Drawn& d : all) {
        const Section& s = g_mesh[m].s[d.k];
        for (size_t t = 0; t + 2 < s.index.size(); t += 3)
            dimaview::Triangle(pic, eye, &d.at[s.index[t] * 3], &d.at[s.index[t + 1] * 3], &d.at[s.index[t + 2] * 3], g_mesh[m].outward[d.k], 0);
    }
    int holes = 0;
    for (const dimaview::Pixel& p : pic.px)
        holes += p.first >= 0 && p.inside && (p.front < 0 || p.frontZ - p.firstZ > 0.03f);
    return holes;
}
// A head turned so: both its eyes, and where they are.
struct Head {
    dimaview::Eye eye[2];
    float at[2][3];
    Head(float pitch, float yaw) : eye{EyeAt(pitch, yaw, -1), EyeAt(pitch, yaw, 1)} {
        for (int e = 0; e < 2; ++e)
            for (int i = 0; i < 3; ++i)
                at[e][i] = -(eye[e].view[i] * eye[e].view[3] + eye[e].view[4 + i] * eye[e].view[7] + eye[e].view[8 + i] * eye[e].view[11]);
    }
};
// The longest an edge of the sleeves is over its length at rest (metres).
float DrawnOut(int m, const std::vector<Drawn>& all) {
    float worst = 0;
    for (const Drawn& d : all) {
        if (kMeshes[m].sections[d.k].use != armlevels::kSleeves)
            continue;
        const Section& s = g_mesh[m].s[d.k];
        for (size_t t = 0; t < s.index.size(); ++t) {
            const uint16_t a = s.index[t], b = s.index[t % 3 == 2 ? t - 2 : t + 1];
            worst = std::max(worst, Dist(&d.at[a * 3], &d.at[b * 3]) - Dist(s.v[a].p, s.v[b].p));
        }
    }
    return worst;
}
constexpr float kStraight[3] = {0, 0, 0};
// The furthest a point of the left sleeve's cloth goes from one frame to the next.
float SleeveMoved(int m, const std::vector<Drawn>& was, const std::vector<Drawn>& now) {
    float moved = 0;
    const auto lefts = [](const std::vector<Drawn>& all, int k) -> const Drawn* {
        for (const Drawn& d : all)
            if (d.k == k && d.side != 1)
                return &d;
        return nullptr;
    };
    for (int k = 0; k < kMeshes[m].count; ++k) {
        if (kMeshes[m].sections[k].use != armlevels::kSleeves)
            continue;
        const Drawn *a = lefts(was, k), *b = lefts(now, k);
        const Section& s = g_mesh[m].s[k];
        for (size_t v = 0; a && b && v < s.v.size(); ++v)
            if (s.used[v] && s.v[v].p[0] > 0.10f)
                moved = std::max(moved, Dist(&a->at[v * 3], &b->at[v * 3]));
    }
    return moved;
}
void FarSleeves(int size) {
    for (int m : {static_cast<int>(armlevels::kBareArms), static_cast<int>(armlevels::kBareCuffed)}) {
        const char* const id = m == armlevels::kBareArms ? "a8" : "a8c";
        if (!g_mesh[m].have) {
            Skip(id, "the sleeves past the arm's reach", "no build\\gamemesh\\arms1p_black_bare(_cuff)_mesh");
            continue;
        }
        const Fingers f = Hands(Relaxed());
        const auto held = [&](float ahead) {
            const float wrist[2][3] = {{-0.15f, -0.15f, -ahead}, {0.2f, -0.35f, -0.3f}};
            return Place(wrist, kStraight, true, false);
        };
        // To the bit within the 12 cm.
        float same = 0;
        int alike = 0;
        for (float ahead = 0.40f; ahead < 1.0f; ahead += 0.005f) {
            const Pose off = held(ahead);
            if (off.arm[0].brought > barehold::kSleeveShoulderMost)
                continue;
            Pose on = off;
            Sleeves(on, true);
            const std::vector<Drawn> now = DrawArms(m, on, f), before = DrawArms(m, off, f);
            ++alike;
            same = now.size() == before.size() ? same : 1.0f;
            for (size_t i = 0; i < now.size() && i < before.size(); ++i)
                for (size_t v = 0; v < now[i].at.size(); ++v)
                    same = std::max(same, std::fabs(now[i].at[v] - before[i].at[v]));
        }
        // In time, 72 frames a second: a hand going slowly out and back (0.36 m/s), one flung out (2 m/s), and one held out where the shoulder is brought along 14 cm,
        // swaying 5 mm either way twice a second.
        const auto run = [&](float seconds, const auto& ahead, float skip, float& moved, float& drawnOut) {
            armlevels::Sleeve memory[2];
            std::vector<Drawn> was;
            for (int i = 0; i < static_cast<int>(seconds * 72); ++i) {
                Pose s = held(ahead(i / 72.0f));
                Sleeves(s, true, nullptr, memory, 1 / 72.0f);
                std::vector<Drawn> now = DrawArms(m, s, f);
                drawnOut = std::max(drawnOut, DrawnOut(m, now));
                if (!was.empty() && i / 72.0f > skip)
                    moved = std::max(moved, SleeveMoved(m, was, now));
                was = std::move(now);
            }
        };
        float moved[3] = {}, drawnOut[3] = {};
        run(2.8f, [](float t) { return 0.45f + 0.36f * (t < 1.4f ? t : 2.8f - t); }, 0, moved[0], drawnOut[0]);
        run(0.5f, [](float t) { return std::min(0.45f + 2.0f * t, 0.95f); }, 0, moved[1], drawnOut[1]);
        float at = 0.45f;
        while (at < 1.0f && held(at).arm[0].brought < 0.14f)
            at += 0.001f;
        run(2.5f, [at](float t) { return at + 0.005f * std::sin(t * 12.566f); }, 0.5f, moved[2], drawnOut[2]);
        // A grid of hands, near and far, seen from both eyes with the head about: with the word off, then on. No view left out: the sleeve is on or not by those very eyes.
        float out[2] = {}, worst[4] = {};
        int seen[3] = {};  // the most in one view: in reach (the sleeve on the chest, as it always was), on the way, all let go
        int holes[2] = {}, views = 0, poses = 0, beyond = 0, most = 0, left = 0;
        const bool grid = m == armlevels::kBareArms;  // (the cuffed mesh has the very same sleeves: once)
        for (float x : {-0.45f, -0.15f, 0.1f})
            for (float y : {-0.45f, -0.1f, 0.35f})
                for (float z : {-0.75f, -0.6f, -0.3f})
                    // (2 and 3: the hands drawn back along their way to the edge of the reach, the sleeve a third and two thirds of its time through letting go.)
                    for (int go = 0; go < (grid ? 4 : 0); ++go) {
                        const bool with = go > 0;
                        float wrist[2][3] = {{x, y, z}, {-x, y, z}};
                        Pose placed = Place(wrist, kStraight, true, with);
                        const auto along = [&placed] { return std::max(placed.arm[0].brought, placed.arm[1].brought); };
                        if (go >= 2 && along() <= barehold::kSleeveShoulderMost)
                            continue;
                        for (int back = 0; go >= 2 && back < 200 && along() > barehold::kSleeveShoulderMost + 0.005f; ++back) {
                            for (auto& w : wrist)
                                for (float& c : w)
                                    c *= 0.995f;
                            placed = Place(wrist, kStraight, true, true);
                        }
                        const bool past = along() > barehold::kSleeveShoulderMost;
                        if (go == 1) {
                            ++poses, beyond += past;
                            out[past] = std::max(out[past], DrawnOut(m, DrawArms(m, placed, f)));
                        }
                        for (float pitch : {-40.0f, 0.0f, 35.0f, 70.0f})
                            for (float yaw : {-60.0f, 0.0f, 60.0f}) {
                                const Head head(pitch, yaw);
                                Pose s = placed;
                                armlevels::Sleeve half[2];
                                for (armlevels::Sleeve& h : half)
                                    h.seen = h.beyond = true, h.let = go == 2 ? 0.33f : 0.67f;
                                Sleeves(s, with, head.at, go >= 2 ? half : nullptr, 0);
                                left += go == 1 && (!s.sleeve[0] || !s.sleeve[1]);
                                const std::vector<Drawn> all = DrawArms(m, s, f);
                                for (const dimaview::Eye& e : head.eye) {
                                    const int h = Holes(m, all, e, size);
                                    if (!past) {  // (in reach, where the word changes nothing: but for an eye in the arm itself, which sees its inside)
                                        const float (*const arm)[12] = s.arm[0].m;
                                        if (go == 1 && std::min({armlevels::FromArm(arm[armlevels::kUpperArm], 0, head.at[0]), armlevels::FromArm(arm[armlevels::kUpperArm], 0, head.at[1]),
                                                                 armlevels::FromArm(s.arm[1].m[armlevels::kUpperArm], 1, head.at[0]), armlevels::FromArm(s.arm[1].m[armlevels::kUpperArm], 1, head.at[1])}) > 0.10f)
                                            seen[0] = std::max(seen[0], h);
                                        continue;
                                    }
                                    if (go < 2)
                                        holes[with] += h, views += with;
                                    if (with)
                                        seen[go == 1 ? 2 : 1] = std::max(seen[go == 1 ? 2 : 1], h);
                                    if (go == 1 && h > most)
                                        most = h, worst[0] = x, worst[1] = y, worst[2] = z, worst[3] = pitch;
                                }
                            }
                    }
        if (!grid) {
            Report(id, "the same in time on his arms with the handcuff on", same == 0 && alike > 20 && moved[0] < 0.05f && moved[2] < 0.004f && std::max({drawnOut[0], drawnOut[1], drawnOut[2]}) < 0.08f,
                   "%d poses in reach, %.1e off at the most; %.1f, %.1f and %.1f mm a frame; an edge longer by %.1f, %.1f and %.1f mm", alike, same, moved[0] * 1e3f, moved[1] * 1e3f, moved[2] * 1e3f,
                   drawnOut[0] * 1e3f, drawnOut[1] * 1e3f, drawnOut[2] * 1e3f);
            continue;
        }
        Report(id, "\"armsall\" on Blackburn's arms, near to far past the arm's reach",
               same == 0 && alike > 20 && moved[0] < 0.05f && moved[2] < 0.004f && std::max({drawnOut[0], drawnOut[1], drawnOut[2]}) < 0.08f && out[1] < 0.08f && seen[2] < size * size / 100 &&
                   seen[1] < size * size / 100,
               "to the bit as before while the shoulder is brought along %.0f cm or less (%d poses, %.1e off at the most); its sleeve's cloth from one frame to the next: %.1f mm with a hand going out "
               "and back at 0.36 m/s, %.1f flung out at 2 m/s, %.1f held out at 14 cm brought along and swaying 5 mm; an edge of it longer than at rest by %.1f, %.1f and %.1f mm at the most; %d of %d "
               "poses past the reach: %.1f mm (%.1f in reach); %d views from both eyes, none left out, of %d pixels: %d into the arms (%d with the word off); the most in one %d once let go (hand at "
               "%.2f %.2f %.2f, looking %.0f down), %d on the way, %d in reach (an eye in the arm itself aside), where nothing changed; a sleeve left out at the eyes in %d heads' views",
               barehold::kSleeveShoulderMost * 100, alike, same, moved[0] * 1e3f, moved[1] * 1e3f, moved[2] * 1e3f, drawnOut[0] * 1e3f, drawnOut[1] * 1e3f, drawnOut[2] * 1e3f, beyond, poses,
               out[1] * 1e3f, out[0] * 1e3f, views, size * size, holes[1], holes[0], seen[2], worst[0], worst[1], worst[2], worst[3], seen[1], seen[0], left);
    }
}

// ---- a10: the sleeve in front of the eyes ----
// How much of an eye's picture the arms cover: front faces, as the game draws them.
float Covered(int m, const std::vector<Drawn>& all, const dimaview::Eye& eye, int size) {
    dimaview::Picture pic(size);
    for (const Drawn& d : all) {
        const Section& s = g_mesh[m].s[d.k];
        for (size_t t = 0; t + 2 < s.index.size(); t += 3)
            dimaview::Triangle(pic, eye, &d.at[s.index[t] * 3], &d.at[s.index[t + 1] * 3], &d.at[s.index[t + 2] * 3], g_mesh[m].outward[d.k], 0);
    }
    int n = 0;
    for (const dimaview::Pixel& p : pic.px)
        n += p.front >= 0;
    return static_cast<float>(n) / static_cast<float>(pic.px.size());
}
// One hand anywhere about the head and across the body, the other at rest: what the word adds to each eye's picture past the reach, against what an arm in reach, as it
// always was, covers. every: the table by the eye's distance from the arm, the sleeve on whatever that is.
constexpr float kMuch = 0.35f;
void AtTheEyes(int size, bool every) {
    const int m = armlevels::kBareArms;
    if (!g_mesh[m].have) {
        Skip("a10", "the sleeve in front of the eyes", "no build\\gamemesh\\arms1p_black_bare_mesh");
        return;
    }
    const Fingers f = Hands(Relaxed());
    int views = 0, left = 0, over[2] = {};
    float most[2] = {}, mostOff = 0, inReach = 0, worst[5] = {};  // most: with the sleeve on whatever the eyes, and by them (added)
    float byDistance[15] = {};
    int inDistance[15] = {};
    for (int side = 0; side < 2; ++side)
        for (int ix = 0; ix < 6; ++ix)  // (out to the arm's own side: negative)
            for (int iy = 0; iy < 8; ++iy)
                for (int iz = 0; iz < 5; ++iz) {
                    if (!every && ((ix + iy + iz) & 1) != side)
                        continue;  // (each side half of them, the other half)
                    const float x = -0.6f + ix * 0.2f, y = -0.4f + iy * 0.15f, z = -0.8f + iz * 0.2f;
                    float wrist[2][3] = {{-0.2f, -0.45f, -0.25f}, {0.2f, -0.45f, -0.25f}};
                    wrist[side][0] = side ? -x : x, wrist[side][1] = y, wrist[side][2] = z;
                    const Pose off = Place(wrist, kStraight, true, false);
                    if (off.arm[side].brought > 0.35f)
                        continue;  // (no arm is that long)
                    const bool past = off.arm[side].brought > barehold::kSleeveShoulderMost;
                    Pose on = off;
                    Sleeves(on, true);
                    const std::vector<Drawn> without = DrawArms(m, off, f), with = past ? DrawArms(m, on, f) : std::vector<Drawn>();
                    for (float pitch : {-40.0f, 0.0f, 30.0f, 60.0f})
                        for (float yaw : {-50.0f, -20.0f, 20.0f, 50.0f}) {
                            const Head head(pitch, yaw);
                            Pose s = off;
                            Sleeves(s, true, head.at);
                            const float* upper = off.arm[side].m[armlevels::kUpperArm];
                            const float nearest = std::min(armlevels::FromArm(upper, side, head.at[0]), armlevels::FromArm(upper, side, head.at[1]));
                            if (!every && nearest > (past ? 0.24f : 0.10f))
                                continue;  // (the table: from there on the sleeve adds 11% at the most)
                            for (int e = 0; e < 2; ++e) {
                                const float a = Covered(m, without, head.eye[e], size);
                                if (!past) {
                                    inReach = std::max(inReach, a);
                                    continue;
                                }
                                const float added = Covered(m, with, head.eye[e], size) - a;
                                ++views;
                                mostOff = std::max(mostOff, a);
                                most[0] = std::max(most[0], added), over[0] += added > kMuch;
                                const int bin = std::min(14, static_cast<int>(nearest * 50));
                                byDistance[bin] = std::max(byDistance[bin], added), ++inDistance[bin];
                                if (!s.sleeve[side]) {
                                    ++left;
                                    continue;
                                }
                                over[1] += added > kMuch;
                                if (added > most[1])
                                    most[1] = added, worst[0] = wrist[side][0], worst[1] = y, worst[2] = z, worst[3] = pitch, worst[4] = yaw;
                            }
                        }
                }
    if (every)
        for (int i = 0; i < 15; ++i)
            std::printf("     the nearer eye %2d cm%s from the arm's line: %5d eyes' pictures, the sleeve covers up to %.0f%% more of one\n", i * 2, i == 14 ? " or more" : " to 2 more", inDistance[i],
                        byDistance[i] * 100);
    Report("a10", "\"armsall\": a hand reached up or across the face never puts the sleeve over an eye", views > 600 && over[1] == 0 && left > 0,
           "%d eyes' pictures past the reach with an eye within 24 cm of the arm, one hand all about the head: the word adds %.0f%% of a picture at the most (hand at %.2f %.2f %.2f, looking %.0f down, %.0f to the left), %d over %.0f%%; "
           "the sleeve left out in %d; on whatever the eyes it would add up to %.0f%% (%d over); the arms cover %.0f%% at the most with the word off past the reach, %.0f%% in reach",
           views, most[1] * 100, worst[0], worst[1], worst[2], worst[3], worst[4], over[1], kMuch * 100, left, most[0] * 100, over[0], mostOff * 100, inReach * 100);
}

// ---- a12: Dima's left wrist ----
// The place his two layers part when the wrist bends (a6's widest seam, in the bind pose), and a point round the forearm there: turn degrees about its line, tip towards
// the hand.
constexpr float kLayer[3] = {0.47f, 1.13f, 0.14f};
void Round(const Pose& s, const float* at, float turn, float tip, float* eye) {
    const float e[3] = {armik::kElbow[0], armik::kElbow[1], armik::kElbow[2]}, w[3] = {armik::kWrist[0], armik::kWrist[1], armik::kWrist[2]};
    float a[3], b[3], along[3], side[3], other[3];
    barehold::detail::Point(s.arm[0].m[armlevels::kElbowEnd], e, a);
    barehold::detail::Point(s.arm[0].m[armlevels::kElbowEnd], w, b);
    for (int i = 0; i < 3; ++i)
        along[i] = b[i] - a[i];
    armik::detail::Normalize(along);
    const float up[3] = {0, 1, 0};
    armik::detail::Cross(along, up, side);
    armik::detail::Normalize(side);
    armik::detail::Cross(side, along, other);
    const float c = std::cos(turn * kDeg), n = std::sin(turn * kDeg), ct = std::cos(tip * kDeg), st = std::sin(tip * kDeg);
    for (int i = 0; i < 3; ++i)
        eye[i] = at[i] + 0.30f * ((other[i] * c + side[i] * n) * ct + along[i] * st);
}
// Looked at from all round, 30 cm off: how much of the 3 cm about it sees into the arm (Holes) bent 60 degrees each way, and straight. It is where his
// watch's strap, a single side of cloth that stays with the forearm, meets the wrist's skin, which goes with the hand: a gap of a few square millimetres opens between the
// two, the game's own weights (straight there is one already). Said with its size, and held to it.)
void DimasWrist() {
    const int m = armlevels::kDimas;
    if (!g_mesh[m].have) {
        Skip("a12", "Dima's left wrist bent", "no build\\gamemesh\\arms1p_rus_mesh");
        return;
    }
    constexpr int kSize = 240;
    const Fingers f = Hands(Relaxed());
    int most[3] = {}, views = 0;
    float where[3][2] = {};
    for (int go = 0; go < 3; ++go) {
        const float bend[3] = {go == 0 ? 0.0f : go == 1 ? 60.0f : -60.0f, 0, 0};
        const Pose s = Place(kReach, bend, false, false);
        std::vector<Drawn> all = DrawArms(m, s, f);
        for (Drawn& d : all)  // (the left arm alone: the right's points where no eye looks)
            for (size_t v = 0; v < g_mesh[m].s[d.k].v.size(); ++v)
                if (g_mesh[m].s[d.k].v[v].p[0] < 0)
                    d.at[v * 3] = d.at[v * 3 + 2] = 0, d.at[v * 3 + 1] = 100;
        float at[3];
        barehold::detail::Point(s.arm[0].m[armlevels::kTwistB], kLayer, at);
        for (float turn = 0; turn < 360; turn += 15)
            for (float tip : {-45.0f, 0.0f, 45.0f}) {
                float eye[3];
                Round(s, at, turn, tip, eye);
                const int inside = Holes(m, all, LookAt(eye, at, 3), kSize);
                ++views;
                if (inside > most[go])
                    most[go] = inside, where[go][0] = turn, where[go][1] = tip;
            }
    }
    const float each = 2 * 300.0f * std::tan(3 * kDeg) / kSize, area = each * each;  // (square millimetres a pixel)
    Report("a12", "Dima's left wrist bent 60 degrees: the gap by his watch's strap stays under 15 square millimetres", std::max({most[0], most[1], most[2]}) * area < 15.0f,
           "%d views from all round 30 cm off, the 3 cm about the place: the most to see into in one %.1f square millimetres straight, %.1f bent one way (from %.0f degrees round, tipped %.0f), %.1f the "
           "other (%.0f, %.0f)",
           views, most[0] * area, most[1] * area, where[1][0], where[1][1], most[2] * area, where[2][0], where[2][1]);
}

// ---- a9: the wiring ----
void Wiring() {
    std::string skin, hands, header;
    if (!Slurp("src\\skin.cpp", skin) || !Slurp("src\\hands.cpp", hands) || !Slurp("src\\skin.h", header)) {
        Skip("a9", "the wiring", "no src beside the build folder nor in the working folder");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    // The line taken out of a file still there: a value of the read's own that starts at the default, set by the line alone and handed over once the whole file is read.
    const auto lineGone = [&skin] {
        constexpr size_t kNone = std::string::npos;
        const size_t reader = skin.find("void ReadWeaponSelection()"), ends = skin.find("\n}\n", reader), loop = skin.find("for (char* line = text; line && *line;)", reader);
        const size_t starts = skin.find("bool armsAll = armlevels::kOnByDefault;", reader), word = skin.find("WordAt(line, \"armsall\")", loop);
        const size_t last = skin.find("watch |= std::strstr(line, \"watch\")", loop), given = skin.find("SetArmsAll(armsAll);", loop);
        return reader != kNone && ends != kNone && loop < ends && starts < loop && word < last && last < given && given < ends;
    };
    const bool noLine = lineGone();
    const bool read = has(skin, "weaponwords::WordAt(line, \"armsall\")"), noFile = has(skin, "SetArmsAll(armlevels::kOnByDefault)"), goes = has(skin, "armlevels::GoesOf("),
               kept = has(hands, "armlevels::Step(s_sleeve[side], broughtAlong, r.upper, side, eyes, seconds, armFresh)"), carried = has(header, "bareShare[2]");
    Report("a9", "the wiring in src", read && noFile && noLine && goes && kept && carried,
           "the word read %s, its default with no file %s and with its line gone from the file %s, the sleeves drawn by their goes %s, the sleeve kept by the word %s, its share carried %s", read ? "yes" : "NO", noFile ? "yes" : "NO",
           noLine ? "yes" : "NO",            goes ? "yes" : "NO", kept ? "yes" : "NO", carried ? "yes" : "NO");
}

// ---- The pictures ----
// closed: Dima's sleeves' ends with them, the mod's own triangles and places on the texture (dimasleeve.h).
dimaview::Lit Taken(int m, const std::vector<Drawn>& all, const dimaview::Eye& eye, const dimaview::Texture& texture, int tile, bool closed = false) {
    dimaview::Lit pic(tile * 2);
    const float textured[3] = {1.25f, 1.25f, 1.25f}, cloth[3] = {128, 122, 96}, plain[3] = {196, 150, 120}, steel[3] = {150, 152, 158};
    for (const Drawn& d : all) {
        const Section& s = g_mesh[m].s[d.k];
        // (Blackburn's and the Marines' sleeves are of the uniform's own texture, not among the arms': in a plain colour.)
        // (The handcuff's likewise: in grey.)
        const bool cuff = kMeshes[m].sections[d.k].use == armlevels::kCuff, sleeve = kMeshes[m].sections[d.k].use == armlevels::kSleeves && m != armlevels::kDimas,
                   use = texture.w && !sleeve && !cuff;
        for (size_t t = 0; t + 2 < s.index.size(); t += 3) {
            float places[3][2];
            for (int c = 0; c < 3; ++c)
                places[c][0] = s.v[s.index[t + c]].uv[0], places[c][1] = s.v[s.index[t + c]].uv[1];
            dimaview::LitTriangle(pic, eye, d.at, d.normal, &s.index[t], g_mesh[m].outward[d.k], use ? textured : cuff ? steel : sleeve ? cloth : plain, use ? &texture : nullptr, use ? places : nullptr);
        }
        if (closed && m == armlevels::kDimas && kMeshes[m].sections[d.k].use == armlevels::kSleeves)
            for (int t = 0; t + 2 < dimasleeve::kColourEndCount; t += 3) {
                uint16_t corner[3];
                float places[3][2];
                for (int c = 0; c < 3; ++c) {
                    const uint16_t own = dimasleeve::kEndIndices.index[t + c];
                    corner[c] = dimasleeve::kEndPointOf[own];
                    places[c][0] = dimaview::Half(dimasleeve::kEndPoints[own].cloth[0][0]), places[c][1] = dimaview::Half(dimasleeve::kEndPoints[own].cloth[0][1]);
                }
                dimaview::LitTriangle(pic, eye, d.at, d.normal, corner, g_mesh[m].outward[d.k], use ? textured : plain, use ? &texture : nullptr, use ? places : nullptr);
            }
    }
    return dimaview::Halved(pic);
}
void Pictures(const std::string& folder, const std::string& textures) {
    constexpr int kTile = 460;
    const Fingers relaxed = Hands(Relaxed());
    handpose::Fingers g;
    g.thumb = 0.4f;
    for (float& c : g.curl)
        c = 0.55f;
    const Fingers grip = Hands(g);
    const std::string head = textures + "\\characters_arms_arms1p_";
    for (const armlevels::Level& level : armlevels::kLevels)
        for (int which = 0; which < 2; ++which) {
            const int m = level.mesh[which];
            if (m < 0 || !g_mesh[m].have)
                continue;
            const bool bare = kMeshes[m].way == armlevels::kBare;
            const std::string own = level.skin;
            const std::string file = m == armlevels::kMarines ? "bareglove03_textures_arms1p_bareglove03_" + (own.empty() || own == "dima" ? "" : own + "_") + "c.bmp"
                                     : bare                   ? std::string("bare01_textures_arms1p_bare01_c.bmp")
                                     : m == armlevels::kDimas ? std::string("ru_textures_arms1p_ru_dima_c.bmp")
                                                              : std::string("femalepilot_textures_arms1p_femalepilot_c.bmp");
            dimaview::Texture texture;
            if (!textures.empty() && !dimaview::LoadBmp(head + file, texture))
                std::printf("     no %s: in a plain colour\n", file.c_str());
            dimaview::Sheet sheet(kTile, 4, 2);
            // The arms: from the player's own eyes, ahead and down, from the left, from in front.
            const std::vector<Drawn> arms = DrawArms(m, Place(kReach, kStraight, bare, false), relaxed, true);
            const float middle[3] = {0, -0.3f, -0.2f}, fromLeft[3] = {-1.0f, -0.05f, -0.35f}, fromFront[3] = {0.1f, -0.1f, -1.2f};
            sheet.Put(0, 0, Taken(m, arms, EyeAt(35, 0, -1), texture, kTile));
            sheet.Put(1, 0, Taken(m, arms, EyeAt(70, 0, 1), texture, kTile));
            sheet.Put(2, 0, Taken(m, arms, LookAt(fromLeft, middle, 22), texture, kTile));
            sheet.Put(3, 0, Taken(m, arms, LookAt(fromFront, middle, 22), texture, kTile));
            // The usual four of a hand: the left from its back, its palm, the thumb's side and the fingertips; bent 40 degrees, the fingers half closed.
            const float bend[3] = {40, 0, 20};
            const Pose bent = Place(kReach, bend, bare, false);
            const std::vector<Drawn> hand = DrawArms(m, bent, grip, true);
            const float* h = bent.arm[0].m[armlevels::kHand];
            const float middleOf[3] = {0.53f, 1.105f, 0.19f}, fingers[3] = {0.437f, -0.544f, 0.716f};
            float centre[3], palm[3], palmAt[3], along[3], across[3];
            handpose::PalmNormal(palm);
            barehold::detail::Point(h, middleOf, centre);
            armik::detail::Rotate(h, palm, palmAt);
            armik::detail::Rotate(h, fingers, along);
            armik::detail::Cross(palmAt, along, across);
            const float* const from[4] = {palmAt, palmAt, across, along};
            const float sign[4] = {-0.6f, 0.6f, -0.6f, 0.6f};
            for (int v = 0; v < 4; ++v) {
                const float eye[3] = {centre[0] + from[v][0] * sign[v], centre[1] + from[v][1] * sign[v], centre[2] + from[v][2] * sign[v]};
                sheet.Put(v, 1, Taken(m, hand, LookAt(eye, centre, 14), texture, kTile));
            }
            const std::string path = folder + "\\arms_" + level.file + (m == armlevels::kBareCuffed ? "_cuffed" : which && !bare ? "_2" : "") + ".png";
            std::printf("     %s: %s, %s\n", sheet.Save(path) ? "written" : "NOT WRITTEN", path.c_str(), kMeshes[m].whose);
        }
    // Dima's with "dimasleeve 1", its ends closed: beside them as they are, from the eyes, over the shoulder, from the side and ahead.
    if (g_mesh[armlevels::kDimas].have) {
        const int m = armlevels::kDimas;
        dimaview::Texture texture;
        if (!textures.empty())
            dimaview::LoadBmp(head + "ru_textures_arms1p_ru_dima_c.bmp", texture);
        dimaview::Sheet sheet(kTile, 4, 2);
        const Pose s = Place(kReach, kStraight, false, false);
        const float middle[3] = {0, -0.3f, -0.2f}, over[3] = {-0.45f, 0.45f, 0.35f}, fromLeft[3] = {-1.0f, -0.05f, -0.35f};
        for (int closed = 0; closed < 2; ++closed) {
            const std::vector<Drawn> all = DrawArms(m, s, relaxed, true, closed != 0);
            sheet.Put(0, closed, Taken(m, all, EyeAt(60, 25, -1), texture, kTile, closed != 0));
            sheet.Put(1, closed, Taken(m, all, EyeAt(70, 0, 1), texture, kTile, closed != 0));
            sheet.Put(2, closed, Taken(m, all, LookAt(over, middle, 24), texture, kTile, closed != 0));
            sheet.Put(3, closed, Taken(m, all, LookAt(fromLeft, middle, 22), texture, kTile, closed != 0));
        }
        std::string path = folder + "\\dimasleeve.png";
        std::printf("     %s: %s (dimasleeve 0 above, 1 below)\n", sheet.Save(path) ? "written" : "NOT WRITTEN", path.c_str());
        // The place inside his left wrist whose two layers part (a6), bent 60 degrees each way: close, from four sides.
        dimaview::Sheet wrist(kTile, 4, 2);
        for (int way = 0; way < 2; ++way) {
            const float bend[3] = {way ? -60.0f : 60.0f, 0, 0};
            const Pose bent = Place(kReach, bend, false, false);
            const std::vector<Drawn> all = DrawArms(m, bent, relaxed, true);
            float at[3];
            barehold::detail::Point(bent.arm[0].m[armlevels::kTwistB], kLayer, at);
            for (int v = 0; v < 4; ++v) {
                float eye[3];
                Round(bent, at, v * 90.0f, 0, eye);
                wrist.Put(v, way, Taken(m, all, LookAt(eye, at, 14), texture, kTile));
            }
        }
        path = folder + "\\dima_wrist.png";
        std::printf("     %s: %s (bent 60 degrees one way above, the other below)\n", wrist.Save(path) ? "written" : "NOT WRITTEN", path.c_str());
    }
    // Blackburn's past the arm's reach: the word off (above) and on (below), from the eyes and from outside.
    const int m = armlevels::kBareArms;
    if (!g_mesh[m].have)
        return;
    dimaview::Texture texture;
    if (!textures.empty())
        dimaview::LoadBmp(head + "bare01_textures_arms1p_bare01_c.bmp", texture);
    struct Reaching {
        const char* name;
        float wrist[2][3];
        float pitch, yaw;
    } const fars[] = {{"ahead", {{-0.15f, -0.2f, -0.75f}, {0.2f, -0.2f, -0.75f}}, 25, 0},
                      {"ahead_low", {{-0.2f, -0.45f, -0.65f}, {0.2f, -0.45f, -0.65f}}, 50, 15},
                      {"up", {{-0.3f, 0.35f, -0.55f}, {0.3f, 0.35f, -0.55f}}, -25, 15},
                      {"side", {{-0.92f, -0.1f, -0.2f}, {0.92f, -0.1f, -0.2f}}, 15, 60},
                      {"just_past", {{-0.15f, -0.25f, -0.68f}, {0.2f, -0.3f, -0.4f}}, 45, 20}};
    for (const Reaching& f : fars) {
        dimaview::Sheet sheet(kTile, 4, 2);
        for (int with = 0; with < 2; ++with) {
            const Pose s = Place(f.wrist, kStraight, true, with != 0);
            const std::vector<Drawn> all = DrawArms(m, s, relaxed, true);
            const float middle[3] = {f.wrist[0][0] / 2, (f.wrist[0][1] - 0.16f) / 2, f.wrist[0][2] / 2}, side[3] = {middle[0] - 1.0f, middle[1] + 0.3f, middle[2] + 0.6f};
            sheet.Put(0, with, Taken(m, all, EyeAt(f.pitch, f.yaw, -1), texture, kTile));
            sheet.Put(1, with, Taken(m, all, EyeAt(f.pitch + 25, f.yaw + 20, -1), texture, kTile));
            sheet.Put(2, with, Taken(m, all, EyeAt(60, 60, -1), texture, kTile));
            sheet.Put(3, with, Taken(m, all, LookAt(side, middle, 26), texture, kTile));
            if (with)
                std::printf("     %s: the left's shoulder brought along %.0f cm, the right's %.0f\n", f.name, s.arm[0].brought * 100, s.arm[1].brought * 100);
        }
        const std::string path = folder + "\\armsall_" + f.name + ".png";
        std::printf("     %s: %s (the word off above, on below)\n", sheet.Save(path) ? "written" : "NOT WRITTEN", path.c_str());
    }
}

}  // namespace

int main(int argc, char** argv) {
    std::string pictures, textures;
    bool fingers = false, cover = false;
    for (int i = 1; i < argc; ++i)
        if (std::strcmp(argv[i], "draw") == 0 && i + 1 < argc)
            pictures = argv[++i];
        else if (std::strcmp(argv[i], "textures") == 0 && i + 1 < argc)
            textures = argv[++i];
        else if (std::strcmp(argv[i], "fingers") == 0)
            fingers = true;
        else if (std::strcmp(argv[i], "cover") == 0)
            cover = true;
    Load();
    ReadRows();
    Tables();
    Recognised();
    Files();
    Bones();
    HandsAlike(fingers);
    Wrists();
    Maps();
    Shares();
    FarSleeves(160);
    AtTheEyes(cover ? 64 : 48, cover);
    DimasWrist();
    Wiring();
    if (!pictures.empty())
        Pictures(pictures, textures);
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
