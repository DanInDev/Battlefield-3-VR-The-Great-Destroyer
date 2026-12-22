// The M60E4, offline: skin.cpp's rows for it (src/m60rows.h) against its live dump and the game's own empty reload (build\m60live: mesh_25248_2832_*
// and mesh_2832_0_* from "dumpown" with it in hand on our server, 2026-12-22; m60_empty.bin from "allrec"). As tools/pkptest.cpp does for the PKP, a
// belt gun, but with four pieces of belt (handmag::BeltGun::pieceCount). The dump's and the recording's checks SKIP without them (the game's mesh and
// bones: never committed); the rest run everywhere.
//   1  its rows: the belt's four pieces (pieceCount, BeltOrder), each piece's ends within the table's fifth row unused, the grab inside the box, the
//      box's top, front and back on it, the knob out of the right side, the cover's hinge behind its rest and its open angle, its fitted holds
//   2  skin.cpp: its kHeldKinds row together mode only (kOptInM60 22, togetherpolicy::ServerTriedRow) with its depth pass's own frame, its box's,
//      spout's, belt's, cover's and handle's bones, its spread row the table's last at 560 m/s
//   3  (the dump) the box's vertices inside the row's box from its bone, the knob on the handle's outermost part, the muzzle at the frame's front, the
//      belt's pieces' ends on their own vertices
//   4  (the recording) the cover turning about the row's hinge, open at the row's angle, the box seated where the row has it, the belt laid and hanging
//      as the tables have them
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/m60rows.h"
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
bool LoadRecording(const char* path, std::vector<Record>& body, std::vector<Record>& belt) {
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
        if (head[0] == static_cast<int>(m60rows::kBody) && head[3] == static_cast<int>(m60rows::kBodyStart) && n > m60rows::kFrameBone)
            body.push_back({head[6], b});
        else if (head[0] == static_cast<int>(m60rows::kBeltCount) && head[3] == static_cast<int>(m60rows::kBeltStart) && n >= 4)
            belt.push_back({head[6], b});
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
    using namespace m60rows;
    const float boxLo[3] = {0.0796f + kBoxMin[0], 0.1307f + kBoxMin[1], 0.2805f + kBoxMin[2]};  // (the box on the frame: its bone's rest plus its own)
    const float boxHi[3] = {0.0796f + kBoxMax[0], 0.1307f + kBoxMax[1], 0.2805f + kBoxMax[2]};

    std::printf("1 its rows\n");
    const handmag::BeltGun& b = kBelt;
    Check(b.pieceCount == 4 && handmag::BeltOrder(b, 0) == 0 && handmag::BeltOrder(b, 3) == 3 && !b.reversed && !b.carries,
          "its belt in four pieces from the feed (pieceCount 4), nothing riding its cover");
    bool joined = true;
    for (int i = 0; i + 1 < 4; ++i) {
        float a[3], c[3];
        const float endA[3] = {b.pieces[i][2], b.pieces[i][3], b.pieceZ}, startC[3] = {b.pieces[i + 1][0], b.pieces[i + 1][1], b.pieceZ};
        const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        PointOnFrame(id, b.laid[i], endA, a);
        PointOnFrame(id, b.laid[i + 1], startC, c);
        joined = joined && std::sqrt((a[0] - c[0]) * (a[0] - c[0]) + (a[1] - c[1]) * (a[1] - c[1]) + (a[2] - c[2]) * (a[2] - c[2])) < 0.005f;
    }
    Check(joined, "each laid piece's box end within 5 mm of the next one's feed end");
    Check(std::memcmp(b.laid[4], b.laid[3], 48) == 0 && std::memcmp(b.hanging[4], b.hanging[3], 48) == 0, "the tables' fifth rows the fourth's (never read)");
    bool grabIn = true, topOn = true;
    for (int c = 0; c < 3; ++c) {
        grabIn = grabIn && kMag.grab[c] > boxLo[c] && kMag.grab[c] < boxHi[c] + (c == 0 ? 0.05f : 0.0f);  // (the fitted hand's middle: past its outer end, as the PKP's)
        topOn = topOn && kMag.top[c] >= boxLo[c] - 0.001f && kMag.top[c] <= boxHi[c] + 0.001f;
    }
    Check(grabIn && topOn && Near(kMag.grabTo, boxLo[0], 0.001f) && Near(kMag.top[1], boxHi[1], 0.002f) && Near(kMag.hook[2], boxHi[2], 0.002f) && Near(kMag.paddle[2], boxLo[2], 0.002f),
          "its grab the fitted hand's middle at the box's outer end (x %.4f, the box %.3f to %.3f), from there to its inner end (grabTo %.3f), its top on the box's top (y %.4f), the hook at its front, the paddle at its back",
          kMag.grab[0], boxLo[0], boxHi[0], kMag.grabTo, boxHi[1]);
    Check(kMag.lever[0] < -0.07f && kMag.leverTravel > 0.12f && kMag.leverTravel < 0.14f && kMag.leverHold == magposes::kM60LeverOverHold &&
              kMag.leverUnderHold == magposes::kM60LeverUnderHold,
          "its handle's knob out of the right side (x %.4f), the M240's 12.9 cm, held from over or under", kMag.lever[0]);
    Check(b.lidHinge[0] > 0.05f && b.lidHinge[1] > 0.38f && b.lidOpen > 1.75f && b.lidOpen < 1.83f && b.lidHold == magposes::kM60LidHold && b.lidGrab[2] < b.lidHinge[1],
          "its cover hinged at its front (y %.4f, z %.3f), open %.1f degrees, its hand behind the hinge", b.lidHinge[0], b.lidHinge[1], b.lidOpen * 180.0f / 3.14159265f);
    Check(kMag.hold == magposes::kM60Hold && kMag.fingers == magposes::kM60Fingers && kMag.belt == &kBelt && kMag.way == &kWay && kMag.wide && kMag.noKnock && !kMag.button,
          "by hand: its own fitted box hold, its belt, its box's way, taken anywhere along it, no button, never knocked out");

    std::printf("2 skin.cpp\n");
    const std::string skin = ReadAll("src/skin.cpp");
    Check(skin.find("&kM60Bones, m60rows::kDepth, m60rows::kSpreadRow, m60rows::kShape, m60rows::kBodyStart, m60rows::kDepthFrame, m60rows::kDepthStart, 0.0f, false, false, kOptInM60}") !=
                  std::string::npos &&
              skin.find("constexpr HeldMagBones kM60Bones{.gun = &m60rows::kMag, .colour = m60rows::kBoxBone") != std::string::npos &&
              skin.find(".depth = {m60rows::kDepthBox, m60rows::kDepthSpout}") != std::string::npos &&
              skin.find(".beltDepthBones = m60rows::kDepthBeltBones, .lid = m60rows::kCoverBone, .lidDepth = m60rows::kDepthCover,") != std::string::npos &&
              skin.find(".colourAlso = m60rows::kSpoutBone") != std::string::npos,
          "its kHeldKinds row and its box's, spout's, belt's and cover's bones");
    Check(togetherpolicy::ServerTriedRow(22) && !togetherpolicy::ServerTriedRow(23) && skin.find("kOptInM60 = kOptInM39 + 1;") != std::string::npos,
          "together mode only: its opt-in (22) tried on our server, no campaign word");
    Check(skin.find("std::size(kGuns) == m60rows::kSpreadRow + 1 && kGuns[m60rows::kSpreadRow].speed == m60rows::kSpeed") != std::string::npos,
          "its spread row the table's last, at its 560 m/s");

    std::printf("3 the dump\n");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw("build\\m60live", static_cast<int>(kBody), kFrameBone, {}, m, -1, 0, static_cast<int>(kBodyStart))) {
        Skip("its dump (build\\m60live\\mesh_25248_2832_*) isn't here");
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
    std::vector<Record> body, belt;
    if (!LoadRecording("build\\m60live\\m60_empty.bin", body, belt) || belt.empty()) {
        Skip("its recording (build\\m60live\\m60_empty.bin) isn't here");
    } else {
        // The cover: the row's hinge line stays put on the frame while it turns (a point on it, in the cover's own space at rest, carried by the cover).
        const Record* rest = At(body, 500);
        const float* fr0 = &rest->bones[kFrameBone * 12];
        float coverRest[12];
        BoneOnFrame(fr0, &rest->bones[kCoverBone * 12], coverRest);
        // (the hinge's point in the cover's own space: the cover at rest is unturned on the frame)
        const float hingeOwn[3] = {0.0f - coverRest[3], b.lidHinge[0] - coverRest[7], b.lidHinge[1] - coverRest[11]};
        float drift = 0.0f, openAt35 = 0.0f;
        for (const Record& r : body) {
            if (r.ms < 1000 || r.ms > 6000)
                continue;
            float at[3];
            PointOnFrame(&r.bones[kFrameBone * 12], &r.bones[kCoverBone * 12], hingeOwn, at);
            drift = std::fmax(drift, std::sqrt(at[0] * at[0] + (at[1] - b.lidHinge[0]) * (at[1] - b.lidHinge[0]) + (at[2] - b.lidHinge[1]) * (at[2] - b.lidHinge[1])));
        }
        const Record* open = At(body, 3500);
        float coverOpen[12];
        BoneOnFrame(&open->bones[kFrameBone * 12], &open->bones[kCoverBone * 12], coverOpen);
        openAt35 = std::atan2(coverOpen[9], coverOpen[5]) * 180.0f / 3.14159265f;  // (its y axis turned about x: up toward -z, back)
        Check(drift < 0.002f, "the cover turns about the row's hinge (the line's point off it %.2f mm at most, 1 to 6 s)", drift * 1000);
        Check(Near(std::fabs(openAt35), b.lidOpen * 180.0f / 3.14159265f, 1.0f), "open %.1f degrees at 3.5 s (the row's %.1f)", std::fabs(openAt35),
              b.lidOpen * 180.0f / 3.14159265f);
        float boxAt[12];
        BoneOnFrame(fr0, &rest->bones[kBoxBone * 12], boxAt);
        Check(Near(boxAt[3], 0.0796f, 0.0005f) && Near(boxAt[7], 0.1307f, 0.0005f) && Near(boxAt[11], 0.2805f, 0.0005f), "the box seated where the row's box has it");
        float worstLaid = 0.0f, worstHang = 0.0f;
        for (int pass = 0; pass < 2; ++pass) {
            const int ms = pass ? 4000 : 10000;
            const Record* rb = At(belt, ms);
            const Record* rf = At(body, rb->ms);
            for (int i = 0; i < 4; ++i) {
                float on[12];
                BoneOnFrame(&rf->bones[kFrameBone * 12], &rb->bones[i * 12], on);
                const float* t = pass ? b.hanging[i] : b.laid[i];
                const float d = std::sqrt((on[3] - t[3]) * (on[3] - t[3]) + (on[7] - t[7]) * (on[7] - t[7]) + (on[11] - t[11]) * (on[11] - t[11]));
                (pass ? worstHang : worstLaid) = std::fmax(pass ? worstHang : worstLaid, d);
            }
        }
        Check(worstLaid < 0.001f && worstHang < 0.002f, "the belt laid (10 s) and hanging (4 s, still swinging: 2 mm) as the tables have them (%.2f and %.2f mm at most)", worstLaid * 1000,
              worstHang * 1000);
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
