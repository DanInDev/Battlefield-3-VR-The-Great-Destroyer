// The M9 (multiplayer), offline: skin.cpp's rows for it (src/m9rows.h) against its live dump (build\m9live: mesh_11970_0_*, the bench of
// 2026-12-18: "dumpown 11970 0" with it in hand on our server) and the M1911's rig (src/m1911rows.h). The dump's checks SKIP without it (the game's
// mesh: never committed); the rest run everywhere.
//   1  the rig: its trigger and slide at rest where the M1911's are, its magazine at the train M9's seat, the well turned as the M1911's
//   2  its magazine on the well's frame: the box in its own space put through the seat is the row's top, base and middle, its hook ahead of its top
//   3  its by-hand row (handmag::Gun) is its own places on the M1911's hands, its slide's travel and stop the rig's
//   4  skin.cpp: its row in kHeldKinds together mode only (kOptInM9, togetherpolicy::ServerTriedRow), its magazine bones its own
//   5  (the dump) the magazine's vertices on the well's frame inside the row's box to 0.5 mm, and the slide's front at the muzzle's z less 1 cm
//   6  the MP-443 and the Glock 18 (mp443rows.h, glock18rows.h, their dumps build\mp443live and glock18live), the same way: the magazine's top,
//      base and middle the box's through the seat, its mouth inside the grip, the by-hand row its own places on the M1911's hands, their kHeldKinds
//      rows together mode only (opt-ins 13 and 14); the dumps' magazines inside the boxes, the sights on the slide's top, the muzzle at the gun's front
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/glock18rows.h"
#include "../src/m93rrows.h"
#include "../src/m9rows.h"
#include "../src/mp443rows.h"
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
// The well's frame: the frame turned by the seat (16 degrees about x).
void ToWell(float y, float z, float& wy, float& wz) {
    const float c = 0.96137f, s = 0.27524f;
    wy = c * y + s * z, wz = -s * y + c * z;
}
// A pistol's rows as the M9's (section 6).
struct Pistol {
    const char* name;
    const char* dump;
    unsigned body;
    int frame, mag, slide;
    const float *magAt, *boxMin, *boxMax, *top, *base, *middle, *hook, *sights, *muzzle;
    float mouth;
    const handmag::Gun* gun;
    const float* hold;  // its carry's table: the M1911's itself, or that moved to a longer magazine's floorplate
};
void CheckPistol(const Pistol& p) {
    std::printf("6 the %s\n", p.name);
    float sy, sz;
    ToWell(p.magAt[1], p.magAt[2], sy, sz);
    const float lowY = p.boxMin[1] + sy, highY = p.boxMax[1] + sy, lowZ = p.boxMin[2] + sz, highZ = p.boxMax[2] + sz;
    Check(Near(p.top[1], highY, 0.0005f) && Near(p.base[1], lowY, 0.0005f) && Near(p.middle[1], (lowY + highY) / 2, 0.0005f) &&
              Near(p.top[2], (lowZ + highZ) / 2, 0.0005f) && p.hook[2] > p.top[2] && p.hook[2] < highZ,
          "its magazine's top %.4f, base %.4f, middle and hook from its box through the seat", p.top[1], p.base[1]);
    Check(p.mouth < -(highY - lowY) * 0.7f && p.mouth > -(highY - lowY), "its top leaves the well %.1f cm down of its %.1f cm", -p.mouth * 100,
          (highY - lowY) * 100);
    Check(p.gun->top[1] == p.top[1] && p.gun->base[1] == p.base[1] && p.gun->button && p.gun->boltCatch && p.gun->hold == p.hold &&
              p.gun->wellTurn == m1911rows::kWellTurn,
          "its by-hand row: its own places on the M1911's hands and well");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw(p.dump, p.body, p.frame, {}, m, -1, p.body, 0)) {
        Skip("its dump not here");
        return;
    }
    float worst = 0.0f, slideTop = -1.0f, front = -1.0f;
    for (size_t i = 0; i < m.pos.size(); i += 3) {
        const int part = m.part[i / 3];
        if (part == p.slide)
            slideTop = std::fmax(slideTop, m.pos[i + 1]);
        if (part == p.frame || part == p.slide)
            front = std::fmax(front, m.pos[i + 2]);
        if (part != p.mag)
            continue;
        float wy, wz;
        ToWell(m.pos[i + 1], m.pos[i + 2], wy, wz);
        worst = std::fmax(worst, std::fmax(std::fmax(lowY - wy, wy - highY), std::fmax(lowZ - wz, wz - highZ)));
        worst = std::fmax(worst, std::fmax(p.boxMin[0] - m.pos[i], m.pos[i] - p.boxMax[0]));
    }
    Check(worst <= 0.0005f, "its magazine's vertices inside the row's box on the well (worst %.2f mm out)", worst * 1000);
    // (The 93R's sight row is the game's own zoomed line, 0.7 mm over its slide; every other's is the slide's top.)
    const float over = std::strcmp(p.name, "93R") == 0 ? 0.0008f : 0.0005f;
    Check(p.sights[1] - slideTop < over && p.sights[1] - slideTop > -0.0005f && p.muzzle[1] < slideTop && p.muzzle[2] <= front + 0.0005f && p.muzzle[2] > front - 0.005f,
          "its sights on the slide's top %.4f, its muzzle at the gun's front %.4f (row %.4f)", slideTop, front, p.muzzle[2]);
}
#define PISTOL(ns, label, dir, hold)                                                                                                                  \
    Pistol { label, dir, ns::kBody, ns::kFrameBone, ns::kMagBone, ns::kSlideBone, ns::kMagAt, ns::kMagBoxMin, ns::kMagBoxMax, ns::kMagTop,    \
             ns::kMagBase, ns::kMagMiddle, ns::kMagHook, ns::kSights, ns::kMuzzle, ns::kMagMouth, &ns::kMag, hold }
