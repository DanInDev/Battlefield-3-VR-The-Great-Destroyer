// The guns whose magazine is a bone of their body, given their own rows from the game's own reloads (#72): the FAMAS, SCAR-L, MTAR-21 and M417, offline.
// Their rows (src/famasrows.h, scarlrows.h, mtar21rows.h, m417rows.h) against their live dumps and the game's own two reloads (build\\famaslive, scarllive,
// mtar21live, m417live: "dumpown" and "allrec" with each in hand on our server, 2026-12-23). Those checks SKIP without the files (never committed).
//   1  each row: its places agree (the top on the magazine's top, the grab on what hangs below the well, the hook ahead, the mouth)
//   2  skin.cpp: its kHeldKinds row together mode only, its scatter row; its learned row no longer shipped beside it
//   3  (the dumps) the magazine's vertices exactly in the row's box, the knob on the handle's own vertices, the muzzle at the frame's front
//   4  (the recordings) the seat, still and unturned; the handle's travel; the depth pass's magazine and frame bones
//   6  a handle with a notch that swings out as well (the G53's): where the game leaves it, and all of it by a hand
//   7  a bolt action's bolt (turnboltrows.h: the L96, the JNG-90): its rest, turn, travel and line the game's own cycle's
//   5  by a hand's grip (handmag): its fitted hand takes the seated magazine, a hand on the gun's front doesn't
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
#include "../src/famasrows.h"
#include "../src/gunshipped.h"
#include "../src/g53rows.h"
#include "../src/augrows.h"
#include "../src/qbzrows.h"
#include "../src/l86rows.h"
#include "../src/qburows.h"
#include "../src/sksrows.h"
#include "../src/pp19rows.h"
#include "../src/qbbrows.h"
#include "../src/mg36rows.h"
#include "../src/l96rows.h"
#include "../src/jngrows.h"
#include "../src/m5krows.h"
#include "../src/m417rows.h"
#include "../src/mtar21rows.h"
#include "../src/scarlrows.h"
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
    unsigned body, start, depth, depthStart;
    int frame, handle, mag, depthMag, depthRound, depthFrame;
    const float *seat, *boxMin, *boxMax, *knob, *muzzle;
    float travel, lip;
    size_t spread;
    float speed;
    int optIn;
    const float* front;
    unsigned rounds, roundsStart;  // its rounds drawn apart, 0 none
    int round;                     // or its top round's bone in the body, -1 none
    bool drawn;                    // its handle drawn by its own empty reload
};
#define ROW(ns, ident, name, optIn, ...)                                                                                                                  \
    Row{name, #ns, ident, "build\\" ident "live\\", &ns::kMag, ns::kBody, ns::kBodyStart, ns::kDepth, ns::kDepthStart, ns::kFrameBone, ns::kHandleBone,     \
        ns::kMagBone, ns::kDepthMag, ns::kDepthRound, ns::kDepthFrame, ns::kSeat, ns::kBoxMin, ns::kBoxMax, ns::kKnob, ns::kMuzzle, ns::kHandleTravel,    \
        ns::kLowestLip, ns::kSpreadRow, ns::kSpeed, optIn, ns::kLeftPalm, __VA_ARGS__}
