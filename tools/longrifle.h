// What a long rifle's own test is made of (tools/bolt40test.cpp): the gun's rows and fitted hands against
// its own mesh and clips, and its whole reload by hand through the very modules hands.cpp runs (src/handmag.cpp with src/turnbolt.cpp in it,
// src/boltplay.h), the game's count as src/ammo.cpp keeps it. Each check prints PASS or FAIL, or SKIP with what it needs. No game.
//
//   T1  every fitted table: turns of determinant 1 to 0.001, each hold rigid
//   T2  the rows: the handle's place, the magazine's block in its own box, its button
//   M1  its mesh (antclips\mesh\<gun>): the magazine's own box the rows' to 1 mm, the bolt's knob on the bolt's own vertices
//   C1  its clip (antclips\<gun>_bolt.bin): the bolt's turn to 1 degree and its travel to 1 mm, about its own line, home and turned down at the end
//   C2  its palms at its reload's first frame the rows' to 3 mm
//   B1  the bolt by either hand: turned up, drawn back, the case thrown, the round fed, pushed home, turned down; what may not go doesn't (drawn back
//       turned down, turned down while open); let go of, it stays
//   H1  the glove on the knob all that way: never leaping on the gun
//   B2  the whole reload by either hand: rounds fired one by one, each worked by hand, the count and the shots agreeing to the last; the empty magazine
//       out, a fresh one home, nothing fires till the bolt's worked
//   B3  a part-used magazine changed with a round chambered: it fires at once, full
//   B4  another gun in the hands and back: its chamber as it was left; the game's own reload (X) with the bolt open: chambered, home
//   B5  a live round thrown out by the bolt: one less
//   B6  a spring handle (the M82A3's) drawn and let go: chambered, home; under half: not
//   B7  its magazine out and a fresh one in
#pragma once

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

#include "../src/boltcues.h"
#include "../src/boltplay.h"
#include "../src/handmag.h"
#include "../src/handpose.h"
#include "streetrec.h"

