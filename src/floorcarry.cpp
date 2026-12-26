#include "floorcarry.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#ifndef BF3VR_PICKUPS_TEST  // tools/pickruntest.cpp compiles this file with its own hooks
#include <MinHook.h>
#endif

#include "camera.h"
#include "floorgrab.h"
#include "floorswap.h"
#include "gamebuild.h"
#include "log.h"
#include "pickrules.h"

namespace floorcarry {
namespace {

// The client's pose of a dropped gun from its entry (thiscall, ret 8): the pickup, the entry, the 16-byte aligned matrix it fills (rows: right, up,
// forward, the place).
constexpr gamebuild::Va kPoseOf{0x0084A7C0};
constexpr uint32_t kPoseOfSize = 1150;
constexpr uint64_t kPoseOfFnv = 0x2872C71DD00A31F2ull;
using PoseOfFn = void(__fastcall*)(void* pickup, void* edx, uint32_t entry, float* out);
PoseOfFn g_poseOf = nullptr;

enum State : int { kIdle, kLooking, kCarried, kGoing };
std::atomic<int> g_state{kIdle};
std::atomic<uint32_t> g_pickup{0}, g_blueprint{0}, g_moved{0};
struct Pose {
    float m[16] = {};
};
pickrules::SeqLock<Pose> g_at;      // where it's drawn (the hand's)
pickrules::SeqLock<Pose> g_from;    // where it lay
ULONGLONG g_goingAt = 0, g_lookingAt = 0;
bool g_hooked = false, g_failed = false;
constexpr float kUnder = 50.0f;     // m under where it lay: out of sight
// The gun given up in a swap, once it's in its pickup (Watch): [0] while its copy lies there, [1] the last one whose copy has gone. Written on the render
// thread alone; the hook only says which of them the client has there by itself (its serial).
struct Given {
    uint32_t serial = 0;                 // (0: none)
    uint32_t pickup = 0, blueprint = 0;  // the client's pickup (0: not drawn since the take: its draws are counted by their place)
    float within = 0.0f;
    ULONGLONG gone = 0;                  // since when its copy is no more there
    Pose at;                             // where the copy lies
};
pickrules::SeqLock<Given> g_given[2];
Given g_givenNow[2];  // (the render thread's own of the two)
uint32_t g_givenSerial = 0;
std::atomic<bool> g_anyGiven{false};
std::atomic<uint32_t> g_givenOver{0}, g_watched{0};

Pose ToGame(const float* v) {
    Pose p;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            p.m[c * 4 + r] = v[r * 4 + c];
    p.m[15] = 1.0f;
    return p;
}

void FromGame(const Pose& p, float* v) {
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 4; ++c)
            v[r * 4 + c] = p.m[c * 4 + r];
}
float MetresBetween(const float* a, const float* b) {
    const float d[3] = {a[12] - b[12], a[13] - b[13], a[14] - b[14]};
    return std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
}
float DegreesBetween(const float* a, const float* b) {
    float trace = 0.0f;
    for (int r = 0; r < 3; ++r)
        for (int c = 0; c < 3; ++c)
            trace += a[r * 4 + c] * b[r * 4 + c];
    const float cosine = (trace - 1.0f) / 2.0f;
    return !(cosine < 1.0f) ? 0.0f : std::acos(cosine < -1.0f ? -1.0f : cosine) * 57.29578f;
}
// The gun given up, as the client asks where its pickup draws it: where its copy lies, or on its way from there to the client's own once the copy has gone.
// True: it was that gun.
bool DrawGiven(uint32_t me, uint32_t blueprint, float* out) {
    for (int k = 0; blueprint && k < 2; ++k) {
        Given g;
        if (!g_given[k].Read(g) || !g.serial || g.blueprint != blueprint || g.serial == g_givenOver.load(std::memory_order_relaxed))
            continue;
        const float metres = MetresBetween(out, g.at.m);
        if (g.pickup ? g.pickup != me : k != 0 || !(metres < g.within))
            continue;
        if (k == 0)
            g_watched.fetch_add(1, std::memory_order_relaxed);
        if (!g.pickup)
            return true;
        const float share = k == 0 ? 1.0f : floorswap::HeldShare(GetTickCount64() - g.gone, metres, DegreesBetween(out, g.at.m));
        if (share >= 1.0f) {
            std::memcpy(out, g.at.m, sizeof(g.at.m));
        } else if (share > 0.0f) {
            Pose own;
            float from[12], to[12], between[12];
            std::memcpy(own.m, out, sizeof(own.m));
            FromGame(g.at, from), FromGame(own, to);
            if (floorgrab::Lift(from, to, (1.0f - share) * floorgrab::kLift, between)) {
                own = ToGame(between);
                std::memcpy(out, own.m, sizeof(own.m));
            }
        } else {
            g_givenOver.store(g.serial, std::memory_order_relaxed);  // (the client's own from now on)
        }
        return true;
    }
    return false;
}

void __fastcall PoseOfHook(void* pickup, void* edx, uint32_t entry, float* out) {
    g_poseOf(pickup, edx, entry, out);
    const int state = g_state.load(std::memory_order_acquire);
    const bool given = g_anyGiven.load(std::memory_order_acquire);
    if ((state == kIdle && !given) || !out)
        return;
    uint32_t blueprint = 0;
    if (!camera::SafeRead(entry, &blueprint, sizeof(blueprint)))
        blueprint = 0;
    const uint32_t me = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(pickup));
    // (The gun given up before the one carried, of whose very kind it may be.)
    if (given && DrawGiven(me, blueprint, out))
        return;
    const uint32_t taken = g_blueprint.load(std::memory_order_relaxed);
    if (state == kIdle || (blueprint && blueprint != taken))
        return;  // (another gun in it by now: the one given up for it)
    uint32_t carried = g_pickup.load(std::memory_order_acquire);
    if (!carried && state == kLooking) {
        Pose from;
        if (!blueprint || !g_from.Read(from))
            return;
        float d2 = 0.0f;
        for (int i = 12; i < 15; ++i)
            d2 += (out[i] - from.m[i]) * (out[i] - from.m[i]);
        if (!(d2 < 0.2f * 0.2f))
            return;
        if (g_pickup.compare_exchange_strong(carried, me, std::memory_order_acq_rel))
            carried = me;
    }
    if (carried != me)
        return;
    Pose at;
    if (!g_at.Read(at))
        return;
    std::memcpy(out, at.m, sizeof(at.m));
    g_moved.fetch_add(1, std::memory_order_relaxed);
}

