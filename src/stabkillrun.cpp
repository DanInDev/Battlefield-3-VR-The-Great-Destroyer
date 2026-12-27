// The knife's stab that kills, at run time (stabkillrun.h). The frame's thread: the men near (their list each kListMs, the near ones' places and bones each
// frame), the point in one of them (knifestab.h), who he is (stabkill.h's Judge), what's felt, the game's Fire from his front for its blood and its sound,
// the kill asked for. The server's thread (pickups.cpp's interaction hook): he's judged again, and the game's own damage called on him, one a tick. Only
// the frame's thread writes the log.
#include "stabkillrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "camera.h"
#include "gamebuild.h"
#include "god.h"
#include "ground.h"
#include "input.h"
#include "knifehit.h"
#include "knifereact.h"
#include "knifestab.h"
#include "knifestrike.h"
#include "knifethrownrun.h"
#include "log.h"
#include "poseread.h"
#include "skin.h"
#include "stabkill.h"
#include "togetherpolicy.h"
#include "weaponwords.h"

namespace stabkillrun {
namespace {

using knifestab::Do;
using stabkill::Why;

// ---- The words ----
struct Words {
    int mode = stabkill::kOnByDefault ? 1 : 0;  // "knifestab 0/1"
    bool look = false, test = false;            // "knifestab look", "knifestab test"
    int wait = static_cast<int>(knifestab::kWait), fire = knifestab::kFireWord;
    bool unarmed = false;
    bool operator==(const Words&) const = default;
};
Words g_reading, g_words;
bool g_said = false;

// ---- The game's ----
stabkill::Addr g_addr;
stabkill::Table g_table = stabkill::GameTable();
bool g_anyBase = false;  // the test: its memory isn't the game's image at 0x400000
std::atomic<int> g_proved{0};  // 0 not looked at, 1 as read, -1 not
std::atomic<bool> g_on{false}, g_calls{false}, g_unarmed{false}, g_dead{false};
std::atomic<DWORD> g_fault{0}, g_thread{0}, g_otherThread{0};
std::atomic<uint64_t> g_tickAt{0};
std::atomic<bool> g_firePrompt{false};  // (GameTick's: a prompt on the game's Fire targeted)
const auto g_read = [](uint32_t at, void* out, size_t n) { return camera::SafeRead(at, out, n); };

// ---- Asked and answered: the lock held for a copy only, never over a call or a read of the game's ----
struct Answer {
    uint32_t serial = 0;
    int made = 0;  // 1 the call made, 0 not (why, or late)
    bool late = false;
    Why why = Why::kNone;
    float before = 0.0f, after = 0.0f;
    LONGLONG at = 0;
    float micros = 0.0f;
};
std::mutex g_mutex;
stabkill::Request g_request[2];
Answer g_answer[4];
uint32_t g_answers = 0;
std::atomic<int> g_asked{0};  // requests in the slots

LONGLONG Now() {
    LARGE_INTEGER t{};
    QueryPerformanceCounter(&t);
    return t.QuadPart;
}
double MsATick() {
    static const double s_ms = [] {
        LARGE_INTEGER f{};
        QueryPerformanceFrequency(&f);
        return 1000.0 / static_cast<double>(f.QuadPart ? f.QuadPart : 1);
    }();
    return s_ms;
}
float Ms(LONGLONG from, LONGLONG to) {
    return static_cast<float>(static_cast<double>(to - from) * MsATick());
}

// ---- The call: the game's own, as its takedown makes it. 0 made, else the fault's code ----
using GiverFn = void(__fastcall*)(void* giver, void* edx);                       // its making, its end: thiscall, no arguments
using GiverPlayerFn = void(__fastcall*)(void* giver, void* edx, uint32_t player);  // ret 4
using DamageFn = void(__fastcall*)(void* victim, void* edx, void* info, void* giver);  // ret 8
stabkill::DamageInfo g_info;  // (16-aligned; the server's thread's alone)
stabkill::DamageGiver g_giver;
DWORD KillGuarded(const stabkill::Addr& a, uint32_t victim, uint32_t player) {
    DWORD code = 0;
    __try {
        reinterpret_cast<GiverFn>(static_cast<uintptr_t>(a.giverMake))(&g_giver, nullptr);
        reinterpret_cast<GiverPlayerFn>(static_cast<uintptr_t>(a.giverPlayer))(&g_giver, nullptr, player);
        g_giver.type = stabkill::kGiverType;
        reinterpret_cast<DamageFn>(static_cast<uintptr_t>(a.damage))(reinterpret_cast<void*>(static_cast<uintptr_t>(victim)), nullptr, &g_info, &g_giver);
        reinterpret_cast<GiverFn>(static_cast<uintptr_t>(a.giverEnd))(&g_giver, nullptr);
    } __except (code = GetExceptionCode(), EXCEPTION_EXECUTE_HANDLER) {
        return code ? code : 1;
    }
    return 0;
}

// ---- The men near (the frame's thread's, all from here on) ----
constexpr uint64_t kListMs = 100;
constexpr float kCloseLevel = 1.4f, kCloseUp = 2.4f;  // m from the blade's tip to his place: his body looked at
struct Body {
    knifehit::Man man;
    knifestab::Flesh flesh;
    knifestab::BoneMap map;
    knifestab::Bones bones = knifestab::Bones::kNone;
    bool close = false;
};
Body g_men[knifestab::kMost], g_menWas[knifestab::kMost];
int g_count = 0;
uint64_t g_listAt = 0;
float g_share = 0.0f;

void List(const float* eye, uint64_t now) {
    if (g_listAt && now >= g_listAt && now - g_listAt < kListMs)
        return;
    g_listAt = now;
    knifehit::Man men[knifestab::kMost];
    const int n = knifereact::NearMen(eye, now, men, knifestab::kMost, &g_share);
    const int was = g_count;
    for (int i = 0; i < was; ++i)
        g_menWas[i] = g_men[i];
    g_count = n;
    for (int i = 0; i < n; ++i) {
        g_men[i] = Body{};
        for (int k = 0; k < was; ++k)
            if (g_menWas[k].man.entity == men[i].entity)
                g_men[i].map = g_menWas[k].map;
        g_men[i].man = men[i];
    }
}
// Each of them as he is this frame; those near the blade (all: weapon.txt "knifestab look"'s line of him) with their flesh on.
void Bodies(const float* tip, bool all) {
    int n = 0;
    for (int i = 0; i < g_count; ++i) {
        Body& b = g_men[i];
        const uint32_t entity = b.man.entity;
        if (!knifereact::ReadMan(entity, b.man) || !b.man.live || !(b.man.health > 0.0f))
            continue;
        b.close = tip && std::hypot(b.man.at[0] - tip[0], b.man.at[2] - tip[2]) < kCloseLevel && std::fabs(b.man.at[1] - tip[1]) < kCloseUp;
        if (b.close || all) {
            knifehit::Man drawn;
            const uint32_t v = knifereact::DrawnMan(b.man, drawn);
            b.bones = knifestab::FleshOf(g_read, b.man, knifereact::ManBones(entity), g_share, b.map, b.flesh, &drawn, v);
        }
        if (n != i)
            g_men[n] = b;
        ++n;
    }
    g_count = n;
}
const Body* Find(uint32_t entity) {
    for (int i = 0; i < g_count; ++i)
        if (g_men[i].man.entity == entity)
            return &g_men[i];
    return nullptr;
}
bool Others(uint32_t than) {
    for (int i = 0; i < g_count; ++i)
        if (g_men[i].man.entity != than)
            return true;
    return false;
}

// ---- What's said once a man and a reason ----
struct Said {
    uint32_t entity = 0;
    int what = 0;
} g_saids[32];
int g_saidNext = 0;
bool SayOnce(uint32_t entity, int what) {
    for (const Said& s : g_saids)
        if (s.entity == entity && s.what == what)
            return false;
    g_saids[g_saidNext++ % 32] = {entity, what};
    return true;
}
constexpr int kSayNo = 100, kSayLook = 200;

const char* FromWord(float off) {
    return off < 0.0f ? "his facing not known" : off > 110.0f ? "from behind" : knifehit::MayTakedown(off) ? "from his side" : "from his front";
}
const char* const kHand[2] = {"left", "right"};
// "the right hand's knife 5.4 cm into an enemy's torso (standing, his bones, from behind: he faces 160 degrees off you, health 75, side 2 and yours 1)"
void Describe(char* text, size_t size, int hand, const knifestab::Stab& s, const Body* b, const stabkill::Who& w, Why why, float off) {
    char faces[48] = "";
    if (off >= 0.0f)
        std::snprintf(faces, sizeof(faces), ": he faces %.0f degrees off you", static_cast<double>(off));
    std::snprintf(text, size, "the %s hand's knife %.1f cm into %s %s at %.1f m/s (%s, %s, %s%s, health %.0f, side %d and yours %d)", kHand[hand == 0 ? 0 : 1],
                  static_cast<double>(s.depth * 100.0f), why == Why::kNone ? "an enemy's" : why == Why::kFriend ? "a friend's" : "a man's",
                  knifestab::PartWord(s.part), static_cast<double>(s.speed), b ? poseread::PoseName(b->man.pose) : "gone",
                  b ? knifestab::BonesWord(b->bones) : "his body not read", FromWord(off), faces, static_cast<double>(w.health), w.team, w.ownTeam);
}

// ---- The state ----
knifestab::State g_state;
knifestab::Held g_held;
struct Dying {
    knifestab::Kill k;
    knifestab::Stab stab;
    uint32_t serial = 0;
    LONGLONG in = 0;
    float rel[3] = {};
    char who[320] = "";
} g_dying[2];
uint32_t g_serial = 0;
int g_hand = -1;
void Stabbed(const Body& b, uint64_t now);  // (knifethrown.inl)
// The stab's own Fire: handed to the tap as a strike is, the game aimed at where the point went in meanwhile.
struct Fire {
    bool own = false, aim = false;
    int dying = -1;
    uint64_t till = 0;
    uint32_t entity = 0;
    float rel[3] = {}, at[3] = {};
} g_fire;
float g_facing[3] = {}, g_limit = 30.0f;  // (Facing)
bool g_aimable = false;
uint32_t g_swingOn = 0, g_swingFiredOn = 0;  // the swing's last strike's man, and the last whose Fire pressed, when
uint64_t g_swingFired = 0;

void Ask(Dying& d, uint64_t now) {
    if (++g_serial == 0)
        g_serial = 1;
    d.serial = g_serial;
    stabkill::Request r;
    r.serial = d.serial;
    r.victim = d.k.entity;
    r.life = god::SoldierSerial();
    r.at = now;
    std::memcpy(r.point, d.stab.point, sizeof(r.point));
    std::memcpy(r.way, d.stab.way, sizeof(r.way));
    std::lock_guard lock(g_mutex);
    stabkill::Request& slot = !g_request[0].serial ? g_request[0] : g_request[1];
    if (!slot.serial)
        g_asked.fetch_add(1, std::memory_order_release);
    slot = r;
}
// Whatever is asked and not served yet taken back. True: this one was.
bool Withdraw(uint32_t serial) {
    std::lock_guard lock(g_mutex);
    for (stabkill::Request& r : g_request)
        if (r.serial && r.serial == serial) {
            r = stabkill::Request{};
            g_asked.fetch_sub(1, std::memory_order_release);
            return true;
        }
    return false;
}
bool Answered(uint32_t serial, Answer& out) {
    std::lock_guard lock(g_mutex);
    for (const Answer& a : g_answer)
        if (a.serial && a.serial == serial) {
            out = a;
            return true;
        }
    return false;
}

void HandFire(int dying, uint32_t entity, const float* rel, const float* at, uint64_t now) {
    g_fire = Fire{};
    g_fire.own = g_fire.aim = true;
    g_fire.dying = dying;
    g_fire.till = now + knifestrike::kAimMs;
    g_fire.entity = entity;
    std::memcpy(g_fire.rel, rel, sizeof(g_fire.rel));
    std::memcpy(g_fire.at, at, sizeof(g_fire.at));
    knifereact::HitFast(now);
}

// Those stabbed and not yet dead. barred: nothing is begun, what isn't served taken back. fire: his Fire to be handed over now (its index, else -1).
int Die(uint64_t now, bool barred) {
    int fire = -1;
    for (int i = 0; i < 2; ++i) {
        Dying& d = g_dying[i];
        if (!d.k.on)
            continue;
        if (barred && (!d.k.called || Withdraw(d.serial))) {
            d.k.on = false;
            Log("Knife stab: %s: let go of: a scene, a seat, a load or the knife put away before the game's damage was called", d.who);
            continue;
        }
        knifehit::Man m;
        const bool known = knifereact::ReadMan(d.k.entity, m), alive = known && m.health > 0.0f;
        for (int k = 0; k < 3 && known; ++k)
            d.stab.point[k] = d.rel[k] + m.at[k];
        Answer a;
        const bool back = d.k.called && Answered(d.serial, a);
        const Do what = knifestab::KillStep(d.k, now, static_cast<uint64_t>(g_words.wait), known, alive, !back ? 0 : !a.made ? -1 : a.after > 0.0f ? 2 : 1);
        const double ms = static_cast<double>(Ms(d.in, back ? a.at : Now()));
        switch (what) {
        case Do::kFire: fire = i; break;
        case Do::kCall: Ask(d, now); break;
        case Do::kKilled:
            Log("Knife stab: %s: killed by the game's own takedown damage %.0f ms after the point was in (his health %.0f before it, %.0f after; the call took "
                "%.2f ms)", d.who, ms, static_cast<double>(a.before), static_cast<double>(a.after), static_cast<double>(a.micros) / 1000.0);
            if (barred || d.k.wantsFire || g_words.fire < 2 || g_fire.own)
                break;
            // ("knifestabfire 2": the knife's own attack on him after, for its blood and its sound. With nobody else within 4 m: it can't begin the
            // game's takedown on a dead man, but on another it could, or land on him.)
            if (Others(d.k.entity)) {
                Log("Knife stab: no Fire of the knife's after it: another man within 4 m of you (it could land on him, or begin the game's takedown on him)");
                break;
            }
            HandFire(-1, d.k.entity, d.rel, d.stab.point, now);
            fire = i;
            break;
        case Do::kLives:
            Log("Knife stab: %s: STILL ALIVE after the game's own takedown damage (health %.0f before, %.0f after): the mission keeps him", d.who,
                static_cast<double>(a.before), static_cast<double>(a.after));
            break;
        case Do::kGames: Log("Knife stab: %s: killed by the knife's own hit (the game's Fire) %.0f ms after the point was in", d.who, ms); break;
        case Do::kGone: Log("Knife stab: %s: dead or gone %.0f ms after, before the game's damage was called", d.who, ms); break;
        case Do::kLost:
            Withdraw(d.serial);
            Log("Knife stab: %s: NOT killed: %s", d.who, !back ? "the game's server thread didn't take it up in 0.4 s" : a.late ? "taken up too late, or for another life of "
                "yours" : stabkill::WhyWord(a.why));
            break;
        default: break;
        }
    }
    return fire;
}

// weapon.txt "knifestab look": each man near, once, and again as the reason against him changes.
void LookLines(uint32_t own) {
    for (int i = 0; i < g_count; ++i) {
        const Body& b = g_men[i];
        stabkill::Who w;
        const Why why = stabkill::Judge(g_read, g_addr, own, b.man.entity, g_words.unarmed, w);
        if (!SayOnce(b.man.entity, kSayLook + static_cast<int>(why) * 8 + b.man.pose))
            continue;
        Log("Knife stab look: %08X, %s %.1f m off your eye's place: %s (side %d and yours %d; health %.1f; his player %08X, yours %08X; %d weapons; state %08X %s, "
            "immortal bytes %d %d, kept alive %d, +544 %d, +4CC %d); %s, head %.2f m and knee %.2f m over his feet; bones \"%s\"",
            b.man.entity, poseread::PoseName(b.man.pose), static_cast<double>(std::hypot(b.man.at[0] - g_state.eye[0], b.man.at[2] - g_state.eye[2])),
            why == Why::kNone ? "a stab would kill him" : stabkill::WhyWord(why), w.team, w.ownTeam, static_cast<double>(w.health), w.victimPlayer, w.ownPlayer,
            w.weapons, w.state, w.living ? "living" : "NOT a living one", w.immortal, w.immortal2, w.fake, w.mortal, w.noTake, knifestab::BonesWord(b.bones),
            static_cast<double>(b.flesh.headUp), static_cast<double>(b.flesh.shinUp), b.map.names);
    }
}

void Prove() {
    if (g_proved.load(std::memory_order_relaxed) != 0 || !gamebuild::Known())
        return;
    if (!g_anyBase && gamebuild::Current() == gamebuild::kUpdate1210)
        g_addr = stabkill::u1210::GameAddr(), g_table = stabkill::u1210::GameTable();
    const uint32_t base = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr)));
    const char* no = !g_anyBase && base != stabkill::kImageBase ? "its image's place (0x400000)" : stabkill::NotAsRead(g_read, g_addr, g_table);
    g_proved.store(no ? -1 : 1, std::memory_order_relaxed);
    if (no)
        Log("Knife stab: %s isn't as read in this bf3.exe: no stab kills this session (the swings as they are)", no);
    else
        Log("Knife stab: the game's own takedown damage is as read (%d pieces of code): the knife's point into an enemy kills him%s", g_table.codes,
            g_words.look ? " (\"knifestab look\": only said, nothing called)" : "");
}

}  // namespace

