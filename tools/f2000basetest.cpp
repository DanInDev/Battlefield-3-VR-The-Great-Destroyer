// The F2000's magazine held by its base (src/f2000base.h, src/magpick.h; weapon.txt "f2000base 0-3"), without the game:
//   P1  the word: taken standing alone ("f2000base", the first; 0 to 3), numbers past the picks 0, not in a clip's name, never by "f2000"; no line kDefault;
//       a change said once, with its number; the pick read back
//   P2  each pick's tables: holds rigid, every finger bone's determinant 1 (the glove whole), no two picks the same
//   P3  with 0 the gun's own hold and fingers bit for bit, either hand; with each pick on that pick's, the right hand's its mirror image; a gun with no
//       picks (the SG 553) the same whatever the word says
//   P4  by its base: each pick's hand is under the magazine's floor plate, the hold before beside it
//   P5  by hand, each pick, either hand (handmag.cpp as hands.cpp feeds it): the seated one taken where that hold has the hand, by the grip and by the
//       trigger, claimed as it's taken, drawn free straight down; a fresh one from the belly caught under the empty well and seated
//   P6  the reach under it only with a pick on: a hand 14 cm under the grab point takes nothing with 0, and with a pick nothing further than its reach
//   P7  a hand on its way to the gun is refused as before, whichever pick is on: beside the magazine palm up, no 2.5 cm under the grab point, and one
//       further to the muzzle than 4.5 cm
// Usage: f2000basetest   The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>

#include "../src/f2000rows.h"
#include "../src/sg553rows.h"

