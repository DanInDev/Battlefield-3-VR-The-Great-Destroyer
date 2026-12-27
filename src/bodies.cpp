#include "gamebase.h"
#include "bodies.h"

#include <windows.h>

#include <cmath>
#include <cstdint>
#include <unordered_set>

#include "camera.h"
#include "canalbodies.h"
#include "config.h"
#include "gamebuild.h"
#include "log.h"
#include "playerfix.h"
#include "skin.h"
#include "togetherpolicy.h"

namespace {

// The campaign's own server (inside bf3.exe) lists its soldiers in a table, the one god.cpp finds
// the player in. Each soldier points at its data, which points at its health module data, which
// holds how long its body lies before it is removed (15 s for most, 30 s for the player).
constexpr gamebuild::Rva kServerEntities = 0x1EB8EE4;  // offsets in bf3.exe (the build the mod was made for's: gamebuild.h gives the running one's)
constexpr size_t kServerEntitySlots = 256;
constexpr gamebuild::Rva kServerSoldierType = 0x1CE1268;  // vtables, bf3.exe offsets
constexpr gamebuild::Rva kHealthModuleType = 0x1CC8A58;
constexpr uintptr_t kSoldierData = 0x14;
constexpr uintptr_t kHealthModule = 0xE8;  // in the soldier's data
constexpr uintptr_t kTimeForCorpse = 0x08;  // in the health module data
// Each soldier copies it at spawn into a component of its own (soldier +0x4E8, then +0x480), so
// soldiers spawned before the data was changed (all of a level's first ones) need that copy too.
constexpr uintptr_t kCopyHolder = 0x4E8;
constexpr gamebuild::Rva kCopyHolderType = 0x1CB46C0;  // its vtable, a bf3.exe offset
constexpr uintptr_t kCopy = 0x480;

uintptr_t ReadPointer(uintptr_t address) {
    uint32_t value = 0;
    return camera::SafeRead(address, &value, sizeof(value)) ? value : 0;
}

bool SafeWrite(uintptr_t address, float value) {
    __try {
        *reinterpret_cast<float*>(address) = value;
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}

canalbodies::State g_canal;
canalbodies::Owns g_owns;

}

namespace bodies {

void Apply() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kServerSoldiers))
        return;  // the campaign server's soldier table: none in a VU client
    static ULONGLONG last = 0;
    const ULONGLONG now = GetTickCount64();
    const float seconds = config::Get().corpseSeconds;
    static bool canalSaid = false;
    if (seconds <= 0.0f && playerfix::CanalBodies() && !canalSaid) {
        canalSaid = true;
        Log("Bodies: bf3vr.ini's corpse_seconds is 0, so bodies lie the game's own time everywhere: weapon.txt \"canalbodies\" has nothing to do");
    }
    if (seconds <= 0.0f || now - last < 1000 || !gamebuild::Known())
        return;
    last = now;
    const auto base = gamebase::Base();
    uint32_t slots[kServerEntitySlots] = {};
    if (!camera::SafeRead(base + kServerEntities, slots, sizeof(slots)))
        return;
    std::unordered_set<uintptr_t> done;  // modules are shared by many soldiers
    int copies = 0;
    // (Guillotine's canal: the level waits there for a man who comes back only once his body is gone. canalbodies.h)
    float eye[3];
    const bool wasThere = g_canal.here;
    const bool canal = canalbodies::Step(g_canal, playerfix::CanalBodies(), playerfix::CanalBodies() && skin::GameEyeWorld(eye) ? eye : nullptr);
    if (canal != wasThere)
        Log(canal ? "Bodies: at Operation Guillotine's canal: soldiers' bodies lie the game's own time here, not %.0f s (weapon.txt \"canalbodies\")"
                  : "Bodies: away from Operation Guillotine's canal: bodies stay %.0f s again", seconds);
    for (uint32_t soldier : slots) {
        if (!soldier || ReadPointer(soldier) != base + kServerSoldierType)
            continue;
        const uintptr_t holder = ReadPointer(soldier + kCopyHolder);
        float copy = 0.0f;
        if (canal) {
            const uintptr_t data = ReadPointer(soldier + kSoldierData), module = data ? ReadPointer(data + kHealthModule) : 0;
            const float own = g_owns.Of(module);
            if (holder && ReadPointer(holder) == base + kCopyHolderType && camera::SafeRead(holder + kCopy, &copy, sizeof(copy)) &&
                canalbodies::Lower(copy, own, seconds) && SafeWrite(holder + kCopy, own))
                ++copies;
            float current = 0.0f;
            if (module && ReadPointer(module) == base + kHealthModuleType && done.insert(module).second &&
                camera::SafeRead(module + kTimeForCorpse, &current, sizeof(current)) && canalbodies::Lower(current, own, seconds) &&
                SafeWrite(module + kTimeForCorpse, own))
                Log("Bodies: soldiers' bodies at %08X lie the game's own %.0f s here (were %.0f s)", static_cast<unsigned>(module), own, current);
            continue;
        }
        // Only a living soldier's own copy (the times seen are 15 and 30 s).
        if (holder && ReadPointer(holder) == base + kCopyHolderType &&
            camera::SafeRead(holder + kCopy, &copy, sizeof(copy)) && copy > 0.0f && copy < seconds && copy <= 120.0f &&
            SafeWrite(holder + kCopy, seconds))
            ++copies;
        const uintptr_t data = ReadPointer(soldier + kSoldierData);
        const uintptr_t module = data ? ReadPointer(data + kHealthModule) : 0;
        if (!module || ReadPointer(module) != base + kHealthModuleType || !done.insert(module).second)
            continue;
        float current = 0.0f;
        if (!camera::SafeRead(module + kTimeForCorpse, &current, sizeof(current)) || !std::isfinite(current) ||
            current < 0.0f || current >= seconds)
            continue;
        g_owns.Note(module, current);
        if (SafeWrite(module + kTimeForCorpse, seconds))
            Log("Bodies: soldiers' bodies at %08X now stay %.0f s (were %.0f s)", static_cast<unsigned>(module),
                seconds, current);
    }
    if (copies && canal)
        Log("Bodies: %d soldiers, standing or lying, have the game's own time here", copies);
    else if (copies)
        Log("Bodies: %d soldiers already spawned will lie %.0f s too", copies, seconds);
}

}
