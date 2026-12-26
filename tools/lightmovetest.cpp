// The held gun's own lights from the held gun (src/lightmove.h, as src/lightmoverun.cpp runs it), without the game:
//   m1  what's the gun's light: every known place (the lasers' of src/laserrows.h, the AKS-74u's flashlight) on a gun turned any way, its third axis
//       along the barrel or back along it; not a light a metre aside, behind, square to the barrel, with a number not finite
//   m2  the laser told from the flashlight by its frustum (0.22 degrees against 20)
//   m3  the place learned: with the gun read a frame late while the view turns nothing's learned; once still it's the true place within 1 mm, and a
//       turn after that doesn't move it
//   m4  the transform the game is given: a pure turn (right-handed), the light's place on the drawn gun, its third axis along the drawn barrel, the
//       way it pointed before, for both signs
//   m5  the last move carried on: a hand turning 120 degrees a second and moving 1 m/s, the light's line against the gun's of the same frame, better
//       than without; a tremor not made bigger; a jump (30 cm, 45 degrees) not carried; one frame's pose noted once
//   m6  never two dots: the game's laser gives light only when the mod's dot isn't drawn; with the word off and laserdot off nothing's touched
//   m7  the words: "lightmove 1", "lightmove 1 0.5", "lightmove 2", "nearslab 1", "nearslab 0"; no other line taken; off by default; skin.cpp reads
//       them, and none of the words it looks for before them is inside either (run from the project folder)
//   m9  the player carried fast (11, 14.4 and 40 m/s at 72 and at 36 frames a second), the gun drawn a frame or two before the light: still the gun's, its line
//       within 2 cm of the drawn gun's; a jump once isn't carried on, and a light a metre aside isn't the gun's however it goes
//   m10 its light from the gun as drawn, held or lying: lightmoverun.cpp asks skin::DrawnGunWorld, and skin.cpp notes it for a lying gun too
//   m8  the hook's code is where src/gamebuild.h says in both builds' images (build\bf3_mem.exe and build\bf3_mem_20261210_update.exe; SKIP without)
// Usage: lightmovetest [the images' folder, build]
// The exit code is the number of failed checks.
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/gamebuild.h"
#include "../src/laserrows.h"
#include "../src/lightmove.h"
#include "../src/scopewords.h"

namespace {
int g_failed = 0, g_counted = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    std::vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !pass;
    std::printf("%s %-4s %s: %s\n", pass ? "PASS" : "FAIL", id, what, text);
}
constexpr float kRad = lightmove::kPi / 180.0f;
// Yaw, pitch, roll (degrees) and a place, as 3 rows of 4.
void Placing(float yaw, float pitch, float roll, float x, float y, float z, float* m) {
    const float a = yaw * kRad, b = pitch * kRad, c = roll * kRad;
    const float Y[9] = {std::cos(a), 0, std::sin(a), 0, 1, 0, -std::sin(a), 0, std::cos(a)};
    const float P[9] = {1, 0, 0, 0, std::cos(b), -std::sin(b), 0, std::sin(b), std::cos(b)};
    const float R[9] = {std::cos(c), -std::sin(c), 0, std::sin(c), std::cos(c), 0, 0, 0, 1};
    float t[9], q[9];
    auto mul = [](const float* l, const float* r, float* o) {
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 3; ++j)
                o[i * 3 + j] = l[i * 3] * r[j] + l[i * 3 + 1] * r[3 + j] + l[i * 3 + 2] * r[6 + j];
    };
    mul(Y, P, t);
    mul(t, R, q);
    const float at[3] = {x, y, z};
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            m[i * 4 + j] = q[i * 3 + j];
        m[i * 4 + 3] = at[i];
    }
}
float Off(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return std::sqrt(lightmove::Dot(d, d));
}
std::string Text(const char* path) {
    std::ifstream f(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(f), {});
}

