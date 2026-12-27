#pragma once
// Every mounted gun, the tank's cannon and the jet's weapons felt in the hands (weapon.txt "gunrumble 0/1 [strength 0 to 2] [hertz]", on without its line):
// one beat for every shot the game's own weapon fires, in the hands that hold it, and never two beats run into one.
//
// What a weapon is comes from its own data (its FiringFunctionData: rounds a minute, heat a round, magazine, reload), read out of the game's files for
// every weapon of the tank missions' two tanks and the jet's; what it fires, from its own firing state: the rounds loaded (a magazine), or the heat, which
// goes up by the same step at every round (a gun with no magazine). docs/research/gun-rumble.md has the numbers, the places and what isn't proven.
//
// Pure, header only: no game calls, no OpenXR (memory through the caller's reader). tools/gunrumbletest.cpp checks it; src/gunrumblerun.cpp runs it.

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "weaponwords.h"

namespace gunrumble {

constexpr bool kOnByDefault = true;

// ------------------------------------------------------------------ the pulses ------------------------------------------------------------------

enum class Gun : int { kNone = 0, kFifty, kMounted, kCannon, kTankGun, kJetCannon, kMissile, kCount };
inline const char* GunName(Gun g) {
    static const char* const k[] = {"no gun of these", "a .50", "a lighter machine gun on a mount", "the tank's cannon", "the tank's machine gun", "the jet's cannon",
                                    "a missile or a bomb"};
    const int i = static_cast<int>(g);
    return k[i > 0 && i < static_cast<int>(Gun::kCount) ? i : 0];
}

// A shot: up to three steps, each of its strength (0 to 1) and length (s), one after the other. rest: nothing for so long after it before the next shot's.
// humFor over 0: too fast for beats of its own (the jet's cannon, 50 rounds a second): the steps are the hit at its start, then hum, given anew as long as
// it fires.
//
// The lengths are for the weakest motor there is (a Quest's Touch plays nothing of a 29 ms pulse and all of a 50 ms one, docs/research/vibration.md; a
// Mixed Reality motor wants 40 to 70 ms), the rests for the gun's own rate: 550 rounds a minute is a shot each 109 ms, and the game, which counts in
// thirtieths of a second, fires them 100 or 133 ms apart; the tank's machine gun, 750 a minute, 67 or 100 ms apart.
// The frequency: none asked for ("the runtime chooses the optimal frequency", OpenXR's own words: these motors give their most at their own one).
struct Shape {
    float amplitude[3], seconds[3];
    int steps;
    float rest;
    float hum, humFor;
    float most;  // its last step's longest, where the player's own word asks for longer pulses (weapon.txt "buzzleast"): two shots' never run into one
};
inline Shape ShapeOf(Gun g) {
    switch (g) {
    case Gun::kFifty: return {{1.0f}, {0.060f}, 1, 0.025f, 0.0f, 0.0f, 0.070f};
    case Gun::kMounted: return {{0.85f}, {0.050f}, 1, 0.025f, 0.0f, 0.0f, 0.060f};
    case Gun::kTankGun: return {{0.65f}, {0.050f}, 1, 0.012f, 0.0f, 0.0f, 0.052f};
    case Gun::kCannon: return {{1.0f, 0.70f, 0.40f}, {0.120f, 0.090f, 0.090f}, 3, 0.050f, 0.0f, 0.0f, 0.200f};
    case Gun::kJetCannon: return {{1.0f}, {0.100f}, 1, 0.0f, 0.75f, 0.120f, 0.0f};
    case Gun::kMissile: return {{0.90f, 0.60f}, {0.120f, 0.080f}, 2, 0.050f, 0.0f, 0.0f, 0.200f};
    default: return {};
    }
}
struct Tap {
    float amplitude, seconds;
};
constexpr Tap kTook{0.60f, 0.055f};  // a hand takes a handle
constexpr Tap kLeft{0.35f, 0.050f};  // ... comes off it
constexpr Tap kDry{0.35f, 0.050f};   // the trigger pulled on a gun that can't fire now

// ------------------------------------------------------------------ whose weapon ------------------------------------------------------------------

// A weapon's own numbers (FiringFunctionData).
struct Data {
    float rate = 0.0f;       // rounds a minute
    float reload = 0.0f;     // seconds
    int magazine = 0;        // rounds in one (MagazineCapacity, not how many of them it has); -1: none, it never runs out
    float heat = 0.0f;       // a round's (it stops at 1)
    float cooling = 0.0f;    // a second's
    float penalty = 0.0f;    // seconds once it's too hot
};
inline bool Sound(const Data& d) {
    const auto in = [](float v, float lo, float hi) { return std::isfinite(v) && v >= lo && v <= hi; };
    return in(d.rate, 1.0f, 20000.0f) && in(d.reload, 0.0f, 120.0f) && d.magazine >= -1 && d.magazine <= 10000 && in(d.heat, 0.0f, 1.0f) &&
           in(d.cooling, 0.0f, 100.0f) && in(d.penalty, 0.0f, 60.0f);
}
// Told by those numbers (docs/research/gun-rumble.md, the table). kNone: not to be felt: the jet's flares and the tank's smoke, the level's own dummies (the
// "weapon check", the "trigger gun" that only tells the level of a pull), and whatever fits nothing here.
inline Gun TellGun(const Data& d) {
    if (!Sound(d))
        return Gun::kNone;
    if (d.magazine == 1) {
        if (d.reload > 8.0f)
            return Gun::kNone;                                      // the smoke (20 s), the weapon check (20 s), the called gun run (9 s)
        if (d.rate >= 100.0f && d.rate <= 200.0f)
            return Gun::kCannon;                                    // 120 a minute, 3 s
        return d.rate <= 60.0f && d.reload >= 2.0f ? Gun::kMissile  // the heat seeker (30, 3 s), the HARM (60, 5 s), the JDAM (10, 2.5 s)
                                                   : Gun::kNone;    // the flares (240), the trigger gun (750)
    }
    if (d.rate >= 1000.0f)
        return Gun::kJetCannon;  // 3000 a minute; a minigun's 2000 alike
    if (d.heat > 0.0f && d.rate >= 650.0f)
        return Gun::kTankGun;    // 750 a minute, 0.06 a round
    if (d.heat > 0.0f && d.rate >= 200.0f)
        return Gun::kFifty;      // 550 a minute, 0.075 a round: the tank's roof, the Humvee, the truck
    return d.rate >= 150.0f ? Gun::kMounted : Gun::kNone;
}

enum class Seat : int { kNone = 0, kGunner, kTank, kJetBack, kJetPod, kOther };
inline const char* SeatName(Seat s) {
    static const char* const k[] = {"no seat", "a gunner's seat", "the tank's driver's seat", "the jet's back seat", "the jet's pod seat", "a vehicle's seat"};
    const int i = static_cast<int>(s);
    return k[i > 0 && i <= static_cast<int>(Seat::kOther) ? i : 0];
}
// The weapons of the vehicle that are this seat's: a crew mate fires the others from the same vehicle.
inline bool Fits(Seat s, Gun g) {
    switch (s) {
    case Seat::kGunner: return g == Gun::kFifty || g == Gun::kMounted;
    case Seat::kTank: return g == Gun::kCannon || g == Gun::kTankGun;
    case Seat::kJetBack: return g == Gun::kJetCannon || g == Gun::kMissile;
    case Seat::kJetPod: return g == Gun::kMissile;
    case Seat::kOther: return g != Gun::kNone;
    default: return false;
    }
}
// A tank with only one of its two guns found: which is the one in use, for the other's shots to be reckoned from the trigger. machineGun: as the change of
// gun was pressed (the cannon first), put right by the found gun at each pull: it has the trigger, or after 0.15 s of the pull it still hasn't. had: the
// found one had it in this pull (a reload in the middle of a burst takes nothing back). True: the missing one is.
inline bool MissingInUse(bool& machineGun, bool& had, Gun missing, bool fire, bool foundHeld, double pulled) {
    had = fire && (had || foundHeld);
    if (had)
        machineGun = missing != Gun::kTankGun;
    else if (fire && pulled > 0.15)
        machineGun = missing == Gun::kTankGun;
    return machineGun == (missing == Gun::kTankGun);
}
// A shot is his only within so long (s) of his trigger. The JDAM leaves 2.8 s after the press (its data's SpawnDelay).
inline double AfterTrigger(const Data& d) { return d.magazine == 1 && d.rate <= 10.0f ? 3.5 : 0.35; }

// ------------------------------------------------------------------ the game's memory ------------------------------------------------------------------

// A weapon's firing state (WeaponFiring, the soldier's guns' own class): measured on the Humvee's M2 through a burst to its overheat (2026-12-02,
// docs/research/mounted_gun.md 14.4), +0xF4 on every gun of the soldier's.
constexpr uint32_t kFiringData = 0x94, kTimer = 0xB8, kLoaded = 0xF4, kHeld = 0x101, kOver = 0x102, kHeat = 0x104, kBlock = kFiringData, kBlockBytes = 0x108 - kFiringData;
constexpr uint32_t kPrimary = 0x08;  // its WeaponFiringData -> the FiringFunctionData; in that (bf3.exe's own field tables: Shot +0x60, FireLogic +0xC0, Ammo, OverHeat +0x180):
constexpr uint32_t kRate = 0x120, kReload = 0x13C, kMagazine = 0x158, kOverHeat = 0x180;  // (+0x15C: how many magazines; the tank's cannon 1 and 1000)
constexpr uint32_t kVehicleBytes = 0x1000, kPartBytes = 0x300;

struct Reading {  // one look at a firing state
    int loaded = -1;
    float heat = 0.0f;
    float left = 0.0f;  // s left of what it's doing: the time from round to round, then the reload; 0 at rest (the tank's cannon, read in the game)
    bool held = false, over = false;
};
struct Weapon {
    uint32_t firing = 0, data = 0;
    Data numbers;
    Gun gun = Gun::kNone;
};
// The one of this seat's weapons that isn't among those found (kNone: all there). A gunner has one gun, whichever it is.
inline Gun Missing(Seat s, const Weapon* w, int count) {
    const Gun want[2] = {s == Seat::kTank ? Gun::kCannon : s == Seat::kJetBack ? Gun::kJetCannon : Gun::kNone,
                         s == Seat::kTank ? Gun::kTankGun : s == Seat::kJetBack || s == Seat::kJetPod ? Gun::kMissile : Gun::kNone};
    for (const Gun g : want)
        if (g != Gun::kNone && std::none_of(w, w + count, [&](const Weapon& one) { return one.gun == g; }))
            return g;
    return Gun::kNone;
}
struct Image {  // bf3.exe's place, and two of its classes there
    uint32_t from = 0, to = 0, firing = 0, function = 0;
};

template <class Reader>
bool ReadState(const Reader& read, uint32_t firing, uint32_t data, Reading& out) {
    uint8_t b[kBlockBytes];
    if (!read(firing + kBlock, b, sizeof(b)))
        return false;
    uint32_t d = 0;
    std::memcpy(&d, b, 4);
    std::memcpy(&out.left, b + kTimer - kBlock, 4);
    std::memcpy(&out.loaded, b + kLoaded - kBlock, 4);
    std::memcpy(&out.heat, b + kHeat - kBlock, 4);
    out.held = b[kHeld - kBlock] == 1, out.over = b[kOver - kBlock] == 1;
    return d == data && std::isfinite(out.heat) && out.heat >= -0.01f && out.heat <= 2.0f && out.loaded >= -1 && out.loaded <= 10000;
}

// The firing state at an address, taken only with every class as it should be. False: it's something else.
template <class Reader>
bool TakeFiring(const Reader& read, const Image& image, uint32_t firing, Weapon& out) {
    uint32_t type = 0, data = 0, function = 0;
    if (!firing || (firing & 3) || !read(firing, &type, 4) || type != image.firing || !read(firing + kFiringData, &data, 4) || !data ||
        !read(data + kPrimary, &function, 4) || !function || !read(function, &type, 4) || type != image.function)
        return false;
    Weapon w;
    w.firing = firing, w.data = data;
    float heat[3];
    if (!read(function + kRate, &w.numbers.rate, 4) || !read(function + kReload, &w.numbers.reload, 4) || !read(function + kMagazine, &w.numbers.magazine, 4) ||
        !read(function + kOverHeat, heat, sizeof(heat)) || !Sound(w.numbers))
        return false;
    w.numbers.heat = heat[0], w.numbers.cooling = heat[1], w.numbers.penalty = heat[2];
    Reading r;
    if (!Sound(w.numbers) || !ReadState(read, firing, data, r))
        return false;
    w.gun = TellGun(w.numbers);
    out = w;
    return true;
}

// The vehicle's weapons: each of its parts (a pointer among its own words to an object of the game's) is looked through for a weapon inside it: an object's
// class, and right after it its firing state. (The Humvee's M2: the vehicle's +0x320 a part, its +0xB0 the weapon, that one's +4 the firing state.)
// The game's own objects alone, a few hundred short reads; once a seat. How many, at most `most`.
template <class Reader>
int Find(const Reader& read, const Image& image, uint32_t vehicle, Weapon* out, int most) {
    const auto inImage = [&](uint32_t v) { return !(v & 3) && v >= image.from && v < image.to; };
    int n = 0;
    uint32_t words[64], part[kPartBytes / 4];
    uint32_t seen[512];
    int seenCount = 0;
    for (uint32_t at = 0; at < kVehicleBytes && n < most; at += sizeof(words)) {
        if (!read(vehicle + at, words, sizeof(words)))
            break;  // (past its end)
        for (const uint32_t p : words) {
            uint32_t type = 0;
            if (n >= most || p < 0x10000 || (p & 3) || p == vehicle || (p >= image.from && p < image.to))
                continue;
            if (std::find(seen, seen + seenCount, p) != seen + seenCount)
                continue;
            if (seenCount < 512)
                seen[seenCount++] = p;
            if (!read(p, &type, 4) || !inImage(type))
                continue;
            uint32_t bytes = kPartBytes;
            while (bytes >= 0x80 && !read(p, part, bytes))
                bytes /= 2;
            if (bytes < 0x80)
                continue;
            for (uint32_t i = 0; i + 1 < bytes / 4 && n < most; ++i) {
                Weapon w;
                if (!inImage(part[i]) || part[i + 1] < 0x10000 || !TakeFiring(read, image, part[i + 1], w))
                    continue;
                bool have = false;
                for (int k = 0; k < n; ++k)
                    have = have || out[k].firing == w.firing;
                if (!have)
                    out[n++] = w;
            }
        }
    }
    return n;
}

// ------------------------------------------------------------------ its shots ------------------------------------------------------------------

struct Counter {
    bool have = false;
    double at = 0.0, round = -1e9;
    Reading last;
};
// The rounds fired since the last look. A magazine's by its count going down; else by the heat's steps up (the game cools it a thirtieth of a second at a
// time, taken off again here); the round that makes it too hot goes up less than a whole step. With neither: by the time to its next round starting over.
inline int Shots(Counter& c, const Data& d, const Reading& r, double now) {
    int n = 0;
    if (c.have) {
        const double dt = now - c.at;
        if (r.loaded >= 0 && c.last.loaded >= 0) {
            n = std::max(c.last.loaded - r.loaded, 0);
            // (As it reckons again the game stands at an older state for under 2 ms: a cannon's empty barrel at the end of its reload is no round, nor is one less
            // than its half second after the last.)
            if (d.magazine == 1 && d.rate >= 100.0f && (r.left < 0.1f || now - c.round < 48.0 / d.rate))
                n = 0;
            if (n)
                c.round = now;
        } else if (d.heat > 0.0f) {
            const float up = r.heat - c.last.heat;
            if (up > 0.0f) {
                const float cooled = d.cooling * std::max(static_cast<float>(dt), 1.0f / 30.0f);
                n = static_cast<int>(std::lround((up + cooled) / d.heat));
            }
            if (r.over && !c.last.over)
                n = std::max(n, 1);
        } else if (r.left > c.last.left + 0.02f && (r.held || c.last.held)) {
            n = 1;
        }
        if (dt > 1.0 || n > 100)
            n = 0;  // (not looked at for a while: a pause, a load; or another weapon there)
    }
    c.have = true, c.at = now, c.last = r;
    return n;
}
// It can't fire now, whatever the trigger.
inline bool CantFire(const Data& d, const Reading& r) { return r.over || (d.magazine > 0 && r.loaded == 0); }

// The one light tap of a pull that fires nothing. held: that weapon has the trigger (of a tank's two only the one in use); over: too hot, so it stopped in
// the middle of a burst (an empty magazine after its own shot is no news). Told once a pull.
struct Dry {
    bool was = false, told = false, shot = false;
    double pressed = 0.0, last = -1e9;
    bool Step(bool trigger, bool held, bool cant, bool over, bool shots, double now) {
        if (!trigger) {
            was = told = shot = false;
            return false;
        }
        if (!was)
            was = true, pressed = now;
        if (shots)
            shot = true, last = now;
        if (told || !held || !cant || now - pressed < 0.1 || now - last < 0.15 || (shot && !over))
            return false;
        return told = true;
    }
};
// The gun in use loads, and it's this one he pulls: a pull begun then the game gives to none of the seat's guns, their own "held" stays 0 as long as it lasts (2026-12-23:
// five pulls of five gave no light tap). taken: in this pull one of them had the trigger and could fire (kept for the whole pull: the game stands at an older state for
// under 2 ms now and then, and a gun loading beside the one that fires would tap in the middle of its fire).
inline bool Loads(bool& taken, bool trigger, const Data& d, const Reading& r) {
    taken = trigger && (taken || (r.held && !CantFire(d, r)));
    return d.magazine > 0 && r.loaded == 0 && !taken;
}

// The shots by the trigger alone, where the game's own can't be read: the gun's rate, its heat and its reload, reckoned.
struct Reckoned {
    double next = -1.0, at = -1.0, coolFrom = -1.0;
    float heat = 0.0f;
    bool over = false, was = false;
};
inline int Reckon(Reckoned& k, const Data& d, bool trigger, double now, bool& cant) {
    const double dt = k.at < 0.0 ? 0.0 : std::min(now - k.at, 0.25), gap = 60.0 / d.rate;
    const bool pressed = trigger && !k.was;
    k.at = now, k.was = trigger;
    if (now >= k.coolFrom)
        k.heat = std::max(k.heat - d.cooling * static_cast<float>(dt), 0.0f);
    if (k.over && k.heat <= 0.0f)
        k.over = false;
    int n = 0;
    if (d.magazine > 0) {
        if (pressed && now >= k.next)
            n = 1, k.next = now + gap + d.reload;  // (the cannon in the game: 3.53 and 3.54 s from shot to ready, its 0.5 s and then its reload of 3)
        cant = now < k.next && !n;
        return n;
    }
    if (pressed)
        k.next = std::max(k.next, now);
    while (trigger && !k.over && k.next <= now && n < 20) {
        ++n;
        k.next += gap;
        k.heat += d.heat;
        if (d.heat > 0.0f && k.heat >= 1.0f)
            k.heat = 1.0f, k.over = true, k.coolFrom = now + d.penalty;
    }
    cant = k.over;
    return n;
}
// The numbers it goes by then.
inline Data ReckonedData(Gun g) {
    switch (g) {
    case Gun::kTankGun: return {750.0f, 3.6f, -1, 0.06f, 0.5f, 1.2f};
    case Gun::kCannon: return {120.0f, 3.0f, 1, 0.0f, 0.2f, 3.0f};
    case Gun::kMissile: return {30.0f, 3.0f, 1, 0.0f, 0.2f, 3.0f};
    default: return {550.0f, 3.6f, -1, 0.075f, 0.5f, 1.2f};
    }
}

// ------------------------------------------------------------------ into the hands ------------------------------------------------------------------

struct Out {
    enum Do : uint8_t { kNothing, kPulse, kStop } what[2] = {};
    float amplitude[2] = {}, seconds[2] = {};
    bool shot[2] = {};  // a shot's own pulse (its first step), as against a tap or a shot's later step
    bool tap[2] = {};
    int beats = 0;      // shots felt this frame (1 at most), whichever hands
};
struct In {
    double now = 0.0;
    bool alive = false;    // in the seat, playing: else everything ends
    bool hold[2] = {};     // the hands that hold it (their controllers there)
    Gun gun = Gun::kNone;  // what fired
    int shots = 0;
    bool dry = false;      // one light tap
    float least = 0.0f;    // s: no pulse shorter by the player's word or the controller's rule (buzzplan.h), as far as a beat has room for it
};
// The hands that feel it: told, those on the handles and no other (none: nothing's felt); not told, the squeezed ones, or both where neither is.
inline void HandsOn(bool told, int held, const bool (&grip)[2], bool (&hold)[2]) {
    for (int i = 0; i < 2; ++i)
        hold[i] = told ? (held >> i & 1) != 0 : grip[0] || grip[1] ? grip[i] : true;
}
// A grip where nobody tells of handles (the Humvee's and the truck's guns, held by the game's own arms): squeezed is taken, opened is left. What it was as
// the seat began says nothing.
struct Grip {
    bool on = false, known = false;
    int Step(float squeeze) {  // 1 took, 2 left
        const bool was = on, first = !known;
        on = squeeze > (on ? 0.4f : 0.6f), known = true;
        return first || was == on ? 0 : on ? 1 : 2;
    }
};
class Mixer {
public:
    void Took(int side, double now) { Queue(side, kTook, now, 1); }
    void Left(int side, double now) { Queue(side, kLeft, now, 2); }

