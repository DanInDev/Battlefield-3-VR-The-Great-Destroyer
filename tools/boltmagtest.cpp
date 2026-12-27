// The M40A5, the SV-98 and the M98B (2026-12-23, src/m98brows.h, build\m98blive), offline: skin.cpp's rows for their magazines by hand (src/m40a5mprows.h, src/sv98rows.h) against their live dumps and the
// game's own empty reloads (build\m40a5live, build\sv98live: mesh_<body>_0_* from "dumpown" with each in hand on our server, 2026-12-22; <gun>_empty.bin
// from "allrec" on the plain bench). Their bolts stay turnbolt's (turnboltrows.h); a magazine seated by hand keeps the chamber as it was
// (hands_turnbolt.inl). The dumps' and the recordings' checks SKIP without them (the game's mesh and bones: never committed); the rest run everywhere.
//   1  each one's rows: no handle, no hold-open, held by its middle or by its floor plate, its top, hook, grab and back edges on its box,
//      the well's lip below its top, the M40A5's rocked in, the SV-98's straight; turnboltrows.h has its body
//   2  skin.cpp: its kHeldKinds row together mode only (kOptInM40a5 23, kOptInSv98 24, togetherpolicy::ServerTriedRow), its magazine's and rounds'
//      bones, its spread row after the M60E4's at its own speed; hands_turnbolt.inl keeps the chamber after a magazine seated by hand; handmag takes
//      no handle on a gun with none
//   3  (the dump) the magazine's vertices inside the row's box from its seat, its seat the bone's
//   4  (the recording) the fresh magazine home on the row's seat at the reload's end, rocked in as the row has it (the M40A5's over 20 degrees, the
//      SV-98's under 3)
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/m40a5mprows.h"
#include "../src/m98brows.h"
#include "../src/sv98rows.h"
#include "../src/togetherpolicy.h"
#include "../src/turnboltrows.h"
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
bool Has(const std::string& s, const char* what) { return s.find(what) != std::string::npos; }

struct Record {
    int ms;
    std::vector<float> bones;
};
bool LoadRecording(const char* path, unsigned body, unsigned start, int need, std::vector<Record>& out) {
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
        if (head[0] == static_cast<int>(body) && head[3] == static_cast<int>(start) && n > need)
            out.push_back({head[6], b});
    }
    fclose(f);
    return !out.empty();
}
// Bone m on the frame fr: its 3x4 (rows).
void BoneOnFrame(const float* fr, const float* m, float* out) {
    for (int c = 0; c < 4; ++c) {
        const float col[3] = {m[c], m[4 + c], m[8 + c]};
        const float d[3] = {col[0] - (c == 3 ? fr[3] : 0.0f), col[1] - (c == 3 ? fr[7] : 0.0f), col[2] - (c == 3 ? fr[11] : 0.0f)};
        for (int r = 0; r < 3; ++r)
            out[r * 4 + c] = fr[0 + r] * d[0] + fr[4 + r] * d[1] + fr[8 + r] * d[2];
    }
}
// How far a 3x4 is turned from the frame's own axes (degrees).
float TurnOf(const float* m) {
    const float tr = std::fmin(std::fmax((m[0] + m[5] + m[10] - 1.0f) / 2.0f, -1.0f), 1.0f);
    return std::acos(tr) * 180.0f / 3.14159265f;
}

struct Gun {
    const char* name;
    const char* dir;
    const char* recording;
    const handmag::Gun& mag;
    unsigned body, bodyStart;
    int frameBone, magBone;
    const float* seat;
    const float* boxMin;
    const float* boxMax;
    float lowestLip;
    int endMs, rockFrom, rockTo;
    bool rocked;
};

