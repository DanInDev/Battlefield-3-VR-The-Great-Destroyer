// The game's look slots as its ticks keep them, and the mod's frame about them, for tools/aimrulestest.cpp and tools/aimsweeptest.cpp (weapon.txt
// "aimslots"). The game: one slot a weapon carried; at each of its 30 ticks a second it reads the one of the gun in hand, does what it does to the look
// itself (a kick, a scene's turn, a look held, a limit), copies it over all of them a few ms later and builds its weapon camera from it (the logs kept to
// 2026-12-16). The mod: src/aim.cpp's Targets (its test of the look found), WatchSlots and Update (the jump, the scripted moment, the pitch's limits, the
// writes) written out again in their order around the same src/aimrules.h calls; the search that follows a look given up is taken to find the slot the game
// reads, mouse aim steering meanwhile. Only made-up memory: M has Read(at, out, size), Float(at) and Set(at, float).
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <functional>
#include <vector>

#include "../src/aimrules.h"

namespace slotplay {

constexpr double kTick = 1000.0 / 30.0;  // ms

struct Look {
    float yaw = 0.0f, pitch = 0.0f;
};
inline float Wrap(float yaw) {  // (as the game keeps it, and Update writes it: 0 to 2 pi)
    constexpr float kTurn = 2.0f * aimrules::kPi;
    return yaw - kTurn * std::floor(yaw / kTurn);
}
// A repeatable pseudo-random number from 0 to 1 for a whole number.
inline double Dice(uint32_t n) {
    n = (n ^ 61u) ^ (n >> 16);
    n *= 9u;
    n ^= n >> 4;
    n *= 0x27D4EB2Du;
    n ^= n >> 15;
    return n / 4294967296.0;
}
inline Look Turned(Look from, double yawDegrees, double pitchDegrees) {
    return {Wrap(from.yaw + static_cast<float>(yawDegrees) * aimrules::kOneDegree), from.pitch + static_cast<float>(pitchDegrees) * aimrules::kOneDegree};
}

// What happens in a play, each asked with the time in ms.
struct Script {
    double fps = 72.0, phase = 0.0;  // the mod's frames a second; the first tick this part of a tick in
    double jitter = 0.15;            // each frame up to this part of a frame early or late (exactly 30 a second would stay in step with the ticks for good)
    double ms = 8000.0;
    double tickWork = 3.0;             // from the game's read of the slot to its copies (a write of the mod's in between is written over)
    std::function<Look(double)> hand;  // the look the hand asks for
    std::function<int(double)> gun;    // which slot is the gun in hand's (none: 0)
    std::function<void(double, Look&)> game;    // what the game does to the look it has read
    std::function<void(double, Look&)> camera;  // its weapon camera off that look
    std::function<bool(double)> excused;        // WatchSlots' excuses (the train, the AT4's raise, a seat ...)
    std::function<bool(double)> armed;          // a gun in hand, as JudgeJump is told (none: always)
    std::vector<double> shots;                  // when a round leaves
    double searchMs = 700.0;                    // a search's length (12:11:52.274 to 52.930, 12:09:09.913 to 11.137)
};

struct Taken {
    double ms = 0.0;
    uintptr_t at = 0;
    bool reach = false;
};
struct Write {
    int frame = 0;
    uintptr_t at = 0;
    uint32_t bits = 0;
    bool operator==(const Write&) const = default;
};
struct Out {
    std::vector<double> noticed;   // the net: each time
    std::vector<double> gaveUp;    // aim.cpp's own watch (a second of not matching the camera): each time
    std::vector<double> scripted;  // each scripted moment's start
    std::vector<double> finds;     // each find after a look given up
    std::vector<Taken> taken;      // slots taken in
    std::vector<uintptr_t> lost;   // ... and let go of
    std::vector<double> hunts;     // looks through memory begun
    double awayMs = 0.0;           // how long the look the game goes by stood more than 1.5 degrees from every look the hand asked for in the 100 ms before
    double awayLast = -1.0;        // ... the last time
    double awayLongest = 0.0;      // ... the longest without a tick in between on one of them
    std::vector<Write> writes;     // with keepWrites
};

template <class M>
struct Play {
    M& m;
    Script script;
    std::vector<uintptr_t> slots;  // the game's: slots[gun] the one it reads
    uintptr_t found = 0;
    std::vector<uintptr_t> beside;  // the others known beside it (aim.cpp's g_slots)
    bool row = false;               // every slot lies beside every other: all known again at each find (else those within the row's 0x900)
    uintptr_t soldier = 0x4000;
    unsigned serial = 1;
    int carried = 0;  // the weapons carried as the mod reads them (0 none read)
    // weapon.txt "aimslots".
    bool on = false;
    int test = 0;
    std::vector<uintptr_t> seenBySearch;  // the places the search that found it saw with the row's shape
    // Memory looked through about the slot found (aim.cpp's Hunt): the places it gives, and how long it takes (ms). None: no hunt is ever begun.
    std::function<std::vector<uintptr_t>(uintptr_t found, float yaw, float pitch, double& ms)> reach;
    std::function<void(double ms, Play&)> before;  // asked before each frame (a test's hand in the middle)
    bool keepWrites = false;
    Out out;

