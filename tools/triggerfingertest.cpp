// The trigger finger off the trigger during a reload by hand (src/triggerfinger.h, handpose::RightIndexBends; #72), without the game. Each check says
// what a player would see if it failed.
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../src/handpose.h"
#include "../src/triggerfinger.h"

namespace {
int g_failed = 0, g_run = 0;
void Check(bool ok, const char* what) {
    ++g_run;
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += !ok;
}
constexpr float kDt = 1.0f / 72.0f;
constexpr int kEntries = 60;

void Blank(float (*p)[12]) {
    for (int k = 0; k < kEntries; ++k) {
        std::memset(p[k], 0, sizeof(p[k]));
        p[k][0] = p[k][5] = p[k][10] = 1.0f;
    }
}
// The whole hand turned and moved, as a gun held some way has it.
void Carry(float (*p)[12], float yaw, float pitch) {
    const float cy = std::cos(yaw), sy = std::sin(yaw), cx = std::cos(pitch), sx = std::sin(pitch);
    const float m[12] = {cy, sy * sx, sy * cx, 0.4f, 0, cx, -sx, -1.1f, -sy, cy * sx, cy * cx, 0.7f};
    for (int k = 0; k < kEntries; ++k) {
        float r[12];
        for (int i = 0; i < 3; ++i)
            for (int j = 0; j < 4; ++j)
                r[i * 4 + j] = m[i * 4] * p[k][j] + m[i * 4 + 1] * p[k][4 + j] + m[i * 4 + 2] * p[k][8 + j] + (j == 3 ? m[i * 4 + 3] : 0.0f);
        std::memcpy(p[k], r, sizeof(r));
    }
}
bool Near(const float a[3], const float b[3], float by) {
    return std::fabs(a[0] - b[0]) < by && std::fabs(a[1] - b[1]) < by && std::fabs(a[2] - b[2]) < by;
}
}  // namespace

