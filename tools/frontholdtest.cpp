// The player's hand on the held guns' front grips, fitted clear of the gun (src/fronthold.h, src/magposes/*_front.h; weapon.txt "fronthold"), without the
// game. The game's own hand rests with its fingers 5 to 23 mm in every gun: the flat game never shows it, a headset does.
//   H1  fronthold.h's rows: one a gun, each with its hold and fingers, the hold a turn, its own gun's row in skin.cpp's kHeldKinds (its text); the hand's
//       middle its leftPalm, where the player's own hand holds the gun with the word on, and within 60 mm of where the game's own left palm rests on it
//   H2  on the guns' own meshes, exactly (tools/handinmesh.h), on all four real hands (the Marines' gloves, Dima's hands; the left, and the right as its
//       mirror image about the gun's middle, each in its own skin): no finger, thumb or palm deeper than 1.5 mm in the gun nor it in them, as fitted and
//       with the fingers opened as hands.cpp opens them for a light grip (handpose::FittedBend, every squeeze, by the row's opens); as fitted, on either left hand, three of
//       the four fingers' ends at least within 5 mm of it, and the fingers round its right side while the thumb is on its left. The ones fitted again for
//       "fits1221" (fits1221.h's kFronts) as well, by their own rows
//   S1  skin.cpp: "fronthold" its default fronthold::kOnByDefault alone, with no line and with no file; the 870's by "pump870"; none while the gun has a
//       foregrip on it; given through the one way in (FittedFront) and never of the game's own left hand as its animation has it; the gun held where that
//       hand is (HoldLeftPalm), a first draw's wait for the game's own hands by theirs (HeldLeftPalm)
// Usage: frontholdtest [a folder with the dumps ...] [src=<folder>] (build and src by default: mesh_<count>_<first>_* by weapon.txt "dump";
// gamemesh\arms1p_rus_mesh by gamesounds --mesh; a gun or a hand with none is skipped and named). Prints PASS or FAIL per check; the exit code is the failures.

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include "../src/fits1221.h"
#include "../src/fronthold.h"
#include "../src/handmag.h"
#include "../src/handpose.h"
#include "../src/scarhrows.h"
#include "handinmesh.h"
#include "meshdump.h"

// (log.cpp's, for fits1221.h: nothing said here.)
void Log(const char*, ...) {}

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what.c_str());
    std::fflush(stdout);
}
void Skip(const std::string& what) {
    ++g_skipped;
    std::printf("SKIP %s\n", what.c_str());
}

constexpr float kDeepest = 0.0015f, kEndsNear = 0.005f, kPalmNear = 0.060f;
constexpr float kMiddle[3] = {0.537f, 1.098f, 0.207f};  // the left glove's middle where it was made

// Each gun's draw (its count, its first index, its frame's bone) and where the game's left palm rests on its frame (its row's leftPalm in skin.cpp).
struct Gun {
    unsigned body;
    int first, frame;
    float palm[3];
    const char* in = "";  // the folder in each given one its dump is in
};
constexpr Gun kGuns[] = {
    {21723, 0, 2, {0.001f, -0.031f, 0.548f}},    {17991, 0, 2, {0.003f, -0.035f, 0.517f}},   {21585, 0, 4, {0.004f, -0.031f, 0.551f}},
    {19314, 234, 2, {0.004f, -0.026f, 0.538f}},  {13377, 0, 3, {-0.017f, 0.020f, 0.660f}},   {15012, 0, 1, {0.0027f, -0.0349f, 0.5175f}},
    {18720, 0, 4, {0.0053f, -0.0799f, 0.4885f}}, {17937, 0, 3, {0.0060f, -0.0483f, 0.6109f}}, {21105, 0, 0, {0.0054f, -0.0299f, 0.5380f}},
    {16398, 0, 3, {0.0097f, -0.0706f, 0.4683f}}, {24186, 0, 3, {0.0452f, -0.0627f, 0.4783f}}, {23298, 2310, 7, {0.015f, -0.073f, 0.715f}},
    {12450, 0, 0, {0.0276f, -0.0640f, 0.4787f}, "\\m320play"},  // (the game's own dump of it has its front grip folded; this one is a copy, posed as it's held: m320alonetest --play)
    {r870rows::kBody, 0, 3, {r870rows::kLeftPalm[0], r870rows::kLeftPalm[1], r870rows::kLeftPalm[2]}},  // (these two for fits1221.h's)
    {scarhrows::kBody, 0, 3, {scarhrows::kLeftPalm[0], scarhrows::kLeftPalm[1], scarhrows::kLeftPalm[2]}},
};
const Gun* GunOf(unsigned body) {
    for (const Gun& g : kGuns)
        if (g.body == body)
            return &g;
    return nullptr;
}

