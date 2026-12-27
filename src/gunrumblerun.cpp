#include "gunrumblerun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cstdio>
#include <iterator>

#include "at4shot.h"
#include "buzzrun.h"
#include "cabinrun.h"
#include "camera.h"
#include "crewrun.h"
#include "gamebuild.h"
#include "god.h"
#include "input.h"
#include "log.h"
#include "menustate.h"
#include "mountseat.h"
#include "roofrun.h"
#include "tankrun.h"

namespace {

using namespace gunrumble;

constexpr gamebuild::Rva kFiringType = 0x1DAD810;  // a WeaponFiring's class (ammo.cpp's own)
constexpr int kWeapons = 16;
constexpr double kLooks[] = {0.0, 0.5, 1.5, 4.0, 10.0};  // seconds in the seat: looked for its weapons, again while one of this seat's isn't found
constexpr double kReckonFrom = 1.6;                      // ... then that one's shots are reckoned from the trigger

SRWLOCK g_lock = SRWLOCK_INIT;
Words g_words;

struct Run {
    Seat seat = Seat::kNone;
    uint32_t vehicle = 0;
    unsigned life = 0;
    int entry = -1;
    double since = 0.0, readAt = 0.0;
    int looks = 0, count = 0;
    Weapon weapon[kWeapons];
    Counter counter[kWeapons];
    Dry dry[kWeapons];
    int mine = 0;  // of this seat among them
    Gun missing = Gun::kNone;  // ... and the one of this seat's that isn't, with another found
    bool had = false;          // (MissingInUse's)
    Grip grip[2];
    bool saidReckoned = false, saidFirst = false, changed = false;
    Reckoned reckoned;
    Dry reckonedDry;
    double firedAt = -1e9, pressedAt = -1e9, shotAt = -1e9;
    bool fire = false;
    bool taken = false;  // one of the seat's guns had the trigger in this pull and could fire
    int saidSilent = 0, lost = 0;
    int shots = 0, beats = 0;  // the seat's
    double seconds = 0.0;
};
Run g_run;
Mixer g_mixer;
// Told by the seats, on whichever thread runs them; taken up by Frame.
std::atomic<int> g_tell[2] = {};  // 1 took, 2 left
std::atomic<int> g_holds{0};      // bit 0 left, bit 1 right
std::atomic<double> g_heldAt{-1e9};

// "gunrumblelog"'s second.
struct Second {
    double from = 0.0, lastBeat = -1.0, least = 1e9, most = 0.0;
    int shots = 0, beats = 0, sent[2] = {}, refused[2] = {};
    float strength[2] = {}, length = 0.0f;
    Gun gun = Gun::kNone;
};
Second g_second;
double g_beatBefore = -1e9;

double Now() {
    static LARGE_INTEGER frequency{};
    if (!frequency.QuadPart)
        QueryPerformanceFrequency(&frequency);
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) / static_cast<double>(frequency.QuadPart);
}

struct Reader {
    bool operator()(uint32_t address, void* out, size_t size) const {
        return address >= 0x10000 && address <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(address, out, size);
    }
};

const Image& TheImage() {
    static Image image;
    if (!image.from) {
        const auto base = reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr));
        const auto dos = reinterpret_cast<const IMAGE_DOS_HEADER*>(base);
        const auto nt = reinterpret_cast<const IMAGE_NT_HEADERS*>(base + dos->e_lfanew);
        image.to = static_cast<uint32_t>(base + nt->OptionalHeader.SizeOfImage);
        image.firing = static_cast<uint32_t>(base + kFiringType);
        image.function = static_cast<uint32_t>(static_cast<uintptr_t>(at4shot::kFiringVtable));
        image.from = static_cast<uint32_t>(base);
    }
    return image;
}

Seat SeatOf(const mountgun::SeatRead& read, bool gunner) {
    if (!read.known || !read.vehicle || !read.controls)
        return Seat::kNone;
    if (roofrun::AtGun())
        return Seat::kGunner;
    if (roofrun::InSeat() || crewrun::Drone() || crewrun::SeatNow() == crewseats::Seat::kInside)
        return Seat::kNone;  // (no gun of his there)
    const jetseat::Kind jet = mountseat::Jet();
    if (jet != jetseat::Kind::kNone)
        return jet == jetseat::Kind::kPod ? Seat::kJetPod : Seat::kJetBack;
    if (tankrun::Driving())
        return Seat::kTank;
    return gunner ? Seat::kGunner : Seat::kOther;
}