    Out Step(const In& in) {
        Out o;
        if (!in.alive) {
            for (int i = 0; i < 2; ++i)
                if (in.now < end_[i])
                    o.what[i] = Out::kStop;
            *this = Mixer{};
            return o;
        }
        const double now = in.now;
        if (in.shots > 0 && Fresh(in.gun)) {
            if (in.gun != gun_)
                gun_ = in.gun, waiting_ = 0, step_ = -1, hums_ = false;
            waiting_ = std::min(waiting_ + in.shots, 3);
            seen_ = now;
        }
        const Shape s = ShapeOf(gun_);
        if (s.humFor > 0.0f) {
            // Its shots faster than beats: the hit, then the hum for as long as they go on.
            waiting_ = 0;
            const bool fires = now - seen_ < kHumOver;
            if (!hums_ && fires) {
                hums_ = true;
                Send(o, in, s.amplitude[0], s.seconds[0] + kLap, true);  // (longer than till the next one's sent: no hole at 30 pictures a second)
                next_ = now + s.seconds[0];
            } else if (hums_ && !fires) {
                hums_ = false;
                for (int i = 0; i < 2; ++i)
                    if (now < end_[i])
                        o.what[i] = Out::kStop, end_[i] = now;
            } else if (hums_ && now >= next_ - kRenew) {
                Send(o, in, s.hum, s.humFor + kLap, false);
                next_ = now + s.humFor;
            }
        } else if (step_ >= 0 && step_ < s.steps && !waiting_) {
            // A long one's next step, over the end of the last (each is sent a little longer than it is: no hole between them).
            if (now >= next_ - kRenew / 2) {
                Send(o, in, s.amplitude[step_], step_ + 1 < s.steps ? s.seconds[step_] + kLap : Last(s, in), false);
                next_ += s.seconds[step_];
                ++step_;
            }
        } else if (waiting_ > 0) {
            if (now - seen_ > kStale) {
                waiting_ = 0;
            } else if (now >= rested_) {
                --waiting_;
                Send(o, in, s.amplitude[0], s.steps > 1 ? s.seconds[0] + kLap : Last(s, in), true);
                float whole = Last(s, in);
                for (int k = 0; k + 1 < s.steps; ++k)
                    whole += s.seconds[k];
                rested_ = now + whole + s.rest;
                next_ = now + s.seconds[0];
                step_ = s.steps > 1 ? 1 : -1;
            }
        }
        if (in.dry)
            for (int i = 0; i < 2; ++i)
                if (in.hold[i])
                    Queue(i, kDry, now, 3);
        // The taps: each in its own hand, once nothing of a shot's plays there.
        for (int i = 0; i < 2; ++i) {
            if (!tap_[i].seconds || o.what[i] != Out::kNothing)
                continue;
            if (now - tapAt_[i] > kTapStale) {
                tap_[i] = {};
            } else if (now >= end_[i] + (end_[i] > 0.0 ? kTapRest : 0.0)) {
                o.what[i] = Out::kPulse, o.amplitude[i] = tap_[i].amplitude, o.seconds[i] = std::max(tap_[i].seconds, in.least), o.tap[i] = true;
                end_[i] = now + o.seconds[i];
                rested_ = std::max(rested_, end_[i] + kTapRest);
                tap_[i] = {};
            }
        }
        return o;
    }

private:
    static constexpr double kHumOver = 0.10, kRenew = 0.020, kStale = 0.25, kTapStale = 0.5, kTapRest = 0.025, kSameTap = 0.25;
    static constexpr float kLap = 0.030f;
    static bool Fresh(Gun g) { return g != Gun::kNone; }
    static float Last(const Shape& s, const In& in) { return std::max(s.seconds[s.steps - 1], std::min(in.least, s.most)); }

