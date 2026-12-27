// knifegrip: the game's own hold on the knife made firmer (the owner, 2026-12-02 ~17:30, the knife in his right hand in the headset: "have the fingers
// really grip the grip of the knife"), fitted on the game's own meshes: each finger of the game's idle hold (the second session's recording, its 185
// idle frames on the right palm) turned at its joints about the right glove's own joints and axes (handpose::BendRightJoints) to the least Cost: its
// middle and last segments' skin on the knife's surface (kTarget, a hair into it: the glove pressing; into it 25 times worse than off it), its first
// segment never deeper than the game's own, the knuckle within kKnuckleOpen to kKnuckleClose, the others within kMostOpen to kMostClose, the thumb's
// base the game's (a 5-degree grid, then 1 degree, then a quarter, round the best). Prints the gaps before and after (each finger's three segments and
// the palm, mm, negative into the knife) and the row for kniferows.h's kGrip; --rows the game's idle hand on its palm (kniferows.h kHoldHand); --detail
// where each segment meets the knife; --bmp pictures of the hand on the knife before and after from three sides.
//
// Usage (from the project folder, where the recording and the gloves' dump are; the knife's mesh made by gamesounds --mesh):
//   knifegrip [--rec build\survey\s2_knife_allrec14.bin] [--gloves build] [--knife build\knife] [--bmp knifegrip.bmp] [--rows] [--detail]
//   knifegrip --machete [--rec build\survey\Machete_idle_slash.bin] [--hand build\gamemesh\arms1p_rus_mesh] [--gloves build] [--knife build\machete]
//             [--bmp ...] [--rows] [--step mm] [--wrist] [--turns "27 numbers"]
//     the machete in the hand (Comrades): the game's own hold from the recording (kniferows.h kMacheteHold, kMacheteSlashPath, kMacheteHoldHand), then
//     the fist drawn in the hand (kMacheteFist, kMacheteFistHand) made again from it by its turns and both measured exactly (tools/fistcheck.h) on
//     Dima's two hands and the Marines' two; --wrist the cuffs, the sleeves and the forearms against it over the wrist's whole range; --turns another
//     fist tried (kMacheteFist's moved, turned, thumb and finger in their order), its rows with --rows (Machete below)
//   knifegrip --razor [--rec ...] [--knife build/razor] [...]
//     the multiplayer's knife (XP2_Knife_RazorBlade, src/razorhold.h kGrip): its own mesh and the game's hold on it, recorded on our server
// The exit code: 0 fitted (the machete's: its rows hold), 1 a file missing, 2 the machete's rows don't hold.

#include <windows.h>

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

#include "../src/razorhold.h"
#include "fistcheck.h"
#include "knifegripfit.h"

using namespace knifegrip;