void SayWeapons(const mountgun::SeatRead& read) {
    Run& r = g_run;
    char list[700] = "";
    int used = 0;
    for (int i = 0; i < r.count && used < static_cast<int>(sizeof(list)) - 120; ++i) {
        const Weapon& w = r.weapon[i];
        used += std::snprintf(list + used, sizeof(list) - used, "%s%s%s (%.0f a minute, magazine %d, heat %.3f a round, reload %.1f s) at %08X", i ? "; " : "",
                              Fits(r.seat, w.gun) ? "" : "not this seat's: ", GunName(w.gun), w.numbers.rate, w.numbers.magazine, w.numbers.heat, w.numbers.reload, w.firing);
    }
    Log("Gun rumble: in %s (entry %d of \"%s\"): %d of the vehicle's %d weapons felt in the hands, a beat for each round the game's own firing state fires%s%s", SeatName(r.seat),
        read.entry, read.name ? read.name : "?", r.mine, r.count, r.count ? ": " : "", list);
}

void SaySecond(double now) {
    Second& s = g_second;
    char gaps[64] = "";
    if (s.most > 0.0)
        std::snprintf(gaps, sizeof(gaps), ", %.0f to %.0f ms from beat to beat", s.least * 1000.0, s.most * 1000.0);
    Log("Gun rumble: %s, the last %.1f s: %d shots, %d beats of %.0f ms%s; the left hand %d sent at %.2f, %d not; the right %d sent at %.2f, %d not", GunName(s.gun),
        now - s.from, s.shots, s.beats, s.length * 1000.0f, gaps, s.sent[0], s.strength[0], s.refused[0], s.sent[1], s.strength[1], s.refused[1]);
    s = Second{};
}

void Carry(const Out& o, const Words& w, double now) {
    for (int i = 0; i < 2; ++i) {
        if (o.what[i] == Out::kStop) {
            input::BuzzStop(i);
        } else if (o.what[i] == Out::kPulse) {
            const float amplitude = std::min(o.amplitude[i] * w.strength, 1.0f);
            const bool sent = amplitude > 0.0f && input::BuzzBeat(i, amplitude, o.seconds[i], w.hertz, w.strength);
            if (o.shot[i]) {
                ++(sent ? g_second.sent : g_second.refused)[i];
                g_second.strength[i] = amplitude, g_second.length = o.seconds[i];
            } else if (o.tap[i] && w.log) {
                Log("Gun rumble: a tap in the %s hand, %.2f for %.0f ms%s", i ? "right" : "left", amplitude, o.seconds[i] * 1000.0f, sent ? "" : " (not sent: no controller for it, or nobody in the headset)");
            }
        }
    }
    if (o.beats) {
        ++g_second.beats, ++g_run.beats;
        const double gap = now - g_beatBefore;
        if (gap < 0.5)
            g_second.least = std::min(g_second.least, gap), g_second.most = std::max(g_second.most, gap);
        g_beatBefore = now;
    }
}

void LeaveSeat(double now, bool log) {
    Run& r = g_run;
    if (log && g_second.shots)
        SaySecond(now);  // (the last part of a second, before the next seat's could be added to it)
    g_second = Second{};
    g_beatBefore = -1e9;
    if (r.seat != Seat::kNone && r.shots)
        Log("Gun rumble: %s left after %.1f s: %d shots, %d beats", SeatName(r.seat), now - r.since, r.shots, r.beats);
    r = Run{};
}

}  // namespace

