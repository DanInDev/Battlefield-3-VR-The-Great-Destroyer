// The thumbs up (src/thumbsup.h, src/thumbsupposes.h) onto the mod's own posed hand (src/handpose.cpp), without the game:
//   t1  the way in: a felt thumb's fist shows it whole in 0.12 s and it goes the same way; never a leap (the share a picture, 72 a second)
//   t2  a thumb that brushes a button (under 0.1 s) doesn't put it out; one that stays down does, and the hand opening does at once
//   t3  a controller that feels no thumb: grip and trigger held and the hand turned thumb up (35 degrees) for 0.15 s; not level, not down, not with either open
//   t4  a hand that isn't empty never shows it; one that takes something lets go of it on the way out alone
//   p1  the pose: every bone whole (a turn, no stretch) at every share of the way in, on each of the four hands, both hands; the palm where it was
//   p2  every finger's own length kept on the way (its joints as far apart as at rest, within 7 mm: the game's knuckles aren't quite where the mod has them)
//   p3  no finger leaps: a picture's part of the way in moves no finger tip further than 4 cm (from pointing to closed in 0.12 s)
//   p4  at the end the thumb points away from the four fingers' knuckles along the hand's side, near straight, and the four tips lie at the palm
//   p5  the left hand's is the right's mirror image, bit for bit
//   p6  with the share at 0 the hand is as it was, bit for bit
// Usage: thumbsuptest. The exit code is the number of failed checks.

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>

#include "../src/handpose.h"
#include "../src/thumbsup.h"

namespace {
int g_checks = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    ++g_checks, g_failed += !ok;
    std::printf("%s %s: %s\n     ", ok ? "ok  " : "FAIL", id, what);
    va_list a;
    va_start(a, format);
    std::vprintf(format, a);
    va_end(a);
    std::printf("\n");
}
constexpr float kPicture = 1.0f / 72.0f;
void At(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}
float Apart(const float* a, const float* b) { return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2])); }