bool Word(const char* line) {
    const char* at = nullptr;
    int v = 1;
    const auto word = [&](const char* name) {
        at = weaponwords::WordAt(line, name);
        v = 1;
        if (at)
            sscanf_s(at + std::strlen(name), "%d", &v);
        return at != nullptr;
    };
    if (word("knifestab")) {
        g_reading.look = weaponwords::WordAt(at, "look") != nullptr;
        g_reading.test = weaponwords::WordAt(at, "test") != nullptr;
        g_reading.mode = v != 0 ? 1 : 0;
    } else if (word("knifestabwait")) {
        g_reading.wait = std::clamp(v, 0, 1000);
    } else if (word("knifestabfire")) {
        g_reading.fire = std::clamp(v, 0, 2);
    } else if (word("knifestabunarmed")) {
        g_reading.unarmed = v != 0;
    } else {
        return false;
    }
    return true;
}

void WordsEnd() {
    const bool same = g_words == g_reading;
    g_words = g_reading;
    g_reading = Words{};
    g_unarmed.store(g_words.unarmed, std::memory_order_relaxed);
    g_on.store(g_words.mode != 0, std::memory_order_relaxed);
    g_calls.store(g_words.mode != 0 && !g_words.look, std::memory_order_relaxed);
    if (same && (g_said || !g_words.mode))
        return;
    g_said = true;
    if (!g_words.mode)
        Log("Knife stab: off (weapon.txt knifestab 0%s)", stabkill::kOnByDefault ? "" : ", or no line");
    else
        Log("Knife stab: on%s%s: the knife's point %.0f cm into an enemy kills him at once, from any side, by the game's own takedown damage; from his front the knife's "
            "own Fire for its blood and its sound %s, the damage %d ms after the point is in if he still lives%s (weapon.txt knifestab, knifestabwait, "
            "knifestabfire %d, knifestabunarmed %d)", g_words.look ? " TO LOOK ONLY (nothing of the game's called)" : "",
            g_words.test ? ", A TEST with the stand-in: a thrust at the nearest man every 3 s" : "", static_cast<double>(knifestab::kNeed * 100.0f),
            g_words.fire ? "first" : "never", g_words.wait,
            g_words.fire > 1 ? "; from his side or behind that Fire after his death, with nobody else near" : "", g_words.fire, g_words.unarmed ? 1 : 0);
}

