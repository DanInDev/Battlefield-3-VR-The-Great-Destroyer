// The laser's dot (src/laserdot.h, docs/research/laser-dot.md section 10), without the game:
//   l1  the line from the gun's pose: random gun frames composed with the 870's beam bone give E and D (to 0.01 mm and 0.001 degrees), X and Y square
//       to it; the beam's draw told from the rest: the 870 at its table's place, every held row, 3.5 cm off a measured emitter, a sight's own draw,
//       10 degrees off, too near, off the axis, a gun not in the table, another key; the ACOG's chevron (12/0 too) while the game has the ACOG zoomed
//       (not told as a sight's own then), at the ACOG's socket on each held gun of the table: none its beam, every gun's own beam still told; the
//       emitters read in the game on four of the guns (survey 1, 2026-12-16), each the table's, against their recordings' own lines too (SKIP without
//       build\survey's); the 870, the MP7, the G36C, the SG 553 and the P90 by their own headers: the row of each has its header's body number, and its
//       beam starts on its frame behind its muzzle
//   l2  the hit and the cut: a wall square at 10 m, one at 60 degrees crossed exactly, grazing (|D.N| < 0.02) and a crossing too far from the hit fall
//       back to the hit's distance, no hit, stale (> 400 ms) or not yet back none; the margins; the player's own body and glass passed, 3 links at
//       most; the world into a draw and back with a placing to 1e-5 m
//   l3  the size in each eye (2400 px over 106 degrees, each eye's own off-centre window): never under 1.5 px, 2-4 px at 1-2 m, 3-6 px from 5 to 200 m
//       near the middle, the eyes within 10%; the strip round every dot; the strip cut where the line goes behind the eye, a square seen end-on, none
//       for a line all behind
//   l4  the real draw on Windows' software device (WARP): a 512x512 RGBA16F picture and its typeless depth (24/8 and 32/8) holding a wall at 5 m, a
//       pole beside the line at 3 m, the gun's pixels (stencil 0x20, depth near 0) and sky; both eyes: the dot's middle within 0.5 px of the line's
//       crossing with the wall, its width as l3 says, nothing on the gun, the sky, the pole or the wall past a cut, alpha untouched, the two eyes on
//       one world point; every piece of the game-like state (ranged constant buffers) read back as bound; the depth found bound to the pixel shader
//       with no DSV (the sky's way); refused with two targets or a UAV, nothing changed; the HLSL compiles
//   l5  hiding the game's dot (H2): laserdot 0 or 2 never, unarmed never, the player's light hidden, an enemy's 5 m off kept, the flashlight (another
//       texture) kept, not learned kept
//   l6  the gates: no beam no draw, the view not known, a lying gun, a scope; a dot parked for the sky drawn only in its eye and frame; said once
//   l7  the wiring read from src (SKIP where the sources aren't): each hook in its place in skin.cpp, effects.cpp, xr_runtime.cpp and ground.cpp (so a
//       merge that drops or moves one fails here), off with no weapon.txt and with no line, and no address of the game's in the dot's own files (the
//       game's update of 2026-12-10 moved them all: what reaches the game goes by gamebuild.h's table)
// Usage: laserdottest   (from the project's folder or the worktree for l7; the rest anywhere). The exit code is the number of failed checks.

#include <windows.h>
#include <d3d11_1.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <random>
#include <string>
#include <vector>

#include "../src/g36crows.h"
#include "../src/laserdotdraw.h"
#include "../src/laserdotmath.h"
#include "../src/laserrows.h"
#include "../src/mp7rows.h"
#include "../src/p90rows.h"
#include "../src/r870rows.h"
#include "../src/sg553rows.h"

namespace {

int g_failed = 0, g_counted = 0, g_skipped = 0;

void Skip(const char* id, const char* what) {
    std::printf("%-4s SKIP  %s\n", id, what);
    ++g_skipped;
}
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

constexpr float kPi = 3.14159265358979f;
constexpr float kDeg = kPi / 180.0f;

// ---- Small sums (rows, as skin.cpp keeps them) ----
void Compose12(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 4; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j] + (j == 3 ? a[i * 4 + 3] : 0.0f);
    std::memcpy(out, r, sizeof(r));
}
void Rotation(const float* axisIn, float angle, const float* at, float* out) {
    float a[3] = {axisIn[0], axisIn[1], axisIn[2]};
    laserdot::Normalise3(a);
    const float c = std::cos(angle), s = std::sin(angle), t = 1.0f - c;
    const float x = a[0], y = a[1], z = a[2];
    const float m[12] = {t * x * x + c,     t * x * y - s * z, t * x * z + s * y, at[0], t * x * y + s * z, t * y * y + c,
                         t * y * z - s * x, at[1],             t * x * z - s * y, t * y * z + s * x, t * z * z + c,     at[2]};
    std::memcpy(out, m, sizeof(m));
}
void Point12(const float* m, const float* p, float* out) {
    for (int r = 0; r < 3; ++r)
        out[r] = m[r * 4] * p[0] + m[r * 4 + 1] * p[1] + m[r * 4 + 2] * p[2] + m[r * 4 + 3];
}
float Dist(const float* a, const float* b) {
    const float d[3] = {a[0] - b[0], a[1] - b[1], a[2] - b[2]};
    return laserdot::Length3(d);
}
// The angle between two directions, by atan2 of their cross and dot (in doubles): the arc cosine of a float's dot can't tell anything under 0.03
// degrees.
float AngleDeg(const float* a, const float* b) {
    const double x = static_cast<double>(a[1]) * b[2] - static_cast<double>(a[2]) * b[1], y = static_cast<double>(a[2]) * b[0] - static_cast<double>(a[0]) * b[2],
                 z = static_cast<double>(a[0]) * b[1] - static_cast<double>(a[1]) * b[0];
    const double dot = static_cast<double>(a[0]) * b[0] + static_cast<double>(a[1]) * b[1] + static_cast<double>(a[2]) * b[2];
    return static_cast<float>(std::atan2(std::sqrt(x * x + y * y + z * z), dot) * 57.29577951308232);
}

// ---- An eye: its view-projection of the arms' space (x right, y up, z back: forward is -z), as the game's (depth d = k - n / s: s the distance
// ahead), and its viewToArms (columns right, up, back; the eye's place the fourth) ----
struct Eye {
    float vp[16];
    float viewToArms[12];
    float O[3];
};
Eye MakeEye(float ox, float tanL, float tanR, float tanD, float tanU) {
    Eye e{};
    e.O[0] = ox, e.O[1] = 0.0f, e.O[2] = 0.0f;
    const float n = 0.06f, k = 1.00001f;
    const float sx = 2.0f / (tanL + tanR), cx = (tanR - tanL) / (tanL + tanR);
    const float sy = 2.0f / (tanD + tanU), cy = (tanU - tanD) / (tanD + tanU);
    const float P[16] = {sx, 0.0f, cx, 0.0f, 0.0f, sy, cy, 0.0f, 0.0f, 0.0f, -k, -n, 0.0f, 0.0f, -1.0f, 0.0f};
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            e.vp[r * 4 + c] = P[r * 4 + c];
        e.vp[r * 4 + 3] = P[r * 4 + 3] - (P[r * 4] * e.O[0] + P[r * 4 + 1] * e.O[1] + P[r * 4 + 2] * e.O[2]);
    }
    const float v[12] = {1.0f, 0.0f, 0.0f, e.O[0], 0.0f, 1.0f, 0.0f, e.O[1], 0.0f, 0.0f, 1.0f, e.O[2]};
    std::memcpy(e.viewToArms, v, sizeof(v));
    return e;
}
// The headset's eyes: 2400 px over 106 degrees across (55 out, 51 in), 106 up and down.
Eye HeadsetEye(int which) {
    const float out = std::tan(55.0f * kDeg), in = std::tan(51.0f * kDeg), ud = std::tan(53.0f * kDeg);
    return which == 0 ? MakeEye(-0.032f, out, in, ud, ud) : MakeEye(0.032f, in, out, ud, ud);
}
// The WARP test's eyes: narrower (30 degrees), so a dot is several pixels across in 512.
Eye NarrowEye(int which) {
    const float out = std::tan(16.0f * kDeg), in = std::tan(14.0f * kDeg), ud = std::tan(15.0f * kDeg);
    return which == 0 ? MakeEye(-0.032f, out, in, ud, ud) : MakeEye(0.032f, in, out, ud, ud);
}

laserdot::Line LineThrough(const float* E, const float* to) {
    laserdot::Line l;
    float D[3] = {to[0] - E[0], to[1] - E[1], to[2] - E[2]};
    laserdot::Normalise3(D);
    std::memcpy(l.E, E, sizeof(l.E));
    std::memcpy(l.D, D, sizeof(l.D));
    // X, Y: square to D, X as near the arms' x as can be.
    float x[3] = {1.0f, 0.0f, 0.0f};
    const float a = laserdot::Dot3(x, D);
    for (int i = 0; i < 3; ++i)
        x[i] -= a * D[i];
    laserdot::Normalise3(x);
    float y[3];
    laserdot::Cross3(D, x, y);
    std::memcpy(l.X, x, sizeof(l.X));
    std::memcpy(l.Y, y, sizeof(l.Y));
    return l;
}