namespace {

constexpr float kTarget = -0.0003f;   // m: each segment's nearest skin this far into the knife's surface (the glove's skin pressed on the handle)
constexpr float kBandIn = 0.0007f;    // ... taken as touching from kTarget - kBandIn ...
constexpr float kBandOut = 0.0003f;   // ... to kTarget + kBandOut (-1.0 to 0.0 mm): left as the game has it
constexpr float kMostClose = 60.0f, kMostOpen = -30.0f;  // degrees a joint may be turned, closing and opening
constexpr float kKnuckleClose = 15.0f, kKnuckleOpen = -10.0f;  // ... a knuckle (its first segment is inside the handle in the game's own hold)

// How far a finger's segments are from holding the knife (mm squared): its middle and last segments each touching (kTarget, the band either side
// free), into it 25 times worse than off it; its first segment never deeper into it than the game's own (game1, mm) less half a millimetre; a hair
// for each degree turned (the game's own preferred among equals).
float Cost(const Gaps& g, int f, float game1, const float bend[3]) {
    float c = 0.0f;
    for (int s = 1; s <= 2; ++s) {
        const float mm = g.seg[f][s] * 1000.0f, target = kTarget * 1000.0f;
        if (mm > target + kBandOut * 1000.0f)
            c += (mm - target) * (mm - target);
        else if (mm < target - kBandIn * 1000.0f)
            c += 25.0f * (target - mm) * (target - mm);
    }
    const float first = g.seg[f][0] * 1000.0f;
    if (first < game1 - 0.5f)
        c += 25.0f * (game1 - 0.5f - first) * (game1 - 0.5f - first);
    for (int j = 0; j < 3; ++j)
        c += 1e-4f * bend[j] * bend[j];
    return c;
}

// The finger's joints that give the least Cost: the knuckle within kKnuckle (its first segment's depth guarded), the middle and last joints within
// kMostOpen to kMostClose; on a 5-degree grid, then 1 degree round the best, then a quarter. (The thumb's base the game's own.)
float FitFinger(const std::vector<Vertex>& glove, const float (*hand)[12], const float* rel, const Knife& k, int f, float bend[kFingers][3], float game1) {
    const float lo[3] = {f == 0 ? 0.0f : kKnuckleOpen, kMostOpen, kMostOpen}, hi[3] = {f == 0 ? 0.0f : kKnuckleClose, kMostClose, kMostClose};
    float best[3] = {0.0f, 0.0f, 0.0f}, bestCost = 1e30f;
    const auto tryAt = [&](const float a[3]) {
        float b[kFingers][3] = {};
        std::memcpy(b, bend, sizeof(b));
        for (int j = 0; j < 3; ++j)
            b[f][j] = std::max(lo[j], std::min(hi[j], a[j]));
        float bent[knifehand::kBones][12];
        Bent(hand, b, bent);
        const Gaps g = Measure(glove, bent, rel, k, f);
        const float c = Cost(g, f, game1, b[f]);
        if (c < bestCost) {
            bestCost = c;
            std::memcpy(best, b[f], sizeof(best));
        }
    };
    for (const float step : {5.0f, 1.0f, 0.25f}) {
        const float centre[3] = {best[0], best[1], best[2]};
        const float reach = step == 5.0f ? 1e9f : step * 5.0f;
        for (float a0 = std::max(lo[0], centre[0] - reach); a0 <= std::min(hi[0], centre[0] + reach) + 1e-4f; a0 += step)
            for (float a1 = std::max(lo[1], centre[1] - reach); a1 <= std::min(hi[1], centre[1] + reach) + 1e-4f; a1 += step)
                for (float a2 = std::max(lo[2], centre[2] - reach); a2 <= std::min(hi[2], centre[2] + reach) + 1e-4f; a2 += step) {
                    const float a[3] = {a0, a1, a2};
                    tryAt(a);
                }
    }
    std::memcpy(bend[f], best, sizeof(best));
    return bestCost;
}

void PrintGaps(const char* what, const Gaps& g) {
    std::printf("%s (mm; negative: into the knife)\n", what);
    for (int f = 0; f < kFingers; ++f)
        std::printf("  %-7s %7.2f %7.2f %7.2f   (vertices %d %d %d)\n", kFingerName[f], g.seg[f][0] * 1000.0f, g.seg[f][1] * 1000.0f, g.seg[f][2] * 1000.0f,
                    g.vertices[f][0], g.vertices[f][1], g.vertices[f][2]);
    std::printf("  palm    %7.2f\n", g.palm * 1000.0f);
}

// Pictures: the hand (grey, each finger its own shade) and the knife (blue) on the palm's bind space, from three sides, centred on the blade's grip's
// middle (centreOnBlade, its own space), scale pixels a metre.
void Draw(meshdump::Image& img, int row, const std::vector<Vertex>& glove, const std::vector<int>& tris, const float (*hand)[12], const float* rel,
          const Knife& k, const float* centreOnBlade = knifehand::kGripMiddle, float scale = 1800.0f) {
    std::vector<float> posed(glove.size() * 3);
    for (size_t i = 0; i < glove.size(); ++i)
        Posed(glove[i], hand, &posed[i * 3]);
    std::vector<float> knife(k.pos.size());
    for (size_t i = 0; i + 2 < k.pos.size(); i += 3)
        knifehand::Transform(rel, &k.pos[i], &knife[i]);
    float centre[3];
    knifehand::Transform(rel, centreOnBlade, centre);
    const meshdump::View views[3] = {meshdump::MakeView(rel[1], rel[5], rel[9], rel[2], rel[6], rel[10]),
                                     meshdump::MakeView(rel[2], rel[6], rel[10], rel[1], rel[5], rel[9]),
                                     meshdump::MakeView(-rel[0], -rel[4], -rel[8], rel[1], rel[5], rel[9])};
    const float shade[6][3] = {{0.9f, 0.7f, 0.5f}, {0.9f, 0.5f, 0.5f}, {0.5f, 0.9f, 0.5f}, {0.9f, 0.9f, 0.4f}, {0.8f, 0.5f, 0.9f}, {0.7f, 0.7f, 0.7f}};
    const float blue[3] = {0.35f, 0.55f, 1.0f};
    for (int v = 0; v < 3; ++v) {
        const int tx = v * meshdump::kTile, ty = row * meshdump::kTile;
        for (size_t t = 0; t + 2 < tris.size(); t += 3) {
            const int f = glove[tris[t]].finger;
            meshdump::DrawTriangle(img, tx, ty, views[v], centre, scale, &posed[tris[t] * 3], &posed[tris[t + 1] * 3], &posed[tris[t + 2] * 3],
                                   shade[f >= 0 && f < 5 ? f : 5]);
        }
        for (size_t t = 0; t + 2 < k.tris.size(); t += 3)
            meshdump::DrawTriangle(img, tx, ty, views[v], centre, scale, &knife[k.tris[t] * 3], &knife[k.tris[t + 1] * 3], &knife[k.tris[t + 2] * 3],
                                   blue);
    }
}

// --machete: the machete in the hand (Comrades, his kit's slot 7: docs/research/knife.md section 9). The game's own hold on it from the recording (his
// hands' draws made into the Marines' gloves' row as skin.cpp's DrawDimaArms makes it, each frame's machete colour draw paired with its own frame's
// row), its idle mean (kniferows.h kMacheteHold's rest, kMacheteHoldHand), its slash on the palm from the slash's first frame (kMacheteSlashPath). Then
// the fist that's drawn (kMacheteFist): made again from that idle hold by the rows' own turns (fistcheck::RelFrom, HandFrom), and the game's hold and
// the fist measured as drawn on the four hands that can hold it, every part of the hand, the skin in the machete and the machete in the skin. --rows
// prints the tables as they're written; wrist: the cuffs, the sleeves and the forearms too. (The fist's turns were searched outside this tool, on the same
// meshes by the same measure, all four hands at once: 9.2. A change to them by hand is tried and measured here, turns, and the rows printed are what
// they make.)
int Machete(const std::string& rec, const fistcheck::Folders& from, const std::string& bmp, bool rows, bool wrist, float step, const std::string& turns) {
    std::vector<MachetePair> pairs;
    MacheteRead read;
    if (!LoadMachetePairs(rec.c_str(), pairs, read)) {
        std::printf("the recording %s couldn't be read, or no machete colour draw in it paired with his hands' row of its frame\n", rec.c_str());
        return 1;
    }
    const int start = SlashStart(pairs);
    if (start < 0) {
        std::printf("no slash in the recording (no frame of the machete moving more than 5 mm)\n");
        return 1;
    }
    const MachetePair& first = pairs[static_cast<size_t>(start)];
    Idle idle;
    if (!MacheteIdle(pairs, first.ms, idle)) {
        std::printf("no idle frames before the slash\n");
        return 1;
    }
    std::printf("the recording: %d records; his gloves' rows fresh %d, with a bone of the frame before %d; %d frames with the machete's colour draw, %d "
                "paired (%zu kept: rigid)\n",
                read.records, read.rowsFresh, read.rowsStale, read.macheteFrames, read.paired, pairs.size());
    float spreadMm = 0.0f, spreadDeg = 0.0f;
    for (const MachetePair& p : pairs) {
        if (p.ms >= first.ms - kIdleMarginMs)
            continue;
        float mm = 0.0f, deg = 0.0f;
        knifehand::Apart(p.rel, idle.rel, &mm, &deg);
        spreadMm = std::max(spreadMm, mm * 1000.0f), spreadDeg = std::max(spreadDeg, deg);
    }
    float knifeMm = 0.0f, knifeDeg = 0.0f, handMm = 0.0f, handDeg = 0.0f;
    knifehand::Apart(idle.rel, kniferows::kHold.rel, &knifeMm, &knifeDeg);
    for (int b = 0; b < knifehand::kBones; ++b) {
        if (b == knifehand::kWrist - knifehand::kFirst || b == 44 - knifehand::kFirst)
            continue;  // (the wrist and the cuff: the arm's, not the hand on the handle)
        float mm = 0.0f, deg = 0.0f;
        knifehand::Apart(idle.hand[b], kniferows::kHoldHand[b], &mm, &deg);
        handMm = std::max(handMm, mm * 1000.0f), handDeg = std::max(handDeg, deg);
    }
    std::printf("the idle hold: %d frames (before %d ms, the slash's first move at %d ms, frame %u); on the palm within %.3f mm and %.4f degrees of their "
                "mean; that mean %.3f mm and %.3f degrees from the knife's kHold, the fingers' bones within %.3f mm and %.3f degrees of the knife's "
                "kHoldHand\n",
                idle.frames, first.ms - kIdleMarginMs, first.ms, first.frame, spreadMm, spreadDeg, knifeMm * 1000.0f, knifeDeg, handMm, handDeg);
    float inverse[12], palmOn[3], tipIn[3];
    knifehand::Invert(idle.rel, inverse);
    knifehand::Transform(inverse, knifehand::kRightPalm, palmOn);
    knifehand::Transform(idle.rel, kniferows::kMacheteTip, tipIn);
    // The slash: every pair from its first frame, by the frame's number (k = frame - the first's); the farthest on the palm.
    float slashMm = 0.0f, slashDeg = 0.0f;
    int last = 0;
    std::vector<kniferows::PathPoint> path;
    std::vector<int> have;
    std::vector<float> origin;  // (each frame's machete origin from its rest, mm: kMacheteHold's slashMm, as the knife's)
    for (size_t i = static_cast<size_t>(start); i < pairs.size(); ++i) {
        const MachetePair& p = pairs[i];
        const int k = static_cast<int>(p.frame - first.frame);
        if (k < 0 || k > 2000)
            break;
        float mm = 0.0f, deg = 0.0f, grip = 0.0f, tip = 0.0f;
        knifehand::Apart(p.rel, idle.rel, &mm, &deg);
        MacheteApart(p.rel, idle.rel, &grip, &tip, &deg);
        if (static_cast<int>(path.size()) <= k)
            path.resize(static_cast<size_t>(k) + 1, kniferows::PathPoint{-1.0f, -1.0f, -1.0f}), have.resize(static_cast<size_t>(k) + 1, 0),
                origin.resize(static_cast<size_t>(k) + 1, 0.0f);
        path[static_cast<size_t>(k)] = {grip, tip, deg};
        have[static_cast<size_t>(k)] = 1;
        origin[static_cast<size_t>(k)] = mm * 1000.0f;
        slashMm = std::max(slashMm, mm * 1000.0f), slashDeg = std::max(slashDeg, deg);
        last = k;
    }
    std::printf("kniferows.h kMacheteHold's numbers: rel {");
    for (int e = 0; e < 12; ++e)
        std::printf("%.4ff%s", idle.rel[e], e < 11 ? ", " : "}");
    std::printf(", palmOnKnife {%.4ff, %.4ff, %.4ff}, tipInHand {%.4ff, %.4ff, %.4ff}, slash %.1f mm %.1f degrees (frames %d to %d from the first move)\n",
                palmOn[0], palmOn[1], palmOn[2], tipIn[0], tipIn[1], tipIn[2], slashMm, slashDeg, 0, last);
    std::printf("the slash on the palm from its first move (frame %u, %d ms): k gripMm tipMm degrees (- not paired)\n", first.frame, first.ms);
    for (size_t k = 0; k < path.size(); ++k)
        if (have[k])
            std::printf("  %3zu %7.1f %7.1f %6.2f\n", k, path[k].gripMm, path[k].tipMm, path[k].deg);
        else
            std::printf("  %3zu -\n", k);
    // The first slash alone (kMacheteSlashPath, kMacheteHold's slashMm and slashDeg): from its first move till the machete is back at its rest (its grip
    // within 0.2 mm and its turn under 0.05 degrees once the strike, over 10 degrees, is past), every frame of it paired.
    size_t end = 0;
    bool struck = false, whole = true;
    for (size_t k = 0; k < path.size() && !end; ++k) {
        whole = whole && have[k];
        struck = struck || (have[k] && path[k].deg > 10.0f);
        if (struck && have[k] && path[k].gripMm < 0.2f && path[k].deg < 0.05f)
            end = k;
    }
    float firstMm = 0.0f, firstDeg = 0.0f;
    for (size_t k = 0; k <= end && end; ++k)
        firstMm = std::max(firstMm, origin[k]), firstDeg = std::max(firstDeg, path[k].deg);
    if (end)
        std::printf("the first slash: frames 0 to %zu (%zu frames; back at its rest by the last), %s; its farthest %.1f mm and %.2f degrees "
                    "(kMacheteHold's slashMm and slashDeg)\n",
                    end, end + 1, whole ? "every frame paired" : "SOME FRAMES NOT PAIRED", firstMm, firstDeg);
    else
        std::printf("the first slash: never back at its rest in the recording\n");
    if (rows) {
        std::printf("kniferows.h kMacheteHoldHand (the recording's %d idle frames' mean, each bone made rigid again):\n", idle.frames);
        for (int b = 0; b < knifehand::kBones; ++b) {
            std::printf("    {");
            for (int e = 0; e < 12; ++e)
                std::printf("%.6ff%s", idle.hand[b][e], e < 11 ? ", " : "");
            std::printf("},  // %d\n", knifehand::kFirst + b);
        }
    }
    // The fist, made again from the game's hold by its turns.
    kniferows::Fist fist = kniferows::kMacheteFist;
    if (!turns.empty()) {
        std::istringstream in(turns);
        std::vector<float> n;
        for (float x; in >> x;)
            n.push_back(x);
        if (n.size() != 27) {
            std::printf("--turns: %zu numbers, not 27 (the hand moved 3 and turned 3, the thumb 5, the index to the little finger 4 each)\n", n.size());
            return 1;
        }
        std::memcpy(fist.moved, &n[0], 12), std::memcpy(fist.turned, &n[3], 12), std::memcpy(fist.thumb, &n[6], 20), std::memcpy(fist.finger, &n[11], 64);
    }
    float rel[12], hand[knifehand::kBones][12], restMm = 0.0f, restDeg = 0.0f;
    fistcheck::RelFrom(kniferows::kMacheteHold.rel, fist, rel);
    fistcheck::HandFrom(kniferows::kMacheteHoldHand, fist, hand);
    knifehand::Apart(rel, fist.rel, &restMm, &restDeg);
    const float handMmOff = fistcheck::TablesApart(hand, kniferows::kMacheteFistHand);
    std::printf("the fist (%s) made from the game's own hold by its turns: its rest %.4f mm and %.4f degrees from kniferows.h kMacheteFist's, its hand within %.4f "
                "mm of kMacheteFistHand\n",
                turns.empty() ? "kniferows.h kMacheteFist's own" : "--turns", restMm * 1000.0f, restDeg, handMmOff);
    knifehand::Invert(rel, inverse);
    knifehand::Transform(inverse, knifehand::kRightPalm, palmOn);
    knifehand::Transform(rel, kniferows::kMacheteTip, tipIn);
    if (rows) {
        std::printf("kniferows.h kMacheteFist's rel {");
        for (int e = 0; e < 12; ++e)
            std::printf("%.6ff%s", rel[e], e < 11 ? ", " : "}");
        std::printf(", palmOnMachete {%.4ff, %.4ff, %.4ff}, tipInHand {%.4ff, %.4ff, %.4ff}\nkniferows.h kMacheteFistHand:\n", palmOn[0], palmOn[1], palmOn[2],
                    tipIn[0], tipIn[1], tipIn[2]);
        for (int b = 0; b < knifehand::kBones; ++b) {
            std::printf("    {");
            for (int e = 0; e < 12; ++e)
                std::printf("%.6ff%s", hand[b][e], e < 11 ? ", " : "");
            std::printf("},  // %d\n", knifehand::kFirst + b);
        }
    }
    {
        const float* game = kniferows::kMacheteHold.rel;
        float grip[2][3], tip[2][3], mm = 0.0f, deg = 0.0f;
        knifehand::Apart(rel, game, &mm, &deg);
        for (int k = 0; k < 2; ++k)
            knifehand::Transform(k ? rel : game, kniferows::kMacheteGripMiddle, grip[k]), knifehand::Transform(k ? rel : game, kniferows::kMacheteTip, tip[k]);
        const auto apart = [](const float* a, const float* b) {
            return 1000.0f * std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
        };
        float line[2][3] = {{game[1], game[5], game[9]}, {rel[1], rel[5], rel[9]}};
        meshdump::Normalize(line[0]), meshdump::Normalize(line[1]);
        std::printf("against the game's own hold: the blade's line %.1f degrees from the game's, turned %.1f in all; the hand moved %.1f mm along the handle, "
                    "%.1f and %.1f across it; in the hand the grip's middle %.1f mm from the game's, the tip %.1f\n",
                    std::acos(std::min(1.0f, meshdump::Dot(line[0], line[1]))) / armik::kDeg, deg, fist.moved[1],
                    fist.moved[0], fist.moved[2], apart(grip[0], grip[1]), apart(tip[0], tip[1]));
    }
    // Both measured on the four hands, as drawn.
    fistcheck::Machete machete;
    if (!fistcheck::LoadMachete(from.machete, machete)) {
        std::printf("the machete's dump %s\\mesh_3990_0_* couldn't be read (gamesounds --mesh weapons/machete/machete_1p_mesh --out %s)\n", from.machete.c_str(),
                    from.machete.c_str());
        return 1;
    }
    bool holds = !turns.empty() || (kniferows::MacheteFistHolds() && restMm < 1e-5f && handMmOff < 0.01f);
    float deepest[fistcheck::kHands], on[fistcheck::kHands][6];
    std::vector<fistcheck::Hand> hands(fistcheck::kHands);
    for (int h = 0; h < fistcheck::kHands; ++h) {
        if (!fistcheck::LoadHand(from, h, hands[static_cast<size_t>(h)])) {
            std::printf("%s couldn't be read: Dima's from %s\\mesh_9684_6759_* and mesh_4890_16443_* (gamesounds --mesh "
                        "characters/arms/arms1p_ru/arms1p_rus_mesh), the Marines' from %s\\mesh_13755_15051_*\n",
                        fistcheck::kHandName[h], from.dima.c_str(), from.gloves.c_str());
            return 1;
        }
        const fistcheck::Hand& one = hands[static_cast<size_t>(h)];
        fistcheck::Say("the game's own hold", one, fistcheck::Measure(one, kniferows::kMacheteHoldHand, kniferows::kMacheteHold.rel, machete, step));
        const fistcheck::Measured m = fistcheck::Measure(one, hand, rel, machete, step);
        fistcheck::Say("THE FIST", one, m);
        deepest[h] = m.Deepest() * 1000.0f;
        fistcheck::OnIt(m, on[h]);
        holds = holds && deepest[h] <= kniferows::kFistGive;
        for (const float x : on[h])
            holds = holds && std::fabs(x) <= kniferows::kFistGive;
    }
    for (int left = 0; left < 2; ++left) {
        float most[2] = {};
        int pair[2][2] = {};
        if (fistcheck::FingersInto(from, left == 1, hand, &most[0], pair[0]) && fistcheck::FingersInto(from, left == 1, kniferows::kMacheteHoldHand, &most[1], pair[1])) {
            std::printf("%s's fingers into each other beyond the glove as made: %.2f mm at most (the %s in the %s; the game's own hand %.2f, the %s in the %s)\n",
                        left ? "the Marines' left" : "the Marines' right", most[0], magbase::FingerName(pair[0][0]), magbase::FingerName(pair[0][1]), most[1],
                        magbase::FingerName(pair[1][0]), magbase::FingerName(pair[1][1]));
            holds = holds && most[0] <= magbase::kIntoMost;
        }
    }
    std::printf("kniferows.h kMacheteFist's deepest {%.2ff, %.2ff, %.2ff, %.2ff}, on {", deepest[0], deepest[1], deepest[2], deepest[3]);
    for (int h = 0; h < fistcheck::kHands; ++h)
        std::printf("{%.2ff, %.2ff, %.2ff, %.2ff, %.2ff, %.2ff}%s", on[h][0], on[h][1], on[h][2], on[h][3], on[h][4], on[h][5], h + 1 < fistcheck::kHands ? ", " : "}\n");
    if (wrist) {
        // What's behind the hand, over the arm solver's whole range of the wrist and the forearm's twist.
        const std::vector<fistcheck::Wrist> wrists = fistcheck::Wrists(15.0f, 30.0f), straight = {{0.0f, 0.0f, 0.0f}};
        for (int a = 0; a < fistcheck::kArms; ++a) {
            fistcheck::Arm arm;
            if (!fistcheck::LoadArm(from, a, arm)) {
                std::printf("%s: its dump couldn't be read\n", fistcheck::kArmName[a]);
                continue;
            }
            const fistcheck::Behind at0 = fistcheck::Against(arm, rel, machete, straight), b = fistcheck::Against(arm, rel, machete, wrists),
                                    game = fistcheck::Against(arm, kniferows::kMacheteHold.rel, machete, wrists);
            std::printf("%s over %zu wrists: the nearest %.1f mm off the machete (its %s; flexion %.0f, deviation %.0f, twist %.0f degrees), in it at %d of them; "
                        "%.1f mm with the wrist straight (the game's own hold: %.1f mm at the nearest, in it at %d)\n",
                        arm.name, wrists.size(), b.off * 1000.0f, fistcheck::kPieceName[b.piece], b.at.flexion, b.at.deviation, b.at.twist, b.in, at0.off * 1000.0f,
                        game.off * 1000.0f, game.in);
            holds = holds && b.in == 0;
        }
    }
    if (!bmp.empty()) {
        std::vector<Vertex> right;
        std::vector<int> tris;
        Knife blade;
        if (LoadDimaRightHand(from.dima, right, tris) && LoadKnife(from.machete, blade, kniferows::kMachete)) {
            meshdump::Image img(3 * meshdump::kTile, 2 * meshdump::kTile);
            Draw(img, 0, right, tris, kniferows::kMacheteHoldHand, kniferows::kMacheteHold.rel, blade, kniferows::kMacheteGripMiddle, 1500.0f);
            Draw(img, 1, right, tris, hand, rel, blade, kniferows::kMacheteGripMiddle, 1500.0f);
            img.Save(bmp.c_str());
            std::printf("pictures: %s (Dima's right hand; top: the game's own hold; below: the fist; three sides: along the blade's back, across its flat, from its "
                        "edge)\n",
                        bmp.c_str());
        }
    }
    std::printf("%s\n", !holds          ? "THE FIST DOESN'T HOLD"
                        : turns.empty() ? "the fist holds: nothing deeper than the glove's give, the palm, the thumb and every finger on it, its rows its turns' own"
                                        : "this fist holds: nothing deeper than the glove's give, the palm, the thumb and every finger on it");
    return holds ? 0 : 2;
}

}  // namespace

