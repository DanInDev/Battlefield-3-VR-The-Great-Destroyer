// The Type 88, offline: skin.cpp's rows for it (src/type88rows.h) against its live dump and the game's own empty reload (build\type88live:
// mesh_20703_0_*, mesh_5202_20703_* and mesh_2040_25905_* from "dumpown" with it in hand on our server, 2026-12-23; t88_empty.bin from "allrec"). As
// tools/m60test.cpp does for the M60E4, but with its belt drawn twice and after its body in the depth pass. The dump's and the recording's checks SKIP
// without them (the game's mesh and bones: never committed); the rest run everywhere.
//   1  its rows: the belt's five pieces joined laid, the grab at the box's outer end, the box's top, front and back on it, the knob out of the right
//      side, the cover's hinge ahead of its hand and its open angle, its fitted holds, its box's way level along the rail
//   2  skin.cpp: its kHeldKinds row together mode only (kOptInType88 25, togetherpolicy::ServerTriedRow), its box's, belts', cover's and handle's bones,
//      both belt draws worked wherever one is, its spread row at 600 m/s
//   3  (the dump) the box's vertices inside the row's box from its bone, the knob the handle's outermost part, the muzzle at the frame's front, the
//      depth pass its three colour draws' indices together
//   4  (the recording) the cover turning about the row's hinge, open at the row's angle, the box seated where the row has it, the handle's travel, the
//      belt laid and hanging as the tables have them, its two draws on the same bones, its bones the depth pass's from kDepthBeltFirst
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/type88rows.h"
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
bool LoadRecording(const char* path, std::vector<Record>& body, std::vector<Record>& belt, std::vector<Record>& tips, std::vector<Record>& depth) {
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
        if (head[0] == static_cast<int>(type88rows::kBody) && head[3] == static_cast<int>(type88rows::kBodyStart) && n > type88rows::kFrameBone)
            body.push_back({head[6], b});
        else if (head[0] == static_cast<int>(type88rows::kBeltCount) && head[3] == static_cast<int>(type88rows::kBeltStart) && n >= 5)
            belt.push_back({head[6], b});
        else if (head[0] == static_cast<int>(type88rows::kTipsCount) && head[3] == static_cast<int>(type88rows::kTipsStart) && n >= 5)
            tips.push_back({head[6], b});
        else if (head[0] == static_cast<int>(type88rows::kDepth) && head[3] == static_cast<int>(type88rows::kDepthStart) && n >= 10)
            depth.push_back({head[6], b});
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
    using namespace type88rows;
    const float boxLo[3] = {kBoxSeat[0] + kBoxMin[0], kBoxSeat[1] + kBoxMin[1], kBoxSeat[2] + kBoxMin[2]};  // (the box on the frame: its bone's rest plus its own)
    const float boxHi[3] = {kBoxSeat[0] + kBoxMax[0], kBoxSeat[1] + kBoxMax[1], kBoxSeat[2] + kBoxMax[2]};

    std::printf("1 its rows\n");
    const handmag::BeltGun& b = kBelt;
    Check(b.pieceCount == 5 && handmag::BeltOrder(b, 0) == 0 && handmag::BeltOrder(b, 4) == 4 && !b.reversed && !b.carries,
          "its belt in five pieces from the feed, nothing riding its cover");
    float gap = 0.0f;
    for (int i = 0; i + 1 < 5; ++i) {
        float a[3], c[3];
        const float endA[3] = {b.pieces[i][2], b.pieces[i][3], b.pieceZ}, startC[3] = {b.pieces[i + 1][0], b.pieces[i + 1][1], b.pieceZ};
        const float id[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        PointOnFrame(id, b.laid[i], endA, a);
        PointOnFrame(id, b.laid[i + 1], startC, c);
        gap = std::fmax(gap, std::sqrt((a[0] - c[0]) * (a[0] - c[0]) + (a[1] - c[1]) * (a[1] - c[1]) + (a[2] - c[2]) * (a[2] - c[2])));
    }
    Check(gap < 0.002f, "each laid piece's box end within 2 mm of the next one's feed end (%.2f mm at most: along z, the pieces sharing one pieceZ)", gap * 1000);
    Check(kMag.grab[0] > boxHi[0] - 0.05f && kMag.grab[0] < boxHi[0] + 0.05f && kMag.grab[1] > boxLo[1] && kMag.grab[1] < boxHi[1] && Near(kMag.grabTo, boxLo[0], 0.001f) &&
              Near(kMag.top[1], boxHi[1], 0.001f) && Near(kMag.hook[2], boxHi[2], 0.001f) && Near(kMag.paddle[2], boxLo[2], 0.001f) && kMag.top[0] > boxLo[0] && kMag.top[0] < boxHi[0],
          "its grab the game's own hand's middle at the box's outer end (x %.4f, the box %.3f to %.3f), from there to its inner end (grabTo %.3f), its top on the box's top (y %.4f), the hook at its front, the paddle at its back",
          kMag.grab[0], boxLo[0], boxHi[0], kMag.grabTo, boxHi[1]);
    Check(kMag.lever[0] < -0.06f && Near(kMag.leverTravel, 0.129f, 0.001f) && kMag.leverHold == magposes::kType88LeverOverHold && kMag.leverUnderHold == magposes::kType88LeverUnderHold,
          "its handle's knob out of the right side (x %.4f), its own 12.9 cm, held from over or under", kMag.lever[0]);
    Check(b.lidHinge[1] > b.lidGrab[2] + 0.2f && b.lidOpen > 1.40f && b.lidOpen < 1.45f && b.lidHold == magposes::kType88LidHold,
          "its cover hinged at its front (y %.4f, z %.3f), open %.1f degrees, its hand on its rear", b.lidHinge[0], b.lidHinge[1], b.lidOpen * 180.0f / 3.14159265f);
    Check(kMag.hold == magposes::kType88Hold && kMag.fingers == magposes::kType88Fingers && kMag.belt == &kBelt && kMag.way == &kWay && kMag.wide && kMag.noKnock && !kMag.button,
          "by hand: its own fitted box hold, its belt, its box's way, taken anywhere along it, no button, never knocked out");
    // (a pull counts past handmag.cpp's kPullDead, read from there: the way must go that much further than where it is free, or the box never comes off)
    const std::string handmagSource = ReadAll("src/handmag.cpp");
    const size_t deadAt = handmagSource.find("kPullDead = ");
    const float dead = deadAt == std::string::npos ? 1.0f : static_cast<float>(std::atof(handmagSource.c_str() + deadAt + 12));
    Check(kWay.off[kWay.offCount - 1][0] > kWay.free + dead + 0.02f, "its box's way off goes on past free by more than the pull's dead %.1f cm (to %.1f cm)", dead * 100,
          kWay.off[kWay.offCount - 1][0] * 100);
    bool level = true;
    for (int i = 0; i < kWay.offCount; ++i)
        level = level && std::fabs(kWay.off[i][8]) < 0.005f && kWay.off[i][4] > -0.001f;  // (its place's y; its x, never to the right)
    for (int i = 0; i < kWay.onCount; ++i)
        level = level && std::fabs(kWay.on[i][8]) < 0.012f && kWay.on[i][4] < 0.05f;
    Check(level, "its box's way along its rail: off to the left, level, free %.1f cm along; on from within 5 cm", kWay.free * 100);

    std::printf("2 skin.cpp\n");
    const std::string skin = ReadAll("src/skin.cpp");
    auto has = [&](const char* s) { return skin.find(s) != std::string::npos; };
    Check(has("&kType88Bones, type88rows::kDepth, type88rows::kSpreadRow, type88rows::kShape, type88rows::kBodyStart, -1, type88rows::kDepthStart, 0.0f, false, false, kOptInType88}") &&
              has("constexpr HeldMagBones kType88Bones{.gun = &type88rows::kMag, .colour = type88rows::kBoxBone") && has(".depth = {type88rows::kBoxBone, -1}") &&
              has(".lid = type88rows::kCoverBone, .lidDepth = type88rows::kCoverBone"),
          "its kHeldKinds row and its box's and cover's bones, the same in its depth pass");
    size_t raw = 0;
    for (size_t at = 0; (at = skin.find("== mag->beltCount", at)) != std::string::npos; ++at)
        ++raw;
    Check(has(".beltAlsoCount = type88rows::kTipsCount, .beltAlsoStart = type88rows::kTipsStart, .beltDepthFirst = type88rows::kDepthBeltFirst") &&
              has("const int beltFirst = depth ? mag->beltDepthFirst : beltInBody ? mag->beltBody : 0;") && has("bones + (beltFirst + b) * 12") &&
              has("std::memset(bones + beltFirst * 12, 0,") && raw == 0,
          "both its belt draws worked wherever one is (IsBeltDraw: none compares the first alone), its belt's bones in the depth pass from the body's on");
    Check(togetherpolicy::ServerTriedRow(25) && has("kOptInType88 = kOptInSv98 + 1,"),
          "together mode only: its opt-in (25) tried on our server, no campaign word");
    Check(has("type88rows::kSpreadRow + 1 == usas12rows::kSpreadRow && kGuns[type88rows::kSpreadRow].speed == type88rows::kSpeed") && kSpeed == 600.0f,
          "its spread row before the USAS-12's, at its 600 m/s");

    std::printf("3 the dump\n");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw("build\\type88live", static_cast<int>(kBody), kFrameBone, {}, m, -1, 0, static_cast<int>(kBodyStart))) {
        Skip("its dump (build\\type88live\\mesh_20703_0_*) isn't here");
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
        Check(kDepth == kBody + kBeltCount + kTipsCount && kBeltStart == kBodyStart + kBody && kTipsStart == kBeltStart + kBeltCount && kDepthStart == kDepth,
              "its depth pass the three colour draws together, after them in the buffer");
        Check(Near(front, kMuzzle[2], 0.001f), "the muzzle at the frame's front (%.4f)", front);
        Check(Near(kMag.lever[0], knobX, 0.001f), "the knob the handle's outermost part (its end x %.4f)", knobX);
    }

    std::printf("4 the recording\n");
    std::vector<Record> body, belt, tips, depth;
    if (!LoadRecording("build\\type88live\\t88_empty.bin", body, belt, tips, depth) || belt.empty() || tips.empty() || depth.empty()) {
        Skip("its recording (build\\type88live\\t88_empty.bin) isn't here");
    } else {
        // The cover: the row's hinge line stays put on the frame while it turns (a point on it, in the cover's own space at rest, carried by the cover).
        const Record* rest = At(body, 500);
        const float* fr0 = &rest->bones[kFrameBone * 12];
        float coverRest[12];
        BoneOnFrame(fr0, &rest->bones[kCoverBone * 12], coverRest);
        // (the hinge's point in the cover's own space: the cover at rest is unturned on the frame)
        const float hingeOwn[3] = {0.0f - coverRest[3], b.lidHinge[0] - coverRest[7], b.lidHinge[1] - coverRest[11]};
        float drift = 0.0f, openAt = 0.0f;
        for (const Record& r : body) {
            if (r.ms < 5500 || r.ms > 10600)
                continue;
            float at[3];
            PointOnFrame(&r.bones[kFrameBone * 12], &r.bones[kCoverBone * 12], hingeOwn, at);
            drift = std::fmax(drift, std::sqrt(at[0] * at[0] + (at[1] - b.lidHinge[0]) * (at[1] - b.lidHinge[0]) + (at[2] - b.lidHinge[1]) * (at[2] - b.lidHinge[1])));
        }
        const Record* open = At(body, 9000);
        float coverOpen[12];
        BoneOnFrame(&open->bones[kFrameBone * 12], &open->bones[kCoverBone * 12], coverOpen);
        openAt = std::atan2(coverOpen[9], coverOpen[5]) * 180.0f / 3.14159265f;  // (its y axis turned about x: up toward -z, back)
        Check(drift < 0.002f, "the cover turns about the row's hinge (the line's point off it %.2f mm at most, 5.5 to 10.6 s)", drift * 1000);
        Check(Near(std::fabs(openAt), b.lidOpen * 180.0f / 3.14159265f, 1.0f), "open %.1f degrees at 9 s (the row's %.1f)", std::fabs(openAt),
              b.lidOpen * 180.0f / 3.14159265f);
        float boxAt[12];
        BoneOnFrame(fr0, &rest->bones[kBoxBone * 12], boxAt);
        Check(Near(boxAt[3], kBoxSeat[0], 0.0005f) && Near(boxAt[7], kBoxSeat[1], 0.0005f) && Near(boxAt[11], kBoxSeat[2], 0.0005f), "the box seated where the row's box has it");
        float restAt[12], back = 0.0f;
        BoneOnFrame(fr0, &rest->bones[kHandleBone * 12], restAt);
        for (const Record& r : body) {
            float on[12];
            BoneOnFrame(&r.bones[kFrameBone * 12], &r.bones[kHandleBone * 12], on);
            back = std::fmax(back, restAt[11] - on[11]);
        }
        Check(Near(back, kMag.leverTravel, 0.001f), "the handle drawn as far as the row has it (%.1f mm)", back * 1000);
        float apart = 0.0f, deep = 0.0f;
        bool paired = belt.size() == tips.size();  // (drawn one after the other: the nth of each the same moment, the same eye)
        for (size_t n = 0; paired && n < belt.size(); ++n) {
            paired = belt[n].ms == tips[n].ms;
            for (int i = 0; i < 5 * 12; ++i)
                apart = std::fmax(apart, std::fabs(tips[n].bones[i] - belt[n].bones[i]));
        }
        for (int ms : {500, 9000, 13000}) {
            const Record *d = At(depth, ms), *rb = At(belt, ms), *rf = At(body, ms);
            for (int i = 0; i < 5; ++i) {
                float a1[12], a2[12];
                BoneOnFrame(&d->bones[0], &d->bones[(kDepthBeltFirst + i) * 12], a1);
                BoneOnFrame(&rf->bones[0], &rb->bones[i * 12], a2);
                for (int k = 0; k < 12; ++k)
                    deep = std::fmax(deep, std::fabs(a1[k] - a2[k]));
            }
        }
        Check(paired && apart == 0.0f && deep < 0.0005f, "its two belt draws on the same bones, and the depth pass's from %d on (%.2f mm at most)", kDepthBeltFirst, deep * 1000);
        float worstLaid = 0.0f, worstHang = 0.0f;
        for (int pass = 0; pass < 2; ++pass) {
            const int ms = pass ? 8900 : 13000;
            const Record* rb = At(belt, ms);
            const Record* rf = At(body, rb->ms);
            for (int i = 0; i < 5; ++i) {
                float on[12];
                BoneOnFrame(&rf->bones[kFrameBone * 12], &rb->bones[i * 12], on);
                const float* t = pass ? b.hanging[i] : b.laid[i];
                const float d = std::sqrt((on[3] - t[3]) * (on[3] - t[3]) + (on[7] - t[7]) * (on[7] - t[7]) + (on[11] - t[11]) * (on[11] - t[11]));
                (pass ? worstHang : worstLaid) = std::fmax(pass ? worstHang : worstLaid, d);
            }
        }
        Check(worstLaid < 0.001f && worstHang < 0.002f, "the belt laid (13 s) and hanging (8.9 s: 2 mm) as the tables have them (%.2f and %.2f mm at most)", worstLaid * 1000,
              worstHang * 1000);
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
