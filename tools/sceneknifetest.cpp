// sceneknifetest: the knife that waits for its cue at Fear No Evil's end (src/sceneknife.h), without the game.
//   sceneknifetest [<the checkout's folder>]

#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>

#include "../src/sceneknife.h"

using namespace sceneknife;

static int g_checks = 0, g_failed = 0;
static void Report(const char* name, const char* what, bool ok, const char* format, ...) {
    char text[400];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checks, g_failed += !ok;
    printf("%-4s %s  %s | %s\n", name, ok ? "PASS" : "FAIL", what, text);
}
// The knife's bone turned by a about the world's up, its middle at at.
static void Rows(float a, const float* at, float* m) {
    const float c = std::cos(a), s = std::sin(a);
    const float r[9] = {c, 0, s, 0, 1, 0, -s, 0, c};  // (then tipped over, so that the turn turns the blade too)
    const float t[9] = {r[1], r[0], r[2], r[4], r[3], r[5], r[7], r[6], r[8]};
    for (int i = 0; i < 3; ++i) {
        for (int k = 0; k < 3; ++k)
            m[i * 4 + k] = t[i * 3 + k];
        m[i * 4 + 3] = at[i] - (t[i * 3] * kMiddle[0] + t[i * 3 + 1] * kMiddle[1] + t[i * 3 + 2] * kMiddle[2]);
    }
}

