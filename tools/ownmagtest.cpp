// The guns whose magazine is a mesh of its own, there only while they carry their plain accessory: the USAS-12, the PDW-R, the PP-2000 and the M5K (#77), offline.
// Their rows (src/usas12rows.h, pdwrrows.h, pp2000rows.h) against their live dumps and the game's own two reloads (build\usas12live, pdwrlive, pp2000live:
// "dumpown" and "allrec" with each in hand on our server, 2026-12-23). Those checks SKIP without the files (the game's: never committed).
//   1  each row: its places agree (the top on the magazine's top, the grab within the hand's reach of it, the hook and the back on its edges, the mouth)
//   2  skin.cpp: each kHeldKinds row together mode only, its magazine its own draws and worked only while drawn (partRequired), its spread row
//   3  (the dumps) the magazine's vertices exactly in the row's box, the knob on the handle's own vertices, the muzzle at the frame's front
//   4  (the recordings) the seat, still: where the row has it, turned as the row's well; the handle's travel; the magazine leaving down the well's line; its
//      rounds and its depth pass's two bones on it
//   5  a hand's grip on it
//   6  its Extended Mag's (#78, the MP7's too): skin.cpp has it, its box is its dump's (build\extlive), the same shape as the regular one where the hand is,
//      a hand down to its foot takes it and not the regular one there; and which of the two the gun carries (src/magvariant.h)
#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/handmag.h"
#include "../src/m5krows.h"
#include "../src/magvariant.h"
#include "../src/mp7rows.h"
#include "../src/pdwrrows.h"
#include "../src/pp2000rows.h"
#include "../src/togetherpolicy.h"
#include "../src/usas12rows.h"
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
void Skip(const std::string& why) {
    ++g_skipped;
    std::printf("  SKIP  %s\n", why.c_str());
}
bool Near(float a, float b, float tol) { return std::fabs(a - b) <= tol; }
std::string ReadAll(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}

struct Row {
    const char *name, *ns, *ident, *folder;
    const handmag::Gun* gun;
    unsigned body, depth, depthStart, mag, magStart, rounds, roundsStart, magDepth, magDepthStart;
    int frame, handle, depthMag, depthRounds;
    const float *seat, *boxMin, *boxMax, *knob, *muzzle;
    float turn, travel, lip;
    size_t spread;
    float speed;
    int optIn;
    const float* front;
};
#define ROW(ns, ident, name, optIn)                                                                                                                       \
    Row{name, #ns, ident, "build\\" ident "live\\", &ns::kMag, ns::kBody, ns::kDepth, ns::kDepthStart, ns::kMagCount, ns::kMagStart, ns::kRoundsCount,      \
        ns::kRoundsStart, ns::kMagDepthCount, ns::kMagDepthStart, ns::kFrameBone, ns::kHandleBone, ns::kDepthMagBone, ns::kDepthRoundsBone, ns::kSeat,      \
        ns::kBoxMin, ns::kBoxMax, ns::kKnob, ns::kMuzzle, ns::kWellTurn, ns::kHandleTravel, ns::kLowestLip, ns::kSpreadRow, ns::kSpeed, optIn, ns::kLeftPalm}
const Row kRows[] = {ROW(usas12rows, "usas12", "USAS-12", 26), ROW(pdwrrows, "pdwr", "PDW-R", 27), ROW(pp2000rows, "pp2000", "PP-2000", 28), ROW(m5krows, "m5k", "M5K", 45)};

// The frame's place p on the well's frame (the frame turned by turn about x), and back.
void ToWell(float turn, const float* p, float* out) {
    const float c = std::cos(turn), s = std::sin(turn);
    out[0] = p[0], out[1] = c * p[1] + s * p[2], out[2] = -s * p[1] + c * p[2];
}