void Hook() {
    static uint8_t s_now[kPoseOfSize];
    const uintptr_t at = kPoseOf;
    uint64_t h = 14695981039346656037ull;
    const bool read = gamebuild::Known() && camera::SafeRead(at, s_now, sizeof(s_now));
    for (size_t i = 0; read && i < sizeof(s_now); ++i)
        h = (h ^ s_now[i]) * 1099511628211ull;
    void* trampoline = nullptr;
    if (!read || h != gamebuild::Fnv(kPoseOf.old, kPoseOfSize, kPoseOfFnv)) {
        g_failed = true;
        Log("Pickups: floorgrab 2: the game's pose of a dropped gun isn't as read (%08X): a gun never held before is shown when the game first draws it",
            static_cast<unsigned>(at));
        return;
    }
    if (MH_CreateHook(reinterpret_cast<void*>(at), reinterpret_cast<void*>(&PoseOfHook), &trampoline) != MH_OK || !trampoline) {
        g_failed = true;
        Log("Pickups: floorgrab 2: the game's pose of a dropped gun couldn't be hooked (%08X)", static_cast<unsigned>(at));
        return;
    }
    g_poseOf = reinterpret_cast<PoseOfFn>(trampoline);
    if (MH_EnableHook(reinterpret_cast<void*>(at)) != MH_OK) {
        MH_RemoveHook(reinterpret_cast<void*>(at));
        g_failed = true;
        Log("Pickups: floorgrab 2: the hook on the game's pose of a dropped gun couldn't be turned on (%08X)", static_cast<unsigned>(at));
        return;
    }
    g_hooked = true;
    Log("Pickups: floorgrab 2: the game's pose of a dropped gun hooked (%08X): the gun taken is carried by its own body till the game draws it in the hand",
        static_cast<unsigned>(at));
}

// (The render thread.)
void PutGiven(int k, const Given& g) {
    g_givenNow[k] = g;
    g_given[k].Write(g);
    g_anyGiven.store(g_givenNow[0].serial || g_givenNow[1].serial, std::memory_order_release);
}

}  // namespace