const Row kRows[] = {ROW(famasrows, "famas", "FAMAS", 30, famasrows::kRoundsCount, famasrows::kRoundsStart, -1, true),
                     ROW(scarlrows, "scarl", "SCAR-L", 31, 0, 0, scarlrows::kRoundBone, true),
                     ROW(mtar21rows, "mtar21", "MTAR-21", 32, mtar21rows::kRoundsCount, mtar21rows::kRoundsStart, -1, true),
                     ROW(m417rows, "m417", "M417", 33, m417rows::kRoundsCount, m417rows::kRoundsStart, -1, false),
                     ROW(g53rows, "g53", "G53", 34, g53rows::kRoundsCount, g53rows::kRoundsStart, -1, true),
                     ROW(augrows, "aug", "AUG A3", 35, augrows::kRoundsCount, augrows::kRoundsStart, -1, false),
                     ROW(qbzrows, "qbz", "QBZ-95B", 36, qbzrows::kRoundsCount, qbzrows::kRoundsStart, -1, true),
                     ROW(l86rows, "l86", "L86A2", 37, 0, 0, -1, false),
                     ROW(qburows, "qbu", "QBU-88", 38, qburows::kRoundsCount, qburows::kRoundsStart, -1, true),
                     ROW(sksrows, "sks", "SKS", 39, 0, 0, -1, true),
                     ROW(pp19rows, "pp19", "PP-19", 40, 0, 0, -1, true),
                     ROW(qbbrows, "qbb", "QBB-95", 41, qbbrows::kRoundsCount, qbbrows::kRoundsStart, -1, true),
                     ROW(mg36rows, "mg36", "MG36", 42, mg36rows::kRoundsCount, mg36rows::kRoundsStart, -1, true),
                     ROW(l96rows, "l96", "L96", 43, 0, 0, -1, true),
                     ROW(jngrows, "jng", "JNG-90", 44, 0, 0, -1, true)};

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
    const float top = r.seat[1] + r.boxMax[1], bottom = r.seat[1] + r.boxMin[1], back = r.seat[2] + r.boxMin[2], front = r.seat[2] + r.boxMax[2];
    Check(Near(g.top[1], top, 0.001f) && Near(g.hook[1], top, 0.001f) && g.top[2] > back && g.top[2] < front && g.hook[2] > g.top[2] && g.hook[2] <= front + 0.001f,
          "its top and its hook on its magazine's top (y %.4f, the magazine's %.4f), the hook ahead", g.top[1], top);
    const float hang = (r.lip + bottom) * 0.5f;
    Check(Near(g.mouth, r.lip - g.top[1], 1e-5f) && r.lip < top && std::fabs(g.grab[1] - hang) < 0.01f && g.grab[2] > back && g.grab[2] < front,
          "its top leaves the well %.1f cm down, its grab at the middle of the %.1f cm that hang below", -g.mouth * 100, (r.lip - bottom) * 100);
    Check(g.hold && g.fingers && (g.leverHold != nullptr) == (g.leverTravel > 0.0f && g.leverNotch <= 0.0f) && !g.way && !g.belt && g.wellTurn == 0.0f, "its magazine's hand its own, a fitted hand on its handle too (a fist on one with a notch, none for a bolt)");
    // (One that's hooked in at the front: no button, as a paddle's.)
    if (g.rockIn > 0.0f)
        Check(!g.button && !g.noKnock && g.back[0][1] > back - 0.004f && g.back[0][1] < g.top[2] && Near(g.back[2][0], bottom, 0.012f), "rocked in %.0f degrees by a paddle, its back edge its own",
              g.rockIn * 57.29578f);
    else
        Check(g.noKnock && g.back[0][1] == 0.0f, "straight in and out: no back edge to knock it by");
    bool shipped = false;
    for (const gunshipped::Gun& s : gunshipped::kGuns)
        shipped = shipped || !std::strcmp(s.name, r.name);
    Check(!shipped, "its learned row not shipped beside this one");
}

void SourceOf(const Row& r, const std::string& skin) {
    const std::string ns = std::string(r.ns) + "::", N = std::string(1, static_cast<char>(std::toupper(r.ident[0]))) + (r.ident + 1);
    const auto has = [&](const std::string& s) { return skin.find(s) != std::string::npos; };
    Check(has("&k" + N + "Bones, " + ns + "kDepth, " + ns + "kSpreadRow, " + ns + "kShape, " + ns + "kBodyStart, " + ns + "kDepthFrame, " + ns + "kDepthStart, 0.0f, false, false, kOptIn" + N + "}") &&
              togetherpolicy::ServerTriedRow(r.optIn),
          "its kHeldKinds row together mode only (opt-in %d)", r.optIn);
    Check(has("},  // the " + std::string(r.name) + " (" + ns + "kSpreadRow)") && has("kGuns[" + ns + "kSpreadRow].speed == " + ns + "kSpeed"), "its own scatter row (%zu), at %.0f m/s", r.spread, r.speed);
}