struct Record {
    int ms;
    std::vector<float> bones;
};
std::vector<Record> Records(const std::string& path, unsigned count, unsigned start, int most) {
    std::vector<Record> out;
    FILE* f = nullptr;
    if (fopen_s(&f, path.c_str(), "rb") || !f)
        return out;
    int head[8];
    std::vector<float> b;
    while (fread(head, 4, 8, f) == 8 && head[7] > 0 && head[7] <= 256) {
        b.resize(static_cast<size_t>(head[7]) * 12);
        if (fread(b.data(), 48, head[7], f) != static_cast<size_t>(head[7]))
            break;
        if (head[0] == static_cast<int>(count) && head[3] == static_cast<int>(start) && head[7] > most)
            out.push_back({head[6], b});
    }
    fclose(f);
    return out;
}
void BoneOnFrame(const float* fr, const float* m, float* out) {
    for (int c = 0; c < 4; ++c) {
        const float d[3] = {m[c] - (c == 3 ? fr[3] : 0.0f), m[4 + c] - (c == 3 ? fr[7] : 0.0f), m[8 + c] - (c == 3 ? fr[11] : 0.0f)};
        for (int r = 0; r < 3; ++r)
            out[r * 4 + c] = fr[0 + r] * d[0] + fr[4 + r] * d[1] + fr[8 + r] * d[2];
    }
}
// The record of rs nearest in time to ms (the game draws a frame's parts within the same millisecond or two, twice: both eyes).
const Record* At(const std::vector<Record>& rs, int ms) {
    const auto it = std::lower_bound(rs.begin(), rs.end(), ms, [](const Record& r, int t) { return r.ms < t; });
    if (it == rs.end())
        return rs.empty() ? nullptr : &rs.back();
    return it != rs.begin() && ms - (it - 1)->ms < it->ms - ms ? &*(it - 1) : &*it;
}
float Apart(const float* a, const float* b) { return std::sqrt((a[3] - b[3]) * (a[3] - b[3]) + (a[7] - b[7]) * (a[7] - b[7]) + (a[11] - b[11]) * (a[11] - b[11])); }

// A dump's own vertices (as they lie in the buffer, before any bone) and each one's first bone.
struct Raw {
    std::vector<float> at;
    std::vector<int> bone;
};
bool LoadRaw(const std::string& dir, unsigned count, unsigned start, Raw& out) {
    const std::string base = dir + "mesh_" + std::to_string(count) + "_" + std::to_string(start) + "_", text = ReadAll(base + "dump.txt"), vb = ReadAll(base + "vb0.bin"),
                      ib = ReadAll(base + "ib.bin");
    const size_t strideAt = text.find("vb 0 stride ");
    if (strideAt == std::string::npos || vb.empty() || ib.size() < (static_cast<size_t>(start) + count) * 2)
        return false;
    int stride = 0, offset = 0;
    if (sscanf_s(text.c_str() + strideAt, "vb 0 stride %d offset %d", &stride, &offset) != 2 || stride < 16)
        return false;
    std::vector<uint16_t> index(count);
    std::memcpy(index.data(), ib.data() + static_cast<size_t>(start) * 2, static_cast<size_t>(count) * 2);
    std::sort(index.begin(), index.end());
    index.erase(std::unique(index.begin(), index.end()), index.end());
    for (const uint16_t i : index) {
        const size_t o = static_cast<size_t>(offset) + static_cast<size_t>(i) * stride;
        if (o + 16 > vb.size())
            return false;
        uint16_t half[3];
        std::memcpy(half, vb.data() + o, 6);
        for (const uint16_t h : half) {  // (a half: no infinities or subnormals to speak of in a gun)
            const int e = (h >> 10) & 31;
            const float v = std::ldexp(static_cast<float>((h & 1023) + (e ? 1024 : 0)), (e ? e : 1) - 25);
            out.at.push_back(h & 0x8000 ? -v : v);
        }
        out.bone.push_back(static_cast<unsigned char>(vb[o + 8]));
    }
    return true;
}

