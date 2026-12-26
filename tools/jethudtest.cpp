// The jet's helmet display drawn from the game camera's own place for each eye (src/jethud.h, header only, as src/jethuddraw.cpp runs it), without the game:
//   r  a draw told by its eye among the last builds: r1 each eye of each kept build at the jet's speed, never another's; r2 an eye over a millimetre off
//      none, and an old build's (overwritten) none; r3 of two builds alike the newer; r4 cleared, or an eye not a number: none; r5 a float's share of a
//      place kilometres out allowed for
//   p  the mesh's own place: p1 read from a draw's constants wherever it stands in them, its camera found again; p2 refused not square, not unit, not
//      finite, too far; what the nearest was
//   d  the move, through the shader's own arithmetic (the vertex less cameraPos, times crViewProjMatrix; the glass a piece of a sphere 13.4 cm round the
//      game's camera, 27 degrees to each side and 25 up and down): d1 at infinity both eyes see each of its points at one place in their pictures, in the
//      very direction it has from the game's camera, whatever the head's turn, its place and the camera's sway; as the game draws it, for comparison, the
//      two eyes' and the clipped share; d2 the view-projection moved the same way agrees; d3 at a depth the two pictures part as the HUD's own do at that
//      depth (eyefx.h), d3n at the glass's own distance as the game's stereo from a head at its camera; d4 the size word: the tangents times it, the
//      middle where it was
//   u  upright for the head: u1 the glass turned about the aim's line alone, its up the head's as seen along it, however the jet has rolled; u2 both eyes
//      still see each point of it at one place, where the turned glass has it; the head looking along its own up: left as it is
//   l  the HUD's layer: l1 a target's mark laid for each eye in the target's own direction, whatever the head does, also with an eye's picture off its
//      middle; l2 what's behind the game's camera isn't on it; l3 refused with no projection or angle
//   s  the moves refused: not finite, over a metre; what the seat's room, sway and eye distance come to passes
//   a  where the camera looks, held in the jet's frame through builds that can't be read
//   v  the glass by its vertices: the mesh's own numbers taken; a particle batch of as many indices, another stride, a short buffer, a strip refused
//   w  weapon.txt's words: each line, the words alone, what's kept of numbers out of reason, no line of another word taken
//   x  the wiring, read from src (skipped elsewhere)
//   z  the time
// Usage: jethudtest   (from the project folder). The exit code is the number of failed checks.

#include <windows.h>
#undef near
#undef far

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>
#include <string>
#include <vector>

#include "../src/eyefx.h"
#include "../src/jethud.h"

namespace {

using namespace jethud;

int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

constexpr float kPi = 3.14159265f;
constexpr float kFov = 105.88f * kPi / 180.0f;  // the eyes' pictures, square
constexpr float kIpd = 0.0633f;
constexpr float kPixels = 2400.0f;

struct Rows {
    float r[3], u[3], b[3];
};
Rows Turned(float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const float right[3] = {cy, 0, -sy}, back[3] = {sy * cp, -sp, cy * cp};
    const float up[3] = {back[1] * right[2] - back[2] * right[1], back[2] * right[0] - back[0] * right[2], back[0] * right[1] - back[1] * right[0]};
    Rows m;
    for (int i = 0; i < 3; ++i)
        m.r[i] = cr * right[i] + sr * up[i], m.u[i] = -sr * right[i] + cr * up[i], m.b[i] = back[i];
    return m;
}

// The game's per-view block for an eye: the view at +48, the projection +112, their product +176, the turn alone's +240, the eye +320.
struct Block {
    float f[88] = {};
};
void Mul(const float* a, const float* b, float* o) {
    for (int r = 0; r < 4; ++r)
        for (int c = 0; c < 4; ++c)
            o[4 * r + c] = a[4 * r] * b[c] + a[4 * r + 1] * b[4 + c] + a[4 * r + 2] * b[8 + c] + a[4 * r + 3] * b[12 + c];
}
Block BlockOf(const Rows& m, const float eye[3]) {
    Block k;
    float* v = k.f + 12;
    float turn[16] = {};
    const float* rows[3] = {m.r, m.u, m.b};
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            v[4 * r + i] = turn[4 * r + i] = rows[r][i];
        v[4 * r + 3] = -Dot3(rows[r], eye);
    }
    v[15] = turn[15] = 1.0f;
    float* p = k.f + 28;
    p[0] = p[5] = 1.0f / std::tan(0.5f * kFov);
    p[10] = -1.0f, p[11] = -0.06f, p[14] = -1.0f;
    Mul(p, v, k.f + 44);
    Mul(p, turn, k.f + 60);
    for (int i = 0; i < 3; ++i)
        k.f[80 + i] = eye[i];
    return k;
}
// What effects.cpp's DrawMovedBy does to the block for a move alone (mats 1 | 2 | 4).
void MoveBlock(Block& k, const float d[16]) {
    float o[16], relative[16];
    std::memcpy(relative, d, sizeof(relative));
    const float* eye = k.f + 80;
    for (int r = 0; r < 3; ++r)
        relative[r * 4 + 3] = d[r * 4] * eye[0] + d[r * 4 + 1] * eye[1] + d[r * 4 + 2] * eye[2] + d[r * 4 + 3] - eye[r];
    Mul(k.f + 60, relative, o);
    std::memcpy(k.f + 60, o, sizeof(o));
    for (int at : {12, 44}) {
        Mul(k.f + at, d, o);
        std::memcpy(k.f + at, o, sizeof(o));
    }
}
// The vertex shaders' own arithmetic: the point less cameraPos times crViewProjMatrix; or (whole) the point times viewProjMatrix. Pixels of the picture.
bool Pixel(const Block& k, const float point[3], bool whole, float& x, float& y, float& w) {
    float p[4] = {point[0], point[1], point[2], 1.0f};
    if (!whole)
        for (int i = 0; i < 3; ++i)
            p[i] -= k.f[80 + i];
    const float* m = k.f + (whole ? 44 : 60);
    float c[4];
    for (int r = 0; r < 4; ++r)
        c[r] = m[4 * r] * p[0] + m[4 * r + 1] * p[1] + m[4 * r + 2] * p[2] + m[4 * r + 3] * p[3];
    w = c[3];
    x = 0.5f * kPixels * (1.0f + c[0] / w), y = 0.5f * kPixels * (1.0f - c[1] / w);
    return w > 0.0f;
}