int main() {
    using namespace triggerfinger;
    // ---- When ----
    Check(Off(true, true, {.magazine = true}, false, 0.0f), "1 a magazine in the other hand: the finger is off the trigger");
    Check(Off(true, true, {.magazine = false}, true, 0.0f), "2 no magazine in the gun: off");
    Check(!Off(true, true, {.magazine = false}, false, 0.0f), "3 no reload: on the trigger");
    Check(Off(true, true, {.handle = true}, false, 0.0f), "3b the other hand on the charging handle, the magazine in: off");
    Check(Off(true, true, {.round = true}, false, 0.0f), "3c a shell in the other hand: off");
    Check(!Off(true, true, {.magazine = true}, true, 0.3f), "4 the trigger pulled during a reload: the finger is on it");
    Check(!Off(false, true, {.magazine = true}, true, 0.0f), "5 the campaign: never");
    Check(!Off(true, false, {.magazine = true}, true, 0.0f), "6 no gun in the hand: never");
    // ---- How fast ----
    float share = 0.0f;
    int frames = 0;
    bool smooth = true;
    for (; share < 1.0f && frames < 200; ++frames) {
        const float was = share;
        share = Step(share, true, kDt);
        smooth = smooth && share >= was && share - was < 0.35f;
    }
    Check(share == 1.0f && smooth && frames * kDt < 0.35f, "7 off the trigger smoothly, all the way, within a third of a second");
    share = 1.0f;
    for (int i = 0; i < 4; ++i)
        share = Step(share, false, kDt);
    Check(share < 0.05f, "8 back on the trigger within 60 ms");
    Check(Step(NAN, true, kDt) >= 0.0f && Step(0.5f, true, 0.0f) == 0.5f && Step(0.5f, true, NAN) == 0.5f, "9 a broken frame time or share moves nothing");
    {
        float waited = kLinger;
        const bool never = !Lingers(false, 0.0f, kDt, waited);
        bool held = Lingers(true, 0.0f, kDt, waited);
        for (float t = 0.0f; t < 0.3f; t += kDt)
            held = held && Lingers(false, 0.0f, kDt, waited);
        Check(never && held, "16 from the magazine to the handle (0.3 s) the finger stays off");
        for (float t = 0.0f; t < 0.2f; t += kDt)
            Lingers(false, 0.0f, kDt, waited);
        Check(!Lingers(false, 0.0f, kDt, waited), "17 ... and goes back once the reload is over");
        Lingers(true, 0.0f, kDt, waited);
        Check(!Lingers(false, 0.5f, kDt, waited) && !Lingers(false, 0.0f, kDt, waited), "18 a pull ends the wait at once, and it stays ended");
    }
    // ---- The hand as drawn ----
    const float grips[3][3] = {{35.0f, 40.0f, 20.0f}, {10.0f, 55.0f, 30.0f}, {50.0f, 15.0f, 5.0f}};
    bool measured = true, straight = true, others = true, mapped = true;
    for (int g = 0; g < 3; ++g) {
        float p[kEntries][12], bends[3], open[3], after[3];
        Blank(p);
        Carry(p, 0.5f + g, -0.3f);
        handpose::BendRightJoints(p, 1, grips[g]);
        measured = measured && handpose::RightIndexBends(p, bends) && Near(bends, grips[g], 0.2f);
        float was[kEntries][12];
        std::memcpy(was, p, sizeof(p));
        Open(bends, 1.0f, open);
        handpose::BendRightJoints(p, 1, open);
        straight = straight && handpose::RightIndexBends(p, after) && Near(after, kAlong, 0.3f);
        for (int k = 0; k < kEntries; ++k) {
            const int b = k - handpose::kRightFirst;
            const bool index = b >= 0 && b < handpose::kRightBones && handpose::kRightFinger[b] == 1 && handpose::kRightDepth[b] >= 1;
            others = others && (index || !std::memcmp(p[k], was[k], sizeof(p[k])));
        }
        // The gloves' depth pass, its own numbers: the same finger the same way.
        float d[64][12];
        const size_t n = std::size(handpose::kGloveDepthRight);
        for (size_t k = 0; k < n; ++k)
            std::memcpy(d[k], was[handpose::kGloveDepthRight[k] < 0 ? 0 : handpose::kGloveDepthRight[k]], sizeof(d[k]));
        handpose::BendRightJoints(d, 1, open, handpose::kGloveDepthRight, n);
        for (size_t k = 0; k < n; ++k)
            for (int i = 0; i < 12 && handpose::kGloveDepthRight[k] >= 0; ++i)
                mapped = mapped && std::fabs(d[k][i] - p[handpose::kGloveDepthRight[k]][i]) < 1e-4f;
    }
    Check(measured, "10 three grips, the hand held three ways: each joint's bend read back within 0.2 degrees");
    Check(straight, "11 opened, the finger lies straight on every one of them");
    Check(others, "12 the other fingers and the hand don't move");
    Check(mapped, "13 the depth pass's finger goes with it (or it would be drawn twice)");
    {
        const float bends[3] = {-20.0f, -10.0f, NAN};
        float open[3];
        Open(bends, 1.0f, open);
        Check(open[0] == 0.0f && open[1] == 0.0f && open[2] == 0.0f, "14 a finger already straight, or not measured, is left as it is");
        const float grip[3] = {10.0f, 60.0f, 40.0f};
        Open(grip, 0.5f, open);
        Check(std::fabs(open[0] + 25.0f) < 1e-3f && open[1] == 0.0f && open[2] == 0.0f, "19 on its way out the knuckle lifts it off the trigger before it straightens");
        const float body[2][12] = {};
        const int8_t none[2] = {-1, 26};
        float out[3];
        Check(!handpose::RightIndexBends(body, out, none, 2), "15 a pass without the whole finger measures nothing");
    }
    std::printf("%d of %d failed\n", g_failed, g_run);
    return g_failed;
}
