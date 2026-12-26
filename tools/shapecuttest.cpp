// A gun's collision shape made inside the mod (src/shapecut.h, src/shapemake.cpp's Make), on made-up guns, without the game and without any of its files:
//   c1  byte for byte what the program tools/gunshape.cpp makes (its own way: tools/meshdump.h, read as its main reads it), for a gun of two draws with
//       palettes of their own, a bone left out, an open barrel, at 3 mm and at 5 mm cells; nothing taken from the heap at the lowest priority;
//   c2  every piece of memory given back however it ends: none left at any point of it (for later), stopped at any point; no file of it stays;
//   c3  too little room left to the game: not begun, for later;
//   c4  ended in the middle of it, as the game's end does with every thread: gone at once, no half a file, the heap whole;
//   c5  three hundred damaged meshes: a shape or a reason, never a fault, nothing left behind;
//   c6  no source of the mod's (..\src beside this program's folder) starts a program: not for the shapes, not for the sounds, not for anything.
// tools/shapemaketest.cpp holds it to the guns' own meshes and runs the whole path.
// Usage: shapecuttest [cost <dump folder>]
//   cost: nothing is tested: what the making costs a game drawing beside it (its frames' times without it and with it), for the M249's shape.
// Everything is written under a folder of its own beside this program, removed at the end. The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <new>
#include <random>
#include <string>
#include <thread>
#include <utility>
#include <vector>

#include "../src/shapecut.h"
#include "../src/shapemake.h"
#include "../src/shaperecipes.h"
#include "meshdump.h"

// The heap as every program's, but counted: what a thread at the priorities of the making took of it (the making must take nothing then: a thread of the game's
// waiting for the heap would wait for this one to be let run).
std::atomic<int> g_idleNews{0};
void* operator new(size_t bytes) {
    if (GetThreadPriority(GetCurrentThread()) < THREAD_PRIORITY_BELOW_NORMAL)
        ++g_idleNews;
    if (void* at = std::malloc(bytes ? bytes : 1))
        return at;
    throw std::bad_alloc();
}
void operator delete(void* at) noexcept { std::free(at); }
void operator delete(void* at, size_t) noexcept { std::free(at); }