bool Turn(const float* m) {
    for (int i = 0; i < 3; ++i)
        for (int j = i; j < 3; ++j) {
            const float d = m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2];
            if (std::fabs(d - (i == j ? 1.0f : 0.0f)) > 1e-3f)
                return false;
        }
    const float det = m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
    return std::fabs(det - 1.0f) < 2e-3f;
}
std::string ReadText(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::stringstream s;
    s << in.rdbuf();
    std::string t = s.str();
    t.erase(std::remove(t.begin(), t.end(), '\r'), t.end());
    return t;
}
bool Has(const std::string& text, const char* what) { return text.find(what) != std::string::npos; }

// Every one of count by f, on as many threads as there are.
template <typename F>
void Each(size_t count, F f) {
    std::atomic<size_t> next{0};
    std::vector<std::thread> threads;
    for (unsigned i = 0; i < std::clamp(std::thread::hardware_concurrency(), 1u, 16u); ++i)
        threads.emplace_back([&] {
            for (size_t k; (k = next++) < count;)
                f(k);
        });
    for (std::thread& t : threads)
        t.join();
}

// ---------------------------------------------------------------- H1: the rows
void H1(const std::string& src) {
    // skin.cpp's text with the rows' headers': a gun's body as kHeldKinds has it, "{<count>, " or its header's kBody.
    const std::string skin = ReadText(src + "\\skin.cpp");
    const size_t from = skin.find("constexpr HeldKind kHeldKinds[] = {"), to = from == std::string::npos ? from : skin.find("\n};\n", from);
    const std::string kinds = to == std::string::npos ? std::string() : skin.substr(from, to - from);
    if (kinds.empty())
        Skip("H1 the guns' own rows: no kHeldKinds in " + src + "\\skin.cpp");
    const struct { unsigned body; const char* text; } own[] = {{12450, "{m320alone::kBody,"}, {15012, "{asvalrows::kBody,"}, {18720, "{f2000rows::kBody,"}, {17937, "{sg553rows::kBody,"},
                                                               {21105, "{g36crows::kBody,"}, {16398, "{p90rows::kBody,"},   {24186, "{mp7rows::kBody,"},
                                                               {23298, "{pkprows::kBody,"}};
    std::string off, palms;
    for (const fronthold::Fitted& f : fronthold::kFitted) {
        std::string why;
        if (!f.hold || !f.fingers || !Turn(f.hold))
            why = "no hold that's a turn";
        else if (fronthold::On(f.gunBody) != &f)
            why = "not the row its gun is given";
        else if (const Gun* g = GunOf(f.gunBody); !g)
            why = "not in this test's list";
        else {
            float at[3], far2 = 0.0f, own2 = 0.0f;
            for (int i = 0; i < 3; ++i) {
                at[i] = f.hold[i] * (kMiddle[0] - f.hold[3]) + f.hold[4 + i] * (kMiddle[1] - f.hold[7]) + f.hold[8 + i] * (kMiddle[2] - f.hold[11]);
                far2 += (at[i] - g->palm[i]) * (at[i] - g->palm[i]);
                own2 += (at[i] - f.leftPalm[i]) * (at[i] - f.leftPalm[i]);
            }
            char one[80];
            std::snprintf(one, sizeof(one), "%s%s %.0f", palms.empty() ? "" : ", ", f.gun, std::sqrt(far2) * 1000.0f);
            palms += one;
            if (std::sqrt(far2) > kPalmNear)
                why = "its middle " + std::to_string(std::sqrt(far2) * 1000.0f) + " mm from the game's palm";
            if (std::sqrt(own2) > 1e-4f)
                why = "its leftPalm not the hand's middle";
            std::string row = "{" + std::to_string(f.gunBody) + ", ";
            for (const auto& o : own)
                if (o.body == f.gunBody)
                    row = o.text;
            if (why.empty() && !kinds.empty() && !Has(kinds, row.c_str()))
                why = "no gun's row of that body in kHeldKinds";
        }
        if (!why.empty())
            off += (off.empty() ? "" : "; ") + std::string(f.gun) + ": " + why;
    }
    Check(off.empty(), "H1 " + std::to_string(std::size(fronthold::kFitted)) + " guns' front hands, a row each, their holds a turn, on guns the mod has, each held at the hand's own middle; "
                           "that from the game's palm in mm: " + palms + (off.empty() ? "" : "; not: " + off));
}

