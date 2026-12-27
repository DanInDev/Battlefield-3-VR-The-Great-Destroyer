// Each eye its own answer to whether a lamp is seen: src/ownglowrun.cpp itself (taken in whole), with the game's lamps, its asking (0178B990) and reading (0178BFD0) as read, the
// graphics card's delay, MinHook and the time played here.
//   a  a lamp the right eye alone sees, the card's answers one to seven half pictures late: the game's own way draws it in the left eye and drops it in the right (the fault); with the
//      hooks it's never in the left and always in the right
//   b  seen by both from one picture on, and by neither again: both eyes in the same picture, at most a picture later than the game's own way (three with the card three pictures late)
//   c  one eye's picture no longer made, and made again: no question left blocks the ring, the other's answers go on
//   d  the scope's picture between them: three answers, each its own
//   e  off: the game's own numbers to the last bit; off and on while it runs
//   f  another lamp at the same place in memory: nothing of the old one's; g  whatever stood in the free bytes before: the same
//   h  the hooks: made once in either build, said once (for the flares' shape alone too, flareshape.h); not where the code isn't as read (said once, after 10 s), nor in a build not known, nor with the word off;
//      a table not as read: the game's own way from then on, said once
//   i  the two functions in both builds' images (SKIP without them): their hashes, and who calls them
//   k  the two places inside the reading (flareshape.h): what the hooks there do to the light's place and to nothing else, and with nothing to count from: nothing; their bytes in both images
//   j  the sources: the word read with a file and without one, the frame, the DLL's list
// Usage: ownglowtest (j from the project's folder). The exit code is the number of failed checks.

#include <windows.h>

ULONGLONG g_ticks = 1000;
#define GetTickCount64() g_ticks
#include "../src/ownglowrun.cpp"
#include "../src/flareshaperun.cpp"
#undef GetTickCount64

#include <cstdarg>
#include <cstdio>
#include <fstream>
#include <memory>
#include <string>
#include <vector>

// ---- What the hooks' file asks of the rest of the mod ----
namespace scopeview {
std::atomic<bool> g_drawing{false};
}
int g_pictures = 0;  // the eyes' pictures counted so far
namespace overlay {
int EyePicturesSoFar() { return g_pictures; }
}  // namespace overlay
namespace lensfitrun {
bool g_whole = false;  // (the flares' ghosts are flareshapetest's)
bool WholeAhead() { return g_whole; }
}  // namespace lensfitrun
std::vector<std::string> g_log;
void Log(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_log.push_back(line);
}
const std::vector<uint8_t>* g_image = nullptr;  // what stands in memory from 00400000 on
bool g_changed = false;                         // ... with a byte of each function another
namespace camera {
bool SafeRead(uintptr_t address, void* out, size_t size) {
    if (!g_image || address < 0x400000 || address - 0x400000 + size > g_image->size())
        return false;
    std::memcpy(out, g_image->data() + (address - 0x400000), size);
    if (g_changed)
        static_cast<uint8_t*>(out)[size / 2] ^= 1;
    return true;
}
}  // namespace camera
std::vector<uintptr_t> g_made, g_enabled;
MH_STATUS WINAPI MH_CreateHook(LPVOID target, LPVOID, LPVOID*) {
    g_made.push_back(reinterpret_cast<uintptr_t>(target));
    return MH_OK;
}
MH_STATUS WINAPI MH_EnableHook(LPVOID target) {
    g_enabled.push_back(reinterpret_cast<uintptr_t>(target));
    return MH_OK;
}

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