// ---- l1: the line from the gun's pose, and which draw is the beam ----
bool Source(const char* relative, std::string& out);  // (a file of this project: l7's, below)
void RowLine() {
    std::mt19937 rng(1209);
    std::uniform_real_distribution<float> u(-1.0f, 1.0f);
    const laserrows::LaserRow* r870 = laserrows::RowOf(12246);
    float rel0[12];
    const float tiltAxis[3] = {1.0f, 0.0f, 0.0f};
    Rotation(tiltAxis, -0.30f * kDeg, r870->emitter, rel0);
    float worstE = 0.0f, worstD = 0.0f, worstSquare = 0.0f;
    bool allMade = true;
    for (int n = 0; n < 1000; ++n) {
        float axis[3] = {u(rng), u(rng), u(rng)};
        if (laserdot::Length3(axis) < 0.1f)
            axis[0] = 1.0f;
        const float at[3] = {2.0f * u(rng), 2.0f * u(rng), 2.0f * u(rng)};
        float frame[12], game[12];
        Rotation(axis, kPi * u(rng), at, frame);
        Compose12(frame, rel0, game);
        laserdot::Line l;
        if (!laserdot::LineFromBone(game, l)) {
            allMade = false;
            continue;
        }
        float wantE[3], wantD[3];
        Point12(frame, r870->emitter, wantE);
        const float z[3] = {rel0[2], rel0[6], rel0[10]};
        for (int i = 0; i < 3; ++i)
            wantD[i] = frame[i * 4] * z[0] + frame[i * 4 + 1] * z[1] + frame[i * 4 + 2] * z[2];
        worstE = std::max(worstE, Dist(l.E, wantE));
        worstD = std::max(worstD, AngleDeg(l.D, wantD));
        worstSquare = std::max({worstSquare, std::fabs(laserdot::Dot3(l.X, l.D)), std::fabs(laserdot::Dot3(l.Y, l.D)), std::fabs(laserdot::Dot3(l.X, l.Y)),
                                std::fabs(laserdot::Length3(l.X) - 1.0f), std::fabs(laserdot::Length3(l.Y) - 1.0f)});
    }
    Report("l1", "the line from 1000 random gun frames x the 870's beam bone", allMade && worstE < 1e-5f && worstD < 0.001f && worstSquare < 1e-5f,
           "E off by %.4f mm at most, D by %.5f degrees, X and Y square and unit to %.1e", worstE * 1000.0f, worstD, worstSquare);

    // The beam's bone on the frame back from the game's (inverse(frame) . game), as hook 1 makes rel0.
    {
        float axis[3] = {0.3f, -0.8f, 0.5f}, at[3] = {12.5f, 1.7f, -30.25f}, frame[12], game[12];
        Rotation(axis, 1.1f, at, frame);
        Compose12(frame, rel0, game);
        double inverseD[12];
        float inverse[12], back[12];
        const bool inverted = laserdot::InvertPlacing(frame, inverseD);
        for (int i = 0; i < 12; ++i)
            inverse[i] = static_cast<float>(inverseD[i]);
        Compose12(inverse, game, back);
        float most = 0.0f;
        for (int i = 0; i < 12; ++i)
            most = std::max(most, std::fabs(back[i] - rel0[i]));
        const laserdot::BeamCheck c = laserdot::IsBeam(12, 0, 12246, false, back, nullptr);
        Report("l1", "rel0 = inverse(frame) . the game's bone 0, then told the 870's beam", inverted && most < 1e-5f && c.verdict == laserdot::kBeam,
               "rel0 back to %.1e; %s, %.2f mm off the table's emitter, %.3f degrees off its z", most, laserdot::VerdictName(c.verdict), c.offTable * 1000.0f,
               c.degreesOff);
    }

    struct Case {
        const char* what;
        unsigned count, start, kind;
        bool sightOwn;
        float move[3];
        float turn;  // degrees about x
        bool measured;
        int want;
    };
    const Case cases[] = {
        {"the 870 at its table's place", 12, 0, 12246, false, {0, 0, 0}, -0.3f, false, laserdot::kBeam},
        {"the 870 2.5 cm off its measured emitter", 12, 0, 12246, false, {0.025f, 0, 0}, -0.3f, true, laserdot::kBeam},
        {"the 870 3.5 cm off its measured emitter", 12, 0, 12246, false, {0.035f, 0, 0}, -0.3f, true, laserdot::kOffEmitter},
        {"the 870 3.5 cm off, none measured yet (the axis rule alone)", 12, 0, 12246, false, {0.035f, 0, 0}, -0.3f, false, laserdot::kBeam},
        {"a sight's own draw (the ACOG's chevron is 12/0 too)", 12, 0, 12246, true, {0, 0, 0}, 0.0f, false, laserdot::kSightsOwn},
        {"pointing 10 degrees off the gun", 12, 0, 12246, false, {0, 0, 0}, 10.0f, false, laserdot::kNotAlong},
        {"starting 0.2 m ahead (too near)", 12, 0, 12246, false, {0, 0, -0.6657f}, 0.0f, false, laserdot::kNotAhead},
        {"starting 0.44 m ahead (too near still: the least is 0.45)", 12, 0, 12246, false, {0, 0, -0.4257f}, 0.0f, false, laserdot::kNotAhead},
        {"starting 0.46 m ahead", 12, 0, 12246, false, {0, 0, -0.4057f}, 0.0f, false, laserdot::kBeam},
        {"starting 0.2 m off the axis", 12, 0, 12246, false, {0.2f, 0, 0}, 0.0f, false, laserdot::kOffAxis},
        {"a gun not in the table", 12, 0, 99999, false, {0, 0, 0}, 0.0f, false, laserdot::kNotLaserGun},
        {"a row not held yet (body 0)", 12, 0, 0, false, {0, 0, 0}, 0.0f, false, laserdot::kNotLaserGun},
        {"its depth draw 12/12", 12, 12, 12246, false, {0, 0, 0}, 0.0f, false, laserdot::kNotItsKey},
    };
    for (const Case& k : cases) {
        float r[12];
        const float place[3] = {r870->emitter[0] + k.move[0], r870->emitter[1] + k.move[1], r870->emitter[2] + k.move[2]};
        Rotation(tiltAxis, k.turn * kDeg, place, r);
        const laserdot::BeamCheck c = laserdot::IsBeam(k.count, k.start, k.kind, k.sightOwn, r, k.measured ? r870->emitter : nullptr);
        Report("l1", k.what, c.verdict == k.want, "%s (wanted: %s)", laserdot::VerdictName(c.verdict), laserdot::VerdictName(k.want));
    }
    // Every held row at its own table's place is told its beam; the rows not held yet are no row.
    int held = 0, told = 0, unheld = 0, none = 0;
    for (const laserrows::LaserRow& row : laserrows::kRows) {
        if (!row.body) {
            ++unheld;
            none += laserrows::RowOf(row.body) == nullptr;
            continue;
        }
        ++held;
        float r[12];
        Rotation(tiltAxis, row.lightPitch * kDeg, row.emitter, r);
        told += laserdot::IsBeam(12, 0, row.body, false, r, nullptr).verdict == laserdot::kBeam;
    }
    Report("l1", "every held row's beam told at its table's emitter; the rows not held yet no row",
           held == 8 && told == held && unheld == 3 && none == unheld, "%d of %d held rows told; %d of %d not held yet are no row", told, held, none, unheld);

    // The ACOG's chevron while the game has the ACOG zoomed (the review of 2026-12-16): 12/0 as the beam, along the gun, its bone the ACOG's socket on the
    // gun's Wep_Root (read from each gun's own blueprint, the held guns of the table: every one has an ACOG), and not told as a sight's own draw (zoomed
    // the ACOG is another model, whose body isn't the sights' table's). With the least distance 0.3, as it was, every one of them was the gun's beam.
    {
        struct Chevron {
            unsigned body;
            float at[3];
        };
        const Chevron chevrons[] = {{12246, {0.0f, 0.1228f, 0.4150f}}, {14970, {-0.0021f, 0.0717f, 0.3380f}},   {21585, {0.0f, 0.0895f, 0.3311f}},
                                    {19314, {0.0f, 0.0810f, 0.3616f}}, {mp7rows::kBody, {0.0f, 0.0409f, 0.3368f}}, {g36crows::kBody, {0.0f, 0.0929f, 0.3776f}},
                                    {sg553rows::kBody, {-0.0023f, 0.0432f, 0.3904f}}, {p90rows::kBody, {0.0f, 0.0865f, 0.4179f}}};
        int asked = 0, refused = 0, asBefore = 0;
        float furthest = 0.0f, nearestBeam = 9.0f;
        std::string taken;
        for (const laserrows::LaserRow& row : laserrows::kRows) {
            if (!row.body)
                continue;
            nearestBeam = std::min(nearestBeam, row.emitter[2]);
            for (const Chevron& c : chevrons) {
                if (c.body != row.body)
                    continue;
                ++asked;
                const float r[12] = {1.0f, 0.0f, 0.0f, c.at[0], 0.0f, 1.0f, 0.0f, c.at[1], 0.0f, 0.0f, 1.0f, c.at[2]};
                const laserdot::BeamCheck told = laserdot::IsBeam(12, 0, row.body, false, r, nullptr);
                refused += told.verdict == laserdot::kNotAhead;
                if (told.verdict == laserdot::kBeam)
                    taken += std::string(taken.empty() ? "" : ", ") + row.name;
                asBefore += told.degreesOff <= 5.0f && told.ahead >= 0.3f && told.ahead <= 1.2f && told.offAxis <= 0.15f;
                furthest = std::max(furthest, c.at[2]);
            }
        }
        Report("l1", "the ACOG's chevron with the ACOG zoomed, at its socket on each held gun of the table: none of them its beam", asked == 8 && refused == asked,
               "%d of %d refused as too near%s%s (with the least distance 0.3, as before, %d of them were the beam)", refused, asked, taken.empty() ? "" : "; taken for the beam: ",
               taken.c_str(), asBefore);
        // Two of those places as the game had them, the ACOG zoomed (Comrades, 2026-12-16, 09:20 and 09:22: build\survey\g36c_ACOG_glass.txt,
        // sg553_ACOG_glass.txt): the eye on the gun's frame (the G36C's from its own draw, "Glass 108/21105: the view in its bone 0", its frame; the SG
        // 553's from "Held gun: 17937: the view on its frame", said to three places) less the eye in the chevron's own bone ("Glass 12/0: the view in its
        // bone 0"), the two unturned against each other. To a millimetre, for those three places.
        struct Seen {
            unsigned body;
            float onFrame[3], inBone[3];
        };
        const Seen seen[] = {{g36crows::kBody, {-0.0001f, 0.1249f, 0.1132f}, {-0.0001f, 0.0320f, -0.2644f}},
                             {sg553rows::kBody, {-0.003f, 0.076f, 0.135f}, {-0.0002f, 0.0326f, -0.2556f}}};
        float apart = 0.0f;
        int found = 0;
        for (const Seen& s : seen)
            for (const Chevron& c : chevrons)
                if (c.body == s.body) {
                    ++found;
                    for (int k = 0; k < 3; ++k)
                        apart = std::max(apart, std::fabs(s.onFrame[k] - s.inBone[k] - c.at[k]));
                }
        Report("l1", "the chevron's place on the G36C and the SG 553 as the game had it zoomed: the table's", found == 2 && apart < 0.001f, "at z %.4f and %.4f, %.1f mm apart at most",
               seen[0].onFrame[2] - seen[0].inBone[2], seen[1].onFrame[2] - seen[1].inBone[2], apart * 1000.0f);
        Report("l1", "the least distance between the two: 3 cm past the furthest chevron, 4 cm and more short of the nearest beam",
               laserdot::kNearestStart - furthest > 0.03f && nearestBeam - laserdot::kNearestStart > 0.04f, "the furthest chevron %.4f m ahead, the least %.2f, the nearest beam %.4f",
               furthest, laserdot::kNearestStart, nearestBeam);
    }

    // The emitters read in the game (survey 1, Comrades, 2026-12-16): four rows' and no other's, each the table's own, each one's beam told with it as
    // laserdot.cpp gives it to IsBeam (within 3 cm of it); then every reading in the surveys' own lines.
    {
        struct Read {
            unsigned body;
            const char* record;
        };
        const Read reads[] = {{19314, "ump45_laser.txt"}, {g36crows::kBody, "g36c_laser.txt"}, {sg553rows::kBody, "sg553_laser.txt"}, {p90rows::kBody, "p90_laser.txt"}};
        int marked = 0, theirs = 0, withIt = 0, empty = 0;
        float apart = 0.0f;
        for (int i = 0; i < laserrows::kRowCount; ++i) {
            const laserrows::LaserRow& row = laserrows::kRows[i];
            const float* at = laserrows::kMeasuredEmitter[i];
            if (!laserrows::kEmitterMeasured[i]) {
                empty += at[0] == 0.0f && at[1] == 0.0f && at[2] == 0.0f;
                continue;
            }
            ++marked;
            for (const Read& r : reads)
                theirs += r.body == row.body;
            apart = std::max(apart, Dist(at, row.emitter));
            const float there[12] = {1.0f, 0.0f, 0.0f, row.emitter[0], 0.0f, 1.0f, 0.0f, row.emitter[1], 0.0f, 0.0f, 1.0f, row.emitter[2]};
            withIt += laserdot::IsBeam(12, 0, row.body, false, there, at).verdict == laserdot::kBeam;
        }
        Report("l1", "the emitters read in the game (survey 1, 2026-12-16): the UMP-45's, the G36C's, the SG 553's and the P90's, each its table's, its beam told by it; "
                     "no other gun's",
               marked == 4 && theirs == 4 && withIt == 4 && apart < 0.001f && empty == laserrows::kRowCount - 4,
               "%d rows marked, %d of them those four, %d told, %.2f mm off the table's at most; %d rows left empty", marked, theirs, withIt, apart * 1000.0f, empty);
        static const char* const kOn = "its bone on the gun's frame at (";
        int files = 0, readings = 0, fewest = 1000;
        float off = 0.0f;
        std::string without;
        for (const Read& r : reads) {
            std::string lines;
            if (!Source((std::string("build\\survey\\") + r.record).c_str(), lines)) {
                without += std::string(without.empty() ? "" : ", ") + r.record;
                continue;
            }
            ++files;
            int here = 0;
            for (size_t at = lines.find(kOn); at != std::string::npos; at = lines.find(kOn, at + 1)) {
                float v[3] = {};
                if (std::sscanf(lines.c_str() + at + std::strlen(kOn), "%f %f %f", &v[0], &v[1], &v[2]) != 3)
                    continue;
                ++here;
                off = std::max(off, Dist(v, laserrows::kMeasuredEmitter[laserrows::IndexOf(laserrows::RowOf(r.body))]));
            }
            readings += here;
            fewest = std::min(fewest, here);
        }
        if (files)
            Report("l1", "those four emitters in the surveys' own lines (build\\survey)", fewest >= 16 && off < 6e-5f, "%d readings of %d guns, %.3f mm off at most%s%s", readings,
                   files, off * 1000.0f, without.empty() ? "" : "; not there: ", without.c_str());
        else
            Skip("l1", "those four emitters in the surveys' own lines: none in build\\survey (ump45_laser.txt, g36c_laser.txt, sg553_laser.txt, p90_laser.txt)");
    }

    // Each gun whose body its own header has: its row by that number, under its own name, its beam told on the frame the mod holds it by (each is held
    // by its Wep_Root, which the emitters are on): the start behind its muzzle, on the gun.
    struct Gun {
        const char* name;
        unsigned body;
        const float* muzzle;
    };
    const Gun guns[] = {{"870 MCS", r870rows::kBody, r870rows::kMuzzle}, {"MP7", mp7rows::kBody, mp7rows::kMuzzle}, {"G36C", g36crows::kBody, g36crows::kMuzzle},
                        {"SG 553", sg553rows::kBody, sg553rows::kMuzzle}, {"P90", p90rows::kBody, p90rows::kMuzzle}};
    for (const Gun& g : guns) {
        const laserrows::LaserRow* row = laserrows::RowOf(g.body);
        float r[12] = {}, behind = -1.0f, across = -1.0f;
        laserdot::BeamCheck c;
        if (row) {
            const float none3[3] = {1.0f, 0.0f, 0.0f};
            Rotation(none3, 0.0f, row->emitter, r);
            c = laserdot::IsBeam(12, 0, g.body, false, r, nullptr);
            behind = g.muzzle[2] - row->emitter[2];
            const float d[3] = {row->emitter[0] - g.muzzle[0], row->emitter[1] - g.muzzle[1], 0.0f};
            across = laserdot::Length3(d);
        }
        char what[160];
        std::snprintf(what, sizeof(what), "the %s by its own header's body: its row, its beam told on its frame, its start behind its muzzle", g.name);
        Report("l1", what, row && std::strcmp(row->name, g.name) == 0 && c.verdict == laserdot::kBeam && behind > 0.0f && behind < 0.2f && across < 0.08f,
               "%u: %s; %s, %.1f cm behind its muzzle, %.1f cm beside its bore", g.body, row ? row->name : "no row", laserdot::VerdictName(c.verdict),
               behind * 100.0f, across * 100.0f);
    }
}