int main(int argc, char** argv) {
    std::string rec = "build\\survey\\s2_knife_allrec14.bin", gloves = "build", knifeDir = "build\\knife", bmp, hand = "build\\gamemesh\\arms1p_rus_mesh", turns;
    bool detail = false, rows = false, machete = false, razor = false, wrist = false, recGiven = false, knifeGiven = false;
    float step = fistcheck::kStep;
    for (int i = 1; i < argc; ++i) {
        detail = detail || !std::strcmp(argv[i], "--detail");
        rows = rows || !std::strcmp(argv[i], "--rows");
        machete = machete || !std::strcmp(argv[i], "--machete");
        razor = razor || !std::strcmp(argv[i], "--razor");
        wrist = wrist || !std::strcmp(argv[i], "--wrist");
    }
    for (int i = 1; i + 1 < argc; i += 2) {
        if (!std::strcmp(argv[i], "--detail") || !std::strcmp(argv[i], "--rows") || !std::strcmp(argv[i], "--machete") || !std::strcmp(argv[i], "--wrist") || !std::strcmp(argv[i], "--razor")) {
            --i;
            continue;
        }
        if (!std::strcmp(argv[i], "--rec"))
            rec = argv[i + 1], recGiven = true;
        else if (!std::strcmp(argv[i], "--gloves"))
            gloves = argv[i + 1];
        else if (!std::strcmp(argv[i], "--knife"))
            knifeDir = argv[i + 1], knifeGiven = true;
        else if (!std::strcmp(argv[i], "--bmp"))
            bmp = argv[i + 1];
        else if (!std::strcmp(argv[i], "--hand"))
            hand = argv[i + 1];
        else if (!std::strcmp(argv[i], "--step"))
            step = std::max(0.1f, static_cast<float>(std::atof(argv[i + 1]))) * 0.001f;
        else if (!std::strcmp(argv[i], "--turns"))
            turns = argv[i + 1];
    }
    if (machete)
        return Machete(recGiven ? rec : std::string("build\\survey\\Machete_idle_slash.bin"), {gloves, hand, knifeGiven ? knifeDir : std::string("build\\machete")}, bmp,
                       rows, wrist, step, turns);
    if (razor && !recGiven)
        rec = "build/survey/Razor_idle.bin";
    if (razor && !knifeGiven)
        knifeDir = "build/razor";
    const kniferows::Mesh& mesh = razor ? razorhold::kMesh : kniferows::kKnife;
    Idle idle;
    std::vector<Vertex> glove;
    std::vector<int> tris;
    Knife knife;
    if (!(razor ? LoadIdle(rec.c_str(), idle, mesh.colourCount, mesh.colourStart, 1 << 30) : LoadIdle(rec.c_str(), idle))) {
        std::printf("the recording %s couldn't be read\n", rec.c_str());
        return 1;
    }
    if (!LoadRightGlove(gloves, glove, tris)) {
        std::printf("the gloves' dump %s\\mesh_13755_15051_* couldn't be read\n", gloves.c_str());
        return 1;
    }
    if (!LoadKnife(knifeDir, knife, mesh)) {
        std::printf("the knife's dump %s\\mesh_4380_0_* couldn't be read (gamesounds --mesh weapons/knife/knife_1p_mesh --out %s)\n", knifeDir.c_str(),
                    knifeDir.c_str());
        return 1;
    }
    float mm = 0.0f, deg = 0.0f;
    knifehand::Apart(idle.rel, kniferows::kHold.rel, &mm, &deg);
    if (rows) {
        // kniferows.h kHoldHand: the game's idle right hand on its palm, each of bones 23-44 (the palm's own the identity), as the table is written.
        std::printf("kniferows.h kHoldHand (the recording's %d idle frames' mean, each bone made rigid again):\n", idle.frames);
        for (int b = 0; b < knifehand::kBones; ++b) {
            std::printf("    {");
            for (int e = 0; e < 12; ++e)
                std::printf("%.6ff%s", idle.hand[b][e], e < 11 ? ", " : "");
            std::printf("},  // %d\n", knifehand::kFirst + b);
        }
    }
    const float inside[3] = {0.0f, 0.02f, 0.0f}, outside[3] = {0.0f, 0.02f, 0.05f};
    std::printf("the idle hold: %d frames; its rest %.3f mm and %.4f degrees from kHold's; the right glove %zu vertices, %zu triangles; the knife %zu "
                "triangles; the knife's grip's middle %.1f mm, a point 5 cm off it %.1f mm\n",
                idle.frames, mm * 1000.0f, deg, glove.size(), tris.size() / 3, knife.tris.size() / 3, Signed(knife, inside) * 1000.0f,
                Signed(knife, outside) * 1000.0f);
    const Gaps before = Measure(glove, idle.hand, idle.rel, knife);
    PrintGaps("the game's own idle hold", before);
    if (detail) {
        // Each segment's vertices into the knife: how many, how deep, and where on the knife (its own space, mm): the deepest, and the share past 1 mm.
        float inverse[12];
        knifehand::Invert(idle.rel, inverse);
        for (int f = 0; f < kFingers; ++f)
            for (int d = 0; d <= 3; ++d) {
                int n = 0, in1 = 0;
                float deepest = 1e9f, at[3] = {};
                for (const Vertex& v : glove) {
                    if (v.finger != f || v.depth != d)
                        continue;
                    float posed[3], on[3];
                    Posed(v, idle.hand, posed);
                    knifehand::Transform(inverse, posed, on);
                    const float s = Signed(knife, on);
                    ++n;
                    in1 += s < -0.001f;
                    if (s < deepest)
                        deepest = s, std::memcpy(at, on, sizeof(at));
                }
                if (n)
                    std::printf("  %s depth %d: %d vertices, %d more than 1 mm in; the deepest %.1f mm at (%.1f %.1f %.1f) mm on the knife\n",
                                kFingerName[f], d, n, in1, deepest * 1000.0f, at[0] * 1000.0f, at[1] * 1000.0f, at[2] * 1000.0f);
            }
    }
    float bend[kFingers][3] = {};
    bool all = true;
    // (In the game's own hold the handle runs through the base of the fingers: the palm 10 mm into it and every finger's first segment 7-10 mm, near
    // the handle's axis, inside the fist where no eye sees it; no turn of a finger's own joints takes a segment out of a handle its joint is inside.
    // What shows is the rest of each finger off the handle, 2-12 mm, and the thumb's tip 5 cm off it: each finger's middle and last segments are
    // brought onto the handle, the knuckle turned a little at most (its first segment never deeper than the game's own), the thumb's base the game's.)
    for (int f = 0; f < kFingers; ++f) {
        const float cost = FitFinger(glove, idle.hand, idle.rel, knife, f, bend, before.seg[f][0] * 1000.0f);
        float b[kFingers][3] = {};
        std::memcpy(b, bend, sizeof(b));
        float bent[knifehand::kBones][12];
        Bent(idle.hand, b, bent);
        const Gaps g = Measure(glove, bent, idle.rel, knife, f);
        const bool touching = g.seg[f][1] <= kTarget + 0.0015f && g.seg[f][2] <= kTarget + 0.0015f && g.seg[f][1] >= kTarget - 0.0015f &&
                              g.seg[f][2] >= kTarget - 0.0015f;
        std::printf("  %s: %.2f %.2f %.2f degrees, its cost %.3f mm2: %s\n", kFingerName[f], bend[f][0], bend[f][1], bend[f][2], cost,
                    touching ? "its middle and last segments on the handle (within 1.5 mm)" : "NOT all on the handle within 1.5 mm");
        all = all && touching;
    }
    float bent[knifehand::kBones][12];
    Bent(idle.hand, bend, bent);
    const Gaps after = Measure(glove, bent, idle.rel, knife);
    PrintGaps("made firmer", after);
    std::printf("kniferows.h kGrip's bends (degrees towards the palm at each finger's three joints, the thumb first):\n    {");
    for (int f = 0; f < kFingers; ++f)
        std::printf("{%.2ff, %.2ff, %.2ff}%s", bend[f][0], bend[f][1], bend[f][2], f + 1 < kFingers ? ", " : "}\n");
    std::printf("    gaps before {");
    for (int f = 0; f < kFingers; ++f)
        std::printf("{%.1ff, %.1ff, %.1ff}%s", before.seg[f][0] * 1000.0f, before.seg[f][1] * 1000.0f, before.seg[f][2] * 1000.0f, f + 1 < kFingers ? ", " : "}\n");
    std::printf("    gaps after {");
    for (int f = 0; f < kFingers; ++f)
        std::printf("{%.1ff, %.1ff, %.1ff}%s", after.seg[f][0] * 1000.0f, after.seg[f][1] * 1000.0f, after.seg[f][2] * 1000.0f, f + 1 < kFingers ? ", " : "}\n");
    if (!bmp.empty()) {
        meshdump::Image img(3 * meshdump::kTile, 2 * meshdump::kTile);
        Draw(img, 0, glove, tris, idle.hand, idle.rel, knife);
        Draw(img, 1, glove, tris, bent, idle.rel, knife);
        img.Save(bmp.c_str());
        std::printf("pictures: %s (top: the game's own hold; below: made firmer; three sides)\n", bmp.c_str());
    }
    std::printf("%s\n", all ? "every joint reached" : "some joints didn't reach");
    return 0;
}