// ---- The game ----
struct Asked {
    int at = -1000;        // the half picture it was asked in
    uint32_t samples = 0;
};
struct Lamp0 {
    alignas(16) uint8_t bytes[0x640] = {};
    float seen[3] = {};    // the part of it each eye sees
    bool inView[3] = {true, true, true};
    Asked asked[4];
    float drawn[3] = {};   // ... and what was drawn of it in each, this picture
};
struct Game {
    std::vector<std::unique_ptr<Lamp0>> lamps;
    uint8_t drawer[0x1010] = {};
    std::vector<uint8_t*> buckets = std::vector<uint8_t*>(8, nullptr);
    int half = 0;          // half pictures gone by
    int late = 2;          // ... an answer comes after so many
    Game() {
        buckets.push_back(reinterpret_cast<uint8_t*>(~uintptr_t{0}));  // (the table's end)
        *reinterpret_cast<uint8_t***>(drawer + 0xFE4) = buckets.data();
        *reinterpret_cast<uint32_t*>(drawer + 0xFE8) = 8;
    }
    Lamp0& Add(uint32_t key, uint8_t kind = 1, uint8_t rubbish = 0) {
        lamps.push_back(std::make_unique<Lamp0>());
        Lamp0& l = *lamps.back();
        Fill(l, key, kind, rubbish);
        uint8_t*& bucket = buckets[key % 8];
        *reinterpret_cast<uint8_t**>(l.bytes + 0x620) = bucket;
        bucket = l.bytes;
        return l;
    }
    static void Fill(Lamp0& l, uint32_t key, uint8_t kind, uint8_t rubbish) {
        std::memcpy(l.bytes, &key, 4);
        l.bytes[0x610] = kind;
        *reinterpret_cast<uint32_t*>(l.bytes + 0x40) = 0;
        *reinterpret_cast<float*>(l.bytes + 0x74) = 0.0f;
        for (int i = 0; i < 4; ++i) {
            uint8_t* q = l.bytes + 0x10 + 12 * i;
            *reinterpret_cast<uint32_t*>(q) = 100 + i;  // (the query: not nothing)
            *reinterpret_cast<uint32_t*>(q + 4) = 0;
            q[8] = 0, q[9] = rubbish, q[10] = static_cast<uint8_t>(rubbish * 3), q[11] = static_cast<uint8_t>(rubbish * 7);
        }
    }
    Lamp0& Of(uint8_t* bytes) {
        for (auto& l : lamps)
            if (l->bytes == bytes)
                return *l;
        std::printf("a lamp not made\n");
        std::exit(99);
    }
    template <typename F>
    void Each(F&& f) {
        for (uint8_t* b : buckets)
            for (uint8_t* l = b; l && l != buckets.back(); l = *reinterpret_cast<uint8_t**>(l + 0x620))
                f(Of(l), l);
    }
};
Game* g_game = nullptr;
int g_eye = 0;      // whose picture it is, the game's own knowledge
void __fastcall GameAsk(uint8_t*, void*, void*) {
    g_game->Each([](Lamp0& lamp, uint8_t* l) {
        uint32_t& at = *reinterpret_cast<uint32_t*>(l + 0x40);
        uint8_t* q = l + 0x10 + 12 * at;
        if (q[8])
            return;
        l[0x44] = !lamp.inView[g_eye];
        if (l[0x44]) {
            l[0x45] = 0;
            return;
        }
        l[0x45] = 1;
        *reinterpret_cast<uint32_t*>(q + 4) = 1000;
        lamp.asked[at] = Asked{g_game->half, static_cast<uint32_t>(lamp.seen[g_eye] * 1000.0f + 0.5f)};
        q[8] = 1;
        at = (at + 1) & 3;
    });
}
void __fastcall GameRead(uint8_t*, void*, void*, uint32_t kind, float) {
    g_game->Each([kind](Lamp0& lamp, uint8_t* l) {
        if (l[0x610] != static_cast<uint8_t>(kind))
            return;
        float& part = *reinterpret_cast<float*>(l + 0x74);
        for (int i = 0; i < 4; ++i) {
            const uint32_t at = (*reinterpret_cast<uint32_t*>(l + 0x40) + i) & 3;
            uint8_t* q = l + 0x10 + 12 * at;
            if (!q[8] || !*reinterpret_cast<uint32_t*>(q) || g_game->half - lamp.asked[at].at < g_game->late)
                continue;
            const float v = static_cast<float>(static_cast<double>(lamp.asked[at].samples) / *reinterpret_cast<uint32_t*>(q + 4));
            part = v < 1.0f ? v : 1.0f;
            q[8] = 0;
        }
        lamp.drawn[g_eye] = l[0x45] ? part : 0.0f;
    });
}

// ---- A run: the pictures one after another ----
bool g_hooked = true;
int g_views8[3][3];  // the views' objects: another for each picture in turn, as the game's own
int g_picture = 0;
bool g_countEarly = false;  // the eye's picture counted before its lamps are read
void View(int eye) {
    g_eye = eye;
    scopeview::g_drawing.store(eye == 2);
    void* view = &g_views8[eye][g_picture % 3];
    g_pictures = eye == 1 ? 1 : 0;
    g_hooked ? ownglow::AskHook(g_game->drawer, nullptr, view) : GameAsk(g_game->drawer, nullptr, view);
    if (g_countEarly && eye < 2)
        ++g_pictures;
    for (uint32_t kind : {1u, 0u})
        g_hooked ? ownglow::ReadHook(g_game->drawer, nullptr, view, kind, 0.5f) : GameRead(g_game->drawer, nullptr, view, kind, 0.5f);
    scopeview::g_drawing.store(false);
}
void Picture(bool left = true, bool right = true, bool scope = false) {
    g_pictures = 0;
    ++g_picture;
    if (g_hooked)
        ownglow::OnFrame();
    if (scope)
        View(2);
    if (left)
        View(0);
    ++g_game->half;
    if (right)
        View(1);
    ++g_game->half;
}
void Start(Game& game, bool on = true) {
    g_game = &game;
    g_log.clear();
    g_picture = 0;
    ownglow::g_book = ownglow::Book{};
    ownglow::g_broken = false, ownglow::g_saidSums = false;
    for (auto& v : ownglow::g_views)
        v = {};
    ownglow::g_ask = &GameAsk, ownglow::g_read = &GameRead;
    ownglow::g_on.store(on), ownglow::g_live.store(true);
    g_countEarly = false;
}