// ---- l2: the hit and the cut ----
void RowCut() {
    const float E[3] = {0.1f, -0.2f, 0.3f}, ahead[3] = {0.1f, 0.05f, 1.0f};
    float D[3] = {ahead[0], ahead[1], ahead[2]};
    laserdot::Normalise3(D);
    const float to[3] = {E[0] + D[0], E[1] + D[1], E[2] + D[2]};
    const laserdot::Line l = LineThrough(E, to);
    const float tanHalf = laserrows::kTanHalf;
    // A wall square at 10 m.
    {
        const float H[3] = {E[0] + 10.0f * D[0], E[1] + 10.0f * D[1], E[2] + 10.0f * D[2]}, N[3] = {-D[0], -D[1], -D[2]};
        const laserdot::Cut c = laserdot::CutFromHit(l, H, N, 20.0f, tanHalf);
        const float margin = 0.1f + 0.05f * 10.0f + 10.0f * tanHalf;
        Report("l2", "a wall square at 10 m", c.have && c.crossing && std::fabs(c.cut - 10.0f) < 1e-4f && std::fabs(c.margin - margin) < 1e-5f &&
                                                   std::fabs(c.tFar - (10.0f + margin)) < 1e-4f,
               "cut %.4f m (crossing %d), margin %.4f (wanted %.4f), far end %.4f", c.cut, c.crossing, c.margin, margin, c.tFar);
    }
    // A wall at 60 degrees to the line, its hit 0.3 m off where this frame's line crosses it (an older ray's): the crossing exactly.
    float u[3];  // in the plane
    float N60[3];
    {
        const float side[3] = {l.X[0], l.X[1], l.X[2]};
        for (int i = 0; i < 3; ++i)
            N60[i] = -std::cos(60.0f * kDeg) * D[i] + std::sin(60.0f * kDeg) * side[i];
        laserdot::Normalise3(N60);
        laserdot::Cross3(N60, l.Y, u);
        laserdot::Normalise3(u);
        const float P0[3] = {E[0] + 7.0f * D[0], E[1] + 7.0f * D[1], E[2] + 7.0f * D[2]};
        const float H[3] = {P0[0] + 0.3f * u[0], P0[1] + 0.3f * u[1], P0[2] + 0.3f * u[2]};
        const laserdot::Cut c = laserdot::CutFromHit(l, H, N60, 30.0f, tanHalf);
        const float dn = std::fabs(laserdot::Dot3(D, N60));
        const float margin = 0.1f + 0.05f * 7.0f + 7.0f * tanHalf / dn;
        Report("l2", "a wall at 60 degrees, its hit 0.3 m off this frame's crossing", c.have && c.crossing && std::fabs(c.cut - 7.0f) < 1e-4f &&
                                                                                      std::fabs(c.margin - margin) < 1e-5f,
               "cut %.4f m (crossing %d, wanted 7), |D.N| %.3f, margin %.4f (wanted %.4f)", c.cut, c.crossing, dn, c.margin, margin);
        // ... its hit 2 m off the crossing (beyond 0.5 + 0.1 x 7): the hit's own distance.
        const float H2[3] = {P0[0] + 2.0f * u[0], P0[1] + 2.0f * u[1], P0[2] + 2.0f * u[2]};
        const laserdot::Cut beyond = laserdot::CutFromHit(l, H2, N60, 30.0f, tanHalf);
        const float along = 7.0f + 2.0f * laserdot::Dot3(u, D);
        Report("l2", "the crossing 2 m from the hit: the hit's own distance", beyond.have && !beyond.crossing && std::fabs(beyond.cut - along) < 1e-4f,
               "cut %.4f m (crossing %d, wanted %.4f)", beyond.cut, beyond.crossing, along);
    }
    // Grazing: |D.N| = 0.01.
    {
        float N[3];
        for (int i = 0; i < 3; ++i)
            N[i] = -0.01f * D[i] + std::sqrt(1.0f - 0.0001f) * l.X[i];
        const float H[3] = {E[0] + 5.0f * D[0] + 0.1f * l.Y[0], E[1] + 5.0f * D[1] + 0.1f * l.Y[1], E[2] + 5.0f * D[2] + 0.1f * l.Y[2]};
        const laserdot::Cut c = laserdot::CutFromHit(l, H, N, 30.0f, tanHalf);
        const float margin = 0.1f + 0.05f * 5.0f + 5.0f * tanHalf / 0.02f;
        Report("l2", "grazing (|D.N| 0.01): the hit's own distance, the margin by 0.02", c.have && !c.crossing && std::fabs(c.cut - 5.0f) < 1e-4f &&
                                                                                       std::fabs(c.margin - margin) < 1e-4f,
               "cut %.4f m (crossing %d), margin %.4f (wanted %.4f)", c.cut, c.crossing, c.margin, margin);
    }
    // None: no hit, too old, not back yet (age < 0), not finite.
    {
        const float H[3] = {E[0] + 4.0f * D[0], E[1] + 4.0f * D[1], E[2] + 4.0f * D[2]}, N[3] = {-D[0], -D[1], -D[2]};
        const laserdot::Cut none = laserdot::CutFromHit(l, nullptr, N, 10.0f, tanHalf);
        const laserdot::Cut stale = laserdot::CutFromHit(l, H, N, 401.0f, tanHalf);
        const laserdot::Cut edge = laserdot::CutFromHit(l, H, N, 400.0f, tanHalf);
        const laserdot::Cut early = laserdot::CutFromHit(l, H, N, -1.0f, tanHalf);
        const float nan[3] = {std::nanf(""), 0.0f, 0.0f};
        const laserdot::Cut odd = laserdot::CutFromHit(l, nan, N, 10.0f, tanHalf);
        Report("l2", "no hit, older than 400 ms, not back, not finite: no cut (the light to 500 m)",
               !none.have && !stale.have && edge.have && !early.have && !odd.have && none.tFar == laserrows::kRadius && stale.tFar == laserrows::kRadius,
               "none %d, 401 ms %d, 400 ms %d, -1 ms %d, NaN %d; far end %.0f m", none.have, stale.have, edge.have, early.have, odd.have, none.tFar);
    }
    // Which hits are passed: the player's own body, glass; and the chain: 3 links at most.
    {
        const uint32_t own = 0x2A40'1000u;
        const bool kinds = laserdot::Classify(true, 8, own, own) == laserdot::kHitPass && laserdot::Classify(true, 8, 0x1234u, own) == laserdot::kHitKeep &&
                           laserdot::Classify(true, 5, 0x1234u, own) == laserdot::kHitPass && laserdot::Classify(true, 2, 0x1234u, own) == laserdot::kHitKeep &&
                           laserdot::Classify(false, 2, 0, own) == laserdot::kHitNothing && laserdot::Classify(true, 8, 0, 0) == laserdot::kHitKeep;
        // own body, glass, own body, a wall: kept at the fourth ray (3 links); five own bodies: the chain ends after 3 links.
        const auto run = [&](const int* kinds, int n, int& links) {
            links = 0;
            for (int i = 0; i < n; ++i) {
                const int next = laserdot::ChainNextOf(kinds[i], links);
                if (next != laserdot::kChainOn)
                    return next;
                ++links;
            }
            return -1;
        };
        const int a[] = {laserdot::kHitPass, laserdot::kHitPass, laserdot::kHitPass, laserdot::kHitKeep};
        const int b[] = {laserdot::kHitPass, laserdot::kHitPass, laserdot::kHitPass, laserdot::kHitPass, laserdot::kHitPass};
        const int c[] = {laserdot::kHitPass, laserdot::kHitNothing};
        int la = 0, lb = 0, lc = 0;
        const int ra = run(a, 4, la), rb = run(b, 5, lb), rc = run(c, 2, lc);
        const auto name = [](int next) {
            static const char* const names[] = {"kept", "nothing", "on", "the chain's end"};
            return next >= 0 && next < 4 ? names[next] : "?";
        };
        Report("l2", "own body and glass passed, others kept; 3 links at most", kinds && ra == laserdot::kChainKeep && la == 3 && rb == laserdot::kChainEnd &&
                                                                               lb == 3 && rc == laserdot::kChainNothing && lc == 1,
               "kinds %s; own, glass, own, wall: %s after %d links; 5 own bodies: %s after %d; own then nothing: %s after %d", kinds ? "right" : "WRONG",
               name(ra), la, name(rb), lb, name(rc), lc);
    }
    // The world into a draw and back (a placing with its turn, its origin whole metres).
    {
        std::mt19937 rng(42);
        std::uniform_real_distribution<float> r(-1.0f, 1.0f);
        float worst = 0.0f, worstN = 0.0f, worstDir = 0.0f;
        for (int n = 0; n < 200; ++n) {
            float axis[3] = {r(rng), r(rng), r(rng)};
            if (laserdot::Length3(axis) < 0.1f)
                axis[1] = 1.0f;
            const float at[3] = {3.0f * r(rng), 3.0f * r(rng), 3.0f * r(rng)};
            float placing[12];
            Rotation(axis, kPi * r(rng), at, placing);
            const float origin[3] = {12.0f, 3.0f, -21.0f};
            const float world[3] = {origin[0] + 5.0f * r(rng), origin[1] + 5.0f * r(rng), origin[2] + 5.0f * r(rng)};
            float normal[3] = {r(rng), r(rng), r(rng)};
            laserdot::Normalise3(normal);
            float drawn[3], drawnN[3], back[3], backDir[3];
            laserdot::WorldToDrawn(placing, origin, true, world, normal, drawn, drawnN);
            laserdot::DrawnToWorld(placing, origin, true, drawn, drawnN, back, backDir);
            worst = std::max(worst, Dist(back, world));
            worstN = std::max(worstN, std::fabs(laserdot::Length3(drawnN) - 1.0f));
            worstDir = std::max(worstDir, AngleDeg(backDir, normal));
        }
        Report("l2", "the world into a draw and back with a placing", worst < 1e-5f && worstN < 1e-5f && worstDir < 0.01f,
               "points back to %.2e m, normals unit to %.1e, directions back to %.4f degrees", worst, worstN, worstDir);
    }
}

// ---- l3: the size in each eye ----
float Side(const float* a, const float* b, const float* p) {
    // Signed distance of p from the line a -> b (pixels), positive on its left in a y-down picture.
    const float ex = b[0] - a[0], ey = b[1] - a[1];
    const float len = std::sqrt(ex * ex + ey * ey);
    return len > 0.0f ? ((p[0] - a[0]) * ey - (p[1] - a[1]) * ex) / len : 0.0f;
}
// The strip's 4 corners (NDC, strip order) in pixels, round as a polygon (0 1 3 2).
void StripPixels(const laserdot::Constants& k, float W, float H, float (&poly)[4][2]) {
    const int order[4] = {0, 1, 3, 2};
    for (int i = 0; i < 4; ++i) {
        const float* c = k.corners + order[i] * 2;
        poly[i][0] = (c[0] * 0.5f + 0.5f) * W;
        poly[i][1] = (0.5f - c[1] * 0.5f) * H;
    }
}
// How far inside the polygon a point is (the nearest edge; negative: outside).
float Inside(const float (&poly)[4][2], const float* p) {
    float signs = 0.0f, nearest = 1e9f;
    for (int i = 0; i < 4; ++i) {
        const float s = Side(poly[i], poly[(i + 1) % 4], p);
        signs += s > 0.0f ? 1.0f : -1.0f;
        nearest = std::min(nearest, std::fabs(s));
    }
    // (All on one side: inside, whichever way the polygon goes round.)
    bool inside = true;
    float first = 0.0f;
    for (int i = 0; i < 4; ++i) {
        const float s = Side(poly[i], poly[(i + 1) % 4], p);
        if (i == 0)
            first = s;
        else if ((s > 0.0f) != (first > 0.0f) && std::fabs(s) > 1e-4f)
            inside = false;
    }
    (void)signs;
    return inside ? nearest : -nearest;
}