void WhichLights() {
    int right = 0, all = 0, wrong = 0;
    std::vector<std::vector<float>> places;
    for (const laserrows::LaserRow& r : laserrows::kRows)
        places.push_back({r.light[0], r.light[1], r.light[2]});
    places.push_back({lightmove::kTorchAt[0], lightmove::kTorchAt[1], lightmove::kTorchAt[2]});
    for (float yaw : {0.0f, 77.0f, 190.0f, 300.0f})
        for (float pitch : {-60.0f, 0.0f, 45.0f})
            for (const auto& p : places)
                for (float s : {1.0f, -1.0f}) {
                    float gun[12], rows[16];
                    Placing(yaw, pitch, 10.0f, 812.0f, 40.0f, -1203.0f, gun);
                    lightmove::Transform(gun, p.data(), s, rows);
                    const lightmove::OnGun o = lightmove::PlaceOnGun(gun, rows);
                    ++all;
                    right += o.on && std::fabs(o.along - s) < 1e-3f && Off(o.local, p.data()) < 1e-3f;
                }
    float gun[12], rows[16];
    Placing(30.0f, 5.0f, 0.0f, 1.0f, 2.0f, 3.0f, gun);
    for (const auto& p : {std::vector<float>{1.0f, 0.0f, 0.6f}, std::vector<float>{0.0f, 0.0f, -0.4f}, std::vector<float>{0.0f, 0.6f, 0.6f}}) {
        lightmove::Transform(gun, p.data(), 1.0f, rows);
        wrong += lightmove::PlaceOnGun(gun, rows).on;
    }
    lightmove::Transform(gun, lightmove::kTorchAt, 1.0f, rows);
    std::swap_ranges(rows, rows + 3, rows + 8);  // square to the barrel
    wrong += lightmove::PlaceOnGun(gun, rows).on;
    lightmove::Transform(gun, lightmove::kTorchAt, 1.0f, rows);
    rows[13] = NAN;
    wrong += lightmove::PlaceOnGun(gun, rows).on;
    Report("m1", "which lights are the held gun's", right == all && wrong == 0, "%d of %d places on the gun told, %d of 5 others taken for its own", right, all, wrong);
    Report("m2", "the laser by its frustum", lightmove::LaserFov(0.22f) && !lightmove::LaserFov(20.0f) && !lightmove::LaserFov(0.0f) && !lightmove::LaserFov(NAN), "0.22 yes; 20, 0 and none no");
}

void Learning() {
    lightmove::Learned l;
    const float* const at = lightmove::kTorchAt;
    float late[12], now[12], rows[16];
    int turning = 0;
    Placing(0, 0, 0, 5, 1, 5, late);
    float yaw = 0.0f;
    auto frame = [&](float turn, float shake) {
        yaw += turn;
        Placing(yaw, shake, 0, 5, 1, 5, now);
        lightmove::Transform(now, at, 1.0f, rows);
        const lightmove::OnGun o = lightmove::PlaceOnGun(late, rows);  // (the gun as drawn the frame before)
        const bool took = o.on && lightmove::Learn(l, rows, o.local);
        std::memcpy(late, now, sizeof(late));
        return took;
    };
    for (int i = 0; i < 60; ++i)
        turning += frame(1.2f, 0.0f);
    const bool none = !l.have;
    for (int i = 0; i < 90; ++i)
        frame(0.0f, 0.02f * std::sin(i * 0.9f));
    const float still = l.have ? Off(l.at, at) : 9.0f;
    for (int i = 0; i < 200; ++i)
        frame(1.2f, 0.0f);
    const float after = Off(l.at, at);
    Report("m3", "its place learned", none && turning == 0 && still < 0.001f && after < 0.001f, "turning: %d taken; still: %.2f mm off; after 200 frames of turning %.2f mm", turning, still * 1000, after * 1000);
}