void RowsOf(const Row& r) {
    const handmag::Gun& g = *r.gun;
    float seat[3];
    ToWell(r.turn, r.seat, seat);
    const float top = seat[1] + r.boxMax[1], bottom = seat[1] + r.boxMin[1], back = seat[2] + r.boxMin[2], front = seat[2] + r.boxMax[2];
    Check(Near(g.top[1], top, 0.001f) && Near(g.hook[1], top, 0.001f) && g.top[2] > back && g.top[2] < front && g.hook[2] > g.top[2] && g.hook[2] <= front + 0.001f,
          "its top and its hook on its magazine's top (y %.4f, the magazine's %.4f), the hook ahead", g.top[1], top);
    Check(g.back[0][0] > g.back[1][0] && g.back[1][0] > g.back[2][0] && g.back[0][0] < top && g.back[2][0] > bottom && g.back[0][1] >= back - 0.001f && g.back[2][1] >= back - 0.001f &&
              g.back[0][1] < g.top[2] && g.back[2][1] < g.top[2],
          "its back edge down its magazine (y %.4f to %.4f, the magazine to %.4f)", g.back[0][0], g.back[2][0], bottom);
    Check(Near(g.mouth, r.lip - g.top[1], 1e-5f) && r.lip < top && r.lip > bottom && bottom < r.lip - 0.015f,
          "its top leaves the well %.1f cm down, %.1f cm of it hanging below", -g.mouth * 100, (r.lip - bottom) * 100);
    // (handmag takes a hand within 9 cm of the grab: the fitted hand's own middle and the hanging part's must both be)
    const float hang = (r.lip + bottom) * 0.5f;
    Check(g.grab[1] < r.lip && g.grab[1] > bottom - 0.05f && std::fabs(g.grab[1] - hang) < 0.075f && g.grab[2] > back && g.grab[2] < front,
          "its grab on what hangs below the well or the hand under it (y %.4f, the hanging part's middle %.4f)", g.grab[1], hang);
    Check(g.hold && g.fingers && (g.leverHold ? g.leverFingers != nullptr : g.leverNotch > 0.0f) && g.button && g.noKnock && !g.boltCatch && !g.way && !g.belt && g.rockIn == 0.0f && Near(g.wellTurn, r.turn, 1e-6f),
          "a button's magazine, straight in, its well turned %.2f degrees, its hands its own (a handle with a notch, the M5K's, a fist's), no hold-open", r.turn * 180.0f / 3.14159265f);
}

void SourceOf(const Row& r, const std::string& skin) {
    const std::string ns = std::string(r.ns) + "::", N = std::string(1, static_cast<char>(std::toupper(r.ident[0]))) + (r.ident + 1);
    const auto has = [&](const std::string& s) { return skin.find(s) != std::string::npos; };
    Check(has("&k" + N + "Bones, " + ns + "kDepth, " + ns + "kSpreadRow, " + ns + "kShape, " + ns + "kBodyStart, -1, " + ns + "kDepthStart, 0.0f, false, false, kOptIn" + N + "}") &&
              togetherpolicy::ServerTriedRow(r.optIn),
          "its kHeldKinds row together mode only (opt-in %d), its depth pass from its own start", r.optIn);
    const size_t at = skin.find("constexpr HeldMagBones k" + N + "Bones{.gun = &" + ns + "kMag, .colour = -1,");
    const std::string bones = at == std::string::npos ? std::string() : skin.substr(at, skin.find("};", at) - at);
    Check(bones.find(".partCount = " + ns + "kMagCount") != std::string::npos && bones.find(".partDepthCount = " + ns + "kMagDepthCount") != std::string::npos &&
              bones.find(".roundsCount = " + ns + "kRoundsCount") != std::string::npos && bones.find(".partRequired = true") != std::string::npos &&
              bones.find(".lever = " + ns + "kHandleBone") != std::string::npos,
          "its magazine its own draws, worked only while they are drawn (partRequired)");
    Check(has("},  // the " + std::string(r.name) + " (" + ns + "kSpreadRow)") && has("kGuns[" + ns + "kSpreadRow].speed == " + ns + "kSpeed"), "its own scatter row (%zu), at %.0f m/s", r.spread, r.speed);
}