// ---- a ----
void OneAlone() {
    int wrongLeft = 0, wrongRight = 0, oldLeft = 0, oldRight = 0, worstFirst = 0, edgeOld = 0, edgeWrong = 0;
    char per[256] = "";
    for (int early = 0; early < 2; ++early)
        for (int late = 1; late <= 7; ++late)
            for (int hooked = 0; hooked < 2; ++hooked) {
                Game game;
                game.late = late;
                Lamp0& lamp = game.Add(17);
                Lamp0& other = game.Add(9, 0);  // (another kind, read by the second call, and in the next bucket)
                Lamp0& edge = game.Add(33);      // (at the picture's edge: in the left eye's alone)
                edge.seen[0] = edge.seen[1] = 1.0f, edge.inView[1] = false;
                lamp.seen[1] = 1.0f, other.seen[0] = 0.6f;
                Start(game);
                g_countEarly = early != 0;
                g_hooked = hooked != 0;
                int left = 0, right = 0, first = -1;
                for (int i = 0; i < 240; ++i) {
                    Picture();
                    if (first < 0 && lamp.drawn[1] > 0.99f && other.drawn[0] > 0.59f)
                        first = i;
                    if (i < 40)
                        continue;
                    left += lamp.drawn[0] > 0.0f, right += lamp.drawn[1] < 0.99f;
                    left += other.drawn[1] > 0.0f, right += other.drawn[0] < 0.59f;
                    (hooked ? edgeWrong : edgeOld) += (edge.drawn[0] < 0.99f) + (edge.drawn[1] > 0.0f);
                }
                if (hooked)
                    wrongLeft += left, wrongRight += right, worstFirst = first < 0 ? 999 : std::max(worstFirst, first);
                else {
                    oldLeft += left > 0, oldRight += right > 0;
                    if (!early)
                        std::snprintf(per + std::strlen(per), sizeof(per) - std::strlen(per), " %d+%d", left, right);
                }
            }
    g_hooked = true;
    Report("a1", "a lamp one eye alone sees, the answers 1 to 7 half pictures late, the game's own way: in the eye that can't see it, or missing in the one that can (the fault)", oldLeft >= 8 && oldRight >= 8,
           "with %d and %d of 14 delays; wrong pictures of 2 x 200 by delay:%s", oldLeft, oldRight, per);
    Report("a2", "... each eye by its own answers: never in the one, always in the other", wrongLeft == 0 && wrongRight == 0 && worstFirst <= 8, "%d and %d wrong pictures of 5600; there after %d pictures at the most",
           wrongLeft, wrongRight, worstFirst);
    Report("a3", "a lamp at the picture's edge, in one eye's picture alone: drawn in that eye in every picture, whatever the delay", edgeWrong == 0, "%d wrong of 2800 (the game's own way: %d)", edgeWrong, edgeOld);
}