bool On() {
    return g_words.mode != 0 && g_proved.load(std::memory_order_relaxed) == 1 && !g_dead.load(std::memory_order_relaxed);
}
bool Wanted() {
    return g_calls.load(std::memory_order_relaxed) && g_proved.load(std::memory_order_relaxed) == 1 && !g_dead.load(std::memory_order_relaxed);
}

void GameTick(uint32_t own, bool firePrompt) {
    g_tickAt.store(GetTickCount64(), std::memory_order_relaxed);
    g_firePrompt.store(firePrompt, std::memory_order_relaxed);
    if (!g_asked.load(std::memory_order_acquire) || g_dead.load(std::memory_order_relaxed) || !own)
        return;
    const DWORD me = GetCurrentThreadId();
    DWORD first = 0;
    if (!g_thread.compare_exchange_strong(first, me, std::memory_order_relaxed) && first != me) {
        DWORD none = 0;
        g_otherThread.compare_exchange_strong(none, me, std::memory_order_relaxed);  // (said by the frame's thread)
        return;
    }
    stabkill::Request r;
    {
        std::unique_lock lock(g_mutex, std::try_to_lock);
        if (!lock)
            return;  // (the next tick)
        stabkill::Request& slot = g_request[1].serial && (!g_request[0].serial || g_request[1].serial < g_request[0].serial) ? g_request[1] : g_request[0];
        if (!slot.serial)
            return;
        r = slot;
        slot = stabkill::Request{};
        g_asked.fetch_sub(1, std::memory_order_release);
    }
    Answer a;
    a.serial = r.serial;
    a.late = !stabkill::Fresh(r, GetTickCount64(), god::SoldierSerial()) || !g_calls.load(std::memory_order_relaxed);
    if (!a.late) {
        stabkill::Who w;
        a.why = stabkill::Judge(g_read, g_addr, own, r.victim, g_unarmed.load(std::memory_order_relaxed), w);
        a.before = a.after = w.health;
        if (a.why == Why::kNone) {
            stabkill::Fill(g_info, r.point, r.way, w.health);
            const LONGLONG t0 = Now();
            const DWORD fault = KillGuarded(g_addr, r.victim, w.ownPlayer);
            a.at = Now();
            a.micros = Ms(t0, a.at) * 1000.0f;
            a.made = 1;
            if (fault) {
                g_fault.store(fault, std::memory_order_relaxed);
                g_dead.store(true, std::memory_order_release);
            }
            float left = 0.0f;
            a.after = stabkill::Word(g_read, r.victim) == g_addr.soldierVt && camera::SafeRead(r.victim + stabkill::kHealthAt, &left, 4) && std::isfinite(left) ? left : 0.0f;
        }
    }
    std::lock_guard lock(g_mutex);
    g_answer[g_answers++ % 4] = a;
}

