// Pictures drawn off-centre (src/offcentre.h, as skin.cpp's FOV fix, viewturn.h's body lock and xr_runtime.cpp run it), without the game:
//   o1  an off-centre view-projection at the game's 55 degrees (any turn, any place, the window moved across and up by up to 0.2 of the picture): its rows
//       split into the scale (1/tan 27.5) and the part along w, 2 x the move, to 1e-5
//   o2  widened by the FOV fix's k (wide / game), its parts along w kept: the one made at the picture's 105.9 degrees with the same move (1e-5 of the row)
//   o3  the Pimax player's line (offcentre 0.105 0): the x row's length 0.6% over the game's scale (the 0.2% the FOV fix allowed refused every arms' view,
//       2026-12-17); its scale within 0.01%
//   o4  centred: the split's scale the row's length to the bit, its part along w none, and the widening the row times k to the bit (as the FOV fix always did)
//   o5  the headset's own field (FromField): the Pimax Dream Air SE's (left eye 52.3 left, 40.2 right, 46.5 up and down; the right eye mirrored) gives 0.105
//       outward (0.0005) and none down; the Steam Frame's (49.8 every way) none; a field lower than high, the share down; straight ahead where the headset's
//       own field has it (the share of the picture to its left, 1e-6)
//   o6  refused: NaN, a side past 85 degrees; the name test (aapvr, Pimax, any case; not lighthouse)
//   o7  the body lock (viewturn.h): an off-centre per-view projection at the game's field is the game's (left for the FOV fix), not one to widen; widened by
//       WidenPerView, its part along w kept
//   o8  the HUD over the whole window placed for each eye (eyefx.h SplitForEyes): each eye shows its own half's pieces alone, none lost; the Pimax
//       player's compass and ammo where each eye has them, no strip of the window's middle at the right eye's far edge
//   o9  one picture over the whole window (a load's), each eye its own part (offcentre.h WholeWindowEye): the Pimax player's line (0.105, a window 4800 x 2400
//       at twice an eye's width) gives the left eye x 948 to 3348 and the right eye 1452 to 3852, the whole height, and the very angles the eyes' own
//       off-centre pictures are told (1e-6 rad): straight ahead in each part where it is in the eye's own picture, the same pixels per degree as the window's;
//       a move down too: made smaller about straight ahead, inside the window, its shares kept; refused: NaN, a move past 0.45, no window
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/eyefx.h"
#include "../src/offcentre.h"
#include "../src/viewturn.h"

namespace {

int g_checks = 0, g_failed = 0;

void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAILED: %s\n", what);
    }
}

constexpr double kPi = 3.14159265358979;

// A view-projection (rows; points as columns): P (x: s x + ox w, y: s y + oy w, z: a z + b, w: the view's forward) times a rigid view (turned by yaw, pitch,
// roll; at eye).
void MakeVp(double fovDeg, double ox, double oy, double yaw, double pitch, double roll, const double eye[3], float out[16]) {
    const double s = 1.0 / std::tan(0.5 * fovDeg * kPi / 180.0);
    // The view's rows: right, up, forward (unit, square), from the three turns.
    const double cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch), cr = std::cos(roll), sr = std::sin(roll);
    const double f[3] = {sy * cp, sp, cy * cp};
    const double r0[3] = {cy, 0.0, -sy};
    const double u0[3] = {-sy * sp, cp, -cy * sp};
    double r[3], u[3];
    for (int i = 0; i < 3; ++i)
        r[i] = cr * r0[i] + sr * u0[i], u[i] = -sr * r0[i] + cr * u0[i];
    const double a = 1.0006, b = -0.06;
    const double* rows[3] = {r, u, f};
    double view[3][4];
    for (int k = 0; k < 3; ++k) {
        for (int i = 0; i < 3; ++i)
            view[k][i] = rows[k][i];
        view[k][3] = -(rows[k][0] * eye[0] + rows[k][1] * eye[1] + rows[k][2] * eye[2]);
    }
    for (int c = 0; c < 4; ++c) {
        out[c] = static_cast<float>(s * view[0][c] + ox * view[2][c]);
        out[4 + c] = static_cast<float>(s * view[1][c] + oy * view[2][c]);
        out[8 + c] = static_cast<float>(a * view[2][c] + (c == 3 ? b : 0.0));
        out[12 + c] = static_cast<float>(view[2][c]);
    }
}