// ---- b ----
void BothAtOnce() {
    int most = 0, later[2] = {}, never = 0;  // (later: with the card up to two pictures late, and with it three)
    char per[256] = "";
    for (int late = 1; late <= 6; ++late) {
        int came[2][2] = {}, went[2][2] = {};
        for (int hooked = 0; hooked < 2; ++hooked) {
            Game game;
            game.late = late;
            Lamp0& lamp = game.Add(3);
            Start(game);
            g_hooked = hooked != 0;
            for (int i = 0; i < 40; ++i)
                Picture();
            lamp.seen[0] = lamp.seen[1] = 1.0f;
            for (int e = 0; e < 2; ++e)
                came[hooked][e] = went[hooked][e] = -1;
            for (int i = 0; i < 30; ++i) {
                Picture();
                for (int e = 0; e < 2; ++e)
                    if (came[hooked][e] < 0 && lamp.drawn[e] > 0.5f)
                        came[hooked][e] = i;
            }
            lamp.seen[0] = lamp.seen[1] = 0.0f;
            for (int i = 0; i < 30; ++i) {
                Picture();
                for (int e = 0; e < 2; ++e)
                    if (went[hooked][e] < 0 && lamp.drawn[e] < 0.5f)
                        went[hooked][e] = i;
            }
            for (int e = 0; e < 2; ++e)
                never += came[hooked][e] < 0 || went[hooked][e] < 0;
        }
        most = std::max({most, std::abs(came[1][0] - came[1][1]), std::abs(went[1][0] - went[1][1])});
        for (int e = 0; e < 2; ++e)
            later[late > 4] = std::max({later[late > 4], came[1][e] - came[0][e], went[1][e] - went[0][e]});
        std::snprintf(per + std::strlen(per), sizeof(per) - std::strlen(per), " %d|%d (%d|%d) %d|%d (%d|%d);", came[1][0], came[1][1], came[0][0], came[0][1], went[1][0], went[1][1], went[0][0], went[0][1]);
    }
    g_hooked = true;
    Report("b1", "seen by both from one picture on, and gone again: both eyes in one picture, a picture after the game's own way at the most (three when the card is three late)",
           never == 0 && most == 0 && later[0] <= 1 && later[1] <= 3,
           "%d pictures apart, %d and %d later at the most, %d never; there and gone after (the game's own way) by delay:%s", most, later[0], later[1], never, per);
}

// ---- c, d ----
void OneViewAndThree() {
    int worst = 0;
    bool right = true;
    for (int late = 1; late <= 5; ++late) {
        Game game;
        game.late = late;
        Lamp0& lamp = game.Add(5);
        lamp.seen[0] = lamp.seen[1] = 1.0f;
        Start(game);
        for (int i = 0; i < 50; ++i)
            Picture();
        for (int i = 0; i < 100; ++i)
            Picture(true, false);  // (the right eye's picture no longer made)
        right &= lamp.drawn[0] > 0.99f;
        lamp.seen[0] = 0.0f;
        int gone = -1;
        for (int i = 0; i < 60 && gone < 0; ++i) {
            Picture(true, false);
            if (lamp.drawn[0] < 0.01f)
                gone = i;
        }
        worst = gone < 0 ? 999 : std::max(worst, gone);
        // ... at the very moment the questions of both are under way, then the left's alone, the change at once.
        lamp.seen[0] = 1.0f;
        for (int i = 0; i < 20; ++i)
            Picture();
        lamp.seen[0] = 0.0f, lamp.seen[1] = 0.0f;
        gone = -1;
        for (int i = 0; i < 60 && gone < 0; ++i) {
            Picture(true, false);
            if (lamp.drawn[0] < 0.01f)
                gone = i;
        }
        worst = gone < 0 ? 999 : std::max(worst, gone);
        for (int i = 0; i < 20; ++i)
            Picture();
        right &= lamp.drawn[1] < 0.01f;
    }
    Report("c1", "one eye's picture no longer made: the other's answers go on, and both are right again after", right && worst <= 14, "the change seen after %d pictures at the most",
           worst);
    int wrong = 0, lastWrong = -1;
    for (int late = 1; late <= 5; ++late) {
        Game game;
        game.late = late;
        Lamp0& lamp = game.Add(5);
        lamp.seen[0] = 1.0f, lamp.seen[1] = 0.0f, lamp.seen[2] = 0.5f;
        Start(game);
        for (int i = 0; i < 300; ++i) {
            Picture(true, true, i >= 100 && i < 200);
            if (i >= 60 && (lamp.drawn[0] < 0.99f || lamp.drawn[1] > 0.01f || (i >= 115 && i < 200 && std::fabs(lamp.drawn[2] - 0.5f) > 0.01f)))
                ++wrong, lastWrong = i;
        }
    }
    Report("d1", "the scope's picture besides for a while: each of the three by its own", wrong == 0, "%d wrong of 1200, the last at %d", wrong, lastWrong);
}