    // The game's side.
    Look camera;
    uint32_t builds = 0;
    int gunNow = 0;
    double awayNow = 0.0;
    // The mod's (aim.cpp's names).
    bool haveTarget = false, havePitch = false;
    float target = 0.0f, pitchWritten = 0.0f;
    bool scripted = false, scriptedArmed = false;
    float scriptedSeen = 0.0f;
    uint64_t scriptedMovedAt = 0, mismatchSince = 0;
    aimrules::JumpWatch jumps;
    aimrules::LimitProbe probe;
    float pitchMax = aimrules::kPitchDefault, pitchMin = -aimrules::kPitchDefault;
    aimrules::SlotsWatch watch;
    bool slotBack = false;
    uint32_t find = 1, buildSeen = 0;
    uintptr_t provedWith = 0;
    double searchUntil = -1.0;
    uintptr_t boxFor = 0;
    std::vector<uintptr_t> box;
    bool boxReach = false;
    double boxAt = 0.0;
    int frame = 0;

    explicit Play(M& memory) : m(memory) {}

    static uintptr_t Key(int gun) { return 0x7000000 + static_cast<uintptr_t>(gun) * 0x100; }  // the weapon's object
    static uint64_t Clock(double ms) { return 5000000 + static_cast<uint64_t>(std::floor(ms / 15.625) * 15.625); }  // GetTickCount64, in its own steps
    uint64_t LastShot(double ms) const {
        uint64_t last = 0;
        for (const double s : script.shots)
            if (s <= ms)
                last = Clock(s);
        return last;
    }
    void Put(uintptr_t at, float value) {
        m.Set(at, value);
        if (keepWrites) {
            uint32_t bits = 0;
            std::memcpy(&bits, &value, 4);
            out.writes.push_back({frame, at, bits});
        }
    }

    // ---- The game's tick ----
    Look TickRead(double ms) {
        gunNow = script.gun ? script.gun(ms) : 0;
        const uintptr_t at = slots[static_cast<size_t>(gunNow)];
        Look look{m.Float(at), m.Float(at + 0xC)};
        if (searchUntil >= 0.0)
            look = script.hand(ms);  // (mouse aim steers the game's own look to the hand's meanwhile)
        if (script.game)
            script.game(ms, look);
        return look;
    }
    void TickCopy(double ms, Look look) {
        for (const uintptr_t at : slots)
            m.Set(at, look.yaw), m.Set(at + 0xC, look.pitch);
        camera = look;
        if (script.camera)
            script.camera(ms, camera);
        ++builds;
        float nearest = 1e9f;
        for (double back = 0.0; back <= 100.0; back += 10.0) {
            const Look h = script.hand(std::max(0.0, ms - back));
            nearest = std::min(nearest, aimrules::LookApart(look.yaw, look.pitch, Wrap(h.yaw), std::clamp(h.pitch, pitchMin, pitchMax)));
        }
        if (nearest > 1.5f * aimrules::kOneDegree) {
            out.awayMs += kTick, out.awayLast = ms;
            awayNow += kTick;
            out.awayLongest = std::max(out.awayLongest, awayNow);
        } else {
            awayNow = 0.0;
        }
    }