// Its scatter row in skin.cpp against what the server read from the game with it in hand (gundata.txt, bfvr.sync gundata): every number the search
// matches to the bit but the two vaults, which gundata doesn't say. The M417's crouched and prone steps are its own (0.65 and 8), once missed.
void ScatterOf(const Row& r, const std::string& skin) {
    const std::string data = ReadAll(std::string(r.folder) + "gundata.txt");
    if (data.empty()) {
        Skip(std::string("no gundata.txt of the ") + r.name);
        return;
    }
    const size_t end = skin.find("},  // the " + std::string(r.name) + " (" + r.ns + "::kSpreadRow)"), from = skin.rfind("        {{", end);
    std::vector<float> have, want;
    for (size_t i = from; end != std::string::npos && i < end;) {
        if (std::strchr("-0123456789", skin[i])) {
            char* next = nullptr;
            have.push_back(std::strtof(skin.c_str() + i, &next));
            i = static_cast<size_t>(next - skin.c_str());
            i += skin[i] == 'f';
        } else {
            ++i;
        }
    }
    // (the place in gundata's line: a stance, then a name)
    const auto take = [&](const char* stance, const char* name, bool four) {
        const size_t s = data.find(stance), n = s == std::string::npos ? s : data.find(name, s);
        const char* at = n == std::string::npos ? "" : data.c_str() + n + std::strlen(name);
        for (int k = 0; k < (four ? 4 : 1); ++k) {
            char* next = nullptr;
            want.push_back(std::strtof(at, &next));
            at = *next == '/' ? next + 1 : next;
        }
    };
    take("stand noZoom", " base=", true), take("stand noZoom", " move=", true), take("stand noZoom", " jumping=", true), take("stand noZoom", " sprinting=", true);
    want.resize(24, -1.0f);  // the vaults
    for (const char* one : {" rec_max=", " rec_inc=", " horiz_min=", " horiz_max=", " horiz_max_amp=", " rec_dec="})
        take("stand noZoom", one, false);
    for (const char* stance : {"stand zoom", "crouch noZoom", "prone noZoom"})
        take(stance, " base=", true), take(stance, " move=", true);
    take("OK ", " speed=", false);
    int off = have.size() == want.size() ? 0 : 99;
    for (size_t i = 0; !off && i < want.size(); ++i)
        if (want[i] >= 0.0f || i >= 24)
            off += Near(have[i], want[i], 0.0001f) ? 0 : 1;
    Check(off == 0 && want.size() == 55, "its scatter row the game's own numbers (%zu of %zu, %d off; its vaults assumed)", have.size(), want.size(), off);
}