namespace gunrumblerun {

void Frame(const mountgun::SeatRead& read, uint32_t vehicle, bool gunner) {
    Words w;
    AcquireSRWLockShared(&g_lock);
    w = g_words;
    ReleaseSRWLockShared(&g_lock);
    Run& r = g_run;
    const Seat seat = w.on ? SeatOf(read, gunner) : Seat::kNone;
    if (seat == Seat::kNone && r.seat == Seat::kNone) {
        g_tell[0] = g_tell[1] = 0;
        return;
    }
    const double now = Now();
    const unsigned life = god::SoldierSerial();
    if (!read.known && r.seat != Seat::kNone && now - r.readAt < 3.0) {  // (the seat not read for a moment: its pulses end, its weapons are kept)
        Carry(g_mixer.Step(In{now}), w, now);
        return;
    }
    if (seat != r.seat || vehicle != r.vehicle || life != r.life || read.entry != r.entry) {
        Carry(g_mixer.Step(In{now}), w, now);  // (every pulse ends with the seat, a load or a death)
        LeaveSeat(now, w.log);
        if (seat == Seat::kNone)
            return;
        r.seat = seat, r.vehicle = vehicle, r.life = life, r.entry = read.entry, r.since = now;
    }
    r.readAt = now;
    // Its weapons.
    if ((!r.mine || r.missing != Gun::kNone) && r.looks < static_cast<int>(std::size(kLooks)) && now - r.since >= kLooks[r.looks]) {
        ++r.looks;
        Weapon found[kWeapons];
        const int count = Find(Reader{}, TheImage(), vehicle, found, kWeapons);
        const int mine = static_cast<int>(std::count_if(found, found + count, [&](const Weapon& one) { return Fits(seat, one.gun); }));
        if (mine > r.mine || (!r.mine && count != r.count)) {  // (more than were known; else those are kept, their counts too)
            std::copy(found, found + count, r.weapon);
            r.count = count, r.mine = mine;
            r.missing = mine ? Missing(seat, r.weapon, count) : Gun::kNone;
            for (Counter& c : r.counter)
                c = {};
            for (Dry& d : r.dry)
                d = {};
            SayWeapons(read);
        }
    }
    const bool fire = input::FireButtonHeld();
    if (fire && !r.fire)
        r.pressedAt = now;
    r.fire = fire;
    if (fire)
        r.firedAt = now;

    In in;
    in.now = now;
    in.alive = !menustate::Up();
    in.least = std::max(buzzrun::Least(0), buzzrun::Least(1));
    int shots = 0;
    bool anyHeld = false;
    // A gun's shots by the trigger alone.
    const auto reckon = [&](Gun gun, bool trigger) {
        bool cant = false;
        const int n = Reckon(r.reckoned, ReckonedData(gun), trigger, now, cant);
        if (n)
            shots += n, in.gun = gun;
        in.dry = r.reckonedDry.Step(trigger, true, cant, r.reckoned.over, n > 0, now) || in.dry;
    };
    if (r.mine && !w.trigger) {
        for (int i = 0; i < r.count; ++i) {
            const Weapon& one = r.weapon[i];
            if (!Fits(seat, one.gun))
                continue;
            Reading s;
            if (!ReadState(Reader{}, one.firing, one.data, s)) {
                const bool again = ++r.lost < 5;
                Log("Gun rumble: %s at %08X isn't there any more (its memory is another's): %s", GunName(one.gun), one.firing,
                    again ? "looked for again" : "the fifth time in this seat, the shots go by the trigger from here");
                r.mine = r.count = 0;
                r.missing = Gun::kNone;
                r.looks = again ? 1 : static_cast<int>(std::size(kLooks));
                r.since = now;
                break;
            }
            const int n = Shots(r.counter[i], one.numbers, s, now);
            const bool his = now - r.firedAt <= AfterTrigger(one.numbers);
            if (n && his)
                shots += n, in.gun = one.gun;
            anyHeld = anyHeld || s.held;
            const bool loads = Loads(r.taken, fire, one.numbers, s);
            if (r.dry[i].Step(fire, s.held || loads, CantFire(one.numbers, s), s.over, n > 0, now))
                in.dry = true;
        }
        if (r.missing != Gun::kNone && now - r.since > kReckonFrom) {
            const bool tank = seat == Seat::kTank;
            if (!r.saidReckoned) {
                r.saidReckoned = true;
                Log("Gun rumble: %s isn't among this vehicle's weapons (%s): %s", GunName(r.missing), SeatName(seat),
                    tank ? "its shots reckoned from the trigger while it's the gun in use" : "its shots aren't felt");
            }
            if (tank) {
                const bool its = MissingInUse(r.changed, r.had, r.missing, fire, anyHeld, now - r.pressedAt);
                reckon(r.missing, fire && its);
            }
        }
        if (fire && !shots && !in.dry && r.saidSilent < 3 && now - r.pressedAt > 1.0 && now - r.shotAt > 1.5 && r.pressedAt > r.shotAt) {
            ++r.saidSilent;
            r.shotAt = now;  // (said once a pull at the most)
            Log("Gun rumble: the trigger held for a second and no round read from the game%s (nothing felt; if the gun was firing, weapon.txt \"gunrumblefrom 1\" goes by "
                "the trigger)",
                anyHeld ? ", which has the trigger" : ", which doesn't have the trigger");
        }
    } else if (w.trigger || now - r.since > kReckonFrom) {
        Gun gun = seat == Seat::kTank ? r.changed ? Gun::kTankGun : Gun::kCannon : seat == Seat::kGunner ? Gun::kFifty : seat == Seat::kJetBack || seat == Seat::kJetPod ? Gun::kMissile : Gun::kNone;
        if (gun != Gun::kNone) {
            if (!r.saidReckoned) {
                r.saidReckoned = true;
                Log("Gun rumble: %s: the shots reckoned from the trigger by the gun's rate, heat and reload, not read from the game (%s)", SeatName(seat),
                    w.trigger ? "weapon.txt gunrumblefrom 1" : "none of its weapons found in the vehicle's memory");
            }
            reckon(gun, fire);
        }
    }
    in.shots = shots;
    if (shots) {
        r.shots += shots;
        r.shotAt = now;
        if (seat == Seat::kTank && in.gun == Gun::kCannon)
            cabinrun::Shot();  // (the tank rocks back round him as he sits in it)
        if (!r.saidFirst) {
            r.saidFirst = true;
            Log("Gun rumble: the first shot of this seat: %s, %.0f ms after the trigger", GunName(in.gun), (now - r.pressedAt) * 1000.0);
        }
    }

    // The hands: those on the handles (where nobody tells of them the squeezed ones); in the tank and the jet both.
    bool hold[2] = {true, true};
    int taps[2] = {};
    if (seat == Seat::kGunner || seat == Seat::kOther) {
        const bool told = now - g_heldAt.load() < 0.5;
        for (int i = 0; i < 2; ++i)
            if (input::SqueezeRead(i))
                taps[i] = r.grip[i].Step(input::Squeeze(i));
        const bool grip[2] = {r.grip[0].on, r.grip[1].on};
        HandsOn(told, g_holds.load(), grip, hold);
        if (told || seat != Seat::kGunner || roofrun::AtGun())  // (its seat tells of the handles itself)
            taps[0] = taps[1] = 0;
    }
    for (int i = 0; i < 2; ++i) {
        tracking::Record t;
        const bool there = input::TrackingOf(i, t) && (t.state == tracking::State::kSeen || t.state == tracking::State::kGuessed);
        in.hold[i] = hold[i] && there;
        const int said = g_tell[i].exchange(0), told = said ? said : taps[i];
        if (told && there)  // (a hand that comes off because its controller fell asleep: nothing sent to it)
            told == 1 ? g_mixer.Took(i, now) : g_mixer.Left(i, now);
    }
    if (shots && g_second.from == 0.0)
        g_second.from = now;
    if (shots)
        g_second.gun = in.gun;
    g_second.shots += shots;
    Carry(g_mixer.Step(in), w, now);
    if (g_second.from > 0.0 && now - g_second.from >= 1.0) {
        if (w.log)
            SaySecond(now);
        else
            g_second = Second{};
    }
}

void Changed() { g_run.changed = !g_run.changed; }

void Read(const char* text) {
    const Words w = ReadAll(text);
    AcquireSRWLockExclusive(&g_lock);
    const Words was = g_words;
    g_words = w;
    ReleaseSRWLockExclusive(&g_lock);
    if (was == w)
        return;
    if (!w.on)
        Log("Gun rumble: off (weapon.txt gunrumble 0): the mounted guns, the tank and the jet not felt in the hands, as before");
    else
        Log("Gun rumble: on at %.2f of its strength%s%s", w.strength, w.log ? ", a line for each second of firing (gunrumblelog)" : "",
            w.trigger ? ", the shots reckoned from the trigger (gunrumblefrom 1)" : "");
}

bool Own(const char* line) {
    Words w;
    return ReadWord(line, w);
}

}  // namespace gunrumblerun

namespace gunrumble {

void Took(int side) {
    if (side >= 0 && side < 2)
        g_tell[side] = 1;
}
void Left(int side) {
    if (side >= 0 && side < 2)
        g_tell[side] = 2;
}
void Holds(bool left, bool right) {
    g_holds = (left ? 1 : 0) | (right ? 2 : 0);
    g_heldAt = Now();
}

}  // namespace gunrumble