namespace longrifle {

using namespace streetrec;

constexpr float kDt = 1.0f / 72.0f, kDegree = 3.14159265f / 180.0f;
constexpr float kHandInGlove[2][3] = {{0.5363f, 1.0976f, 0.2092f}, {-0.5363f, 1.0976f, 0.2092f}};  // handmag.cpp's
const float kGunPose[12] = {0.9848f, 0.0f, 0.1736f, 0.05f, 0.0f, 1.0f, 0.0f, -0.2f, -0.1736f, 0.0f, 0.9848f, -0.6f};
const char* const kSide[2] = {"left", "right"};

struct Table {
    const char* name;
    const float* hold;
    const float (*fingers)[12];
};
struct Rifle {
    const char *name, *shape, *rows;  // "M40A5", "m40a5", "m40a5rows"
    const char* clips;                // antclips' name of it, "M40A5"
    const handmag::Gun* gun;
    unsigned body;
    int entries, frame, boltBone, magBone;
    float leverRest[3], magRest[3];
    float boxMin[3], boxMax[3];
    float rightPalm[3], leftPalm[3];
    int capacity;  // rounds with one chambered, as the game counts them full
    std::vector<Table> tables;
};

inline int g_failed = 0, g_passed = 0, g_skipped = 0;
inline void Check(bool ok, const char* id, const char* what) {
    std::printf("%s %s: %s\n", ok ? "PASS" : "FAIL", id, what);
    ++(ok ? g_passed : g_failed);
}
template <class... A>
void CheckF(bool ok, const char* id, const char* format, A... a) {
    char what[1400];
    std::snprintf(what, sizeof(what), format, a...);
    Check(ok, id, what);
}
inline void Skip(const char* id, const std::string& what) {
    std::printf("SKIP %s: %s\n", id, what.c_str());
    ++g_skipped;
}
inline int Totals(const char* name) {
    std::printf("%s: %d passed, %d failed, %d skipped\n", name, g_passed, g_failed, g_skipped);
    return g_failed;
}

inline std::string ReadText(const std::string& path) {
    std::ifstream f(path, std::ios::binary);
    std::string s{std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>()};
    s.erase(std::remove(s.begin(), s.end(), '\r'), s.end());
    return s;
}
inline bool Has(const std::string& text, const std::string& what) {
    return text.find(what) != std::string::npos;
}
// The project's folder: the one this program's build folder is in; and where the decoded clips and meshes are (there, or in the checkout a worktree hangs
// under).
inline std::string OwnFolder() {
    char path[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, path, MAX_PATH);
    std::string s = path;
    s = s.substr(0, s.find_last_of('\\'));
    return s.substr(0, s.find_last_of('\\'));
}
inline std::string ClipsFolder() {
    const std::string own = OwnFolder(), tail = "\\build\\handover\\army_1221\\antclips";
    for (const std::string& at : {own, own + "\\..\\..\\.."})
        if (GetFileAttributesA((at + tail).c_str()) != INVALID_FILE_ATTRIBUTES)
            return at + tail;
    return {};
}

// ---------------------------------------------------------------- the tables, the rows

inline void T1(const Rifle& g) {
    float worst = 0.0f, hold = 0.0f;
    for (const Table& t : g.tables) {
        hold = std::max(hold, OffTurn(t.hold));
        for (int b = 0; b < handpose::kBones; ++b)
            worst = std::max(worst, std::fabs(Determinant(t.fingers[b]) - 1.0f));
    }
    CheckF(worst <= 0.001f && hold <= 0.001f, "T1", "%d fitted hands: every bone's turn of determinant 1 to %.5f, the holds off a turn by %.5f",
           static_cast<int>(g.tables.size()), worst, hold);
}
inline void T2(const Rifle& g) {
    const handmag::Gun& m = *g.gun;
    const auto in = [&](const float* p, float give) {
        for (int i = 0; i < 3; ++i)
            if (p[i] < g.boxMin[i] + g.magRest[i] - give || p[i] > g.boxMax[i] + g.magRest[i] + give)
                return false;
        return true;
    };
    const bool places = in(m.top, 0.008f) && in(m.grab, 0.008f) && in(m.hook, 0.010f);
    const bool bolt = !m.bolt || (std::memcmp(m.bolt->knob, m.lever, sizeof(m.lever)) == 0 && m.bolt->travel == m.leverTravel && m.leverNotch == 0.0f &&
                                  m.bolt->axis[0] == m.leverNotchAxis[0] && m.bolt->axis[1] == m.leverNotchAxis[1]);
    CheckF(places && bolt && m.button && !m.boltCatch && m.leverTravel > 0.05f, "T2",
           "the magazine's top, hook and grab in its own box where it's seated %d; its handle on its right (x %.3f), %.0f mm back; its button %d, no "
           "bolt catch %d; the bolt the lever's own numbers %d",
           places, m.lever[0], m.leverTravel * 1000.0f, m.button, !m.boltCatch, bolt);
}

// ---------------------------------------------------------------- by hand

inline handmag::Frame Base(const Rifle& g, int side) {
    handmag::Frame f;
    f.dt = kDt;
    f.gun = g.gun;
    std::memcpy(f.gunPose, kGunPose, sizeof(f.gunPose));
    std::memcpy(f.frontGrip, g.leftPalm, sizeof(f.frontGrip));
    f.side = side;
    f.left = true;
    f.spare = true;
    return f;
}
inline void GloveMoved(const Rifle& g, int side, float x, float y, float z, float* glove) {
    const float off[12] = {1, 0, 0, x, 0, 1, 0, y, 0, 0, 1, z};
    float inView[12];
    Compose(kGunPose, off, inView);
    handmag::GloveFor(*g.gun, inView, glove, side);
}
// The glove as a closed hand, the back of it up, its middle at this place on the gun.
inline void GloveAt(int side, const float* place, float* glove) {
    const float sx = side == 1 ? -1.0f : 1.0f;
    float inGun[12] = {0.0f, 0.0f, sx, 0.0f, -1.0f, 0.0f, 0.0f, 0.0f, 0.0f, -1.0f, 0.0f, 0.0f};
    for (int i = 0; i < 3; ++i)
        inGun[i * 4 + 3] = place[i] - (inGun[i * 4] * kHandInGlove[side][0] + inGun[i * 4 + 1] * kHandInGlove[side][1] + inGun[i * 4 + 2] * kHandInGlove[side][2]);
    Compose(kGunPose, inGun, glove);
}

// A player and the game's count of rounds (the mod's: what fires and one the trigger's stop keeps), as hands.cpp and ammo.cpp have them.
struct Play {
    const Rifle& g;
    int side;
    int loaded, spare;
    bool out = false;  // the magazine
    boltplay::Play bolt;
    uint32_t firing = 0x1000;
    float hand[3] = {};  // the hand's middle on the gun, while it's on the bolt
    int thrownFired = 0, thrownLive = 0, fired = 0;
    boltcues::Play cues;  // (what's heard and felt of it, as boltrun.h's BoltEvents has it)
    int upFrom = 0, up = 0, backFrom = 0, stop = 0, forwardFrom = 0, home = 0, downFrom = 0, down = 0;
    float stopAt = -1.0f, homeAt = -1.0f;
    float worstLeap = 0.0f, worstTurn = 0.0f, lastGlove[12] = {};
    bool hadGlove = false, grabbed = false, pulled = false, took = false, seated = false, touched = false, flicked = false;
    handmag::Frame f;
    handmag::Result r;

