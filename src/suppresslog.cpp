#include "suppresslog.h"

#include <windows.h>

#include "camera.h"
#include "god.h"
#include "log.h"

namespace suppresslog {

void Frame() {
    static Tally s_tally;
    static uintptr_t s_soldier = 0;
    static uint64_t s_missing = 0;  // since when it can't be read for this soldier
    static bool s_said = false;
    const uintptr_t soldier = god::PlayerClientSoldier();
    const uint64_t now = GetTickCount64();
    if (soldier != s_soldier)
        s_soldier = soldier, s_tally = Tally{}, s_missing = 0;
    if (!soldier)
        return;
    Live live;
    if (!Take([](uint32_t at, void* out, size_t size) { return camera::SafeRead(at, out, size); }, static_cast<uint32_t>(soldier), live)) {
        s_tally = Tally{};
        if (!s_missing)
            s_missing = now;
        if (!s_said && now - s_missing >= 5000) {  // (a new soldier's parts come a moment after it)
            s_said = true;
            Log("Suppression: what the game has gathered on the player isn't where it was read (#126): not logged");
        }
        return;
    }
    s_missing = 0;
    char words[256];
    if (Step(s_tally, live, now, words, sizeof(words)))
        Log("Suppression: %s (#126)", words);
}

}  // namespace suppresslog