void RowChecks(const Gun& g) {
    const handmag::Gun& m = g.mag;
    const float lo[3] = {g.seat[0] + g.boxMin[0], g.seat[1] + g.boxMin[1], g.seat[2] + g.boxMin[2]};
    const float hi[3] = {g.seat[0] + g.boxMax[0], g.seat[1] + g.boxMax[1], g.seat[2] + g.boxMax[2]};
    Check(m.leverTravel == 0.0f && m.leverHold == nullptr && !m.boltCatch && !m.button && m.belt == nullptr && m.way == nullptr,
          "%s: no handle of handmag's (its bolt turnbolt's), no hold-open, no button", g.name);
    Check(m.hold != nullptr && m.fingers != nullptr && m.baseHold != nullptr && m.baseFingers != nullptr && m.basePlate != nullptr && m.hold != m.baseHold,
          "%s: held by its middle (another gun's grip moved onto it) or by its floor plate (its base table)", g.name);
    bool in = true;
    for (int c = 0; c < 3; ++c)
        in = in && m.grab[c] >= lo[c] - 0.001f && m.grab[c] <= hi[c] + 0.001f && m.top[c] >= lo[c] - 0.001f && m.top[c] <= hi[c] + 0.001f;
    Check(in && Near(m.top[1], hi[1], 0.002f) && Near(m.hook[1], hi[1], 0.002f) && m.hook[2] > m.top[2] && m.hook[2] <= hi[2] + 0.001f,
          "%s: its top on the box's top (y %.4f), its hook at the front (z %.4f, the box to %.4f), its grab inside", g.name, m.top[1], m.hook[2], hi[2]);
    bool backs = true;
    for (int i = 0; i < 3; ++i)
        backs = backs && m.back[i][0] <= hi[1] + 0.002f && m.back[i][0] >= lo[1] - 0.002f && Near(m.back[i][1], lo[2], 0.008f);
    Check(backs, "%s: its back edges on the box's back (z %.4f)", g.name, lo[2]);
    Check(m.mouth < -0.02f && Near(m.mouth, g.lowestLip - m.top[1], 0.0001f) && g.lowestLip > lo[1],
          "%s: the well's lowest lip %.1f cm below its top, above its floor plate", g.name, -m.mouth * 100.0f);
    Check(g.rocked ? (m.rockIn > 0.45f && m.rockIn < 0.6f && !m.straight) : (m.rockIn == 0.0f && m.straight),
          "%s: %s (rockIn %.1f degrees)", g.name, g.rocked ? "rocked in about its hook" : "straight up the well", m.rockIn * 180.0f / 3.14159265f);
    const turnboltrows::Row* row = turnboltrows::For(g.body);
    Check(row != nullptr && row->frameBone == g.frameBone, "%s: its bolt turnbolt's (turnboltrows.h has body %u, frame bone %d)", g.name, g.body, g.frameBone);
}

void DumpChecks(const Gun& g) {
    meshdump::Mesh m;
    if (!meshdump::LoadDraw(g.dir, static_cast<int>(g.body), g.frameBone, {}, m, -1, 0, static_cast<int>(g.bodyStart))) {
        Skip((std::string(g.name) + ": its dump (" + g.dir + ") isn't here").c_str());
        return;
    }
    float worst = 0.0f, lo[3] = {1, 1, 1}, hi[3] = {-1, -1, -1};
    int n = 0;
    for (size_t i = 0; i < m.pos.size(); i += 3) {
        if (m.part[i / 3] != g.magBone)
            continue;
        ++n;
        for (int c = 0; c < 3; ++c) {
            const float own = m.pos[i + c] - g.seat[c];
            worst = std::fmax(worst, std::fmax(g.boxMin[c] - own, own - g.boxMax[c]));
            lo[c] = std::fmin(lo[c], own), hi[c] = std::fmax(hi[c], own);
        }
    }
    bool tight = n > 0;
    for (int c = 0; c < 3; ++c)
        tight = tight && Near(lo[c], g.boxMin[c], 0.0015f) && Near(hi[c], g.boxMax[c], 0.0015f);
    Check(n > 0 && worst <= 0.0015f && tight, "%s: its magazine's %d vertices fill the row's box from its seat (worst %.2f mm out)", g.name, n, worst * 1000.0f);
    const auto bones = meshdump::ReadAll(std::string(g.dir) + "\\mesh_" + std::to_string(g.body) + "_" + std::to_string(g.bodyStart) + "_bones.bin");
    if (bones.size() >= 48u * (std::max(g.frameBone, g.magBone) + 1)) {
        const float* b = reinterpret_cast<const float*>(bones.data());
        float s[12];
        BoneOnFrame(b + g.frameBone * 12, b + g.magBone * 12, s);
        Check(Near(s[3], g.seat[0], 0.0005f) && Near(s[7], g.seat[1], 0.0005f) && Near(s[11], g.seat[2], 0.0005f) && TurnOf(s) < 0.5f,
              "%s: its seat the dump's magazine bone (%.4f %.4f %.4f), unturned", g.name, s[3], s[7], s[11]);
    }
}