void RowSize() {
    const float W = 2400.0f, H = 2400.0f;
    const Eye eyes[2] = {HeadsetEye(0), HeadsetEye(1)};
    const float E[3] = {0.12f, -0.15f, -0.35f}, toward[3] = {0.0f, 0.0f, -10.35f};
    const laserdot::Line l = LineThrough(E, toward);
    const float ts[] = {1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f};
    float least = 1e9f, nearMost = 0.0f, nearLeast = 1e9f, farLeast = 1e9f, farMost = 0.0f, eyesOff = 0.0f;
    char sizes[512] = "";
    size_t used = 0;
    for (float t : ts) {
        float px[2];
        for (int e = 0; e < 2; ++e)
            px[e] = laserdot::PixelSize(eyes[e].vp, W, H, l, t, laserrows::kTanHalf, eyes[e].O);
        least = std::min({least, px[0], px[1]});
        eyesOff = std::max(eyesOff, std::fabs(px[0] - px[1]) / std::max(px[0], px[1]));
        if (t <= 2.0f)
            nearLeast = std::min({nearLeast, px[0], px[1]}), nearMost = std::max({nearMost, px[0], px[1]});
        else
            farLeast = std::min({farLeast, px[0], px[1]}), farMost = std::max({farMost, px[0], px[1]});
        const int n = std::snprintf(sizes + used, sizeof(sizes) - used, "%s%.0f m %.2f/%.2f", used ? ", " : "", t, px[0], px[1]);
        if (n > 0)
            used = std::min(sizeof(sizes) - 1, used + static_cast<size_t>(n));
    }
    Report("l3", "the dot's size in each eye (2400 px over 106 degrees; left/right px)", least >= 1.5f && nearLeast >= 2.0f && nearMost <= 4.0f &&
                                                                                           farLeast >= 3.0f && farMost <= 6.0f && eyesOff <= 0.10f,
           "%s; never under %.2f px, the eyes %.1f%% apart at most", sizes, least, eyesOff * 100.0f);
    // The floor: a dot 0.5 m out, looked at from 3 m off (its frustum 1 mm across), still 1.5 px.
    {
        const float E2[3] = {2.9f, 0.0f, -1.0f}, to2[3] = {2.9f, 0.0f, -2.0f};
        const laserdot::Line l2 = LineThrough(E2, to2);
        const float px = laserdot::PixelSize(eyes[0].vp, W, H, l2, 0.5f, laserrows::kTanHalf, eyes[0].O);
        Report("l3", "the floor: a near dot seen from afar never under 1.5 px", px >= 1.49f, "%.2f px", px);
    }
    // The strip round every dot, in each eye (no cut: to 500 m).
    {
        laserdot::Look look;
        float worst = 1e9f;
        bool made = true;
        for (int e = 0; e < 2; ++e) {
            laserdot::Constants k;
            made = made && laserdot::MakeConstants(eyes[e].vp, eyes[e].viewToArms, l, laserrows::kRadius, W, H, 0.0f, 0.0f, look, k);
            float poly[4][2];
            StripPixels(k, W, H, poly);
            for (float t : {0.05f, 0.3f, 1.0f, 2.0f, 5.0f, 10.0f, 50.0f, 200.0f, 500.0f}) {
                const float P[3] = {l.E[0] + t * l.D[0], l.E[1] + t * l.D[1], l.E[2] + t * l.D[2]};
                float px[2];
                if (!laserdot::ToPixel(eyes[e].vp, W, H, P, px))
                    continue;
                const float radius = 0.5f * laserdot::PixelSize(eyes[e].vp, W, H, l, t, laserrows::kTanHalf, eyes[e].O);
                worst = std::min(worst, Inside(poly, px) - radius);
            }
        }
        Report("l3", "the strip round every dot along the line, both eyes", made && worst >= 0.0f, "made %d; every dot at least %.2f px inside its edges", made,
               worst);
    }
    // A line going back past the eye: its strip only the part ahead (w > 0.05), finite; one all behind: none.
    {
        const float Eb[3] = {0.1f, 0.0f, -0.5f}, tob[3] = {0.1f, 0.0f, 0.5f};
        const laserdot::Line lb = LineThrough(Eb, tob);
        float corners[4][2];
        const bool some = laserdot::Strip(eyes[0].vp, lb, 0.05f, 500.0f, 5.0f, W, H, corners);
        bool finite = some && laserdot::Finite(&corners[0][0], 8);
        float reach = 0.0f;
        for (int i = 0; some && i < 4; ++i)
            reach = std::max({reach, std::fabs(corners[i][0]), std::fabs(corners[i][1])});
        const float Ea[3] = {0.0f, 0.0f, 0.5f}, toa[3] = {0.0f, 0.0f, 1.5f};
        const laserdot::Line la = LineThrough(Ea, toa);
        const bool none = !laserdot::Strip(eyes[0].vp, la, 0.05f, 500.0f, 5.0f, W, H, corners);
        laserdot::Constants k;
        laserdot::Look look;
        const bool noneMade = !laserdot::MakeConstants(eyes[0].vp, eyes[0].viewToArms, la, 500.0f, W, H, 0.0f, 0.0f, look, k);
        Report("l3", "a line going back past the eye: cut at the eye; one all behind: none", some && finite && reach < 50.0f && none && noneMade,
               "the part ahead %s (corners within %.1f of NDC's middle); all behind: strip %s, constants %s", some ? "kept" : "LOST", reach,
               none ? "none" : "MADE", noneMade ? "none" : "MADE");
    }
    // Seen end-on (the line straight away from the left eye): a square round its start.
    {
        const float Ee[3] = {eyes[0].O[0], 0.0f, -0.3f}, toe[3] = {eyes[0].O[0], 0.0f, -10.0f};
        const laserdot::Line le = LineThrough(Ee, toe);
        float corners[4][2];
        const bool made = laserdot::Strip(eyes[0].vp, le, 0.05f, 500.0f, 5.0f, W, H, corners);
        float at[2];
        laserdot::ToPixel(eyes[0].vp, W, H, Ee, at);
        const float ndc[2] = {at[0] / W * 2.0f - 1.0f, 1.0f - at[1] / H * 2.0f};
        const float hx = std::fabs(corners[3][0] - corners[0][0]) * 0.5f * W * 0.5f, hy = std::fabs(corners[3][1] - corners[0][1]) * 0.5f * H * 0.5f;
        const float mx = (corners[0][0] + corners[3][0]) * 0.5f, my = (corners[0][1] + corners[3][1]) * 0.5f;
        const bool square = made && std::fabs(hx - hy) < 0.01f && hx >= 4.0f && std::fabs(mx - ndc[0]) * W * 0.5f < 1.0f && std::fabs(my - ndc[1]) * H * 0.5f < 1.0f;
        Report("l3", "seen end-on: a square round the line's start", square, "half sides %.2f x %.2f px, its middle %.2f px from the start's",
               hx, hy, std::sqrt((mx - ndc[0]) * (mx - ndc[0]) * W * W * 0.25f + (my - ndc[1]) * (my - ndc[1]) * H * H * 0.25f));
    }
}

// ---- l4: the real draw on WARP ----
template <typename T>
void Release(T*& p) {
    if (p)
        p->Release();
    p = nullptr;
}

const char kFillHlsl[] = R"(
cbuffer Fill : register(b0) { float4 g_fill; };
float4 VS(uint id : SV_VertexID) : SV_Position
{
    float2 p = float2((id << 1) & 2, id & 2);
    return float4(p * float2(2.0, -2.0) + float2(-1.0, 1.0), 0.0, 1.0);
}
float PS(float4 position : SV_Position) : SV_Depth { return g_fill.x; }
struct In { float3 p : POSITION; };
float4 GameVS(In v) : SV_Position { return float4(v.p, 1.0); }
float4 GamePS(float4 position : SV_Position) : SV_Target { return float4(1.0, 1.0, 1.0, 1.0); }
)";

ID3DBlob* CompileHlsl(const char* entry, const char* target) {
    ID3DBlob* code = nullptr;
    ID3DBlob* errors = nullptr;
    if (FAILED(D3DCompile(kFillHlsl, sizeof(kFillHlsl) - 1, "fill", nullptr, nullptr, entry, target, 0, 0, &code, &errors))) {
        if (errors)
            std::printf("     (the test's HLSL %s: %.*s)\n", entry, static_cast<int>(errors->GetBufferSize()), static_cast<const char*>(errors->GetBufferPointer()));
        Release(code);
    }
    Release(errors);
    return code;
}

float HalfToFloat(uint16_t h) {
    const uint32_t sign = (h >> 15) & 1u, exponent = (h >> 10) & 31u, mantissa = h & 1023u;
    float v;
    if (exponent == 0)
        v = std::ldexp(static_cast<float>(mantissa), -24);
    else if (exponent == 31)
        v = mantissa ? std::nanf("") : HUGE_VALF;
    else
        v = std::ldexp(static_cast<float>(mantissa + 1024u), static_cast<int>(exponent) - 25);
    return sign ? -v : v;
}

struct Rect {
    LONG left, top, right, bottom;
};

struct Warp {
    static constexpr int kSize = 512;
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* ctx = nullptr;
    ID3D11DeviceContext1* ctx1 = nullptr;
    bool offsets = false;  // ranged constant buffers (D3D11.1)
    ID3D11Texture2D* picture = nullptr;
    ID3D11RenderTargetView* pictureRtv = nullptr;
    ID3D11Texture2D* staging = nullptr;
    ID3D11Texture2D* second = nullptr;  // another target (two targets: refused)
    ID3D11RenderTargetView* secondRtv = nullptr;
    ID3D11Texture2D* uavTexture = nullptr;
    ID3D11UnorderedAccessView* uav = nullptr;
    ID3D11Texture2D* depth = nullptr;
    ID3D11DepthStencilView* dsv = nullptr;
    ID3D11ShaderResourceView* depthSrv = nullptr;  // (the sky's own view of it: the depth found bound to the pixel shader)
    DXGI_FORMAT depthFormat = DXGI_FORMAT_UNKNOWN;
    ID3D11VertexShader* fillVs = nullptr;
    ID3D11PixelShader* fillPs = nullptr;
    ID3D11Buffer* fillConstants = nullptr;
    ID3D11RasterizerState* scissored = nullptr;
    ID3D11DepthStencilState* writeAll = nullptr;
    // The game-like state bound round the dot's draw.
    ID3D11VertexShader* gameVs = nullptr;
    ID3D11PixelShader* gamePs = nullptr;
    ID3D11InputLayout* layout = nullptr;
    ID3D11Buffer* gameConstants[2] = {};
    ID3D11Texture2D* gameTextures[3] = {};
    ID3D11ShaderResourceView* gameSrvs[3] = {};
    ID3D11SamplerState* gameSampler = nullptr;
    ID3D11RasterizerState* gameRaster = nullptr;
    ID3D11BlendState* gameBlend = nullptr;
    ID3D11DepthStencilState* gameDepth = nullptr;

    ~Warp() {
        if (ctx)
            ctx->ClearState();
        Release(gameDepth), Release(gameBlend), Release(gameRaster), Release(gameSampler);
        for (auto*& s : gameSrvs)
            Release(s);
        for (auto*& t : gameTextures)
            Release(t);
        for (auto*& b : gameConstants)
            Release(b);
        Release(layout), Release(gamePs), Release(gameVs), Release(writeAll), Release(scissored), Release(fillConstants), Release(fillPs), Release(fillVs);
        Release(depthSrv), Release(dsv), Release(depth), Release(uav), Release(uavTexture), Release(secondRtv), Release(second), Release(staging);
        Release(pictureRtv), Release(picture), Release(ctx1), Release(ctx), Release(device);
    }