namespace {

using f2000rows::kMag;

int g_failed = 0, g_counted = 0;
void Check(bool pass, const char* id, const char* what) {
    std::printf("%-3s %s %s\n", id, pass ? "PASS" : "FAIL", what);
    ++g_counted;
    g_failed += !pass;
}

const char* const kSide[2] = {"left", "right"};
constexpr float kMiddleOf[2][3] = {{0.5363f, 1.0976f, 0.2092f}, {-0.5363f, 1.0976f, 0.2092f}};  // handmag.cpp's kHandInGlove
constexpr float kPlateY = -0.157f;  // its floor plate's middle's height on the gun, seated (the mesh: its back edge -0.165, its front -0.148)
const float kGunPose[12] = {0.9848f, 0.0f, 0.1736f, 0.05f, 0.0f, 1.0f, 0.0f, -0.2f, -0.1736f, 0.0f, 0.9848f, -0.6f};

void Compose(const float* a, const float* b, float* out) {
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            out[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
}
float Determinant(const float* m) {
    return m[0] * (m[5] * m[10] - m[6] * m[9]) - m[1] * (m[4] * m[10] - m[6] * m[8]) + m[2] * (m[4] * m[9] - m[5] * m[8]);
}
float OffTurn(const float* m) {
    float worst = 0.0f;
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            worst = std::max(worst, std::fabs(m[i * 4] * m[j * 4] + m[i * 4 + 1] * m[j * 4 + 1] + m[i * 4 + 2] * m[j * 4 + 2] - (i == j ? 1.0f : 0.0f)));
    return worst;
}
void Pick(int n) {
    char unused[256];
    f2000base::Set(n, unused, sizeof(unused));
}
handmag::Frame Base(int side) {
    handmag::Frame f;
    f.dt = 1.0f / 72.0f;
    f.gun = &kMag;
    std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
    std::memcpy(f.frontGrip, f2000rows::kLeftPalm, sizeof(f.frontGrip));
    f.side = side;
    f.left = true;
    f.spare = true;
    return f;
}
void Reset(int side) {
    handmag::Clear();
    handmag::Frame f = Base(side);
    f.gun = nullptr;
    handmag::Update(f);
    f = Base(side);
    handmag::Update(f);
}
void GloveMoved(int side, float y, float* glove) {
    const float off[12] = {1, 0, 0, 0, 0, 1, 0, y, 0, 0, 1, 0};
    float inView[12];
    Compose(kGunPose, off, inView);
    handmag::GloveFor(kMag, inView, glove, side);
}

void P1() {
    int pick = 7;
    auto takes = [&](const char* line) { return pick = 7, f2000base::Parse(line, pick); };
    const bool words = takes("f2000base 2") && pick == 2 && takes("f2000base") && pick == 1 && takes("  f2000base 0\r") && pick == 0 && takes("f2000base 3") && pick == 3 &&
                       takes("f2000base 4") && pick == 0 && takes("f2000base -1") && pick == 0;
    const bool others = !takes("f2000 1") && !takes("sound mag_in_f2000base") && !takes("xf2000base 2") && !takes("") && pick == 7 &&
                        !weaponwords::WordAt("f2000base 2", "f2000");
    char said[256] = "";
    magpick::g_on.store(0);
    const bool quiet = !f2000base::Set(0, said, sizeof(said)) && !*said;
    const bool on = f2000base::Set(2, said, sizeof(said)) && std::strstr(said, "f2000base 2") && magpick::Of(kMag.picks, kMag.pickCount) == 2;
    const bool once = !f2000base::Set(2, said, sizeof(said));
    bool standard = true;  // the line says which one no line gives, and only of that one
    for (int n = f2000base::kCount; n >= 0; --n) {
        magpick::g_on.store(-1);
        standard = standard && f2000base::Set(n, said, sizeof(said)) && (std::strstr(said, "or no line: the default") != nullptr) == (n == f2000base::kDefault);
    }
    f2000base::Set(2, said, sizeof(said));
    const bool off = f2000base::Set(0, said, sizeof(said)) && std::strstr(said, "f2000base 0") && magpick::Of(kMag.picks, kMag.pickCount) == 0;
    char what[300];
    std::snprintf(what, sizeof(what), "the word: 0 to 3, alone the first, past them 0: %d; other lines left alone %d; no change nothing said %d, a change said once %d %d, "
                                      "off again %d; no line gives %d, said of that one alone %d",
                  words, others, quiet, on, once, off, f2000base::kDefault, standard);
    Check(words && others && quiet && on && once && off && standard && f2000base::kDefault >= 0 && f2000base::kDefault <= f2000base::kCount, "P1", what);
}

void P2() {
    float turn = 0.0f, det = 0.0f;
    bool apart = f2000base::kCount == 3 && kMag.picks == f2000base::kPicks && kMag.pickCount == f2000base::kCount;
    for (int i = 0; i < f2000base::kCount; ++i) {
        const magpick::Pick& p = f2000base::kPicks[i];
        turn = std::max({turn, OffTurn(p.hold), std::fabs(Determinant(p.hold) - 1.0f)});
        for (int b = 0; b < handpose::kBones; ++b)
            det = std::max(det, std::fabs(Determinant(p.fingers[b]) - 1.0f));
        apart = apart && std::memcmp(p.hold, kMag.hold, 48) != 0;
        for (int j = 0; j < i; ++j)
            apart = apart && std::memcmp(p.hold, f2000base::kPicks[j].hold, 48) != 0;
    }
    char what[200];
    std::snprintf(what, sizeof(what), "%d picks: holds rigid (%.1e), the finger bones' determinants 1 (%.1e), each its own %d", f2000base::kCount, turn, det, apart);
    Check(turn <= 1e-3f && det <= 1e-3f && apart, "P2", what);
}

void P3() {
    bool own = true, picked = true, others = true;
    float sg[2][12], mirrored = 0.0f;
    Pick(0);
    for (int s = 0; s < 2; ++s)
        handmag::HoldFor(sg553rows::kMag, sg[s], s);
    for (int n = 0; n <= f2000base::kCount; ++n) {
        Pick(n);
        const float* want = n ? f2000base::kPicks[n - 1].hold : magposes::kF2000Hold;
        const float(*wantFingers)[12] = n ? f2000base::kPicks[n - 1].fingers : magposes::kF2000Fingers;
        float left[12], right[12];
        handmag::HoldFor(kMag, left, 0);
        handmag::HoldFor(kMag, right, 1);
        const bool same = std::memcmp(left, want, sizeof(left)) == 0 && magpick::Fingers(kMag.fingers, kMag.picks, kMag.pickCount) == wantFingers;
        (n ? picked : own) = (n ? picked : own) && same;
        for (int i = 0; i < 3; ++i)  // (the magazine on the gun's middle: M hold M)
            for (int j = 0; j < 4; ++j)
                mirrored = std::max(mirrored, std::fabs(right[i * 4 + j] - left[i * 4 + j] * ((i == 0) != (j == 0) ? -1.0f : 1.0f)));
        for (int s = 0; s < 2; ++s) {
            float now[12];
            handmag::HoldFor(sg553rows::kMag, now, s);
            others = others && std::memcmp(now, sg[s], sizeof(now)) == 0;
        }
    }
    Pick(0);
    char what[300];
    std::snprintf(what, sizeof(what), "0 gives the hold as it was, bit for bit %d; each pick its own %d, the right hand's its mirror image (%.1e); the SG 553's the same "
                                      "whatever the word says %d",
                  own, picked, mirrored, others);
    Check(own && picked && others && mirrored < 1e-5f, "P3", what);
}

void P4() {
    std::string said;
    bool under = true;
    float before[3];
    magpick::PlaceOf(magposes::kF2000Hold, kMiddleOf[0], before);
    for (int i = 0; i < f2000base::kCount; ++i) {
        float at[3];
        magpick::PlaceOf(f2000base::kPicks[i].hold, kMiddleOf[0], at);
        char one[120];
        std::snprintf(one, sizeof(one), " %d (%.3f %.3f %.3f);", i + 1, at[0], at[1], at[2]);
        said += one;
        under = under && at[1] < kPlateY - 0.012f && at[1] < before[1] - 0.012f && std::fabs(at[0]) < 0.06f && at[2] > 0.15f && at[2] < 0.27f;
    }
    char what[400];
    std::snprintf(what, sizeof(what), "the hand's middle on the gun, the floor plate's middle %.3f high:%s the hold before (%.3f %.3f %.3f)", kPlateY, said.c_str(),
                  before[0], before[1], before[2]);
    Check(under, "P4", what);
}

void P5(int n, int side) {
    Pick(n);
    bool taken[2] = {};
    float freeAt[2] = {-1.0f, -1.0f};
    bool claimed = false;
    for (int by = 0; by < 2; ++by) {  // the grip, the trigger
        Reset(side);
        handmag::Frame f = Base(side);
        GloveMoved(side, 0.0f, f.glove);
        handmag::Update(f);
        if (by == 0)
            claimed = handmag::Claims(kMag, f.gunPose, f.glove, nullptr, side);
        (by == 0 ? f.squeeze : f.trigger) = 1.0f;
        taken[by] = handmag::Update(f).grabbed;
        for (int i = 1; i <= 70 && freeAt[by] < 0.0f; ++i) {
            GloveMoved(side, -0.003f * i, f.glove);
            if (handmag::Update(f).pulledOut)
                freeAt[by] = 0.003f * i;
        }
    }
    Reset(side);
    handmag::Frame f = Base(side);
    f.wellEmpty = true;
    GloveMoved(side, -0.25f, f.glove);
    handmag::Update(f);
    f.squeeze = 1.0f;
    f.shoulder = true;
    const bool took = handmag::Update(f).took;
    f.shoulder = false;
    bool caught = false, seated = false;
    for (int i = 0; i < 120 && !seated; ++i) {
        GloveMoved(side, -std::max(0.25f - 0.01f * i, 0.0f), f.glove);
        const handmag::Result r = handmag::Update(f);
        caught = caught || r.caught;
        seated = r.seated;
    }
    Pick(0);
    char what[300];
    std::snprintf(what, sizeof(what), "hand %d, the %s: the seated one taken by the grip %d (claimed %d) and the trigger %d, free %.0f and %.0f mm down; a fresh one taken "
                                      "%d, caught %d, home %d",
                  n, kSide[side], taken[0], claimed, taken[1], freeAt[0] * 1000.0f, freeAt[1] * 1000.0f, took, caught, seated);
    Check(taken[0] && claimed && taken[1] && freeAt[0] > 0.0f && freeAt[1] > 0.0f && took && caught && seated, "P5", what);
}

void P6() {
    // The hand's middle this far straight under the grab point, turned as the first pick has it.
    auto takes = [](int pick, float down) {
        Pick(pick);
        Reset(0);
        handmag::Frame f = Base(0);
        GloveMoved(0, 0.0f, f.glove);
        float hold[12], at[3];
        handmag::HoldFor(kMag, hold, 0);
        magpick::PlaceOf(hold, kMiddleOf[0], at);
        const float off[12] = {1, 0, 0, f2000rows::kGrab[0] - at[0], 0, 1, 0, f2000rows::kGrab[1] - down - at[1], 0, 0, 1, f2000rows::kGrab[2] - at[2]};
        float inView[12];
        Compose(kGunPose, off, inView);
        handmag::GloveFor(kMag, inView, f.glove, 0);
        handmag::Update(f);
        f.squeeze = 1.0f;
        const bool got = handmag::Update(f).grabbed;
        Pick(0);
        return got;
    };
    const bool before = takes(0, 0.085f) && !takes(0, 0.095f) && !takes(0, 0.14f);
    bool with = true;
    for (int n = 1; n <= f2000base::kCount; ++n)
        with = with && takes(n, 0.085f) && !takes(n, 0.20f);
    char what[200];
    std::snprintf(what, sizeof(what), "with 0 the seated one is taken within 9 cm of its grab point as before %d; with a pick under it too, never 20 cm away %d", before, with);
    Check(before && with, "P6", what);
}

void P7() {
    // The hand's middle at a place on the gun, turned as the hold on has it or its palm straight up.
    auto squeezed = [](int pick, bool palmUp, const float* place, bool& claimed) {
        Pick(pick);
        Reset(0);
        handmag::Frame f = Base(0);
        float turn[12] = {}, at[3];
        if (palmUp) {
            const float p[3] = {-0.639f, -0.748f, -0.179f};  // handmag.cpp's kPalmInGlove
            const float l = std::sqrt(p[0] * p[0] + p[1] * p[1] + p[2] * p[2]), y[3] = {p[0] / l, p[1] / l, p[2] / l}, h = std::sqrt(y[0] * y[0] + y[1] * y[1]);
            const float x[3] = {y[1] / h, -y[0] / h, 0.0f}, z[3] = {x[1] * y[2] - x[2] * y[1], x[2] * y[0] - x[0] * y[2], x[0] * y[1] - x[1] * y[0]};
            for (int i = 0; i < 3; ++i)
                turn[i] = x[i], turn[4 + i] = y[i], turn[8 + i] = z[i];
        } else {
            float hold[12];
            handmag::HoldFor(kMag, hold, 0);
            for (int i = 0; i < 3; ++i)
                for (int j = 0; j < 3; ++j)
                    turn[i * 4 + j] = hold[j * 4 + i];
        }
        for (int i = 0; i < 3; ++i)
            at[i] = turn[i * 4] * kMiddleOf[0][0] + turn[i * 4 + 1] * kMiddleOf[0][1] + turn[i * 4 + 2] * kMiddleOf[0][2];
        for (int i = 0; i < 3; ++i)
            turn[i * 4 + 3] = place[i] - at[i];
        Compose(kGunPose, turn, f.glove);
        handmag::Update(f);
        claimed = handmag::Claims(kMag, f.gunPose, f.glove, nullptr, 0);
        f.squeeze = 1.0f;
        const bool got = handmag::Update(f).grabbed;
        Pick(0);
        return got;
    };
    int took = 0, claims = 0;
    for (int n = 0; n <= f2000base::kCount; ++n) {
        const float beside[3] = {0.052f, f2000rows::kGrab[1] - 0.010f, 0.225f};
        const float ahead[3] = {-0.010f, -0.190f, f2000rows::kGrab[2] + 0.046f};  // (within 6 cm of the second's and the third's place)
        bool claimed = false;
        took += squeezed(n, true, beside, claimed), claims += claimed;
        took += squeezed(n, false, ahead, claimed), claims += claimed;
    }
    char what[200];
    std::snprintf(what, sizeof(what), "a hand going for the gun (beside the magazine palm up, 1 cm under the grab point; 4.6 cm ahead of it), 0 and each pick: %d of 8 taken, "
                                      "%d claimed", took, claims);
    Check(took == 0 && claims == 0, "P7", what);
}

}  // namespace

int main() {
    P1();
    P2();
    P3();
    P4();
    for (int n = 1; n <= f2000base::kCount; ++n)
        for (int side = 0; side < 2; ++side)
            P5(n, side);
    P6();
    P7();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