void DumpOf(const Row& r) {
    Raw body;
    const std::string pose = ReadAll(std::string(r.folder) + "mesh_" + std::to_string(r.body) + "_" + std::to_string(r.start) + "_bones.bin");
    if (!LoadRaw(r.folder, r.body, r.start, body) || pose.size() < 48u * (r.frame + 1)) {
        Skip(std::string("no dump of the ") + r.name + " in " + r.folder);
        return;
    }
    std::vector<float> bones(pose.size() / 4);
    std::memcpy(bones.data(), pose.data(), bones.size() * 4);
    float rest[12], lo[3] = {9, 9, 9}, hi[3] = {-9, -9, -9}, hLo[3] = {9, 9, 9}, hHi[3] = {-9, -9, -9}, front = -9.0f;
    BoneOnFrame(&bones[static_cast<size_t>(r.frame) * 12], &bones[static_cast<size_t>(r.handle) * 12], rest);
    for (size_t i = 0; i < body.bone.size(); ++i) {
        const float* p = &body.at[i * 3];
        if (body.bone[i] == r.frame)
            front = std::max(front, p[2]);
        for (int a = 0; a < 3 && body.bone[i] == r.mag; ++a)
            lo[a] = std::min(lo[a], p[a]), hi[a] = std::max(hi[a], p[a]);
        for (int a = 0; a < 3 && body.bone[i] == r.handle; ++a) {
            const float f = rest[a * 4] * p[0] + rest[a * 4 + 1] * p[1] + rest[a * 4 + 2] * p[2] + rest[a * 4 + 3];
            hLo[a] = std::min(hLo[a], f), hHi[a] = std::max(hHi[a], f);
        }
    }
    bool box = true, on = true;
    for (int a = 0; a < 3; ++a) {
        box = box && Near(lo[a], r.boxMin[a], 0.0003f) && Near(hi[a], r.boxMax[a], 0.0003f);
        on = on && r.knob[a] > hLo[a] - 0.002f && r.knob[a] < hHi[a] + 0.002f;
    }
    Check(box, "its magazine's own vertices exactly in the row's box (x %.4f to %.4f, y %.4f to %.4f, z %.4f to %.4f)", lo[0], hi[0], lo[1], hi[1], lo[2], hi[2]);
    Check(on, "its knob within its handle's own vertices (x %.4f to %.4f, y %.4f to %.4f, z %.4f to %.4f)", hLo[0], hHi[0], hLo[1], hHi[1], hLo[2], hHi[2]);
    Check(Near(front, r.muzzle[2], 0.002f), "its muzzle at the frame's front (z %.4f)", front);
}