void DumpOf(const Row& r) {
    Raw mag, body;
    if (!LoadRaw(r.folder, r.mag, r.magStart, mag) || !LoadRaw(r.folder, r.body, 0, body)) {
        Skip(std::string("no dump of the ") + r.name + " in " + r.folder);
        return;
    }
    float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9};
    for (size_t i = 0; i < mag.at.size(); ++i)
        lo[i % 3] = std::min(lo[i % 3], mag.at[i]), hi[i % 3] = std::max(hi[i % 3], mag.at[i]);
    bool box = true, one = true;
    for (int a = 0; a < 3; ++a)
        box = box && Near(lo[a], r.boxMin[a], 0.0003f) && Near(hi[a], r.boxMax[a], 0.0003f);
    for (const int b : mag.bone)
        one = one && b == 0;
    Check(box && one, "its magazine's own vertices exactly in the row's box, all on its bone 0 (%zu of them)", mag.bone.size());
    const std::string pose = ReadAll(std::string(r.folder) + "mesh_" + std::to_string(r.body) + "_0_bones.bin");
    if (pose.size() < 48u * (std::max(r.frame, r.handle) + 1)) {
        Skip("no palette of its body's dump");
        return;
    }
    std::vector<float> bones(pose.size() / 4);
    std::memcpy(bones.data(), pose.data(), bones.size() * 4);
    float rest[12], hLo[3] = {9, 9, 9}, hHi[3] = {-9, -9, -9}, front = -9.0f;
    BoneOnFrame(&bones[static_cast<size_t>(r.frame) * 12], &bones[static_cast<size_t>(r.handle) * 12], rest);
    for (size_t i = 0; i < body.bone.size(); ++i) {
        const float* p = &body.at[i * 3];
        if (body.bone[i] == r.frame)
            front = std::max(front, p[2]);
        if (body.bone[i] != r.handle)
            continue;
        const float f[3] = {rest[0] * p[0] + rest[1] * p[1] + rest[2] * p[2] + rest[3], rest[4] * p[0] + rest[5] * p[1] + rest[6] * p[2] + rest[7],
                            rest[8] * p[0] + rest[9] * p[1] + rest[10] * p[2] + rest[11]};
        float at[3];
        ToWell(r.turn, f, at);
        for (int a = 0; a < 3; ++a)
            hLo[a] = std::min(hLo[a], at[a]), hHi[a] = std::max(hHi[a], at[a]);
    }
    bool on = true;
    for (int a = 0; a < 3; ++a)
        on = on && r.knob[a] > hLo[a] - 0.002f && r.knob[a] < hHi[a] + 0.002f;
    Check(on, "its knob on its handle's own vertices (x %.4f to %.4f, y %.4f to %.4f, z %.4f to %.4f on the well's frame)", hLo[0], hHi[0], hLo[1], hHi[1], hLo[2], hHi[2]);
    Check(Near(front, r.muzzle[2], 0.002f), "its muzzle at the frame's front (z %.4f)", front);
}

