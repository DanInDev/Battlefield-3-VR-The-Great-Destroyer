// The shine on a gun to pick up, in both eyes at once: src/pickupshinerun.cpp itself (taken in whole), with the game's step, its memory, MinHook and the time
// played here.
//   a  two views' drawers stepped at different times and by different lengths, one alone for a while and then the other: one number for both after every frame,
//      whichever comes first; in frames a millisecond apart (a hitch) one stays one, and right after one view alone they're at most a frame's step apart
//   b  the period stays 2.0 s and a gun lit a quarter of a second, both eyes in the same frames; each with its own clock (the fault) they aren't
//   c  the scope's own pass (the first view's drawer once more, with no seconds), whichever eye comes first after it, and a third drawer: the same number, the
//      pace the game's; a pause holds it
//   d  the two steps at once on two threads (each view's is a job of its own)
//   e  "pickupshine 0": the game's own numbers to the last bit, on again one from the next frame; the word's reading, its line taken out
//   f  the hook: made once at the build's own place and said once; not where the code isn't as read (said once, after 10 s), nor in a build not known, nor with
//      the word off; how far apart the clocks were said once
//   g  the game's step in both builds' images (beside the test, or in the project's build folder; SKIP without them): the bytes looked for, 0.5 and 300, the
//      place in the pickup renderer's table, and that nothing calls it by itself
//   h  the sources: the word read with a file and without one, the hook's frame, the DLL's list
// Usage: pickupshinetest (h from the project's folder). The exit code is the number of failed checks.

#include <windows.h>

ULONGLONG g_ticks = 1000;
double g_time = 100.0;  // seconds: when the game's steps come
#define GetTickCount64() g_ticks
#define QueryPerformanceCounter(t) ((t)->QuadPart = static_cast<LONGLONG>(g_time * 1e7))
#define QueryPerformanceFrequency(f) ((f)->QuadPart = 10000000)
#include "../src/pickupshinerun.cpp"
#undef GetTickCount64
#undef QueryPerformanceCounter
#undef QueryPerformanceFrequency

#include <barrier>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <thread>
#include <vector>

namespace {

int g_counted = 0, g_failed = 0, g_skipped = 0;
void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    ++g_counted;
    g_failed += !pass;
    char detail[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    std::printf("%s %-3s %s: %s\n", pass ? "PASS" : "FAIL", id, what, detail);
}

// ---- The game: a view's drawer, its step (0078A290, every sum kept as a float) and the shine it makes of the clock (0078E390) ----
struct Drawer {
    uint8_t bytes[0xB8] = {};
    float& Clock() { return *reinterpret_cast<float*>(bytes + pickupshine::kClockAt); }
};
void __fastcall GameStep(uint8_t* drawer, void*, void*, float seconds) {
    float& clock = *reinterpret_cast<float*>(drawer + 0xB4);
    const float sum = static_cast<float>(static_cast<double>(seconds) * 0.5 + clock);
    clock = static_cast<float>(std::fmod(static_cast<double>(sum), 300.0));
}
float Shine(float place, float clock) {
    const float at = place - std::floor(place) + clock, phase = at - std::floor(at);
    return phase < 0.75f ? 0.0f : std::max(0.0f, std::sin(2.0f * 3.14159265f * 4.0f * (phase - 0.75f)));
}

// ---- MinHook, the memory and the log ----
using Detour = void(__fastcall*)(uint8_t*, void*, void*, float);
struct Hooked {
    void* target = nullptr;
    Detour detour = nullptr;
    bool on = false;
    int made = 0;
} g_hooked;
std::vector<uint8_t> g_code;  // what's at the step's place
uintptr_t g_codeAt = 0;
std::vector<std::string> g_log;
int Said(const char* what) {
    int n = 0;
    for (const std::string& l : g_log)
        n += l.find(what) != std::string::npos;
    return n;
}

// A step as the game makes it: through the hook once it's there.
void Step(Drawer& d, float seconds) { (g_hooked.on ? g_hooked.detour : &GameStep)(d.bytes, nullptr, nullptr, seconds); }
// A frame of both views, the second's step a while after the first's (each view's is a job of its own).
void Both(Drawer& first, Drawer& second, float seconds, double between = 0.0004) {
    g_time += seconds;
    Step(first, seconds);
    g_time += between;
    Step(second, seconds);
    g_time -= between;
}
void Alone(Drawer& d, float seconds, float whole) {
    for (float t = 0.0f; t < whole; t += seconds)
        g_time += seconds, Step(d, seconds);
}

// The module as the DLL starts with it.
void Fresh(const char* word = nullptr) {
    using namespace pickupshine;
    g_hooked = {};
    g_step = nullptr;
    g_on = kOnByDefault;
    g_apart = 0.0f;
    g_clock = {};
    g_done = g_said = false;
    g_from = 0;
    g_log.clear();
    gamebuild::Set(gamebuild::kOriginal);
    g_code.assign(kStep, kStep + sizeof(kStep));
    g_codeAt = kStepAt;
    if (word) {
        std::string text = word;
        ReadWord(text.data());
    }
}
void Start(const char* word = nullptr) {
    Fresh(word);
    pickupshine::OnFrame();
}

}  // namespace