void Rule() {
    using thumbsup::Sense;
    Sense up{true, true, true, 1.0f, 1.0f, 1.0f};
    thumbsup::Hand h;
    float was = 0.0f, leap = 0.0f, in = 0.0f, out = 0.0f;
    for (int i = 1; i <= 20; ++i) {
        const float v = thumbsup::Step(h, up, kPicture);
        leap = std::max(leap, std::fabs(v - was)), was = v;
        if (v >= 1.0f && in == 0.0f)
            in = static_cast<float>(i) * kPicture;
    }
    Sense open = up;
    open.up = false, open.pull = open.squeeze = 0.0f;
    for (int i = 1; i <= 20; ++i) {
        const float v = thumbsup::Step(h, open, kPicture);
        leap = std::max(leap, std::fabs(v - was)), was = v;
        if (v <= 0.0f && out == 0.0f)
            out = static_cast<float>(i) * kPicture;
    }
    Report("t1", "in over 0.12 s, out the same way, never a leap", in > 0.09f && in < 0.14f && out > 0.09f && out < 0.14f && leap < 0.2f, "in %.3f s, out %.3f s, at most %.2f of the way in a picture", in, out, leap);

    h = {};
    for (int i = 0; i < 20; ++i)
        thumbsup::Step(h, up, kPicture);
    Sense brushed = up;
    brushed.up = false;
    float least = 1.0f;
    for (int k = 0; k < 5; ++k) {
        for (int i = 0; i < 6; ++i)
            least = std::min(least, thumbsup::Step(h, brushed, kPicture));
        for (int i = 0; i < 4; ++i)
            least = std::min(least, thumbsup::Step(h, up, kPicture));
    }
    float down = 1.0f;
    for (int i = 0; i < 18; ++i)
        down = thumbsup::Step(h, brushed, kPicture);
    for (int i = 0; i < 20; ++i)
        thumbsup::Step(h, up, kPicture);
    const float first = thumbsup::Step(h, open, kPicture);
    Report("t2", "a brushed button doesn't put it out, a thumb down does, an opened hand at once", least == 1.0f && down == 0.0f && first < 1.0f, "brushed five times 83 ms: %.2f at the least; down 0.25 s: %.2f; opened, the first picture: %.2f", least,
           down, first);

    const auto turned = [](float pull, float squeeze, float degrees, int pictures) {
        thumbsup::Hand x;
        float v = 0.0f;
        for (int i = 0; i < pictures; ++i)
            v = thumbsup::Step(x, Sense{true, false, false, pull, squeeze, std::cos(degrees * 0.01745329f)}, kPicture);
        return v;
    };
    const float good = turned(1, 1, 20, 40), soon = turned(1, 1, 20, 9), slanted = turned(1, 1, 34, 40), level = turned(1, 1, 90, 40), over = turned(1, 1, 40, 40), upside = turned(1, 1, 170, 40), grip = turned(0, 1, 5, 40),
                pull = turned(1, 0, 5, 40);
    // The hand's own turn from a grip pose: the handle straight up (a quarter turn about its x), and level.
    const float handle = thumbsup::ThumbSideUp(0.70710678f, 0, 0, 0.70710678f), flat = thumbsup::ThumbSideUp(0, 0, 0, 1);
    Report("t3", "a controller that feels no thumb: held and turned thumb up", good == 1.0f && soon == 0.0f && slanted == 1.0f && level == 0.0f && over == 0.0f && upside == 0.0f && grip == 0.0f && pull == 0.0f && std::fabs(handle - 1.0f) < 1e-5f && std::fabs(flat) < 1e-5f,
           "20 degrees %.0f, after 0.12 s %.0f, 34: %.0f, 40: %.0f, level %.0f, down %.0f, the grip alone %.0f, the trigger alone %.0f; the handle up %.2f, level %.2f", good, soon, slanted, over, level, upside, grip, pull, handle, flat);

    h = {};
    Sense full = up;
    full.free = false;
    float shown = 0.0f;
    for (int i = 0; i < 40; ++i)
        shown = std::max(shown, thumbsup::Step(h, full, kPicture));
    for (int i = 0; i < 20; ++i)
        thumbsup::Step(h, up, kPicture);
    float after = 1.0f;
    for (int i = 0; i < 10; ++i)
        after = thumbsup::Step(h, full, kPicture);
    Report("t4", "never on a hand with something in it", shown == 0.0f && after == 0.0f, "held all along %.2f; taken up with it, 0.14 s later %.2f", shown, after);
}