// ---------------------------------------------------------------- H2: on the meshes
std::vector<std::string> g_folders;
handinmesh::Glove gloves[2][2];  // [the Marines', Dima's][left, right]
bool have[2] = {};
const char* const kGlove[2] = {"the Marines'", "Dima's"};
void LoadGloves() {
    for (const std::string& folder : g_folders) {
        have[0] = have[0] || (handinmesh::LoadMarines(folder, gloves[0][0]) && handinmesh::LoadMarines(folder, gloves[0][1], true));
        const std::string his = folder + "\\gamemesh\\arms1p_rus_mesh";
        have[1] = have[1] || (handinmesh::LoadDimas(his, gloves[1][0]) && handinmesh::LoadDimas(his, gloves[1][1], true));
    }
    if (!have[0])
        Skip("H2 the Marines' gloves: no mesh_13755_15051_* (weapon.txt \"dump 13755 15051\")");
    if (!have[1])
        Skip("H2 Dima's hands: no gamemesh\\arms1p_rus_mesh (gamesounds --mesh)");
}

struct Job {
    const fronthold::Fitted* f;
    const handinmesh::Piece* gun;
    int side, glove, opened;  // opened: how many tenths of the way open a light grip has the fingers (0: as fitted)
    bool ok = false;
    float in = 0.0f;
    std::string said;
};
void Measure(Job& job) {
    float fingers[handpose::kBones][12];
    std::memcpy(fingers, job.f->fingers, sizeof(fingers));
    if (job.opened) {
        float bend[5];
        handpose::FittedBend(0.58f * (1.0f - static_cast<float>(job.opened) / 10.0f), 0.0f, false, bend);
        for (float& d : bend)
            d *= job.f->opens;
        handpose::BendFurther(fingers, bend);
    }
    const handinmesh::Posed hand = handinmesh::Pose(gloves[job.glove][job.side], fingers, job.f->hold, job.side == 1);
    const float still[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    const handinmesh::Depth on = handinmesh::Between(hand, *job.gun, still, 0.002f, 0.02f);
    int part = 1, ends = 0;
    job.in = on.Most(&part);
    for (int f = 1; f < 5; ++f)
        ends += on.off[f] <= kEndsNear;
    // Round it: the fingers' farthest skin past the gun's middle to its right (the right hand's, its mirror, to its left), the thumb's to the other side.
    float reach = -1.0f, thumb = -1.0f;
    const float out = job.side ? 1.0f : -1.0f;
    for (size_t t = 0; t < hand.all.Count(); ++t)
        for (int v = 0; v < 3; ++v) {
            const float x = hand.all.Tri(t)[v * 3] * out;
            if (hand.all.label[t] >= 1 && hand.all.label[t] <= 4)
                reach = std::max(reach, x);
            else if (hand.all.label[t] == 0)
                thumb = std::max(thumb, -x);
        }
    const bool held = job.opened || job.side || (ends >= 3 && reach > 0.0f && thumb > 0.0f);
    job.ok = job.in <= kDeepest && held;
    char text[400];
    std::snprintf(text, sizeof(text), "%s %s: %.2f mm in it (the %s); the fingers off it %.1f %.1f %.1f %.1f, the thumb %.1f, the palm %.1f mm", kGlove[job.glove],
                  job.side ? "right" : "left", job.in * 1000.0f, handinmesh::kPartName[part], on.off[1] * 1000.0f, on.off[2] * 1000.0f, on.off[3] * 1000.0f, on.off[4] * 1000.0f,
                  on.off[0] * 1000.0f, on.off[5] * 1000.0f);
    job.said = text;
}
void H2() {
    if (!have[0] && !have[1])
        return;
    std::vector<const fronthold::Fitted*> rows;
    for (const fronthold::Fitted& f : fronthold::kFitted)
        rows.push_back(&f);
    for (const fronthold::Fitted& f : fits1221::kFronts)
        rows.push_back(&f);
    std::vector<handinmesh::Piece> pieces(rows.size());
    std::vector<char> there(pieces.size());
    Each(pieces.size(), [&](size_t i) {
        const Gun* g = GunOf(rows[i]->gunBody);
        for (const std::string& folder : g_folders) {
            meshdump::Mesh all;
            if (!there[i] && g && meshdump::LoadDraw(folder + g->in, static_cast<int>(g->body), g->frame, {}, all, -1, 0, g->first))
                pieces[i] = handinmesh::PieceOf(all), there[i] = 1;
        }
    });
    for (size_t i = 0; i < pieces.size(); ++i) {
        const fronthold::Fitted& f = *rows[i];
        const std::string name = std::string("H2 the ") + f.gun + (i < std::size(fronthold::kFitted) ? "" : " (fits1221)");
        if (!there[i]) {
            Skip(name + ": no mesh_" + std::to_string(f.gunBody) + "_*");
            continue;
        }
        std::vector<Job> jobs;
        for (int g = 0; g < 2; ++g)
            for (int side = 0; have[g] && side < 2; ++side)
                for (const int opened : {0, 2, 4, 6, 8, 10})
                    jobs.push_back({&f, &pieces[i], side, g, opened});
        Each(jobs.size(), [&](size_t k) { Measure(jobs[k]); });
        bool ok = true;
        float opened = 0.0f;
        std::string said, worst;
        for (const Job& job : jobs) {
            ok = ok && job.ok;
            if (!job.opened)
                said += (said.empty() ? "" : "; ") + job.said;
            else if (job.in > opened)
                opened = job.in, worst = job.said;
        }
        char more[96];
        std::snprintf(more, sizeof(more), "; opened for a light grip (%.1f of the way) %.2f mm at most", f.opens, opened * 1000.0f);
        Check(ok, name + ": " + said + more + (opened > kDeepest ? " (" + worst + ")" : ""));
    }
}

// ---------------------------------------------------------------- S1: skin.cpp
void S1(const std::string& src) {
    const std::string skin = ReadText(src + "\\skin.cpp");
    if (skin.empty()) {
        Skip("S1: no " + src + "\\skin.cpp");
        return;
    }
    size_t uses = 0;
    for (size_t p = skin.find("fronthold::kOnByDefault"); p != std::string::npos; p = skin.find("fronthold::kOnByDefault", p + 1))
        ++uses;
    const bool word = Has(skin, "std::atomic<bool> g_frontHold{fronthold::kOnByDefault};") && Has(skin, "g_frontHold.store(fronthold::kOnByDefault, std::memory_order_relaxed);") &&
                      Has(skin, "int frontHold = fronthold::kOnByDefault ? 1 : 0;") &&
                      Has(skin, "weaponwords::WordAt(line, \"fronthold\")) {\n            frontHold = 1;\n            sscanf_s(fh + 9, \"%d\", &frontHold);") &&
                      Has(skin, "if (g_frontHold.exchange(frontHold != 0) != (frontHold != 0)) {") && uses >= 4;
    const bool given = Has(skin, "    if (g_rigKind == r870rows::kBody)\n        return g_pump870.load(std::memory_order_relaxed) ? fits1221::Front(&fronthold::kR870, r870rows::kBody) : nullptr;\n"
                                 "    return FrontHoldOn(g_rigKind);\n") &&
                       Has(skin, "    return g_frontHold.load(std::memory_order_relaxed) && !HeldForegrip(gunBody) ? fits1221::Front(fronthold::On(gunBody), gunBody) : nullptr;\n") &&
                       Has(skin, "    const fronthold::Fitted* fit = FittedFrontNow();\n") && Has(skin, "if (!fit || !Invert(fit->hold, glove))") &&
                       Has(skin, "Compose(glove, fit->fingers[b], bones[b]);") && Has(skin, "return FittedFrontNow() != nullptr;");
    const bool grip = Has(skin, "    if (!gunBody || !g_foregripFrame || g_foregripKind != gunBody || g_frameSerial.load(std::memory_order_relaxed) - g_foregripFrame > foregrips::kDrawnWithin)\n"
                                "        return nullptr;\n    return foregrips::On(gunBody);\n") &&
                      Has(skin, "    const foregrips::Fitted* f = HeldForegrip(kind.bodyIndices);\n    return f ? f->leftPalm : kind.leftPalm;\n");
    const std::string hands = ReadText(src + "\\hands.cpp");
    const bool opens = Has(skin, "    const fronthold::Fitted* fit = FittedFrontNow();\n    return fit ? fit->opens : 1.0f;\n") &&
                       Has(hands, "    if (const float opens = mode == Bend::kFitted ? skin::FrontGripOpens() : 1.0f; opens < 1.0f)\n        for (float& d : target)\n            d *= opens;");
    const bool held = Has(skin, "    const fronthold::Fitted* f = FrontHoldOn(kind.bodyIndices);\n    return f ? f->leftPalm : HeldLeftPalm(kind);\n") &&
                      Has(skin, "    std::memcpy(left, HoldLeftPalm(kind), sizeof(kind.leftPalm));\n") &&
                      Has(skin, "    std::memcpy(out.leftPalm, HoldLeftPalm(kind), sizeof(out.leftPalm));\n") &&
                      Has(skin, "        std::memcpy(rest[1], HeldLeftPalm(kind), sizeof(kind.leftPalm));\n");
    char what[400];
    std::snprintf(what, sizeof(what), "S1 %s: \"fronthold\" its default fronthold::kOnByDefault alone (%s now) %d; the 870's by \"pump870\", the others' by it and by the gun's body %d; "
                                      "none while the gun has a foregrip on it %d; the gun held where that hand is, the first draw's wait by the game's %d; "
                                      "its fingers opened by its row's opens %d",
                  src.c_str(), fronthold::kOnByDefault ? "on" : "off", word, given, grip, held, opens);
    Check(word && given && grip && held && opens, what);
}

}  // namespace

int main(int argc, char** argv) {
    std::string src = "src";
    for (int i = 1; i < argc; ++i)
        if (std::strncmp(argv[i], "src=", 4) == 0)
            src = argv[i] + 4;
        else
            g_folders.push_back(argv[i]);
    if (g_folders.empty())
        g_folders.push_back("build");
    LoadGloves();
    H1(src);
    H2();
    S1(src);
    std::printf("frontholdtest: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