void Given() {
    float worst = 0.0f, det = 0.0f;
    for (float s : {1.0f, -1.0f}) {
        float gun[12], rows[16], where[3];
        Placing(123.0f, -20.0f, 35.0f, 900.0f, 12.0f, 40.0f, gun);
        lightmove::Transform(gun, lightmove::kTorchAt, s, rows);
        lightmove::FromPlacing(gun, lightmove::kTorchAt, where);
        const float cross[3] = {rows[1] * rows[6] - rows[2] * rows[5], rows[2] * rows[4] - rows[0] * rows[6], rows[0] * rows[5] - rows[1] * rows[4]};
        const float z[3] = {s * gun[2], s * gun[6], s * gun[10]};
        worst = std::max({worst, Off(rows + 12, where), Off(cross, rows + 8), Off(z, rows + 8)});
        det = lightmove::Dot(cross, rows + 8);
    }
    Report("m4", "the transform the game is given", worst < 1e-4f && det > 0.999f, "worst %.6f, its turn's measure %.5f", worst, det);
}

void CarriedOn() {
    auto run = [](float yawRate, float speed, float shake, float ahead, float& worst) {
        lightmove::Carried c;
        worst = 0.0f;
        for (uint32_t i = 1; i < 72; ++i) {
            float drawn[12], now[12], g[12], hit[3], wanted[3];
            const float t = (i - 1) / 72.0f, u = i / 72.0f, j = shake * ((i & 1) ? 1.0f : -1.0f);
            Placing(yawRate * t + j, 3.0f, 0.0f, speed * t, 1.0f, 0.0f, drawn);
            Placing(yawRate * u - j, 3.0f, 0.0f, speed * u, 1.0f, 0.0f, now);
            lightmove::Note(c, drawn, i);
            lightmove::Note(c, now, i);  // (a second light in the same frame: not another pose)
            lightmove::Ahead(c, ahead, g);
            const float out[3] = {0.0f, 0.0f, 3.0f};  // (where it shines on a wall 3 m off)
            lightmove::FromPlacing(g, out, hit);
            lightmove::FromPlacing(now, out, wanted);
            if (i > 3)
                worst = std::max(worst, Off(hit, wanted));
        }
    };
    float with, without, shaken, unshaken;
    run(120.0f, 1.0f, 0.0f, 1.0f, with);
    run(120.0f, 1.0f, 0.0f, 0.0f, without);
    run(0.0f, 0.0f, 0.02f, 1.0f, shaken);
    run(0.0f, 0.0f, 0.02f, 0.0f, unshaken);
    lightmove::Carried c;
    float a[12], b[12], g[12];
    Placing(0, 0, 0, 0, 0, 0, a);
    Placing(45, 0, 0, 0, 0, 0, b);
    lightmove::Note(c, a, 5);
    lightmove::Note(c, b, 6);
    lightmove::Ahead(c, 1.0f, g);
    const bool jumpTurn = std::memcmp(g, b, sizeof(g)) == 0;
    Placing(0, 0, 0, 0.3f, 0, 0, b);
    lightmove::Note(c, a, 20);
    lightmove::Note(c, b, 21);
    lightmove::Ahead(c, 1.0f, g);
    const bool jumpMove = std::memcmp(g, b, sizeof(g)) == 0;
    Report("m5", "the last move carried on", with < 0.004f && without > 0.08f && shaken < unshaken * 1.2f + 0.0005f && jumpTurn && jumpMove,
           "3 m off, turning: %.1f mm off (%.1f without); a tremor %.2f mm (%.2f without); jumps left: %s %s", with * 1000, without * 1000, shaken * 1000, unshaken * 1000,
           jumpTurn ? "yes" : "NO", jumpMove ? "yes" : "NO");
}

