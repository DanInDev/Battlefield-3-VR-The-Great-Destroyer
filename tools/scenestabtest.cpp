// The adrenaline shot goes home (src/scenestab.h, header only, as scenestabrun.h runs it with weapon.txt "scenestab 1", the default), without the game. Each check prints
// PASS, FAIL or SKIP; the exit code is the number failed.
//   s1  the game's own clip of the hand, 72 pictures a second: moved from the stab on, the whole gap within a fifth of a second of the start, held through the press, let go as
//       it lifts; one meeting, as the end's on him; no step over 1.2 cm a picture
//   s2  never without the injector, without the palm, or with it pointing aside; all let go when it's gone
//   s3  the gap's values between the two measured pictures; the bones that go with it: arms and chest, no leg; a palette moved by the shift alone
//   w1  the wiring (SKIP without src beside)

#include <windows.h>

#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/scenestab.h"
#include "scenestab_clip.inc"

namespace {

int g_checks = 0, g_failed = 0, g_skipped = 0;
std::string F(const char* f, ...) {
    char text[4096];
    va_list a;
    va_start(a, f);
    std::vsnprintf(text, sizeof(text), f, a);
    va_end(a);
    return text;
}
void Check(const char* id, bool ok, const std::string& what) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%-4s %s  %s\n", id, ok ? "PASS" : "FAIL", what.c_str());
}
constexpr int kFirst = 270;  // the clip's picture the table begins with

scenestab::Picture At(float seconds) {
    const float at = seconds * 30.0f;
    const int i = std::min(static_cast<int>(at), static_cast<int>(std::size(kStab)) - 2);
    const float t = at - static_cast<float>(i);
    float v[4];
    for (int k = 0; k < 4; ++k)
        v[k] = (kStab[i][k] * (1.0f - t) + kStab[i + 1][k] * t) / 1000.0f;
    scenestab::Picture p;
    p.dt = 1.0f / 72.0f, p.injector = p.palm = true;
    p.axis[1] = -v[3], p.axis[0] = std::sqrt(std::max(0.0f, 1.0f - v[3] * v[3]));
    for (int k = 0; k < 3; ++k)
        p.at[k] = v[k];
    return p;
}
float Length(const float* v) { return std::sqrt(v[0] * v[0] + v[1] * v[1] + v[2] * v[2]); }