    bool Start() {
        const D3D_FEATURE_LEVEL levels[] = {D3D_FEATURE_LEVEL_11_0};
        if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0, levels, 1, D3D11_SDK_VERSION, &device, nullptr, &ctx)))
            return false;
        if (FAILED(ctx->QueryInterface(__uuidof(ID3D11DeviceContext1), reinterpret_cast<void**>(&ctx1))))
            ctx1 = nullptr;
        D3D11_FEATURE_DATA_D3D11_OPTIONS options{};
        offsets = ctx1 && SUCCEEDED(device->CheckFeatureSupport(D3D11_FEATURE_D3D11_OPTIONS, &options, sizeof(options))) && options.ConstantBufferOffsetting;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = kSize;
        t.MipLevels = t.ArraySize = 1;
        t.Format = DXGI_FORMAT_R16G16B16A16_FLOAT;
        t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT;
        t.BindFlags = D3D11_BIND_RENDER_TARGET | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(device->CreateTexture2D(&t, nullptr, &picture)) || FAILED(device->CreateRenderTargetView(picture, nullptr, &pictureRtv)))
            return false;
        D3D11_TEXTURE2D_DESC s = t;
        s.Usage = D3D11_USAGE_STAGING;
        s.BindFlags = 0;
        s.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        if (FAILED(device->CreateTexture2D(&s, nullptr, &staging)))
            return false;
        D3D11_TEXTURE2D_DESC o = t;
        o.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        o.BindFlags = D3D11_BIND_RENDER_TARGET;
        if (FAILED(device->CreateTexture2D(&o, nullptr, &second)) || FAILED(device->CreateRenderTargetView(second, nullptr, &secondRtv)))
            return false;
        D3D11_TEXTURE2D_DESC uv = t;
        uv.Format = DXGI_FORMAT_R32_FLOAT;
        uv.BindFlags = D3D11_BIND_UNORDERED_ACCESS;
        if (FAILED(device->CreateTexture2D(&uv, nullptr, &uavTexture)) || FAILED(device->CreateUnorderedAccessView(uavTexture, nullptr, &uav)))
            return false;
        // The fill: the depth and stencil written region by region.
        ID3DBlob* vs = CompileHlsl("VS", "vs_4_0");
        ID3DBlob* ps = CompileHlsl("PS", "ps_4_0");
        ID3DBlob* gvs = CompileHlsl("GameVS", "vs_4_0");
        ID3DBlob* gps = CompileHlsl("GamePS", "ps_4_0");
        bool ok = vs && ps && gvs && gps && SUCCEEDED(device->CreateVertexShader(vs->GetBufferPointer(), vs->GetBufferSize(), nullptr, &fillVs)) &&
                  SUCCEEDED(device->CreatePixelShader(ps->GetBufferPointer(), ps->GetBufferSize(), nullptr, &fillPs)) &&
                  SUCCEEDED(device->CreateVertexShader(gvs->GetBufferPointer(), gvs->GetBufferSize(), nullptr, &gameVs)) &&
                  SUCCEEDED(device->CreatePixelShader(gps->GetBufferPointer(), gps->GetBufferSize(), nullptr, &gamePs));
        if (ok) {
            const D3D11_INPUT_ELEMENT_DESC element = {"POSITION", 0, DXGI_FORMAT_R32G32B32_FLOAT, 0, 0, D3D11_INPUT_PER_VERTEX_DATA, 0};
            ok = SUCCEEDED(device->CreateInputLayout(&element, 1, gvs->GetBufferPointer(), gvs->GetBufferSize(), &layout));
        }
        Release(vs), Release(ps), Release(gvs), Release(gps);
        if (!ok)
            return false;
        D3D11_BUFFER_DESC b{};
        b.ByteWidth = 16;
        b.Usage = D3D11_USAGE_DEFAULT;
        b.BindFlags = D3D11_BIND_CONSTANT_BUFFER;
        if (FAILED(device->CreateBuffer(&b, nullptr, &fillConstants)))
            return false;
        b.ByteWidth = 1024;
        for (auto*& g : gameConstants)
            if (FAILED(device->CreateBuffer(&b, nullptr, &g)))
                return false;
        D3D11_RASTERIZER_DESC r{};
        r.FillMode = D3D11_FILL_SOLID;
        r.CullMode = D3D11_CULL_NONE;
        r.DepthClipEnable = TRUE;
        r.ScissorEnable = TRUE;
        if (FAILED(device->CreateRasterizerState(&r, &scissored)))
            return false;
        r.CullMode = D3D11_CULL_BACK;
        r.ScissorEnable = FALSE;
        r.FrontCounterClockwise = TRUE;
        if (FAILED(device->CreateRasterizerState(&r, &gameRaster)))
            return false;
        D3D11_DEPTH_STENCIL_DESC d{};
        d.DepthEnable = TRUE;
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ALL;
        d.DepthFunc = D3D11_COMPARISON_ALWAYS;
        d.StencilEnable = TRUE;
        d.StencilReadMask = d.StencilWriteMask = 0xFF;
        d.FrontFace = {D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE, D3D11_STENCIL_OP_REPLACE, D3D11_COMPARISON_ALWAYS};
        d.BackFace = d.FrontFace;
        if (FAILED(device->CreateDepthStencilState(&d, &writeAll)))
            return false;
        d.DepthFunc = D3D11_COMPARISON_LESS_EQUAL;
        d.DepthWriteMask = D3D11_DEPTH_WRITE_MASK_ZERO;
        d.StencilReadMask = 0x20, d.StencilWriteMask = 0;
        d.FrontFace = {D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_STENCIL_OP_KEEP, D3D11_COMPARISON_NOT_EQUAL};
        d.BackFace = d.FrontFace;
        if (FAILED(device->CreateDepthStencilState(&d, &gameDepth)))
            return false;
        D3D11_BLEND_DESC bl{};
        bl.RenderTarget[0].BlendEnable = TRUE;
        bl.RenderTarget[0].SrcBlend = D3D11_BLEND_SRC_ALPHA;
        bl.RenderTarget[0].DestBlend = D3D11_BLEND_INV_SRC_ALPHA;
        bl.RenderTarget[0].BlendOp = D3D11_BLEND_OP_ADD;
        bl.RenderTarget[0].SrcBlendAlpha = D3D11_BLEND_ONE;
        bl.RenderTarget[0].DestBlendAlpha = D3D11_BLEND_ZERO;
        bl.RenderTarget[0].BlendOpAlpha = D3D11_BLEND_OP_ADD;
        bl.RenderTarget[0].RenderTargetWriteMask = D3D11_COLOR_WRITE_ENABLE_ALL;
        if (FAILED(device->CreateBlendState(&bl, &gameBlend)))
            return false;
        D3D11_SAMPLER_DESC sa{};
        sa.Filter = D3D11_FILTER_MIN_MAG_MIP_POINT;
        sa.AddressU = sa.AddressV = sa.AddressW = D3D11_TEXTURE_ADDRESS_WRAP;
        sa.ComparisonFunc = D3D11_COMPARISON_NEVER;
        sa.MaxLOD = D3D11_FLOAT32_MAX;
        if (FAILED(device->CreateSamplerState(&sa, &gameSampler)))
            return false;
        D3D11_TEXTURE2D_DESC g{};
        g.Width = g.Height = 4;
        g.MipLevels = g.ArraySize = 1;
        g.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
        g.SampleDesc.Count = 1;
        g.Usage = D3D11_USAGE_DEFAULT;
        g.BindFlags = D3D11_BIND_SHADER_RESOURCE;
        for (int i = 0; i < 3; ++i)
            if (FAILED(device->CreateTexture2D(&g, nullptr, &gameTextures[i])) || FAILED(device->CreateShaderResourceView(gameTextures[i], nullptr, &gameSrvs[i])))
                return false;
        return true;
    }

    bool MakeDepth(DXGI_FORMAT typeless) {
        Release(depthSrv), Release(dsv), Release(depth);
        depthFormat = typeless;
        const bool wide = typeless == DXGI_FORMAT_R32G8X24_TYPELESS;
        D3D11_TEXTURE2D_DESC t{};
        t.Width = t.Height = kSize;
        t.MipLevels = t.ArraySize = 1;
        t.Format = typeless;
        t.SampleDesc.Count = 1;
        t.Usage = D3D11_USAGE_DEFAULT;
        t.BindFlags = D3D11_BIND_DEPTH_STENCIL | D3D11_BIND_SHADER_RESOURCE;
        if (FAILED(device->CreateTexture2D(&t, nullptr, &depth)))
            return false;
        D3D11_DEPTH_STENCIL_VIEW_DESC dv{};
        dv.Format = wide ? DXGI_FORMAT_D32_FLOAT_S8X24_UINT : DXGI_FORMAT_D24_UNORM_S8_UINT;
        dv.ViewDimension = D3D11_DSV_DIMENSION_TEXTURE2D;
        D3D11_SHADER_RESOURCE_VIEW_DESC sv{};
        sv.Format = wide ? DXGI_FORMAT_R32_FLOAT_X8X24_TYPELESS : DXGI_FORMAT_R24_UNORM_X8_TYPELESS;
        sv.ViewDimension = D3D11_SRV_DIMENSION_TEXTURE2D;
        sv.Texture2D.MipLevels = 1;
        return SUCCEEDED(device->CreateDepthStencilView(depth, &dv, &dsv)) && SUCCEEDED(device->CreateShaderResourceView(depth, &sv, &depthSrv));
    }

    // The scene's depth and stencil: everything d (the sky 1), then each region its own depth and stencil.
    struct Region {
        Rect rect;
        float d;
        UINT stencil;
    };
    void Fill(const std::vector<Region>& regions) {
        ctx->ClearState();
        ctx->ClearDepthStencilView(dsv, D3D11_CLEAR_DEPTH | D3D11_CLEAR_STENCIL, 1.0f, 0);
        ctx->OMSetRenderTargets(0, nullptr, dsv);
        const D3D11_VIEWPORT v = {0.0f, 0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, 1.0f};
        ctx->RSSetViewports(1, &v);
        ctx->RSSetState(scissored);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(fillVs, nullptr, 0);
        ctx->PSSetShader(fillPs, nullptr, 0);
        ctx->PSSetConstantBuffers(0, 1, &fillConstants);
        for (const Region& r : regions) {
            const float fill[4] = {r.d, 0.0f, 0.0f, 0.0f};
            ctx->UpdateSubresource(fillConstants, 0, nullptr, fill, 0, 0);
            const D3D11_RECT rect = {std::max(0L, r.rect.left), std::max(0L, r.rect.top), std::min(static_cast<LONG>(kSize), r.rect.right),
                                     std::min(static_cast<LONG>(kSize), r.rect.bottom)};
            if (rect.right <= rect.left || rect.bottom <= rect.top)
                continue;
            ctx->RSSetScissorRects(1, &rect);
            ctx->OMSetDepthStencilState(writeAll, r.stencil);
            ctx->Draw(3, 0);
        }
        ctx->ClearState();
    }

    // The game's state round the draw: one target (the picture) or two, its depth as the DSV or (dsvBound false) bound to the pixel shader in t4,
    // with or without a UAV; ranged constant buffers where the device has them.
    void BindGame(bool dsvBound, bool twoTargets, bool withUav) {
        ctx->ClearState();
        const float clear[4] = {0.0f, 0.0f, 0.0f, 0.5f};
        ctx->ClearRenderTargetView(pictureRtv, clear);
        ctx->IASetInputLayout(layout);
        ctx->IASetPrimitiveTopology(D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST);
        ctx->VSSetShader(gameVs, nullptr, 0);
        ctx->PSSetShader(gamePs, nullptr, 0);
        UINT first = 16, num = 16;
        if (offsets) {
            ctx1->VSSetConstantBuffers1(0, 1, &gameConstants[0], &first, &num);
            ctx1->PSSetConstantBuffers1(0, 1, &gameConstants[1], &first, &num);
        } else {
            ctx->VSSetConstantBuffers(0, 1, &gameConstants[0]);
            ctx->PSSetConstantBuffers(0, 1, &gameConstants[1]);
        }
        ctx->PSSetShaderResources(0, 3, gameSrvs);
        ctx->PSSetSamplers(0, 1, &gameSampler);
        ctx->RSSetState(gameRaster);
        const D3D11_VIEWPORT v = {0.0f, 0.0f, static_cast<float>(kSize), static_cast<float>(kSize), 0.0f, 1.0f};
        ctx->RSSetViewports(1, &v);
        ID3D11RenderTargetView* targets[2] = {pictureRtv, secondRtv};
        if (withUav)
            ctx->OMSetRenderTargetsAndUnorderedAccessViews(1, targets, dsvBound ? dsv : nullptr, 1, 1, &uav, nullptr);
        else
            ctx->OMSetRenderTargets(twoTargets ? 2 : 1, targets, dsvBound ? dsv : nullptr);
        if (!dsvBound)
            ctx->PSSetShaderResources(4, 1, &depthSrv);
        const float factor[4] = {0.1f, 0.2f, 0.3f, 0.4f};
        ctx->OMSetBlendState(gameBlend, factor, 0x0F0F0F0Fu);
        ctx->OMSetDepthStencilState(gameDepth, 32);
    }

    // Every piece of that state read back as bound (what: the differences).
    bool GameStateKept(bool dsvBound, bool twoTargets, bool withUav, char* what, size_t size) {
        std::string wrong;
        ID3D11InputLayout* l = nullptr;
        ctx->IAGetInputLayout(&l);
        if (l != layout)
            wrong += " layout";
        Release(l);
        D3D11_PRIMITIVE_TOPOLOGY topology = D3D11_PRIMITIVE_TOPOLOGY_UNDEFINED;
        ctx->IAGetPrimitiveTopology(&topology);
        if (topology != D3D11_PRIMITIVE_TOPOLOGY_TRIANGLELIST)
            wrong += " topology";
        ID3D11VertexShader* vs = nullptr;
        ctx->VSGetShader(&vs, nullptr, nullptr);
        if (vs != gameVs)
            wrong += " VS";
        Release(vs);
        ID3D11PixelShader* ps = nullptr;
        ctx->PSGetShader(&ps, nullptr, nullptr);
        if (ps != gamePs)
            wrong += " PS";
        Release(ps);
        for (int stage = 0; stage < 2; ++stage) {
            ID3D11Buffer* b = nullptr;
            UINT first = 0, num = 0;
            if (offsets) {
                if (stage == 0)
                    ctx1->VSGetConstantBuffers1(0, 1, &b, &first, &num);
                else
                    ctx1->PSGetConstantBuffers1(0, 1, &b, &first, &num);
            } else if (stage == 0) {
                ctx->VSGetConstantBuffers(0, 1, &b);
            } else {
                ctx->PSGetConstantBuffers(0, 1, &b);
            }
            if (b != gameConstants[stage] || (offsets && (first != 16 || num != 16)))
                wrong += stage == 0 ? " VS-b0" : " PS-b0";
            Release(b);
        }
        ID3D11ShaderResourceView* srvs[5] = {};
        ctx->PSGetShaderResources(0, 5, srvs);
        for (int i = 0; i < 3; ++i)
            if (srvs[i] != gameSrvs[i])
                wrong += " t" + std::to_string(i);
        if (srvs[4] != (dsvBound ? nullptr : depthSrv))
            wrong += " t4";
        for (auto*& s : srvs)
            Release(s);
        ID3D11SamplerState* sampler = nullptr;
        ctx->PSGetSamplers(0, 1, &sampler);
        if (sampler != gameSampler)
            wrong += " s0";
        Release(sampler);
        ID3D11RasterizerState* raster = nullptr;
        ctx->RSGetState(&raster);
        if (raster != gameRaster)
            wrong += " raster";
        Release(raster);
        D3D11_VIEWPORT v[2] = {};
        UINT count = 2;
        ctx->RSGetViewports(&count, v);
        if (count != 1 || v[0].Width != static_cast<float>(kSize) || v[0].Height != static_cast<float>(kSize))
            wrong += " viewport";
        ID3D11RenderTargetView* rtvs[8] = {};
        ID3D11DepthStencilView* d = nullptr;
        ID3D11UnorderedAccessView* uavs[1] = {};
        ctx->OMGetRenderTargetsAndUnorderedAccessViews(8, rtvs, &d, 1, 1, uavs);
        if (rtvs[0] != pictureRtv || rtvs[1] != (twoTargets ? secondRtv : nullptr))
            wrong += " targets";
        for (int i = 2; i < 8; ++i)
            if (rtvs[i])
                wrong += " target" + std::to_string(i);
        if (d != (dsvBound ? dsv : nullptr))
            wrong += " DSV";
        if (uavs[0] != (withUav ? uav : nullptr))
            wrong += " UAV";
        for (auto*& r : rtvs)
            Release(r);
        Release(d);
        Release(uavs[0]);
        ID3D11BlendState* blend = nullptr;
        float factor[4] = {};
        UINT mask = 0;
        ctx->OMGetBlendState(&blend, factor, &mask);
        if (blend != gameBlend || factor[0] != 0.1f || factor[1] != 0.2f || factor[2] != 0.3f || factor[3] != 0.4f || mask != 0x0F0F0F0Fu)
            wrong += " blend";
        Release(blend);
        ID3D11DepthStencilState* depthState = nullptr;
        UINT ref = 0;
        ctx->OMGetDepthStencilState(&depthState, &ref);
        if (depthState != gameDepth || ref != 32)
            wrong += " depth-state";
        Release(depthState);
        std::snprintf(what, size, "%s", wrong.empty() ? "all as bound" : wrong.c_str());
        return wrong.empty();
    }

    // The picture read back: R G B A floats.
    std::vector<float> Read() {
        std::vector<float> out(static_cast<size_t>(kSize) * kSize * 4, 0.0f);
        ctx->CopyResource(staging, picture);
        D3D11_MAPPED_SUBRESOURCE m{};
        if (FAILED(ctx->Map(staging, 0, D3D11_MAP_READ, 0, &m)))
            return out;
        for (int y = 0; y < kSize; ++y) {
            const auto* row = reinterpret_cast<const uint16_t*>(static_cast<const uint8_t*>(m.pData) + static_cast<size_t>(y) * m.RowPitch);
            for (int x = 0; x < kSize * 4; ++x)
                out[(static_cast<size_t>(y) * kSize) * 4 + x] = HalfToFloat(row[x]);
        }
        ctx->Unmap(staging, 0);
        return out;
    }
};