int main(int argc, char** argv) {
    const std::string root = argc > 1 ? argv[1] : ".";
    float m[12];
    const float hip[3] = {0.62f, 1.21f, -0.48f};

    // a: which draws are its own.
    Report("a1", "its two draws are its own, the player's knives aren't", Is(4380, 0, 17520, 82576) && Is(4380, 4380, 17520, 82576) && !Is(4380, 0, 24600, 111344) && !Is(4380, 4380, 17520, 59072) &&
           !Is(6000, 6300, 24600, 111344) && !Is(4380, 0, 0, 0), "%d %d", MayBe(4380, 0), MayBe(4380, 4381));

    // b: its first picture has it elsewhere (the game's own: 11 cm off), then it waits, trembling by 2 mm and with the space's origin going on by a metre; at 7 s the game halts for 1.1 s and has it 29 cm off for
    // twelve pictures, then back (the game's own, 2026-12-23 15:30:47); at kTaken the hand is at it and holds it where it hangs; at 81.5 s it moves it at 0.4 m/s.
    constexpr double kPicture = 1.0 / 72.0;
    State s;
    int shown = 0;
    bool before = Waits(s);
    double time = 0.0;
    int i = 0;
    for (; time < kTaken - 2 * kPicture; ++i) {
        float at[3] = {hip[0] + 0.002f * std::sin(i * 0.1f), hip[1] + (i > 2000 ? 1.0f : 0.0f) - (i < 1 ? 0.111f : 0.0f), hip[2] - (i > 3000 ? 2.0f : 0.0f)};
        const double seconds = i == 0 ? 6.5 : i == 504 ? 1.094 : kPicture;  // (the call before the scene's first picture lay seconds back: no time of the scene's)
        if (i >= 504 && i < 516)
            at[0] += 0.289f;
        Rows(0.4f + 0.01f * std::sin(i * 0.05f), at, m);
        const bool sight = i % 500 <= 450;
        Step(s, sight, sight && i % 90 > 20 ? m : nullptr, true, seconds);
        time += i ? seconds : 0.0;
        shown += !Waits(s);
    }
    Report("b1", "left out from the first picture till his hand is at it, a halt of a second in it", before && !shown && s.known, "drawn in %d of %d pictures, %.1f cm off its place at the most", shown, i, s.most * 100);
    int gone = 0, told = 0, late = -1;
    for (int k = 0; k < 40 * 72; ++k) {
        const float away = std::fmax(0.0f, (static_cast<float>(k) - 21.2f * 72.0f) / 72.0f);
        const float at[3] = {hip[0] + std::fmin(0.4f * away, 0.5f), hip[1] + 1.0f, hip[2] - 2.0f};
        Rows(0.4f, at, m);
        told += Step(s, k % 300 <= 200, m, k % 1000 != 50, kPicture);
        if (Waits(s))
            ++gone;
        else if (late < 0)
            late = k;
    }
    Report("b2", "drawn from there on, though the hand holds it still for another 21 s: at once, said once, never left out again", late >= 0 && late <= 3 && gone == late && told == 1, "after %d pictures, left out in %d, said %d times",
           late, gone, told);
    for (int k = 0; k < kOver; ++k)
        Step(s, false, nullptr, false, kPicture);
    Report("b4", "the scene over: begun afresh", !s.known && Waits(s) && !s.begun, "%d", s.without);
    // b6: another shot of the game's right before it, a load between them (1.2 s, ten pictures): the time is the new scene's own.
    State l;
    Rows(0.4f, hip, m);
    for (int k = 0; k < 7 * 72; ++k)
        Step(l, false, nullptr, true, kPicture);
    for (int k = 0; k < 10; ++k)
        Step(l, false, nullptr, false, 0.12);
    Step(l, true, m, true, 0.12);
    const double fresh = l.time;
    for (int k = 0; k < 20 * 72; ++k)
        Step(l, true, m, true, 0.0);  // (the pause menu up: no time of the scene's)
    Report("b6", "its time from its own first picture, not from the shot's before it; none while the game is paused", fresh < 0.01 && l.time == fresh && Waits(l), "%.2f s, after a pause %.2f", fresh, l.time);
    // b7: its beginning not seen, so its time is 45 s behind: by the knife's own way, half a second after the hand moves it.
    State w;
    int moved = -1;
    for (int k = 0; k < 40 * 72 && moved < 0; ++k) {
        const float away = std::fmax(0.0f, (static_cast<float>(k) - 36.5f * 72.0f) / 72.0f);
        const float at[3] = {hip[0] + std::fmin(0.4f * away, 0.5f), hip[1], hip[2]};
        Rows(0.4f, at, m);
        if (Step(w, true, m, true, kPicture))
            moved = k - static_cast<int>(36.5 * 72.0);
    }
    Report("b7", "a scene whose beginning wasn't seen: drawn within 0.6 s of the hand's moving it", moved > 0 && moved < 44, "after %d pictures", moved);

    // b5: one that never rests from the first picture on (a scene come into late, the man's hand has it): seen within three seconds.
    State h;
    int seen = 0;
    for (; seen < 720 && Waits(h); ++seen) {
        const float at[3] = {hip[0] + 0.25f * std::sin(seen * 0.05f), hip[1] + 0.1f * std::cos(seen * 0.07f), hip[2]};
        Rows(0.3f * std::sin(seen * 0.04f), at, m);
        Step(h, true, m, true, kPicture);
    }
    Report("b5", "in a hand from the first picture on: seen within three seconds, for good", seen <= 3 * 72 && !Waits(h), "after %d pictures", seen);

    // c: turned alone; a place that's no number.
    State t;
    Rows(0.0f, hip, m);
    for (int k = 0; k < 40; ++k)
        Step(t, true, m, true, kPicture);
    Rows(0.2f, hip, m);
    for (int k = 0; k < 12; ++k)
        Step(t, true, m, true, kPicture);
    const bool one = Waits(t);
    for (int k = 0; k < kSure; ++k)
        Step(t, true, m, true, kPicture);
    Report("c1", "turned in the hand 11 degrees where it is: drawn, not for a few pictures alone", one && !Waits(t), "%d %d", one, Waits(t));
    State n;
    m[3] = NAN;
    Step(n, true, m, true, kPicture);
    Report("c2", "a place that's no number is none", !n.known, "%d", n.known);
    State u;
    int pictures = 0;
    for (; pictures < 300 && Waits(u); ++pictures)
        Step(u, true, nullptr, true, kPicture);
    Report("c3", "drawn with its place never to be read: seen after half a second, and for good", pictures == kUnread, "after %d pictures", pictures);

    // w: hooked in.
    const auto source = [&](const char* name) {
        std::ifstream in(root + "\\" + name, std::ios::binary);
        std::string text((std::istreambuf_iterator<char>(in)), {});
        std::string out;
        for (char c : text)
            if (c != '\r')
                out += c;
        return out;
    };
    const std::string skin = source("src\\skin.cpp");
    if (skin.empty())
        printf("w1   SKIP  no source here\n");
    else {
        const size_t by = skin.find("        if (hangarmsrun::Scene() && KnifeWaits(ctx, count, start))\n            return;"), notes = skin.find("        if (hangarmsrun::Scene())\n            NoteSceneArms(ctx, key, dimaDraw);");
        const bool instanced = skin.find("    if (hangarmsrun::Scene() && KnifeWaits(ctx, count, start))\n        return true;") != std::string::npos;
        const bool step = skin.find("    scenekniferun::Step(hangarmsrun::Scene());") != std::string::npos;
        const bool words = skin.find("scenekniferun::ReadWord(nullptr);") != std::string::npos && skin.find("scenekniferun::ReadWord(text);") != std::string::npos;
        Report("w1", "hooked in: both kinds of draws, before the player's own knife is looked for, the step, the word", by != std::string::npos && by < notes && instanced && step && words, "%d %d %d %d",
               by != std::string::npos && by < notes, instanced, step, words);
    }
    printf("sceneknifetest: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed ? 1 : 0;
}