void RecordingOf(const Row& r) {
    for (const char* which : {"_partial.bin", "_empty.bin"}) {
        const std::string path = std::string(r.folder) + r.ident + which;
        const std::vector<Record> body = Records(path, r.body, r.start, r.frame), depth = Records(path, r.depth, r.depthStart, r.depthFrame);
        if (body.empty() || depth.empty()) {
            Skip("no " + path);
            continue;
        }
        const auto bone = [](const Record& a, int k) { return &a.bones[static_cast<size_t>(k) * 12]; };
        float still[12], home[12];
        BoneOnFrame(bone(body[0], r.frame), bone(body[0], r.mag), still);
        BoneOnFrame(bone(body[0], r.frame), bone(body[0], r.handle), home);
        Check(Near(still[3], r.seat[0], 0.001f) && Near(still[7], r.seat[1], 0.001f) && Near(still[11], r.seat[2], 0.001f) && still[5] > 0.9999f, "%s its magazine seated at (%.4f %.4f %.4f), unturned",
              which, still[3], still[7], still[11]);
        // (A folding handle, the MG36's: how far it's drawn told by the bolt carrier, which it takes along; its own bone swings.)
        const bool folds = r.gun->leverSwing != 0.0f && r.gun->leverNotch <= 0.0f;
        const int drawnBone = folds ? mg36rows::kCarrierBone : r.handle;
        BoneOnFrame(bone(body[0], r.frame), bone(body[0], drawnBone), home);
        float swung = 0.0f, hingeOff = 0.0f;
        float travel = 0.0f, out = 0.0f, frameOff = 0.0f, magOff = 0.0f;
        int pairs = 0;
        for (const Record& b : body) {
            float m[12], h[12];
            BoneOnFrame(bone(b, r.frame), bone(b, r.mag), m);
            if (folds) {
                BoneOnFrame(bone(b, r.frame), bone(b, r.handle), h);
                const float turn = std::atan2(h[2], h[0]);
                swung = std::max(swung, turn);
                // (swung out whole, its bone stands where the row's hinge puts it, the carrier's draw taken off)
                if (Near(turn, r.gun->leverSwing, 0.002f)) {
                    float k[12];
                    BoneOnFrame(bone(b, r.frame), bone(b, drawnBone), k);
                    const float drawn = home[11] - k[11], arm = r.gun->leverPivot[1] - mg36rows::kHandleRest[2];
                    hingeOff = std::max({hingeOff, std::fabs(h[3] + arm), std::fabs(h[11] - (r.gun->leverPivot[1] - drawn))});
                }
            }
            BoneOnFrame(bone(b, r.frame), bone(b, drawnBone), h);
            travel = std::max(travel, home[11] - h[11]), out = std::max(out, still[7] - m[7]);
        }
        // (a frame's draws within the same millisecond; the first second, the gun still)
        for (size_t i = 0; i < body.size() && body[i].ms < 1000; ++i)
            if (const Record* d = At(depth, body[i].ms); d && d->ms == body[i].ms)
                ++pairs, frameOff = std::max(frameOff, Apart(bone(*d, r.depthFrame), bone(body[i], r.frame))), magOff = std::max(magOff, Apart(bone(*d, r.depthMag), bone(body[i], r.mag)));
        // How the fresh one stands as it comes up to the well, 5 to 9 cm under its seat (3 to 4.7 one hooked in only
        // 4.5 cm down, the QBB-95's drum, and one whose top is out of the well 3 cm down, the JNG-90's) in its last 0.6 s out of it: turned, bottom forward.
        const bool shallow = (r.gun->rockIn > 0.0f && r.gun->rockIn < 16.0f / 57.29578f) || (r.gun->rockIn <= 0.0f && r.gun->mouth > -0.03f);
        const float deep[2] = {shallow ? 0.03f : 0.05f, shallow ? 0.047f : 0.09f};
        int homeAt = 0;
        for (const Record& b : body) {
            float m[12];
            BoneOnFrame(bone(b, r.frame), bone(b, r.mag), m);
            if (still[7] - m[7] > 0.002f)
                homeAt = b.ms;
        }
        std::vector<float> turned;
        for (const Record& b : body) {
            float m[12];
            BoneOnFrame(bone(b, r.frame), bone(b, r.mag), m);
            if (b.ms > homeAt - 600 && b.ms <= homeAt && still[7] - m[7] > deep[0] && still[7] - m[7] < deep[1])
                turned.push_back(std::asin(std::clamp(m[6], -1.0f, 1.0f)) * 57.29578f);
        }
        std::sort(turned.begin(), turned.end());
        if (r.gun->rockIn > 0.0f)
            Check(!turned.empty() && Near(turned[turned.size() / 2], r.gun->rockIn * 57.29578f, 5.0f), "... the fresh one turned %.0f degrees as it comes up to the well (the row %.0f)",
                  turned.empty() ? 0.0f : turned[turned.size() / 2], r.gun->rockIn * 57.29578f);
        else
            Check(!turned.empty() && std::fabs(turned[turned.size() / 2]) < 14.0f, "... the fresh one %.0f degrees off straight as it comes up to the well", turned.empty() ? 99.0f : turned[turned.size() / 2]);
        Check(out > -r.gun->mouth, "... drawn %.1f cm down by the game's hand, past the well's %.1f", out * 100, -r.gun->mouth * 100);
        if (which[1] == 'e' && r.gun->leverNotch <= 0.0f)  // (a handle that swings out as well: NotchOf, by its knob)
            Check(r.drawn ? Near(travel, r.travel, 0.002f) : travel < 0.003f, "... its handle drawn %.2f cm by it (the row %.2f%s)", travel * 100, r.travel * 100, r.drawn ? "" : ", derived");
        if (folds && which[1] == 'e')
            Check(Near(swung, r.gun->leverSwing, 0.03f) && hingeOff < 0.003f, "... its handle swung out %.0f degrees by it about the row's hinge (%.1f mm off)", swung * 57.29578f, hingeOff * 1000);
        Check(pairs > 10 && frameOff < 0.004f && magOff < 0.004f, "... its depth pass's bone %d its frame and %d its magazine (%.1f and %.1f mm off, %d frames)", r.depthFrame, r.depthMag,
              frameOff * 1000, magOff * 1000, pairs);
    }
}
}  // namespace