void RecordingOf(const Row& r) {
    const std::string path = std::string(r.folder) + r.ident + "_empty.bin";
    const std::vector<Record> body = Records(path, r.body, 0, std::max(r.frame, r.handle)), mag = Records(path, r.mag, r.magStart, 0), rounds = Records(path, r.rounds, r.roundsStart, 0),
                              depth = Records(path, r.magDepth, r.magDepthStart, 1);
    if (body.empty() || mag.empty()) {
        Skip("no " + path);
        return;
    }
    // The body's and the magazine's records go in the same order, one of each an eye: the i-th with the i-th while their counts agree.
    const size_t n = std::min(body.size(), mag.size());
    float still[12], handleRest[12];
    BoneOnFrame(&body[0].bones[static_cast<size_t>(r.frame) * 12], mag[0].bones.data(), still);
    BoneOnFrame(&body[0].bones[static_cast<size_t>(r.frame) * 12], &body[0].bones[static_cast<size_t>(r.handle) * 12], handleRest);
    const float c = std::cos(r.turn), s = std::sin(r.turn);
    Check(Near(still[3], r.seat[0], 0.001f) && Near(still[7], r.seat[1], 0.001f) && Near(still[11], r.seat[2], 0.001f) && Near(still[5], c, 0.001f) && Near(still[9], s, 0.001f),
          "its magazine seated at (%.4f %.4f %.4f), turned (y on the frame %.4f %.4f)", still[3], still[7], still[11], still[5], still[9]);
    float travel = 0.0f, off = 0.0f, side = 0.0f;
    int leaves = -1;
    for (size_t i = 0; i < n; ++i) {
        float m[12], h[12];
        const float* fr = &body[i].bones[static_cast<size_t>(r.frame) * 12];
        BoneOnFrame(fr, mag[i].bones.data(), m);
        BoneOnFrame(fr, &body[i].bones[static_cast<size_t>(r.handle) * 12], h);
        travel = std::max(travel, handleRest[11] - h[11]);
        // (2 cm out; the M5K's tips 11 degrees about its front as it starts down, its bone going back first: 4 cm out)
        if (leaves < 0 && Apart(m, still) > (r.gun->leverNotch > 0.0f ? 0.04f : 0.02f) && std::abs(body[i].ms - mag[i].ms) <= 40) {
            leaves = body[i].ms;
            const float d[3] = {m[3] - still[3], m[7] - still[7], m[11] - still[11]};
            float w[3];
            ToWell(r.turn, d, w);
            off = -w[1], side = std::sqrt(w[0] * w[0] + w[2] * w[2]);
        }
    }
    if (r.gun->leverNotch <= 0.0f)  // (a handle turned up into a notch moves its bone further than its knob: boxmagtest's NotchOf, by the knob)
        Check(Near(travel, r.travel, 0.002f), "its handle drawn %.2f cm by the game's hand (the row %.2f)", travel * 100, r.travel * 100);
    Check(leaves > 0 && off > 0.015f && side < off * 0.45f, "its magazine leaves down its well's line (%d ms: %.1f cm down, %.1f cm aside)", leaves, off * 100, side * 100);
    const Record *q = At(rounds, mag[0].ms), *d = At(depth, mag[0].ms);
    if (!q || !d) {
        Skip("its rounds or its depth pass aren't in the recording");
        return;
    }
    float roundsAt[12], depthMag[12], depthRounds[12];
    const float* fr = &body[0].bones[static_cast<size_t>(r.frame) * 12];
    BoneOnFrame(fr, q->bones.data(), roundsAt);
    BoneOnFrame(fr, &d->bones[static_cast<size_t>(r.depthMag) * 12], depthMag);
    BoneOnFrame(fr, &d->bones[static_cast<size_t>(std::max(r.depthRounds, 0)) * 12], depthRounds);  // (-1: on the magazine's own)
    Check(Apart(depthMag, still) < 0.004f && Apart(depthRounds, roundsAt) < 0.004f,
          "its depth pass's bone %d the magazine's and %d its rounds' (%.1f and %.1f mm off)", r.depthMag, r.depthRounds, Apart(depthMag, still) * 1000, Apart(depthRounds, roundsAt) * 1000);
}
}  // namespace

// 6: the long magazine of its Extended Mag.
struct Long {
    const char *name, *ns, *folder;
    const handmag::Gun *own, *gun;
    unsigned mag, start, longMag, longStart;
    const float *boxMin, *boxMax, *longMin, *longMax;
};
#define LONG(ns, name, folder, gun) \
    Long{name, #ns, folder, &ns::kMag, gun, ns::kMagCount, ns::kMagStart, ns::kExtMagCount, ns::kExtMagStart, ns::kBoxMin, ns::kBoxMax, ns::kExtBoxMin, ns::kExtBoxMax}
const Long kLongs[] = {LONG(usas12rows, "USAS-12", "build\\usas12live\\", &usas12rows::kExtMag), LONG(pdwrrows, "PDW-R", "build\\pdwrlive\\", &pdwrrows::kExtMag),
                       LONG(m5krows, "M5K", "build\\m5klive\\", &m5krows::kExtMag)};
void LongOf(const Long& l, const std::string& skin) {
    std::printf("the %s's long one\n", l.name);
    const std::string ns = std::string(l.ns) + "::";
    Check(skin.find(".altPartCount = " + ns + "kExtMagCount, .altPartStart = " + ns + "kExtMagStart,") != std::string::npos && skin.find(".altGun = &" + ns + "kExtMag,") != std::string::npos &&
              skin.find(".altBoxMin = " + ns + "kExtBoxMin, .altBoxMax = " + ns + "kExtBoxMax") != std::string::npos,
          "skin.cpp draws it with the gun and gives it to the hand");
    const float more = l.boxMin[1] - l.longMin[1];
    Check(more > 0.05f && more < 0.10f && Near(l.gun->longer, more, 1e-5f) && Near(l.longMax[1], l.boxMax[1], 0.0002f) && l.gun->hold == l.own->hold &&
              Near(l.gun->mouth, l.own->mouth, 1e-6f) && Near(l.gun->grab[1], l.own->grab[1], 1e-6f) && l.own->longer == 0.0f,
          "the regular one's top, well and hand, %.1f cm longer", more * 100);
    Raw own, lng;
    if (!LoadRaw(l.folder, l.mag, l.start, own) || !LoadRaw("build\\extlive\\", l.longMag, l.longStart, lng)) {
        Skip(std::string("no dump of the ") + l.name + "'s two magazines");
        return;
    }
    float lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9};
    for (size_t i = 0; i < lng.at.size(); ++i)
        lo[i % 3] = std::min(lo[i % 3], lng.at[i]), hi[i % 3] = std::max(hi[i % 3], lng.at[i]);
    bool box = true;
    for (int a = 0; a < 3; ++a)
        box = box && Near(lo[a], l.longMin[a], 0.0003f) && Near(hi[a], l.longMax[a], 0.0003f);
    Check(box, "its own vertices exactly in its box (%zu of them)", lng.bone.size());
    // (as thick as the regular one within a millimetre: the hand fitted round that one fits it)
    Check(Near(l.longMax[0] - l.longMin[0], l.boxMax[0] - l.boxMin[0], 0.001f), "as thick as the regular one (%.1f and %.1f mm)", (l.longMax[0] - l.longMin[0]) * 1000,
          (l.boxMax[0] - l.boxMin[0]) * 1000);
}
void WhichOf() {
    using magvariant::InGun;
    using magvariant::Which;
    std::printf("which magazine the gun carries\n");
    Check(InGun(9000, 0, 0) == Which::kNone && InGun(9000, 8990, 0) == Which::kRegular && InGun(9000, 0, 8990) == Which::kLong, "none drawn yet, the regular one, the long one");
    Check(InGun(9000, 7000, 0) == Which::kRegular && InGun(9000, 6999, 0) == Which::kNone && InGun(9000, 6999, 8990) == Which::kLong && InGun(9000, 8990, 6999) == Which::kRegular,
          "a magazine drawn over 2 s ago isn't the gun's");
    Check(InGun(9000, 8900, 8990) == Which::kNone, "both within 2 s (changed a moment ago): neither is worked");
}