void CarriedFast() {
    using namespace lightmove;
    int lost = 0, frames = 0, stranger = 0;
    float worst = 0.0f;
    for (float each : {11.0f / 72.0f, 14.4f / 72.0f, 40.0f / 72.0f, 14.4f / 36.0f, 40.0f / 36.0f})
        for (int late : {1, 2})
            for (float yaw : {0.0f, 90.0f, 200.0f}) {
                Pace p, q;
                Carried c;
                for (int i = 0; i < 60; ++i) {
                    float now[12], drawn[12], rows[16], aside[16], g[12], hit[3], wanted[3];
                    Placing(yaw, 4.0f, 0.0f, 500.0f + each * i, 20.0f, -300.0f, now);
                    Placing(yaw, 4.0f, 0.0f, 500.0f + each * (i - late), 20.0f, -300.0f, drawn);
                    Transform(now, kTorchAt, 1.0f, rows);
                    const float metre[3] = {1.6f, 0.0f, 0.6f};
                    Transform(now, metre, 1.0f, aside);
                    Note(p, rows), Note(p, rows);  // (asked twice in a frame)
                    Note(q, aside);
                    Note(c, drawn, 10 + i);
                    if (i < 4)
                        continue;
                    ++frames;
                    lost += !PlaceCarried(drawn, rows, p).on;
                    stranger += each < 0.3f && PlaceCarried(drawn, aside, q).on;  // (faster, the gun itself passes it)
                    Ahead(c, static_cast<float>(late), g);
                    FromPlacing(g, kTorchAt, hit), FromPlacing(now, kTorchAt, wanted);
                    worst = std::max(worst, Off(hit, wanted));
                }
            }
    // A jump once: neither the light's step nor the gun's carried on.
    Pace p;
    float gun[12], rows[16];
    for (float x : {0.0f, 0.01f, 0.02f, 3.02f}) {
        Placing(0, 0, 0, x, 0, 0, gun);
        Transform(gun, kTorchAt, 1.0f, rows);
        Note(p, rows);
    }
    Report("m9", "carried fast", lost == 0 && stranger == 0 && worst < 0.02f && !p.fast, "%d of %d frames lost, a light aside taken in %d; %.1f mm off at most; a jump taken for it: %s", lost, frames, stranger,
           worst * 1000, p.fast ? "YES" : "no");
    const std::string run = Text("src/lightmoverun.cpp"), skin = Text("src/skin.cpp");
    int notes = 0;
    for (size_t at = skin.find("g_launcherDrawn.Note(t, t.launcherSeen, inverse)"); at != std::string::npos; at = skin.find("g_launcherDrawn.Note(t, t.launcherSeen, inverse)", at + 1))
        ++notes;
    const bool asks = run.find("skin::DrawnGunWorld(body, delta, moved)") != std::string::npos && run.find("skin::GunDeltaWorld") == std::string::npos;
    Report("m10", "from the gun as drawn, held or lying", asks && notes == 2, "asked %s, noted at %d of 2 draws", asks ? "yes" : "NO", notes);
}

void OneDot() {
    using namespace lightmove;
    int bad = 0;
    for (int mode : {0, 1, 2})
        for (bool on : {false, true})
            for (bool laser : {false, true})
                for (bool dark : {false, true})
                    for (bool gun : {false, true}) {
                        const What w = WhatFor(mode, on, laser, dark, gun);
                        const bool two = laser && dark && on && w != kDark;  // (the mod's dot drawn beside the game's)
                        const bool touched = mode != 1 && !dark && w != kLeave;
                        const bool torch = !laser && w == kDark;
                        const bool stranger = !on && w != kLeave;
                        bad += two || touched || torch || stranger;
                    }
    // A fast turn's frames off the gun: still the gun's for ten, its axis's way kept; a light never on it never.
    Kept k, never;
    OnGun on, off;
    on.on = true, on.along = -1.0f, off.along = 0.57f;
    bool kept = !Keep(never, off, 5) && Keep(k, on, 100);
    for (uint32_t f = 101; f <= 110; ++f)
        kept &= Keep(k, off, f) && k.along == -1.0f;
    kept &= !Keep(k, off, 111) && !Keep(never, off, 6) && Keep(k, on, 112);
    Report("m8", "a fast turn's frames keep the light the gun's", kept, "ten frames on, then not: %s", kept ? "yes" : "NO");
    Report("m6", "never two dots, nothing touched while off", bad == 0 && WhatFor(1, true, false, true, true) == kMove && WhatFor(1, true, true, false, true) == kMove, "%d of 48 wrong", bad);
}