void RecordingChecks(const Gun& g) {
    std::vector<Record> rs;
    if (!LoadRecording(g.recording, g.body, g.bodyStart, std::max(g.frameBone, g.magBone), rs)) {
        Skip((std::string(g.name) + ": its reload (" + g.recording + ") isn't here").c_str());
        return;
    }
    const Record* end = nullptr;
    for (const Record& r : rs)
        if (!end || std::abs(r.ms - g.endMs) < std::abs(end->ms - g.endMs))
            end = &r;
    float s[12];
    BoneOnFrame(&end->bones[g.frameBone * 12], &end->bones[g.magBone * 12], s);
    Check(Near(s[3], g.seat[0], 0.001f) && Near(s[7], g.seat[1], 0.001f) && Near(s[11], g.seat[2], 0.001f),
          "%s: the fresh one home at %d ms on the row's seat (%.4f %.4f %.4f)", g.name, end->ms, s[3], s[7], s[11]);
    float most = 0.0f;
    for (const Record& r : rs)
        if (r.ms >= g.rockFrom && r.ms <= g.rockTo) {
            BoneOnFrame(&r.bones[g.frameBone * 12], &r.bones[g.magBone * 12], s);
            most = std::fmax(most, TurnOf(s));
        }
    Check(g.rocked ? most > 20.0f : most < 3.0f, "%s: going in (%d to %d ms) turned at most %.1f degrees: %s", g.name, g.rockFrom, g.rockTo, most,
          g.rocked ? "rocked" : "straight");
}
}  // namespace