void Pose() {
    float joints[5][4][3], normal[3];
    handpose::Joints(joints);
    handpose::PalmNormal(normal);
    float worstTurn = 0.0f, worstLength = 0.0f, worstStep = 0.0f, mirrored = 0.0f, palm = 0.0f, straight = 180.0f, tipOut = 0.0f, thumbOut = 1.0f;
    bool same = true;
    for (int who = 0; who < thumbsup::kWho; ++who)
        for (int start = 0; start < 3; ++start) {
            handpose::Fingers f;  // relaxed; the controller's own fist; pointing
            for (int i = 0; i < 4; ++i)
                f.curl[i] = start == 0 ? 0.0f : start == 1 || i ? 1.0f : 0.0f;
            f.thumb = start == 1 ? 1.0f : 0.0f;
            float plain[handpose::kBones][12], b[handpose::kBones][12], r[handpose::kRightBones][12], m[handpose::kRightBones][12];
            handpose::Pose(f, 1.0f, plain);
            f.upWho = who;
            handpose::Pose(f, 1.0f, b);
            same = same && !std::memcmp(plain, b, sizeof(b));
            float tipWas[5][3] = {};
            const int bones[5][3] = {{18, 17, 2}, {9, 19, 15}, {7, 21, 22}, {11, 20, 10}, {13, 16, 3}};
            for (int k = 0; k <= 9; ++k) {  // (nine pictures in: thumbsup::Step's own share)
                const float t = static_cast<float>(k) / 9.0f;
                f.up = t * t * (3.0f - 2.0f * t);
                handpose::Pose(f, 1.0f, b);
                handpose::PoseRight(f, 1.0f, r);
                handpose::LeftToRight(b, m);
                for (int i = 0; i < handpose::kRightBones; ++i)
                    for (int j = 0; j < 12; ++j)
                        mirrored = std::max(mirrored, std::fabs(m[i][j] - r[i][j]));
                for (int i = 0; i < 12; ++i)
                    palm = std::max(palm, std::fabs(b[1][i] - plain[1][i]));
                for (int bone = 0; bone < handpose::kBones; ++bone)
                    for (int i = 0; i < 3; ++i)
                        for (int j = 0; j < 3; ++j) {
                            float d = i == j ? -1.0f : 0.0f;
                            for (int q = 0; q < 3; ++q)
                                d += b[bone][i * 4 + q] * b[bone][j * 4 + q];
                            worstTurn = std::max(worstTurn, std::fabs(d));
                        }
                for (int finger = 0; finger < 5; ++finger) {
                    float at[4][3];
                    for (int j = 0; j < 4; ++j)
                        At(b[bones[finger][j ? j - 1 : 0]], joints[finger][j], at[j]);
                    // (each joint moves with the bone before it and is where the bone after it has it too)
                    for (int j = 1; j < 3; ++j) {
                        float next[3];
                        At(b[bones[finger][j]], joints[finger][j], next);
                        worstLength = std::max(worstLength, Apart(next, at[j]));
                    }
                    for (int j = 1; j < 4; ++j)
                        worstLength = std::max(worstLength, std::fabs(Apart(at[j], at[j - 1]) - Apart(joints[finger][j], joints[finger][j - 1])));
                    if (k)
                        worstStep = std::max(worstStep, Apart(at[3], tipWas[finger]));
                    std::memcpy(tipWas[finger], at[3], sizeof(tipWas[finger]));
                    if (k == 9) {
                        const float* n = normal;
                        if (finger == 0) {
                            float a[3], c[3], along[3], la = 0, lc = 0, dot = 0, up = 0, ln = 0;
                            for (int i = 0; i < 3; ++i)
                                a[i] = at[2][i] - at[1][i], c[i] = at[3][i] - at[2][i], along[i] = joints[1][0][i] - joints[4][0][i];
                            for (int i = 0; i < 3; ++i)
                                la += a[i] * a[i], lc += c[i] * c[i], dot += a[i] * c[i], ln += along[i] * along[i], up += c[i] * along[i];
                            straight = std::min(straight, 180.0f - std::acos(std::min(1.0f, dot / std::sqrt(la * lc))) * 57.29578f);
                            thumbOut = std::min(thumbOut, up / std::sqrt(lc * ln));
                        } else {
                            float out = 0.0f;
                            for (int i = 0; i < 3; ++i)
                                out += (at[3][i] - joints[finger][0][i]) * n[i];
                            tipOut = std::max(tipOut, out);
                        }
                    }
                }
            }
        }
    Report("p1", "every bone whole all the way in, the palm where it was", worstTurn < 2e-3f && palm == 0.0f, "at most %.5f off a turn; the palm moved %.5f", worstTurn, palm);
    Report("p2", "every finger its own length, hung together at its joints", worstLength < 0.007f, "at most %.1f mm (the game's knuckles aren't quite where the mod has them)", worstLength * 1000.0f);
    Report("p3", "no finger leaps on the way", worstStep < 0.04f, "a tip at most %.1f cm in a picture", worstStep * 100.0f);
    Report("p4", "the thumb near straight along the hand's side, away from the fist; the four tips at the palm", straight > 140.0f && thumbOut > 0.8f && tipOut < 0.06f, "bent %.0f degrees at its last joint at the most, %.2f along the knuckles' line; a tip %.1f cm out of the palm at the most",
           180.0f - straight, thumbOut, tipOut * 100.0f);
    Report("p5", "the left hand is the right's mirror image", mirrored == 0.0f, "%.6f", mirrored);
    Report("p6", "not shown: the hand as it was, bit for bit", same, "%d", same);
}
}  // namespace

int main() {
    Rule();
    Pose();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