// 7: a bolt action's row (turnboltrows.h) against the game's own cycle after a shot (<gun>_shot.bin) and its empty reload: the rest, how far up and back,
// and the bolt's bone lifted where the row's line has it, by turnbolt's own move.
void BoltOf(const Row& r, const turnboltrows::Row& bolt) {
    Check(bolt.frameBone == r.frame && bolt.boltBone == r.handle && r.gun->leverTravel <= 0.0f, "its bolt turnbolt's, no handle of handmag's");
    for (const char* which : {"_shot.bin", "_empty.bin"}) {
        const std::vector<Record> body = Records(std::string(r.folder) + r.ident + which, r.body, r.start, r.frame);
        if (body.empty()) {
            Skip(std::string("no ") + r.folder + r.ident + which);
            continue;
        }
        float most = 0.0f, back = 0.0f, off = 0.0f, rest = 0.0f;
        for (const Record& b : body) {
            float at[12], move[12];
            BoneOnFrame(&b.bones[static_cast<size_t>(r.frame) * 12], &b.bones[static_cast<size_t>(r.handle) * 12], at);
            const float lift = std::acos(std::clamp(at[0], -1.0f, 1.0f)), drawn = bolt.boltRest[2] - at[11];
            most = std::max(most, lift), back = std::max(back, drawn);
            turnbolt::BoltMove(bolt.gun, lift, drawn, move);
            const float* p = bolt.boltRest;
            for (int i = 0; i < 3; ++i)
                off = std::max(off, std::fabs(move[i * 4] * p[0] + move[i * 4 + 1] * p[1] + move[i * 4 + 2] * p[2] + move[i * 4 + 3] - at[i * 4 + 3]));
            if (lift < 0.001f && std::fabs(drawn) < 0.002f)
                rest = std::max(rest, std::fabs(at[3] - p[0]) + std::fabs(at[7] - p[1]));
        }
        Check(Near(most * 57.29578f, bolt.liftDegrees, 0.3f) && Near(back, bolt.travel, 0.001f) && off < 0.001f && rest < 0.0005f,
              "%s its bolt up %.1f degrees and back %.2f cm (the row %.1f and %.2f), on the row's line all the way (%.2f mm off)", which, most * 57.29578f, back * 100, bolt.liftDegrees, bolt.travel * 100, off * 1000);
    }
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
        float front[12];
        at(r.front[0], r.front[1], r.front[2], front);
        Check(Grabs(r, side, own) && !Grabs(r, side, front), "the %s hand's grip where its fitted hold has it takes the seated magazine; on the gun's front it doesn't",
              side ? "right" : "left");
        if (r.gun->nearer) {
            float onKnob[12];
            at(r.knob[0], r.knob[1], r.knob[2], onKnob);
            Check(!Grabs(r, side, onKnob), "... and the %s hand on its handle, above it, takes the handle, not the magazine", side ? "right" : "left");
        }
    }
}