namespace {

using shaperecipes::Draw;
using shaperecipes::Recipe;

int g_failed = 0, g_checked = 0;

void Check(bool ok, const char* format, ...) {
    char text[512];
    va_list args;
    va_start(args, format);
    vsnprintf(text, sizeof(text), format, args);
    va_end(args);
    ++g_checked;
    if (!ok)
        ++g_failed;
    std::printf("  %s  %s\n", ok ? "ok  " : "FAIL", text);
}

std::wstring Wide(const std::string& s) { return std::wstring(s.begin(), s.end()); }
bool Exists(const std::wstring& path) { return GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES; }
std::vector<uint8_t> ReadAll(const std::wstring& path) {
    std::ifstream f(path.c_str(), std::ios::binary);
    return {std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
}
void Write(const std::wstring& path, const void* data, size_t bytes) {
    std::ofstream f(path.c_str(), std::ios::binary);
    f.write(static_cast<const char*>(data), static_cast<std::streamsize>(bytes));
}
bool AnyTmp(const std::wstring& dir) {
    WIN32_FIND_DATAW found;
    const HANDLE h = FindFirstFileW((dir + L"*.tmp").c_str(), &found);
    if (h == INVALID_HANDLE_VALUE)
        return false;
    FindClose(h);
    return true;
}

// ---- The made-up guns ----

uint16_t ToHalf(float v) {
    if (std::fabs(v) < 1e-4f)
        return 0;
    int e = 0;
    const float m = std::frexp(std::fabs(v), &e);  // (m in 0.5 to 1)
    const long low = std::min(1023l, std::lround(m * 2048.0f) - 1024);
    return static_cast<uint16_t>((v < 0 ? 0x8000 : 0) | ((e + 14) << 10) | low);
}

struct MadeUp {
    Recipe recipe{};
    shapemake::Capture capture;
};
struct Builder {
    std::vector<uint8_t> vb, ib;
    void Vertex(float x, float y, float z, std::initializer_list<std::pair<int, int>> bones) {
        const float at[3] = {x, y, z};
        uint8_t v[shaperecipes::kStride] = {};
        for (int k = 0; k < 3; ++k) {
            const uint16_t h = ToHalf(at[k]);
            std::memcpy(v + 2 * k, &h, 2);
        }
        int s = 0;
        for (const auto& [bone, weight] : bones)
            v[8 + s] = static_cast<uint8_t>(bone), v[12 + s] = static_cast<uint8_t>(weight), ++s;
        vb.insert(vb.end(), v, v + sizeof(v));
    }
    int Next() const { return static_cast<int>(vb.size() / shaperecipes::kStride); }
    void Triangle(int a, int b, int c) {
        for (const int i : {a, b, c})
            ib.push_back(static_cast<uint8_t>(i & 255)), ib.push_back(static_cast<uint8_t>(i >> 8));
    }
    // A closed box, its corners on two bones.
    void Box(const float lo[3], const float hi[3], int bone, int other) {
        const int first = Next();
        for (int i = 0; i < 8; ++i)
            Vertex(i & 1 ? hi[0] : lo[0], i & 2 ? hi[1] : lo[1], i & 4 ? hi[2] : lo[2], {{bone, 200}, {other, 55}});
        static constexpr int kFaces[6][4] = {{0, 2, 6, 4}, {1, 3, 7, 5}, {0, 1, 5, 4}, {2, 3, 7, 6}, {0, 1, 3, 2}, {4, 5, 7, 6}};
        for (const auto& f : kFaces)
            Triangle(first + f[0], first + f[1], first + f[2]), Triangle(first + f[0], first + f[2], first + f[3]);
    }
    // A barrel along z, open at its muzzle.
    void Barrel(float radius, float from, float to, int bone) {
        constexpr int kRound = 14;
        const int first = Next();
        for (int i = 0; i < kRound; ++i)
            for (const float z : {from, to})
                Vertex(radius * std::cos(i * 6.2831853f / kRound), radius * std::sin(i * 6.2831853f / kRound), z, {{bone, 255}});
        for (int i = 0; i < kRound; ++i) {
            const int a = first + 2 * i, b = first + 2 * ((i + 1) % kRound);
            Triangle(a, b, a + 1), Triangle(a + 1, b, b + 1);
        }
        for (int i = 1; i + 1 < kRound; ++i)
            Triangle(first, first + 2 * i, first + 2 * i + 2);
    }
};
void PutBone(std::vector<uint8_t>& palette, int bone, float turn, float x, float y, float z) {
    const float c = std::cos(turn), s = std::sin(turn), m[12] = {c, 0, s, x, 0, 1, 0, y, -s, 0, c, z};
    std::memcpy(palette.data() + 48 * static_cast<size_t>(bone), m, 48);
}

// Two draws: a body, a barrel open in front, a block on a bone of its own and one left out; then a stock with a palette of its own, hung from the block's
// bone, its vertices some way into its buffer.
MadeUp Gun(const char* name, float cell, float size) {
    MadeUp g;
    Builder one, two;
    const float body[2][3] = {{-0.02f * size, -0.03f * size, -0.06f * size}, {0.02f * size, 0.04f * size, 0.10f * size}};
    const float block[2][3] = {{-0.01f * size, 0.03f * size, 0.0f}, {0.015f * size, 0.06f * size, 0.05f * size}};
    const float out[2][3] = {{-0.01f * size, -0.20f * size, 0.02f * size}, {0.01f * size, -0.03f * size, 0.05f * size}};
    const float stock[2][3] = {{-0.012f * size, -0.05f * size, -0.21f * size}, {0.012f * size, 0.01f * size, -0.05f * size}};
    one.Box(body[0], body[1], 0, 1);
    one.Barrel(0.012f * size, 0.08f * size, 0.30f * size, 0);
    one.Box(block[0], block[1], 1, 0);
    one.Box(out[0], out[1], 2, 2);
    two.Box(stock[0], stock[1], 1, 1);
    shapemake::CapturedDraw a, b;
    a.stride = b.stride = shaperecipes::kStride;
    a.count = static_cast<uint32_t>(one.ib.size() / 2), a.ib = one.ib, a.vb = one.vb;
    a.bones.resize(48 * 3);
    PutBone(a.bones, 0, 0.4f, 1.0f, 1.5f, -2.0f), PutBone(a.bones, 1, 0.43f, 1.003f, 1.51f, -2.0f), PutBone(a.bones, 2, 0.4f, 1.0f, 1.5f, -2.0f);
    b.start = 9, b.count = static_cast<uint32_t>(two.ib.size() / 2), b.vbOffset = 144;
    b.ib.assign(18, 0), b.ib.insert(b.ib.end(), two.ib.begin(), two.ib.end());
    b.vb.assign(144, 0xCD), b.vb.insert(b.vb.end(), two.vb.begin(), two.vb.end());
    b.bones.resize(48 * 2);
    PutBone(b.bones, 0, 0.0f, 0.0f, 0.0f, 0.0f), PutBone(b.bones, 1, -1.1f, -3.0f, 0.2f, 4.0f);
    g.recipe.name = name, g.recipe.frameBone = 0, g.recipe.leaveOut = "2", g.recipe.drawCount = 2, g.recipe.cell = cell;
    g.recipe.draws[0].count = a.count, g.recipe.draws[0].bones = 3;
    g.recipe.draws[1].count = b.count, g.recipe.draws[1].start = b.start, g.recipe.draws[1].ownBone = 1, g.recipe.draws[1].firstBone = 1, g.recipe.draws[1].bones = 2;
    g.capture.draws = {a, b};
    return g;
}

// The file as the program makes it: the dump written, read back by tools/meshdump.h, its solid and its field, one value a cell (tools/gunshape.cpp's main).
std::vector<uint8_t> TheProgramsWay(const std::wstring& dir, const MadeUp& g) {
    for (const shapemake::CapturedDraw& d : g.capture.draws) {
        const std::wstring prefix = dir + Wide(shaperecipes::FilePrefix(Draw{d.count, d.start}));
        const std::string text = "draw 1 1 0 topology 4\nib format 57 offset 0 size 1 saved\nvb 0 stride 48 offset " + std::to_string(d.vbOffset) + " size 1 saved\n";
        Write(prefix + L"dump.txt", text.data(), text.size()), Write(prefix + L"ib.bin", d.ib.data(), d.ib.size());
        Write(prefix + L"vb0.bin", d.vb.data(), d.vb.size()), Write(prefix + L"bones.bin", d.bones.data(), d.bones.size());
    }
    const std::string folder = std::filesystem::path(dir.substr(0, dir.size() - 1)).string();
    const Recipe& r = g.recipe;
    const auto whole = [](uint32_t v) { return static_cast<int>(v); };
    const Draw &a = r.draws[0], &b = r.draws[1];
    meshdump::Mesh gun;
    if (!meshdump::LoadDraw(folder, whole(a.count), r.frameBone, {2}, gun, -1, 0, whole(a.start)) ||
        !meshdump::AddDraw(folder, whole(b.count), whole(b.start), b.ownBone, whole(a.count), whole(a.start), r.frameBone, b.firstBone, gun))
        return {};
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}, from[3], to[3];
    for (int v : gun.tris)
        for (int k = 0; k < 3; ++k)
            lo[k] = std::min(lo[k], gun.pos[v * 3 + k]), hi[k] = std::max(hi[k], gun.pos[v * 3 + k]);
    for (int k = 0; k < 3; ++k)
        from[k] = lo[k] - 0.05f, to[k] = hi[k] + 0.05f;
    meshdump::Solid solid;
    solid.Build(gun, from, to, r.cell > 0.0035f ? 0.6f * r.cell : 0.002f, -1);
    const std::vector<float> field = meshdump::DistanceField(solid);
    int n[3];
    for (int k = 0; k < 3; ++k)
        n[k] = static_cast<int>(std::floor((to[k] - from[k]) / r.cell)) + 1;
    std::vector<uint8_t> file(36);
    const int32_t version = 2;
    std::memcpy(&file[0], "GSDF", 4), std::memcpy(&file[4], &version, 4), std::memcpy(&file[8], n, 12), std::memcpy(&file[20], from, 12), std::memcpy(&file[32], &r.cell, 4);
    for (int z = 0; z < n[2]; ++z)
        for (int y = 0; y < n[1]; ++y)
            for (int x = 0; x < n[0]; ++x) {
                const float p[3] = {from[0] + x * r.cell, from[1] + y * r.cell, from[2] + z * r.cell};
                int vx, vy, vz;
                float d = 0.05f;
                if (solid.Cell(p, vx, vy, vz))
                    d = field[solid.At(vx, vy, vz)];
                const auto v = static_cast<uint16_t>(static_cast<int16_t>(std::clamp(std::lround(d * 10000.0f), -32767l, 32767l)));
                file.push_back(static_cast<uint8_t>(v & 255)), file.push_back(static_cast<uint8_t>(v >> 8));
            }
    return file;
}

// A Host that counts, has no more after so many takes, or stops after so many pauses.
struct Counted {
    size_t held = 0, most = 0;
    int takes = 0, pauses = 0, takesLeft = 1 << 30, pausesLeft = 1 << 30;
    static void* Take(void* self, size_t bytes) {
        Counted& c = *static_cast<Counted*>(self);
        ++c.takes;
        if (c.takesLeft-- <= 0)
            return nullptr;
        c.held += bytes, c.most = std::max(c.most, c.held);
        return std::calloc(1, bytes);
    }
    static void Give(void* self, void* at, size_t bytes) {
        static_cast<Counted*>(self)->held -= bytes;
        std::free(at);
    }
    static bool Pause(void* self) {
        Counted& c = *static_cast<Counted*>(self);
        ++c.pauses;
        return c.pausesLeft-- > 0;
    }
    shapecut::Host host{Take, Give, Pause, this};
};

void Test(const std::wstring& dir, const std::wstring& source) {
    // c1
    MadeUp fine = Gun("madeupfine", 0.003f, 1.0f), coarse = Gun("madeupcoarse", 0.005f, 2.0f), small = Gun("madeupsmall", 0.005f, 0.5f);
    std::vector<uint8_t> whole;  // (the fine one's file)
    for (MadeUp* g : {&fine, &coarse, &small}) {
        const std::vector<uint8_t> program = TheProgramsWay(dir, *g);
        if (program.empty()) {
            Check(false, "c1 the program's way reads the made-up gun");
            return;
        }
        std::memcpy(g->recipe.cells, &program[8], 12);
        // (The small one as the mod makes it, at the lowest priority: on a PC whose processor is full that takes its time.)
        const int before = g_idleNews.load();
        Counted plain;
        const shapemake::Result made = shapemake::Make(g->recipe, g->capture, dir, g == &small ? nullptr : &plain.host);
        const std::vector<uint8_t> own = ReadAll(dir + Wide(g->recipe.name) + L".bin");
        Check(made.ok && own == program, "c1 two draws, %.0f mm cells, %d x %d x %d of them: byte for byte the program's (%zu bytes)%s%s", static_cast<double>(g->recipe.cell) * 1000.0,
              g->recipe.cells[0], g->recipe.cells[1], g->recipe.cells[2], program.size(), made.ok ? "" : ": ", made.ok ? "" : made.line.c_str());
        if (g == &small)
            Check(g_idleNews.load() == before, "c1 ... at the lowest priority, nothing taken from the heap there (%d), %.2f s of work", g_idleNews.load() - before, made.seconds);
        int air = 0, inside = 0;
        for (size_t i = 36; i + 1 < own.size(); i += 2)
            (own[i + 1] & 0x80 ? inside : air) += 1;
        Check(inside > 100 && air > inside, "c1 ... %d cells in the gun, %d of air", inside, air);
        if (g == &fine)
            whole = own;
    }
    // c2
    const std::wstring bin = dir + Wide(small.recipe.name) + L".bin";
    const auto nothing = [&](const shapemake::Result& made, const char* word) {
        return !made.ok && made.line.find(word) != std::string::npos && made.line.find('\n') == std::string::npos && !Exists(bin) && !AnyTmp(dir);
    };
    DeleteFileW(bin.c_str());
    Counted all;
    const shapemake::Result once = shapemake::Make(small.recipe, small.capture, dir, &all.host);
    const std::vector<uint8_t> right = ReadAll(bin);
    Check(once.ok && all.held == 0 && all.takes > 2 && all.pauses > 20, "c2 its memory: %d pieces, %.1f MB the most, all given back; %d pauses", all.takes, all.most / 1048576.0, all.pauses);
    DeleteFileW(bin.c_str());
    int wrong = 0, tried = 0;
    for (int n = 0; n < all.takes; ++n, ++tried) {
        Counted c;
        c.takesLeft = n;
        const shapemake::Result made = shapemake::Make(small.recipe, small.capture, dir, &c.host);
        wrong += !(nothing(made, "no memory left") && made.later && c.held == 0);
    }
    Check(wrong == 0, "c2 no memory left at each of its %d takes: said, for later, all given back, no file (%d wrong)", tried, wrong);
    wrong = tried = 0;
    for (int n = 0; n < all.pauses; n += 1 + all.pauses / 40, ++tried) {
        Counted c;
        c.pausesLeft = n;
        const shapemake::Result made = shapemake::Make(small.recipe, small.capture, dir, &c.host);
        wrong += !(nothing(made, "stopped") && !made.later && c.held == 0 && c.pauses == n + 1);
    }
    Check(wrong == 0, "c2 stopped at %d of its pauses: at once, all given back, no file (%d wrong)", tried, wrong);
    // c3
    {
        const shapemake::Result made = shapemake::Make(small.recipe, small.capture, dir, nullptr, 200u << 20);
        Check(nothing(made, "tried again later") && made.later, "c3 200 MB left: not begun: %s", made.line.c_str());
        const shapemake::Result roomy = shapemake::Make(small.recipe, small.capture, dir, nullptr, 300u << 20);
        Check(roomy.ok && ReadAll(bin) == right, "c3 300 MB left: made, the same");
        DeleteFileW(bin.c_str());
    }
    // c4
    {
        const std::wstring big = dir + Wide(fine.recipe.name) + L".bin";
        DeleteFileW(big.c_str());
        struct Run {
            const MadeUp* gun;
            const std::wstring* dir;
        } run{&fine, &dir};
        const HANDLE thread = CreateThread(
            nullptr, 0,
            [](void* p) -> DWORD {
                const Run& r = *static_cast<const Run*>(p);
                while (shapemake::Make(r.gun->recipe, r.gun->capture, *r.dir).ok) {  // (again and again: ended in the middle of one)
                }
                return 1;
            },
            &run, 0, nullptr);
        const ULONGLONG from = GetTickCount64();
        while (GetThreadPriority(thread) >= THREAD_PRIORITY_BELOW_NORMAL && GetTickCount64() - from < 20000)
            Sleep(1);
        const bool making = GetThreadPriority(thread) < THREAD_PRIORITY_BELOW_NORMAL;
#pragma warning(suppress : 6258)
        TerminateThread(thread, 0);
        const bool ended = WaitForSingleObject(thread, 5000) == WAIT_OBJECT_0;
        CloseHandle(thread);
        std::vector<std::string> after;
        for (int i = 0; i < 1000; ++i)
            after.push_back(std::string(static_cast<size_t>(i), 'x'));
        Check(making && ended && HeapValidate(GetProcessHeap(), 0, nullptr) && !AnyTmp(dir) && (!Exists(big) || ReadAll(big) == whole),
              "c4 ended in the middle of it as the game's end does: gone at once, no half a file, the heap whole");
        DeleteFileW(big.c_str());
    }
    // c5
    {
        std::mt19937 dice(1222);
        int made = 0, refused = 0, faults = 0, left = 0;
        for (int i = 0; i < 300; ++i) {
            MadeUp g = small;
            for (shapemake::CapturedDraw& d : g.capture.draws)
                for (std::vector<uint8_t>* bytes : {&d.ib, &d.vb, &d.bones}) {
                    const int kind = static_cast<int>(dice() % 12);
                    if (kind == 0)
                        bytes->resize(dice() % bytes->size());
                    else if (kind < 4)
                        for (int k = 1 + static_cast<int>(dice() % 6); k > 0; --k)
                            (*bytes)[dice() % bytes->size()] = static_cast<uint8_t>(dice());
                }
            if (dice() % 20 == 0)
                g.recipe.draws[dice() % 2].start = dice();
            if (dice() % 20 == 0)
                g.recipe.draws[1].firstBone = static_cast<int>(dice() % 9) - 3;
            Counted c;
            const shapemake::Result r = shapemake::Make(g.recipe, g.capture, dir, &c.host);
            (r.ok ? made : refused) += 1;
            faults += r.line.find("a fault") != std::string::npos;
            left += c.held != 0 || AnyTmp(dir) || (!r.ok && Exists(bin));
            DeleteFileW(bin.c_str());
        }
        Check(faults == 0 && left == 0 && made > 20 && refused > 20, "c5 300 damaged meshes: %d made, %d refused with a reason, %d faults, %d left something behind", made, refused, faults, left);
    }
    // c6
    {
        int sources = 0;
        std::string starts;
        for (const wchar_t* kind : {L"*.cpp", L"*.h"}) {
            WIN32_FIND_DATAW found;
            const HANDLE h = FindFirstFileW((source + kind).c_str(), &found);
            if (h == INVALID_HANDLE_VALUE)
                continue;
            do {
                const std::vector<uint8_t> bytes = ReadAll(source + found.cFileName);
                const std::string text(bytes.begin(), bytes.end());
                ++sources;
                for (const char* call : {"CreateProcess", "ShellExecute", "WinExec(", "_wsystem(", "_wspawn", "_spawn", "std::system(", "_popen(", "_wpopen("})
                    if (text.find(call) != std::string::npos)
                        starts += " " + std::filesystem::path(found.cFileName).string() + ": " + call;
            } while (FindNextFileW(h, &found));
            FindClose(h);
        }
        if (sources < 100)
            std::printf("  (c6 not checked: the mod's sources aren't in ..\\src)\n");
        else
            Check(starts.empty(), "c6 none of the mod's %d sources starts a program%s", sources, starts.c_str());
    }
}

// What the making costs a game drawing beside it: four threads with 9 ms of work each a frame (a walk through 24 MB of memory each and sums), a frame every
// 13.9 ms; their frames' times without the making and with it.
void Cost(const std::wstring& dir, const std::wstring& dumps) {
    const Recipe& r = *shaperecipes::Find("m249");
    shapemake::CapturedDraw d;
    const std::wstring name = dumps + L"\\" + Wide(shaperecipes::FilePrefix(r.draws[0]));
    d.count = r.draws[0].count, d.start = r.draws[0].start, d.vbOffset = r.draws[0].vbOffset;
    d.ib = ReadAll(name + L"ib.bin"), d.vb = ReadAll(name + L"vb0.bin"), d.bones = ReadAll(name + L"bones.bin");
    shapemake::Capture capture;
    capture.draws.push_back(d);
    LARGE_INTEGER per;
    QueryPerformanceFrequency(&per);
    const auto now = [&] {
        LARGE_INTEGER t;
        QueryPerformanceCounter(&t);
        return static_cast<double>(t.QuadPart) * 1000.0 / static_cast<double>(per.QuadPart);
    };
    constexpr int kThreads = 4;
    std::vector<std::vector<uint32_t>> memory(kThreads, std::vector<uint32_t>(6u << 20, 1u));
    std::atomic<uint32_t> sink{0};
    const auto work = [&](int t, int n) {
        uint32_t i = static_cast<uint32_t>(t) * 7919u, sum = 0;
        const std::vector<uint32_t>& m = memory[static_cast<size_t>(t)];
        for (int k = 0; k < n; ++k) {
            i = i * 1664525u + 1013904223u;
            sum += m[(i >> 8) % m.size()] + (sum >> 3) * 5u;
        }
        sink += sum;
    };
    int rounds = 0;
    for (const double from = now(); now() - from < 200.0; rounds += 10000)
        work(0, 10000);
    rounds = static_cast<int>(rounds * 9.0 / 200.0);
    const auto frames = [&](const char* what, int count) {
        std::vector<double> took;
        for (int f = 0; f < count; ++f) {
            const double from = now();
            std::vector<std::thread> threads;
            for (int t = 1; t < kThreads; ++t)
                threads.emplace_back(work, t, rounds);
            work(0, rounds);
            for (std::thread& t : threads)
                t.join();
            took.push_back(now() - from);
            if (took.back() < 13.9)
                Sleep(static_cast<DWORD>(13.9 - took.back()));
        }
        std::sort(took.begin(), took.end());
        double sum = 0.0;
        for (double v : took)
            sum += v;
        std::printf("%s %d frames: %.2f ms on average, %.2f the middle one, %.2f the 95th of a hundred, %.2f the 99th, %.2f the longest\n", what, count, sum / count,
                    took[took.size() / 2], took[took.size() * 95 / 100], took[took.size() * 99 / 100], took.back());
    };
    for (int round = 0; round < 3; ++round) {
        frames("without it:", 400);
        std::atomic<bool> stop{false};
        int made = 0;
        double seconds = 0.0;
        std::thread maker([&] {
            while (!stop) {
                const shapemake::Result one = shapemake::Make(r, capture, dir);
                if (!one.ok) {
                    std::printf("%s\n", one.line.c_str());
                    return;
                }
                ++made, seconds = one.seconds;
            }
        });
        const double from = now();
        frames("with it:   ", 400);
        stop = true;
        maker.join();
        std::printf("            (the M249's shape made %d times in %.1f s, %.2f s of work each)\n", made, (now() - from) / 1000.0, seconds);
    }
}

}  // namespace

int wmain(int argc, wchar_t** argv) {
    std::setvbuf(stdout, nullptr, _IONBF, 0);
    wchar_t path[MAX_PATH];
    GetModuleFileNameW(nullptr, path, MAX_PATH);
    std::wstring own = path;
    own.resize(own.find_last_of(L'\\') + 1);
    const std::wstring dir = own + L"shapecuttest_work_" + std::to_wstring(GetCurrentProcessId()) + L"\\";
    std::error_code error;
    std::filesystem::create_directory(dir, error);
    if (argc > 2 && !wcscmp(argv[1], L"cost"))
        Cost(dir, argv[2]);
    else
        Test(dir, own + L"..\\src\\");
    std::filesystem::remove_all(dir, error);
    std::printf("%d of %d checks failed\n", g_failed, g_checked);
    return g_failed;
}