    Play(const Rifle& gun, int which, int rounds, int more) : g(gun), side(which), loaded(rounds + 1), spare(more) {
        handmag::Clear();
        handmag::Frame none = Base(g, side);
        none.gun = nullptr;
        handmag::Update(none);
        f = Base(g, side);
        const float below[3] = {0.0f, -0.35f, 0.2f};
        GloveAt(side, below, f.glove);
        Step();
    }
    void Step() {
        f.wellEmpty = out;
        f.spare = spare > 0;
        f.boltRounds = boltplay::Magazine(loaded, out, turnbolt::Now().chamber);
        r = handmag::Update(f);
        grabbed = grabbed || r.grabbed, took = took || r.took, touched = touched || r.touched, flicked = flicked || r.flicked;
        if (g.gun->bolt && r.bolt.taken)
            boltcues::Arm(cues, *g.gun->bolt, r.bolt.lift, r.bolt.back);
        else if (g.gun->bolt && r.bolt.held) {
            const boltcues::Cues c = boltcues::Step(cues, *g.gun->bolt, r.bolt.lift, r.bolt.back);
            upFrom += c.turnsUp, up += c.up, backFrom += c.goesBack, stop += c.stop, forwardFrom += c.goesForward, home += c.home, downFrom += c.turnsDown, down += c.down;
            stopAt = c.stop ? r.bolt.back : stopAt, homeAt = c.home ? r.bolt.back : homeAt;
        }
        bool spent = false;
        if (g.gun->bolt && r.bolt.thrown) {
            if (r.bolt.thrownWhat == turnbolt::Chamber::kLive) {
                ++thrownLive;
                if (loaded > 1)
                    --loaded, spent = true;
            } else {
                ++thrownFired;
            }
        }
        if (r.pulledOut || r.flicked) {  // (ammo::Eject)
            const int kept = turnbolt::Now().chamber == turnbolt::Chamber::kLive && loaded > 1 ? 2 : loaded >= 1 || spare >= 1 ? 1 : 0;  // (racklive's)
            spare += loaded - kept, loaded = kept;
            out = true, pulled = true;
        }
        if (r.seated) {  // (ammo::Insert)
            const int more = std::min(g.capacity - loaded, spare);
            loaded += more, spare -= more;
            out = false, seated = true;
        }
        boltplay::In in;
        in.dt = f.dt, in.gun = g.gun->bolt, in.firing = firing, in.counted = true, in.loaded = loaded, in.magOut = out, in.seated = r.seated, in.spent = spent;
        boltplay::See(bolt, in);
        if (r.leverFingers || r.fist) {
            float onGun[12], inverse[12];
            Invert(kGunPose, inverse);
            Compose(inverse, r.glove, onGun);
            if (hadGlove) {
                float now[3], then[3];  // (by the hand's middle: the glove's own origin is over a metre from it)
                Apply(onGun, kHandInGlove[side], now), Apply(lastGlove, kHandInGlove[side], then);
                worstLeap = std::max(worstLeap, Distance(now, then));
                worstTurn = std::max(worstTurn, TurnBetween(onGun, lastGlove));
            }
            hadGlove = r.gloveBlend >= 1.0f;
            std::memcpy(lastGlove, onGun, sizeof(lastGlove));
        } else {
            hadGlove = false;
        }
    }
    void Wait(int frames) {
        for (int i = 0; i < frames; ++i)
            Step();
    }
    // The trigger pulled: input.cpp's rules (the bolt not worked, the last round kept), then the game's shot.
    bool Fire() {
        if (boltplay::Why(turnbolt::Now()) || loaded <= 1)
            return false;
        --loaded, ++fired;
        Step();
        return true;
    }
    void HandTo(const float* to, int frames) {
        const float from[3] = {hand[0], hand[1], hand[2]};
        for (int i = 1; i <= frames; ++i) {
            for (int k = 0; k < 3; ++k)
                hand[k] = from[k] + (to[k] - from[k]) * static_cast<float>(i) / static_cast<float>(frames);
            GloveAt(side, hand, f.glove);
            Step();
        }
    }
    // The knob with the bolt turned and drawn so.
    void Knob(float lift, float back, float* at) const { turnbolt::KnobAt(*g.gun->bolt, lift, back, at); }
    bool TakeKnob(bool byTrigger) {
        const turnbolt::Result now = turnbolt::Now();
        Knob(now.lift, now.back, hand);
        f.squeeze = f.trigger = 0.0f;
        GloveAt(side, hand, f.glove);
        Wait(2);
        (byTrigger ? f.trigger : f.squeeze) = 1.0f;
        Step();
        return r.leverTaken || turnbolt::Now().held;
    }
    void LetGo() {
        f.squeeze = f.trigger = 0.0f;
        Step();
        const float away[3] = {hand[0] * 3.0f, hand[1] + 0.05f, hand[2] - 0.1f};
        HandTo(away, 6);
    }
    void Turn(float from, float to, int frames, float back) {
        for (int i = 1; i <= frames; ++i) {
            float at[3];
            Knob(from + (to - from) * static_cast<float>(i) / static_cast<float>(frames), back, at);
            HandTo(at, 1);
        }
    }
    // The bolt worked the way the game's own hand does it, a hand's play past each end.
    void Work(bool byTrigger) {
        const turnbolt::Gun& b = *g.gun->bolt;
        TakeKnob(byTrigger);
        Turn(0.0f, b.lift + 0.05f, 12, 0.0f);
        float at[3];
        Knob(b.lift, b.travel + 0.006f, at);
        HandTo(at, 14);
        Knob(b.lift, -0.004f, at);
        HandTo(at, 14);
        Turn(b.lift, -0.05f, 12, 0.0f);
        LetGo();
    }
    // The seated magazine taken and drawn down out of the well.
    void PullMagazine() {
        grabbed = pulled = false;
        f.squeeze = f.trigger = 0.0f;
        if (g.gun->button) {  // (its catch, by the player's magazine button: input.cpp's MagazineTap; ammo::Eject as below)
            const int kept = turnbolt::Now().chamber == turnbolt::Chamber::kLive && loaded > 1 ? 2 : loaded >= 1 || spare >= 1 ? 1 : 0;
            spare += loaded - kept, loaded = kept;
            out = grabbed = pulled = true;
            Wait(3);
            return;
        }
        GloveMoved(g, side, 0.0f, 0.0f, 0.0f, f.glove);
        Wait(2);
        f.squeeze = 1.0f;
        Step();
        for (int i = 1; i < 90 && !pulled; ++i) {
            GloveMoved(g, side, 0.0f, -0.003f * static_cast<float>(i), 0.0f, f.glove);
            Step();
        }
        f.squeeze = 0.0f;
        Wait(3);
    }
    void FreshMagazine() {
        took = seated = false;
        GloveMoved(g, side, 0.0f, -0.30f, 0.0f, f.glove);
        f.squeeze = 0.0f;
        Wait(3);
        f.squeeze = 1.0f, f.shoulder = true;
        Step();
        f.shoulder = false;
        Wait(3);
        for (int i = 0; i < 90 && !seated; ++i) {
            GloveMoved(g, side, 0.0f, std::min(-0.30f + 0.006f * static_cast<float>(i), -0.06f + g.gun->mouth), 0.0f, f.glove);
            Step();
        }
        f.squeeze = 0.0f;
        Wait(3);
    }
};

inline void B1(const Rifle& g, int side) {
    const turnbolt::Gun& b = *g.gun->bolt;
    Play p(g, side, g.capacity - 1, 40);
    const bool first = p.Fire();
    const bool second = p.Fire();  // (not worked: refused)
    float at[3];
    const bool taken = p.TakeKnob(side == 1);
    p.Knob(0.0f, 0.04f, at);  // drawn back turned down: it doesn't go
    p.HandTo(at, 8);
    const bool shut = turnbolt::Now().back == 0.0f && turnbolt::Now().lift < 0.3f;
    p.Knob(0.0f, 0.0f, at);
    p.HandTo(at, 4);
    p.Turn(0.0f, b.lift + 0.05f, 14, 0.0f);
    const bool up = std::fabs(turnbolt::Now().lift - b.lift) < 0.02f && turnbolt::Now().back < 0.002f && p.thrownFired == 0;
    p.Knob(b.lift, 0.5f * b.travel, at);
    p.HandTo(at, 10);
    const float half = turnbolt::Now().back;
    p.Knob(0.2f, 0.5f * b.travel, at);  // turned down while it's open: it doesn't go
    p.HandTo(at, 8);
    const bool open = turnbolt::Now().lift > b.lift - 0.1f && turnbolt::Now().back > 0.3f * b.travel;
    p.LetGo();
    p.Wait(30);
    const bool stays = turnbolt::Now().back > 0.3f * b.travel && !p.Fire();
    p.TakeKnob(false);
    p.Knob(b.lift, b.travel + 0.006f, at);
    p.HandTo(at, 12);
    const bool stop = std::fabs(turnbolt::Now().back - b.travel) < 0.001f && p.thrownFired == 1 && turnbolt::Now().roundUp;
    p.Knob(b.lift, -0.004f, at);
    p.HandTo(at, 14);
    const bool home = turnbolt::Now().back == 0.0f && !turnbolt::Now().locked;
    const bool notYet = !p.Fire();
    p.Turn(b.lift, -0.05f, 12, 0.0f);
    p.LetGo();
    const bool fires = turnbolt::Now().canFire && p.Fire();
    CheckF(first && !second && taken && shut && up && half > 0.03f && open && stays && stop && home && notYet && fires, "B1",
           "the %s hand (by its %s): fired once %d, a second pull refused %d; the knob taken %d; drawn back while it's down it doesn't go %d; turned up %d; half back "
           "(%.0f mm) it can't be turned down %d, let go it stays and nothing fires %d; at its stop the case is out and the next round up %d; pushed home it's open yet %d "
           "(refused %d); turned down it fires %d",
           kSide[side], side == 1 ? "trigger" : "grip", first, !second, taken, shut, up, half * 1000.0f, open, stays, stop, home, notYet, fires);
    CheckF(p.worstLeap < 0.03f && p.worstTurn < 0.45f, "H1", "the %s glove on the knob all that way: at most %.1f mm and %.1f degrees a frame on the gun",
           kSide[side], p.worstLeap * 1000.0f, p.worstTurn / kDegree);
}
inline void B2(const Rifle& g, int side) {
    const int full = g.capacity - 1;
    Play p(g, side, full, 25);
    int shots = 0;
    while (shots < 30 && p.Fire()) {
        ++shots;
        p.Work(side == 1);
    }
    const bool dry = p.loaded == 1 && shots == full && p.thrownFired == full && !turnbolt::Now().canFire;
    p.PullMagazine();
    const bool out = p.grabbed && p.pulled && p.out;
    const bool none = !p.Fire();
    p.FreshMagazine();
    const bool in = p.took && p.seated && !p.out && p.loaded == g.capacity && p.spare == 25 - full;
    const bool wait = !p.Fire();
    p.Work(false);
    int more = 0;
    while (more < 30 && p.Fire()) {
        ++more;
        p.Work(false);
    }
    CheckF(dry && out && none && in && wait && more == full && p.thrownLive == 0, "B2",
           "the %s hand: %d rounds fired, the bolt worked after each (dry then, as many cases thrown %d); the magazine out %d (nothing fires %d); a fresh one home %d (%d "
           "left over); nothing fires till the bolt's worked %d; then %d more",
           kSide[side], shots, dry, out, none, in, p.spare, wait, more);
}
inline void B3(const Rifle& g, int side) {
    Play p(g, side, g.capacity - 1, 40);
    for (int i = 0; i < 3; ++i)
        p.Fire(), p.Work(false);
    p.PullMagazine();
    const bool out = p.pulled;
    p.FreshMagazine();
    const bool full = p.seated && turnbolt::Now().canFire && p.loaded == g.capacity;
    const bool fires = p.Fire();
    // Its magazine out again: the round chambered fires, then nothing.
    p.Work(false);
    p.PullMagazine();
    const bool last = p.out && p.loaded == 2 && p.Fire() && !p.Fire();
    p.Work(false);
    const bool none = !p.Fire() && p.loaded == 1 && !turnbolt::Now().canFire;
    CheckF(out && full && fires && last && none, "B3",
           "the %s hand, three fired of a full one: changed %d, a round still chambered, it's full and fires at once %d %d; its magazine out, the round chambered fires "
           "and no other %d, and the bolt worked then chambers none %d",
           kSide[side], out, full, fires, last, none);
}
inline void B4(const Rifle& g) {
    const turnbolt::Gun& b = *g.gun->bolt;
    Play p(g, 0, g.capacity - 1, 40);
    p.Fire();
    p.Wait(5);
    const uint32_t mine = p.firing;
    p.firing = 0x2000;  // another such gun in the hands, then back: the case is still in it
    p.Wait(2);
    const bool other = turnbolt::Now().canFire;
    p.firing = mine;
    p.Wait(2);
    const bool back = !p.Fire();
    p.TakeKnob(false);  // its bolt left open, then the game's own reload
    p.Turn(0.0f, b.lift + 0.05f, 12, 0.0f);
    float at[3];
    p.Knob(b.lift, 0.5f * b.travel, at);
    p.HandTo(at, 8);
    p.LetGo();
    const bool open = !p.Fire();
    p.spare -= g.capacity - p.loaded, p.loaded = g.capacity;  // (the count full: X's own)
    p.Wait(2);
    const bool reloaded = turnbolt::Now().canFire && turnbolt::Now().back == 0.0f && p.Fire();
    CheckF(other && back && open && reloaded, "B4",
           "another gun in the hands fires %d; back, the case not worked out is still in it %d; its bolt left open nothing fires %d; the game's own reload (X) chambers a "
           "round, the bolt home %d",
           other, back, open, reloaded);
}
inline void B5(const Rifle& g) {
    Play p(g, 1, g.capacity - 1, 40);
    const int before = p.loaded;
    p.Work(false);
    const bool less = p.loaded == before - 1 && p.thrownLive == 1 && turnbolt::Now().canFire;
    int shots = 0;
    while (shots < 30 && p.Fire())
        ++shots, p.Work(false);
    CheckF(less && shots == g.capacity - 2, "B5", "the bolt worked on a live round: thrown out, one less %d; then %d shots", less, shots);
}
// The gun put away with its bolt not worked: another gun's reload (X held), a gun the game gave, leave it as it was.
inline void B8(const Rifle& g) {
    const auto away = [](Play& p, bool newLife, bool bolts) {
        boltplay::In none;
        none.dt = kDt;
        for (int i = 0; i < 5; ++i)
            boltplay::See(p.bolt, none);
        boltplay::Chambered(p.bolt, newLife, bolts);
        for (int i = 0; i < 5; ++i)
            boltplay::See(p.bolt, none);
        p.Wait(2);
    };
    Play p(g, 1, 2, 40);
    p.Fire();
    away(p, false, false);
    const bool kept = turnbolt::Now().chamber == turnbolt::Chamber::kFired && !p.Fire();
    p.Work(false);
    const bool works = p.Fire();  // (its last)
    away(p, false, false);
    p.PullMagazine();
    away(p, false, false);
    p.FreshMagazine();
    const bool fresh = p.seated && p.loaded == g.capacity && !p.Fire();
    p.Work(false);
    const bool then = p.Fire();
    // Its own reload, and a new life: a round chambered, the bolt home.
    boltplay::Chambered(p.bolt, false, true);
    p.Wait(2);
    const bool own = p.Fire();
    boltplay::Chambered(p.bolt, true, false);
    p.Wait(2);
    const bool life = p.Fire();
    CheckF(kept && works && fresh && then && own && life, "B8",
           "fired and put away, another gun reloaded or taken up: the case is still in it %d, worked it fires %d; shot empty so and its magazine changed, nothing fires till "
           "the bolt's worked %d, then it does %d; its own reload chambers one %d, a new life by its count %d",
           kept, works, fresh, then, own, life);
    // A round put down as chambered where the count has none to fire: gone the next frame, its magazine in or out.
    Play q(g, 1, 0, 40);
    turnbolt::Reset(turnbolt::Chamber::kLive);
    q.Wait(1);
    const bool in = turnbolt::Now().chamber == turnbolt::Chamber::kEmpty;
    q.PullMagazine();
    turnbolt::Reset(turnbolt::Chamber::kLive);
    q.Wait(1);
    const bool out = turnbolt::Now().chamber == turnbolt::Chamber::kEmpty;
    CheckF(in && out, "B8b", "no round is live in it where the count has none to fire: its magazine in %d, out %d", in, out);
}
// What's heard and felt of it: each hit where the bolt strikes, once a pass (boltcues.h).
inline void K1(const Rifle& g) {
    const turnbolt::Gun& b = *g.gun->bolt;
    float at[3];
    Play p(g, 1, g.capacity - 1, 40);
    p.Fire(), p.Work(false);
    const bool whole = p.upFrom == 1 && p.up == 1 && p.backFrom == 1 && p.stop == 1 && p.forwardFrom == 1 && p.home == 1 && p.downFrom == 1 && p.down == 1 &&
                       p.stopAt >= leverfeel::EndAt(b.travel) && p.homeAt == 0.0f;
    // Slowly, and held halfway a second: no stop till it's there.
    Play s(g, 1, g.capacity - 1, 40);
    s.Fire(), s.TakeKnob(false), s.Turn(0.0f, b.lift + 0.05f, 40, 0.0f);
    s.Knob(b.lift, 0.5f * b.travel, at), s.HandTo(at, 40), s.Wait(72);
    const bool half = s.backFrom == 1 && s.stop == 0;
    s.LetGo();
    turnbolt::Reset(turnbolt::Chamber::kLive);  // (the game's own reload shuts it: none of its own sounds with it)
    s.TakeKnob(false), s.Wait(5);
    const bool quiet = s.up == 1 && s.stop == 0 && s.forwardFrom == 0 && s.home == 0 && s.down == 0;
    // A hand trembling 0.6 degrees or 1 mm about each edge, two seconds.
    Play t(g, 1, g.capacity - 1, 40);
    t.Fire(), t.TakeKnob(false);
    const auto tremble = [&](float lift, float back, float byLift, float byBack) {
        for (int i = 0; i < 144; ++i) {
            const float to = i % 2 ? 1.0f : -1.0f;
            t.Knob(lift + to * byLift, back + to * byBack, at), t.HandTo(at, 1);
        }
    };
    const float shake = 0.6f * kDegree;
    t.Turn(0.0f, b.lift - boltcues::kEdge, 20, 0.0f), tremble(b.lift - boltcues::kEdge, 0.0f, shake, 0.0f);
    t.Turn(b.lift - boltcues::kEdge, b.lift, 4, 0.0f), tremble(b.lift, boltcues::kBackAt * b.travel, 0.0f, 0.001f);
    t.Knob(b.lift, leverfeel::EndAt(b.travel), at), t.HandTo(at, 10), tremble(b.lift, leverfeel::EndAt(b.travel), 0.0f, 0.001f);
    t.Knob(b.lift, boltcues::kForwardAt * b.travel, at), t.HandTo(at, 10), tremble(b.lift, boltcues::kForwardAt * b.travel, 0.0f, 0.001f);
    t.Knob(b.lift, 0.004f, at), t.HandTo(at, 10), tremble(b.lift, 0.004f, 0.0f, 0.001f);
    t.Knob(b.lift, -0.004f, at), t.HandTo(at, 4);
    t.Turn(b.lift, boltcues::kEdge, 20, 0.0f), tremble(boltcues::kEdge, 0.0f, shake, 0.0f);
    const bool once = t.upFrom == 1 && t.up == 1 && t.backFrom == 1 && t.stop == 1 && t.forwardFrom == 1 && t.home == 1 && t.downFrom == 1 && t.down == 1;
    CheckF(whole && half && quiet && once, "K1",
           "each of its four sounds begins as the bolt sets out and strikes where it does, once %d (the stop at %.1f mm of %.1f); held halfway no stop is heard %d; shut by a "
           "reload nothing of it %d; a hand trembling on each edge two seconds: once each %d (%d %d %d %d %d %d %d %d)",
           whole, p.stopAt * 1000.0f, b.travel * 1000.0f, half, quiet, once, t.upFrom, t.up, t.backFrom, t.stop, t.forwardFrom, t.home, t.downFrom, t.down);
}
inline void B6(const Rifle& g, int side) {
    const handmag::Gun& m = *g.gun;
    struct Seen {
        bool taken = false, charged = false, home = false;
        float back = 0.0f;
    };
    const auto pull = [&](float share) {
        Play p(g, side, g.capacity - 1, 40);
        std::memcpy(p.hand, m.lever, sizeof(p.hand));
        GloveAt(side, p.hand, p.f.glove);
        p.Wait(2);
        p.f.trigger = 1.0f;
        p.Step();
        Seen s;
        s.taken = p.r.leverTaken;
        const float to[3] = {m.lever[0], m.lever[1], m.lever[2] - share * m.leverTravel};
        p.HandTo(to, 24);
        s.back = p.r.leverBack;
        p.f.trigger = 0.0f;
        for (int i = 0; i < 40; ++i) {
            p.Step();
            s.charged = s.charged || p.r.charged;
        }
        s.home = p.r.leverBack < 0.001f;
        return s;
    };
    const Seen whole = pull(1.02f), little = pull(0.3f);
    CheckF(whole.taken && whole.back > 0.95f * m.leverTravel && whole.charged && whole.home && little.taken && !little.charged && little.home, "B6",
           "the %s hand on the handle: taken %d, drawn %.0f mm, let go a round chambered %d, home by itself %d; drawn %.0f mm only, none %d", kSide[side], whole.taken,
           whole.back * 1000.0f, whole.charged, whole.home, little.back * 1000.0f, !little.charged);
}
inline void B7(const Rifle& g, int side) {
    Play p(g, side, 4, 40);
    p.PullMagazine();
    const bool out = p.grabbed && p.pulled;
    p.FreshMagazine();
    const bool in = p.took && p.seated && p.loaded == g.capacity;
    CheckF(out && in, "B7", "the %s hand: the seated magazine taken and out %d, a fresh one from the belly home %d, %d rounds in it", kSide[side], out, in, p.loaded);
}

// ---------------------------------------------------------------- the mesh, the clips

inline void M1(const Rifle& g, const std::string& clips) {
    const std::string stem = clips + "\\mesh\\" + g.clips + "\\mesh_" + std::to_string(g.body) + "_0_";
    const Mesh m = clips.empty() ? Mesh{} : LoadMesh(stem, g.body, 0);
    if (!m.ok) {
        Skip("M1", "no mesh_" + std::to_string(g.body) + "_0_* (the gun's mesh from the game's own files)");
        return;
    }
    float lo[3] = {1e9f, 1e9f, 1e9f}, hi[3] = {-1e9f, -1e9f, -1e9f}, knob = 1e9f, off = 0.0f;
    for (size_t v = 0; v < m.bone.size(); ++v) {
        const float* at = m.At(v);
        if (m.bone[v] == g.magBone)
            for (int k = 0; k < 3; ++k)
                lo[k] = std::min(lo[k], at[k]), hi[k] = std::max(hi[k], at[k]);
        if (m.bone[v] == g.boltBone) {
            const float on[3] = {at[0] + g.leverRest[0], at[1] + g.leverRest[1], at[2] + g.leverRest[2]};
            knob = std::min(knob, Distance(on, g.gun->lever));
        }
    }
    for (int k = 0; k < 3; ++k)
        off = std::max({off, std::fabs(lo[k] - g.boxMin[k]), std::fabs(hi[k] - g.boxMax[k])});
    CheckF(off <= 0.001f && knob <= 0.014f, "M1", "its magazine's own box (%.4f %.4f %.4f) to (%.4f %.4f %.4f), the rows' to %.1f mm; its handle's nearest vertex %.1f mm from the knob's point",
           lo[0], lo[1], lo[2], hi[0], hi[1], hi[2], off * 1000.0f, knob * 1000.0f);
}
inline void C1(const Rifle& g, const std::string& clips) {
    std::vector<Frame> frames;
    if (clips.empty() || !Load(clips + "\\" + g.clips + "_bolt.bin", frames)) {
        Skip("C1", std::string("no ") + g.clips + "_bolt.bin (its bolt's clip decoded from the game's own files)");
        return;
    }
    const turnbolt::Gun& b = *g.gun->bolt;
    float most = 0.0f, back = 0.0f, last = 1.0f, line = 0.0f;
    for (const Frame& f : frames) {
        const Record* r = Find(f, g.body, 0, g.entries);
        if (!r)
            continue;
        float on[12];
        Relative(Entry(*r, g.frame), Entry(*r, g.boltBone), on);
        const float turn = std::fabs(std::atan2(on[4], on[0])), away = g.leverRest[2] - on[11];
        most = std::max(most, turn), back = std::max(back, away);
        last = std::max(turn, std::fabs(away));
        const float p[3] = {b.axis[0] - g.leverRest[0], b.axis[1] - g.leverRest[1], 0.0f};  // the line, in the bolt's bone at rest, carried by it
        float q[3];
        Apply(on, p, q);
        line = std::max({line, std::fabs(q[0] - b.axis[0]), std::fabs(q[1] - b.axis[1])});
    }
    CheckF(std::fabs(most - b.lift) <= kDegree && std::fabs(back - b.travel) <= 0.001f && last <= 0.01f && line <= 0.001f, "C1",
           "its bolt in the game's own cycle: turned up %.1f degrees (the rows' %.1f), drawn %.1f mm (%.1f), about its own line to %.2f mm, home and down at the end %d",
           most / kDegree, b.lift / kDegree, back * 1000.0f, b.travel * 1000.0f, line * 1000.0f, last <= 0.01f);
}
inline void C2(const Rifle& g, const std::string& clips) {
    std::vector<Frame> frames;
    if (clips.empty() || !Load(clips + "\\" + g.clips + "_partial.bin", frames)) {
        Skip("C2", std::string("no ") + g.clips + "_partial.bin");
        return;
    }
    const Gloves gl = kMarines;
    for (const Frame& f : frames) {
        const Record* b = Find(f, g.body, 0, g.entries);
        const Record* h = Find(f, gl.count, gl.start, std::max(gl.left, gl.right) + 1);
        if (!b || !h)
            continue;
        float inverse[12], r[3], l[3], right[3], left[3];
        Invert(Entry(*b, g.frame), inverse);
        Apply(Entry(*h, gl.right), kRightPoint, r);
        Apply(Entry(*h, gl.left), kLeftPoint, l);
        Apply(inverse, r, right);
        Apply(inverse, l, left);
        CheckF(Distance(right, g.rightPalm) <= 0.003f && Distance(left, g.leftPalm) <= 0.003f, "C2",
               "its palms at its reload's first frame: the right (%.4f %.4f %.4f), the left (%.4f %.4f %.4f), the rows' to %.1f and %.1f mm", right[0], right[1], right[2], left[0],
               left[1], left[2], Distance(right, g.rightPalm) * 1000.0f, Distance(left, g.leftPalm) * 1000.0f);
        return;
    }
    Skip("C2", "no frame with both the gun and the gloves");
}

inline void Bolt(const Rifle& g) {
    for (int side = 0; side < 2; ++side) {
        B1(g, side);
        B2(g, side);
        B3(g, side);
    }
    B4(g);
    B5(g);
    B8(g);
    K1(g);
}

}  // namespace longrifle