MH_STATUS WINAPI MH_CreateHook(LPVOID target, LPVOID detour, LPVOID* original) {
    g_hooked.target = target, g_hooked.detour = reinterpret_cast<Detour>(detour), ++g_hooked.made;
    *original = reinterpret_cast<void*>(&GameStep);
    return MH_OK;
}
MH_STATUS WINAPI MH_EnableHook(LPVOID target) {
    g_hooked.on = target == g_hooked.target;
    return g_hooked.on ? MH_OK : MH_ERROR_NOT_CREATED;
}
namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    if (address != g_codeAt || size > g_code.size())
        return false;
    std::memcpy(out, g_code.data(), size);
    return true;
}
}  // namespace camera
namespace logx {
void Write(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}
}  // namespace logx

namespace {

// ---- a ----
void OneNumber() {
    static const float kFrames[] = {1.0f / 72.0f, 1.0f / 90.0f, 1.0f / 45.0f, 0.1f, 0.0137f, 1.0f / 60.0f, 0.25f};
    for (int order = 0; order < 3; ++order) {
        Start();
        Drawer left, right;
        int frames = 0, apart = 0;
        float most = 0.0f;
        const auto both = [&](int n) {
            for (int i = 0; i < n; ++i) {
                const bool rightFirst = order == 1 || (order == 2 && i % 3 == 0);
                const float s = kFrames[frames % std::size(kFrames)], other = kFrames[(frames + 3) % std::size(kFrames)];
                g_time += s;
                Step(rightFirst ? right : left, s);
                const double between = 0.0005 * (frames % 8);  // to 3.5 ms
                g_time += between;
                Step(rightFirst ? left : right, other);  // (another length than the first's)
                g_time -= between;
                ++frames;
                apart += left.Clock() != right.Clock();
                most = std::max(most, std::fabs(left.Clock() - right.Clock()));
            }
        };
        Alone(left, 1.0f / 72.0f, 37.3f);  // a load, one view drawn, the other's drawer made only now
        right.Clock() = 0.0f;
        both(500);
        Alone(left, 1.0f / 72.0f, 5.1f), both(500), Alone(right, 1.0f / 72.0f, 12.7f), both(500), Alone(left, 1.0f / 72.0f, 700.0f), both(3000);
        static const char* const kOrder[] = {"the left first", "the right first", "now the one, now the other"};
        Report("a", "one number for both views in every frame", apart == 0 && frames == 4500, "%s: %d of %d frames apart (at most %.4f)", kOrder[order], apart, frames, most);
    }
    // Frames of a hitch, a millisecond after one another: twenty right after one view alone, twenty of the usual length, twenty more of a hitch.
    int apart[3] = {};
    float most = 0.0f;
    for (int k = 0; k < 4; ++k) {
        Start();
        Drawer left, right;
        Alone(k & 1 ? right : left, 1.0f / 72.0f, 5.3f);
        for (int i = 0; i < 60; ++i) {
            g_time -= i / 20 == 1 ? 0.0 : 1.0 / 72.0 - 0.001;
            const bool rightFirst = i / 20 == 2 ? i % 3 == 0 : (k & 2) != 0;
            Both(rightFirst ? right : left, rightFirst ? left : right, 1.0f / 72.0f, 0.0003);
            apart[i / 20] += left.Clock() != right.Clock();
            most = std::max(most, std::fabs(left.Clock() - right.Clock()));
        }
    }
    Report("a", "frames a millisecond apart: one stays one; right after one view alone a frame's step at most, and one again in the first of the usual length",
           apart[1] == 0 && apart[2] == 0 && most < 0.5f / 72.0f + 1e-5f, "%d, %d and %d of 80 frames apart, %.4f s at most", apart[0], apart[1], apart[2], 2.0f * most);
}

// ---- b ----
struct Lit {
    int frames[2] = {}, together = 0, rises = 0;
    double shortest = 1e9, longest = 0.0;
};
Lit Watch(Drawer& left, Drawer& right, double seconds, int rate) {
    Lit lit;
    const float place = 13.37f;
    bool was = Shine(place, left.Clock()) > 0.0f;
    double rose = -1.0;
    for (int i = 0; i < static_cast<int>(seconds * rate); ++i) {
        Both(left, right, 1.0f / rate);
        const bool l = Shine(place, left.Clock()) > 0.0f, r = Shine(place, right.Clock()) > 0.0f;
        lit.frames[0] += l, lit.frames[1] += r, lit.together += l && r;
        if (l && !was) {
            const double now = static_cast<double>(i) / rate;
            if (rose >= 0.0)
                lit.shortest = std::min(lit.shortest, now - rose), lit.longest = std::max(lit.longest, now - rose);
            rose = now, ++lit.rises;
        }
        was = l;
    }
    return lit;
}
void Period() {
    for (const int rate : {72, 90, 45}) {
        for (const bool hooked : {true, false}) {
            Fresh();
            if (hooked)
                pickupshine::OnFrame();
            Drawer left, right;
            Alone(left, 1.0f / 72.0f, 0.68f);  // one view alone for as long as the two were measured apart
            const Lit l = Watch(left, right, 60.0, rate);
            const double frame = 1.0 / rate, lit = static_cast<double>(l.frames[0]) / rate / 30.0;
            const bool pace = l.rises >= 29 && l.rises <= 30 && l.shortest > 2.0 - 1.5 * frame && l.longest < 2.0 + 1.5 * frame && std::fabs(lit - 0.25) < frame;
            const bool same = l.together == l.frames[0] && l.together == l.frames[1];
            Report("b", hooked ? "the period and the length the game's, both eyes in the same frames" : "without the hook the same period, never both eyes at once",
                   pace && (hooked ? same : l.together == 0), "%d frames a second: %.3f to %.3f s, lit %.3f s of each, %d frames of the left's %d with the right", rate,
                   l.shortest, l.longest, lit, l.together, l.frames[0]);
        }
    }
}

// ---- c ----
void OtherPasses() {
    Start();
    Drawer left, right, third, alone;
    Alone(right, 0.013f, 13.0f);
    int apart = 0;
    float drift = 0.0f;
    left.Clock() = right.Clock() = alone.Clock() = 0.25f;
    pickupshine::g_clock = {};
    for (int i = 0; i < 20000; ++i) {
        if (i % 400 < 200)
            Step(left, 0.0f);  // (its picture's own pass, waited for before the eyes': scopeview.cpp gives it no time)
        const bool rightFirst = i % 3 == 0;
        Both(rightFirst ? right : left, rightFirst ? left : right, 1.0f / 72.0f);
        if (i % 5 == 0)
            Step(third, 1.0f / 72.0f), apart += third.Clock() != left.Clock();
        GameStep(alone.bytes, nullptr, nullptr, 1.0f / 72.0f);
        apart += left.Clock() != right.Clock();
        drift = std::max(drift, std::fabs(left.Clock() - alone.Clock()));
    }
    Report("c", "a scope's own pass and a third drawer", apart == 0 && drift == 0.0f, "%d of 20000 frames apart; %.6f off one view alone stepped by the game", apart, drift);
    const float held = left.Clock();
    right.Clock() = 5.5f;  // (paused as a load ends: one all the same)
    for (int i = 0; i < 100; ++i)
        g_time += 1.0 / 72.0, Both(left, right, 0.0f);
    Report("c", "paused (frames of no seconds) it stands, one for both", left.Clock() == held && right.Clock() == held, "%.5f, then %.5f and %.5f", held, left.Clock(), right.Clock());
    // More drawers than it keeps, and drawers gone with their level: a number of the game's all the same, and the pair one again.
    std::vector<Drawer> many(20);
    for (Drawer& d : many)
        Step(d, 0.01f);
    Drawer nextLeft, nextRight;
    for (int i = 0; i < 3; ++i)
        Both(nextLeft, nextRight, 0.01f);
    Report("c", "more drawers than it keeps, another level's", nextLeft.Clock() == nextRight.Clock() && nextLeft.Clock() >= 0.0f && nextLeft.Clock() < 300.0f, "%.4f and %.4f",
           nextLeft.Clock(), nextRight.Clock());
}

// ---- d ----
void AtOnce() {
    Start();
    Drawer eyes[2];
    eyes[1].Clock() = 77.7f;
    constexpr int kFrames = 20000;
    int apart = 0, frames = 0;
    std::barrier each(2, [&]() noexcept {
        if (frames++ > 0)
            apart += eyes[0].Clock() != eyes[1].Clock();
        g_time += 1.0 / 72.0;
    });
    const auto run = [&](int eye) {
        for (int i = 0; i < kFrames; ++i)
            each.arrive_and_wait(), Step(eyes[eye], 1.0f / 72.0f);
        each.arrive_and_wait();
    };
    std::thread other(run, 1);
    run(0);
    other.join();
    Report("d", "both views' steps at once on two threads", apart == 0 && frames == kFrames + 1, "%d of %d frames apart", apart, frames - 1);
}

// ---- e ----
void TheWord() {
    using namespace pickupshine;
    Start("lever 1\npickupshine 0\n");
    Drawer left, right, twins[2];
    right.Clock() = twins[1].Clock() = 0.34f;
    OnFrame();
    int off = 0;
    for (int i = 0; i < 5000; ++i) {
        Both(left, right, 0.0137f);
        GameStep(twins[0].bytes, nullptr, nullptr, 0.0137f), GameStep(twins[1].bytes, nullptr, nullptr, 0.0137f);
        off += left.Clock() != twins[0].Clock() || right.Clock() != twins[1].Clock();
    }
    Report("e", "off from the start: nothing hooked, the game's own numbers", off == 0 && !g_hooked.made && left.Clock() != right.Clock(), "%d of 5000 frames off; made %d",
           off, g_hooked.made);
    ReadWord(nullptr);
    OnFrame();
    Both(left, right, 0.0137f);
    const bool one = g_hooked.on && left.Clock() == right.Clock();
    std::string text = "pickupshine 0";
    ReadWord(text.data());
    twins[0] = left, twins[1] = right;
    twins[1].Clock() = right.Clock() = 5.5f;
    off = 0;
    for (int i = 0; i < 5000; ++i) {
        Both(left, right, 0.0137f);
        GameStep(twins[0].bytes, nullptr, nullptr, 0.0137f), GameStep(twins[1].bytes, nullptr, nullptr, 0.0137f);
        off += left.Clock() != twins[0].Clock() || right.Clock() != twins[1].Clock();
    }
    text = "pickupshine 1\n";
    ReadWord(text.data());
    Both(left, right, 0.0137f);
    Report("e", "its line gone: one number; off with the hook there: the game's own; on: one from the next frame", one && off == 0 && left.Clock() == right.Clock(),
           "%s, %d of 5000 frames off, %.4f and %.4f", one ? "one" : "NOT one", off, left.Clock(), right.Clock());

    struct Row {
        const char* text;
        bool on;
        const char* left;
    };
    static const Row kRows[] = {
        {"", true, ""},
        {"pickupshine 0", false, "             "},
        {"pickupshine", true, "           "},
        {"pickupshine 1\r\nlever 1\r\n", true, "             \r\nlever 1\r\n"},
        {"lever 1\n  pickupshine 0\nmagout 0\n", false, "lever 1\n               \nmagout 0\n"},
        {"mypickupshine 0\npickupshines 0\n", true, "mypickupshine 0\npickupshines 0\n"},
    };
    std::string wrong;
    for (const Row& r : kRows) {
        std::string t = r.text;
        g_on = !r.on;
        ReadWord(t.data());
        if (g_on.load() != r.on || t != r.left)
            wrong += std::string(" \"") + r.text + "\"";
    }
    g_on = false;
    ReadWord(nullptr);
    Report("e", "the word read, its line taken out; on with no line and no file", wrong.empty() && g_on.load() && kOnByDefault, "%s", wrong.empty() ? "each" : wrong.c_str());
}

// ---- f ----
void TheHook() {
    using namespace pickupshine;
    for (const gamebuild::Build build : {gamebuild::kOriginal, gamebuild::kUpdate1210}) {
        Fresh();
        gamebuild::Set(build);
        gamebuild::BytesOf(build, kStepAt.old, kStep, g_code.data(), sizeof(kStep));
        g_codeAt = kStepAt;
        const uintptr_t want = build == gamebuild::kOriginal ? 0x0078A290 : 0x00869B20;
        for (int i = 0; i < 100; ++i)
            OnFrame(), g_ticks += 14;
        Drawer left, right;
        right.Clock() = 0.34f;
        for (int i = 0; i < 50; ++i)
            Both(left, right, 0.0137f), OnFrame();
        const bool made = g_hooked.on && g_hooked.made == 1 && reinterpret_cast<uintptr_t>(g_hooked.target) == want;
        Report("f", "made once, at the build's own place, and said once", made && g_log.size() == 2 && Said("runs on one clock for both eyes") == 1 && Said("were 0.68 s apart") == 1,
               "%p, %d time(s); %zu lines: \"%s\", \"%s\"", g_hooked.target, g_hooked.made, g_log.size(), g_log.empty() ? "" : g_log[0].c_str(), g_log.size() < 2 ? "" : g_log[1].c_str());
        // A byte of it another, each in turn; and the code of the other build there.
        int hooked = 0, said = 0;
        for (size_t at = 0; at <= sizeof(kStep); ++at) {
            Fresh();
            gamebuild::Set(build);
            const gamebuild::Build there = at < sizeof(kStep) ? build : build == gamebuild::kOriginal ? gamebuild::kUpdate1210 : gamebuild::kOriginal;
            gamebuild::BytesOf(there, kStepAt.old, kStep, g_code.data(), sizeof(kStep));
            g_codeAt = kStepAt;
            if (at < sizeof(kStep))
                g_code[at] ^= 0x10;
            for (int i = 0; i < 1000; ++i)
                OnFrame(), g_ticks += 14;
            hooked += g_hooked.made, said += g_log.size() == 1 && Said("isn't as read") == 1;
        }
        Report("f", "the code not as read: nothing hooked, said once", hooked == 0 && said == static_cast<int>(sizeof(kStep)) + 1, "%d hooked, %d of %zu said once", hooked, said,
               sizeof(kStep) + 1);
    }
    Fresh();
    gamebuild::Set(gamebuild::kUnknown);
    for (int i = 0; i < 1000; ++i)
        OnFrame(), g_ticks += 14;
    const bool none = !g_hooked.made && g_log.empty();
    gamebuild::Set(gamebuild::kOriginal);  // (its code borne out only now: the game decrypts it as it starts)
    OnFrame();
    Report("f", "a build not known: nothing; known later: hooked then", none && g_hooked.on, "%s, then %s", none ? "nothing" : "SOMETHING", g_hooked.on ? "hooked" : "NOT hooked");
    Fresh();
    g_code[40] ^= 1;
    for (int i = 0; i < 100; ++i)
        OnFrame(), g_ticks += 14;
    g_code[40] ^= 1;
    OnFrame();
    Report("f", "its code there a second and a half later: hooked then, nothing said of the wait", g_hooked.on && g_log.size() == 1, "%s, %zu line(s)", g_hooked.on ? "hooked" : "NOT hooked",
           g_log.size());
}

// ---- g ----
void TheImages() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    const std::string s = self, own = s.substr(0, s.find_last_of("\\/") + 1);
    for (const gamebuild::Build build : {gamebuild::kOriginal, gamebuild::kUpdate1210}) {
        const char* const file = build == gamebuild::kOriginal ? "bf3_mem.exe" : "bf3_mem_20261210_update.exe";
        std::vector<char> image;
        for (const std::string& folder : {own, own + "..\\..\\..\\..\\build\\", std::string("build\\")}) {
            if (image.size() >= 0x2000000)
                break;
            std::ifstream f(folder + file, std::ios::binary);
            if (f)
                image.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        }
        if (image.size() < 0x2000000) {
            ++g_skipped;
            std::printf("SKIP g   no %s to be found: the game's step not looked at\n", file);
            continue;
        }
        const auto at = [&](uint32_t va) { return reinterpret_cast<const uint8_t*>(image.data()) + (va - gamebuild::kImageBase); };
        const auto word = [&](const uint8_t* p) {
            uint32_t w;
            std::memcpy(&w, p, 4);
            return w;
        };
        const uint32_t place = static_cast<uint32_t>(pickupshine::kStepAt.In(build));
        uint8_t want[sizeof(pickupshine::kStep)] = {};
        const bool known = gamebuild::BytesOf(build, pickupshine::kStepAt.old, pickupshine::kStep, want, sizeof(want));
        const bool same = known && std::memcmp(at(place), want, sizeof(want)) == 0;
        double half = 0.0, round = 0.0;
        std::memcpy(&half, at(word(at(place) + 7)), 8);
        std::memcpy(&round, at(word(at(place) + 29)), 8);
        // Who names it: one word of the image, in the pickup renderer's table; no call goes there.
        std::vector<uint32_t> named;
        int calls = 0;
        const uint8_t* const code = at(0x00401000);
        for (uint32_t i = 0; i + 5 < 0x1AEC000; ++i)
            calls += (code[i] == 0xE8 || code[i] == 0xE9) && 0x00401000 + i + 5 + word(code + i + 1) == place;
        for (uint32_t i = 0; i + 4 <= image.size(); ++i)
            if (word(reinterpret_cast<const uint8_t*>(image.data()) + i) == place)
                named.push_back(gamebuild::kImageBase + i);
        const uint32_t slot = build == gamebuild::kOriginal ? 0x020AE1FC : 0x02115A1C;
        Report("g", "the game's step as looked for, whole", same && half == 0.5 && round == 300.0 && named.size() == 1 && named[0] == slot && calls == 0,
               "%s at %08X: the bytes %s, %.1f a second, round at %.0f; in %zu table(s), at %08X; %d calls", file, place, same ? "the same" : "NOT the same", half, round, named.size(),
               named.empty() ? 0 : named[0], calls);
    }
}