void Clip() {
    scenestab::State s;
    float from = 0, whole = 0, to = 0, gone = 0, step = 0, last = 0, least = 9, met = 0;
    int meets = 0, presses = 0;
    const int n = static_cast<int>((std::size(kStab) - 1) * 72 / 30);
    for (int k = 0; k < n; ++k) {
        const float now = static_cast<float>(k) / 72.0f, frame = kFirst + now * 30.0f;
        const bool was = s.on;
        if (scenestab::Step(s, At(now)))
            ++meets, met = frame;
        if (s.on && !was)
            ++presses, from = frame;
        if (was && !s.on)
            to = frame;
        const float by = Length(s.shift);
        if (!whole && s.share == 1.0f)
            whole = frame;
        if (whole && !to)
            least = std::min(least, by);
        if (to && !gone && by == 0.0f)
            gone = frame;
        step = std::max(step, std::fabs(by - last)), last = by;
    }
    Check("s1", presses == 1 && meets == 1 && from > 330 && from < 333 && whole < 339 && to > 417 && to < 420 && gone < to + 7 && met > 336 && met < 338 && least > 0.071f && step < 0.012f,
          F("the clip's pictures: from %.1f, whole by %.1f, his chest met at %.1f, the hand lifts at %.1f, let go by %.1f; never under %.1f cm between, %.1f cm a picture at the most; %d press, %d "
            "meeting", from, whole, met, to, gone, least * 100, step * 100, presses, meets));
}
void Never() {
    int moved = 0;
    for (int which = 0; which < 3; ++which) {
        scenestab::State s;
        for (int k = 0; k < 400; ++k) {
            scenestab::Picture p = At(static_cast<float>(k) / 72.0f);
            if (which == 0)
                p.injector = false;
            if (which == 1)
                p.palm = false;
            if (which == 2)
                p.axis[0] = 0.8f, p.axis[1] = -0.6f;
            moved += scenestab::Step(s, p) || Length(s.shift) != 0.0f;
        }
    }
    scenestab::State s;
    for (int k = 0; k < 190; ++k)
        scenestab::Step(s, At(static_cast<float>(k) / 72.0f));
    const float held = Length(s.shift);
    scenestab::Step(s, scenestab::Picture{});
    Check("s2", !moved && held > 0.07f && Length(s.shift) == 0.0f, F("moved in %d pictures without the injector, the palm or its way down; %.1f cm in the press, %.1f with it gone", moved, held * 100, Length(s.shift) * 100));
}
void Parts() {
    const bool gaps = scenestab::GapAt(0) == scenestab::kGap[0] && scenestab::GapAt(9) == scenestab::kGap[13] && std::fabs(scenestab::GapAt(0.233f) - 0.0836f) < 1e-3f;
    bool bones = scenestab::Goes(6) && scenestab::Goes(45);
    for (int b = 46; b < 151; ++b)
        bones = bones && scenestab::Goes(b);
    for (int b = 14; b <= 36; ++b)
        bones = bones && !scenestab::Goes(b);
    float palette[36] = {};
    const uint8_t list[3] = {50, 30, 122};
    scenestab::State s;
    s.shift[0] = 1, s.shift[1] = 2, s.shift[2] = 3;
    scenestab::Move(s, list, 3, palette);
    int wrong = 0;
    for (int i = 0; i < 36; ++i)
        wrong += palette[i] != ((i % 4 == 3 && i / 12 != 1) ? static_cast<float>(i % 12 / 4 + 1) : 0.0f);
    Check("s3", gaps && bones && !wrong, F("the gap's ends and between %d, arms and chest and no leg %d, %d of a palette's numbers wrong", gaps, bones, wrong));
}
void Wiring() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string self(path);
    self.resize(self.find_last_of("\\/") + 1);
    const auto read = [&](const char* name) {
        std::ifstream f(self + "..\\src\\" + name, std::ios::binary);
        return std::string(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
    };
    const std::string skin = read("skin.cpp");
    if (skin.empty()) {
        ++g_skipped;
        std::printf("w1   SKIP  no src here\n");
        return;
    }
    const size_t none = std::string::npos, step = skin.find("    scenestabrun::Step();"), after = skin.find("    hangarmsrun::Step(arms);");
    const size_t note = skin.find("    NoteStab(key, dimaDraw);"), draw = skin.find("        if (StabDraw(which, ctx, key, dimaDraw)) {");
    const bool word = skin.find("    scenestabrun::ReadWord(text);") != none && skin.find("        scenestabrun::ReadWord(nullptr);") != none;
    const std::string run = read("scenestabrun.h"), draws = read("effects.cpp");
    // (With the word off nothing is noted, so no upload is kept whole for it; on, his own, and the injector's as it's pressed.)
    const bool off = run.find("if (g_seen || !g_on.load(std::memory_order_relaxed) || !hangarms::Rigid(palette))") != none &&
                     skin.find("(scenestabrun::About() && (MayBeOwn(data) || scenestabrun::Pressing())) ||") != none;
    const bool instanced = draws.find("    if (skin::SceneThingInstanced(0, c, count, start, instances, first,") != none && draws.find("    if (skin::SceneThingInstanced(1, c, count, start, instances, first,") != none;
    Check("w1", off && instanced && step != none && after != none && step < after && note != none && draw != none && word,
          F("its step before the picture's camera is forgotten %d, the draws noted %d and moved %d, both readers %d, off costs nothing %d, by DrawIndexedInstanced too %d", step < after, note != none, draw != none, word, off, instanced));
}

}  // namespace

int main() {
    Clip();
    Never();
    Parts();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_checks, g_failed, g_skipped);
    return g_failed;
}