// The red added over a rectangle, and its weighted middle and spread (pixel middles at +0.5).
struct Blob {
    double sum = 0.0, x = 0.0, y = 0.0, spread = 0.0;
    int lit = 0, left = 1 << 30, right = -1, top = 1 << 30, bottom = -1;
    float alphaOff = 0.0f, greenBlue = 0.0f;
};
Blob Measure(const std::vector<float>& p, int size, Rect r) {
    Blob b;
    r.left = std::max(0L, r.left), r.top = std::max(0L, r.top), r.right = std::min(static_cast<LONG>(size), r.right),
    r.bottom = std::min(static_cast<LONG>(size), r.bottom);
    for (LONG y = r.top; y < r.bottom; ++y)
        for (LONG x = r.left; x < r.right; ++x) {
            const float* px = &p[(static_cast<size_t>(y) * size + x) * 4];
            b.alphaOff = std::max(b.alphaOff, std::fabs(px[3] - 0.5f));
            b.greenBlue = std::max({b.greenBlue, std::fabs(px[1]), std::fabs(px[2])});
            if (px[0] == 0.0f)
                continue;
            b.sum += px[0];
            b.x += px[0] * (x + 0.5);
            b.y += px[0] * (y + 0.5);
            ++b.lit;
            b.left = std::min(b.left, static_cast<int>(x)), b.right = std::max(b.right, static_cast<int>(x));
            b.top = std::min(b.top, static_cast<int>(y)), b.bottom = std::max(b.bottom, static_cast<int>(y));
        }
    if (b.sum > 0.0) {
        b.x /= b.sum, b.y /= b.sum;
        for (LONG y = r.top; y < r.bottom; ++y)
            for (LONG x = r.left; x < r.right; ++x) {
                const float v = p[(static_cast<size_t>(y) * size + x) * 4];
                if (v != 0.0f)
                    b.spread += v * ((x + 0.5 - b.x) * (x + 0.5 - b.x) + (y + 0.5 - b.y) * (y + 0.5 - b.y));
            }
        b.spread = std::sqrt(b.spread / b.sum / 2.0);  // (one axis' sigma)
    }
    return b;
}

Rect Around(const float* px, int half) {
    return {static_cast<LONG>(std::floor(px[0])) - half, static_cast<LONG>(std::floor(px[1])) - half, static_cast<LONG>(std::floor(px[0])) + half + 1,
            static_cast<LONG>(std::floor(px[1])) + half + 1};
}

// The point on the wall (z = wallZ) a pixel of an eye looks at.
void OnWall(const Eye& e, float W, float H, double px, double py, float wallZ, float* out) {
    float inv[16], p[3];
    laserdot::Invert4(e.vp, inv);
    laserdot::Unproject(inv, static_cast<float>(px / W * 2.0 - 1.0), static_cast<float>(1.0 - py / H * 2.0), p);
    const float ray[3] = {p[0] - e.O[0], p[1] - e.O[1], p[2] - e.O[2]};
    const float s = (wallZ - e.O[2]) / ray[2];
    for (int i = 0; i < 3; ++i)
        out[i] = e.O[i] + s * ray[i];
}