// The G53's handle (gunfacts' HK notch and slap): its places against the game's own empty reload, then the whole of it by a hand: taken folded it swings
// out, is drawn back, lifted into its notch and stays there swung out, and a hand coming down on it sends it home.
void NotchOf(const Row& r) {
    if (r.gun->leverNotch <= 0.0f)
        return;
    const handmag::Gun& g = *r.gun;
    float knob[3];
    handmag::NotchKnob(g, knob);
    const std::vector<Record> body = Records(std::string(r.folder) + r.ident + "_empty.bin", r.body, r.start, r.frame);
    if (body.empty()) {
        Skip(std::string("no recording of the ") + r.name + "'s empty reload");
    } else {
        // Its knob in the handle's own space from its rest, then where the game has it while the magazine is changed.
        const auto handle = [&](const Record& a, float* out) { BoneOnFrame(&a.bones[static_cast<size_t>(r.frame) * 12], &a.bones[static_cast<size_t>(r.handle) * 12], out); };
        float home[12], held[12], own[3], at[3];
        handle(body[0], home);
        const Record* mid = &body[0];
        for (const Record& a : body)
            if (std::fabs(static_cast<double>(a.ms) - 4000.0) < std::fabs(static_cast<double>(mid->ms) - 4000.0))
                mid = &a;
        handle(*mid, held);
        for (int i = 0; i < 3; ++i)
            own[i] = home[i] * (g.lever[0] - home[3]) + home[4 + i] * (g.lever[1] - home[7]) + home[8 + i] * (g.lever[2] - home[11]);
        // How far back that knob is ever drawn, from where it swings out to.
        float farthest = 0.0f;
        for (const Record& a : body) {
            float h[12];
            handle(a, h);
            farthest = std::max(farthest, knob[2] + g.leverNotchBack - (h[8] * own[0] + h[9] * own[1] + h[10] * own[2] + h[11]));
        }
        Check(Near(farthest, g.leverTravel, 0.002f), "its knob drawn %.2f cm back by the game's hand from where it swings out to (the row %.2f)", farthest * 100, g.leverTravel * 100);
        for (int i = 0; i < 3; ++i)
            at[i] = held[i * 4] * own[0] + held[i * 4 + 1] * own[1] + held[i * 4 + 2] * own[2] + held[i * 4 + 3];
        const float off = std::sqrt((at[0] - knob[0]) * (at[0] - knob[0]) + (at[1] - knob[1]) * (at[1] - knob[1]) + (at[2] - knob[2]) * (at[2] - knob[2]));
        Check(off < 0.002f, "its knob in its notch where the game leaves it (%.4f %.4f %.4f, %.1f mm off)", at[0], at[1], at[2], off * 1000);
    }
    handmag::Clear();
    handmag::BeltReset();
    handmag::Frame f;
    f.dt = 1.0f / 72.0f;
    f.gunTracked = f.left = f.spare = f.handFree = true;
    const float pose[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f, 0.0f, 0.0f, 0.0f, 1.0f, 0.0f};
    std::memcpy(f.gunPose, pose, sizeof(pose));
    std::memcpy(f.glove, pose, sizeof(pose));
    std::memcpy(f.frontGrip, r.front, sizeof(f.frontGrip));
    f.gun = r.gun;
    const auto put = [&](float x, float y, float z) {
        f.glove[3] = x - kMiddle[0][0], f.glove[7] = y - kMiddle[0][1], f.glove[11] = z - kMiddle[0][2];
    };
    handmag::Result last;
    const auto run = [&](float x0, float y0, float z0, float x1, float y1, float z1, int frames) {
        bool charged = false;
        for (int i = 1; i <= frames; ++i) {
            const float k = static_cast<float>(i) / frames;
            put(x0 + (x1 - x0) * k, y0 + (y1 - y0) * k, z0 + (z1 - z0) * k);
            last = handmag::Update(f);
            charged = charged || last.charged;
        }
        return charged;
    };
    const float *k = g.lever, back = k[2] - g.leverTravel - 0.005f;
    run(k[0], k[1] + 0.2f, k[2], k[0], k[1], k[2], 20);
    f.trigger = 1.0f;
    run(k[0], k[1], k[2], k[0], k[1], k[2], 12);
    Check(Near(last.leverSwing, g.leverSwing, 1e-4f) && !last.leverHeld, "taken folded, it swings out %.1f degrees", last.leverSwing * 57.29578f);
    bool charged = run(k[0], k[1], k[2], k[0], k[1], back, 20);
    Check(Near(last.leverBack, g.leverTravel, 1e-4f), "... drawn %.1f cm back", last.leverBack * 100);
    charged |= run(k[0], k[1], back, k[0], k[1] + 0.035f, back, 10);
    f.trigger = 0.0f;
    charged |= run(k[0], k[1] + 0.035f, back, knob[0], knob[1] + 0.2f, knob[2], 30);
    charged |= run(knob[0], knob[1] + 0.2f, knob[2], knob[0], knob[1] + 0.2f, knob[2], 72);
    Check(!charged && last.leverHeld && Near(last.leverSwing, g.leverSwing, 1e-4f) && Near(last.leverNotch, g.leverNotch, 1e-4f) && Near(last.leverBack, g.leverNotchBack, 1e-4f),
          "... lifted into its notch it stays there a second later, swung out %.1f and turned up %.1f degrees, nothing chambered", last.leverSwing * 57.29578f, last.leverNotch * 57.29578f);
    charged = run(knob[0], knob[1] + 0.2f, knob[2], knob[0], knob[1], knob[2], 12);
    charged |= run(knob[0], knob[1], knob[2], knob[0], knob[1], knob[2], 30);
    Check(charged && !last.leverHeld && last.leverSwing < 1e-4f && last.leverNotch < 1e-4f && last.leverBack < 1e-4f, "... slapped down: home and folded, a round chambered");
    // Together mode's full stroke (#72, Frame::fullStroke): a pull to 70 % and let go chambers nothing, one to 90 % does; the campaign's half stroke as it was.
    const auto pull = [&](bool fullStroke, float part) {
        handmag::Clear();
        f.fullStroke = fullStroke;
        f.trigger = 0.0f;
        run(k[0], k[1] + 0.2f, k[2], k[0], k[1], k[2], 20);
        f.trigger = 1.0f;
        run(k[0], k[1], k[2], k[0], k[1], k[2], 12);
        bool c = run(k[0], k[1], k[2], k[0], k[1], k[2] - g.leverTravel * part, 20);
        f.trigger = 0.0f;
        return c | run(k[0], k[1], k[2] - g.leverTravel * part, k[0], k[1] + 0.2f, k[2] - g.leverTravel * part, 30);
    };
    const bool half = pull(false, 0.7f), shortOne = pull(true, 0.7f), full = pull(true, 0.9f), little = pull(false, 0.4f);
    Check(half && !shortOne && full && !little, "a pull to 70 %%: the campaign %d, together %d; to 90 %% together %d; to 40 %% the campaign %d", half, shortOne, full, little);
    f.fullStroke = false;
    // Held open on its stop (the SVD's 11.31 of 13.54 cm, the M1911's 4.09 of 4.56, the 93R's 3.61 of 4.57): the last bit alone, at least a centimetre.
    using handmag::FullPull;
    Check(Near(FullPull(0.1354f, 0.1131f), 0.01f, 1e-4f) && Near(FullPull(0.0456f, 0.0409f), 0.01f, 1e-5f) && Near(FullPull(0.0457f, 0.0361f), 0.01f, 1e-5f) &&
              Near(FullPull(0.10f, 0.0f), 0.085f, 1e-5f) && Near(FullPull(0.10f, 0.05f), 0.035f, 1e-5f),
          "off its stop: the SVD %.1f cm, home %.1f of 10 cm", FullPull(0.1354f, 0.1131f) * 100, FullPull(0.10f, 0.0f) * 100);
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
            SourceOf(r, skin), ScatterOf(r, skin);
        std::printf(" 3 its dump\n");
        DumpOf(r);
        std::printf(" 4 the game's own reloads\n");
        RecordingOf(r);
        std::printf(" 5 by a hand's grip\n");
        ByHand(r);
        NotchOf(r);
        if (const turnboltrows::Row* bolt = turnboltrows::For(r.body)) {
            std::printf(" 7 its bolt\n");
            BoltOf(r, *bolt);
        }
    }
    // The M5K's magazine is a mesh of its own (ownmagtest's); its handle and its notch are the G53's kind, without the swing.
    std::printf("the M5K's handle\n");
    Row m5k{};
    m5k.name = "M5K", m5k.ident = "m5k", m5k.folder = "build\\m5klive\\", m5k.gun = &m5krows::kMag, m5k.body = m5krows::kBody, m5k.start = m5krows::kBodyStart;
    m5k.frame = m5krows::kFrameBone, m5k.handle = m5krows::kHandleBone, m5k.front = m5krows::kLeftPalm;
    NotchOf(m5k);
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
