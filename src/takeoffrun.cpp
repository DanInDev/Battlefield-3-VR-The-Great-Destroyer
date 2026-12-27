// The takeoff by a thumbs up: the game's side (takeoffrun.h; the rule in takeoff.h).

#include "takeoffrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "input.h"
#include "jetgripsrun.h"
#include "log.h"
#include "mountseat.h"
#include "pickups.h"
#include "qtelist.h"
#include "qtewatch.h"
#include "seathands.h"
#include "takeoff.h"
#include "thumbsuprun.h"
#include "weaponwords.h"

namespace takeoffrun {
namespace {
std::atomic<bool> g_on{takeoff::kDefault};
takeoff::Wait g_wait;
takeoff::Hand g_hand[2];
std::atomic<bool> g_free[2] = {};  // the takeoff's E awaited, and that hand on nothing
std::atomic<bool> g_awaited{false};
std::atomic<uint64_t> g_givenAt{0};    // the game had its E: then
}  // namespace

void ReadWords(char* text) {
    bool on = takeoff::kDefault;
    for (char* line = text; line && *line;) {
        char* end = std::strchr(line, '\n');
        const size_t n = end ? static_cast<size_t>(end - line) : std::strlen(line);
        const char kept = line[n];
        line[n] = 0;
        if (const char* at = weaponwords::WordAt(line, "takeoffthumb")) {
            int v = 1;
            std::sscanf(at + 12, "%d", &v);
            on = v != 0;
            std::memset(line, ' ', n);
        }
        line[n] = kept;
        line = end ? end + 1 : nullptr;
    }
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Takeoff: %s", on ? "a thumbs up presses the game's E when it waits for the takeoff (weapon.txt takeoffthumb 1, the default)" : "by the use button alone (weapon.txt takeoffthumb 0)");
}

void Step(const seathands::Hands* hands) {
    static ULONGLONG s_at = 0;
    const ULONGLONG now = GetTickCount64();
    const float dt = s_at ? static_cast<float>(now - s_at) / 1000.0f : 0.0f;
    s_at = now;
    // (Asked nowhere but in that seat: what he did before he left it, or before a checkpoint's load, is told by the seat's own number.)
    static uint32_t s_serial = 0;
    const bool waited = g_wait.open;
    if (takeoff::SitAgain(g_wait, s_serial, mountseat::JetSerial())) {
        g_hand[0] = g_hand[1] = {};
        if (waited)
            Log("Takeoff: the game waits for its E no more (another seat, or a checkpoint's load)");
    }
    for (std::atomic<bool>& f : g_free)
        f.store(false, std::memory_order_relaxed);
    g_awaited.store(false, std::memory_order_relaxed);
    const bool seated = hands != nullptr && g_on.load(std::memory_order_relaxed);
    if (!seated && !g_wait.checks)
        return;
    qtelist::List list;
    if (seated)
        qtewatch::Live(list);
    const bool was = g_wait.open;
    const bool awaited = takeoff::StepWait(g_wait, seated, list.status == qtelist::Status::kOk, list.count, [&](int i) { return list.at[i].action; });
    if (was && !awaited && g_wait.over) {
        g_givenAt.store(now, std::memory_order_relaxed);
        Log("Takeoff: your own hands for %.1f s more, in place of the thumbs up the game has her give now; her salute after it is hers", takeoff::kOwnHands / 1000.0);
    }
    if (awaited != was)
        Log("Takeoff: %s", !awaited              ? "the game waits for its E no more"
                           : thumbsuprun::On() ? "the game waits for its E: a thumbs up in view, held 0.3 s, presses it (the use button too)"
                                               : "the game waits for its E: the use button alone presses it (weapon.txt thumbsup 0: no thumbs up)");
    if (!seated)
        return;
    g_awaited.store(awaited && thumbsuprun::On(), std::memory_order_relaxed);
    for (int side = 0; side < 2; ++side)
        g_free[side].store(awaited && thumbsuprun::On() && !jetgripsrun::Holding(side), std::memory_order_relaxed);
    for (int side = 0; side < 2; ++side) {
        float palm[3] = {}, bone[12], ahead = -1.0f;
        if (hands->seen[side]) {
            seathands::GloveBone(*hands, side, side == 0 ? 1 : 32, bone);
            seathands::At(bone, seathands::kPalm[side], palm);
            ahead = -palm[2] / std::fmax(std::sqrt(palm[0] * palm[0] + palm[1] * palm[1] + palm[2] * palm[2]), 1e-3f);
        }
        const float shown = hands->seen[side] ? thumbsuprun::Share(side) : 0.0f;
        if (!takeoff::Step(g_hand[side], awaited, shown, thumbsuprun::Up(side), ahead, dt))
            continue;
        const bool sent = input::TapPromptKey(pickups::kUseInteract, "a thumbs up in the jet's back seat: the takeoff");
        if (sent)
            input::Buzz(side, 0.4f, 0.060f);
        Log("Takeoff: a thumbs up of the %s hand: %s", side ? "right" : "left", sent ? "the game's E pressed" : "E not pressed (the use button is down already, or the game isn't in front)");
        return;
    }
}

bool Awaited() { return g_awaited.load(std::memory_order_relaxed); }

bool HandsStay() { return takeoff::HandsStay(GetTickCount64(), g_givenAt.load(std::memory_order_relaxed)); }

float Trigger(int side, float pull, float squeeze) {
    static takeoff::Rest s_rest[2];
    if (side != 0 && side != 1)
        return pull;
    const bool was = s_rest[side].on;
    const float left = takeoff::Trigger(s_rest[side], g_free[side].load(std::memory_order_relaxed) && squeeze > takeoff::kFist, pull);
    if (s_rest[side].on && !was)
        Log("Takeoff: the %s hand closes while the game waits for its E: its trigger %s nothing till it's let go of", side ? "right" : "left", side ? "fires" : "drops");
    return left;
}

}  // namespace takeoffrun