void RowWarp() {
    const char* error = nullptr;
    const bool compiled = laserdotdraw::Compile(&error);
    Report("l4", "the dot's HLSL compiles (vs_4_0, ps_4_0)", compiled, "%s", compiled ? "compiled" : (error && *error ? error : "no words"));
    Warp w;
    if (!w.Start()) {
        Report("l4", "Windows' software device (WARP) and the test's objects", false, "not made");
        return;
    }
    const bool made = laserdotdraw::Make(w.device);
    Report("l4", "the dot's shaders, states and buffers made on the device", made, "%s; ranged constant buffers %s", made ? "made" : "NOT made",
           w.offsets ? "on (D3D11.1)" : "not offered: plain ones bound");
    if (!made)
        return;

    const int S = Warp::kSize;
    const float W = static_cast<float>(S), H = static_cast<float>(S);
    const Eye eyes[2] = {NarrowEye(0), NarrowEye(1)};
    const float n = 0.06f, k = 1.00001f;
    const auto depthAt = [&](float s) { return k - n / s; };
    // The scene (the arms' space): a wall at 5 m, the line from E to the wall at Wp, a pole beside the line at 3 m, the gun round E, sky in a corner.
    const float wallZ = -5.0f;
    const float E[3] = {0.05f, -0.04f, -0.4f}, Wp[3] = {0.05f, 0.02f, wallZ};
    const laserdot::Line line = LineThrough(E, Wp);
    const float tWall = Dist(Wp, E);
    const float t3 = (3.0f - 0.4f) / (5.0f - 0.4f) * tWall;
    const float P3[3] = {E[0] + t3 * line.D[0], E[1] + t3 * line.D[1], E[2] + t3 * line.D[2]};
    laserdot::Look look;
    look.size = 2.0f;  // (a dot 7 px across in 512 over 30 degrees: its middle and width well measured)
    look.stencilBit = 0x20;

    for (DXGI_FORMAT format : {DXGI_FORMAT_R24G8_TYPELESS, DXGI_FORMAT_R32G8X24_TYPELESS}) {
        const char* fname = format == DXGI_FORMAT_R24G8_TYPELESS ? "24/8" : "32/8";
        if (!w.MakeDepth(format)) {
            Report("l4", "the typeless depth and its views", false, "%s: not made", fname);
            continue;
        }
        float worldAt[2][3] = {};
        bool both = true;
        for (int e = 0; e < 2; ++e) {
            const Eye& eye = eyes[e];
            float dotPx[2], ePx[2], poleA[2], poleB[2];
            laserdot::ToPixel(eye.vp, W, H, Wp, dotPx);
            laserdot::ToPixel(eye.vp, W, H, E, ePx);
            // The pole: 1.5 to 4 cm beside the line at 3 m, 60 cm tall.
            const float pa[3] = {P3[0] + 0.015f, P3[1] - 0.3f, -3.0f}, pb[3] = {P3[0] + 0.04f, P3[1] + 0.3f, -3.0f};
            laserdot::ToPixel(eye.vp, W, H, pa, poleA);
            laserdot::ToPixel(eye.vp, W, H, pb, poleB);
            const Rect pole = {static_cast<LONG>(std::ceil(std::min(poleA[0], poleB[0]))), static_cast<LONG>(std::ceil(std::min(poleA[1], poleB[1]))),
                               static_cast<LONG>(std::floor(std::max(poleA[0], poleB[0]))), static_cast<LONG>(std::floor(std::max(poleA[1], poleB[1])))};
            const Rect gun = {static_cast<LONG>(ePx[0]) - 60, static_cast<LONG>(ePx[1]) - 60, static_cast<LONG>(ePx[0]) + 60, static_cast<LONG>(ePx[1]) + 60};
            const Rect sky = {0, 0, 120, 80};
            const Rect whole = {0, 0, S, S};
            const Rect dot = Around(dotPx, 14);
            const float pixelSize = laserdot::PixelSize(eye.vp, W, H, line, tWall, laserrows::kTanHalf * look.size, eye.O);
            laserdot::Constants kk;
            const bool constants = laserdot::MakeConstants(eye.vp, eye.viewToArms, line, laserrows::kRadius, W, H, 0.0f, 0.0f, look, kk);
            laserdotdraw::Target any;
            any.anyPicture = true;
            const auto draw = [&](UINT vertices, UINT first) { w.ctx->Draw(vertices, first); };
            const std::vector<Warp::Region> scene = {
                {whole, depthAt(5.0f), 0}, {sky, 1.0f, 0}, {pole, depthAt(3.0f), 0}, {gun, 0.00002f, 0x20}};
            char state[512];

            // A: the scene, the depth as the DSV (anchor A).
            w.Fill(scene);
            w.BindGame(true, false, false);
            int why = -1;
            laserdotdraw::Seen seen;
            const bool drawn = constants && laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            const bool kept = w.GameStateKept(true, false, false, state, sizeof(state));
            std::vector<float> p = w.Read();
            const Blob b = Measure(p, S, dot), all = Measure(p, S, whole), onGun = Measure(p, S, gun), onSky = Measure(p, S, sky),
                       onPole = Measure(p, S, pole);
            const double off = std::sqrt((b.x - dotPx[0]) * (b.x - dotPx[0]) + (b.y - dotPx[1]) * (b.y - dotPx[1]));
            const double across = std::max(b.right - b.left + 1, b.bottom - b.top + 1);
            const double sigmaWanted = pixelSize / 6.0;  // (exp(-4.5 r^2) over the footprint: sigma a third of its half)
            const bool sizeRight = std::fabs(across - pixelSize) <= 2.0 && std::fabs(b.spread - sigmaWanted) <= 0.3 * sigmaWanted + 0.3;
            char tag[64];
            std::snprintf(tag, sizeof(tag), "%s, eye %d", fname, e);
            Report("l4", "the dot drawn on the wall where the line meets it", drawn && b.sum > 0.0 && off <= 0.5 && all.sum - b.sum == 0.0,
                   "%s: drawn %d (why %d), its middle (%.2f %.2f) %.3f px from the line's crossing (%.2f %.2f); red %.1f in it, %.1f elsewhere", tag, drawn,
                   why, b.x, b.y, off, dotPx[0], dotPx[1], b.sum, all.sum - b.sum);
            Report("l4", "its width as l3 says", sizeRight, "%s: %.0f px across (wanted %.1f), sigma %.2f px (wanted %.2f), %d pixels lit", tag, across,
                   pixelSize, b.spread, sigmaWanted, b.lit);
            Report("l4", "nothing on the gun, the sky or the pole; alpha and green and blue untouched",
                   onGun.sum == 0.0 && onSky.sum == 0.0 && onPole.sum == 0.0 && all.alphaOff == 0.0f && all.greenBlue == 0.0f,
                   "%s: gun %.3f, sky %.3f, pole %.3f (%ld px wide); alpha off by %.4f, green/blue %.4f", tag, onGun.sum, onSky.sum, onPole.sum,
                   pole.right - pole.left, all.alphaOff, all.greenBlue);
            Report("l4", "the game's state read back as bound (the depth as the DSV)", kept, "%s: %s", tag, state);
            Report("l4", "what the draw saw", seen.depthFormat == static_cast<unsigned>(format) && !seen.depthFromShader && seen.width == 512 && seen.rtvCount == 1,
                   "%s: %u target(s), format %u, %ux%u, depth %u, from the shader %d", tag, seen.rtvCount, seen.rtvFormat, seen.width, seen.height,
                   seen.depthFormat, seen.depthFromShader);
            // Every pixel round the dot as the shader's copy on the CPU says (laserdotmath.h ShadeAt, the scene's depth and stencil at it, the wall's
            // slant to the line given).
            {
                const auto inside = [](const Rect& r, LONG x, LONG y) { return x >= r.left && x < r.right && y >= r.top && y < r.bottom; };
                double most = 0.0, peak = 0.0;
                for (LONG y = dot.top; y < dot.bottom; ++y)
                    for (LONG x = dot.left; x < dot.right; ++x) {
                        if (x < 0 || y < 0 || x >= S || y >= S)
                            continue;
                        float d = depthAt(5.0f);
                        unsigned s = 0;
                        if (inside(gun, x, y))
                            d = 0.00002f, s = 0x20;
                        else if (inside(pole, x, y))
                            d = depthAt(3.0f);
                        else if (inside(sky, x, y))
                            d = 1.0f;
                        const float cpu = laserdot::ShadeAt(kk, static_cast<float>(x) + 0.5f, static_cast<float>(y) + 0.5f, d, s, std::fabs(line.D[2]));
                        const float gpu = p[(static_cast<size_t>(y) * S + x) * 4];
                        most = std::max(most, static_cast<double>(std::fabs(gpu - cpu)));
                        peak = std::max(peak, static_cast<double>(cpu));
                    }
                Report("l4", "every pixel round the dot as the shader's copy on the CPU says (ShadeAt)", peak > 0.0 && most <= 0.01 * peak,
                       "%s: at most %.4f apart, the brightest %.2f", tag, most, peak);
            }
            if (b.sum > 0.0)
                OnWall(eye, W, H, b.x, b.y, wallZ, worldAt[e]);
            else
                both = false;

            // F: no DSV, the depth bound to the pixel shader (the sky's way: anchor B).
            w.Fill(scene);
            w.BindGame(false, false, false);
            why = -1;
            const bool drawnB = laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            const bool keptB = w.GameStateKept(false, false, false, state, sizeof(state));
            p = w.Read();
            const Blob bB = Measure(p, S, dot), allB = Measure(p, S, whole);
            Report("l4", "the depth found bound to the pixel shader with no DSV (the sky's way)",
                   drawnB && seen.depthFromShader && std::fabs(bB.sum - b.sum) < 1e-3 * b.sum + 1e-6 && allB.sum == bB.sum && keptB,
                   "%s: drawn %d (why %d), from the shader %d, red %.1f (the DSV's %.1f); state %s", tag, drawnB, why, seen.depthFromShader, bB.sum, b.sum,
                   state);

            // B: sky over the dot: nothing.
            std::vector<Warp::Region> skyOver = scene;
            skyOver.push_back({dot, 1.0f, 0});
            w.Fill(skyOver);
            w.BindGame(true, false, false);
            laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            p = w.Read();
            const double skySum = Measure(p, S, whole).sum;
            // C: a cut at 4 m (the ray met something the depth doesn't have): nothing on the wall behind it.
            laserdot::Constants cut;
            const bool cutMade = laserdot::MakeConstants(eye.vp, eye.viewToArms, line, 4.0f, W, H, 0.0f, 0.0f, look, cut);
            w.Fill(scene);
            w.BindGame(true, false, false);
            const bool cutDrawn = cutMade && laserdotdraw::DrawDot(w.ctx, e, cut, any, draw, &why, &seen);
            p = w.Read();
            const double cutSum = Measure(p, S, whole).sum;
            Report("l4", "nothing where the sky is over the dot, nothing on the wall past a cut", skySum == 0.0 && cutDrawn && cutSum == 0.0,
                   "%s: sky over it %.3f; cut at 4 m (drawn %d) %.3f", tag, skySum, cutDrawn, cutSum);

            // D: a first-person stencil patch at the wall's depth over the dot: nothing with the bit used, the dot without it.
            std::vector<Warp::Region> patch = scene;
            patch.push_back({dot, depthAt(5.0f), 0x20});
            w.Fill(patch);
            w.BindGame(true, false, false);
            laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            p = w.Read();
            const double withBit = Measure(p, S, whole).sum;
            laserdot::Look noBit = look;
            noBit.stencilBit = 0;
            laserdot::Constants kn;
            laserdot::MakeConstants(eye.vp, eye.viewToArms, line, laserrows::kRadius, W, H, 0.0f, 0.0f, noBit, kn);
            w.Fill(patch);
            w.BindGame(true, false, false);
            laserdotdraw::DrawDot(w.ctx, e, kn, any, draw, &why, &seen);
            p = w.Read();
            const double withoutBit = Measure(p, S, whole).sum;
            Report("l4", "the first-person stencil bit: nothing where it's set (used), the dot where it isn't used",
                   withBit == 0.0 && std::fabs(withoutBit - b.sum) < 1e-3 * b.sum + 1e-6, "%s: with bit 0x20 %.3f, without %.1f (the scene's %.1f)", tag, withBit,
                   withoutBit, b.sum);

            // G, H: two targets bound, or a UAV: refused, nothing drawn, nothing changed.
            w.Fill(scene);
            w.BindGame(true, true, false);
            why = -1;
            const bool drawnTwo = laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            const bool keptTwo = w.GameStateKept(true, true, false, state, sizeof(state));
            p = w.Read();
            const double twoSum = Measure(p, S, whole).sum;
            Report("l4", "two targets bound: refused (not the eye's picture), nothing changed",
                   !drawnTwo && why == laserdotdraw::kNotEyesPicture && keptTwo && twoSum == 0.0, "%s: drawn %d, why %d (%s); state %s; red %.3f", tag,
                   drawnTwo, why, laserdotdraw::RefusalName(why), state, twoSum);
            w.Fill(scene);
            w.BindGame(true, false, true);
            why = -1;
            const bool drawnUav = laserdotdraw::DrawDot(w.ctx, e, kk, any, draw, &why, &seen);
            const bool keptUav = w.GameStateKept(true, false, true, state, sizeof(state));
            p = w.Read();
            const double uavSum = Measure(p, S, whole).sum;
            Report("l4", "a UAV bound: refused, nothing changed", !drawnUav && why == laserdotdraw::kUavs && keptUav && uavSum == 0.0,
                   "%s: drawn %d, why %d (%s); state %s; red %.3f", tag, drawnUav, why, laserdotdraw::RefusalName(why), state, uavSum);
            // The eye's own size wanted (not anyPicture): a 512 picture isn't a 2400 eye's.
            laserdotdraw::Target eyeSized;
            eyeSized.eyeWidth = eyeSized.eyeHeight = 2400;
            w.Fill(scene);
            w.BindGame(true, false, false);
            why = -1;
            const bool drawnOther = laserdotdraw::DrawDot(w.ctx, e, kk, eyeSized, draw, &why, &seen);
            const bool into = laserdotdraw::IntoEyesPicture(w.ctx, eyeSized);
            Report("l4", "another size than the eye's: not the eye's picture (parked at the beam)", !drawnOther && why == laserdotdraw::kNotEyesPicture && !into,
                   "%s: drawn %d, why %d, IntoEyesPicture %d", tag, drawnOther, why, into);
        }
        const float apart = Dist(worldAt[0], worldAt[1]), offWp = std::max(Dist(worldAt[0], Wp), Dist(worldAt[1], Wp));
        Report("l4", "the two eyes' dots on one world point", both && apart < 0.005f && offWp < 0.005f,
               "%s: the eyes' points %.2f mm apart, %.2f mm from the line's crossing at most", fname, apart * 1000.0f, offWp * 1000.0f);
    }
    laserdotdraw::Release();
}

// ---- l5: hiding the game's dot ----
void RowHide() {
    const uint64_t light = 0x1234'5678'9ABC'DEF0ull;
    struct Case {
        const char* what;
        laserdot::HideInputs in;
        int want;
    };
    const auto in = [&](int mode, bool armed, uint64_t ps, uint64_t lightPs, bool texture, bool placeKnown, float placeOff) {
        laserdot::HideInputs h;
        h.mode = mode, h.armed = armed, h.ps = ps, h.lightPs = lightPs, h.texture = texture, h.placeKnown = placeKnown, h.placeOff = placeOff;
        return h;
    };
    const Case cases[] = {
        {"laserdot 0: never", in(0, true, light, light, true, true, 0.01f), laserdot::kKeepMode},
        {"laserdot 2 (both shown): never", in(2, true, light, light, true, true, 0.01f), laserdot::kKeepMode},
        {"no laser gun's body this frame or the last: never", in(1, false, light, light, true, true, 0.01f), laserdot::kKeepNotArmed},
        {"the player's own light: hidden", in(1, true, light, light, true, true, 0.04f), laserdot::kHide},
        {"an enemy's light 5 m off: kept", in(1, true, light, light, true, true, 5.0f), laserdot::kKeepFar},
        {"the flashlight (another texture): kept", in(1, true, light, light, false, true, 0.02f), laserdot::kKeepOtherTexture},
        {"another light shader: kept", in(1, true, 0x42ull, light, true, true, 0.02f), laserdot::kKeepOtherShader},
        {"armed but the shader not learned: kept", in(1, true, light, 0, true, true, 0.02f), laserdot::kKeepNotLearned},
        {"its constants not noted this frame: kept", in(1, true, light, light, true, false, 0.0f), laserdot::kKeepNoPlace},
        {"just within 15 cm: hidden", in(1, true, light, light, true, true, 0.149f), laserdot::kHide},
        {"just past 15 cm: kept", in(1, true, light, light, true, true, 0.151f), laserdot::kKeepFar},
    };
    for (const Case& c : cases) {
        const int got = laserdot::HideDecision(c.in);
        Report("l5", c.what, got == c.want, "verdict %d (wanted %d)", got, c.want);
    }
    // As built: H2's numbers not learned yet (laserrows.h), so laserdot 1 refuses to draw until a hide is ready.
    laserdot::GateInputs g;
    g.mode = 1, g.hideReady = laserrows::kLightPs != 0, g.beam = true, g.inHand = true, g.view = true, g.eye = 0;
    const int gate = laserdot::GateOf(g);
    Report("l5", "as built (H2 not learned): laserdot 1 refuses, never two dots", laserrows::kLightPs != 0 || gate == laserdot::kGateHideNotReady,
           "kLightPs %016llx: %s", static_cast<unsigned long long>(laserrows::kLightPs), laserdot::GateName(gate));
}