std::string ReadAll(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
}
}  // namespace

int main() {
    std::printf("1 the rig\n");
    Check(m9rows::kWellTurn == m1911rows::kWellTurn && m9rows::kSlideTravel == m1911rows::kSlideTravel && m9rows::kSlideLock == m1911rows::kSlideLock,
          "the well's turn and the slide's travel and lock are the M1911's");
    float seatY, seatZ;
    ToWell(m9rows::kMagAt[1], m9rows::kMagAt[2], seatY, seatZ);
    Check(Near(seatY, 0.1256f, 0.0005f) && Near(seatZ, -0.0616f, 0.0005f), "its seat on the well's frame (%.4f %.4f)", seatY, seatZ);

    std::printf("2 the magazine on the well\n");
    const float lowY = m9rows::kMagBoxMin[1] + seatY, highY = m9rows::kMagBoxMax[1] + seatY;
    const float lowZ = m9rows::kMagBoxMin[2] + seatZ, highZ = m9rows::kMagBoxMax[2] + seatZ, midZ = (lowZ + highZ) / 2;
    Check(Near(m9rows::kMagTop[1], highY, 0.0005f) && Near(m9rows::kMagBase[1], lowY, 0.0005f) && Near(m9rows::kMagMiddle[1], (lowY + highY) / 2, 0.0005f),
          "its top %.4f, base %.4f and middle are the box's (y %.4f to %.4f)", m9rows::kMagTop[1], m9rows::kMagBase[1], lowY, highY);
    Check(Near(m9rows::kMagTop[2], midZ, 0.0005f) && m9rows::kMagHook[2] > m9rows::kMagTop[2] && m9rows::kMagHook[2] < highZ,
          "its top on the box's middle z %.4f, its hook ahead of it within the box (%.4f < %.4f)", midZ, m9rows::kMagHook[2], highZ);
    Check(m9rows::kMagMouth < -(highY - lowY) * 0.8f && m9rows::kMagMouth > -(highY - lowY),
          "its top leaves the well %.1f cm down: most of its %.1f cm inside the grip", -m9rows::kMagMouth * 100, (highY - lowY) * 100);

    std::printf("3 by hand\n");
    const handmag::Gun& g = m9rows::kMag;
    Check(g.top[1] == m9rows::kMagTop[1] && g.base[1] == m9rows::kMagBase[1] && g.lever[2] == m9rows::kSlideRear[2] && g.button && g.noKnock && g.boltCatch &&
              g.hold == m1911rows::kMag.hold && g.leverHold == m1911rows::kMag.leverHold && g.pushHold == m1911rows::kMag.pushHold,
          "its own places on the M1911's hands: a button, no knock, the slide stop its catch");

    std::printf("4 skin.cpp\n");
    const std::string skin = ReadAll("src/skin.cpp");
    Check(skin.find("&kM9Bones, m9rows::kDepth, m9rows::kSpreadRow, m9rows::kShape, m9rows::kBodyStart, -1, 0, 0.0f, false, false, kOptInM9}") != std::string::npos &&
              skin.find("constexpr HeldMagBones kM9Bones{.gun = &m9rows::kMag") != std::string::npos,
          "its kHeldKinds row and its magazine bones");
    Check(togetherpolicy::ServerTriedRow(12) && skin.find("constexpr int kOptInM9 = kOptInP90 + 1,") != std::string::npos,
          "together mode only: its opt-in (12) tried on our server, no campaign word");

    std::printf("5 the dump\n");
    meshdump::Mesh m;
    if (!meshdump::LoadDraw("build\\m9live", m9rows::kBody, m9rows::kFrameBone, {}, m, -1, m9rows::kBody, m9rows::kBodyStart)) {
        Skip("build\\m9live (the M9's dump) not here");
    } else {
        float worst = 0.0f, slideFront = -1.0f;
        for (size_t i = 0; i < m.pos.size(); i += 3) {
            if (m.part[i / 3] == m9rows::kSlideBone)
                slideFront = std::fmax(slideFront, m.pos[i + 2]);
            if (m.part[i / 3] != m9rows::kMagBone)
                continue;
            float wy, wz;
            ToWell(m.pos[i + 1], m.pos[i + 2], wy, wz);
            worst = std::fmax(worst, std::fmax(std::fmax(lowY - wy, wy - highY), std::fmax(lowZ - wz, wz - highZ)));
            worst = std::fmax(worst, std::fmax(m9rows::kMagBoxMin[0] - m.pos[i], m.pos[i] - m9rows::kMagBoxMax[0]));
        }
        Check(worst <= 0.0005f, "its magazine's vertices inside the row's box on the well (worst %.2f mm out)", worst * 1000);
        Check(slideFront > m9rows::kMuzzle[2] - 0.01f && slideFront < m9rows::kMuzzle[2], "the slide's front %.4f within 1 cm behind the muzzle %.4f", slideFront,
              m9rows::kMuzzle[2]);
    }
    CheckPistol(PISTOL(mp443rows, "MP-443", "build\\mp443live", m1911rows::kMag.hold));
    CheckPistol(PISTOL(glock18rows, "Glock 18", "build\\glock18live", m1911rows::kMag.hold));
    CheckPistol(PISTOL(m93rrows, "93R", "build\\m93rlive", m93rrows::kCarry.m));
    {
        // Its magazine 3.1 cm longer below the grip: each of the M1911's hands holds this floorplate where it holds the M1911's own.
        const auto glove = [](const float* h, const float* base, float* out) {  // (the floorplate's middle, off the well's frame, in the glove)
            const float c = 0.96137f, s = 0.27524f, y = c * base[1] - s * base[2], z = s * base[1] + c * base[2];
            for (int r = 0; r < 3; ++r)
                out[r] = h[r * 4] * base[0] + h[r * 4 + 1] * y + h[r * 4 + 2] * z + h[r * 4 + 3];
        };
        const handmag::Gun &a = m1911rows::kMag, &b = m93rrows::kMag;
        const float* pairs[4][2] = {{a.hold, b.hold}, {a.seatedHold, b.seatedHold}, {a.flatHold, b.flatHold}, {a.pushHold, b.pushHold}};
        float worst = 0.0f;
        for (const auto& p : pairs) {
            float own[3], ours[3];
            const float at[3] = {0.0f, m93rrows::kMagBase[1], m1911rows::kMagBase[2]};  // (the M1911's middle along the grip: the M9's too)
            glove(p[0], m1911rows::kMagBase, own), glove(p[1], at, ours);
            for (int k = 0; k < 3; ++k)
                worst = std::fmax(worst, std::fabs(own[k] - ours[k]));
        }
        Check(worst < 0.0002f, "the 93R's four holds keep the floorplate where the M1911's have it (%.2f mm)", worst * 1000);
        // (kUp is degrees BELOW z: its line rises 2.5 mm from the rear's top, z 0.034, to the front post's, z 0.222. It went in with the wrong sign, 2026-12-23.)
        Check(Near(m93rrows::kUp, -std::atan2(0.0728f - 0.0703f, 0.222f - 0.034f) * 180.0f / 3.14159265f, 0.03f), "the 93R's aim along its own rising sights (%.2f)", m93rrows::kUp);
        Check(m93rrows::kSlideLock < m93rrows::kSlideTravel && Near(m93rrows::kSlideTravel, m1911rows::kSlideTravel, 0.0002f),
              "the 93R's slide travels the rig's %.1f mm, dry it stands %.1f mm back", m93rrows::kSlideTravel * 1000, m93rrows::kSlideLock * 1000);
    }
    Check(togetherpolicy::ServerTriedRow(13) && togetherpolicy::ServerTriedRow(14) &&
              skin.find("&kMp443Bones, mp443rows::kDepth") != std::string::npos && skin.find("&kGlock18Bones, glock18rows::kDepth") != std::string::npos,
          "the MP-443's and Glock 18's kHeldKinds rows, together mode only (13, 14)");
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
