#include "gunmeshlock.h"

#include <windows.h>
#include <MinHook.h>

#include "camera.h"
#include "gamebuild.h"
#include "log.h"
#include "togetherpolicy.h"

namespace gunmeshlock {

namespace {

#if defined(_M_IX86)
constexpr gamebuild::Va kAt = kFillAt;

using FillFn = void(__fastcall*)(void* gun, void* edx);
FillFn g_fill = nullptr;
Turn g_turn;
Said g_said;

void __fastcall FillHook(void* gun, void*) {
    OneAtATime(g_turn, [gun] { g_fill(gun, nullptr); });
}

bool Hook() {
    uint8_t now[sizeof(kFillStart)];
    if (!camera::SafeRead(kAt, now, sizeof(now)) || !gamebuild::Same(gamebuild::Key(kAt), kFillStart, now, sizeof(now))) {
        Log("Gun meshes: the game's code isn't as read: two eyes may still fill a gun's slots at once (#137)");
        return false;
    }
    void* const at = gamebuild::Ptr(kAt);
    if (MH_CreateHook(at, reinterpret_cast<void*>(&FillHook), reinterpret_cast<void**>(&g_fill)) != MH_OK || MH_EnableHook(at) != MH_OK) {
        Log("Gun meshes: couldn't be hooked: two eyes may still fill a gun's slots at once (#137)");
        return false;
    }
    Log("Gun meshes: each gun's are looked up by one thread at a time (#137)");
    return true;
}
#endif

}  // namespace

void OnFrame() {
#if defined(_M_IX86)
    // (the campaign as the original has it: docs/UPSTREAM-SYNC.md)
    if (togetherpolicy::Current() != togetherpolicy::Mode::kTogether)
        return;
    static const bool hooked = Hook();
    if (!hooked)
        return;
    const uint32_t waited = g_turn.waited.load(std::memory_order_relaxed);
    if (const uint32_t since = Due(g_said, waited, GetTickCount64()))
        Log("Gun meshes: two threads came to fill a gun's slots at once %u times since the last line (%u in all): the second waited (#137)", since, waited);
#endif
}

}  // namespace gunmeshlock