// ---- l6: the gates ----
void RowGates() {
    const auto gate = [](int mode, bool ready, bool beam, bool inHand, bool view, int eye, bool scope, bool twice) {
        laserdot::GateInputs g;
        g.mode = mode, g.hideReady = ready, g.beam = beam, g.inHand = inHand, g.view = view, g.eye = eye, g.scope = scope, g.drawnAlready = twice;
        return laserdot::GateOf(g);
    };
    struct Case {
        const char* what;
        int got, want;
    };
    const Case cases[] = {
        {"laserdot 1, hide ready, beam, in hand, view, eye 0: drawn", gate(1, true, true, true, true, 0, false, false), laserdot::kGateDraw},
        {"laserdot 2 needs no hide: drawn", gate(2, false, true, true, true, 1, false, false), laserdot::kGateDraw},
        {"laserdot 0: off", gate(0, true, true, true, true, 0, false, false), laserdot::kGateOff},
        {"laserdot 1 with no hide: refused", gate(1, false, true, true, true, 0, false, false), laserdot::kGateHideNotReady},
        {"no beam this frame (the light key, zoomed, put away, a cutscene): none", gate(2, true, false, true, true, 0, false, false), laserdot::kGateNoBeam},
        {"a lying gun: none", gate(2, true, true, false, true, 0, false, false), laserdot::kGateLying},
        {"in a scope's own picture: none", gate(2, true, true, true, true, 0, true, false), laserdot::kGateScope},
        {"ViewOfDraw not known: none", gate(2, true, true, true, false, 0, false, false), laserdot::kGateNoView},
        {"the eye not known: none", gate(2, true, true, true, true, -1, false, false), laserdot::kGateNoEye},
        {"drawn in this eye this frame already: none", gate(2, true, true, true, true, 1, false, true), laserdot::kGateTwice},
    };
    for (const Case& c : cases)
        Report("l6", c.what, c.got == c.want, "%s (wanted: %s)", laserdot::GateName(c.got), laserdot::GateName(c.want));
    // Anchor B: a dot parked at the beam drawn at the sky of its own eye in its own frame only.
    laserdot::Park p{true, 0, 100};
    const bool same = laserdot::ParkDue(p, 0, 100), otherEye = laserdot::ParkDue(p, 1, 100), nextFrame = laserdot::ParkDue(p, 0, 101);
    laserdot::Park none;
    const bool empty = laserdot::ParkDue(none, -1, 0);
    Report("l6", "a parked dot drawn only at its own eye's sky in its own frame", same && !otherEye && !nextFrame && !empty,
           "same eye and frame %d, the other eye %d, the next frame %d, none parked %d", same, otherEye, nextFrame, empty);
    // One of the two dots always there (OneDot): a second of beams drawn in neither picture and the game's is left to it, then tried again by itself.
    {
        laserdot::OneDot d;
        uint64_t now = 1000;
        const auto beams = [&](int n, bool drawn) {  // two a frame, 14 ms; those the hide lets through alone count
            for (int i = 0; i < n; ++i) {
                now += 7;
                d.Beam(now);
                if (d.May(now))
                    drawn ? d.Drawn() : d.Undrawn();
            }
        };
        beams(500, true);
        const bool drawnOn = d.May(now);
        beams(143, false);
        const bool still = d.May(now);
        beams(1, false);
        const bool left = !d.May(now);
        beams(420, false);
        const bool waits = !d.May(now);  // (2.9 s on)
        beams(10, false);
        const bool again = d.May(now);
        beams(24, false);
        const bool leftAgain = !d.May(now);
        beams(500, false);
        const bool longer = !d.May(now);  // (3.5 s: 6 now)
        beams(360, false);
        const bool third = d.May(now);
        beams(1, true);
        beams(100, false);
        const bool afresh = d.May(now) && d.waits == 0;
        beams(100, false);
        const bool gone = !d.May(now);
        now += 1500;  // (a load, a menu, another gun)
        d.Beam(now);
        const bool back = d.May(now) && d.undrawn == 0;
        Report("l6", "no dot of the mod's for a second: the game's, then tried again", drawnOn && still && left && waits && again && leftAgain && longer && third && afresh && gone && back,
               "%d%d%d waits %d, tried %d, left %d, longer %d, tried %d, a dot drawn starts afresh %d, left %d, a second without a beam too %d", drawnOn, still, left, waits, again,
               leftAgain, longer, third, afresh, gone, back);
    }
    // A refusal said once.
    uint32_t said = 0;
    const bool first = laserdot::FirstTime(said, laserdot::kGateNoView), second = laserdot::FirstTime(said, laserdot::kGateNoView),
               other = laserdot::FirstTime(said, laserdot::kGateScope);
    Report("l6", "the view not known said once", first && !second && other, "first %d, again %d, another reason %d", first, second, other);
}

// ---- l7: the wiring, read from src ----
// A source of this project (beside the build folder this runs from, else in the working folder), its CRs taken out; false: not there.
bool Source(const char* relative, std::string& out) {
    char exe[MAX_PATH] = "";
    GetModuleFileNameA(nullptr, exe, MAX_PATH);
    std::string beside = exe;
    beside.resize(beside.find_last_of("\\/") + 1);  // (build\)
    const std::string roots[] = {beside + "..\\", ""};
    for (const std::string& r : roots) {
        FILE* f = nullptr;
        if (fopen_s(&f, (r + relative).c_str(), "rb") != 0 || !f)
            continue;
        out.clear();
        char part[65536];
        for (size_t got; (got = std::fread(part, 1, sizeof(part), f)) > 0;)
            for (size_t i = 0; i < got; ++i)
                if (part[i] != '\r')
                    out += part[i];
        std::fclose(f);
        return true;
    }
    return false;
}
// A function's text, from its signature (with its opening brace) to the brace that closes it at a line's start; empty: not there.
std::string BodyOf(const std::string& code, const char* signature) {
    const size_t at = code.find(signature);
    const size_t close = at == std::string::npos ? at : code.find("\n}", at);
    return close == std::string::npos ? std::string() : code.substr(at, close + 2 - at);
}
// The parts in this order, each once from the last one's end on (a part missing or out of its place: which).
const char* Missing(const std::string& text, std::initializer_list<const char*> parts) {
    size_t at = 0;
    for (const char* p : parts) {
        const size_t found = text.find(p, at);
        if (found == std::string::npos)
            return p;
        at = found + std::strlen(p);
    }
    return nullptr;
}
void Wired(const char* what, const std::string& text, std::initializer_list<const char*> parts) {
    const char* missing = text.empty() ? "the function itself" : Missing(text, parts);
    std::string one = missing ? missing : "";
    for (char& c : one)
        c = c == '\n' ? ' ' : c;
    Report("l7", what, !missing, "%s%s", missing ? "not there, or out of its place: " : "in its place", one.c_str());
}
void RowWiring() {
    std::string skin, effects, runtime, ground;
    if (!Source("src\\skin.cpp", skin) || !Source("src\\effects.cpp", effects) || !Source("src\\xr_runtime.cpp", runtime) ||
        !Source("src\\ground.cpp", ground)) {
        Skip("l7", "the wiring: the sources not found beside the build folder nor in the working folder");
        return;
    }
    const std::string held = BodyOf(skin, "bool DrawHeldPart(int which, ID3D11DeviceContext* ctx, UINT count, UINT start, INT base) {");
    Wired("skin.cpp DrawHeldPart: the held gun's draw told (a sight's own draw left out), then the dot right after its own draw, past the host's noting", held,
          {"laserdot::Beam laserBeam;", "if (laserdot::Wanted()) {", "const laserdot::HeldNote note{count, start, base, kind.bodyIndices, colour, t.gun, exact,",
           "laserdot::MaybeBeam(count, start) && SightOwnRow(thisDraw, frameNow, kind.bodyIndices) >= 0}",
           "laserdot::NoteHeldDraw(note, inverse, game, laserBeam);",
           "noting.End(which, ctx, hostKind,", "if (laserBeam.isBeam) {", "ViewOfDraw(ctx, vp, eye, viewToArms)",
           "laserdot::AfterBeam(which, ctx, laserBeam, bones, placing.fromWorld, placing.origin, placing.have,", "drawCopies(shown);"});
    Wired("skin.cpp HandleUpload: the small uploads noted while the hide or survey 3 looks", BodyOf(skin, "void HandleUpload(const PendingMap& p) {"),
          {"if (p.fresh) {", "if (laserdot::WatchingUploads())\n", "laserdot::NoteUpload(p.resource, data, p.size);"});
    Wired("skin.cpp Map: what a Map hands out noted while H1 may look, whatever kind of map", BodyOf(skin, "HRESULT Map(int which, ID3D11DeviceContext* ctx,"),
          {"if (SUCCEEDED(hr) && mapped && laserdot::WatchingMaps())\n", "laserdot::NoteMap(mapped->pData);", "if (FAILED(hr) || !mapped ||"});
    const std::string words = BodyOf(skin, "void ReadWeaponSelection() {");
    Wired("skin.cpp's words: off with no weapon.txt and with no line; the hide set before the mode, whose line says how the game's dot is hidden", words,
          {"laserdot::SetHide(false);", "laserdot::SetMode(0, 0.0f, 0.0f);", "laserdot::SetSurvey(0);", "lastWrite = {};",
           "int laserDot = 0, laserDotHide = 0, laserDotSurvey = -1;", "weaponwords::WordAt(line, \"laserdotsurvey\")",
           "weaponwords::WordAt(line, \"laserdothide\")", "weaponwords::WordAt(line, \"laserdot\")", "laserdot::SetHide(laserDotHide != 0);",
           "laserdot::SetMode(laserDot, laserDotBrightness, laserDotSize);", "laserdot::SetSurvey(laserDotSurvey);"});
    Wired("effects.cpp HiddenPs: the game's own dot asked about first, by every kind of draw", BodyOf(effects, "bool HiddenPs(ID3D11DeviceContext* ctx) {"),
          {"if (laserdot::HideGameDot(ctx, kTypeNames[t_drawType], t_drawCount))\n        return true;\n", "if (!g_anyHidePs.load("});
    for (const char* draw : {"void STDMETHODCALLTYPE Draw0(", "void STDMETHODCALLTYPE Draw1("}) {
        const bool second = std::strstr(draw, "Draw1") != nullptr;
        Wired(second ? "effects.cpp Draw1: a dot parked for the eye's sky drawn before it" : "effects.cpp Draw0: a dot parked for the eye's sky drawn before it",
              BodyOf(effects, draw), {"NoteDraw(c, kPlain, count, 1);", second ? "laserdot::BeforeSky(1, c, count);" : "laserdot::BeforeSky(0, c, count);",
                                      "if (HiddenPs(c) || LensFlare(c, count))"});
    }
    Wired("xr_runtime.cpp OnPresent: the dot's frame right after the ground's, whose ray it asks for", BodyOf(runtime, "void OnPresent(IDXGISwapChain* swap) {"),
          {"ground::OnFrame();\n    laserdot::OnFrame();"});
    Wired("ground.cpp SweepBack: the cast's time with its answer", BodyOf(ground, "int SweepBack(uint32_t serial, SweepHit& out) {"),
          {"out.micros = c.micros;"});

    // No number in the dot's own files is one of the game's addresses (bf3.exe's image, 0x00401000 to 0x02800000 unslid).
    int numbers = 0, addresses = 0, files = 0;
    std::string first;
    for (const char* name :
         {"src\\laserdot.cpp", "src\\laserdot.h", "src\\laserdotdraw.cpp", "src\\laserdotdraw.h", "src\\laserdotmath.h", "src\\laserrows.h"}) {
        std::string code;
        if (!Source(name, code))
            continue;
        ++files;
        for (size_t at = code.find("0x"); at != std::string::npos; at = code.find("0x", at + 2)) {
            size_t end = at + 2;
            while (end < code.size() && std::isxdigit(static_cast<unsigned char>(code[end])))
                ++end;
            if (end == at + 2 || end - at > 10)
                continue;  // ("0x.." in a word, or a 64-bit checksum)
            ++numbers;
            const unsigned long value = std::strtoul(code.c_str() + at, nullptr, 16);
            if (value >= 0x00401000ul && value < 0x02800000ul) {
                ++addresses;
                if (first.empty())
                    first = std::string(name) + " " + code.substr(at, end - at);
            }
        }
    }
    Report("l7", "no address of the game's in the dot's own files", files == 6 && numbers > 0 && addresses == 0,
           "%d files, %d hex numbers, %d in the game's image%s%s", files, numbers, addresses, first.empty() ? "" : ": ", first.c_str());
}

}  // namespace

int main() {
    std::printf("laserdottest: the laser's dot (src/laserdotmath.h, src/laserdotdraw.cpp)\n");
    RowLine();
    RowCut();
    RowSize();
    RowWarp();
    RowHide();
    RowGates();
    RowWiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