int main() {
    const Gun m40{"M40A5", "build\\m40a5live", "build\\m40a5live\\m40a5_empty.bin", m40a5mprows::kMag, m40a5mprows::kBody, m40a5mprows::kBodyStart,
                  m40a5mprows::kFrameBone, m40a5mprows::kMagBone, m40a5mprows::kSeat, m40a5mprows::kBoxMin, m40a5mprows::kBoxMax, m40a5mprows::kLowestLip, 6100, 5550, 5850, true};
    const Gun sv{"SV-98", "build\\sv98live", "build\\sv98live\\sv98_empty.bin", sv98rows::kMag, sv98rows::kBody, sv98rows::kBodyStart, sv98rows::kFrameBone,
                 sv98rows::kMagBone, sv98rows::kSeat, sv98rows::kBoxMin, sv98rows::kBoxMax, sv98rows::kLowestLip, 6600, 6300, 6400, false};

    const Gun m98{"M98B", "build\\m98blive", "build\\m98blive\\m98b_partial.bin", m98brows::kMag, m98brows::kBody, m98brows::kBodyStart, m98brows::kFrameBone,
                  m98brows::kMagBone, m98brows::kMagRest, m98brows::kBoxMin, m98brows::kBoxMax, m98brows::kLowestLip, 6200, 5640, 5720, false};

    std::printf("1 their rows\n");
    RowChecks(m40);
    RowChecks(sv);
    RowChecks(m98);

    std::printf("2 skin.cpp and the bolt\n");
    const std::string skin = ReadAll("src/skin.cpp"), bolt = ReadAll("src/hands_turnbolt.inl");
    Check(Has(skin, "&kM40a5MpBones, m40a5mprows::kDepth, m40a5mprows::kSpreadRow, m40a5mprows::kShape, m40a5mprows::kBodyStart, m40a5mprows::kDepthFrame, m40a5mprows::kDepthStart, 0.0f, false, false, kOptInM40a5}") &&
              Has(skin, "&kSv98Bones, sv98rows::kDepth, sv98rows::kSpreadRow, sv98rows::kShape, sv98rows::kBodyStart, sv98rows::kDepthFrame, sv98rows::kDepthStart, 0.0f, false, false, kOptInSv98}") &&
              Has(skin, "kOptInM40a5 == 23") && Has(skin, "kOptInSv98 == 24") && togetherpolicy::ServerTriedRow(23) && togetherpolicy::ServerTriedRow(24),
          "their kHeldKinds rows, together mode only on our server (opt-ins 23 and 24)");
    Check(Has(skin, ".roundsCount = m40a5mprows::kRoundsCount") && Has(skin, ".roundsCount = sv98rows::kRoundsCount") && Has(skin, "kM40a5MpBones{.gun = &m40a5mprows::kMag") &&
              Has(skin, "kSv98Bones{.gun = &sv98rows::kMag") && m40a5mprows::kDepthMag == m40a5mprows::kMagBone && sv98rows::kDepthMag == sv98rows::kMagBone &&
              m40a5mprows::kDepthRound == 4 && sv98rows::kDepthRound == 4,
          "their magazines' bones (the depth pass's the body's, its rounds 4) and their rounds drawn apart go with the magazine");
    Check(m40a5mprows::kSpreadRow == 36 && sv98rows::kSpreadRow == 37 && Has(skin, "m60rows::kSpreadRow + 1 == m40a5mprows::kSpreadRow") &&
              Has(skin, "sv98rows::kSpreadRow + 1 == type88rows::kSpreadRow") && Has(skin, "v == m40a5mprows::kSpeed || v == sv98rows::kSpeed") &&
              m40a5mprows::kSpeed == 490.0f && sv98rows::kSpeed == 520.0f,
          "their spread rows after the M60E4's, the Type 88's after them, at 490 and 520 m/s");
    Check(Has(bolt, "loaded > g_boltLoadedWas && g_seatedAt && now - g_seatedAt < kBoltSeatedByHandMs") && Has(bolt, "the chamber as it was (work the bolt)"),
          "a magazine seated by hand keeps the chamber as it was (no live round till the bolt is worked)");
    Check(Has(bolt, "} else if (loaded < g_boltLoadedWas && skin::MagazineOut()) {") &&
              bolt.find("loaded < g_boltLoadedWas && skin::MagazineOut()") < bolt.find("const bool fired = turnbolt::Fire();"),
          "the magazine out by hand is no shot: a live round chambered stays live through a reload with rounds left");
    const std::string hands = ReadAll("src/hands.cpp");
    const char* noDry = "const bool neverDry = magGun && (skin::HeldTurnBolt() || magGun->leverTravel <= 0.0f);";
    const size_t noDryAt = hands.find(noDry);
    Check(noDryAt != std::string::npos && hands.find("g_heldDry = false;", noDryAt) < noDryAt + std::strlen(noDry) + 60 && m40a5mprows::kMag.leverTravel <= 0.0f &&
              sv98rows::kMag.leverTravel <= 0.0f,
          "a turn bolt gun, and a row with no handle (these two, the bolt by hand on or off), never held dry by the lever's rule: it fires again after a "
          "reload by hand");
    const std::string mag = ReadAll("src/handmag.cpp");
    Check(Has(mag, "gun.leverTravel > 0.0f && !(gun.foreslide && (crossedGrip || g_slideOut))") && Has(mag, "if (gun.leverTravel > 0.0f && toLever < kLeverReachGrip"),
          "no handle to take on a gun with none (leverTravel 0): a fist at the frame's origin chambered a round on the sim bench before");

    Check(Has(skin, "&kM98bBones, m98brows::kDepth, m98brows::kSpreadRow, m98brows::kShape") || (Has(skin, "&kM98bBones, m98brows::kDepth, m98brows::kSpreadRow,\r\n") ||
              Has(skin, "&kM98bBones, m98brows::kDepth, m98brows::kSpreadRow,\n")),
          "the M98B's kHeldKinds row has its magazine's bones");
    Check(Has(skin, "kM98bBones{.gun = &m98brows::kMag") && Has(skin, ".roundsCount = m98brows::kRoundsCount") && m98brows::kMagByHand && m98brows::kBoltMeasured &&
              m98brows::kDepthRounds == 4 && togetherpolicy::ServerTriedRow(5) && m98brows::kMag.leverTravel <= 0.0f,
          "the M98B's magazine and its rounds go together, by hand with its bolt's, on our server by default (opt-in 5)");

    std::printf("3 the dumps\n");
    DumpChecks(m40);
    DumpChecks(sv);
    DumpChecks(m98);

    std::printf("4 the recordings\n");
    RecordingChecks(m40);
    RecordingChecks(sv);
    RecordingChecks(m98);

    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