    void Queue(int side, const Tap& t, double now, int kind) {
        if (side < 0 || side > 1 || (kind_[side] == kind && now - toldAt_[side] < kSameTap))
            return;  // (told twice of one hand: once is felt)
        tap_[side] = t, tapAt_[side] = now, kind_[side] = kind, toldAt_[side] = now;
    }
    void Send(Out& o, const In& in, float amplitude, float seconds, bool shot) {
        for (int i = 0; i < 2; ++i) {
            if (!in.hold[i]) {
                if (in.now < end_[i] && !shot)
                    o.what[i] = Out::kStop, end_[i] = in.now;  // (let go in the middle of a long one)
                continue;
            }
            o.what[i] = Out::kPulse, o.amplitude[i] = amplitude, o.seconds[i] = seconds, o.shot[i] = shot;
            end_[i] = in.now + seconds;
        }
        o.beats = shot && (in.hold[0] || in.hold[1]) ? 1 : 0;
    }

    Gun gun_ = Gun::kNone;
    int waiting_ = 0, step_ = -1;
    bool hums_ = false;
    double seen_ = -1e9, rested_ = -1e9, next_ = 0.0;
    double end_[2] = {-1e9, -1e9};
    Tap tap_[2] = {};
    double tapAt_[2] = {}, toldAt_[2] = {-1e9, -1e9};
    int kind_[2] = {};
};

// ------------------------------------------------------------------ weapon.txt ------------------------------------------------------------------
//   "gunrumble 0"          nothing of this: the mounted guns, the tank and the jet as silent in the hands as before
//   "gunrumble 1 S [H]"    on, its strength times S (0 to 2; nothing goes over a controller's most), at H hertz (0, the default: the runtime's own)
//   "gunrumblelog 1"       a line for each second of firing
//   "gunrumblefrom 1"      a test: the shots reckoned from the trigger, not read from the game
struct Words {
    bool on = kOnByDefault, log = false, trigger = false;
    float strength = 1.0f, hertz = 0.0f;
    bool operator==(const Words& o) const { return on == o.on && log == o.log && trigger == o.trigger && strength == o.strength && hertz == o.hertz; }
};
inline bool ReadWord(const char* line, Words& w) {
    if (const char* at = weaponwords::WordAt(line, "gunrumble")) {
        int on = 1;
        float strength = 1.0f, hertz = 0.0f;
        const int n = std::sscanf(at + 9, "%d %f %f", &on, &strength, &hertz);
        w.on = n < 1 || on != 0;
        w.strength = n >= 2 && std::isfinite(strength) ? std::clamp(strength, 0.0f, 2.0f) : 1.0f;
        w.hertz = n >= 3 && std::isfinite(hertz) && hertz > 0.0f ? std::clamp(hertz, 10.0f, 1000.0f) : 0.0f;
        return true;
    }
    const auto flag = [&](const char* word, bool& to) {
        const char* at = weaponwords::WordAt(line, word);
        int v = 1;
        if (at)
            to = std::sscanf(at + std::strlen(word), "%d", &v) != 1 || v != 0;
        return at != nullptr;
    };
    return flag("gunrumblelog", w.log) || flag("gunrumblefrom", w.trigger);
}
inline Words ReadAll(const char* text) {
    Words w;
    char line[256];
    for (const char* at = text ? text : ""; *at;) {
        const size_t n = std::strcspn(at, "\r\n"), take = std::min(n, sizeof(line) - 1);
        std::memcpy(line, at, take);
        line[take] = 0;
        ReadWord(line, w);
        at += n;
        at += std::strspn(at, "\r\n");
    }
    return w;
}

}  // namespace gunrumble