void OnFrame() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kCampaignFixes))  // (the campaign's alone: docs/UPSTREAM-SYNC.md)
        return;
    if (g_words.mode)
        Prove();
    static bool s_saidDead = false, s_saidOther = false;
    if (g_dead.load(std::memory_order_acquire) && !s_saidDead) {
        s_saidDead = true;
        Log("Knife stab: the game faulted in its own damage (%08lX): no stab kills any more this session", g_fault.load(std::memory_order_relaxed));
    }
    if (const DWORD other = g_otherThread.load(std::memory_order_relaxed); other && !s_saidOther) {
        s_saidOther = true;
        Log("Knife stab: a tick came on another thread (%lu, the server's is %lu): nothing done on it", other, g_thread.load(std::memory_order_relaxed));
    }
}

void Facing(const float* seenFrom, float limitDeg) {
    g_aimable = seenFrom != nullptr;
    g_limit = limitDeg;
    for (int i = 0; i < 3 && seenFrom; ++i)
        g_facing[i] = -seenFrom[i * 4 + 2];
}

knifestrike::Out Step(knifestrike::State& s, const knifestrike::In& in, const knifestrike::Out& swing) {
    static uint64_t s_tickless = 0;  // since when the server's thread hasn't been heard of
    if (!On()) {
        s_tickless = in.nowMs;  // (nothing listens to it meanwhile: not a silence of its own, 2026-12-22 06:57)
        if (g_state.hand >= 0 || g_dying[0].k.on || g_dying[1].k.on || g_fire.own || g_fire.aim)
            Away(in);
        return swing;
    }
    knifestrike::Out o = swing;
    const uint64_t now = in.nowMs, tick = g_tickAt.load(std::memory_order_relaxed);
    // (The server's thread not heard of: the game paused, a load, or its hook not in: no stab.)
    const bool ticking = g_words.look || (now >= tick ? now - tick : 0) < 500;
    if (ticking || in.barred)
        s_tickless = now;
    else if (now - s_tickless > 10000 && s_tickless && SayOnce(0, kSayNo))
        Log("Knife stab: the game's server thread hasn't been heard of for 10 s (pickups.cpp's hook not in, or the game paused): no stab kills meanwhile");
    if (static unsigned s_life = 0; s_life != god::SoldierSerial()) {  // (a new life, a load: every man said afresh)
        s_life = god::SoldierSerial();
        std::memset(g_saids, 0, sizeof(g_saids));
    }
    const bool barred = in.barred || in.scene || in.hand < 0 || !ticking || input::KnifeStandsAside() || g_firePrompt.load(std::memory_order_relaxed);
    knifestab::In si;
    si.nowMs = now;
    si.barred = barred;
    si.hand = g_hand = in.hand;
    si.seen = in.placed && (in.seen || in.tracked);
    std::memcpy(si.guard, in.guard, sizeof(si.guard));
    std::memcpy(si.tip, in.tip, sizeof(si.tip));
    std::memcpy(si.eye, in.eye, sizeof(si.eye));
    si.speed = in.speed, si.angular = in.angular, si.tipArm = in.tipArm;
    const uint32_t own = static_cast<uint32_t>(god::PlayerServerSoldier());
    const bool eye = knifehit::Finite3(in.eye);
    if (!barred && eye) {
        List(in.eye, now);
        const bool test = g_words.test && input::StandingIn();
        Bodies(si.seen ? in.tip : nullptr, g_words.look || test);
        if (test) {
            const Body* nearest = nullptr;
            float best = 2.0f;
            for (int i = 0; i < g_count; ++i)
                if (const float d = std::hypot(g_men[i].man.at[0] - in.eye[0], g_men[i].man.at[2] - in.eye[2]); d < best)
                    best = d, nearest = &g_men[i];
            if (nearest && knifestab::TestBlade(now, in.eye, nearest->flesh, si.guard, si.tip, &si.speed)) {
                si.seen = true;
                for (int i = 0; i < g_count; ++i)
                    g_men[i].close = true;
            }
        }
        for (int i = 0; i < g_count; ++i) {
            knifestab::Near& n = si.man[si.men++];
            n.entity = g_men[i].man.entity;
            std::memcpy(n.at, g_men[i].man.at, sizeof(n.at));
            n.flesh = g_men[i].close ? &g_men[i].flesh : nullptr;
        }
    } else if (barred) {
        g_count = 0;
        g_listAt = 0;
    }
    if (g_state.wall.serial) {
        ground::SweepHit h;
        si.castBack = ground::SweepBack(g_state.wall.serial, h);
        si.castHit = h.hit;
        si.castAlong = h.along;
    }
    const knifestab::Out k = knifestab::Step(g_state, si);
    if (k.ask)
        knifestab::Asked(g_state, ground::Sweep(in.eye, k.askTo, knifestrike::kFlags | 0x20u), now);  // (0x20: not the characters)
    if (g_words.look && !barred)
        LookLines(own);
    if (k.no != knifestab::No::kNone && SayOnce(k.in.entity, kSayNo + static_cast<int>(k.no)))
        Log("Knife stab: the %s hand's knife %.1f cm into a man's %s: refused: %s", kHand[in.hand == 0 ? 0 : 1], static_cast<double>(k.in.depth * 100.0f),
            knifestab::PartWord(k.in.part), knifestab::NoWord(k.no));
    uint32_t stabbed = 0;
    if (k.stab) {
        const Body* b = Find(k.in.entity);
        stabkill::Who w;
        const Why why = stabkill::Judge(g_read, g_addr, own, k.in.entity, g_words.unarmed, w);
        const float off = b ? knifehit::FacingOff(b->man, in.eye) : -1.0f;
        char who[320];
        Describe(who, sizeof(who), in.hand, k.in, b, w, why, off);
        if (why != Why::kNone) {
            knifestab::Refused(g_state);
            if (SayOnce(k.in.entity, static_cast<int>(why)))
                Log("Knife stab: %s: refused: %s", who, stabkill::WhyWord(why));
        } else {
            input::Buzz(in.hand, 0.8f, 0.06f);
            const bool front = !knifehit::MayTakedown(off);
            if (g_words.look) {
                Log("Knife stab look: %s: would be killed now%s", who, front ? ", the knife's own Fire first" : ", no Fire");
            } else {
                stabbed = k.in.entity;
                Dying& d = g_dying[g_dying[0].k.on ? 1 : 0];
                d = Dying{};
                d.stab = k.in;
                d.in = Now() - static_cast<LONGLONG>(static_cast<double>(now - k.in.at) / MsATick());  // (the wall's answer may have been awaited)
                std::memcpy(d.rel, k.in.rel, sizeof(d.rel));
                std::memcpy(d.who, who, sizeof(d.who));
                if (b)
                    Stabbed(*b, now);
                knifestab::KillBegin(d.k, k.in.entity, now, now, front, g_words.fire, g_swingFiredOn == k.in.entity ? g_swingFired : 0);
                knifestrike::Spend(s);  // (this swing has done its work: none of its contacts presses again)
                s.lastStrike = now ? now : 1;
            }
        }
    }
    if (k.pulseOut)
        input::Buzz(in.hand, 0.35f, 0.04f);
    // The swing's strike that would begin the game's takedown on the man the point is heading into, held back a moment.
    if (barred) {
        g_held.on = false;
    } else if (!g_words.look) {
        bool behind = false;
        if (o.strike && o.kind == knifestrike::Kind::kSoldier && !stabbed)
            if (const Body* b = Find(o.entity))
                behind = knifehit::MayTakedown(knifehit::FacingOff(b->man, in.eye));
        knifestab::Hold(g_held, s, o, k.heading, behind, stabbed, now);
    }
    if (o.strike)
        g_swingOn = o.kind == knifestrike::Kind::kSoldier ? o.entity : 0;
    int fire = Die(now, barred);
    // (Its aim: where the point went in, else the nearest point of him within the aim's limit of where the head faces, as a swing's; none, no Fire: it
    // would land on whoever stands that way.)
    float at[3] = {};
    if (fire >= 0) {
        Dying& d = g_dying[fire];
        const Body* const b = Find(d.k.entity);
        const auto within = [&](const float* p) {
            const float way[3] = {p[0] - in.eye[0], p[1] - in.eye[1], p[2] - in.eye[2]};
            return g_aimable && eye && knifestrike::WithinAim(way, g_facing, g_limit);
        };
        std::memcpy(at, d.stab.point, sizeof(at));
        bool good = within(at);
        for (int k = 0; !good && b && knifehit::AimPoint(knifehit::BodyOf(b->man, g_share), d.stab.point, k, at); ++k)
            good = within(at);
        if (!good) {
            knifestab::KillFired(d.k, false);  // (the game's damage called the next frame)
            if (!d.k.on)
                g_fire = Fire{};
            fire = -1;
        }
    }
    if (fire >= 0) {
        const Dying& d = g_dying[fire];
        float rel[3];
        for (int i = 0; i < 3; ++i)
            rel[i] = d.rel[i] + at[i] - d.stab.point[i];
        if (d.k.on)
            HandFire(fire, d.k.entity, rel, at, now);
        else
            std::memcpy(g_fire.rel, rel, sizeof(rel)), std::memcpy(g_fire.at, at, sizeof(at));
        o.strike = true;
        o.kind = knifestrike::Kind::kSoldier;
        std::memcpy(o.point, at, sizeof(o.point));
        o.speed = d.stab.speed;
        o.distance = knifestrike::Distance(at, in.eye);
        o.material = -1;
        o.entity = d.k.entity;
        o.hand = in.hand;
        o.fromEye = false;
    }
    // The game aimed at where it went in while that Fire's hit is on its way.
    if (barred || now >= g_fire.till)
        g_fire.aim = false;
    if (g_fire.aim) {
        if (const Body* b = Find(g_fire.entity))
            for (int i = 0; i < 3; ++i)
                g_fire.at[i] = g_fire.rel[i] + b->man.at[i];
        o.aim = true;
        std::memcpy(o.aimAt, g_fire.at, sizeof(o.aimAt));
    }
    return o;
}