// 5: the magazine by a hand's grip (handmag): its own fitted hand on the seated one takes it, whichever way its palm is; a hand on its front, or up on the
// grip round the magazine (the PP-2000's), palm up or in, doesn't. The gun unturned at the origin of the well's frame.
constexpr float kMiddle[2][3] = {{0.5363f, 1.0976f, 0.2092f}, {-0.5363f, 1.0976f, 0.2092f}};  // handmag.cpp's kHandInGlove
bool Grabs(const Row& r, int side, const float* glove) {
    handmag::Clear();
    handmag::Frame f;
    f.dt = 1.0f / 72.0f;
    f.gunTracked = f.left = f.spare = true;
    const float pose[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    std::memcpy(f.gunPose, pose, sizeof(pose));
    std::memcpy(f.frontGrip, r.front, sizeof(f.frontGrip));
    f.side = side;
    handmag::Update(f);
    f.gun = r.gun;
    std::memcpy(f.glove, glove, sizeof(f.glove));
    handmag::Update(f);
    f.squeeze = 1.0f;
    return handmag::Update(f).grabbed;
}
void ByHand(const Row& r) {
    for (int side = 0; side < 2; ++side) {
        float hold[12], own[12];
        handmag::HoldFor(*r.gun, hold, side);
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                own[i * 4 + j] = hold[j * 4 + i];
            own[i * 4 + 3] = -(hold[i] * hold[3] + hold[4 + i] * hold[7] + hold[8 + i] * hold[11]);
        }
        // The same hand, its middle at a place on the gun.
        const auto at = [&](float x, float y, float z, float* out) {
            std::memcpy(out, own, sizeof(own));
            const float to[3] = {x, y, z};
            for (int i = 0; i < 3; ++i)
                out[i * 4 + 3] = to[i] - (own[i * 4] * kMiddle[side][0] + own[i * 4 + 1] * kMiddle[side][1] + own[i * 4 + 2] * kMiddle[side][2]);
        };
        float front[12], grip[12];
        at(r.front[0], r.front[1], r.front[2], front);
        at(r.gun->grab[0], r.gun->grab[1] + 0.03f, r.gun->grab[2], grip);
        Check(Grabs(r, side, own) && !Grabs(r, side, front), "the %s hand's grip where its fitted hold has it takes the seated magazine; on the gun's front it doesn't",
              side ? "right" : "left");
        if (r.gun->inGrip)
            Check(!Grabs(r, side, grip), "... nor 3 cm up on the grip round it");
        for (const Long& l : kLongs)
            if (l.own == r.gun) {
                Row other = r;
                other.gun = l.gun;
                // 9.5 cm under the middle of the regular one's: on the long one, off the regular one.
                float foot[12], below[12];
                at(r.gun->grab[0], r.gun->grab[1] - 0.095f, r.gun->grab[2], foot);
                at(r.gun->grab[0], r.gun->grab[1] - l.gun->longer - 0.095f, r.gun->grab[2], below);
                Check(Grabs(other, side, own) && Grabs(other, side, foot) && !Grabs(r, side, foot) && !Grabs(other, side, below) && !Grabs(other, side, front),
                      "the long one taken there too, and at its foot 9.5 cm down (the regular one not), not below that");
            }
    }
}