    // ---- The mod's frame ----
    void GiveUp(double ms) {
        mismatchSince = 0;
        haveTarget = havePitch = false;
        searchUntil = ms + script.searchMs;
        slotBack = false;
    }
    // The search's end: the slot the game reads, those beside it (FindSlots' way: the row's 0x900, the same look), what it saw on the way.
    void Found(double ms) {
        searchUntil = -1.0;
        found = slots[static_cast<size_t>(gunNow)];
        beside.clear();
        if (!test)
            for (const uintptr_t at : slots)
                if (at != found && (row || (at > found ? at - found : found - at) <= static_cast<uintptr_t>(aimrules::kSlotsEachWay) * aimrules::kSlotStep))
                    beside.push_back(at);
        ++find;
        provedWith = Key(gunNow);
        pitchMax = aimrules::kPitchDefault, pitchMin = -aimrules::kPitchDefault, probe.side = 0;
        out.finds.push_back(ms);
        boxFor = 0;
    }
    bool WatchSlots(double ms, uint64_t now, float yaw, float pitch) {
        slotBack = false;
        if (!on)
            return false;
        aimrules::SlotsFrame f;
        f.found = found, f.soldier = soldier, f.serial = serial;
        f.find = find;
        f.gun = Key(gunNow), f.provedWith = provedWith;
        f.yaw = yaw, f.pitch = pitch;
        f.wrote = haveTarget && havePitch, f.wroteYaw = target, f.wrotePitch = pitchWritten;
        f.haveCamera = builds != 0, f.build = builds != buildSeen;
        buildSeen = builds;
        f.cameraYaw = camera.yaw, f.cameraPitch = camera.pitch;
        f.scripted = scripted;
        f.excused = (script.excused && script.excused(ms)) || aimrules::InHandOver(jumps, now) || probe.side != 0;
        f.lastShot = LastShot(ms), f.now = now;
        const auto known = [this](uintptr_t at) { return std::find(beside.begin(), beside.end(), at) != beside.end(); };
        const int wanted = aimrules::SistersWanted(carried);
        const bool newFind = watch.find != find;
        const bool frozen = aimrules::SlotsStep(
            watch, f, [this](uintptr_t at, uint32_t* words) { return m.Read(at - 0xC, words, 7 * sizeof(uint32_t)); }, known,
            [&](const aimrules::Sisters::Place& p) { out.taken.push_back({ms, p.at, p.reach}); },
            [this](const aimrules::Sisters::Place& p) { out.lost.push_back(p.at); });
        slotBack = watch.freeze.back;
        if (newFind && test < 2 && !boxFor)
            boxFor = found, box = seenBySearch, boxReach = false, boxAt = ms;
        if (frozen)
            return true;
        if (boxFor && ms >= boxAt) {
            if (boxFor == found && static_cast<int>(beside.size()) < wanted)
                for (const uintptr_t at : box)
                    if (!known(at))
                        watch.sisters.Offer(at, boxReach);
            boxFor = 0;
        }
        if (reach && test != 3 && !boxFor && aimrules::HuntNow(watch, f, static_cast<int>(beside.size()), carried)) {
            watch.hunts.Begun(now);
            out.hunts.push_back(ms);
            double took = 20.0;
            box = reach(found, yaw, pitch, took);
            boxFor = found, boxReach = true, boxAt = ms + took;
        }
        return false;
    }
    void Frame(double ms) {
        if (before)
            before(ms, *this);
        const uint64_t now = Clock(ms);
        if (searchUntil >= 0.0) {
            if (ms < searchUntil)
                return;
            Found(ms);
        }
        // Targets.
        const float yaw = m.Float(found), pitch = m.Float(found + 0xC);
        const bool followed = !haveTarget || scripted || aimrules::YawApart(target, camera.yaw) < 0.35f;
        const bool matching = !builds || (followed && aimrules::YawApart(yaw, camera.yaw) < 0.2f && std::fabs(pitch - camera.pitch) < 0.12f);
        if (matching)
            mismatchSince = 0;
        else if (!mismatchSince)
            mismatchSince = now;
        const bool unread = WatchSlots(ms, now, yaw, pitch);
        if (unread || (mismatchSince && now - mismatchSince >= 1000)) {
            (unread ? out.noticed : out.gaveUp).push_back(ms);
            GiveUp(ms);
            return;
        }
        // Update.
        if (scripted) {
            const float moved = std::remainder(yaw - scriptedSeen, 2.0f * aimrules::kPi);
            scriptedSeen = yaw;
            if (std::fabs(moved) > 0.0005f)
                scriptedMovedAt = now;
            if (now - scriptedMovedAt < 1500)
                return;
            scripted = false;
            if (scriptedArmed) {
                scriptedArmed = false;
                GiveUp(ms);
                return;
            }
        }
        bool yawLeftAlone = false;
        if (haveTarget) {
            const float moved = std::remainder(yaw - target, 2.0f * aimrules::kPi);
            yawLeftAlone = std::fabs(moved) <= 0.0005f;
            const bool armed = !script.armed || script.armed(ms);
            if (aimrules::JudgeJump(jumps, slotBack ? 0.0f : moved, armed, true, now) == aimrules::Jump::kScripted) {
                scripted = true, scriptedArmed = armed, scriptedSeen = yaw, scriptedMovedAt = now;
                haveTarget = havePitch = false;
                out.scripted.push_back(ms);
                return;
            }
        }
        const Look hand = script.hand(ms);
        target = Wrap(hand.yaw);
        haveTarget = true;
        Put(found, target);
        for (const uintptr_t at : beside)
            Put(at, target);
        for (int k = 0; k < watch.sisters.count; ++k)
            if (watch.sisters.place[k].written)
                Put(watch.sisters.place[k].at, target);
        if (!havePitch)
            probe.side = 0;
        bool probed = false;
        if (probe.side && havePitch) {
            probed = true;
            if (const int drop = probe.Read(pitchWritten, pitch, yawLeftAlone, now))
                (drop > 0 ? pitchMax : pitchMin) = drop > 0 ? aimrules::kPitchDefault : -aimrules::kPitchDefault;
        }
        if (const int teaches = havePitch && !probed ? aimrules::PullTeaches(pitchWritten, pitch, yawLeftAlone, true, pitchMax, pitchMin) : 0; teaches > 0)
            pitchMax = pitch;
        else if (teaches < 0)
            pitchMin = pitch;
        float p = std::clamp(hand.pitch, pitchMin, pitchMax);
        if (probe.Past(hand.pitch, pitchMax, pitchMin, havePitch, now))
            p = std::clamp(hand.pitch, -aimrules::kPitchDefault, aimrules::kPitchDefault);
        Put(found + 0xC, p);
        for (const uintptr_t at : beside)
            Put(at + 0xC, p);
        for (int k = 0; k < watch.sisters.count; ++k)
            if (watch.sisters.place[k].written)
                Put(watch.sisters.place[k].at + 0xC, p);
        pitchWritten = p;
        havePitch = true;
    }

