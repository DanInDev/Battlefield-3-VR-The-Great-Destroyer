// The LSAT, offline: skin.cpp's rows for it (src/lsatrows.h) against its live dump and the game's own empty reload (build\lsatlive: mesh_23280_0_* from
// "dumpown" with it in hand on our server, 2026-12-23; lsat_empty.bin from "allrec"). As tools/m60test.cpp does for the M60E4, but its belt is five bones of its
// body (HeldMagBones::beltBody). The dump's and the recording's checks SKIP without them (never committed); the rest run everywhere.
//   1  its rows: the belt's pieces joined, laid and hanging; the grab, the box's faces, the knob, the cover's hinge; its aim along its own sights
//   2  skin.cpp: its kHeldKinds row together mode only (kOptInLsat 49), its bones, its spread row
//   3  (the dump) the box, the muzzle, the knob
//   4  (the recording) the cover about the hinge, the box's seat, the belt laid and hanging
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/lsatrows.h"
#include "../src/togetherpolicy.h"
#include "meshdump.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(bool ok, const char* fmt, ...) {
    ++g_checks;
    g_failed += ok ? 0 : 1;
    std::printf("  %s  ", ok ? "PASS" : "FAIL");
    va_list a;
    va_start(a, fmt);
    std::vprintf(fmt, a);
    va_end(a);
    std::printf("\n");
}
void Skip(const char* why) {
    ++g_skipped;
    std::printf("  SKIP  %s\n", why);
}
bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
std::string ReadAll(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

// The recording's records of the body and the belt: each its time and its palette (allrec's: 8 ints, then the bones, 12 floats each).
struct Record {
    int ms;
    std::vector<float> bones;
};
bool LoadRecording(const char* path, std::vector<Record>& body) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") || !f)
        return false;
    int head[8];
    std::vector<float> b;
    while (fread(head, 4, 8, f) == 8) {
        const int n = head[7];
        if (n <= 0 || n > 256)
            break;
        b.resize(static_cast<size_t>(n) * 12);
        if (fread(b.data(), 48, n, f) != static_cast<size_t>(n))
            break;
        if (head[0] == static_cast<int>(lsatrows::kBody) && head[3] == static_cast<int>(lsatrows::kBodyStart) && n > lsatrows::kFrameBone)
            body.push_back({head[6], b});
    }
    fclose(f);
    return !body.empty();
}
// A point p in bone k's own space, on the frame of palette fr (rows: a bone's 3x4, row-major).
void PointOnFrame(const float* fr, const float* m, const float* p, float* at) {
    const float w[3] = {m[0] * p[0] + m[1] * p[1] + m[2] * p[2] + m[3], m[4] * p[0] + m[5] * p[1] + m[6] * p[2] + m[7],
                        m[8] * p[0] + m[9] * p[1] + m[10] * p[2] + m[11]};
    const float d[3] = {w[0] - fr[3], w[1] - fr[7], w[2] - fr[11]};
    for (int r = 0; r < 3; ++r)
        at[r] = fr[0 + r] * d[0] + fr[4 + r] * d[1] + fr[8 + r] * d[2];
}
// Bone m on the frame fr: its 3x4.
void BoneOnFrame(const float* fr, const float* m, float* out) {
    for (int c = 0; c < 4; ++c) {
        const float col[3] = {m[c], m[4 + c], m[8 + c]};
        const float d[3] = {col[0] - (c == 3 ? fr[3] : 0.0f), col[1] - (c == 3 ? fr[7] : 0.0f), col[2] - (c == 3 ? fr[11] : 0.0f)};
        for (int r = 0; r < 3; ++r)
            out[r * 4 + c] = fr[0 + r] * d[0] + fr[4 + r] * d[1] + fr[8 + r] * d[2];
    }
}
const Record* At(const std::vector<Record>& rs, int ms) {
    const Record* best = nullptr;
    for (const Record& r : rs)
        if (!best || std::abs(r.ms - ms) < std::abs(best->ms - ms))
            best = &r;
    return best;
}
}  // namespace

