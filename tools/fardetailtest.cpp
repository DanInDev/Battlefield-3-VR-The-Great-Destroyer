// The far rocks' finer shape (src/fardetail.h) without the game:
//   f1  the word's numbers (whichever way kOnByDefault stands)
//   f2  the angle models are picked by: a model looks that many times bigger to the game's own measure, at every angle
//   f3  the guard: three slow seconds a step, five to settle, none left after four; a fast second starts the count again; back with a new life;
//       a load's slow seconds never judged (the owner's own, 2026-12-18); a runtime that halves its rate for a slow game never halves the floor
//   f4  the ground's number in a view: written while on, the game's 1 again after, another number left alone, nothing touched while off
//   f5  both builds' images (SKIP without them): the code that divides the ground's ratio by the view's +0x10C0, and the 1 every view is made with
//   f6  its places in views.cpp and xr_runtime.cpp
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>
#include <vector>

#include "../src/fardetail.h"

namespace {
int g_checks = 0, g_failed = 0, g_skipped = 0;
void Check(const char* row, bool ok, const char* what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s %s\n", ok ? "ok  " : "FAIL", row, what);
}
std::string File(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::stringstream s;
    s << f.rdbuf();
    return s.str();
}
float At(const std::vector<uint8_t>& view) {
    float v = 0.0f;
    std::memcpy(&v, view.data() + fardetail::kTerrainScale, sizeof(v));
    return v;
}
void Put(std::vector<uint8_t>& view, float v) { std::memcpy(view.data() + fardetail::kTerrainScale, &v, sizeof(v)); }
}  // namespace

