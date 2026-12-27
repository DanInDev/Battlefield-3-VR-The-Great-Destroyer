// The Great Destroyer's own moments in the game (finalerun.h; the rules: finale.h).

#include "finalerun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>

#include "ammo.h"
#include "camera.h"
#include "finale.h"
#include "flasheyes.h"
#include "gamebuild.h"
#include "god.h"
#include "hands.h"
#include "input.h"
#include "log.h"
#include "pickups.h"
#include "qtewatch.h"
#include "skin.h"

namespace {

struct GameReader {
    bool operator()(uint32_t address, void* out, size_t size) const {
        return address >= 0x10000 && address <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(address, out, size);
    }
};

finale::Words g_words;
bool g_wordsSaid = false;
finale::Carry g_carry;
finale::ClimbKey g_climbKey;
finale::ClimbHands g_climbHands;
finale::Ride g_ride;
std::atomic<bool> g_ridePistol{false};
LARGE_INTEGER g_climbAt{}, g_keyAt{};
int g_lines = 0;
constexpr int kMostLines = 300;

bool Line() {
    if (g_lines == kMostLines)
        Log("Finale: more isn't logged (%d lines so far)", g_lines);
    return g_lines++ < kMostLines;
}

float Seconds(LARGE_INTEGER& last) {
    static LARGE_INTEGER frequency{};
    LARGE_INTEGER now;
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    QueryPerformanceCounter(&now);
    const float s = last.QuadPart ? static_cast<float>(static_cast<double>(now.QuadPart - last.QuadPart) / static_cast<double>(frequency.QuadPart)) : 0.0f;
    last = now;
    return s < 0.1f ? s : 0.1f;
}

// The soldier's place in the game's own server, its feet (as vanknockrun.cpp's SoldierRead takes it).
bool Feet(float* at) {
    constexpr gamebuild::Va kSoldierVt = 0x020E1268;
    const uintptr_t soldier = god::PlayerServerSoldier();
    uint32_t vtable = 0, place = 0, flags = 0;
    if (!soldier || !camera::SafeRead(soldier, &vtable, 4) || vtable != kSoldierVt || !camera::SafeRead(soldier + 0x1C, &place, 4) || !place ||
        !camera::SafeRead(soldier + 8, &flags, 4))
        return false;
    if (flags & 0x40000) {
        uint8_t index = 0;
        if (!camera::SafeRead(place + 6, &index, 1))
            return false;
        place = place + 0x10 + 0x50 * index;
    }
    return camera::SafeRead(place + 48, at, 12) && std::isfinite(at[0]) && std::isfinite(at[1]) && std::isfinite(at[2]) && std::fabs(at[0]) < 1e6f &&
           std::fabs(at[1]) < 1e6f && std::fabs(at[2]) < 1e6f;
}

// A trigger's level or prefab by its bus, read as the bus changes.
struct Named {
    uint32_t bus = 0;
    bool read = false;
    char name[96] = {};
};
const char* NameOf(Named& n, uint32_t bus) {
    if (bus != n.bus) {
        n = Named{};
        n.bus = bus;
        n.read = bus && finale::BusName(GameReader(), bus, n.name, sizeof(n.name));
        if (!n.read)
            n.name[0] = 0;
    }
    return n.name;
}

// The ride's lines: when it begins, the M9's count as the game has it whenever it comes to none or rises, how much of it was a scripted camera's and how
// much had the M9 in the hand (every 15 s and at its end), so one run says which way the ride is and whether the rounds came.
struct RideTale {
    bool on = false;
    ULONGLONG since = 0, looked = 0, said = 0;
    int looks = 0, scripted = 0, inHand = 0;
    int loaded = -1;
};
RideTale g_tale;

void SayRide(ULONGLONG now, const char* when) {
    if (g_tale.looks && Line())
        Log("Finale: the ride, %s %.0f s from the climb's first: the game's own camera %d%% of the time, the M9 in the mod's hand %d%%", when,
            static_cast<double>(now - g_tale.since) / 1000.0, 100 * g_tale.scripted / g_tale.looks, 100 * g_tale.inHand / g_tale.looks);
}

void WatchRide(const qtewatch::Frame& f) {
    static Named s_climb;
    const bool sewer = f.climb && finale::Contains(NameOf(s_climb, f.climbBus), "SP_Finale") && finale::Contains(s_climb.name, "ClimbUp_Sewer");
    if (!f.climb)
        s_climb = Named{};
    static uint32_t s_saidClimb = 0;
    if (f.climb && f.climb != s_saidClimb && Line())
        Log("Finale: a climb on the Throttle, its trigger's bus made from \"%s\"%s", s_climb.read ? s_climb.name : "(not read)",
            sewer ? ": the climb out of the sewer; the car ride comes after it" : "");
    s_saidClimb = f.climb;
    const bool on = finale::StepRide(g_ride, sewer, god::SoldierSerial());
    g_ridePistol.store(finale::RideLeft(g_ride, g_words.ridePistol), std::memory_order_relaxed);
    const ULONGLONG now = GetTickCount64();
    if (on != g_tale.on) {
        if (g_tale.on)
            SayRide(now, "over");
        g_tale = RideTale{};
        g_tale.on = on;
        g_tale.since = g_tale.said = now;
        if (on && Line())
            Log("Finale: the ride's pistol: %s (weapon.txt ridepistol %d)",
                g_words.ridePistol == 1  ? "the M9's rounds and its reload the game's own from here to the next life"
                : g_words.ridePistol ? "as on the train, its rounds by hand, till it has none left: the game's own then"
                                     : "as on the train, its rounds by hand",
                g_words.ridePistol);
    }
    if (!on || now - g_tale.looked < 100)
        return;
    g_tale.looked = now;
    ++g_tale.looks;
    g_tale.scripted += input::InCutscene();
    g_tale.inHand += skin::TrainPistolInHand() || skin::HeldPistol();  // ("trainpistol 1": a held gun)
    for (int s = 0; s < 10; ++s) {
        int loaded = 0, spare = 0;
        if (!ammo::SlotCarried(s) || !finale::Contains(ammo::NameInSlot(s), "M9") || !ammo::SlotRounds(s, loaded, spare))
            continue;
        if (loaded != g_tale.loaded && (loaded > g_tale.loaded || loaded <= 1) && Line())
            Log("Finale: the ride's M9 as the game counts it: %d -> %d rounds, %d spare%s", g_tale.loaded < 0 ? 0 : g_tale.loaded, loaded, spare,
                ammo::PistolLive() ? " (one of them the mod's hidden round)" : "");
        g_tale.loaded = loaded;
        if (g_words.ridePistol == 2 && finale::StepBare(g_ride, ammo::PistolLive() || skin::HeldPistol(), loaded) && Line())
            Log("Finale: the ride's M9 has no round left and the mod's hidden one hides it from the game: its rounds and its reload the game's own from here to "
                "the next life (weapon.txt ridepistol 2)");
        break;
    }
    if (now - g_tale.said >= 15000 && now - g_tale.since < 180000) {
        g_tale.said = now;
        SayRide(now, "at");
    }
}

}  // namespace