double MostOff(const float* a, const float* b, int n, double scale) {
    double most = 0.0;
    for (int i = 0; i < n; ++i)
        most = std::fmax(most, std::fabs(static_cast<double>(a[i]) - b[i]) / scale);
    return most;
}

}  // namespace

int main() {
    const double game = 55.0, wide = 105.9;
    const float gameScale = static_cast<float>(1.0 / std::tan(0.5 * game * kPi / 180.0)), wideScale = static_cast<float>(1.0 / std::tan(0.5 * wide * kPi / 180.0));
    // o1, o2: random turns, places and moves.
    {
        unsigned seed = 12345;
        const auto next = [&seed]() {
            seed = seed * 1664525u + 1013904223u;
            return (seed >> 8) / 16777216.0;
        };
        double worstSplit = 0.0, worstWiden = 0.0;
        for (int n = 0; n < 20000; ++n) {
            // Up to 0.4 (a move of 0.2 of the picture) either way; at least 0.001 (below offcentre::kNoShift, 0.0001, a part is read as none: o4).
            const auto move = [&next]() { const double v = 0.001 + next() * 0.399; return next() < 0.5 ? -v : v; };
            const double ox = n % 3 == 0 ? 0.0 : move(), oy = n % 5 == 0 ? 0.0 : move();
            const double eye[3] = {(next() - 0.5) * 20.0, (next() - 0.5) * 4.0, (next() - 0.5) * 20.0};
            const double yaw = next() * 2.0 * kPi, pitch = (next() - 0.5) * 2.8, roll = (next() - 0.5) * 0.6;
            float vp[16], wideVp[16];
            MakeVp(game, ox, oy, yaw, pitch, roll, eye, vp);
            MakeVp(wide, ox, oy, yaw, pitch, roll, eye, wideVp);
            const offcentre::Split x = offcentre::SplitRow(vp, vp + 12, 1), y = offcentre::SplitRow(vp + 4, vp + 12, 1);
            worstSplit = std::fmax(worstSplit, std::fabs(x.scale - gameScale) + std::fabs(y.scale - gameScale) + std::fabs(x.shift - ox) + std::fabs(y.shift - oy));
            const float k = wideScale / gameScale;
            offcentre::WidenRow(vp, vp + 12, 1, k, x.shift);
            offcentre::WidenRow(vp + 4, vp + 12, 1, k, y.shift);
            const double rowScale = 1.0 + std::fabs(eye[0]) + std::fabs(eye[1]) + std::fabs(eye[2]);  // (the fourth lane's size)
            worstWiden = std::fmax(worstWiden, MostOff(vp, wideVp, 16, rowScale));
        }
        std::printf("o1: worst split error %.2e; o2: worst widened error %.2e (of a row's size)\n", worstSplit, worstWiden);
        Check(worstSplit < 4e-5, "o1 the split's scale and part along w");
        Check(worstWiden < 1e-5, "o2 widened as the picture's own");
    }
    // o3: the Pimax player's line.
    {
        const double eye[3] = {1.0, 2.0, 3.0};
        float vp[16];
        MakeVp(game, 0.21, 0.0, 0.3, 0.1, 0.0, eye, vp);
        const float length = std::sqrt(vp[0] * vp[0] + vp[1] * vp[1] + vp[2] * vp[2]);
        const double over = length / gameScale - 1.0;
        const offcentre::Split x = offcentre::SplitRow(vp, vp + 12, 1);
        std::printf("o3: the x row's length %.4f against the game's scale %.4f: %.2f%% over; its scale %.4f, its part along w %.4f\n", length, gameScale,
                    over * 100.0, x.scale, x.shift);
        Check(over > 0.005 && over < 0.007, "o3 the row 0.6% long (refused by the 0.2% the FOV fix allowed)");
        Check(std::fabs(x.scale / gameScale - 1.0f) < 1e-4f && std::fabs(x.shift - 0.21f) < 1e-5f, "o3 its scale and move read");
    }
    // o4: centred, to the bit.
    {
        const double eye[3] = {-3.0, 1.5, 7.0};
        float vp[16], before[16];
        MakeVp(game, 0.0, 0.0, 1.1, -0.2, 0.05, eye, vp);
        std::memcpy(before, vp, sizeof(vp));
        const offcentre::Split x = offcentre::SplitRow(vp, vp + 12, 1), y = offcentre::SplitRow(vp + 4, vp + 12, 1);
        const float length = std::sqrt(vp[4] * vp[4] + vp[5] * vp[5] + vp[6] * vp[6]);
        Check(x.shift == 0.0f && y.shift == 0.0f && y.scale == length, "o4 centred: no part along w, the length to the bit");
        const float k = wideScale / gameScale;
        offcentre::WidenRow(vp, vp + 12, 1, k, x.shift);
        offcentre::WidenRow(vp + 4, vp + 12, 1, k, y.shift);
        bool same = true;
        for (int c = 0; c < 4; ++c) {
            float a = before[c], b = before[4 + c];
            a *= k, b *= k;
            same = same && a == vp[c] && b == vp[4 + c];
        }
        same = same && std::memcmp(before + 8, vp + 8, 8 * sizeof(float)) == 0;
        Check(same, "o4 centred: widened as ever, to the bit");
        // A part along w below kNoShift is read as none: the picture's middle then slides by (1 - k) of it, under 0.0001 of the picture (0.12 px of 2400).
        float tiny[16];
        MakeVp(game, 0.9e-4, 0.0, 0.4, 0.1, 0.0, eye, tiny);
        Check(offcentre::SplitRow(tiny, tiny + 12, 1).shift == 0.0f, "o4 a part along w under 0.0001 read as none");
    }
    // o5: the headset's own field.
    {
        const float d = static_cast<float>(kPi / 180.0);
        const float pimaxLeft[4] = {-52.3f * d, 40.2f * d, 46.5f * d, -46.5f * d}, pimaxRight[4] = {-40.2f * d, 52.3f * d, 46.5f * d, -46.5f * d};
        float outward = -1.0f, down = -1.0f;
        const bool ok = offcentre::FromField(pimaxLeft, pimaxRight, outward, down);
        std::printf("o5: the Pimax Dream Air SE's field: %.4f outward, %.4f down\n", outward, down);
        Check(ok && std::fabs(outward - 0.105f) < 0.0005f && std::fabs(down) < 1e-6f, "o5 the Pimax's own field gives his 0.105");
        const float frame[4] = {-49.8f * d, 49.8f * d, 49.8f * d, -49.8f * d};
        Check(offcentre::FromField(frame, frame, outward, down) && outward == 0.0f && down == 0.0f, "o5 the Frame's: none");
        const float low[4] = {-45.0f * d, 45.0f * d, 40.0f * d, -50.0f * d};
        Check(offcentre::FromField(low, low, outward, down) && outward == 0.0f && down > 0.08f && down < 0.09f, "o5 a field lower than high: moved down");
        // Straight ahead in the picture where the headset's own field has it: the share of the picture to its left (views.cpp: 0.5 - the window's move to the right).
        const float l = std::tan(52.3f * d), r = std::tan(40.2f * d);
        const float moveRight = -0.105f;  // (the left eye's window: outward is to the left)
        const float share = offcentre::MiddleShare(l, r);
        Check(std::fabs((0.5f - share) - l / (l + r)) < 1e-6f && std::fabs(share - moveRight) < 0.0005f, "o5 straight ahead where the headset's field has it");
    }
    // o6: refused, and the name.
    {
        const float d = static_cast<float>(kPi / 180.0);
        const float nan[4] = {std::nanf(""), 0.7f, 0.7f, -0.7f}, wild[4] = {-89.0f * d, 40.0f * d, 45.0f * d, -45.0f * d}, fine[4] = {-0.8f, 0.8f, 0.8f, -0.8f};
        float outward = 0.0f, down = 0.0f;
        Check(!offcentre::FromField(nan, fine, outward, down) && !offcentre::FromField(fine, wild, outward, down), "o6 NaN and a side past 85 degrees refused");
        Check(offcentre::NameHas("SteamVR/OpenXR : aapvr", "aapvr") && offcentre::NameHas("Pimax Crystal", "pimax") && offcentre::NameHas("PIMAX", "pimax") &&
                  !offcentre::NameHas("SteamVR/OpenXR : lighthouse", "pimax") && !offcentre::NameHas("SteamVR/OpenXR : lighthouse", "aapvr") &&
                  !offcentre::NameHas(nullptr, "aapvr") && !offcentre::NameHas("aap", "aapvr"),
              "o6 the headset's name");
    }
    // o7: the body lock's per-view constants (a projection at +112, its view-projection at +176, the one for points less the eye at +240).
    {
        float f[88] = {};
        const double eye[3] = {0.4, 1.6, -0.2}, none[3] = {0.0, 0.0, 0.0};
        float proj[16], vp[16], fromEye[16];
        MakeVp(game, 0.21, 0.0, 0.0, 0.0, 0.0, none, proj);
        MakeVp(game, 0.21, 0.0, 0.7, 0.2, 0.0, eye, vp);
        MakeVp(game, 0.21, 0.0, 0.7, 0.2, 0.0, none, fromEye);
        std::memcpy(f + viewturn::kProjectionAt, proj, sizeof(proj));
        std::memcpy(f + viewturn::kViewProjectionAt, vp, sizeof(vp));
        std::memcpy(f + viewturn::kFromEyeAt, fromEye, sizeof(fromEye));
        float scale = 0.0f;
        Check(viewturn::BodyFovOf(f + viewturn::kProjectionAt, wideScale, gameScale, scale) == viewturn::kFovGame, "o7 an off-centre body view at the game's field: the game's");
        // At another field (60 degrees, a weapon's own): widened to the picture's, its part along w kept.
        MakeVp(60.0, 0.21, 0.0, 0.7, 0.2, 0.0, eye, vp);
        std::memcpy(f + viewturn::kViewProjectionAt, vp, sizeof(vp));
        MakeVp(60.0, 0.21, 0.0, 0.0, 0.0, 0.0, none, proj);
        std::memcpy(f + viewturn::kProjectionAt, proj, sizeof(proj));
        float from = 0.0f;
        const viewturn::BodyFov fov = viewturn::WidenPerView(f, wideScale, gameScale, from);
        float wideVp[16];
        MakeVp(wide, 0.21, 0.0, 0.7, 0.2, 0.0, eye, wideVp);
        const double off = MostOff(f + viewturn::kViewProjectionAt, wideVp, 16, 3.0);
        std::printf("o7: a 60-degree off-centre body view widened: %.2e from the picture's own\n", off);
        Check(fov == viewturn::kFovWidened && off < 1e-5, "o7 widened with its part along w kept");
    }
    // o8: the HUD over the whole window placed for each eye (eyefx.h SplitForEyes, as overlay.cpp draws it): each eye's part shows its own half's pieces,
    // moved and scaled as that eye's, and none of the other half's (a rounding pixel at most), at any share and scale; the Pimax player's case exactly.
    {
        struct Span {
            double a, b;
            double Length() const { return b > a ? b - a : 0.0; }
        };
        const auto cut = [](Span s, double lo, double hi) { return Span{std::max(s.a, lo), std::min(s.b, hi)}; };
        const auto placed = [](Span s, double eye, double k, double dx) {
            const double c = 0.5 * eye;
            return Span{c + k * (s.a - c) + dx, c + k * (s.b - c) + dx};
        };
        double worstGhost = 0.0, worstLost = 0.0;
        const double eyes[2] = {2400.0, 2048.0}, ks[4] = {1.0, 0.9, 0.8, 1.0}, shifts[5] = {252.0, 0.0, -100.0, 37.0, 10.0};
        unsigned seed = 12345u;
        const auto next = [&seed]() { return (seed = seed * 1664525u + 1013904223u) / 4294967296.0; };
        for (double eye : eyes)
            for (double k : ks)
                for (double shift : shifts) {
                    const eyefx::EyeSplit s = eyefx::SplitForEyes(static_cast<float>(eye), static_cast<float>(k), static_cast<float>(shift));
                    for (int n = 0; n < 400; ++n) {
                        double a = next() * 2.0 * eye, b = next() * 2.0 * eye;
                        if (b < a)
                            std::swap(a, b);
                        const Span piece{a, b}, left = cut(piece, 0.0, eye), right = cut(piece, eye, 2.0 * eye);
                        // The left eye's draw: the left half's pieces as the left eye's; nothing of the right half's.
                        worstGhost = std::max(worstGhost, cut(placed(right, eye, k, s.leftDx), 0.0, static_cast<double>(s.leftEnd)).Length());
                        worstLost = std::max(worstLost, cut(placed(left, eye, k, shift), 0.0, eye).Length() -
                                                            cut(placed(left, eye, k, s.leftDx), 0.0, static_cast<double>(s.leftEnd)).Length());
                        // The right half's own in the right eye: scaled about that eye's middle, moved left; nothing of the left half's.
                        const Span own{1.5 * eye + k * (right.a - 1.5 * eye) - shift, 1.5 * eye + k * (right.b - 1.5 * eye) - shift};
                        worstGhost = std::max(worstGhost, cut(placed(left, eye, k, s.rightDx), static_cast<double>(s.rightFrom), 2.0 * eye).Length());
                        const Span ownDrawn = cut(placed(right, eye, k, s.rightDx), static_cast<double>(s.rightFrom), 2.0 * eye);
                        worstLost = std::max(worstLost, cut(own, eye, 2.0 * eye).Length() - ownDrawn.Length());
                        worstGhost = std::max(worstGhost, std::fabs(ownDrawn.Length() ? ownDrawn.a - std::max(own.a, eye) : 0.0));
                        // The copy: the left half's pieces a whole eye right less the share; nothing of the right half's (the window's middle at the far edge).
                        worstGhost = std::max(worstGhost, cut(placed(right, eye, k, s.copyDx), eye, static_cast<double>(s.copyEnd)).Length());
                        worstLost = std::max(worstLost, cut(placed(left, eye, k, eye - shift), eye, 2.0 * eye).Length() -
                                                            cut(placed(left, eye, k, s.copyDx), eye, static_cast<double>(s.copyEnd)).Length());
                    }
                }
        std::printf("o8: the HUD over the whole window placed: at most %.2f px of the other half shown, %.2f px of its own lost\n", worstGhost, worstLost);
        Check(worstGhost <= 1.0 && worstLost <= 1.0, "o8 each eye's part its own half's alone, none lost (a rounding pixel at most)");
        // The Pimax player's (offcentre 0.105, an eye 2400 px: 252 px inward): the compass at the window's far left, the ammo at its far right, the strip
        // just right of the window's middle.
        const eyefx::EyeSplit p = eyefx::SplitForEyes(2400.0f, 1.0f, 252.0f);
        const Span compass{0.0, 200.0}, ammo{4600.0, 4800.0}, middle{2400.0, 2652.0};
        const Span compassLeft = cut(placed(compass, 2400.0, 1.0, p.leftDx), 0.0, static_cast<double>(p.leftEnd));
        const Span ammoRight = cut(placed(ammo, 2400.0, 1.0, p.rightDx), static_cast<double>(p.rightFrom), 4800.0);
        const double ammoLeft = cut(placed(ammo, 2400.0, 1.0, p.leftDx), 0.0, static_cast<double>(p.leftEnd)).Length();
        const double middleFar = cut(placed(middle, 2400.0, 1.0, p.copyDx), 2400.0, static_cast<double>(p.copyEnd)).Length();
        Check(compassLeft.a == 252.0 && compassLeft.b == 452.0 && ammoRight.a == 4348.0 && ammoRight.b == 4548.0 && ammoLeft == 0.0 && middleFar == 0.0 &&
                  p.leftEnd == 2400 && p.rightFrom == 2400 && p.copyEnd == 4548,
              "o8 the Pimax player's: the compass 252 px right in the left eye, the ammo 252 px left in the right eye, no middle strip at its far edge");
        // Centred and unscaled: the cuts are the eyes' own edges, the moves none (the left eye's and its own) and a whole eye (the copy), as before.
        const eyefx::EyeSplit c = eyefx::SplitForEyes(2400.0f, 1.0f, 0.0f);
        Check(c.leftDx == 0.0f && c.rightDx == 0.0f && c.copyDx == 2400.0f && c.leftEnd == 2400 && c.rightFrom == 2400 && c.copyEnd == 4800,
              "o8 centred: the eyes' own edges, as before");
    }
    {
        // o9: the eyes' parts of one picture over the whole window. The window 4800 x 2400 at the game's field: its height's half tangent H, its width's twice
        // that (GameFov(false)); one eye's, side by side, H both ways (GameFov(true)).
        const float H = static_cast<float>(std::tan(0.5 * 105.9 * kPi / 180.0)), W = 2.0f * H, w = H, h = H;
        offcentre::Crop left, right;
        const bool both = offcentre::WholeWindowEye(W, H, 4800, 2400, w, h, -0.105f, 0.0f, left) && offcentre::WholeWindowEye(W, H, 4800, 2400, w, h, 0.105f, 0.0f, right);
        std::printf("o9: the left eye's part x %d to %d y %d to %d, the right eye's x %d to %d y %d to %d\n", left.x, left.x + left.width, left.y,
                    left.y + left.height, right.x, right.x + right.width, right.y, right.y + right.height);
        Check(both && left.x == 948 && left.width == 2400 && right.x == 1452 && right.width == 2400 && left.y == 0 && left.height == 2400 && right.y == 0 &&
                  right.height == 2400,
              "o9 the Pimax player's line: the left eye's part x 948 to 3348, the right eye's 1452 to 3852, the whole height");
        // The angles the eyes' own off-centre pictures are told (xr_runtime.cpp EyeFov): atan(w (2 right -+ 1)), atan(h (2 up +- 1)).
        const auto eyeFov = [&](float r, float u, float out[4]) {
            out[0] = std::atan(w * (2.0f * r - 1.0f)), out[1] = std::atan(w * (2.0f * r + 1.0f)), out[2] = std::atan(h * (2.0f * u + 1.0f)),
            out[3] = std::atan(h * (2.0f * u - 1.0f));
        };
        float l4[4], r4[4];
        eyeFov(-0.105f, 0.0f, l4);
        eyeFov(0.105f, 0.0f, r4);
        const float worst = std::max({std::fabs(left.left - l4[0]), std::fabs(left.right - l4[1]), std::fabs(left.up - l4[2]), std::fabs(left.down - l4[3]),
                                      std::fabs(right.left - r4[0]), std::fabs(right.right - r4[1]), std::fabs(right.up - r4[2]), std::fabs(right.down - r4[3])});
        std::printf("o9: the parts' angles off the eyes' own: %.2e rad at most\n", worst);
        Check(worst <= 1e-6f, "o9 each part told the very field its eye's own off-centre picture is told (1e-6 rad)");
        // Straight ahead (the window's middle, x 2400) in each part where the eye's own picture has it: 0.605 of its width from its left (the left eye), 0.395
        // (the right); the same pixels per tangent as the window's.
        Check(std::fabs((2400.0 - left.x) / left.width - 0.605) < 1e-6 && std::fabs((2400.0 - right.x) / right.width - 0.395) < 1e-6,
              "o9 straight ahead where the eye's own picture has it");
        Check(std::fabs((std::tan(left.right) - std::tan(left.left)) / left.width - 2.0 * W / 4800.0) < 1e-6, "o9 the window's own pixels per tangent");
        // A move down as well (0.1): the part made smaller about straight ahead so it stays inside the window, the moves' shares kept.
        offcentre::Crop low;
        const bool lowOk = offcentre::WholeWindowEye(W, H, 4800, 2400, w, h, -0.105f, -0.1f, low);
        const double tl = std::tan(low.left), tr = std::tan(low.right), tu = std::tan(low.up), td = std::tan(low.down);
        std::printf("o9: moved down 0.1 too: x %d to %d y %d to %d, shares %.4f across %.4f up\n", low.x, low.x + low.width, low.y, low.y + low.height,
                    (tl + tr) / (2.0 * (tr - tl)), (tu + td) / (2.0 * (tu - td)));
        Check(lowOk && low.x >= 0 && low.y >= 0 && low.x + low.width <= 4800 && low.y + low.height <= 2400 && low.width < 2400 &&
                  std::fabs((tl + tr) / (2.0 * (tr - tl)) + 0.105) < 1e-3 && std::fabs((tu + td) / (2.0 * (tu - td)) + 0.1) < 1e-3,
              "o9 moved down as well: inside the window, the shares kept");
        offcentre::Crop none;
        const float nan = std::nanf("");
        Check(!offcentre::WholeWindowEye(W, H, 4800, 2400, w, h, nan, 0.0f, none) && !offcentre::WholeWindowEye(W, H, 4800, 2400, w, h, 0.5f, 0.0f, none) &&
                  !offcentre::WholeWindowEye(W, H, 0, 2400, w, h, 0.1f, 0.0f, none) && !offcentre::WholeWindowEye(nan, H, 4800, 2400, w, h, 0.1f, 0.0f, none),
              "o9 refused: NaN, a move past 0.45, no window");
    }
    std::printf("offcentretest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
