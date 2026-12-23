// The DAO-12's rows (src/dao12rows.h, #77), offline: its shells one by one through the gate at its drum's back, the way in turned to the side
// (shellload::Gun::keyYaw), its own hand on a shell. Against its live dump and the game's own reload (build\dao12live: weapon.txt "dumpown" and "allrec"
// with it in hand on our server, 2026-12-23), skipped without them (the game's: never committed).
//   1  the way: straight in at its end, its nose at the gate at its start, always forward
//   2  a scripted hand, each hand in turn: a shell from the belly, to the gate, pushed: home once, by the way; a full drum: a knock; never from the left side,
//      never with the nose backwards
//   3  the empty drum (locked, as the count has it) takes one from the right all the same: no ejection port here
//   4  (the dump, the recording) the shell's own ends, the body's front, the way against the game's nine loads, the hand against the game's own
//   5  skin.cpp's rows: together mode only, no bolt, the M1014's scatter
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/dao12rows.h"
#include "../src/shellposes.h"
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
std::string ReadText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()), out;
    for (char c : s)
        if (c != '\r')
            out += c;
    return out;
}
void Mul(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
void Inverse(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
    for (int i = 0; i < 3; ++i)
        r[i * 4 + 3] = -(r[i * 4] * m[3] + r[i * 4 + 1] * m[7] + r[i * 4 + 2] * m[11]);
    std::memcpy(out, r, sizeof(r));
}
void At(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
float Gap(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}
constexpr float kId[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
const shellload::Gun& kGun = dao12rows::kShells;

struct Run {
    bool took = false, entered = false, knock = false, pulledOut = false, caught = false;
    int loaded = 0;
    float worst = 0.0f;  // the drawn shell's base off the way while on it
    float palmTop = -1.0f, palmIn = 1.0f, turned = 0.0f;  // the drawn glove's palm while on it: its highest, its nearest to the gun's middle, and its turn off the hand's
};
// A shell taken at the belly by the hand `side` and carried to `offset` off the way's start, turned as it lies there (or about, backwards), then pushed
// along the way's line. The gun, the head and the room are one space.
Run Load(int side, const float* offset, bool backwards, bool full, bool locked, float roll = 0.0f) {
    Run run;
    shellload::Clear();
    shellload::SetHold(shellposes::kShellInGlove, shellposes::kFingers);
    shellload::Frame f;
    f.dt = 1.0f / 72.0f;
    f.active = true, f.gun = &kGun, f.gunTracked = true, f.gunHand = 1 - side, f.haveBody = true;
    std::memcpy(f.gunPose, kId, sizeof(kId));
    std::memcpy(f.headPose, kId, sizeof(kId));
    f.neck[1] = 5.0f;  // (the belly far off: only forceBelly takes one)
    f.canLoad = !full, f.tubeFull = full, f.portOpen = locked, f.locked = locked;
    const float length = shellload::PathLength(kGun);
    for (int n = 0; n < 160; ++n) {
        const float push = n < 40 ? -0.10f : -0.10f + 0.0025f * static_cast<float>(n - 40);
        float shell[12];
        shellload::ShellOnPath(kGun, std::fmin(std::fmax(push, 0.0f), length), shell);
        for (int i = 0; i < 3; ++i)
            shell[i * 4 + 3] += offset[i];
        if (push < 0.0f) {  // back along its own line from the start
            shell[3] += shell[2] * push, shell[7] += shell[6] * push, shell[11] += shell[10] * push;
        }
        if (backwards) {
            const float about[12] = {-1, 0, 0, 2 * kGun.baseOnBone[0], 0, 1, 0, 0, 0, 0, -1, kGun.baseOnBone[2] + kGun.noseOnBone[2]};
            Mul(shell, about, shell);
        }
        shellload::RollShell(kGun, roll, shell);
        shellload::HandIn& h = f.hand[side];
        h.tracked = true;
        shellload::GloveFor(side, shell, h.glove);
        h.forceBelly = n < 20;
        h.squeeze = n < 5 ? 0.0f : 1.0f;
        const shellload::Result r = shellload::Update(f);
        run.took = run.took || r.took;
        run.entered = run.entered || r.entered;
        run.knock = run.knock || r.fullKnock;
        run.pulledOut = run.pulledOut || r.pulledOut;
        run.caught = run.caught || r.caught;
        run.loaded += r.loaded ? 1 : 0;
        if (r.lineShell) {
            float base[3], best = 1.0f;
            At(r.shellOnGun, kGun.baseOnBone, base);
            for (int k = 0; k <= 100; ++k) {
                float on[12], p[3];
                shellload::ShellOnPath(kGun, length * static_cast<float>(k) / 100.0f, on);
                At(on, kGun.baseOnBone, p);
                best = std::fmin(best, Gap(base, p));
            }
            run.worst = std::fmax(run.worst, best);
            const float palm[3] = {side ? -0.537f : 0.537f, 1.098f, 0.207f};
            float at[3], back[12], lean[12];
            At(r.gloveOnGun, palm, at);
            run.palmTop = std::fmax(run.palmTop, at[1]), run.palmIn = std::fmin(run.palmIn, std::fabs(at[0]));
            Inverse(h.glove, back);
            Mul(back, r.gloveOnGun, lean);
            if (!run.caught)  // (past the catch the shell runs on ahead of the hand, straightening)
                run.turned = std::fmax(run.turned, std::acos(std::fmin(1.0f, (lean[0] + lean[5] + lean[10] - 1.0f) * 0.5f)) * 57.29578f);
        }
    }
    return run;
}

struct Rec {
    int ms = 0, rounds = 0;
    std::vector<float> body, shell, glove;
};
std::vector<Rec> ReadRec(const std::string& path) {
    std::ifstream in(path, std::ios::binary);
    std::string d((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
    std::vector<Rec> out;
    int serial = -1, first = 0;
    bool any = false;
    for (size_t o = 0; o + 32 <= d.size();) {
        int h[8];
        std::memcpy(h, d.data() + o, sizeof(h));
        o += 32;
        if (h[7] <= 0 || h[7] > 4096 || o + 48u * h[7] > d.size())
            break;
        if (!any)
            first = h[6], any = true;
        if (h[1] != serial || out.empty()) {
            serial = h[1];
            out.emplace_back();
            out.back().ms = h[6] - first, out.back().rounds = h[4];
        }
        std::vector<float>* to = h[0] == 14559 && h[3] == 0 ? &out.back().body : h[0] == 450 && h[3] == 14559 ? &out.back().shell
                                 : h[0] == 13755 && h[3] == 15051 ? &out.back().glove : nullptr;
        if (to && to->empty()) {
            to->resize(12u * h[7]);
            std::memcpy(to->data(), d.data() + o, 48u * h[7]);
        }
        o += 48u * h[7];
    }
    return out;
}
}  // namespace

int main(int argc, char** argv) {
    const std::string build = argc > 1 ? argv[1] : "build", live = build + "\\dao12live\\";
    const float length = shellload::PathLength(kGun);
    {
        float start[12], end[12], nose[3], base[3];
        shellload::ShellOnPath(kGun, 0.0f, start);
        shellload::ShellOnPath(kGun, length, end);
        At(start, kGun.noseOnBone, nose);
        At(end, kGun.baseOnBone, base);
        bool forward = true;
        for (int k = 1; k < kGun.keys; ++k)
            forward = forward && kGun.keyBase[k][2] > kGun.keyBase[k - 1][2] && kGun.keyYaw[k] <= kGun.keyYaw[k - 1];
        Check(std::fabs(nose[2] - 0.375f) < 0.004f && std::fabs(start[2] - 0.5f) < 0.001f && start[10] > 0.86f, "1  its nose at the drum's back (z %.3f), turned %.1f degrees in", nose[2],
              std::asin(start[2]) * 57.29578f);
        Check(forward && std::fabs(end[10] - 1.0f) < 1e-5f && Gap(base, kGun.keyBase[kGun.keys - 1]) < 1e-5f && length > 0.07f && length < 0.08f,
              "1  forward all the way, straight at its end (%.1f cm)", length * 100.0f);
    }
    const float none[3] = {}, off[3] = {-0.02f, 0.015f, 0.0f}, left[3] = {0.12f, 0.0f, 0.0f};
    for (int side = 0; side < 2; ++side) {
        const char* who = side ? "right" : "left";
        const Run a = Load(side, none, false, false, false);
        Check(a.took && a.entered && a.loaded == 1 && !a.pulledOut && a.worst < 0.002f, "2  the %s hand: taken, in at the gate, home once (%d), on the way within %.1f mm", who, a.loaded,
              a.worst * 1000.0f);
        // (The receiver over the gate: x within 3.2 cm of the middle, down to y 0. A right hand as fitted is outside it, a left one from under is below it.)
        const float roll = side ? 0.0f : shellload::kFromUnder;
        const Run u = Load(side, none, false, false, false, roll);
        Check(u.loaded == 1 && u.turned < 12.0f && (u.palmTop < -0.03f || u.palmIn > 0.06f),
              "2  the %s hand %s: home once (%d), its own turn kept to the catch (within %.1f degrees), clear of the receiver (palm up to y %.3f, %.3f from the middle)", who,
              side ? "as the game's" : "from under", u.loaded, u.turned, u.palmTop, u.palmIn);
        const Run b = Load(side, off, false, false, false);
        Check(b.loaded == 1, "2  the %s hand 2.5 cm off: home once (%d)", who, b.loaded);
        const Run c = Load(side, none, false, true, false);
        Check(c.took && c.knock && c.loaded == 0 && !c.entered, "2  the %s hand, the drum full: a knock, none in", who);
        const Run d = Load(side, left, false, false, false);
        Check(!d.entered && d.loaded == 0, "2  the %s hand 12 cm to the gun's left: not in", who);
        const Run e = Load(side, none, true, false, false);
        Check(!e.entered && e.loaded == 0, "2  the %s hand, its nose backwards: not in", who);
        const Run g = Load(side, off, false, false, true);
        Check(g.loaded == 1, "3  the %s hand, the drum empty: in from the right all the same (%d)", who, g.loaded);
    }
    {
        std::ifstream vbIn(live + "mesh_450_14559_vb0.bin", std::ios::binary), bodyIn(live + "mesh_14559_0_vb0.bin", std::ios::binary);
        const std::vector<Rec> rec = ReadRec(live + "dao12_empty.bin");
        if (!vbIn || !bodyIn || rec.empty()) {
            ++g_skipped;
            std::printf("  SKIP  4  no dump or recording in %s\n", live.c_str());
        } else {
            // The way: from the game's nine loads, the shell's base while its nose is past the drum's back plane's near side and it is still drawn there.
            float worst = 0.0f, turned = 0.0f, hand = 0.0f, handTurned = 0.0f;
            int on = 0, held = 0, loads = 0, last = -1;
            constexpr float kFlip[12] = {-1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
            for (const Rec& r : rec) {
                if (r.body.size() < 36 || r.shell.size() < 12)
                    continue;
                float toGun[12], shell[12], base[3];
                Inverse(r.body.data() + 24, toGun);
                Mul(toGun, r.shell.data(), shell);
                At(shell, kGun.baseOnBone, base);
                if (r.ms > 5000 && r.ms < 10100 && base[0] < -0.0135f && base[2] > 0.3195f && base[1] > 0.03f) {
                    float best = 1.0f, bestTurn = 0.0f;
                    for (int k = 0; k <= 300; ++k) {
                        float p[3], way[12];
                        shellload::ShellOnPath(kGun, length * static_cast<float>(k) / 300.0f, way);
                        At(way, kGun.baseOnBone, p);
                        if (const float d = Gap(p, base); d < best) {
                            best = d;
                            bestTurn = std::acos(std::fmin(1.0f, way[2] * shell[2] + way[6] * shell[6] + way[10] * shell[10])) * 57.29578f;
                        }
                    }
                    worst = std::fmax(worst, best), turned = std::fmax(turned, bestTurn);
                    ++on;
                    if (last < 0 || r.ms - last > 300)
                        ++loads;
                    last = r.ms;
                }
                // The hand: the game's right palm (bone 32), mirrored onto the left's.
                if (r.ms >= 5016 && r.ms <= 5062 && r.glove.size() >= 33 * 12) {
                    float inverse[12], in[12], mirrored[3], want[3], flat[3];
                    Inverse(r.glove.data() + 32 * 12, inverse);
                    Mul(inverse, r.shell.data(), in);
                    At(in, kGun.baseOnBone, flat);
                    At(kFlip, flat, mirrored);
                    At(kGun.hold, kGun.baseOnBone, want);
                    hand = std::fmax(hand, Gap(mirrored, want));
                    const float dir = -in[2] * kGun.hold[2] + in[6] * kGun.hold[6] + in[10] * kGun.hold[10];
                    handTurned = std::fmax(handTurned, std::acos(std::fmin(1.0f, dir)) * 57.29578f);
                    ++held;
                }
            }
            Check(on > 40 && loads >= 7 && worst < 0.003f && turned < 4.0f, "4  the way against the game's own loads (%d, %d frames): within %.1f mm, %.1f degrees", loads, on, worst * 1000.0f,
                  turned);
            Check(held > 2 && hand < 0.005f && handTurned < 4.0f, "4  the hand on it: the game's own right hand's mirrored within %.1f mm, %.1f degrees (%d frames)", hand * 1000.0f, handTurned,
                  held);
        }
    }
    {
        const std::string skin = ReadText("src/skin.cpp");
        const auto has = [&](const char* what) { return skin.find(what) != std::string::npos; };
        Check(has("{dao12rows::kBody, &dao12rows::kShells, -1, -1, {0.0f, 0.0f, 0.0f}, dao12rows::kShellCount, dao12rows::kShellStart, dao12rows::kDepthShell},") &&
                  has("dao12rows::kDepthStart, 0.0f, false, false, kOptInDao12},") && has("if (tube->bolt >= 0 &&"),
              "5  its rows in skin.cpp: a tube gun with no bolt, together mode only");
        Check(togetherpolicy::ServerTriedRow(29) && !togetherpolicy::ServerTriedRow(30) && dao12rows::kSpreadRow == 12 &&
                  has("{1, 7, 0.6f, 15, 1.5f, 7, 0.6f, 15}, 300, 450},  // the M1014"),
              "5  its opt-in on the server, its scatter the M1014's row");
        Check(kGun.hold && kGun.fingers && kGun.portReach == 0.0f && kGun.releaseReach == 0.0f && kGun.handleReach == 0.0f && kGun.travel == 0.0f, "5  no port, release, handle or bolt");
    }
    std::printf("dao12test: %d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