int main() {
    using namespace lsatrows;
    const float boxLo[3] = {kBoxAt[0] + kBoxMin[0], kBoxAt[1] + kBoxMin[1], kBoxAt[2] + kBoxMin[2]};  // (the box on the frame: its bone's rest plus its own)
    const float boxHi[3] = {kBoxAt[0] + kBoxMax[0], kBoxAt[1] + kBoxMax[1], kBoxAt[2] + kBoxMax[2]};

    std::printf("1 its rows\n");
    const handmag::BeltGun& b = kBelt;
    Check(b.pieceCount == 5 && b.reversed && handmag::BeltOrder(b, 0) == 4 && handmag::BeltOrder(b, 4) == 0 && !b.carries,
          "its belt in five pieces numbered from the box (reversed), nothing riding its cover");
    float apart = 0.0f;
    for (int t = 0; t < 2; ++t)
        for (int i = 0; i + 1 < 5; ++i) {
            const float(*at)[12] = t ? b.hanging : b.laid;
            float a[3], c[3];
            const float endA[3] = {b.pieces[i][0], b.pieces[i][1], b.pieceZ}, startC[3] = {b.pieces[i + 1][2], b.pieces[i + 1][3], b.pieceZ};
            const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            PointOnFrame(id, at[i], endA, a);
            PointOnFrame(id, at[i + 1], startC, c);
            apart = std::fmax(apart, std::sqrt((a[0] - c[0]) * (a[0] - c[0]) + (a[1] - c[1]) * (a[1] - c[1])));
        }
    Check(apart < 0.0005f, "each piece's feed end on the next one's box end, laid and hanging (%.2f mm apart at most)", apart * 1000);
    bool grabIn = true, topOn = true;
    for (int c = 0; c < 3; ++c) {
        grabIn = grabIn && kMag.grab[c] > boxLo[c] && kMag.grab[c] < boxHi[c] + (c == 0 ? 0.05f : 0.0f);  // (the fitted hand's middle: past its outer end, as the PKP's)
        topOn = topOn && kMag.top[c] >= boxLo[c] - 0.001f && kMag.top[c] <= boxHi[c] + 0.001f;
    }
    Check(grabIn && topOn && kMag.grabTo > boxLo[0] && kMag.grabTo < kMag.grab[0] && Near(kMag.top[1], boxHi[1], 0.001f) && Near(kMag.hook[2], boxHi[2], 0.001f) &&
              Near(kMag.paddle[2], boxLo[2], 0.001f),
          "its grab the fitted hand's middle at the box's outer end (x %.4f, the box %.3f to %.3f), to its middle (%.3f), its top on the box's top, the hook at its front, the paddle at its back",
          kMag.grab[0], boxLo[0], boxHi[0], kMag.grabTo);
    Check(kMag.lever[0] < -0.07f && kMag.leverTravel == kHandleTravel && kMag.leverHold == magposes::kLsatLeverOverHold && kMag.leverUnderHold == magposes::kLsatLeverUnderHold,
          "its handle's knob out of the right side (x %.4f), the game's own 9.9 cm, held from over or under", kMag.lever[0]);
    Check(b.lidHinge[1] > 0.42f && b.lidOpen > 1.75f && b.lidOpen < 1.83f && b.lidHold == magposes::kLsatLidHold && b.lidGrab[2] < b.lidHinge[1] - 0.03f,
          "its cover hinged at its front (y %.4f, z %.3f), open %.1f degrees, its hand 3 cm and more behind the hinge", b.lidHinge[0], b.lidHinge[1], b.lidOpen * 180.0f / 3.14159265f);
    const float fall = std::atan2(kRearSight[1] - kFrontSight[1], kFrontSight[2] - kRearSight[2]) * 180.0f / 3.14159265f;
    Check(Near(fall, kUp, 0.01f) && Near(kSights[1], kFrontSight[1] - std::tan(kUp * 3.14159265f / 180.0f) * (kMuzzle[2] - kFrontSight[2]), 0.0002f),
          "its aim along its own two sights: %.2f degrees below z, y %.4f at the muzzle", fall, kSights[1]);
    Check(kMag.hold == magposes::kLsatHold && kMag.fingers == magposes::kLsatFingers && kMag.belt == &kBelt && kMag.way == &kWay && kMag.wide && kMag.noKnock && !kMag.button,
          "by hand: its own fitted box hold, its belt, its box's way, taken anywhere along it, no button, never knocked out");

    std::printf("2 skin.cpp\n");
    const std::string skin = ReadAll("src/skin.cpp");
    Check(skin.find("&kLsatBones, lsatrows::kDepth, lsatrows::kSpreadRow, lsatrows::kShape, lsatrows::kBodyStart, lsatrows::kDepthFrame, lsatrows::kDepthStart, 0.0f, false, false, kOptInLsat}") !=
                  std::string::npos &&
              skin.find("constexpr HeldMagBones kLsatBones{.gun = &lsatrows::kMag, .colour = lsatrows::kBoxBone") != std::string::npos &&
              skin.find(".beltDepthFirst = lsatrows::kBeltFirst, .beltBody = lsatrows::kBeltFirst}") != std::string::npos,
          "its kHeldKinds row and its box's, cover's and belt's bones, the belt in its body");
    Check(togetherpolicy::ServerTriedRow(49) && skin.find("kOptInLsat = kOptInSpas + 1") != std::string::npos, "together mode only: its opt-in (49) tried on our server, no campaign word");
    Check(skin.find("spasrows::kSpreadRow + 1 == lsatrows::kSpreadRow && kGuns[lsatrows::kSpreadRow].speed == lsatrows::kSpeed") != std::string::npos,
          "its spread row after the SPAS-12's, at its 620 m/s");

    std::printf("3 the dump\n");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw("build\\lsatlive", static_cast<int>(kBody), kFrameBone, {}, m, -1, 0, static_cast<int>(kBodyStart))) {
        Skip("its dump (build\\lsatlive\\mesh_23280_0_*) isn't here");
    } else {
        float worst = 0.0f, front = -1.0f, knobX = 1.0f;
        for (size_t i = 0; i < m.pos.size(); i += 3) {
            const float* p = &m.pos[i];
            const int part = m.part[i / 3];
            if (part == kFrameBone)
                front = std::fmax(front, p[2]);
            else if (part == kBoxBone)
                for (int c = 0; c < 3; ++c)
                    worst = std::fmax(worst, std::fmax(boxLo[c] - p[c], p[c] - boxHi[c]));
            else if (part == kHandleBone)
                knobX = std::fmin(knobX, p[0]);
        }
        Check(worst <= 0.0015f, "its box's vertices inside the row's box (worst %.2f mm out)", worst * 1000);
        Check(Near(front, kMuzzle[2], 0.001f), "the muzzle at the frame's front (%.4f)", front);
        Check(kMag.lever[0] > knobX && kMag.lever[0] < knobX + 0.015f, "the knob within the handle's outermost 1.5 cm (its end x %.4f)", knobX);
    }

    std::printf("4 the recording\n");
    std::vector<Record> body;
    if (!LoadRecording("build\\lsatlive\\lsat_empty.bin", body)) {
        Skip("its recording (build\\lsatlive\\lsat_empty.bin) isn't here");
    } else {
        // The cover: the row's hinge line stays put on the frame while it turns (a point on it, in the cover's own space at rest, carried by the cover).
        const Record* rest = At(body, 500);
        const float* fr0 = &rest->bones[kFrameBone * 12];
        float coverRest[12];
        BoneOnFrame(fr0, &rest->bones[kCoverBone * 12], coverRest);
        // (the hinge's point in the cover's own space: the cover at rest is unturned on the frame)
        const float hingeOwn[3] = {0.0f - coverRest[3], b.lidHinge[0] - coverRest[7], b.lidHinge[1] - coverRest[11]};
        float drift = 0.0f, openMid = 0.0f;
        for (const Record& r : body) {
            if (r.ms < 4600 || r.ms > 7900)
                continue;
            float at[3];
            PointOnFrame(&r.bones[kFrameBone * 12], &r.bones[kCoverBone * 12], hingeOwn, at);
            drift = std::fmax(drift, std::sqrt(at[0] * at[0] + (at[1] - b.lidHinge[0]) * (at[1] - b.lidHinge[0]) + (at[2] - b.lidHinge[1]) * (at[2] - b.lidHinge[1])));
        }
        const Record* open = At(body, 6500);
        float coverOpen[12];
        BoneOnFrame(&open->bones[kFrameBone * 12], &open->bones[kCoverBone * 12], coverOpen);
        openMid = std::atan2(coverOpen[9], coverOpen[5]) * 180.0f / 3.14159265f;  // (its y axis turned about x: up toward -z, back)
        Check(drift < 0.002f, "the cover turns about the row's hinge (the line's point off it %.2f mm at most, 4.6 to 7.9 s)", drift * 1000);
        Check(Near(std::fabs(openMid), b.lidOpen * 180.0f / 3.14159265f, 1.0f), "open %.1f degrees at 6.5 s (the row's %.1f)", std::fabs(openMid),
              b.lidOpen * 180.0f / 3.14159265f);
        float boxAt[12];
        BoneOnFrame(fr0, &rest->bones[kBoxBone * 12], boxAt);
        Check(Near(boxAt[3], kBoxAt[0], 0.0005f) && Near(boxAt[7], kBoxAt[1], 0.0005f) && Near(boxAt[11], kBoxAt[2], 0.0005f), "the box seated where the row's box has it");
        float worstLaid = 0.0f, worstHang = 0.0f;
        for (int pass = 0; pass < 2; ++pass) {
            const int ms = pass ? 6593 : 8980;
            const Record* rf = At(body, ms);
            for (int i = 0; i < 5; ++i) {
                float on[12];
                BoneOnFrame(&rf->bones[kFrameBone * 12], &rf->bones[(kBeltFirst + i) * 12], on);
                const float* t = pass ? b.hanging[i] : b.laid[i];
                const float d = std::sqrt((on[3] - t[3]) * (on[3] - t[3]) + (on[7] - t[7]) * (on[7] - t[7]) + (on[11] - t[11]) * (on[11] - t[11]));
                (pass ? worstHang : worstLaid) = std::fmax(pass ? worstHang : worstLaid, d);
            }
        }
        Check(worstLaid < 0.001f && worstHang < 0.002f, "the belt laid (9 s) and hanging (6.6 s) as the tables have them (%.2f and %.2f mm at most)", worstLaid * 1000,
              worstHang * 1000);
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
