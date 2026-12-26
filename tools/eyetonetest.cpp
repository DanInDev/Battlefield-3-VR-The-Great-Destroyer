// Both eyes' exposure and film grain made alike, without the game (src/eyetone.h, src/eyetonerun.cpp as the post pin runs it):
//   w1  the words: each alone and with 0 and 1, "eyefx" for all, one with a line of its own by it whichever comes first, the last of its kind, a line taken
//       away the built-in, comments and longer words not taken, a number never read from the next line
//   e1  equal eyes: every byte as it was, for exposures from 0.001 to 1000
//   e2  eyes steady apart (the logs' pairs): from the second frame both drawn with the same bits, between the two, as far from the one as from the other
//   e3  eyes adapting on their own (a lamp in one eye alone): both the same every frame after the first, no step above the eyes' own
//   e4  a cut: the first frame of the new place by its left eye alone; a frame of one eye alone, two lefts running, a right first
//   e5  numbers that aren't good ones (0, below 0, not a number, infinite): left as they are, the others made alike all the same
//   e6  eyes further apart than a quarter each way makes good (the CLU's 1.47 against 5.0): each moved by a quarter, towards the other, and no step as the
//       distance grows through that place
//   g1  the grain: the right eye's all four numbers the left's (the mirroring with the place), the left's never changed
//   r1  src/eyetonerun.cpp: off, no byte changed; each word its own bytes and none else; a copy too short, a third picture: left alone; the raw numbers never
//       taken from what was written
//   r2  its lines: one when the words change, none when they don't, one for the first eyes apart, one each 30 s at most
//   c1  the wiring, read from src\ (from the project's folder; SKIP without it): the pin at any width too, and what it
//       notes of an eye's exposure (the thermal sight's glass reckons with it) being what the eye is drawn with
//   s1  the game's own tone maps (a folder's ps\*.dxbc: SKIP without it): colorScale and the grain's numbers at the bytes written, the twelve that read the
//       grain, and no other shader with a colorScale among them
//   t   the time
// Usage: eyetonetest [<folder with ps\>]   (build by default; the exit code is the number of failed checks)

#include <windows.h>
#include <d3d11shader.h>
#include <d3dcompiler.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "../src/eyetone.h"
#include "../src/eyetonerun.h"

// ---- The game's side of src/eyetonerun.cpp, stubbed ----
namespace stub {
std::vector<std::string> lines;
}
namespace logx {
void Open(HMODULE) {}
void Write(const char* fmt, ...) {
    char text[1024];
    va_list args;
    va_start(args, fmt);
    vsnprintf(text, sizeof(text), fmt, args);
    va_end(args);
    stub::lines.push_back(text);
}
}  // namespace logx
struct ID3D11PixelShader;
namespace shaders {
uint64_t ChecksumOf(ID3D11PixelShader*) { return 0x4a68a7d8c656f62full; }
}  // namespace shaders