void Away(const knifestrike::In& in, bool letGo) {
    if (g_state.hand >= 0) {
        knifestab::In si;
        si.nowMs = in.nowMs;
        si.barred = true;
        knifestab::Step(g_state, si);
    }
    g_held.on = false;
    g_fire = Fire{};
    if (letGo && !in.scene && On() && (g_dying[0].k.on || g_dying[1].k.on)) {
        g_fire.own = true;  // (no Fire of the knife's after his death: it's in no hand)
        if (const int fire = Die(in.nowMs, false); fire >= 0)
            knifestab::KillFired(g_dying[fire].k, false);  // (nor before it: the game's damage called the next frame)
        g_fire = Fire{};
    } else if (g_dying[0].k.on || g_dying[1].k.on) {
        Die(in.nowMs, true);
    }
    g_count = 0;
    g_listAt = 0;
    // ("knifestab look": the men near said with no knife out too.)
    float eye[3];
    if (g_words.look && On() && !in.scene && skin::GameShotEye(eye) && knifehit::Finite3(eye)) {
        static uint64_t s_at = 0;
        if (in.nowMs - s_at < 500)
            return;
        s_at = in.nowMs;
        List(eye, in.nowMs);
        Bodies(nullptr, true);
        std::memcpy(g_state.eye, eye, sizeof(g_state.eye));
        LookLines(static_cast<uint32_t>(god::PlayerServerSoldier()));
    }
}

bool OwnFire() {
    return g_fire.own;
}

bool Testing() {
    return On() && g_words.test && !g_words.look;
}

void Pressed(bool pressed) {
    if (g_fire.own) {
        g_fire.own = false;
        if (!pressed)
            g_fire.aim = false;
        if (g_fire.dying >= 0)
            knifestab::KillFired(g_dying[g_fire.dying].k, pressed);
        return;
    }
    if (pressed)
        g_swingFiredOn = g_swingOn, g_swingFired = GetTickCount64();
}

#include "knifethrown.inl"  // (weapon.txt "knifefree": the knife thrown at a man)

}  // namespace stabkillrun