// ---- e, f, g ----
void OffAndOthers() {
    // Off: two games side by side, one through the hooks with the word off.
    int differ = 0;
    {
        Game a, b;
        a.late = b.late = 3;
        Lamp0 &la = a.Add(1), &lb = b.Add(1);
        Start(a, false);
        for (int i = 0; i < 200; ++i) {
            for (int e = 0; e < 2; ++e)
                la.seen[e] = lb.seen[e] = static_cast<float>((i * 7 + e * 13) % 10) / 9.0f;
            g_game = &a, g_hooked = true;
            ownglow::g_on.store(false);
            Picture();
            g_game = &b, g_hooked = false;
            Picture();
            g_hooked = true;
            differ += std::memcmp(la.bytes, lb.bytes, 0x620) != 0 || std::memcmp(la.drawn, lb.drawn, sizeof(la.drawn)) != 0;
        }
    }
    Report("e1", "the word off: the game's own numbers to the last bit", differ == 0, "%d of 200 pictures otherwise", differ);
    int wrong = 0;
    {
        Game game;
        game.late = 3;
        Lamp0& lamp = game.Add(1);
        lamp.seen[1] = 1.0f;
        Start(game);
        for (int i = 0; i < 400; ++i) {
            const bool on = (i / 50) % 2 == 0;
            ownglow::g_on.store(on);
            Picture();
            if (on && i % 50 >= 14)
                wrong += lamp.drawn[0] > 0.0f || lamp.drawn[1] < 0.99f;
        }
    }
    Report("e2", "off and on again while it runs, eight times: right within 14 pictures of each", wrong == 0, "%d wrong", wrong);
    bool fresh = true;
    {
        Game game;
        game.late = 4;
        Lamp0& lamp = game.Add(1);
        lamp.seen[0] = 1.0f, lamp.seen[1] = 0.0f;
        Start(game);
        for (int i = 0; i < 50; ++i)
            Picture();
        uint8_t* next = *reinterpret_cast<uint8_t**>(lamp.bytes + 0x620);
        Game::Fill(lamp, 9, 1, 0x5A);  // (another lamp made where that one was: its number, nothing asked yet, not seen)
        *reinterpret_cast<uint8_t**>(lamp.bytes + 0x620) = next;
        lamp.seen[0] = 0.0f;
        for (int i = 0; i < 20; ++i) {
            Picture();
            fresh &= lamp.drawn[0] == 0.0f && lamp.drawn[1] == 0.0f;
        }
        fresh &= ownglow::g_book.lamps.size() == 1;
        for (auto& b : game.buckets)
            if (b == lamp.bytes)
                b = nullptr;
        for (int i = 0; i < 1300; ++i)
            Picture();
        fresh &= ownglow::g_book.lamps.empty();
    }
    Report("f1", "another lamp where one was in memory: nothing of the old one's in it; one gone is forgotten", fresh, "%s", fresh ? "right" : "WRONG");
    int bad = 0;
    for (int rubbish = 0; rubbish < 256; rubbish += 5) {
        Game game;
        game.late = 3;
        Lamp0& lamp = game.Add(2, 1, static_cast<uint8_t>(rubbish));
        lamp.seen[1] = 1.0f;
        Start(game);
        for (int i = 0; i < 60; ++i) {
            Picture();
            if (i >= 12)
                bad += lamp.drawn[0] > 0.0f || lamp.drawn[1] < 0.99f;
        }
    }
    Report("g1", "whatever stood in the free bytes beside each question", bad == 0, "%d wrong pictures", bad);
}