namespace finalerun {

void ReadWords(const char* text) {
    const finale::Words w = finale::ReadText(text);
    flasheyes::SetMode(w.flashEyes);
    if (g_wordsSaid && w.jumpGrips == g_words.jumpGrips && w.mashCarry == g_words.mashCarry && w.climbKey == g_words.climbKey &&
        w.climbHands == g_words.climbHands && w.ridePistol == g_words.ridePistol)
        return;
    g_words = w;
    g_wordsSaid = true;
    Log("Finale: the jump prompts by a grip %s (weapon.txt jumpgrips %d), a mash's squeeze %s (mashcarry %d), a climb the stick doesn't reach %s (climbkey %d), "
        "climbed by the hands %s (climbhands %d), the ride's pistol %s (ridepistol %d)",
        w.jumpGrips == 2 ? "in every level" : w.jumpGrips ? "at The Great Destroyer's window and train" : "never", w.jumpGrips,
        w.mashCarry ? "tapping on 0.9 s after it" : "as long as it's held", w.mashCarry, w.climbKey ? "by W too" : "left alone", w.climbKey,
        w.climbHands ? "too" : "not", w.climbHands,
        w.ridePistol == 1 ? "the game's own" : w.ridePistol ? "by hand till it has no round left, the game's own then" : "by hand", w.ridePistol);
}

bool Jump(qtewatch::Frame& f, bool seated) {
    static bool s_watched = false;  // (once more after a climb or a ride, so nothing of it stays: the next climb's name is read anew)
    const bool watch = f.climb || g_ride.on;
    if (watch || s_watched)
        WatchRide(f);
    s_watched = watch;
    finale::JumpIn in;
    in.word = g_words.jumpGrips;
    const bool own = finale::OwnJump(f.jump != 0, f.await, f.proper);  // (a scripted moment: play's Jump awaited by itself)
    in.taken = seated || f.prompt || f.unknown || ((f.await & qte::kKeysV2) && !own);
    static Named s_jump;
    if (f.jump) {
        in.trigger = true;
        in.level = NameOf(s_jump, f.jumpBus);
        in.feet = Feet(in.at);
    } else {
        s_jump = Named{};
    }
    pickups::UsePoint use;
    if (in.word && !in.taken && pickups::UseTarget(use) && use.entity) {
        in.use = true;
        in.enabled = use.enabled;
        in.action = use.action;
        in.hold = use.hold;
        in.uses = use.uses, in.mostUses = use.maxUses;
        in.sid = use.sid;
        in.world = use.haveWorld;
        std::memcpy(in.point, use.world + 12, sizeof(in.point));
        static uint32_t s_window = 0;
        if (use.entity != s_window && finale::Contains(use.sid, "SP_FINALE") && Line())
            Log("Finale: a prompt \"%s\" on action %d (12 the jump, 35 E), %.1f m, at %.1f %.1f %.1f; his own place %s", use.sid, use.action, use.radius,
                in.point[0], in.point[1], in.point[2], Feet(in.at) ? "read" : "not read");
        s_window = use.entity;
    }
    const finale::Jump now = finale::JumpNow(in);
    static finale::Jump s_was = finale::Jump::kNone;
    static ULONGLONG s_since = 0;
    if (now != s_was) {
        const ULONGLONG at = GetTickCount64();
        if (finale::Presses(now) && Line())
            Log("Finale: %s: either grip jumps now, as the right stick's click does (%s%s%s, him at %.1f %.1f %.1f; weapon.txt jumpgrips %d)", finale::JumpName(now),
                now == finale::Jump::kWindow || !in.trigger ? "the prompt " : "the game awaits Jump in ",
                now == finale::Jump::kWindow || !in.trigger ? in.sid : s_jump.read ? in.level : "a level not read", in.feet || !in.trigger ? "" : ", his place not read",
                in.at[0], in.at[1], in.at[2], in.word);
        else if (now == finale::Jump::kTrainOut && Line())
            Log("Finale: the game awaits Jump for the train (%s), and he stands %.1f m outside the gap (%.1f %.1f %.1f): the grips wait for it", in.level,
                finale::OffGap(in.at), in.at[0], in.at[1], in.at[2]);
        else if (now == finale::Jump::kNone && Line())
            Log("Finale: %s: over after %.1f s", finale::JumpName(s_was), static_cast<double>(at - s_since) / 1000.0);
        s_was = now;
        s_since = at;
    }
    const finale::JumpKeys k = finale::KeysBy(now, own, f.await, f.hold);
    f.await = k.await, f.hold = k.hold, f.jumpKey = k.jumpKey;
    return k.press;
}

void Ease(qte::In& in, const qtewatch::Frame& f, bool jump, bool tap) {
    static bool s_said = false;
    const bool single = !jump && finale::SingleTap(tap, f.prompt, f.unknown, f.await);
    const bool mash = single || (f.prompt && f.mash);
    static finale::SingleCarry s_single;
    finale::StepSingle(s_single, g_carry, !jump && finale::SingleTap(true, f.prompt, f.unknown, f.await), single, f.unknown, in.nowMs, in.read, in.squeeze);
    const bool carried = finale::StepEase(g_carry, g_words.mashCarry, jump, f.prompt || single, f.mash || single, f.unknown, in);
    if (carried && !s_said && Line())
        Log("Finale: the mash: a grip let go of taps on for %.1f s (weapon.txt mashcarry 1)", finale::kCarryMs / 1000.0);
    s_said = mash && (s_said || carried);
}

void Climb(bool climb, float& forward, float& gameForward, bool throttleRead, float throttle) {
    const bool now = climb && g_words.climbHands;
    if (!now) {
        if (g_climbHands.on) {
            if (Line())
                Log("Finale: the climb by the hands over: %d rungs, %.1f m pulled, the climb carried %.1f of its own seconds", g_climbHands.hands.rungs,
                    static_cast<double>(g_climbHands.hands.pulled), static_cast<double>(g_climbHands.up / ladder::kSpeed));
            g_climbHands = finale::ClimbHands{};
        }
        return;
    }
    if (!g_climbHands.on) {
        Seconds(g_climbAt);
        if (Line())
            Log("Finale: the climb by the hands (weapon.txt climbhands 1): squeeze a grip and pull it down; the stick forward climbs as well");
    }
    finale::ClimbHand hand[2];
    for (int h = 0; h < 2; ++h) {
        XrPosef pose{};
        hand[h].tracked = input::HandPose(h, pose);
        hand[h].read = hand[h].tracked;
        hand[h].free = !hands::HoldsSomething(h);
        hand[h].at[0] = pose.position.x, hand[h].at[1] = pose.position.y, hand[h].at[2] = pose.position.z;
        hand[h].squeeze = input::Squeeze(h);
    }
    ladder::HandsOut out;
    gameForward = finale::StepClimbHands(g_climbHands, hand, gameForward, throttleRead, throttle, Seconds(g_climbAt), out);
    forward = gameForward;
    if (out.took >= 0) {
        input::Buzz(out.took, 0.5f, 0.03f);
        if (Line())
            Log("Finale: the %s hand on a rung, %.1f s of the climb done", out.took ? "right" : "left", static_cast<double>(g_climbHands.up / ladder::kSpeed));
    }
}

bool ClimbW(bool climb, float gameForward, bool throttleRead, float throttle) {
    if (!climb && !g_climbKey.down && g_climbKey.pushed == 0.0f)
        return false;
    const bool was = g_climbKey.down;
    const bool down = finale::StepClimbKey(g_climbKey, climb && g_words.climbKey, gameForward, throttleRead, throttle, Seconds(g_keyAt));
    if (down && !was && Line())
        Log("Finale: the climb: the stick pushed %.1f s and the game's Throttle %s: W goes down as well (weapon.txt climbkey 1)", finale::kKeyAfter,
            throttleRead ? "still at none" : "not read");
    return down;
}

bool RidePistol() {
    return g_ridePistol.load(std::memory_order_relaxed);
}

}  // namespace finalerun