// The MP7's: held by its floor plate, so its long one's hand is the regular one's moved down the grip's rake with the plate.
void LongMp7(const std::string& skin) {
    std::printf("the MP7's long one\n");
    using namespace mp7rows;
    Check(skin.find(".altGun = &mp7rows::kExtMag,") != std::string::npos && kExtMag.inGrip && kExtMag.fingers == kMag.fingers, "skin.cpp gives it to the hand, held as the regular one");
    // Where each hold has the hand's middle on the frame: from its magazine's own plate the same way.
    const auto middle = [](const handmag::Gun& gun, float* out) {
        float h[12];
        handmag::HoldFor(gun, h, 0);
        for (int i = 0; i < 3; ++i)
            out[i] = h[i] * (kMiddle[0][0] - h[3]) + h[4 + i] * (kMiddle[0][1] - h[7]) + h[8 + i] * (kMiddle[0][2] - h[11]);
    };
    float own[3], lng[3];
    middle(kMag, own), middle(kExtMag, lng);
    const float down = std::sqrt((lng[1] - own[1]) * (lng[1] - own[1]) + (lng[2] - own[2]) * (lng[2] - own[2]));
    Check(Near(down, 0.0742f, 0.0002f) && lng[1] < own[1] - 0.07f && lng[2] > own[2] + 0.015f && Near(lng[0], own[0], 1e-5f), "its hand %.1f cm further down the rake, as its plate is", down * 100);
    for (int side = 0; side < 2; ++side) {
        Row regular = kRows[0], extended = kRows[0];
        regular.gun = &kMag, extended.gun = &kExtMag;
        const auto glove = [&](const handmag::Gun& gun, float lower, float* out) {
            float hold[12];
            handmag::HoldFor(gun, hold, side);
            for (int i = 0; i < 3; ++i) {
                for (int j = 0; j < 3; ++j)
                    out[i * 4 + j] = hold[j * 4 + i];
                out[i * 4 + 3] = -(hold[i] * hold[3] + hold[4 + i] * hold[7] + hold[8 + i] * hold[11]) - (i == 1 ? lower : 0.0f);
            }
        };
        float atRegular[12], atLong[12], above[12];
        glove(kMag, 0.0f, atRegular), glove(kExtMag, 0.0f, atLong), glove(kMag, -0.06f, above);
        Check(Grabs(regular, side, atRegular) && !Grabs(regular, side, atLong) && Grabs(extended, side, atLong) && Grabs(extended, side, atRegular) && !Grabs(extended, side, above),
              "the %s hand takes it under its own plate and at the grip's foot, not up on the grip; the regular one not that far down", side ? "right" : "left");
    }
}

int main() {
    const std::string skin = ReadAll("src/skin.cpp");
    for (const Row& r : kRows) {
        std::printf("the %s\n 1 its rows\n", r.name);
        RowsOf(r);
        std::printf(" 2 skin.cpp\n");
        if (skin.empty())
            Skip("no src/skin.cpp here");
        else
            SourceOf(r, skin);
        std::printf(" 3 its dump\n");
        DumpOf(r);
        std::printf(" 4 the game's own empty reload\n");
        RecordingOf(r);
        std::printf(" 5 by a hand's grip\n");
        ByHand(r);
    }
    for (const Long& l : kLongs)
        LongOf(l, skin);
    LongMp7(skin);
    WhichOf();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