void OnFrame(bool wanted, bool pickupsHooked) {
    if (wanted && pickupsHooked && !g_hooked && !g_failed)
        Hook();
    const int state = g_state.load(std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    if ((state == kGoing && now - g_goingAt > 2000) || ((state == kLooking || state == kCarried) && now - g_lookingAt > 3000)) {
        g_state.store(kIdle, std::memory_order_release);
        g_pickup.store(0, std::memory_order_release);
    }
    if (g_givenNow[1].serial && (g_givenNow[1].serial == g_givenOver.load(std::memory_order_relaxed) ||
                                 now - g_givenNow[1].gone >= floorswap::kGlideMs + floorswap::kHandMs))
        PutGiven(1, Given{});
}

bool Ready() { return g_hooked; }

void Begin(unsigned blueprint, const float* drawn) {
    if (!g_hooked)
        return;
    g_state.store(kIdle, std::memory_order_release);
    g_pickup.store(0, std::memory_order_release);
    g_moved.store(0, std::memory_order_relaxed);
    const Pose p = ToGame(drawn);
    if (g_givenNow[1].serial && g_givenNow[1].blueprint == blueprint && MetresBetween(g_givenNow[1].at.m, p.m) < 0.3f)
        PutGiven(1, Given{});  // (the very one given up last, taken up again)
    g_from.Write(p);
    g_at.Write(p);
    g_blueprint.store(blueprint, std::memory_order_relaxed);
    g_lookingAt = GetTickCount64();
    g_state.store(kLooking, std::memory_order_release);
}

void PutUnder() {
    const int state = g_state.load(std::memory_order_relaxed);
    Pose p;
    if ((state != kLooking && state != kCarried) || !g_from.Read(p))
        return;
    p.m[13] -= kUnder;
    g_at.Write(p);
}

void Move(const float* world) {
    const int state = g_state.load(std::memory_order_relaxed);
    if (state != kLooking && state != kCarried)
        return;
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(world[i]))
            return;
    g_at.Write(ToGame(world));
}

void End(bool landed) {
    const int state = g_state.load(std::memory_order_relaxed);
    if (state == kIdle || state == kGoing)
        return;
    if (!landed || !g_pickup.load(std::memory_order_acquire)) {
        g_state.store(kIdle, std::memory_order_release);
        g_pickup.store(0, std::memory_order_release);
        return;
    }
    Pose p;
    if (g_from.Read(p)) {
        p.m[13] -= kUnder;
        g_at.Write(p);
    }
    g_goingAt = GetTickCount64();
    g_state.store(kGoing, std::memory_order_release);
}

void Wait() {
    if (g_state.load(std::memory_order_relaxed) == kGoing)
        g_goingAt = GetTickCount64();
}

void Done() {
    if (g_state.load(std::memory_order_relaxed) != kGoing)
        return;  // (another taken since: that one's)
    g_state.store(kIdle, std::memory_order_release);
    g_pickup.store(0, std::memory_order_release);
}

unsigned Moved() { return g_moved.load(std::memory_order_relaxed); }

void Watch(unsigned blueprint, const float* drawn, float within) {
    if (g_givenNow[0].serial) {  // (its copy has gone)
        Given last = g_givenNow[0];
        last.serial = ++g_givenSerial, last.gone = GetTickCount64();
        PutGiven(1, last.pickup ? last : Given{});
        PutGiven(0, Given{});
    }
    g_watched.store(0, std::memory_order_relaxed);
    if (!g_hooked || !blueprint || !drawn)
        return;
    Given g;
    g.serial = ++g_givenSerial;
    g.pickup = g_state.load(std::memory_order_relaxed) == kIdle ? 0 : g_pickup.load(std::memory_order_acquire);
    g.blueprint = blueprint;
    g.within = within;
    g.at = ToGame(drawn);
    PutGiven(0, g);
}

void Lies(const float* drawn) {
    if (!g_givenNow[0].serial)
        return;
    for (int i = 0; i < 12; ++i)
        if (!std::isfinite(drawn[i]))
            return;
    Given g = g_givenNow[0];
    g.at = ToGame(drawn);
    PutGiven(0, g);
}

unsigned Watched() { return g_watched.load(std::memory_order_relaxed); }

}  // namespace floorcarry