void TheWords() {
    auto take = [](const char* line, scopewords::Words& w) {
        w = {};
        return scopewords::Take(line, w);
    };
    scopewords::Words w;
    bool ok = w.light.mode == 0 && w.slab == (nearslab::kOnByDefault ? 1 : 0);
    ok &= take("lightmove 1", w) && w.light.mode == 1 && w.light.ahead == 1.0f;
    ok &= take("lightmove 1 0.5", w) && w.light.mode == 1 && w.light.ahead == 0.5f;
    ok &= take("lightmove 2", w) && w.light.mode == 2;
    ok &= take("nearslab 1", w) && w.slab == 1;
    ok &= take("nearslab 0", w) && w.slab == 0;
    ok &= !take("laserdot 1", w) && !take("nearslabs 1", w) && !take("sound nearslab_x", w) && !take("scopeglare 1", w);
    const std::string skin = Text("src/skin.cpp");
    const size_t reader = skin.find("void ReadWeaponSelection() {"), at = skin.find("scopewords::Take(line, scopeWords)"), none = std::string::npos;
    // No word the reader looks for before them is inside either.
    bool first = reader != none && at != none && at > reader;
    int before = 0;
    static const char kFind[] = "std::strstr(line, \"";
    for (size_t f = skin.find(kFind, reader); first && f != none && f < at; f = skin.find(kFind, f + 1), ++before) {
        const size_t from = f + sizeof(kFind) - 1;
        const std::string word = skin.substr(from, skin.find('"', from) - from);
        first = std::string("lightmove 1 1.0").find(word) == none && std::string("nearslab 1").find(word) == none;
    }
    first = first && before > 5;
    const bool applied = skin.find("scopewords::Apply(scopeWords, lightmove::SetWord, nearslab::SetWord);") != std::string::npos && skin.find("scopewords::Apply({}, lightmove::SetWord, nearslab::SetWord);") != std::string::npos;
    Report("m7", "the words", ok && first && applied, "read %s; no word read before them inside them %s; set after the read and with the file gone %s", ok ? "right" : "WRONG", first ? "yes" : "NO", applied ? "yes" : "NO");
}

// The image's bytes at an address (its sections as in memory: the dumps are).
void TheCode(const std::string& folder) {
    static constexpr uint8_t kStart[] = {0x55, 0x8B, 0xEC, 0x83, 0xE4, 0xF0, 0x83, 0xEC, 0x44, 0x53, 0x8B, 0x5D, 0x0C, 0x56, 0x8B, 0x75, 0x10, 0x57, 0x8B, 0x7D, 0x08};
    struct {
        const char* id;
        std::string path;
        uint32_t at;
    } images[] = {{"m8a", folder + "/bf3_mem.exe", 0x017A86F0}, {"m8b", folder + "/bf3_mem_20261210_update.exe", 0}};
    for (const gamebuild::VaRow& r : gamebuild::u1210::kVa)
        if (r.old == 0x017A86F0)
            images[1].at = r.now;
    for (const auto& i : images) {
        std::ifstream f(i.path, std::ios::binary);
        if (!f) {
            ++g_skipped;
            std::printf("SKIP %s the hook's code: no %s\n", i.id, i.path.c_str());
            continue;
        }
        char now[sizeof(kStart)] = {};
        f.seekg(i.at - 0x00400000);
        f.read(now, sizeof(now));
        Report(i.id, "the hook's code", i.at && std::memcmp(now, kStart, sizeof(now)) == 0, "%s at %08X", i.path.c_str(), i.at);
    }
}
}  // namespace

int main(int argc, char** argv) {
    WhichLights();
    Learning();
    Given();
    CarriedOn();
    CarriedFast();
    OneDot();
    TheWords();
    TheCode(argc > 1 ? argv[1] : "build");
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
