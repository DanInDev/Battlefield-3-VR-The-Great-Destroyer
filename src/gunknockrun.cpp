// gunknock.h in the game. The render thread's, but ReadWords (the reader's). With "gunknock 0" a frame costs one read of a flag.

#include "gunknockrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstring>
#include <iterator>
#include <mutex>

#include "grenades.h"
#include "ground.h"
#include "gunbodies.h"
#include "gunknock.h"
#include "gunprofile.h"
#include "input.h"
#include "log.h"
#include "magsound.h"
#include "skin.h"
#include "sounds.h"

namespace gunknock {
#ifdef GUNKNOCK_TEST  // (tools/gunknocktest.cpp's own clock and fire button)
double TestClock();
bool TestTrigger();
#endif
namespace {

std::mutex g_mutex;
Words g_read;                        // the reader's
brass::Values g_readGrounds;         // ... and its "casingground" lines: a ground named there is that ground here too
std::atomic<unsigned> g_reads{0};
std::atomic<bool> g_on{kOnByDefault}, g_lands{kLandsByDefault};

Words g_words;  // the render thread's own
brass::Values g_grounds;
unsigned g_have = 0;

// What is where, as the game's own rays said lately: each asked across the face the thing is coming to, so it's known when it gets there.
struct Known {
    bool have = false;
    float at[3] = {}, normal[3] = {};
    int what = 0, material = -1, physics = -1, floor = 0;
    double when = 0.0;
};
Known g_known[12];
int g_knownNext = 0;
struct Asked {
    uint32_t serial = 0;
    float at[3] = {};
    double when = 0.0;
    int id = 0;  // a loose thing's (0 none)
} g_asked[4];
constexpr double kWait = 0.045;  // s a knock waits for its ground's name, where that isn't known yet

// The gun, the left hand, the right.
struct Thing {
    Track track;
    Way way;
    Knock waits;         // a knock whose ground isn't known yet
    double since = 0.0;  // ... since when (0 none)
    Stuff stuff = kGunMetal;
} g_things[3];

Choice g_choice;
double g_firedAt = -1e9, g_steppedAt = -1e9, g_saidAt = -1e9;
int g_preload = 0;  // the next clip to be made ready; -1 all are
int g_unsaid = 0;

#ifdef GUNKNOCK_TEST
double Clock() { return TestClock(); }
bool TriggerDown() { return TestTrigger(); }
#else
bool TriggerDown() { return (GetAsyncKeyState(VK_LBUTTON) & 0x8000) != 0; }  // (the headset's trigger comes as the left mouse button: input.cpp)
double Clock() {
    static const double s_per = [] {
        LARGE_INTEGER f;
        QueryPerformanceFrequency(&f);
        return 1.0 / static_cast<double>(f.QuadPart);
    }();
    LARGE_INTEGER t;
    QueryPerformanceCounter(&t);
    return static_cast<double>(t.QuadPart) * s_per;
}
#endif

void TakeWords() {
    const unsigned reads = g_reads.load(std::memory_order_acquire);
    if (reads == g_have)
        return;
    std::lock_guard lock(g_mutex);
    g_words = g_read, g_grounds = g_readGrounds;
    g_have = reads;
}

float Apart(const float* a, const float* b) {
    return solid::Apart(a, b);
}

// What's known of the face at a place; exact: of that very place, else the same material met lately (it's of the same stuff).
const Known* KnownAt(const float* at, const float* normal, int material, double now, bool exact) {
    const Known* best = nullptr;
    for (const Known& k : g_known) {
        if (!k.have || now - k.when > 120.0)
            continue;
        const bool here = Apart(k.at, at) < 0.20f && solid::Dot(k.normal, normal) > 0.7f && (material < 0 || k.material == material);
        if (here || (!exact && material >= 0 && k.material == material && (!best || Apart(k.at, at) < Apart(best->at, at))))
            best = &k;
        if (here)
            break;
    }
    return best;
}

bool Ask(const float* from, const float* to, const float* at, int id, double now) {
    for (Asked& a : g_asked) {
        if (a.serial)
            continue;
        a.serial = ground::Way(from, to, solid::kWorldFlags, true);
        if (!a.serial)
            return false;
        std::memcpy(a.at, at, sizeof(a.at));
        a.when = now, a.id = id;
        return true;
    }
    return false;
}

// Each loose thing on its way down, and the ground under it.
struct Falling {
    int id = 0;
    bool asked = false, have = false;
    double askedAt = -1e9, seenAt = 0.0;
    Known on;
} g_falling[8];

void Answers(double now) {
    for (Asked& a : g_asked) {
        if (!a.serial)
            continue;
        ground::SweepHit h;
        const int back = ground::SweepBack(a.serial, h);
        if (back == 0 && now - a.when < 0.4)
            continue;
        if (back > 0 && h.hit && solid::Fine(h.point, 3) && solid::Fine(h.normal, 3)) {
            Known k;
            k.have = true;
            std::memcpy(k.at, h.point, sizeof(k.at));
            std::memcpy(k.normal, h.normal, sizeof(k.normal));
            k.what = h.what, k.material = h.material, k.physics = h.physics, k.floor = h.floor, k.when = now;
            if (!a.id) {
                g_known[g_knownNext] = k;
                g_knownNext = (g_knownNext + 1) % static_cast<int>(std::size(g_known));
            }
            for (Falling& f : g_falling)
                if (a.id && f.id == a.id)
                    f.on = k, f.have = true;
        }
        for (Falling& f : g_falling)
            if (a.id && f.id == a.id)
                f.asked = false;
        a.serial = 0;
    }
}

// The clips made ready, one every few frames, so the first knock never waits for the disk.
void MakeReady() {
    static int s_wait = 0;
    if (g_preload < 0 || ++s_wait % 6)
        return;
    int at = g_preload++;
    for (int family = 0; family < kFamilies; ++family) {
        const int n = PiecesOf(family);
        if (at < n) {
            sounds::Preload(kPieces[family][at].clip);
            return;
        }
        at -= n;
    }
    g_preload = -1;
}

Stuff GunStuff(uint32_t id) {
    if (id == gunprofile::kSmawId)
        return kGunHeavy;
    const gunbodies::Body* b = id == gunprofile::kRifleId ? nullptr : gunbodies::For(skin::HeldShape());
    return !b ? kGunMetal : b->sound == gunbodies::kPolymer ? kGunPlastic : b->sound == gunbodies::kHeavy ? kGunHeavy : kGunMetal;
}
Stuff HandStuff(int side, bool knife) {
    if (knife)
        return kKnife;
    if (grenades::Holding(side))
        return kMagMetal;
    const magsound::Stuff s = magsound::Of(skin::HeldShape());
    return s == magsound::Stuff::kPlastic ? kMagPlastic : s == magsound::Stuff::kCloth ? kMagCloth : kMagMetal;
}

// A knock heard. known: its ground's own answer (null: by what kind of thing it is).
void Sounds(const solid::World& w, const Knock& k, Stuff stuff, const Known* known, bool fired, double now, const char* taps) {
    const brass::Ground ground = brass::GroundOf(g_grounds, known ? known->what : k.touch.what, known ? known->physics : -1, known ? known->floor : 0);
    const float eye[3] = {w.toWorld[3], w.toWorld[7], w.toWorld[11]};
    float to[3];
    for (int i = 0; i < 3; ++i)
        to[i] = k.touch.at[i] - static_cast<float>(w.room.origin[i]) - eye[i];
    const float metres = solid::Length(to);
    const float pan = metres > 0.01f ? solid::Within((to[0] * w.toWorld[0] + to[1] * w.toWorld[4] + to[2] * w.toWorld[8]) / metres, -0.8f, 0.8f) : 0.0f;
    char said[2][64] = {"", ""};
    if (!fired && !k.touch.soldier) {
        const Sound s = SoundOf(stuff, ground, k.speed, metres, g_words.volume, g_choice);
        for (int i = 0; i < s.n; ++i) {
            const Part& p = s.part[i];
            if (!sounds::Have(p.piece->clip)) {
                static int s_missing = 0;
                if (s_missing++ == 0)
                    Log("Knock: %s isn't among the sounds made from this player's game: that knock is silent (said once)", p.piece->clip);
                continue;
            }
            sounds::PlayPart(p.piece->clip, pan, p.gain, p.pitch, p.piece->from, p.piece->seconds);
            sprintf_s(said[i], "%s%s at %.0f dB", i ? " and " : "", p.piece->clip, p.db);
        }
    }
    if (!g_words.log && now - g_saidAt < 1.0) {
        ++g_unsaid;
        return;
    }
    char more[48] = {};
    if (g_unsaid)
        sprintf_s(more, "; %d more since the last such line", g_unsaid);
    Log("Knock: %s hits %s at %.2f m/s (%s, physics material %d, material %d) at (%.2f %.2f %.2f), pan %+.2f: %s%s, %s%s", stuff >= kMagMetal && stuff != kKnife ? "what a hand holds" : kBodies[stuff].name,
        k.touch.soldier ? "a man" : brass::kGroundNames[ground], k.speed, known ? "its own" : "by its kind", known ? known->physics : -1, k.touch.material, k.touch.at[0], k.touch.at[1], k.touch.at[2],
        pan, fired ? "silent, a shot over it" : k.touch.soldier ? "silent" : said[0][0] ? said[0] : "no sound", said[1], taps, more);
    g_saidAt = now, g_unsaid = 0;
}

}  // namespace

void ReadWords(const char* text) {
    const Words w = Read(text);
    const brass::Values v = brass::Read(text);
    bool changed = false;
    static bool s_said = false;
    {
        std::lock_guard lock(g_mutex);
        changed = !s_said || w.on != g_read.on || w.log != g_read.log || w.volume != g_read.volume || w.lands != g_read.lands;
        g_read = w, g_readGrounds = v;
        s_said = true;
    }
    g_on.store(w.on, std::memory_order_relaxed);
    g_lands.store(w.lands, std::memory_order_relaxed);
    g_reads.fetch_add(1, std::memory_order_release);
    if (changed)
        Log("Knock: the held gun %s (weapon.txt gunknock %d, volume %.2f); what's let go of lands with the sound of %s (landground %d)",
            w.on ? "knocks on what it hits, with a tap in the hand" : "hits things in silence, as before", w.on, w.volume, w.lands ? "what is there" : "dirt everywhere, as before", w.lands);
}

bool TakenLine(const char* line) {
    return Taken(line);
}

void Step(const solid::World& w, const solid::FrameIn& f, const solidrun::HandIn hands[2], const solidhold::Beside& at) {
    if (!g_on.load(std::memory_order_relaxed)) {
        if (g_steppedAt > 0.0)
            for (Thing& t : g_things)
                t = Thing{};
        g_steppedAt = -1e9;
        return;
    }
    TakeWords();
    const double now = Clock();
    if (f.gap || now - g_steppedAt > 0.3)  // (a load, a scene, a death: another place, maybe another level's materials)
        for (Thing& t : g_things)
            t = Thing{};
    if (now - g_steppedAt > 3.0)
        for (Known& k : g_known)
            k = Known{};
    g_steppedAt = now;
    if (TriggerDown())
        g_firedAt = now;
    if (f.gun)
        MakeReady();
    Answers(now);
    static uint32_t s_gun = 0;
    if (f.gun && f.gunId != s_gun)
        g_things[0] = Thing{}, s_gun = f.gunId;
    // The hands on it (free hands asleep, the right has its pistol grip and HandIn says nothing of that: solidhold.h's Near does, all of the gun's push its own).
    bool on[2];
    for (int h = 0; h < 2; ++h)
        on[h] = hands[h].onGun || (at.away[h] < 0.0f && at.goes[h] > 0.0f);
    on[1] = on[1] || !on[0];
    for (int which = 0; which < 3; ++which) {
        Thing& t = g_things[which];
        if (f.shut != solid::Why::kHolds)
            t.since = 0.0;
        const int side = which - 1;
        const Stuff stuff = which == 0 ? f.gun ? GunStuff(f.gunId) : kGunMetal : !hands[side].holds ? kMagMetal : HandStuff(side, hands[side].knife);
        const Seen s = which == 0 ? GunSeen(w, f, now, t.way) : HandSeen(w, f, side, hands[side].holds && hands[side].drawn && !hands[side].onGun, hands[side].palm, now, t.way);
        // Its ground's name, asked before it's there.
        for (int i = 0; i < s.n; ++i) {
            const Touch& c = s.touch[i];
            if (c.soldier || c.gap > 0.35f || c.gap < -0.35f || KnownAt(c.at, c.normal, c.material, now, true))
                continue;
            bool asked = false;
            for (const Asked& a : g_asked)
                asked = asked || (a.serial && !a.id && Apart(a.at, c.at) < 0.20f);
            if (asked)
                continue;
            float from[3], to[3];
            for (int k = 0; k < 3; ++k)
                from[k] = c.at[k] + c.normal[k] * 0.05f, to[k] = c.at[k] - c.normal[k] * 0.05f;
            Ask(from, to, c.at, 0, now);
        }
        const bool fired = now - g_firedAt < 0.3;
        if (Knock k; t.track.Step(now, s, k)) {
            // The tap at once, in the hand that holds it.
            const brass::Ground ground = brass::GroundOf(g_grounds, k.touch.what, -1, 0);
            Tap tap = TapOf(stuff, k.touch.soldier ? brass::kCarpet : ground, k.speed);
            if (const Known* known = k.touch.soldier ? nullptr : KnownAt(k.touch.at, k.touch.normal, k.touch.material, now, false))
                tap = TapOf(stuff, brass::GroundOf(g_grounds, known->what, known->physics, known->floor), k.speed);
            for (int h = 0; h < 2 && !fired && tap.amplitude > 0.0f; ++h)
                if (which == 0 ? on[h] : h == side)
                    input::Buzz(h, tap.amplitude, tap.seconds);
            t.waits = k, t.since = now, t.stuff = stuff;
        }
        if (t.since > 0.0) {
            const Known* known = KnownAt(t.waits.touch.at, t.waits.touch.normal, t.waits.touch.material, now, true);
            if (!known && !t.waits.touch.soldier && now - t.since < kWait)
                continue;
            if (!known)
                known = KnownAt(t.waits.touch.at, t.waits.touch.normal, t.waits.touch.material, now, false);
            char taps[48];
            sprintf_s(taps, "%s", fired ? "no tap" : which == 0 ? on[0] && on[1] ? "a tap in both hands" : on[0] ? "a tap in the left hand" : "a tap in the right hand"
                                                               : side == 0 ? "a tap in the left hand" : "a tap in the right hand");
            Sounds(w, t.waits, t.stuff, known, fired, now, taps);
            t.since = 0.0;
        }
    }
}

// ---------------------------------------------------------------- what's let go of
void Fall(const loose::Result& r, const int* origin) {
    if (!g_lands.load(std::memory_order_relaxed) || (r.poses == 0 && r.hits == 0))
        return;
    TakeWords();
    const double now = Clock();
    Answers(now);
    for (int i = 0; i < r.poses; ++i) {
        const loose::Pose& p = r.pose[i];
        if (p.resting || p.inGun || !p.id || (p.kind != 1 && p.kind != 2 && p.kind != 4 && p.kind != 5) || !solid::Fine(p.bone, 12))  // (skin.cpp's LooseKind: the magazines, the SMAW's case, a gun)
            continue;
        Falling* f = nullptr;
        for (Falling& q : g_falling)
            if (q.id == p.id)
                f = &q;
        if (!f) {
            f = g_falling;
            for (Falling& q : g_falling)
                if (q.seenAt < f->seenAt)
                    f = &q;
            *f = Falling{};
            f->id = p.id;
        }
        f->seenAt = now;
        if (f->asked || now - f->askedAt < 0.1)
            continue;
        float at[3], down[3];
        for (int k = 0; k < 3; ++k)
            at[k] = down[k] = p.bone[k * 4 + 3] + static_cast<float>(origin[k]);
        at[1] += 0.15f, down[1] -= 4.0f;  // (from its top: one already on the ground is met from over it)
        f->asked = Ask(at, down, at, p.id, now);
        f->askedAt = now;
    }
}

const char* LandsOn(int id, const float* at, const int* origin, const char* as, float& pitch) {
    if (!g_lands.load(std::memory_order_relaxed))
        return as;
    const float world[3] = {at[0] + static_cast<float>(origin[0]), at[1] + static_cast<float>(origin[1]), at[2] + static_cast<float>(origin[2])};
    const Known* on = nullptr;
    for (const Falling& f : g_falling)
        if (f.id == id && f.have)
            on = &f.on;
    // (Hit before its own ray was back, laid down: the last ground known this near, another thing's or the gun's.)
    float nearest = 3.0f;
    for (const Falling& f : g_falling)
        if (!on && f.have && Apart(f.on.at, world) < nearest)
            nearest = Apart(f.on.at, world), on = &f.on;
    for (const Known& k : g_known)
        if ((!on || nearest < 3.0f) && k.have && k.normal[1] > solid::kFaceUp && Apart(k.at, world) < nearest)
            nearest = Apart(k.at, world), on = &k;
    if (!on) {
        Log("Knock: what's under #%d isn't known (its ray not back yet): it lands as on %s", id, as);
        return as;
    }
    const brass::Ground ground = brass::GroundOf(g_grounds, on->what, on->physics, on->floor);
    pitch = LandPitch(ground);
    Log("Knock: #%d lands on %s (physics material %d, material %d): as on %s, pitch %.2f", id, brass::kGroundNames[ground], on->physics, on->material, LandOn(ground), pitch);
    return LandOn(ground);
}

}  // namespace gunknock