// The glass: points of a sphere of kVisorNear round the camera, 27.3 degrees to each side, 25 up and down, as the game hangs it (looking along rows' -b).
std::vector<std::vector<float>> Glass(const Rows& cam, const float at[3]) {
    std::vector<std::vector<float>> out;
    for (int i = 0; i <= 8; ++i)
        for (int j = 0; j <= 8; ++j) {
            const float a = (i - 4) / 4.0f * 27.3f * kPi / 180, e = (j - 4) / 4.0f * 25.0f * kPi / 180;
            const float x = std::sin(a) * std::cos(e), y = std::sin(e), z = -std::cos(a) * std::cos(e);
            std::vector<float> p(3);
            for (int k = 0; k < 3; ++k)
                p[k] = at[k] + kVisorNear * (cam.r[k] * x + cam.u[k] * y + cam.b[k] * z);
            out.push_back(p);
        }
    return out;
}
// ... and the mesh's world matrix for it: the mesh's x to the left, y up, z ahead, its origin kVisorHung ahead.
void WorldOf(const Rows& cam, const float at[3], float m[16]) {
    for (int i = 0; i < 3; ++i) {
        m[4 * i] = -cam.r[i], m[4 * i + 1] = cam.u[i], m[4 * i + 2] = -cam.b[i];
        m[4 * i + 3] = at[i] - cam.b[i] * kVisorHung;
    }
    m[12] = m[13] = m[14] = 0.0f, m[15] = 1.0f;
}

std::string ReadSource(const char* path) {
    std::string text;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return text;
    char buffer[65536];
    for (size_t n; (n = std::fread(buffer, 1, sizeof(buffer), f)) > 0;)
        text.append(buffer, n);
    std::fclose(f);
    text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
    return text;
}

struct Scene {
    Rows cam, head;
    float game[3], eye[2][3], middle[3];
};
Scene MakeScene(std::mt19937& rng, bool centred = false) {
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    Scene s;
    const float yaw = u(rng) * kPi, pitch = u(rng) * 1.0f, roll = u(rng) * 1.2f;
    s.cam = Turned(yaw, pitch, roll);
    s.head = centred ? s.cam : Turned(yaw + u(rng) * 0.35f, pitch + u(rng) * 0.3f, roll + u(rng) * 0.2f);
    const float place[3] = {-1160.925f + 500 * u(rng), 489.286f + 200 * u(rng), 1050.357f + 500 * u(rng)};
    for (int i = 0; i < 3; ++i) {
        s.game[i] = place[i];
        s.middle[i] = place[i] + (centred ? 0.0f : 0.2f * u(rng));  // the camera's sway in the jet and the head's place in its seat
        s.eye[0][i] = s.middle[i] - s.head.r[i] * 0.5f * kIpd;
        s.eye[1][i] = s.middle[i] + s.head.r[i] * 0.5f * kIpd;
    }
    for (int i = 0; i < 3; ++i)
        s.middle[i] = 0.5f * (s.eye[0][i] + s.eye[1][i]);
    return s;
}