// ---- h, i ----
std::vector<uint8_t> Image(const char* name) {
    for (const char* folder : {"build\\", "..\\build\\", "..\\..\\..\\build\\", "..\\..\\..\\..\\build\\"}) {
        std::ifstream f(std::string(folder) + name, std::ios::binary);
        if (f)
            return std::vector<uint8_t>(std::istreambuf_iterator<char>(f), {});
    }
    return {};
}
void Fresh(gamebuild::Build b) {
    gamebuild::Set(b);
    g_made.clear(), g_enabled.clear(), g_log.clear();
    ownglow::g_done = false, ownglow::g_live.store(false), ownglow::g_from = 0;
    ownglow::g_ask = nullptr, ownglow::g_read = nullptr;
    ownglow::g_on.store(true);
}
void Hooks() {
    const std::vector<uint8_t> old = Image("bf3_mem.exe"), now = Image("bf3_mem_20261210_update.exe");
    const std::vector<uint8_t>* images[] = {&old, &now};
    const gamebuild::Build builds[] = {gamebuild::kOriginal, gamebuild::kUpdate1210};
    for (int i = 0; i < 2; ++i) {
        const ownglow::Code& c = ownglow::kCode[i];
        if (images[i]->empty()) {
            std::printf("SKIP h%d, i%d: no image of that build here\n", i + 1, i + 1);
            g_skipped += 2;
            continue;
        }
        const std::vector<uint8_t>& m = *images[i];
        const uint64_t ask = ownglow::Fnv1a(m.data() + c.ask - 0x400000, c.askSize), read = ownglow::Fnv1a(m.data() + c.read - 0x400000, c.readSize);
        int asks = 0, reads = 0;
        for (size_t at = 0x1000; at + 5 < std::min<size_t>(m.size(), 0x1B00000); ++at)
            if (m[at] == 0xE8) {
                int32_t to;
                std::memcpy(&to, m.data() + at + 1, 4);
                const uint32_t target = static_cast<uint32_t>(0x400000 + at + 5 + to);
                asks += target == c.ask, reads += target == c.read;
            }
        char id[8];
        std::snprintf(id, sizeof(id), "i%d", i + 1);
        Report(id, "the two functions in the build's image: whole as read, ending as they do (one word to take away, and three), called once and twice",
               ask == c.askHash && read == c.readHash && !std::memcmp(m.data() + c.ask - 0x400000 + c.askSize - 3, "\xC2\x04\x00", 3) &&
                   !std::memcmp(m.data() + c.read - 0x400000 + c.readSize - 3, "\xC2\x0C\x00", 3) && asks == 1 && reads == 2,
               "%016llX %016llX; %d and %d calls", static_cast<unsigned long long>(ask), static_cast<unsigned long long>(read), asks, reads);
        g_image = &m;
        Fresh(builds[i]);
        for (int k = 0; k < 5; ++k)
            ownglow::OnFrame();
        const uint32_t from = c.read + flareshape::kFromAheadAt, back = c.read + flareshape::kBackAt;
        const bool made = g_made.size() == 4 && g_enabled.size() == 4 && g_enabled[0] == c.read && g_enabled[1] == c.ask && g_enabled[2] == back && g_enabled[3] == from && g_log.size() == 1;
        // The two places: the instructions as read, and no jump of the function's own into the middle of them.
        const uint8_t* const body = m.data() + c.read - 0x400000;
        int into = 0;
        for (uint32_t at = 0; at + 6 < c.readSize; ++at) {
            int32_t far32 = 0;
            uint32_t to[3] = {at + 2 + static_cast<int8_t>(body[at + 1]), 0, 0};
            std::memcpy(&far32, body + at + 1, 4), to[1] = at + 5 + far32;
            std::memcpy(&far32, body + at + 2, 4), to[2] = at + 6 + far32;
            const bool kinds[3] = {(body[at] & 0xF0) == 0x70 || body[at] == 0xEB, body[at] == 0xE9, body[at] == 0x0F && (body[at + 1] & 0xF0) == 0x80};
            for (int k = 0; k < 3; ++k)
                for (uint32_t place : {flareshape::kFromAheadAt, flareshape::kBackAt})
                    into += kinds[k] && to[k] > place && to[k] < place + 8;
        }
        std::snprintf(id, sizeof(id), "k%d", i + 3);
        Report(id, "the two places inside the reading: the instructions as read, nothing jumps into them",
               !std::memcmp(body + flareshape::kFromAheadAt, flareshape::kFromAheadCode, 8) && !std::memcmp(body + flareshape::kBackAt, flareshape::kBackCode, 8) && !into, "%d jumps into them", into);
        Fresh(builds[i]);
        g_changed = true;
        for (int k = 0; k < 30; ++k, g_ticks += 500)
            ownglow::OnFrame();
        const bool refused = g_made.empty() && g_log.size() == 1 && !ownglow::g_live.load();
        g_changed = false;
        Fresh(builds[1 - i]);  // (the other build's places in this image: not as read)
        for (int k = 0; k < 30; ++k, g_ticks += 500)
            ownglow::OnFrame();
        const bool other = g_made.empty() && g_log.size() == 1;
        Fresh(builds[i]);
        ownglow::g_on.store(false);
        for (int k = 0; k < 30; ++k, g_ticks += 500)
            ownglow::OnFrame();
        const bool off = g_made.empty() && g_log.empty();
        std::snprintf(id, sizeof(id), "h%d", i + 1);
        Report(id, "the hooks: both made once and said once, the reading's first; not with a byte changed (said once), nor at the other build's places, nor with the word off", made && refused && other && off,
               "made %d, refused %d, other's %d, off %d", made, refused, other, off);
    }
    if (!old.empty()) {
        g_image = &old;
        Fresh(gamebuild::kOriginal);
        ownglow::g_on.store(false), flareshape::g_shape.store(1);
        for (int k = 0; k < 5; ++k)
            ownglow::OnFrame();
        const bool made = g_made.size() == 4 && g_log.size() == 1 && g_log[0].find("ownglow 0") != std::string::npos && g_log[0].find("flareshape") != std::string::npos;
        flareshape::g_shape.store(0);
        Report("h4", "each eye's own answer off, the flares' size wanted (flareshape.h): the hooks made all the same, and said as what they are", made, "%d hooks, %d lines", static_cast<int>(g_made.size()),
               static_cast<int>(g_log.size()));
    }
    Fresh(gamebuild::kUnknown);
    for (int k = 0; k < 30; ++k, g_ticks += 500)
        ownglow::OnFrame();
    const bool none = g_made.empty();
    Fresh(gamebuild::kOriginal);
    // A table not as read: a bucket that points nowhere.
    Game game;
    Lamp0& lamp = game.Add(3);
    lamp.seen[0] = lamp.seen[1] = 1.0f;
    Start(game);
    for (int i = 0; i < 20; ++i)
        Picture();
    uint8_t* bad = reinterpret_cast<uint8_t*>(uintptr_t{0x10});
    std::vector<uint8_t*> broken(9, bad);
    *reinterpret_cast<uint8_t***>(game.drawer + 0xFE4) = broken.data();
    for (int i = 0; i < 20; ++i)
        Picture();
    Report("h3", "in a build not known: nothing; a table not as read: no fall, the game's own way from then on, said once", none && ownglow::g_broken && g_log.size() == 1 && lamp.drawn[0] > 0.99f,
           "%d lines", static_cast<int>(g_log.size()));
}