namespace {

int g_failed = 0, g_passed = 0, g_skipped = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    printf("%-3s %s  %s: %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    (pass ? g_passed : g_failed)++;
}
void Skip(const char* id, const char* what) {
    printf("%-3s SKIP  %s\n", id, what);
    ++g_skipped;
}

using eyetone::Tone;
using eyetone::Words;

Words On(bool exposure, bool grain) {
    Words w;
    w.exposure = exposure, w.grain = grain;
    return w;
}
Tone Of(float scale, float g0 = 4.6875f, float g1 = 4.6875f, float g2 = 0.0f, float g3 = 0.0f) {
    Tone t;
    for (float& s : t.scale)
        s = scale;
    t.grain[0] = g0, t.grain[1] = g1, t.grain[2] = g2, t.grain[3] = g3;
    return t;
}
bool Same(const void* a, const void* b, size_t n) { return std::memcmp(a, b, n) == 0; }

void TheWords() {
    struct Row {
        const char* text;
        int exposure, grain;  // -1: the built-in
    };
    const Row rows[] = {{"", -1, -1},
                        {"eyefx 1", 1, 1},
                        {"eyefx", 1, 1},
                        {"eyefx 0", 0, 0},
                        {"eyefx\r\n0", 1, 1},
                        {"eyefx\n0 shift 0 0 0", 1, 1},
                        {"eyeexposure 1\n", 1, -1},
                        {"eyegrain 1\r\n", -1, 1},
                        {"  eyegrain\t1", -1, 1},
                        {"eyefx 1\neyegrain 0", 1, 0},
                        {"eyegrain 0\neyefx 1", 1, 0},
                        {"eyeexposure 0\neyefx 1\nhudscale 0.8", 0, 1},
                        {"eyefx 0\neyeexposure 1", 1, 0},
                        {"eyefx 1\neyefx 0", 0, 0},
                        {"# eyefx 1\n// eyegrain 1", -1, -1},
                        {"eyefxs 1\neyegrains 1\neyeexposure1", -1, -1},
                        {"grainpin 1\nfxhold 1\npostpin 1", -1, -1}};
    int wrong = 0;
    const char* first = "";
    for (const Row& r : rows) {
        const Words w = eyetone::Read(r.text);
        const auto is = [](bool v, int want) { return v == (want < 0 ? eyetone::kOnByDefault : want != 0); };
        if (!is(w.exposure, r.exposure) || !is(w.grain, r.grain)) {
            if (!wrong++)
                first = r.text;
        }
    }
    const bool taken = eyetonerun::Taken("eyefx 1") && eyetonerun::Taken(" eyeexposure") && eyetonerun::Taken("eyegrain 0") && !eyetonerun::Taken("grainpin 1") &&
                       !eyetonerun::Taken("eyefxs 1") && !eyetonerun::Taken("37 shift 0 0 0") && !eyetonerun::Taken("") && !eyetonerun::Taken(nullptr) &&
                       !eyetonerun::Taken("lefteye 1");
    Report("w1", "the words, each alone, all by eyefx, one by its own line, none by another's", !wrong && taken, "%d of %d texts wrong%s%s; the reader's lines %s",
           wrong, static_cast<int>(std::size(rows)), wrong ? ", first: " : "", first, taken ? "told" : "NOT told");
}

void Equal() {
    int changed = 0, frames = 0;
    eyetone::Eyes e;
    for (float s = 0.001f; s < 1000.0f; s *= 1.013f, ++frames)
        for (int eye = 0; eye < 2; ++eye) {
            const Tone was = Of(s);
            Tone t = was;
            changed += eyetone::Next(e, eye, On(true, true), t) != 0 || !Same(&t, &was, sizeof(t));
        }
    Report("e1", "equal eyes stay to the bit", changed == 0, "%d of %d draws changed", changed, 2 * frames);
}

void Steady() {
    const float pairs[][2] = {{2.10f, 2.53f}, {3.68f, 4.00f}, {1.77f, 1.68f}, {5.51f, 5.02f}, {4.04f, 2.89f}, {0.576f, 0.388f}};
    int bad = 0;
    double worst = 0.0;
    for (const auto& p : pairs) {
        eyetone::Eyes e;
        for (int frame = 0; frame < 100; ++frame) {
            Tone l = Of(p[0]), r = Of(p[1]);
            eyetone::Next(e, 0, On(true, false), l);
            eyetone::Next(e, 1, On(true, false), r);
            bad += frame && !Same(l.scale, r.scale, sizeof(l.scale));
            if (frame) {
                bad += !(l.scale[0] > std::min(p[0], p[1]) && l.scale[0] < std::max(p[0], p[1]));
                worst = std::max(worst, static_cast<double>(std::fabs(std::log(l.scale[0] / p[0]) - std::log(p[1] / l.scale[0]))));
            } else {
                bad += l.scale[0] != p[0] || r.scale[0] != eyetone::Held(p[0], p[1]);  // (the left by itself, the right as the left if a quarter reaches)
            }
        }
    }
    Report("e2", "eyes steady apart, both drawn with the same bits in their middle", !bad && worst < 1e-5, "%d wrong; the middle off by at most %.2g (log)", bad,
           worst);
}

void Adapting() {
    // The right eye near a lamp for 3 s, the left not; each goes a sixtieth of the way to its own a frame.
    float l = 2.0f, r = 2.0f, last = 2.0f, most = 0.0f, own = 0.0f, apart = 0.0f;
    int differ = 0;
    eyetone::Eyes e;
    for (int frame = 0; frame < 720; ++frame) {
        const float to = frame >= 100 && frame < 316 ? 1.3f : 2.0f;
        const float was = r;
        r += (to - r) / 60.0f;
        own = std::max(own, std::fabs(std::log(r / was)));
        Tone a = Of(l), b = Of(r);
        apart = std::max(apart, eyetone::Apart(a, b));
        eyetone::Next(e, 0, On(true, false), a);
        eyetone::Next(e, 1, On(true, false), b);
        differ += !Same(a.scale, b.scale, sizeof(a.scale));
        most = std::max(most, std::fabs(std::log(a.scale[0] / last)));
        last = a.scale[0];
    }
    Report("e3", "a lamp in one eye alone: the eyes alike every frame, no step of theirs above the eye's own", !differ && most <= own * 0.51f && apart > 0.45f,
           "%d of 720 frames differ; the game's eyes up to %.0f%% apart; the largest step %.2f%% a frame, the eye's own %.2f%%", differ, 100.0f * apart,
           100.0f * most, 100.0f * own);
}

void Cuts() {
    const Words w = On(true, true);
    eyetone::Eyes e;
    const auto draw = [&](int eye, float s) {
        Tone t = Of(s);
        eyetone::Next(e, eye, w, t);
        return t.scale[0];
    };
    draw(0, 2.0f), draw(1, 3.0f);
    const float middle = draw(0, 2.0f), right = draw(1, 3.0f);
    const float cutLeft = draw(0, 0.5f), cutRight = draw(1, 0.6f);  // another place
    const float after = draw(0, 0.5f), afterRight = draw(1, 0.6f);
    const bool cut = std::fabs(middle - std::sqrt(6.0f)) < 1e-5f && right == middle && cutLeft == 0.5f && cutRight == 0.5f &&
                     std::fabs(after - std::sqrt(0.3f)) < 1e-5f && afterRight == after;
    // A frame of one eye alone (a film's, a loading screen's): as the game has it, the next too (its left has no pair behind it).
    draw(0, 0.5f);
    const float alone = draw(0, 0.5f), alone2 = draw(0, 0.5f);
    eyetone::Eyes fresh;
    e = fresh;
    const float rightFirst = draw(1, 3.0f), rightAgain = draw(1, 3.0f), then = draw(0, 2.0f);
    Tone third = Of(9.0f);
    const int other = eyetone::Next(e, 2, w, third) | eyetone::Next(e, -1, w, third);
    Report("e4", "a cut, one eye alone, a right first, a third picture",
           cut && alone == 0.5f && alone2 == 0.5f && rightFirst == 3.0f && rightAgain == 3.0f && then == 2.0f && !other && third.scale[0] == 9.0f,
           "the middle %.4f / %.4f, the cut %.3f / %.3f, after %.4f / %.4f; alone %.3f %.3f; right first %.3f %.3f, then %.3f", middle, right, cutLeft, cutRight,
           after, afterRight, alone, alone2, rightFirst, rightAgain, then);
}

void Broken() {
    const float bad[] = {0.0f, -1.0f, std::numeric_limits<float>::quiet_NaN(), std::numeric_limits<float>::infinity()};
    int wrong = 0;
    for (const float b : bad)
        for (int who = 0; who < 2; ++who) {
            eyetone::Eyes e;
            for (int frame = 0; frame < 4; ++frame)
                for (int eye = 0; eye < 2; ++eye) {
                    Tone t = Of(eye ? 3.0f : 2.0f);
                    if (eye == who)
                        t.scale[1] = b;
                    const Tone was = t;
                    eyetone::Next(e, eye, On(true, false), t);
                    wrong += !Same(&t.scale[1], &was.scale[1], 4);  // that number as it is in both eyes
                    const float want = frame ? std::sqrt(6.0f) : eye ? 2.4f : 2.0f;  // (the first frame's right: a quarter towards the left's)
                    wrong += std::fabs(t.scale[0] - want) > 1e-5f || std::fabs(t.scale[2] - want) > 1e-5f;
                }
        }
    Report("e5", "numbers that aren't good ones left as they are, the others alike", !wrong, "%d wrong", wrong);
}

void FarApart() {
    eyetone::Eyes e;
    int bad = 0;
    float shown[2] = {};
    for (int frame = 0; frame < 50; ++frame)
        for (int eye = 0; eye < 2; ++eye) {
            Tone t = Of(eye ? 5.0f : 1.47f);
            eyetone::Next(e, eye, On(true, false), t);
            shown[eye] = t.scale[0];
            if (frame)
                bad += std::fabs(t.scale[0] - (eye ? 4.0f : 1.8375f)) > 1e-5f || e.drawn[eye] != t.scale[0];
        }
    // The right eye's rising slowly from the left's to five times it: no step in either eye's above twice its own, the left never below its own.
    eyetone::Eyes s;
    float r = 2.0f, last[2] = {2.0f, 2.0f}, most = 0.0f;
    int alike = 0, order = 0;
    for (; r < 10.0f; r *= 1.002f) {
        Tone a = Of(2.0f), b = Of(r);
        eyetone::Next(s, 0, On(true, false), a);
        eyetone::Next(s, 1, On(true, false), b);
        most = std::max(most, std::max(std::fabs(std::log(a.scale[0] / last[0])), std::fabs(std::log(b.scale[0] / last[1]))));
        last[0] = a.scale[0], last[1] = b.scale[0];
        alike += Same(a.scale, b.scale, sizeof(a.scale));
        order += a.scale[0] < 2.0f || a.scale[0] > 2.5f || b.scale[0] < r / 1.2501f || b.scale[0] > r * 1.0001f + 1e-5f;
    }
    Report("e6", "eyes further apart than that: each a quarter towards the other, no jump on the way", !bad && !order && most < 0.0041f && alike > 200,
           "1.47 and 5.0 drawn with %.4f and %.4f; %d wrong; %d frames alike, then %.4f and %.4f at the end; the largest step %.2f%%, the eye's own 0.20%%", shown[0],
           shown[1], bad + order, alike, last[0], last[1], 100.0f * most);
}

void Grain() {
    int wrong = 0;
    eyetone::Eyes e;
    srand(5);
    const auto lot = [] { return static_cast<float>(rand()) / RAND_MAX; };
    for (int frame = 0; frame < 1000; ++frame) {
        const Tone l = Of(1.0f, lot() < 0.5f ? 0.0005f : -0.0005f, lot() < 0.5f ? 0.4688f : -0.4688f, 2500.0f * lot(), 2.0f * lot());
        const Tone r = Of(1.0f, lot() < 0.5f ? 0.0005f : -0.0005f, lot() < 0.5f ? 0.4688f : -0.4688f, 2500.0f * lot(), 2.0f * lot());
        Tone a = l, b = r;
        wrong += eyetone::Next(e, 0, On(false, true), a) != 0 || !Same(&a, &l, sizeof(a));
        wrong += eyetone::Next(e, 1, On(false, true), b) != eyetone::kGrain || !Same(b.grain, l.grain, sizeof(b.grain)) || !Same(b.scale, r.scale, sizeof(b.scale));
    }
    Report("g1", "the right eye's grain the left's, place and mirroring", !wrong, "%d of 2000 draws wrong", wrong);
}

struct Copy {
    std::vector<uint8_t> bytes;
    explicit Copy(const Tone& t, size_t size = 12800) : bytes(size) {
        for (size_t i = 0; i < size; ++i)
            bytes[i] = static_cast<uint8_t>(i * 7 + 3);
        if (size >= eyetone::kScaleAt + 16)
            std::memcpy(&bytes[eyetone::kScaleAt], t.scale, 16);
        if (size >= eyetone::kGrainAt + 16)
            std::memcpy(&bytes[eyetone::kGrainAt], t.grain, 16);
    }
};
// Which bytes differ: 1 the exposure's, 2 the grain's, 4 any other.
int Differ(const Copy& a, const Copy& b) {
    int out = 0;
    for (size_t i = 0; i < a.bytes.size(); ++i)
        if (a.bytes[i] != b.bytes[i])
            out |= i >= eyetone::kScaleAt && i < eyetone::kScaleAt + 16 ? 1 : i >= eyetone::kGrainAt && i < eyetone::kGrainAt + 16 ? 2 : 4;
    return out;
}

void Run() {
    const Tone l = Of(2.0f, 0.0005f, 0.4688f, 1502.0f, 0.95f), r = Of(3.0f, -0.0005f, -0.4688f, 453.0f, 1.99f);
    const auto frame = [&](int out[2], size_t size = 12800) {
        const Tone* t[2] = {&l, &r};
        for (int eye = 0; eye < 2; ++eye) {
            Copy was(*t[eye], size), now(*t[eye], size);
            eyetonerun::Draw(nullptr, eye, now.bytes.data(), static_cast<uint32_t>(size));
            out[eye] = Differ(was, now);
        }
    };
    struct Row {
        const char* text;
        int left, right;  // the second frame's
    };
    const Row rows[] = {{"eyefx 0", 0, 0}, {"eyefx 0\neyeexposure 1", 1, 1}, {"eyefx 0\neyegrain 1", 0, 2}, {"eyefx 1", 1, 3}, {"eyefx 1\neyeexposure 0", 0, 2}, {"eyefx 0", 0, 0}};
    int wrong = 0;
    char said[256] = {};
    for (const Row& row : rows) {
        eyetonerun::ReadWords(row.text);
        int out[2];
        for (int f = 0; f < 3; ++f)
            frame(out);
        wrong += out[0] != row.left || out[1] != row.right;
        char one[48];
        snprintf(one, sizeof(one), " %d/%d", out[0], out[1]);
        strcat_s(said, one);
    }
    // (The same middle for a hundred frames: the raw numbers are the game's, never what was written: else it would creep.)
    eyetonerun::ReadWords("eyefx 1");
    float first = 0.0f, last = 0.0f;
    for (int f = 0; f < 100; ++f)
        for (int eye = 0; eye < 2; ++eye) {
            Copy c(eye ? r : l);
            eyetonerun::Draw(nullptr, eye, c.bytes.data(), 12800);
            std::memcpy(&last, &c.bytes[eyetone::kScaleAt], 4);
            if (f == 1)
                first = last;
        }
    int cut[2], third = 0;
    frame(cut, 288);
    Copy a(r), b(r);
    eyetonerun::Draw(nullptr, 2, b.bytes.data(), 12800);
    third = Differ(a, b);
    eyetonerun::Draw(nullptr, 0, nullptr, 12800);
    eyetonerun::Draw(nullptr, 0, b.bytes.data(), 0);
    Report("r1", "each word its own bytes, none else, nothing off", !wrong && !cut[0] && !cut[1] && !third && first == last && last > 2.4f && last < 2.5f,
           "left/right changed (1 exposure, 2 grain, 4 other):%s; too short %d/%d, a third picture %d; the middle %.5f, 98 frames on %.5f", said, cut[0],
           cut[1], third, first, last);

    eyetonerun::ReadWords("eyefx 0");
    stub::lines.clear();
    eyetonerun::ReadWords("eyefx 0");
    const size_t none = stub::lines.size();
    eyetonerun::ReadWords("eyefx 1");
    const size_t one = stub::lines.size();
    eyetonerun::ReadWords("eyefx 1\nhudscale 0.8");
    const size_t still = stub::lines.size();
    int out[2];
    for (int f = 0; f < 2000; ++f)
        frame(out);
    const size_t apart = stub::lines.size();
    const bool on = eyetonerun::On();
    eyetonerun::ReadWords("eyefx 0");
    const bool off = !eyetonerun::On();
    eyetonerun::ReadWords("");
    const bool builtIn = on && off && eyetonerun::On() == eyetone::kOnByDefault;
    for (const std::string& s : stub::lines)
        printf("      | %s\n", s.c_str());
    Report("r2", "its lines: the words' change, the first eyes apart, no more", none == 0 && one == 1 && still == 1 && apart == 3 && builtIn,
           "%zu with nothing changed, %zu switched on, %zu read again, %zu after 2000 frames apart", none, one, still, apart);
}

std::string Text(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}

void Wiring() {
    const std::string skin = Text("src/skin.cpp"), pin = Text("src/postpin.cpp"), hook = Text("src/d3d11_hook.cpp");
    if (skin.empty() || pin.empty() || hook.empty()) {
        Skip("c1", "the wiring (no src\\ here)");
        return;
    }
    const auto count = [](const std::string& s, const char* what) {
        int n = 0;
        for (size_t at = s.find(what); at != std::string::npos; at = s.find(what, at + 1))
            ++n;
        return n;
    };
    const size_t read = skin.find("eyetonerun::ReadWords(text);"), chain = skin.find("for (char* line = text; line && *line;)");
    const size_t note = pin.find("NoteEyeTone(bytes, blob->size);"), draw = pin.find("eyetonerun::Draw(ps, overlay::EyePicturesSoFar(), bytes, blob->size);"),
                 upload = pin.find("ctx->UpdateSubresource(own, 0, nullptr, bytes, 0, 0);");
    const bool ok = count(skin, "eyetonerun::ReadWords(\"\");") == 1 && count(skin, "eyetonerun::Taken(line)") == 1 && read != std::string::npos &&
                    chain != std::string::npos && read < chain && note != std::string::npos &&
                    draw != std::string::npos && upload != std::string::npos && draw < note && note < upload &&
                    pin.find("kColorScaleAt = 160, kGrainAt = 288") != std::string::npos;
    Report("c1", "the wiring: the words read before the text is cut, passed over in the chain, off with no file; this, then the pin's note of what's drawn, then the upload",
           ok, "%s", ok ? "as it should be" : "NOT as it should be");
    // Where the pin scales nothing (a picture of 100 degrees or less, "postpin 0") it still draws for these two: wanted, hooked (at the start or when the word
    // comes), before it's switched on, the tone map alone.
    const size_t set = pin.find("void SetTest(int value) {"), late = pin.find("if (eyetonerun::On())\n        HookLate();", set), fresh = pin.find("    Refresh();", set),
                 test = skin.find("postpin::SetTest(postPin);");
    const bool wide = count(pin, "eyetonerun::On()) && g_anyShader.load(") == 1 && count(hook, "pinEffects || eyetonerun::On()") == 1 &&
                      count(hook, "postpin::KeepTargets(contexts.writes, skinHooked);") == 1 && set != std::string::npos && late != std::string::npos && late < fresh &&
                      count(pin, "(!scaled && kind != kVignette)") == 1 && test != std::string::npos && read < test;
    Report("c1", "... at any width: the pin wanted for these two alone, its hooks at the start or with the word, nothing but the tone map then", wide, "%s",
           wide ? "as it should be" : "NOT as it should be");
}

void GameShaders(const std::string& folder) {
    std::error_code ec;
    const std::filesystem::path ps = std::filesystem::path(folder) / "ps";
    if (!std::filesystem::is_directory(ps, ec)) {
        Skip("s1", "the game's tone maps (no ps\\ in that folder)");
        return;
    }
    int files = 0, tone = 0, misplaced = 0, grain = 0, listed = 0, wrongList = 0, others = 0;
    for (const auto& entry : std::filesystem::directory_iterator(ps, ec)) {
        if (entry.path().extension() != ".dxbc")
            continue;
        ++files;
        std::ifstream f(entry.path(), std::ios::binary);
        std::vector<uint8_t> b((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
        ID3D11ShaderReflection* re = nullptr;
        if (b.empty() || FAILED(D3DReflect(b.data(), b.size(), IID_ID3D11ShaderReflection, reinterpret_cast<void**>(&re))) || !re)
            continue;
        D3D11_SHADER_INPUT_BIND_DESC bind;
        const bool is = SUCCEEDED(re->GetResourceBindingDescByName("tonemapBloomTexture", &bind));
        const bool reads = SUCCEEDED(re->GetResourceBindingDescByName("filmGrainTexture", &bind));
        D3D11_SHADER_VARIABLE_DESC v{};
        if (is) {
            ++tone;
            const uint64_t sum = strtoull(entry.path().stem().string().c_str(), nullptr, 16);
            const bool list = eyetone::ReadsGrain(sum);
            grain += reads;
            listed += list;
            wrongList += list != reads;
            misplaced += FAILED(re->GetVariableByName("colorScale")->GetDesc(&v)) || v.StartOffset != eyetone::kScaleAt || !(v.uFlags & D3D_SVF_USED);
            if (reads)
                misplaced += FAILED(re->GetVariableByName("filmGrainTextureScaleAndOffset")->GetDesc(&v)) || v.StartOffset != eyetone::kGrainAt || v.Size != 16;
        } else if (SUCCEEDED(re->GetVariableByName("colorScale")->GetDesc(&v)) && (v.uFlags & D3D_SVF_USED)) {
            ++others;  // (the reductions and a film look; none of them the post pin's)
        }
        re->Release();
    }
    if (!tone) {
        Skip("s1", "the game's tone maps (none in ps\\)");
        return;
    }
    Report("s1", "the game's own tone maps: the numbers at the bytes written, the list of those that read the grain", !misplaced && !wrongList && grain == listed,
           "%d of %d shaders are tone maps, %d numbers elsewhere; %d read the grain, %d in the list, %d wrong; %d other shaders use an exposure", tone, files,
           misplaced, grain, listed, wrongList, others);
}

void Time() {
    const auto run = [](const char* words) {
        eyetonerun::ReadWords(words);
        Copy c[2] = {Copy(Of(2.0f, 0.0005f, 0.4688f, 3.0f, 0.9f)), Copy(Of(3.0f, 0.0005f, -0.4688f, 5.0f, 0.1f))};
        ULONG64 c0 = 0, c1 = 0;
        QueryThreadCycleTime(GetCurrentThread(), &c0);
        for (int i = 0; i < 200000; ++i)
            eyetonerun::Draw(nullptr, i & 1, c[i & 1].bytes.data(), 12800);
        QueryThreadCycleTime(GetCurrentThread(), &c1);
        return static_cast<double>(c1 - c0) / 100000.0;  // (the thread's own: a busy PC's waits aren't in it)
    };
    const double off = run("eyefx 0"), on = run("eyefx 1");
    eyetonerun::ReadWords("");
    Report("t", "a frame's two draws", on < 20000.0, "%.0f cycles off, %.0f on (a frame at 72 a second is some 50,000,000)", off, on);
}

}  // namespace

int main(int argc, char** argv) {
    TheWords();
    Equal();
    Steady();
    Adapting();
    Cuts();
    Broken();
    FarApart();
    Grain();
    Run();
    Wiring();
    GameShaders(argc > 1 ? argv[1] : "build");
    Time();
    printf("%d passed, %d failed, %d skipped\n", g_passed, g_failed, g_skipped);
    return g_failed;
}