int main() {
    using namespace fardetail;
    Check("f1", Now() == (kOnByDefault ? kOn : 1.0f) && ScaleOf(0) == 1.0f && ScaleOf(-2) == 1.0f && ScaleOf(NAN) == 1.0f && ScaleOf(0.5f) == 1.0f && ScaleOf(1) == kOn &&
                    ScaleOf(1.25f) == 1.25f && ScaleOf(2) == 2.0f && ScaleOf(9) == kMost,
          "fardetail 0 off, 1 the usual 1.5, 1.25 to 2.3 that");
    SetWord(0);
    bool ok = Angle(1.7f, 1.0f) == 1.7f;
    for (float degrees = 40.0f; degrees <= 125.0f; degrees += 5.0f)
        for (float n : {1.25f, 1.5f, 2.3f}) {
            const float a = degrees * 0.01745329f, b = Angle(a, n);
            ok = ok && std::fabs(std::tan(a / 2) / std::tan(b / 2) - n) < 1e-3f;
        }
    const float flat = 55.0f * 0.01745329f, eyes = 100.0f * 0.01745329f;
    Check("f2", ok && std::fabs(Angle(eyes, std::tan(eyes / 2) / std::tan(flat / 2)) - flat) < 1e-4f && std::fabs(std::tan(eyes / 2) / std::tan(flat / 2) - kMost) < 0.02f,
          "a model N times bigger to the game's measure; the most is the flat game's own 55 degrees from the eyes' 100");
    Guard g;
    Said s[40];
    for (int i = 0; i < 40; ++i)
        s[i] = Step(g, 1.5f, 50, 1000.0, true);
    int steps = 0;
    for (Said said : s)
        steps += said == Said::kStepped;
    Check("f3", s[2] == Said::kStepped && s[3] == Said::kNothing && s[7] == Said::kStepped && steps == 4 && g.now == 1.0f, "slow for good: a step at 3 s, the next 5 s on, none left after 4");
    bool back = Step(g, 1.5f, 50, 1000.0, true, 72.0, 1) == Said::kNothing;  // (a new life soon after the last step gives nothing back)
    for (int i = 0; i < 70; ++i)
        Step(g, 1.5f, 72, 1000.0, true, 72.0, 1);
    Step(g, 1.5f, 0, 3000.0, false, 72.0, 1);  // (a stall or the headset off: no new life)
    back = back && g.now == 1.0f && Step(g, 1.5f, 0, 3000.0, false, 72.0, 2) == Said::kBack && g.now == 1.5f;
    Check("f3", back, "steady again: never up by itself in play nor after a stall, back with a new life a minute on");
    // The owner's three loads of 2026-12-18 (bf3vr_1218_owner_last.log): the seconds round each, a new soldier in the one it ends in.
    const int loads[3][3] = {{49, 30, 55}, {56, 30, 47}, {46, 30, 61}};
    const auto play = [&](Guard& p, bool asBefore) {
        int said = 0;
        for (int l = 0; l < 3; ++l) {
            const unsigned life = asBefore ? 0u : static_cast<unsigned>(l);
            for (int i = 0; i < 200; ++i)
                said += Step(p, 1.5f, 72, 1000.0, true, 72.0, life) != Said::kNothing;
            for (int i = 0; i < 2; ++i)  // (no soldier by their end)
                said += Step(p, 1.5f, loads[l][i], 1000.0, asBefore, 72.0, life) != Said::kNothing;
            said += Step(p, 1.5f, loads[l][2], 1000.0, true, 72.0, asBefore ? 0u : life + 1) != Said::kNothing;
        }
        for (int i = 0; i < 15; ++i)  // (a mission's load at 30)
            said += Step(p, 1.5f, 30, 1000.0, asBefore, 72.0, 9) != Said::kNothing;
        return said;
    };
    Guard counted, load;
    const int before = play(counted, true), now = play(load, false);
    Check("f3", before >= 3 && now == 0 && load.now == 1.5f, "three checkpoints' loads and a mission's: nothing; counted as play they'd have stepped it down");
    Guard half;
    for (int i = 0; i < 20; ++i)
        Step(half, 2.3f, 72, 1000.0, true, 72.0);
    int halfSteps = 0;
    for (int i = 0; i < 30; ++i)
        halfSteps += Step(half, 2.3f, 36, 1000.0, true, 36.0) == Said::kStepped;
    Check("f3", halfSteps == 4 && half.now == 1.0f, "a runtime saying 36 Hz once the game falls to 36 on a 72 Hz headset: down all the same");
    Guard h;
    bool none = true;
    for (int i = 0; i < 60; ++i)
        none = none && Step(h, 1.5f, i % 3 == 2 ? 72 : 55, 1000.0, true) == Said::kNothing;
    Check("f3", none && h.now == 1.5f && Step(h, 2.0f, 72, 1000.0, true) == Said::kNothing && h.now == 2.0f, "two slow seconds at a time: nothing; another number asked for: that at once");
    Guard sixty;
    none = true;
    for (int i = 0; i < 60; ++i)
        none = none && Step(sixty, 1.5f, 59 + i % 2, 1000.0, true, 60.0) == Said::kNothing;
    for (int i = 0; i < 3; ++i)
        Step(sixty, 1.5f, 50, 1000.0, true, 60.0);
    Check("f3", none && sixty.now < 1.5f, "a 60 Hz headset at its own 60: nothing; at 50: a step");
    std::vector<uint8_t> view(0x1100, 0);
    Put(view, 1.0f);
    std::vector<uint8_t> as = view;
    PutTerrain(view.data());
    ok = view == as && SetWord(1) && !SetWord(1);
    PutTerrain(view.data());
    ok = ok && At(view) == 1.5f;
    std::memset(view.data(), 0, view.size());  // (not what was read: a zero there)
    PutTerrain(view.data());
    ok = ok && At(view) == 0.0f;
    Put(view, 1.5f);
    ok = ok && SetWord(0);
    PutTerrain(view.data());
    Check("f4", ok && At(view) == 1.0f && Now() == 1.0f, "the ground's number: 1.5 while on, 1 again after, another number left alone, nothing while off");
    const struct { const char* path; uint32_t divide, made; } builds[] = {{"build\\bf3_mem.exe", 0x009CE273, 0x01011DBC}, {"build\\bf3_mem_20261210_update.exe", 0x01274543, 0}};
    for (const auto& b : builds) {
        std::ifstream f(b.path, std::ios::binary);
        if (!f) {
            ++g_skipped;
            std::printf("SKIP f5 %s isn't here\n", b.path);
            continue;
        }
        uint8_t code[34] = {}, made[16] = {};
        f.seekg(b.divide - 0x400000);
        f.read(reinterpret_cast<char*>(code), sizeof(code));
        constexpr uint8_t kDivide[] = {0xF3, 0x0F, 0x10, 0x88, 0xC0, 0x10, 0x00, 0x00, 0x0F, 0x5A, 0xC0, 0x0F, 0x5A, 0xC9, 0xF2, 0x0F, 0x5E, 0xC1};
        bool good = std::memcmp(code, kDivide, sizeof(kDivide)) == 0;
        if (b.made) {
            f.seekg(b.made - 0x400000);
            f.read(reinterpret_cast<char*>(made), sizeof(made));
            constexpr uint8_t kStore[] = {0xF3, 0x0F, 0x11, 0x86, 0xC0, 0x10, 0x00, 0x00};
            uint32_t at = 0;
            std::memcpy(&at, made + 4, sizeof(at));
            float one = 0.0f;
            f.seekg(at - 0x400000);
            f.read(reinterpret_cast<char*>(&one), sizeof(one));
            good = good && std::memcmp(made + 8, kStore, sizeof(kStore)) == 0 && one == 1.0f;
        }
        Check("f5", good, b.made ? "the game's code: the ground's ratio divided by the view's +0x10C0, made 1 in every view (bf3.exe 1.6.0.0)"
                                 : "the game's code: the ground's ratio divided by the view's +0x10C0 (the 2026-12-10 update)");
    }
    const std::string views = File("src\\views.cpp"), xr = File("src\\xr_runtime.cpp");
    if (views.empty()) {
        ++g_skipped;
        std::printf("SKIP f6 the sources aren't here (run it from the project's folder)\n");
    } else {
        Check("f6", views.find("fardetail::Angle(") != std::string::npos && views.find("fardetail::PutTerrain(eye[e]);") != std::string::npos &&
                        xr.find("fardetail::NotePace(") != std::string::npos,
              "in the eyes' views and the second's pace");
    }
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed ? 1 : 0;
}