// ---- h ----
std::string Text(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string all((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>()), out;
    for (const char c : all)
        if (c != '\r')
            out += c;
    return out;
}
void Sources() {
    const std::string skin = Text("src\\skin.cpp"), frame = Text("src\\xr_runtime.cpp"), list = Text("CMakeLists.txt");
    if (skin.empty() || frame.empty() || list.empty()) {
        ++g_skipped;
        std::printf("SKIP h   not run from the project's folder: the sources not looked at\n");
        return;
    }
    const auto count = [](const std::string& in, const char* what) {
        int n = 0;
        for (size_t at = in.find(what); at != std::string::npos; at = in.find(what, at + 1))
            ++n;
        return n;
    };
    const size_t read = skin.find("pickupshine::ReadWord(text);"), chain = skin.find("for (char* line = text; line && *line;) {", read);
    Report("h", "the word read before the reader's lines, and with no file; the hook's frame; in the DLL",
           read != std::string::npos && chain != std::string::npos && count(skin, "pickupshine::ReadWord(") == 2 && count(skin, "pickupshine::ReadWord(nullptr);") == 1 &&
               count(frame, "    pickupshine::OnFrame();") == 1 && count(list, "    src/pickupshinerun.cpp\n") == 1,
           "read %d and %d, the frame %d, the list %d", count(skin, "pickupshine::ReadWord(text);"), count(skin, "pickupshine::ReadWord(nullptr);"),
           count(frame, "    pickupshine::OnFrame();"), count(list, "    src/pickupshinerun.cpp\n"));
}

}  // namespace

int main() {
    OneNumber();
    Period();
    OtherPasses();
    AtOnce();
    TheWord();
    TheHook();
    TheImages();
    Sources();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
