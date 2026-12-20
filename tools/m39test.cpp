// The M39 EMR, offline: skin.cpp's rows for it (src/m39rows.h) against its live dump and the game's own reloads (build\m39live: mesh_25074_312_* from
// "dumpown 25074 312" with it in hand on our server, 2026-12-20; m39_partial.bin and m39_empty.bin from "allrec"). As tools/svdtest.cpp does for the
// SVD, but on a raked well: the magazine's and the handle's places on the well's frame (the frame turned kWellTurn about x). The dump's and the
// recordings' checks SKIP without them (the game's mesh and bones: never committed); the rest run everywhere.
//   1  its rows: the box is the seated magazine's taken off its seat, the top and hook on the box's top, the grab below the well's lip, the mouth the
//      lip's depth under the top, its hand fitted, a paddle (no button), rocked in 29 degrees, its back edge, its well raked, no hold-open
//   2  skin.cpp: its kHeldKinds row together mode only (kOptInM39 21, togetherpolicy::ServerTriedRow) with its depth pass's own frame, its magazine
//      bones its own (its handle's in the depth pass), its spread row the table's last at 570 m/s, IsBulletSpeed's 570 by its row
//   3  (the dump) the seat's turn the row's, the magazine's vertices inside the row's box through the seat, its top's front at the hook, its back edge
//      at each height, the knob on the handle's part out of the body's right, the muzzle at the frame's front, the well's lowest lip, all on the well
//   4  (the recordings) the magazine at its seat whenever near it, the old one rocked out about its front, the handle locked 7 cm back through both
//      magazine changes, the last shot's 14.7 cm and home (no hold-open), the empty reload's charge as far as the row's travel
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/m39rows.h"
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

// A recording's records of the M39 EMR's body: each its time and its palette (allrec's: 8 ints, then the bones, 12 floats each).
struct Record {
    int ms;
    std::vector<float> bones;
};
bool LoadRecording(const char* path, std::vector<Record>& out) {
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") || !f)
        return false;
    int head[8];
    std::vector<float> b;
    while (fread(head, 4, 8, f) == 8) {
        const int n = head[7];
        if (n <= 0 || n > 64)
            break;
        b.resize(static_cast<size_t>(n) * 12);
        if (fread(b.data(), 48, n, f) != static_cast<size_t>(n))
            break;
        if (head[0] == static_cast<int>(m39rows::kBody) && head[3] == static_cast<int>(m39rows::kBodyStart) && n > m39rows::kFrameBone)
            out.push_back({head[6], b});
    }
    fclose(f);
    return !out.empty();
}
// Bone k on the frame: its place and the cosine of its turn from the frame's (its z against the frame's z).
void OnFrame(const std::vector<float>& b, int k, float* at, float& cosTurn) {
    const float* fr = &b[m39rows::kFrameBone * 12];
    const float* m = &b[k * 12];
    const float d[3] = {m[3] - fr[3], m[7] - fr[7], m[11] - fr[11]};
    for (int r = 0; r < 3; ++r)  // (the frame's rows are its axes in the palette's space: x, y, z down the columns)
        at[r] = fr[0 + r] * d[0] + fr[4 + r] * d[1] + fr[8 + r] * d[2];
    cosTurn = fr[2] * m[2] + fr[6] * m[6] + fr[10] * m[10];
}
}  // namespace