// ---- k ----
#if defined(_M_IX86)
// What stands at the two places in the game goes on here instead: the registers and the stack as they came, kept.
struct Regs {
    float x4[4], x5[4], x0[4], x1[4], x2[4], x3[4], x6[4], x7[4];
    uint32_t eax, ebx, ecx, edx, esi, edi;
};
alignas(16) Regs g_in, g_out;
alignas(16) float g_stack[2];
uint32_t g_flags[2];
__declspec(naked) void Kept() {
    __asm {
        movups xmmword ptr [g_out.x4], xmm4
        movups xmmword ptr [g_out.x5], xmm5
        movups xmmword ptr [g_out.x0], xmm0
        movups xmmword ptr [g_out.x1], xmm1
        movups xmmword ptr [g_out.x2], xmm2
        movups xmmword ptr [g_out.x3], xmm3
        movups xmmword ptr [g_out.x6], xmm6
        movups xmmword ptr [g_out.x7], xmm7
        mov dword ptr [g_out.eax], eax
        mov dword ptr [g_out.ebx], ebx
        mov dword ptr [g_out.ecx], ecx
        mov dword ptr [g_out.edx], edx
        mov dword ptr [g_out.esi], esi
        mov dword ptr [g_out.edi], edi
        pushfd
        pop dword ptr [g_flags + 4]
        fld dword ptr [esp + 40h]
        fstp dword ptr [g_stack]
        fld dword ptr [esp + 44h]
        fstp dword ptr [g_stack + 4]
        ret
    }
}
void* g_hook = nullptr;
__declspec(naked) void Through() {
    __asm {
        push ebx
        push esi
        push edi
        push ebp
        mov ebp, esp
        sub esp, 100h
        and esp, 0FFFFFFF0h
        mov eax, dword ptr [g_stack]
        mov dword ptr [esp + 3Ch], eax  // (40h once the call's own word is on the stack)
        mov eax, dword ptr [g_stack + 4]
        mov dword ptr [esp + 40h], eax
        movups xmm0, xmmword ptr [g_in.x0]
        movups xmm1, xmmword ptr [g_in.x1]
        movups xmm2, xmmword ptr [g_in.x2]
        movups xmm3, xmmword ptr [g_in.x3]
        movups xmm4, xmmword ptr [g_in.x4]
        movups xmm5, xmmword ptr [g_in.x5]
        movups xmm6, xmmword ptr [g_in.x6]
        movups xmm7, xmmword ptr [g_in.x7]
        mov eax, dword ptr [g_in.eax]
        mov ebx, dword ptr [g_in.ebx]
        mov ecx, dword ptr [g_in.ecx]
        mov edx, dword ptr [g_in.edx]
        mov esi, dword ptr [g_in.esi]
        mov edi, dword ptr [g_in.edi]
        cmp eax, ebx
        pushfd
        pop dword ptr [g_flags]
        call dword ptr [g_hook]
        mov esp, ebp
        pop ebp
        pop edi
        pop esi
        pop ebx
        ret
    }
}
void Places() {
    ownglow::g_fromAhead = ownglow::g_back = reinterpret_cast<void*>(&Kept);
    float* const all = reinterpret_cast<float*>(&g_in);
    for (int i = 0; i < 32; ++i)
        all[i] = 0.5f + 0.37f * i;
    g_in.eax = 11, g_in.ebx = 12, g_in.ecx = 13, g_in.edx = 14, g_in.esi = 15, g_in.edi = 16;
    const auto run = [](void* hook, float x, float y, float cx, float cy) {
        g_stack[0] = x, g_stack[1] = y;
        ownglow::g_ahead[0] = cx, ownglow::g_ahead[1] = cy;
        g_hook = hook;
        Through();
        ownglow::g_ahead[0] = ownglow::g_ahead[1] = 0.0f;
    };
    const auto others = [](bool places) {  // every register but the light's place
        const bool rest = !std::memcmp(g_in.x0, g_out.x0, sizeof(Regs) - 32) && ((g_flags[0] ^ g_flags[1]) & 0x8D5) == 0 && !std::memcmp(g_in.x4 + 1, g_out.x4 + 1, 12) && !std::memcmp(g_in.x5 + 1, g_out.x5 + 1, 12);
        return rest && (!places || (g_in.x4[0] == g_out.x4[0] && g_in.x5[0] == g_out.x5[0]));
    };
    void* const from = reinterpret_cast<void*>(&ownglow::FromAheadHook);
    void* const back = reinterpret_cast<void*>(&ownglow::BackHook);
    run(from, 0.75f, -0.5f, 0.165f, 0.193f);
    const bool taken = g_out.x4[0] == g_in.x4[0] - 0.165f && g_out.x5[0] == g_in.x5[0] - 0.193f && others(false) && g_stack[0] == 0.75f && g_stack[1] == -0.5f;
    run(back, 0.75f, -0.5f, 0.165f, 0.193f);
    const bool given = g_stack[0] == 0.75f + 0.165f && g_stack[1] == -0.5f + 0.193f && others(true);
    Report("k1", "at the first place the light's place loses straight ahead's, at the second it gets it back; every other register and flag as it came", taken && given, "%d %d: %.4f %.4f, %.4f %.4f", taken, given,
           g_out.x4[0], g_out.x5[0], g_stack[0], g_stack[1]);
    run(from, 0.1234567f, -0.7654321f, 0.0f, 0.0f);
    const bool same = others(true);
    run(back, 0.1234567f, -0.7654321f, 0.0f, 0.0f);
    Report("k2", "nothing to count from (a centred picture): the game's own numbers, bit for bit", same && others(true) && g_stack[0] == 0.1234567f && g_stack[1] == -0.7654321f, "%.7f %.7f", g_stack[0], g_stack[1]);
}
#else
void Places() {}
#endif