void Ring_() {
    // The jet at 250 m/s, 72 builds a second, the eyes 6.3 cm apart.
    Ring ring;
    std::vector<Build> all;
    for (int n = 0; n < 30; ++n) {
        Build b;
        for (int i = 0; i < 3; ++i) {
            const float at = (i == 0 ? 3000.0f + 3.47f * n : i == 1 ? 480.0f + 0.2f * n : -2100.0f + 0.4f * n);
            b.game[i] = at, b.middle[i] = at + 0.1f, b.eye[0][i] = at + 0.1f - (i == 2 ? 0.0316f : 0.0f), b.eye[1][i] = at + 0.1f + (i == 2 ? 0.0316f : 0.0f);
        }
        ring.Note(b);
        b.serial = ring.Serial();
        all.push_back(b);
    }
    int right = 0, wrong = 0;
    for (int n = 30 - Ring::kBuilds; n < 30; ++n)
        for (int e = 0; e < 2; ++e) {
            Found f;
            (ring.Match(all[n].eye[e], f) && f.eye == e && f.build.serial == all[n].serial ? right : wrong)++;
        }
    Report("r1", "each eye of each kept build found as its own", right == 2 * Ring::kBuilds && !wrong, "%d of %d", right, 2 * Ring::kBuilds);
    Found f;
    float off[3] = {all[29].eye[1][0], all[29].eye[1][1] + 0.004f, all[29].eye[1][2]};
    const bool away = ring.Match(off, f);
    const float nearest = f.off;
    Found g;
    const bool old = ring.Match(all[10].eye[0], g), middle = ring.Match(all[29].middle, g);
    Report("r2", "an eye 4 mm off, one of a build no longer kept, and the eyes' middle: none", !away && f.eye < 0 && !old && !middle && std::fabs(nearest - 0.004f) < 5e-4f,
           "the nearest %.2f mm off", nearest * 1000);
    Build twice = all[29];
    ring.Note(twice);
    const bool two = ring.Match(twice.eye[0], f);
    Report("r3", "of two builds alike the newer", two && f.build.serial == ring.Serial(), "build %u of %u", f.build.serial, ring.Serial());
    const float bad[3] = {std::numeric_limits<float>::quiet_NaN(), 0, 0};
    const bool nan = ring.Match(bad, f);
    ring.Clear();
    const bool cleared = ring.Match(twice.eye[0], f);
    Report("r4", "not a number, or the ring cleared: none", !nan && !cleared && f.off < 0.0f, "%d %d", nan, cleared);
    const float out[3] = {6000.0f, 100.0f, -200.0f}, here[3] = {1.0f, 2.0f, 3.0f};
    Report("r5", "a float's share of a far place allowed for, under a centimetre", MatchWithin(out, kMatch) > 0.003f && MatchWithin(out, kMatch) < 0.01f && MatchWithin(here, kMatch) < 0.00101f,
           "%.2f mm at 6 km, %.4f mm at the middle", MatchWithin(out, kMatch) * 1000, MatchWithin(here, kMatch) * 1000);
}

void Place() {
    std::mt19937 rng(7);
    float worst = 0.0f;
    int found = 0, offsets = 0;
    for (int n = 0; n < 2000; ++n) {
        const Scene s = MakeScene(rng);
        float block[72] = {};
        const int at = (n % 4) * 16;
        for (int i = 0; i < 72; ++i)
            block[i] = i % 7 * 0.5f;
        WorldOf(s.cam, s.game, block + at);
        Placement p;
        float nearest, c[3];
        if (!FindPlacement(block, 72, s.game, kVisorFarthest, p, nearest))
            continue;
        ++found;
        offsets += p.offset == at;
        CameraOf(p, kVisorHung, c);
        for (int i = 0; i < 3; ++i)
            c[i] -= s.game[i];
        worst = std::max(worst, Length3(c));
    }
    Report("p1", "the mesh's place read wherever it stands in the constants, its camera found again within a millimetre", found == 2000 && offsets == 2000 && worst < 0.001f,
           "%d of 2000, %.3f mm at the worst", found, worst * 1000);
    const Scene s = MakeScene(rng);
    float m[16], bad[16];
    WorldOf(s.cam, s.game, m);
    Placement p;
    float nearest;
    int refused = 0;
    std::memcpy(bad, m, sizeof(m)), bad[0] *= 1.2f, bad[4] *= 1.2f, bad[8] *= 1.2f;
    refused += !ReadPlacement(bad, p);
    std::memcpy(bad, m, sizeof(m)), std::swap(bad[1], bad[5]);
    refused += !ReadPlacement(bad, p);
    std::memcpy(bad, m, sizeof(m)), bad[7] = std::numeric_limits<float>::infinity();
    refused += !ReadPlacement(bad, p);
    std::memcpy(bad, m, sizeof(m)), bad[3] += 40.0f;
    const bool distant = FindPlacement(bad, 16, s.game, kVisorFarthest, p, nearest);
    const float zero[16] = {};
    float none;
    const bool nothing = FindPlacement(zero, 16, s.game, kVisorFarthest, p, none);
    Report("p2", "not unit, not square, not finite: no place; 40 m off: said, not taken; nothing: -1", refused == 3 && !distant && std::fabs(nearest - 40.0f) < 0.3f && !nothing && none < 0.0f,
           "%d refused, %.1f m, %.0f", refused, nearest, none);
}