    // Every slot at the hand's first look, the gun in hand the one the look was proved with; then frame by frame, the ticks in between.
    Out& Run() {
        const Look start = script.hand(0.0);
        for (const uintptr_t at : slots)
            m.Set(at, Wrap(start.yaw)), m.Set(at + 0xC, start.pitch);
        camera = {Wrap(start.yaw), start.pitch};
        gunNow = script.gun ? script.gun(0.0) : 0;
        if (!found)
            found = slots[static_cast<size_t>(gunNow)];
        provedWith = Key(gunNow);
        double nextTick = script.phase * kTick, copyAt = -1.0;
        Look read;
        for (frame = 0;; ++frame) {
            const double ms = (frame + (frame ? script.jitter * (2.0 * Dice(static_cast<uint32_t>(frame)) - 1.0) : 0.0)) * 1000.0 / script.fps;
            if (ms > script.ms)
                break;
            for (;;) {
                if (copyAt >= 0.0 && copyAt <= ms) {
                    TickCopy(copyAt, read);
                    copyAt = -1.0;
                } else if (copyAt < 0.0 && nextTick <= ms) {
                    read = TickRead(nextTick);
                    copyAt = nextTick + script.tickWork;
                    nextTick += kTick;
                } else {
                    break;
                }
            }
            Frame(ms);
        }
        return out;
    }
};

}  // namespace slotplay
