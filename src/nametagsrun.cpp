#include "nametagsrun.h"

#include <windows.h>
#include <MinHook.h>
#include <intrin.h>

#include <atomic>
#include <cstdint>
#include <cstring>

#include "camera.h"
#include "gamebuild.h"
#include "log.h"
#include "nametags.h"

namespace {

using namespace nametags;

using StepFn = uint32_t(__fastcall*)(void* self, void* edx, float seconds);
using PlayersFn = uint32_t(__fastcall*)(void* self, void* edx, uint32_t player, uint32_t b, uint32_t man, uint32_t vehicle, uint32_t e, uint32_t f, uint32_t g, uint32_t h);
using MiddleFn = uint32_t(__fastcall*)(void* self, void* edx, uint32_t man, float* out);
using WorldFn = uint32_t(__fastcall*)(void* self, void* edx, uint32_t seconds, void* tag, float* out);
using FlushFn = void(__fastcall*)(void* drawer, void* edx, int layer);
using StateFn = void(__cdecl*)(void* state, const float* matrix, void* texture, float alpha);
using ScreenFn = const uint8_t*(__cdecl*)();

StepFn g_step = nullptr;
PlayersFn g_players = nullptr;
MiddleFn g_middle = nullptr;
WorldFn g_world = nullptr;
StateFn g_quads = nullptr, g_tiles = nullptr;
FlushFn g_flush = nullptr;  // (called, not hooked)
ScreenFn g_screen = nullptr;

std::atomic<int> g_mode{kAsBefore};
gamebuild::Build g_build = gamebuild::kUnknown;

// What the game's thread is at, inside the tags' step.
struct Now {
    int mode = kAsBefore;
    uint32_t man = 0;      // the soldier whose middle was asked for last, since the last tag's place
    uint32_t vehicle = 0;  // the one the player whose tag it makes sits in
    int mark = 0;          // the tag's whose quads are being put down
};
thread_local Now t_now;
Steady g_steady;             // (the game's thread alone)
uint32_t g_bones = 0;        // the soldiers' capsules' own vtable, proved; kNowhere: not as read
constexpr int kBonesTries = 5;           // so many men's looked at before they count as not as read
constexpr double kBonesAgain = 1.0;      // s: ... one of them at most each
int g_bonesTried = 0;
double g_bonesAt = -1e9;
bool g_bonesNone = false;    // said: a man has none
std::atomic<uint32_t> g_counts[6] = {};  // the tags placed since the last line, by kind; [5] the names left out
std::atomic<uint32_t> g_heads{0}, g_noHeads{0};

const auto kRead = [](uint32_t va, void* out, size_t n) { return camera::SafeRead(va, out, n); };

// The quads put down so far, drawn now: with the mark they were put down under.
void Flush() {
    __try {
        const uint8_t* screen = g_screen();
        void* drawer = screen ? *reinterpret_cast<void* const*>(screen + kDrawerIn) : nullptr;
        for (int i = 0; drawer && i < kLayers; ++i)
            g_flush(drawer, nullptr, i);
    } __except (EXCEPTION_EXECUTE_HANDLER) {
    }
}

void EndTag() {
    if (!t_now.mark)
        return;
    Flush();
    t_now.mark = 0;
}

double Seconds() {
    LARGE_INTEGER t, f;
    QueryPerformanceCounter(&t), QueryPerformanceFrequency(&f);
    return static_cast<double>(t.QuadPart) / static_cast<double>(f.QuadPart);
}

// The point over a man's head as he's drawn; false: not known, the game's own place for his tag.
bool OverHead(uint32_t man, float out[3]) {
    float at[3];
    if (!man || g_bones == gamebuild::kNowhere || !ManAt(kRead, man, at))
        return false;
    const double now = Seconds();
    if (!g_bones) {
        if (now - g_bonesAt < kBonesAgain)
            return false;
        g_bonesAt = now;
        uint32_t v = 0;
        if (!knifebones::Component(kRead, man, 0, &v, knifebones::kDrawnType)) {
            if (!g_bonesNone)
                Log("Names on the men: a man (%08X) has no drawn bones: his name goes where the game has it; another man's looked for once a second (said once)", man);
            g_bonesNone = true;
            return false;
        }
        const bool proved = knifebones::Prove(kRead, v, true);
        if (!proved && ++g_bonesTried < kBonesTries)
            return false;
        g_bones = proved ? v : gamebuild::kNowhere;
        Log("Names on the men: a man's bones %s (vtable %08X)", proved ? "read: his name goes over his head" : "aren't as read: the names go where the game has them", v);
        if (!proved)
            return false;
    }
    knifehit::Man m;
    m.entity = man;
    std::memcpy(m.at, at, sizeof(at));
    knifebones::Parts parts;
    if (!knifebones::Read(kRead, m, g_bones, parts, true))
        return false;
    const Top head = HeadOf(parts, g_steady.Part(man, now));
    if (head.part < 0)
        return false;
    g_steady.Over(man, at, head, now, out);
    return true;
}

bool ReadTag(const void* self, const void* tag, nametags::Read& r) {
    __try {
        const auto* s = static_cast<const uint8_t*>(self);
        const auto* t = static_cast<const uint8_t*>(tag);
        const auto* data = *reinterpret_cast<const uint8_t* const*>(s + kLayerData);
        if (!data)
            return false;
        std::memcpy(r.matrix, t + kTagMatrix, sizeof(r.matrix));
        std::memcpy(&r.up, t + kTagUp, 4), std::memcpy(&r.point, data + kDataPoint, 4);
        std::memcpy(&r.wide, s + kLayerWide, 4), std::memcpy(&r.high, s + kLayerHigh, 4);
        r.edge = t[kTagEdge] != 0, r.target = t[kTagTarget] != 0;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

uint32_t __fastcall WorldHook(void* self, void* edx, uint32_t seconds, void* tag, float* out) {
    const uint32_t r = g_world(self, edx, seconds, tag, out);
    if (t_now.mode == kAsBefore)
        return r;
    const Kind kind = KindOf(g_build, static_cast<uint32_t>(reinterpret_cast<uintptr_t>(_ReturnAddress())));
    Flush();  // (what the tag before put down, under its mark; what anything else did, a tag not taken among it, under none: always, or it would be drawn under this one's)
    t_now.mark = 0;
    const uint32_t man = t_now.man;
    t_now.man = 0;
    if (!(r & 0xFF) || !tag || !out || kind == Kind::kNone)
        return r;
    if (t_now.mode == kLeftOut) {
        if (kind != Kind::kMan && kind != Kind::kPlayers)
            return r;
        g_counts[5].fetch_add(1, std::memory_order_relaxed);
        return r & ~0xFFu;  // (a name left out: the step draws nothing of it)
    }
    nametags::Read read;
    if (!ReadTag(self, tag, read))
        return r;
    read.vehicle = OverVehicle(kind, t_now.vehicle);
    float over[3];
    const bool ofMan = OverMan(kind, t_now.vehicle), head = ofMan && OverHead(man, over);
    Tag t;
    if (MakeTag(read, kind, head ? over : nullptr, GetTickCount(), out, out[2], t)) {
        t_now.mark = g_board.Put(t);
        g_counts[static_cast<int>(kind)].fetch_add(1, std::memory_order_relaxed);
        if (ofMan)
            (head ? g_heads : g_noHeads).fetch_add(1, std::memory_order_relaxed);
    }
    return r;
}

uint32_t __fastcall PlayersHook(void* self, void* edx, uint32_t player, uint32_t b, uint32_t man, uint32_t vehicle, uint32_t e, uint32_t f, uint32_t g, uint32_t h) {
    t_now.man = 0, t_now.vehicle = vehicle;
    const uint32_t r = g_players(self, edx, player, b, man, vehicle, e, f, g, h);
    t_now.man = 0, t_now.vehicle = 0;
    return r;
}

uint32_t __fastcall MiddleHook(void* self, void* edx, uint32_t man, float* out) {
    t_now.man = man;
    return g_middle(self, edx, man, out);
}

uint32_t __fastcall StepHook(void* self, void* edx, float seconds) {
    t_now = Now{};
    t_now.mode = g_mode.load(std::memory_order_relaxed);
    const uint32_t r = g_step(self, edx, seconds);
    EndTag();
    t_now = Now{};
    return r;
}

// The flat drawer's state for a heap of quads: a tag's with its mark in the matrix.
void State(StateFn original, void* state, const float* matrix, void* texture, float alpha) {
    if (!t_now.mark || !matrix || !One(matrix, false))
        return original(state, matrix, texture, alpha);
    alignas(16) float marked[16];
    std::memcpy(marked, matrix, sizeof(marked));
    marked[10] = MarkValue(t_now.mark);
    original(state, marked, texture, alpha);
}
void __cdecl QuadsHook(void* state, const float* matrix, void* texture, float alpha) { State(g_quads, state, matrix, texture, alpha); }
void __cdecl TilesHook(void* state, const float* matrix, void* texture, float alpha) { State(g_tiles, state, matrix, texture, alpha); }

bool Hook() {
    g_build = gamebuild::Current();
    uint32_t at = 0;
    if (const char* wrong = NotAsRead(g_build, [](uint32_t va, uint8_t* out, size_t n) { return camera::SafeRead(va, out, n); }, &at)) {
        Log("Names on the men: the game's code isn't as read (%s, at %08X): not hooked, the names and the triangles as before", wrong, at);
        return false;
    }
    const auto target = [](int code) { return reinterpret_cast<void*>(static_cast<uintptr_t>(At(g_build, code))); };
    g_flush = reinterpret_cast<FlushFn>(target(kFlushAt));
    g_screen = reinterpret_cast<ScreenFn>(target(kScreenAt));
    const struct {
        int code;
        void* hook;
        void** original;
    } hooks[] = {{kStepAt, reinterpret_cast<void*>(&StepHook), reinterpret_cast<void**>(&g_step)},
                 {kPlayersAt, reinterpret_cast<void*>(&PlayersHook), reinterpret_cast<void**>(&g_players)},
                 {kMiddleAt, reinterpret_cast<void*>(&MiddleHook), reinterpret_cast<void**>(&g_middle)},
                 {kWorldAt, reinterpret_cast<void*>(&WorldHook), reinterpret_cast<void**>(&g_world)},
                 {kQuadsAt, reinterpret_cast<void*>(&QuadsHook), reinterpret_cast<void**>(&g_quads)},
                 {kTilesAt, reinterpret_cast<void*>(&TilesHook), reinterpret_cast<void**>(&g_tiles)}};
    const char* failed = nullptr;
    for (const auto& h : hooks)
        if (!failed && (MH_CreateHook(target(h.code), h.hook, h.original) != MH_OK || !*h.original))
            failed = kCode[h.code].what;
    for (const auto& h : hooks)
        if (!failed && MH_EnableHook(target(h.code)) != MH_OK)
            failed = kCode[h.code].what;
    if (failed) {
        for (const auto& h : hooks)
            MH_DisableHook(target(h.code));
        Log("Names on the men: %s couldn't be hooked: the names and the triangles as before", failed);
        return false;
    }
    Log("Names on the men: the game's tags hooked (their step at %08X, their place at %08X)", At(g_build, kStepAt), At(g_build, kWorldAt));
    return true;
}

}  // namespace

namespace nametags {

void OnPresent(Mode mode, bool eyes, bool scene, bool log) {
    static bool s_tried = false, s_in = false;
    static int s_said = -1;
    if (mode != kAsBefore && !s_tried && gamebuild::Known()) {
        s_tried = true;
        s_in = Hook();
    }
    if (!s_in)
        mode = kAsBefore;
    g_mode.store(eyes ? mode : kAsBefore, std::memory_order_relaxed);
    g_shown.store(mode == kShown && eyes, std::memory_order_relaxed);
    g_orange.store(mode == kShown && eyes && !scene, std::memory_order_relaxed);
    if (s_in && s_said != mode) {
        s_said = mode;
        Log("Names on the men: %s", mode == kShown ? "on: the names, the vehicles' triangles and the things' pictures each at its own place in both eyes, the enemies' orange ones among them"
                                    : mode == kLeftOut ? "the names left out (weapon.txt hudnames 0), the enemies' orange triangles taken off"
                                                       : "as the game has them (the jet, or weapon.txt hudplace 0 or hudmarkers 0)");
    }
    static ULONGLONG s_at = 0;
    if (const ULONGLONG now = GetTickCount64(); log && s_in && now - s_at >= 10000) {
        s_at = now;
        uint32_t n[6];
        for (int i = 0; i < 6; ++i)
            n[i] = g_counts[i].exchange(0, std::memory_order_relaxed);
        const uint32_t heads = g_heads.exchange(0, std::memory_order_relaxed), none = g_noHeads.exchange(0, std::memory_order_relaxed);
        if (n[0] + n[1] + n[2] + n[3] + n[4] + n[5])
            Log("Names on the men: the last 10 s: %u tags of men nobody plays, %u of players' (men on foot, all told: %u over the head as drawn, %u where the game has it; the rest over the "
                "vehicles they sit in), %u of empty vehicles, %u of gadgets, %u of things to pick up; %u names left out",
                n[0], n[1], heads, none, n[2], n[3], n[4], n[5]);
    }
}

}  // namespace nametags