int main() {
    using namespace m39rows;
    std::printf("1 its rows\n");
    // (On the well's frame: the seat turned onto it, the magazine's own vertices from there.)
    const float seatY = std::cos(kWellTurn) * kSeat[1] + std::sin(kWellTurn) * kSeat[2], seatZ = -std::sin(kWellTurn) * kSeat[1] + std::cos(kWellTurn) * kSeat[2];
    const float topY = seatY + kBoxMax[1], baseY = seatY + kBoxMin[1];
    const float frontZ = seatZ + kBoxMax[2], backZ = seatZ + kBoxMin[2];
    Check(Near(kTop[1], topY, 0.0005f) && Near(kHook[1], topY, 0.0005f) && kHook[2] <= frontZ && kTop[2] > backZ && kTop[2] < kHook[2],
          "its top and hook on the box's top (y %.4f), the hook at the top's front (z %.4f; the box's front %.4f)", topY, kHook[2], frontZ);
    Check(kGrab[1] < kLowestLip && kGrab[1] > baseY && kGrab[2] > backZ && kGrab[2] < frontZ, "its grab below the well's lip (%.3f), within the box", kGrab[1]);
    Check(Near(kMouth, kLowestLip - topY, 0.001f), "its mouth %.4f: its top out of the well at the lip, %.4f under it", kMouth, kLowestLip - topY);
    const handmag::Gun& g = kMag;
    Check(g.hold == magposes::kM39Hold && g.fingers == magposes::kM39Fingers && !g.button && !g.noKnock && !g.boltCatch && g.leverLock == 0.0f && g.leverHold == nullptr &&
              g.rockIn == kRockIn && g.lever[0] == kKnob[0] && g.leverTravel == kHandleTravel && g.wellTurn == kWellTurn && g.paddle[2] == kRelease[2] &&
              g.grabForward == 0.0f && g.back[0][1] == kBack[0][1] && g.back[2][1] == kBack[2][1],
          "by hand: its own fitted hold, a paddle, a fist on the knob, rocked in on its raked well, its back edge, no hold-open (the drawn gun's)");

    std::printf("2 skin.cpp\n");
    const std::string skin = ReadAll("src/skin.cpp");
    Check(skin.find("&kM39Bones, m39rows::kDepth, m39rows::kSpreadRow, m39rows::kShape, m39rows::kBodyStart, m39rows::kDepthFrame, m39rows::kDepthStart, 0.0f, false, false, kOptInM39}") !=
                  std::string::npos &&
              skin.find("constexpr HeldMagBones kM39Bones{.gun = &m39rows::kMag") != std::string::npos &&
              skin.find(".depth = {m39rows::kDepthMag, m39rows::kDepthRound}") != std::string::npos && skin.find(".leverDepth = m39rows::kDepthHandle,") != std::string::npos,
          "its kHeldKinds row and its magazine bones");
    Check(togetherpolicy::ServerTriedRow(21) && !togetherpolicy::ServerTriedRow(22) && skin.find("kOptInM39 = kOptInSvd + 1;") != std::string::npos,
          "together mode only: its opt-in (21) tried on our server, no campaign word");
    Check(skin.find("std::size(kGuns) == m39rows::kSpreadRow + 1 && kGuns[m39rows::kSpreadRow].speed == m39rows::kSpeed") != std::string::npos &&
              skin.find("    if (v == m39rows::kSpeed)\r\n        return true;") != std::string::npos,
          "its spread row the table's last, at its 570 m/s, which IsBulletSpeed has by its row");

    std::printf("3 the dump\n");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw("build\\m39live", static_cast<int>(kBody), kFrameBone, {}, m, -1, 0, static_cast<int>(kBodyStart))) {
        Skip("its dump (build\\m39live\\mesh_25074_312_*) isn't here");
    } else {
        float backAt[3] = {1, 1, 1}, worst = 0.0f, front = -1.0f, knobLo[3] = {1, 1, 1}, knobHi[3] = {-1, -1, -1}, lipLow = 1.0f, topFront = -1.0f;
        const float wc = std::cos(kWellTurn), ws = std::sin(kWellTurn);
        const float seat[3] = {kSeat[0], wc * kSeat[1] + ws * kSeat[2], -ws * kSeat[1] + wc * kSeat[2]};  // (the seat on the well's frame)
        for (size_t i = 0; i < m.pos.size(); i += 3) {
            const float* f = &m.pos[i];
            const float p[3] = {f[0], wc * f[1] + ws * f[2], -ws * f[1] + wc * f[2]};  // (on the well's frame: handmag.h WellPose's turn)
            const int part = m.part[i / 3];
            if (part == kFrameBone) {
                front = std::fmax(front, f[2]);
                if (std::fabs(p[0]) <= 0.0140f && p[2] >= seat[2] + kBoxMin[2] - 0.010f && p[2] <= kHook[2] + 0.010f && p[1] < 0.0f)  // (the well's walls)
                    lipLow = std::fmin(lipLow, p[1]);
            } else if (part == kMagBone) {
                for (int b = 0; b < 3; ++b)
                    if (std::fabs(p[1] - kBack[b][0]) < 0.004f)
                        backAt[b] = std::fmin(backAt[b], p[2]);
                if (p[1] > kTop[1] - 0.004f)
                    topFront = std::fmax(topFront, p[2]);
                for (int c = 0; c < 3; ++c)
                    worst = std::fmax(worst, std::fmax(seat[c] + kBoxMin[c] - p[c], p[c] - seat[c] - kBoxMax[c]));
            } else if (part == kHandleBone && p[0] < -0.038f) {
                for (int c = 0; c < 3; ++c)
                    knobLo[c] = std::fmin(knobLo[c], p[c]), knobHi[c] = std::fmax(knobHi[c], p[c]);
            }
        }
        Check(Near(topFront, kHook[2], 0.002f), "its top's front at z %.4f: the hook's", topFront);
        Check(Near(backAt[0], kBack[0][1], 0.002f) && Near(backAt[1], kBack[1][1], 0.006f) && Near(backAt[2], kBack[2][1], 0.002f),
              "its back edge at its top, middle and bottom: z %.4f, %.4f, %.4f (the row's %.4f, %.4f, %.4f)", backAt[0], backAt[1], backAt[2], kBack[0][1],
              kBack[1][1], kBack[2][1]);
        Check(worst <= 0.0005f, "its magazine's vertices inside the row's box through the seat (worst %.2f mm out)", worst * 1000);
        bool inKnob = true;
        for (int c = 0; c < 3; ++c)
            inKnob = inKnob && kKnob[c] >= knobLo[c] - 0.003f && kKnob[c] <= knobHi[c] + 0.003f;
        Check(inKnob, "the knob (%.3f %.3f %.3f) on the handle's outer 12 mm, out of the body's right, on the well's frame (x %.4f to %.4f, y %.4f to %.4f, z %.4f to %.4f)", kKnob[0], kKnob[1],
              kKnob[2], knobLo[0], knobHi[0], knobLo[1], knobHi[1], knobLo[2], knobHi[2]);
        Check(Near(front, kMuzzle[2], 0.0005f), "the muzzle at the frame's front (z %.4f)", front);
        Check(Near(lipLow, kLowestLip, 0.001f), "the well's walls beside the magazine lowest at %.4f: the lip", lipLow);
    }

    {
        const std::string bones = ReadAll("build\\m39live\\mesh_25074_312_bones.bin");
        if (bones.size() < 48u * (kFrameBone + 1)) {
            Skip("its dump's bones (build\\m39live\\mesh_25074_312_bones.bin) aren't here");
        } else {
            const float* fr = reinterpret_cast<const float*>(bones.data()) + kFrameBone * 12;
            const float* mg = reinterpret_cast<const float*>(bones.data()) + kMagBone * 12;
            float yOn[3];
            for (int r = 0; r < 3; ++r)  // (the magazine's y on the frame's axes)
                yOn[r] = fr[0 + r] * mg[1] + fr[4 + r] * mg[5] + fr[8 + r] * mg[9];
            Check(std::fabs(yOn[0]) < 0.0005f && Near(std::asin(yOn[2]), kWellTurn, 0.0005f), "the seat's turn the row's: its y on the frame (%.5f %.5f %.5f), %.5f rad",
                  yOn[0], yOn[1], yOn[2], std::asin(yOn[2]));
        }
    }

    std::printf("4 the recordings\n");
    std::vector<Record> partial, empty;
    if (!LoadRecording("build\\m39live\\m39_partial.bin", partial) || !LoadRecording("build\\m39live\\m39_empty.bin", empty)) {
        Skip("its recordings (build\\m39live\\m39_partial.bin, m39_empty.bin) aren't here");
    } else {
        int still = 0, off = 0, down = 0;
        float worstTurn = 1.0f, handleMoved = 0.0f, handleAt[3] = {};
        int locked = 0;
        float charge = 0.0f;
        bool handleSet = false;
        for (const auto* rec : {&partial, &empty}) {
            bool gone = false;  // (the old one away from the gun: what comes up the well after it is the fresh one, brought in turned a little)
            for (const Record& r : *rec) {
                float at[3], c;
                OnFrame(r.bones, kMagBone, at, c);
                const float apart = std::sqrt((at[0] - kSeat[0]) * (at[0] - kSeat[0]) + (at[1] - kSeat[1]) * (at[1] - kSeat[1]) + (at[2] - kSeat[2]) * (at[2] - kSeat[2]));
                if (apart < 0.002f) {
                    ++still;
                    off += apart > 0.0003f ? 1 : 0;
                } else if (!gone && at[1] + kBoxMax[1] > kLowestLip && std::fabs(at[0]) < 0.002f && at[1] < kSeat[1]) {  // (going down, its top still in the well)
                    ++down;
                    worstTurn = std::fmin(worstTurn, c);
                }
                float h[3], hc;
                OnFrame(r.bones, kHandleBone, h, hc);
                if (!handleSet)
                    std::memcpy(handleAt, h, sizeof(h)), handleSet = true;
                for (int k = 0; k < 3; ++k)
                    handleMoved = std::fmax(handleMoved, std::fabs(h[k] - handleAt[k]));
                locked += std::fabs(handleAt[2] - h[2] - 0.0698f) < 0.0015f ? 1 : 0;  // (7.0 cm back, the game's hand holding it through the change)
                if (rec == &empty && r.ms > 6000)
                    charge = std::fmax(charge, handleAt[2] - h[2]);
                gone = gone || at[1] < kSeat[1] - 0.15f;
            }
        }
        Check(still - off > 1000 && off * 50 < still, "the magazine at its seat: %d frames within 0.3 mm of it; %d passing it (0.3 to 2 mm: the pull's first "
              "frames, the push's last), under 2%%", still - off, off);
        Check(down > 0 && worstTurn >= std::cos(25.0f * 3.14159265f / 180.0f), "rocked out about its front (from the frame: its seat 5): %d frames with its top in it, turned %.2f degrees at most", down,
              std::acos(std::fmin(worstTurn, 1.0f)) * 180.0f / 3.14159265f);
        Check(locked > 200, "the handle locked 7.0 cm back by the game's hand through the magazine changes: %d frames within 1.5 mm of it", locked);
        Check(Near(handleMoved, 0.147f, 0.002f), "the last shot drove it %.1f mm back at most, and home (no hold-open)", handleMoved * 1000);
        Check(Near(charge, kHandleTravel * std::cos(kWellTurn), 0.001f), "the empty reload's charge %.1f mm along the frame (the row's %.0f along its well)",
              charge * 1000, kHandleTravel * 1000);
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
