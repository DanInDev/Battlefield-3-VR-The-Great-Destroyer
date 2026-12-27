// Each eye its own answer to whether a lamp is seen, in the game: the hooks, the word and the lines. ownglow.h has the why and the rule.
#include "ownglow.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <mutex>

#include <MinHook.h>

#include "camera.h"
#include "flareshape.h"
#include "handleap.h"
#include "log.h"
#include "overlay.h"
#include "scopeview.h"
#include "togetherpolicy.h"

namespace ownglow {
namespace {

using AskFn = void(__fastcall*)(uint8_t* drawer, void*, void* view);
using ReadFn = void(__fastcall*)(uint8_t* drawer, void*, void* view, uint32_t kind, float third);
AskFn g_ask = nullptr;
ReadFn g_read = nullptr;

// The two places inside the game's making of the flares where it counts from the picture's middle (flareshape.h kFromAheadAt, kBackAt): from straight ahead while a call of it is given one.
// Every other register and flag as the game has them.
alignas(8) float g_ahead[2] = {};  // the call's now, across and up; 0 and 0: the game's own numbers, bit for bit
void* g_fromAhead = nullptr;       // on into the game from each
void* g_back = nullptr;
#if defined(_M_IX86)
__declspec(naked) void FromAheadHook() {
    __asm {
        subss xmm4, dword ptr [g_ahead]
        subss xmm5, dword ptr [g_ahead + 4]
        jmp dword ptr [g_fromAhead]
    }
}
__declspec(naked) void BackHook() {
    __asm {
        fld dword ptr [esp + 40h]
        fadd dword ptr [g_ahead]
        fstp dword ptr [esp + 40h]
        fld dword ptr [esp + 44h]
        fadd dword ptr [g_ahead + 4]
        fstp dword ptr [esp + 44h]
        jmp dword ptr [g_back]
    }
}
#else
void FromAheadHook() {}
void BackHook() {}
#endif
struct FromAhead {  // for one call
    explicit FromAhead(const float* at) : set(at != nullptr) {
        if (at)
            g_ahead[0] = at[0], g_ahead[1] = at[1];
    }
    ~FromAhead() {
        if (set)
            g_ahead[0] = g_ahead[1] = 0.0f;
    }
    FromAhead(const FromAhead&) = delete;
    FromAhead& operator=(const FromAhead&) = delete;
    bool set;
};

std::atomic<bool> g_on{kOnByDefault}, g_live{false};
std::mutex g_mutex;
Book g_book;                     // under g_mutex, as all below it
struct View {
    void* view = nullptr;
    int eye = 0;
    uint32_t picture = 0;
};
View g_views[8];                 // whose picture each view was lately: known as it asks (the reading may come after that eye's picture is counted)
int g_viewNext = 0;
bool g_broken = false;           // the table wasn't as read, or a fault: the game's own way from then on

bool g_done = false, g_saidSums = false;
ULONGLONG g_from = 0;

int EyeNow() {
    return scopeview::Drawing() ? 2 : overlay::EyePicturesSoFar() <= 0 ? 0 : 1;
}

enum class Step { kBeforeAsking, kAfterAsking, kBeforeReading, kAfterReading };
bool Do(Step step, uint8_t* drawer, int eye) {
    switch (step) {
        case Step::kBeforeAsking: return BeforeAsking(g_book, drawer, eye);
        case Step::kAfterAsking: return AfterAsking(g_book, drawer, eye);
        case Step::kBeforeReading: return BeforeReading(g_book, drawer, eye);
        default: return AfterReading(g_book, drawer, eye);
    }
}
bool Guarded(Step step, uint8_t* drawer, int eye) {
    __try {
        return Do(step, drawer, eye);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
void Run(Step step, uint8_t* drawer, int eye) {
    if (!g_broken && !Guarded(step, drawer, eye)) {
        g_broken = true;
        Log("Lamps: the game's table of its lamps isn't as read: both eyes by one answer again, no more this session (ownglow)");
    }
}

void __fastcall AskHook(uint8_t* drawer, void*, void* view) {
    if (!g_on.load(std::memory_order_relaxed)) {
        g_ask(drawer, nullptr, view);
        return;
    }
    std::lock_guard lock(g_mutex);
    const int eye = EyeNow();
    View* at = nullptr;
    for (View& v : g_views)
        if (v.view == view)
            at = &v;
    if (!at)
        at = &g_views[g_viewNext++ & 7];
    *at = View{view, eye, g_book.picture};
    Run(Step::kBeforeAsking, drawer, eye);
    g_ask(drawer, nullptr, view);
    Run(Step::kAfterAsking, drawer, eye);
}

void __fastcall ReadHook(uint8_t* drawer, void*, void* view, uint32_t kind, float third) {
    const flareshape::Round shaped(drawer, view, kind);  // (weapon.txt "flareshape": the flares as big and as round as in the flat game, for this one call; flareshape.h)
    const FromAhead ahead(shaped.Ahead());               // (... and their ghosts through straight ahead)
    if (!g_on.load(std::memory_order_relaxed)) {
        g_read(drawer, nullptr, view, kind, third);
        return;
    }
    std::lock_guard lock(g_mutex);
    int eye = EyeNow();
    for (const View& v : g_views)
        if (v.view == view && g_book.picture - v.picture <= 1u)
            eye = v.eye;
    Run(Step::kBeforeReading, drawer, eye);
    g_read(drawer, nullptr, view, kind, third);
    Run(Step::kAfterReading, drawer, eye);
}

bool Whole(uint32_t at, uint32_t size, uint64_t hash) {
    uint8_t code[8192];
    return size <= sizeof(code) && camera::SafeRead(at, code, size) && Fnv1a(code, size) == hash;
}

}  // namespace

void ReadWord(char* text) {
    const bool on = handleap::TakeWord(text, "ownglow", kOnByDefault);
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Lamps: %s", on ? "each eye by its own answer to whether a lamp is seen (ownglow 1)" : "both eyes by the last answer that came, as the game has it (ownglow 0)");
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kGameLights))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    if (g_live.load(std::memory_order_relaxed)) {
        std::lock_guard lock(g_mutex);
        const uint32_t picture = ++g_book.picture;
        if (picture % 512 == 0)
            Tidy(g_book);
        const Sums& s = g_book.sums;
        // Once, when there's something to say: that both eyes' answers come, and how often one eye alone sees a lamp.
        if (!g_saidSums && s.apart >= 60 && s.read[0] && s.read[1]) {
            g_saidSums = true;
            Log("Lamps: each eye's own answers come (%u left, %u right, %u in a scope of %u, %u and %u asked; %u of the other eye's kept from an eye): in %.1f%% of %u readings one eye alone saw the lamp",
                s.read[0], s.read[1], s.read[2], s.asked[0], s.asked[1], s.asked[2], s.kept, 100.0 * s.apart / std::max(1u, s.both), s.both);
        }
        return;
    }
    if (g_done || (!g_on.load(std::memory_order_relaxed) && !flareshape::Wanted()) || !gamebuild::Known())
        return;
    const ULONGLONG now = GetTickCount64();
    if (!g_from)
        g_from = now;
    const Code* code = CodeOf(gamebuild::Current());
    if (!code || !Whole(code->ask, code->askSize, code->askHash) || !Whole(code->read, code->readSize, code->readHash)) {
        g_done = !code || now - g_from >= 10000;
        if (g_done)
            Log("Lamps: the game's code that asks whether a lamp is seen isn't as read: both eyes by one answer, as the game has it (ownglow), and its flares as big as it makes them (flareshape)");
        return;
    }
    g_done = true;
    void* const ask = reinterpret_cast<void*>(static_cast<uintptr_t>(code->ask));
    void* const read = reinterpret_cast<void*>(static_cast<uintptr_t>(code->read));
    // (The reading first: with it alone nothing is marked, and it does what the game does.)
    if (MH_CreateHook(read, reinterpret_cast<void*>(&ReadHook), reinterpret_cast<void**>(&g_read)) != MH_OK ||
        MH_CreateHook(ask, reinterpret_cast<void*>(&AskHook), reinterpret_cast<void**>(&g_ask)) != MH_OK || MH_EnableHook(read) != MH_OK || MH_EnableHook(ask) != MH_OK) {
        g_on.store(false, std::memory_order_relaxed);
        Log("Lamps: the game's asking at %08X or its reading at %08X couldn't be hooked: both eyes by one answer (ownglow), the flares as big as the game makes them (flareshape)", code->ask, code->read);
        return;
    }
    g_live.store(true, std::memory_order_relaxed);
    // (Both or neither: till SetAhead they add and take nothing.)
    void* const from = reinterpret_cast<void*>(static_cast<uintptr_t>(code->read + flareshape::kFromAheadAt));
    void* const back = reinterpret_cast<void*>(static_cast<uintptr_t>(code->read + flareshape::kBackAt));
    if (MH_CreateHook(back, reinterpret_cast<void*>(&BackHook), &g_back) == MH_OK && MH_CreateHook(from, reinterpret_cast<void*>(&FromAheadHook), &g_fromAhead) == MH_OK &&
        MH_EnableHook(back) == MH_OK && MH_EnableHook(from) == MH_OK)
        flareshape::SetAhead(true);
    else
        Log("Flares: the places at %08X and %08X where the game counts from the picture's middle couldn't be hooked: a light's ghosts through the middle of each eye's picture, wherever that lies",
            code->read + flareshape::kFromAheadAt, code->read + flareshape::kBackAt);
    if (g_on.load(std::memory_order_relaxed))
        Log("Lamps: each eye by its own answer to whether a lamp is seen (%08X asks, %08X reads; ownglow 1)", code->ask, code->read);
    else
        Log("Lamps: the game's making of its flares hooked for their size (%08X asks, %08X reads; flareshape); both eyes by one answer to whether a lamp is seen (ownglow 0)", code->ask, code->read);
}

}  // namespace ownglow