void Move() {
    std::mt19937 rng(11);
    float apart = 0.0f, gameApart = 0.0f, aim = 0.0f, whole = 0.0f, nearest = 1.0f;
    int gameCut = 0, points = 0, drawn = 0;
    for (int n = 0; n < 1500; ++n) {
        const Scene s = MakeScene(rng);
        Block block[2], as[2];
        for (int e = 0; e < 2; ++e) {
            as[e] = block[e] = BlockOf(s.head, s.eye[e]);
            float d[3], t[16];
            const float ahead[3] = {-s.cam.b[0], -s.cam.b[1], -s.cam.b[2]};
            Delta(s.game, s.eye[e], s.middle, ahead, kVisorNear, 0.0f, 1.0f, d);
            Translation(d, t);
            MoveBlock(block[e], t);
        }
        for (const auto& p : Glass(s.cam, s.game)) {
            float x[2], y[2], w[2], gx[2], gy[2], gw[2], vx, vy, vw;
            bool in = true, gameIn = true;
            for (int e = 0; e < 2; ++e) {
                in = Pixel(block[e], p.data(), false, x[e], y[e], w[e]) && in;
                gameIn = Pixel(as[e], p.data(), false, gx[e], gy[e], gw[e]) && gameIn;
                ++points;
                gameCut += gw[e] < 0.06f;
            }
            // The same direction from the game's camera, seen by a head turned as this one: where a far target there is.
            float direction[3], tx, ty;
            for (int i = 0; i < 3; ++i)
                direction[i] = (p[i] - s.game[i]) / kVisorNear;
            const float zz = -Dot3(s.head.b, direction);
            if (!in || zz < 0.2f)
                continue;
            tx = 0.5f * kPixels * (1.0f + Dot3(s.head.r, direction) / zz / std::tan(0.5f * kFov));
            ty = 0.5f * kPixels * (1.0f - Dot3(s.head.u, direction) / zz / std::tan(0.5f * kFov));
            if (tx < 0 || tx > kPixels || ty < 0 || ty > kPixels)
                continue;
            ++drawn;
            nearest = std::min(nearest, std::min(w[0], w[1]));
            apart = std::max(apart, std::hypot(x[0] - x[1], y[0] - y[1]));
            for (int e = 0; e < 2; ++e)
                aim = std::max(aim, std::hypot(x[e] - tx, y[e] - ty));
            if (gameIn && gw[0] > 0.06f && gw[1] > 0.06f)
                gameApart = std::max(gameApart, std::hypot(gx[0] - gx[1], gy[0] - gy[1]));
            Pixel(block[0], p.data(), true, vx, vy, vw);
            whole = std::max(whole, std::hypot(vx - x[0], vy - y[0]));
        }
    }
    // (a place a kilometre out leaves a float a sixteenth of a millimetre: at 13.4 cm about half a pixel a number, the game's own as well)
    Report("d1", "at infinity both eyes see each point at one place, in the direction it has from the game's camera; none cut by the 6 cm plane", apart < 5.0f && aim < 5.0f && nearest > 0.06f && drawn > 50000,
           "%d points: the eyes' %.2f px apart at the worst, %.2f px from the aim (2400 px over 105.88 degrees), the nearest %.1f cm ahead; as the game draws it up "
           "to %.0f px apart, %.0f%% of the points nearer than the plane", drawn, apart, aim, nearest * 100, gameApart, 100.0 * gameCut / points);
    Report("d2", "the view-projection moved the same way agrees (its own places are a kilometre's floats)", whole < 40.0f, "%.1f px at the worst", whole);

    // At a depth: the middle of the glass in the two pictures parts by the HUD's own disparity there.
    float worst = 0.0f, at2 = 0.0f;
    for (const float depth : {0.5f, 1.0f, 1.5f, 2.0f, 3.0f, 10.0f, 100.0f}) {
        const float eyes[2][3] = {{-0.5f * kIpd, 0, 0}, {0.5f * kIpd, 0, 0}}, middle[3] = {}, camera[3] = {0.05f, -0.1f, 0.08f}, ahead[3] = {0, 0, -1};
        const float point[3] = {camera[0], camera[1], camera[2] - kVisorNear};
        float x[2], y[2], w;
        for (int e = 0; e < 2; ++e) {
            Block k = BlockOf(Turned(0, 0, 0), eyes[e]);
            float d[3], t[16];
            Delta(camera, eyes[e], middle, ahead, kVisorNear, depth, 1.0f, d);
            Translation(d, t);
            MoveBlock(k, t);
            Pixel(k, point, false, x[e], y[e], w);
        }
        const float hud = eyefx::HudDisparity(kIpd, kPixels, kFov, depth);
        worst = std::max(worst, std::fabs(x[0] - x[1] - hud));
        if (depth == 2.0f)
            at2 = x[0] - x[1];
    }
    Report("d3", "at a depth the two pictures part as the HUD's own do there", worst < 0.1f, "%.3f px off at the worst; 2 m: %.1f px", worst, at2);
    const Scene s = MakeScene(rng, true);
    float most = 0.0f;
    for (int e = 0; e < 2; ++e) {
        float d[3];
        const float ahead[3] = {-s.cam.b[0], -s.cam.b[1], -s.cam.b[2]};
        Delta(s.game, s.eye[e], s.middle, ahead, kVisorNear, kVisorNear, 1.0f, d);
        most = std::max(most, Length3(d));
    }
    Report("d3n", "at the glass's own distance, the head at the game's camera: nothing moved", most < 5e-4f, "%.3f mm", most * 1000);

    // The size word.
    float middleMoved = 0.0f, size = 0.0f;
    for (const float scale : {0.5f, 0.8f, 1.5f}) {
        const float eye[3] = {}, ahead[3] = {0, 0, -1};
        Block k = BlockOf(Turned(0, 0, 0), eye);
        float d[3], t[16], x, y, w, x0, y0;
        Delta(eye, eye, eye, ahead, kVisorNear, 0.0f, scale, d);
        Translation(d, t);
        MoveBlock(k, t);
        const float middle[3] = {0, 0, -kVisorNear}, side[3] = {0.03f, 0, -kVisorNear};
        Pixel(k, middle, false, x0, y0, w);
        Pixel(k, side, false, x, y, w);
        middleMoved = std::max(middleMoved, std::fabs(x0 - 0.5f * kPixels));
        const float wanted = 0.03f / kVisorNear * scale / std::tan(0.5f * kFov) * 0.5f * kPixels;
        size = std::max(size, std::fabs(x - x0 - wanted));
    }
    Report("d4", "jethudscale: a flat glass's tangents times it, its middle where it was", middleMoved < 0.01f && size < 0.1f, "%.4f px, %.4f px", middleMoved, size);

    float right = 0, up = 0;
    const float rows9[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, there[3] = {std::tan(0.2f), std::tan(-0.1f), -1.0f}, behind[3] = {0, 0, 1};
    const bool in = InPicture(rows9, there, right, up);
    float r2, u2;
    Report("d5", "where it's seen, for the log: degrees from the picture's middle; behind: not in it", in && std::fabs(right - 11.459f) < 0.01f && std::fabs(up + 5.7296f) < 0.01f && !InPicture(rows9, behind, r2, u2),
           "%.2f right, %.2f up", right, up);
}

void UprightAndLayer() {
    std::mt19937 rng(23);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    float lean = 0.0f, middle = 0.0f, apart = 0.0f, aim = 0.0f, most = 0.0f, mark = 0.0f;
    int turned = 0, drawn = 0, marks = 0;
    for (int n = 0; n < 1500; ++n) {
        Scene s = MakeScene(rng);
        const float roll = u(rng) * kPi;  // (the camera rolled any way against the head)
        Rows cam = s.cam;
        for (int i = 0; i < 3; ++i)
            cam.r[i] = std::cos(roll) * s.cam.r[i] + std::sin(roll) * s.cam.u[i], cam.u[i] = std::cos(roll) * s.cam.u[i] - std::sin(roll) * s.cam.r[i];
        const float ahead[3] = {-cam.b[0], -cam.b[1], -cam.b[2]};
        float turn[9], degrees;
        if (!Upright(ahead, cam.u, s.head.u, turn, degrees))
            continue;
        ++turned;
        most = std::max(most, std::fabs(degrees));
        float up[3], still[3], side[3] = {ahead[1] * s.head.u[2] - ahead[2] * s.head.u[1], ahead[2] * s.head.u[0] - ahead[0] * s.head.u[2], ahead[0] * s.head.u[1] - ahead[1] * s.head.u[0]};
        for (int r = 0; r < 3; ++r)
            up[r] = Dot3(turn + 3 * r, cam.u), still[r] = Dot3(turn + 3 * r, ahead) - ahead[r];
        lean = std::max(lean, Dot3(up, s.head.u) > 0.0f ? std::fabs(Dot3(up, side) / Length3(side)) : 1.0f);
        middle = std::max(middle, Length3(still));
        Block block[2];
        for (int e = 0; e < 2; ++e) {
            block[e] = BlockOf(s.head, s.eye[e]);
            float d[3], world[16], relative[16], o[16];
            Delta(s.game, s.eye[e], s.middle, ahead, kVisorNear, 0.0f, 1.0f, d);
            TurnAndMove(turn, s.game, s.eye[e], d, world, relative);
            Mul(block[e].f + 60, relative, o);
            std::memcpy(block[e].f + 60, o, sizeof(o));
        }
        for (const auto& p : Glass(cam, s.game)) {
            float from[3], to[3], x[2], y[2], w[2];
            for (int i = 0; i < 3; ++i)
                from[i] = p[i] - s.game[i];
            for (int r = 0; r < 3; ++r)
                to[r] = Dot3(turn + 3 * r, from);
            const float zz = -Dot3(s.head.b, to);
            if (zz < 0.2f * kVisorNear || !Pixel(block[0], p.data(), false, x[0], y[0], w[0]) || !Pixel(block[1], p.data(), false, x[1], y[1], w[1]))
                continue;
            const float tx = 0.5f * kPixels * (1.0f + Dot3(s.head.r, to) / zz / std::tan(0.5f * kFov)), ty = 0.5f * kPixels * (1.0f - Dot3(s.head.u, to) / zz / std::tan(0.5f * kFov));
            if (tx < 0 || tx > kPixels || ty < 0 || ty > kPixels)
                continue;
            ++drawn;
            apart = std::max(apart, std::hypot(x[0] - x[1], y[0] - y[1]));
            for (int e = 0; e < 2; ++e)
                aim = std::max(aim, std::hypot(x[e] - tx, y[e] - ty));
        }
        // The layer: a mark of the game's at (a, b) is a target that way from its camera; the eye's picture shows the target where the head sees it.
        const float tanUp = std::tan(32.5f * kPi / 180), a = u(rng) * 0.95f, b = u(rng) * 0.95f;
        float target[3], to9[9];
        for (int i = 0; i < 3; ++i)
            target[i] = ahead[i] + cam.r[i] * a * tanUp * kLayerWide + cam.u[i] * b * tanUp;
        Block k = BlockOf(s.head, s.eye[n & 1]);
        k.f[28 + 2] = 0.05f * (n % 3), k.f[28 + 6] = -0.08f * (n % 2);  // (off its middle, as a headset's own pictures are)
        const float vx = Dot3(s.head.r, target), vy = Dot3(s.head.u, target), vz = Dot3(s.head.b, target);
        if (vz > -0.2f || !LayerFor(k.f + 12, k.f + 28, cam.r, cam.u, ahead, tanUp, kLayerWide, to9))
            continue;
        const float at[3] = {(k.f[28] * vx + k.f[30] * vz) / -vz, (k.f[33] * vy + k.f[34] * vz) / -vz, 1.0f};
        const float z = Dot3(to9 + 6, at);
        ++marks;
        mark = std::max(mark, z > 0.0f ? std::max(std::fabs(Dot3(to9, at) / z - a), std::fabs(Dot3(to9 + 3, at) / z - b)) : 9.0f);
    }
    Report("u1", "the glass turned about the aim's line alone, its up the head's as seen along it", turned > 1400 && lean < 1e-3f && middle < 1e-5f && most > 170.0f,
           "%d scenes, up to %.0f degrees: %.5f of a radian off at the worst, the middle moved %.6f", turned, most, lean, middle);
    const float along[3] = {0, 1, 0}, own[3] = {0, 0, -1}, headUp[3] = {0, 1, 0};
    float turn[9], degrees = 1.0f;
    const bool none = Upright(along, own, headUp, turn, degrees);
    Report("u2", "turned, both eyes still see each point at one place, where the turned glass has it; aimed along the head's own up: left as it is",
           drawn > 50000 && apart < 5.0f && aim < 5.0f && !none && degrees == 0.0f && turn[0] == 1.0f && turn[1] == 0.0f, "%d points: %.2f px apart at the worst, %.2f px from its place", drawn,
           apart, aim);
    Report("l1", "a target's mark in the HUD's layer lies on the target for each eye, however the head and the jet are turned", marks > 1000 && mark < 1e-3f, "%d marks, %.5f of the layer's half at the worst",
           marks, mark);
    const Rows same = Turned(0, 0, 0), away = Turned(kPi, 0, 0);
    const float zero[3] = {}, ahead[3] = {0, 0, -1}, centre[3] = {0, 0, 1};
    Block k = BlockOf(away, zero);
    float to9[9];
    const bool behind = LayerFor(k.f + 12, k.f + 28, same.r, same.u, ahead, 0.637f, 2.0f, to9) && Dot3(to9 + 6, centre) < 0.0f;
    const float nothing[16] = {};
    const bool refused = !LayerFor(k.f + 12, nothing, same.r, same.u, ahead, 0.637f, 2.0f, to9) && !LayerFor(k.f + 12, k.f + 28, same.r, same.u, ahead, 0.0f, 2.0f, to9);
    Report("l2", "behind the game's camera: not on the layer", behind, "%d", behind);
    Report("l3", "no projection, or no angle: refused", refused, "%d", refused);
}

void Rest() {
    const float inf = std::numeric_limits<float>::infinity();
    const float bad[3] = {0, inf, 0}, tooFar[3] = {0.8f, 0.7f, 0}, most[3] = {0.26f + 0.30f + 0.04f, 0.2f, 0.1f};
    Report("s1", "refused: not finite, over a metre; taken: the sway, the head's room and half the eye distance together", !Sane(bad) && !Sane(tooFar) && Sane(most), "%.2f m", Length3(most));

    HeldAhead h;
    float out[3];
    const bool before = h.Get(std::vector<float>(9, 0.0f).data(), out);
    const Rows jet = Turned(0.4f, 0.2f, 0.9f), later = Turned(0.6f, -0.1f, 0.3f);
    float frame[9], next[9];
    for (int i = 0; i < 3; ++i)
        frame[i] = jet.r[i], frame[3 + i] = jet.u[i], frame[6 + i] = jet.b[i], next[i] = later.r[i], next[3 + i] = later.u[i], next[6 + i] = later.b[i];
    float ahead[3], wanted[3];
    for (int i = 0; i < 3; ++i)
        ahead[i] = 0.6f * jet.r[i] - 0.8f * jet.b[i], wanted[i] = 0.6f * later.r[i] - 0.8f * later.b[i];
    h.Fresh(frame, ahead);
    const bool have = h.Get(next, out);
    Report("a1", "where the camera looks held in the jet's own frame, turned with it", !before && have && std::fabs(Dot3(out, wanted) - 1.0f) < 1e-5f, "%.6f", Dot3(out, wanted));

    const Shape mesh{48, 49152, false, true};
    Shape particles = mesh, other = mesh, small = mesh, strip = mesh, pooled = mesh;
    particles.dynamic = true, other.stride = 40, small.bytes = 4800, strip.triangles = false, pooled.bytes = 4 << 20;
    Report("v1", "the mesh's own vertices taken, in a buffer of its own or a shared one; a refilled buffer (256 quads of particles come to 1536 indices too), another stride, a short buffer, a strip refused",
           VisorShape(mesh) && VisorShape(pooled) && !VisorShape(particles) && !VisorShape(other) && !VisorShape(small) && !VisorShape(strip), "stride %u, %u vertices", kVisorStride, kVisorVertices);
}

void Words_() {
    struct Case {
        const char* line;
        bool taken;
        int on;
        float depth, scale;
        int log, boxes, roll = 1;
        float boxScale = 1.0f, boxWide = 2.0f;
        int boxLag = 0;
    };
    const Case cases[] = {{"jethud 0", true, 0, 0, 1, 0, 1},          {"jethud 1", true, 1, 0, 1, 0, 1},        {"jethud", true, 1, 0, 1, 0, 1},
                          {"jethud 2\r", true, 2, 0, 1, 0, 1},        {"jethuddepth 2.5", true, 1, 2.5f, 1, 0, 1}, {"jethuddepth", true, 1, 2, 1, 0, 1},
                          {"jethuddepth 0", true, 1, 0, 1, 0, 1},     {"jethudscale 0.8", true, 1, 0, 0.8f, 0, 1}, {"jethudlog 1", true, 1, 0, 1, 1, 1},
                          {"jethudlog", true, 1, 0, 1, 1, 1},         {"jethudboxes 0", true, 1, 0, 1, 0, 0},    {"huddepth 2", false, 1, 0, 1, 0, 1},
                          {"hudscale 0.8", false, 1, 0, 1, 0, 1},     {"jetseat 0", false, 1, 0, 1, 0, 1},       {"jethead 0", false, 1, 0, 1, 0, 1},
                          {"jetlog 30", false, 1, 0, 1, 0, 1},        {"", false, 1, 0, 1, 0, 1},                {"myjethud 0", false, 1, 0, 1, 0, 1},
                          {"jethuddepth 0.1", true, 1, 0.5f, 1, 0, 1}, {"jethudscale 9", true, 1, 0, 1.5f, 0, 1}, {"jethud 7", true, 2, 0, 1, 0, 1},
                          {"jethud -1", true, 0, 0, 1, 0, 1},         {"jethudboxes 2", true, 1, 0, 1, 0, 2},    {"jethudboxes", true, 1, 0, 1, 0, 1},
                          {"jethudroll 0", true, 1, 0, 1, 0, 1, 0},   {"jethudroll", true, 1, 0, 1, 0, 1, 1},    {"jethudboxscale 1.1", true, 1, 0, 1, 0, 1, 1, 1.1f},
                          {"jethudboxscale 0.9 1.78", true, 1, 0, 1, 0, 1, 1, 0.9f, 1.78f}, {"jethudboxscale", true, 1, 0, 1, 0, 1}, {"jethudboxlag 2", true, 1, 0, 1, 0, 1, 1, 1, 2, 2},
                          {"jethudboxlag 99", true, 1, 0, 1, 0, 1, 1, 1, 2, kMostLag}};
    int right = 0, n = 0;
    std::string wrong;
    for (const Case& c : cases) {
        Words w;
        const bool taken = ReadLine(c.line, w);
        w = Kept(w);
        const bool ok = taken == c.taken && w.on == c.on && std::fabs(w.depth - c.depth) < 1e-5f && std::fabs(w.scale - c.scale) < 1e-5f && w.log == c.log && w.boxes == c.boxes && w.roll == c.roll &&
                        std::fabs(w.boxScale - c.boxScale) < 1e-5f && std::fabs(w.boxWide - c.boxWide) < 1e-5f && w.boxLag == c.boxLag;
        right += ok;
        ++n;
        if (!ok)
            wrong += std::string(" [") + c.line + "]";
    }
    const Words d;
    Report("w1", "weapon.txt's lines", right == n && d.on == 1 && d.depth == 0.0f && d.scale == 1.0f && d.log == 0 && d.boxes == 1 && d.roll == 1 && d.boxLag == 0, "%d of %d%s; on by default, at infinity", right, n, wrong.c_str());
    Words w;
    w.depth = std::numeric_limits<float>::quiet_NaN(), w.scale = -1.0f;
    w = Kept(w);
    Report("w2", "numbers out of reason: at infinity, its own size; the depths kept to the HUD's", w.depth == 0.0f && w.scale == 1.0f && kNearestDepth == eyefx::kNearestHud && kFarthestDepth == eyefx::kFarthestHud,
           "%.1f %.1f", w.depth, w.scale);
}

void Wiring() {
    const std::string skin = ReadSource("src\\skin.cpp"), effects = ReadSource("src\\effects.cpp"), views = ReadSource("src\\views.cpp"), overlay = ReadSource("src\\overlay.cpp"),
                      shaders = ReadSource("src\\shaders.cpp"), draw = ReadSource("src\\jethuddraw.cpp");
    if (skin.empty() || effects.empty() || views.empty() || overlay.empty() || shaders.empty() || draw.empty()) {
        std::printf("x1   SKIP  src\\ not read here (run from the project's folder or a worktree)\n");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    const size_t reader = skin.find("jethud::ReadLine(line, jetHud)"), hud = skin.find("std::strstr(line, \"huddepth\")");
    const bool words = reader != std::string::npos && hud != std::string::npos && reader < hud && has(skin, "    jethud::SetWords(jetHud);") && has(skin, "jethud::SetWords(jethud::Words{});");
    const size_t scope = skin.find("    if (scopeview::Drawing()) {  // the view through a scope"), ours = skin.find("    if (jethud::Wants(count, start) && jethud::Draw(which, ctx, count, start, base, 1,");
    const bool draws = scope != std::string::npos && ours != std::string::npos && scope < ours && has(skin, "jethud::NoteView(p.resource, t_viewConstants.bytes);") &&
                       has(effects, "jethud::Draw(0, c, count, start, base, instances,") && has(effects, "jethud::Draw(1, c, count, start, base, instances,") &&
                       has(effects, "effects::DrawMovedBy(which, ctx, d, g_moveMatrices.load(std::memory_order_relaxed), draw)") && has(shaders, "jethud::NoteShader(*out, code, size);");
    const size_t moved = views.find("m[12 + i] += main[i] * offset;"), noted = views.find("jethud::NoteBuild(jetMoved ? &jet : nullptr, gameEye, rowsLeft ? nullptr : built.gameRows");
    const bool built = moved != std::string::npos && noted != std::string::npos && moved < noted;
    const bool boxes = has(overlay, "jethud::KeepOrange()") && has(overlay, "jethud::LayerReady()") && has(overlay, "jethud::TakeLayer(layer)") && has(overlay, "jethud::HudDepth(g_hudDepth");
    const bool seat = has(draw, "mountseat::Jet() == jetseat::Kind::kBack;") && has(draw, "effects::DrawMovedBy(which, ctx, move, 1 | 2, draw, resource, moved)");
    Report("x1", "wired: the words read before the HUD's own; the draw after the scope's check, both kinds of it, the views and the shaders noted; the builds noted once the eyes stand where they are; the boxes; the back seat alone",
           words && draws && built && boxes && seat, "words %d, draws %d, builds %d, boxes %d, seat %d", words, draws, built, boxes, seat);
}

void Time() {
    std::mt19937 rng(3);
    Ring ring;
    for (int n = 0; n < 8; ++n) {
        const Scene s = MakeScene(rng);
        Build b;
        std::memcpy(b.eye, s.eye, sizeof(b.eye));
        ring.Note(b);
    }
    const Scene s = MakeScene(rng);
    float block[72] = {}, sum = 0.0f;
    WorldOf(s.cam, s.game, block);
    double us = 1e9;  // (the best of many short runs: the machine is busy with other builds at times)
    constexpr int kTimes = 200;
    for (int run = 0; run < 500; ++run) {
        const auto from = std::chrono::steady_clock::now();
        for (int n = 0; n < kTimes; ++n) {
            Found f;
            Placement p;
            float nearest, c[3], d[3];
            ring.Match(s.eye[n & 1], f);
            FindPlacement(block, 72, s.game, kVisorFarthest, p, nearest);
            CameraOf(p, kVisorHung, c);
            Delta(c, s.eye[n & 1], s.middle, p.ahead, kVisorNear, 0.0f, 1.0f, d);
            sum += d[0] + f.off;
        }
        us = std::min(us, std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - from).count() / kTimes);
    }
    Report("z1", "a draw's working out", us < 5.0 && std::isfinite(sum), "%.3f us", us);
}

}  // namespace

int main() {
    Ring_();
    Place();
    Move();
    UprightAndLayer();
    Rest();
    Words_();
    Wiring();
    Time();
    std::printf("jethudtest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