// ---- j ----
std::string Source(const char* path) {
    std::ifstream f(path, std::ios::binary);
    std::string s((std::istreambuf_iterator<char>(f)), {});
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
void Wiring() {
    const std::string skin = Source("src/skin.cpp"), runtime = Source("src/xr_runtime.cpp"), lists = Source("CMakeLists.txt");
    if (skin.empty() || runtime.empty() || lists.empty()) {
        std::printf("SKIP j1: not in the project's folder\n");
        ++g_skipped;
        return;
    }
    const bool words = skin.find("\n        ownglow::ReadWord(nullptr);") != std::string::npos && skin.find("\n    ownglow::ReadWord(text);") != std::string::npos;
    const bool frame = runtime.find("\n    ownglow::OnFrame();") != std::string::npos, list = lists.find("\n    src/ownglowrun.cpp\n") != std::string::npos;
    char text[] = "streamview 0\r\nownglow 1\r\ntips 0\r\n", off[] = "ownglow 0", none[] = "tips 0";
    ownglow::g_on.store(false);
    ownglow::ReadWord(text);
    const bool on = ownglow::g_on.load() && !std::strstr(text, "ownglow") && std::strstr(text, "streamview 0") && std::strstr(text, "tips 0");
    ownglow::ReadWord(off);
    const bool offRead = !ownglow::g_on.load();
    ownglow::g_on.store(!ownglow::kOnByDefault);
    ownglow::ReadWord(none);
    const bool without = ownglow::g_on.load() == ownglow::kOnByDefault;
    ownglow::g_on.store(!ownglow::kOnByDefault);
    ownglow::ReadWord(nullptr);
    Report("j1", "the word read with a file and without one, its line taken out; the frame's call; the DLL's list", words && frame && list && on && offRead && without && ownglow::g_on.load() == ownglow::kOnByDefault,
           "words %d frame %d list %d; on %d off %d without %d", words, frame, list, on, offRead, without);
}

}  // namespace

int main() {
    flareshape::g_shape.store(0), flareshape::g_white.store(1.0f), flareshape::g_lamp.store(1.0f);  // (the flares' own shape is flareshapetest's)
    OneAlone();
    BothAtOnce();
    OneViewAndThree();
    OffAndOthers();
    Hooks();
    Places();
    Wiring();
    std::printf("%d checks, %d failed, %d skipped\n", g_counted, g_failed, g_skipped);
    return g_failed;
}
