// The MK3A1, offline: its rows (src/mk3a1rows.h), its reload by hand through handmag.cpp (its front grip slid forward lets the drum go and stays out till a
// fresh one is in; once more, a round chambered: handmag::Gun::foreslide), and against its live dump and the game's own two reloads (build\mk3a1live: "dumpown"
// and "allrec" on our server, 2026-12-23; SKIPPED without them, never committed).
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/mk3a1rows.h"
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
        if (head[0] == static_cast<int>(mk3a1rows::kBody) && head[3] == static_cast<int>(mk3a1rows::kBodyStart) && n > mk3a1rows::kFrameBone)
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
    using namespace mk3a1rows;
    std::printf("1 its rows\n");
    const float lo[3] = {kDrumAt[0] + kBoxMin[0], kDrumAt[1] + kBoxMin[1], kDrumAt[2] + kBoxMin[2]}, hi[3] = {kDrumAt[0] + kBoxMax[0], kDrumAt[1] + kBoxMax[1], kDrumAt[2] + kBoxMax[2]};
    Check(Near(kMag.top[1], hi[1], 0.0005f) && Near(kMag.top[2], (lo[2] + hi[2]) / 2, 0.001f) && Near(kMag.hook[2], hi[2], 0.001f) && kMag.grab[1] < lo[1] && kMag.grab[1] > lo[1] - 0.05f &&
              Near(kMag.top[1] + kMag.mouth, kLowestLip, 0.0001f) && kMag.straight && !kMag.button && kMag.rockIn == 0.0f,
          "its drum straight down out of its plates, %.1f cm to clear them, the hand's middle %.1f cm under it; no button", -kMag.mouth * 100, (lo[1] - kMag.grab[1]) * 100);
    Check(kMag.foreslide && kMag.leverTravel == kGripTravel && kMag.leverHold == magposes::kMk3a1LeverHold && kMag.hold == magposes::kMk3a1Hold, "its front grip the handle, slid forward %.1f cm",
          kGripTravel * 100);
    const float fall = std::atan2(kRearSight[1] - kFrontSight[1], kFrontSight[2] - kRearSight[2]) * 57.29578f;
    Check(Near(fall, kUp, 0.01f) && Near(kSights[1], kFrontSight[1] - std::tan(kUp / 57.29578f) * (kMuzzle[2] - kFrontSight[2]), 0.0002f), "its aim along its own sights: %.2f degrees below z", fall);

    std::printf("2 skin.cpp\n");
    std::string skin = ReadAll("src/skin.cpp");
    skin.erase(std::remove(skin.begin(), skin.end(), '\r'), skin.end());
    Check(skin.find("&kMk3a1Bones, mk3a1rows::kDepth, mk3a1rows::kSpreadRow, mk3a1rows::kShape, mk3a1rows::kBodyStart, mk3a1rows::kDepthFrame, mk3a1rows::kDepthStart, 0.0f, false, false, "
                    "kOptInMk3a1}") != std::string::npos &&
              togetherpolicy::ServerTriedRow(50) && skin.find("kOptInMk3a1 = kOptInLsat + 1") != std::string::npos,
          "its kHeldKinds row, together mode only (its opt-in, 50, tried on our server)");
    Check(skin.find("bone[i * 4 + 3] -= (gun.foreslide ? -back : back) * pose[i * 4 + 2];") != std::string::npos, "a front grip slid out is drawn forward, every other handle back");

    std::printf("3 the reload by hand (handmag)\n");
    {
        // The gun unturned at the origin; the left hand's middle put where asked (handmag.cpp's kHandInGlove).
        constexpr float kMiddle[3] = {0.5363f, 1.0976f, 0.2092f};
        const float unit[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        handmag::Frame f;
        f.dt = 1.0f / 72.0f;
        f.gunTracked = f.left = f.spare = f.handFree = true;
        std::memcpy(f.gunPose, unit, sizeof(unit));
        std::memcpy(f.glove, unit, sizeof(unit));
        std::memcpy(f.frontGrip, kGripAt, sizeof(f.frontGrip));
        f.gun = &kMag;
        const auto put = [&](float dy, float dz) {
            f.glove[3] = kGripAt[0] - kMiddle[0], f.glove[7] = kGripAt[1] + dy - kMiddle[1], f.glove[11] = kGripAt[2] + dz - kMiddle[2];
        };
        struct Seen {
            int taken = 0, drops = 0, homes = 0, charged = 0, let = 0;
            float back = 0.0f;
            bool held = false;
        };
        const auto run = [&](float z0, float z1, int frames) {
            Seen s;
            for (int i = 1; i <= frames; ++i) {
                put(0.0f, z0 + (z1 - z0) * i / frames);
                const handmag::Result r = handmag::Update(f);
                s.taken += r.leverTaken, s.drops += r.slideDrop, s.homes += r.slideHome, s.charged += r.charged, s.let += r.leverLet, s.back = r.leverBack, s.held = r.leverHeld;
                if (r.slideDrop)
                    f.wellEmpty = true, f.slideDrops = false;
            }
            return s;
        };
        handmag::Clear();
        f.slideDrops = true;
        run(0, 0, 3);
        f.squeeze = 1.0f;
        Seen s = run(0, 0.06f, 20);
        Check(!s.taken && !s.drops && s.back == 0.0f, "a squeeze on it is the front hold: it doesn't slide, the drum stays");
        f.squeeze = 0.0f;
        run(0, 0, 3);
        f.trigger = 1.0f;
        s = run(0, 0, 2);
        const bool taken = s.taken == 1;
        s = run(0, -0.05f, 10);
        Check(taken && s.back == 0.0f && !s.drops, "the trigger takes it; pulled back it stays home");
        s = run(-0.05f, 0.035f, 10);
        Check(s.back > 0.03f && !s.drops, "slid forward %.1f cm: not enough, the drum stays", s.back * 100);
        s = run(0.035f, 0.05f, 6);
        Check(s.drops == 1 && s.held && Near(s.back, kGripTravel, 0.0001f), "slid all the way: the drum let go of, once, the gun not firing");
        f.trigger = 0.0f;
        s = run(0.05f, 0.05f, 60);
        Check(!s.charged && !s.let && !s.homes && s.held && Near(s.back, kGripTravel, 0.0001f), "let go of, it stays out with the drum gone");
        f.trigger = 1.0f;
        s = run(0.05f, 0.05f, 4);
        f.trigger = 0.0f;
        run(0.05f, 0.05f, 2);
        Check(!s.taken, "it isn't taken where it rests out");
        f.wellEmpty = false;
        s = run(0, 0, 30);
        Check(s.homes == 1 && !s.held && s.back == 0.0f && !s.charged, "a fresh drum in: home by itself, nothing chambered yet");
        f.trigger = 1.0f;
        run(0, 0, 2);
        s = run(0, 0.05f, 10);
        const bool stays = !s.drops && s.back > 0.045f;
        f.trigger = 0.0f;
        s = run(0.05f, 0.05f, 30);
        Check(stays && s.charged == 1 && s.back == 0.0f, "slid once more with the chamber empty: the drum stays, a round chambered, home by itself");
        handmag::Clear();
    }

    std::printf("4 the dump\n");
    meshdump::Mesh mesh;
    if (!meshdump::LoadDraw("build\\mk3a1live", static_cast<int>(kBody), kFrameBone, {}, mesh, -1, 0, static_cast<int>(kBodyStart))) {
        Skip("its dump (build\\mk3a1live\\mesh_14562_0_*) isn't here");
    } else {
        float worst = 0.0f, front = -1.0f, plate = 1.0f, post = -1.0f;
        for (size_t i = 0; i < mesh.pos.size(); i += 3) {
            const float* p = &mesh.pos[i];
            const int part = mesh.part[i / 3];
            if (part == kShroudBone)
                front = std::fmax(front, p[2]);
            else if (part == kDrumBone)
                for (int c = 0; c < 3; ++c)
                    worst = std::fmax(worst, std::fmax(lo[c] - p[c], p[c] - hi[c]));
            else if (part == kFrameBone && p[2] > 0.1f && p[2] < 0.1075f)
                plate = std::fmin(plate, p[1]);
            if (part == kFrameBone && p[2] > 0.55f && p[2] < 0.56f && std::fabs(p[0]) < 0.0005f)
                post = std::fmax(post, p[1]);
        }
        Check(worst <= 0.0005f, "its drum's vertices inside the row's box (worst %.2f mm out)", worst * 1000);
        Check(Near(front, kMuzzle[2], 0.001f) && Near(plate, kLowestLip, 0.001f) && Near(post, kFrontSight[1], 0.0005f), "the muzzle (%.4f), its back plate's lowest edge (%.4f), its front post's tip (%.4f)",
              front, plate, post);
    }

    std::printf("5 the recording\n");
    for (const char* which : {"empty", "partial"}) {
        std::vector<Record> body;
        if (!LoadRecording((std::string("build/mk3a1live/mk3a1_") + which + ".bin").c_str(), body)) {
            Skip("no build/mk3a1live recording");
            continue;
        }
        float most = 0.0f, side = 0.0f, straight = 0.0f, rest = 0.0f;
        int out = 0, dropAt = 0, homeAt = 0, strokes = 0;
        bool isOut = false;
        float home[12];
        BoneOnFrame(&body[0].bones[kFrameBone * 12], &body[0].bones[kGripBone * 12], home);
        for (const Record& r : body) {
            float grip[12], drum[12];
            BoneOnFrame(&r.bones[kFrameBone * 12], &r.bones[kGripBone * 12], grip);
            BoneOnFrame(&r.bones[kFrameBone * 12], &r.bones[kDrumBone * 12], drum);
            const float slid = grip[11] - home[11], down = kDrumAt[1] - drum[7];
            most = std::fmax(most, slid), side = std::fmax(side, std::fabs(grip[3] - home[3]) + std::fabs(grip[7] - home[7]));
            if (slid > 0.04f && !isOut)
                isOut = true, ++strokes, out = out ? out : r.ms;
            if (slid < 0.005f)
                isOut = false, homeAt = homeAt || !out ? homeAt : r.ms;
            if (down > 0.005f && !dropAt)
                dropAt = r.ms;
            if (dropAt && down < 0.36f && r.ms < 3010)
                straight = std::fmax(straight, std::fabs(drum[3]) + std::fabs(drum[11] - kDrumAt[2]));
            if (r.ms < 2000)
                rest = std::fmax(rest, std::fabs(drum[3] - kDrumAt[0]) + std::fabs(down) + std::fabs(drum[11] - kDrumAt[2]));
        }
        Check(Near(most, kGripTravel, 0.001f) && side < 0.001f && strokes == (which[0] == 'e' ? 2 : 1), "%s: the grip %.2f cm forward along the gun, %d strokes", which, most * 100, strokes);
        Check(rest < 0.0005f && dropAt > out && dropAt < homeAt && straight < 0.002f, "%s: the drum at its seat, then straight down from %.2f s, the grip out from %.2f to %.2f s", which, dropAt / 1000.0f,
              out / 1000.0f, homeAt / 1000.0f);
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
