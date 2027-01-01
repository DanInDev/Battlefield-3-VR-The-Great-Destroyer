// brass.h in the game: which gun is in the hands and its rounds (its count going down, as recoilrun.cpp counts them), each round's casing thrown out of the
// drawn gun's port (casings::ShotStart) with the gun's own speed and the player's walk, its way asked of the game's own rays (ground::Way), and what lands
// played (sounds::PlayAt). Render thread, but ReadWords (the reader's): the words are handed over whole. With "casingclink 0" a frame costs one read of a flag.

#include "brassrun.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "ammo.h"
#include "brass.h"
#include "casings.h"
#include "ground.h"
#include "input.h"
#include "landing.h"
#include "log.h"
#include "loose.h"
#include "posebridge.h"
#include "recoilguns.h"
#include "shotcount.h"
#include "skin.h"
#include "sounds.h"

namespace brassrun {
#ifdef BRASSRUN_TEST  // (tools/brasstest.cpp's own clock and fire button)
double TestClock();
bool TestTrigger();
#endif
namespace {

static_assert(brass::kWhatTerrain == ground::kTerrain && brass::kWhatStatic == ground::kStatic && brass::kWhatGroup == ground::kGroup &&
              brass::kWhatMoving == ground::kMoving && brass::kWhatBreakable == ground::kBreakable && brass::kWhatWater == ground::kWater);
constexpr uint32_t kRayFlags = landing::kFlags & ~0x04u;  // the loose things' rays go through water (0x04: ground.cpp): a casing's stop on it

std::mutex g_mutex;
brass::Values g_read;                // the reader's
std::atomic<unsigned> g_reads{0};    // moved with each change of it
std::atomic<bool> g_on{brass::kOnByDefault};

brass::Values g_values;  // the render thread's own
unsigned g_have = 0;
brass::Falls g_falls;
brass::Mixer g_mixer;
brass::Random g_random;

const brass::Gun* g_gun = nullptr;
const recoilguns::Row* g_row = nullptr;
int g_loaded = -1, g_slot = -1;
unsigned g_writes = 0;
shotcount::HandOut g_handOut;  // (a server's magazine out by hand: no round, no casing)
double g_triggerAt = -1e9, g_shotAt = -1e9, g_roofAskedAt = -1e9;
uint32_t g_round = 0, g_roofRay = 0;
bool g_roof = false;
float g_ports[4][3] = {};  // the gun's port in the room, its last frames
double g_portAt[4] = {};
int g_portCount = 0;
int g_preload = 0;  // the next clip to be made ready; -1 all are

// The seen ones' (casings 2): the last thrown ids, and their touches waiting for a ray to say what's under them.
int g_ids[256] = {};
bool g_down[256] = {};  // it has landed
size_t g_idAt = 0;
struct Touch {
    uint32_t serial = 0;
    double at = 0.0;
    float p[3] = {};
    size_t slot = 0;  // its casing's in g_ids
    brass::Kind kind = brass::k556;
} g_touch[16];

// A stretch of fire, for the log's one line.
struct Burst {
    int rounds = 0, clinks = 0, hops = 0, grounds[brass::kGrounds] = {}, material[6] = {}, what[6] = {}, times[6] = {}, materials = 0;
    double first = 0.0, energy = 0.0, loudest = 0.0, energyAt = 0.0;
    float nearest = 99.0f;
    double micros = 0.0, most = 0.0;
    int frames = 0, landed = 0, byFeet = 0, rays = 0;
    double rayMicros = 0.0, rayMost = 0.0;  // on the game's own thread, where they're cast
} g_burst;

#ifdef BRASSRUN_TEST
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

uint32_t AskRay(void*, const float* from, const float* to) { return ground::Way(from, to, kRayFlags, true); }
int RayBack(void*, uint32_t serial, brass::Met& out) {
    ground::SweepHit hit;
    const int back = ground::SweepBack(serial, hit);
    if (back <= 0)
        return back;
    ++g_burst.rays, g_burst.rayMicros += hit.micros, g_burst.rayMost = std::fmax(g_burst.rayMost, hit.micros);
    out = brass::Met{};
    out.hit = hit.hit;
    if (hit.hit) {
        for (int i = 0; i < 3; ++i) {
            if (!std::isfinite(hit.point[i]) || !std::isfinite(hit.normal[i]))
                return -1;
            out.point[i] = hit.point[i], out.normal[i] = hit.normal[i];
        }
        out.along = std::isfinite(hit.along) ? hit.along : 1.0f;
        out.what = hit.what, out.material = hit.material, out.physics = hit.physics, out.floor = hit.floor;
    }
    return 1;
}
const brass::Rays kRays{nullptr, &AskRay, &RayBack};

// The gun in the hands, by the mod's own knowledge of what's drawn, else by the name of what's in the hands' slot.
const recoilguns::Row* RowNow(int slot) {
    if (skin::LauncherInHand())
        return nullptr;
    const char* shape = skin::TrainPistolInHand() ? "m9" : skin::HeldShape();
    if (shape)
        for (const recoilguns::Row& r : recoilguns::kRows)
            if (r.shape && std::strcmp(r.shape, shape) == 0)
                return &r;
    if (const recoilguns::Row* row = ammo::RowInSlot(slot))
        return row;
    if (skin::RifleInHand())
        for (const recoilguns::Row& r : recoilguns::kRows)
            if (std::strcmp(r.name, "M416") == 0)
                return &r;
    return nullptr;
}

// What a gun throws: the table's, or, for a gun with a throw of its own that isn't in it, by its casing.
const brass::Gun* GunOf(const recoilguns::Row& row) {
    if (const brass::Gun* gun = brass::GunNamed(row.name))
        return gun;
    const casings::Emitter* e = casings::EmitterFor(row.shape);
    if (!e)
        return nullptr;
    static brass::Gun s_other;
    s_other = brass::Gun{row.name, e->kind == casings::k9 ? brass::k9 : e->kind == casings::k545 ? brass::k545 : e->kind == casings::k762 ? brass::k762 : brass::k556,
                         row.shape, false, {}};
    return &s_other;
}

// The clips made ready while nothing's fired, one every few frames: the first clink never waits for the disk.
void MakeReady() {
    if (g_preload < 0)
        return;
    static int s_wait = 0;
    if (++s_wait % 6)
        return;
    int at = g_preload++;
    for (const brass::Takes& t : brass::kTakes) {
        if (at < t.count) {
            char name[32];
            sprintf_s(name, t.clip, at);
            sounds::Preload(name);
            return;
        }
        at -= t.count;
    }
    g_preload = -1;
}

void SayBurst() {
    Burst& b = g_burst;
    char on[256] = {}, met[160] = {};  // (all 14 kinds of ground at their longest: 254)
    for (int g = 0; g < brass::kGrounds; ++g)
        if (b.grounds[g]) {
            const size_t n = std::strlen(on);
            sprintf_s(on + n, sizeof(on) - n, "%s%d %s", n ? ", " : "", b.grounds[g], brass::kGroundNames[g]);
        }
    static const char* const kWhat[] = {"?", "terrain", "static", "group", "moving", "breakable", "water"};
    for (int i = 0; i < b.materials; ++i) {
        const size_t n = std::strlen(met);
        sprintf_s(met + n, sizeof(met) - n, "%s%d (%s) x%d", n ? ", " : "", b.material[i], b.what[i] >= 0 && b.what[i] <= 6 ? kWhat[b.what[i]] : "?", b.times[i]);
    }
    Log("Brass: %d rounds of the %s (%s): %d casings down, %d heard and %d hops (%s), the first %.2f s after its round, the nearest %.1f m, the most at once "
        "%.0f dB of full scale; %s; physics materials %s; %d by the feet's height; %.1f us a frame, %.0f at most, and "
        "on the game's thread %d rays, %.1f us a frame, %.0f the longest",
        b.rounds, g_gun ? g_gun->name : "gun", g_gun ? brass::kKindNames[g_gun->kind] : "?", g_falls.landed - b.landed, b.clinks, b.hops, on[0] ? on : "none", b.first,
        b.nearest < 99.0f ? b.nearest : 0.0f, b.loudest > 0.0 ? 10.0 * std::log10(b.loudest) - 24.0 : -120.0, g_roof ? "under a roof" : "under the sky", met[0] ? met : "none",
        g_falls.byFeet - b.byFeet, b.frames ? b.micros / b.frames : 0.0, b.most, b.rays, b.frames ? b.rayMicros / b.frames : 0.0, b.rayMost);
    b = Burst{};
}

void Played(const brass::Play& p, double now) {
    Burst& b = g_burst;
    if (p.hop)
        ++b.hops;
    else {
        if (!b.clinks++)
            b.first = p.after;
        ++b.grounds[p.ground];
        int i = 0;
        while (i < b.materials && (b.material[i] != p.physics || b.what[i] != p.what))
            ++i;
        if (i < static_cast<int>(std::size(b.material))) {
            if (i == b.materials)
                b.material[b.materials] = p.physics, b.what[b.materials++] = p.what;
            ++b.times[i];
        }
    }
    b.nearest = std::fmin(b.nearest, p.metres);
    b.energy = b.energy * std::exp(-(now - b.energyAt) / 0.1) + p.gain * p.gain;  // (a clink's loud part is about a tenth of a second)
    b.energyAt = now;
    b.loudest = std::fmax(b.loudest, b.energy);
    if (g_values.log)
        Log("Brass: %s on %s (physics material %d, material %d) at (%.2f %.2f %.2f), %.1f m off, pan %+.2f, %.2f s after its round: %s at %.0f dB of full scale, pitch %.2f",
            p.hop > 0 ? "a hop" : p.hop < 0 ? "a knock" : "a casing", brass::kGroundNames[p.ground], p.physics, p.material, p.at[0], p.at[1], p.at[2], p.metres, p.pan, p.after,
            p.clip, p.db - 24.0f, p.pitch);
}

// The gun's own speed where its port is, in the room, over its last frames (as held: not the kick's).
void PortSpeed(const float* port, double now, float* out) {
    out[0] = out[1] = out[2] = 0.0f;
    if (g_portCount >= 4 && now - g_portAt[0] > 1e-3 && now - g_portAt[0] < 0.25)
        for (int i = 0; i < 3; ++i)
            out[i] = (port[i] - g_ports[0][i]) / static_cast<float>(now - g_portAt[0]);
    const float speed = std::sqrt(out[0] * out[0] + out[1] * out[1] + out[2] * out[2]);
    if (!(speed <= 12.0f))
        out[0] = out[1] = out[2] = 0.0f;
}
void KeepPort(const float* port, double now) {
    if (g_portCount == 4) {
        std::memmove(g_ports[0], g_ports[1], sizeof(g_ports[0]) * 3);
        std::memmove(g_portAt, g_portAt + 1, sizeof(double) * 3);
        --g_portCount;
    }
    std::memcpy(g_ports[g_portCount], port, sizeof(g_ports[0]));
    g_portAt[g_portCount++] = now;
}
void Transform(const float* m, const float* p, float* out) {
    for (int i = 0; i < 3; ++i)
        out[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
}

size_t NewSlot(int id) {
    const size_t at = g_idAt++ % std::size(g_ids);
    g_ids[at] = id, g_down[at] = false;
    return at;
}
size_t SlotOf(int id) {
    for (size_t i = 0; i < std::size(g_ids); ++i)
        if (g_ids[i] == id)
            return i;
    return NewSlot(id);
}

void Shots(const loose::Frame& f, double now, int slot) {
    if (TriggerDown())
        g_triggerAt = now;
    const recoilguns::Row* row = f.gun ? RowNow(slot) : nullptr;
    if (row != g_row || slot != g_slot) {
        g_row = row, g_slot = slot;
        g_gun = row ? GunOf(*row) : nullptr;
        g_loaded = -1, g_portCount = 0;
    }
    if (!g_gun) {
        if (casings::Mode() == 2)
            casings::TakeShots(nullptr);
        return;
    }
    if (g_values.on)
        MakeReady();
    const casings::Emitter* emitter = casings::EmitterFor(g_row->shape);  // (its own, held by the mod; else the likest one's)
    if (!emitter)
        emitter = casings::EmitterFor(g_gun->thrower);
    if (!emitter)
        return;
    const float* port = g_gun->ownPort ? g_gun->port : emitter->port;
    float portRoom[3], speed[3];
    Transform(f.gunRoom, port, portRoom);
    PortSpeed(portRoom, now, speed);
    KeepPort(portRoom, now);
    int loaded = -1;
    if (!ammo::RoundsInHand(loaded))
        loaded = -1;
    const unsigned writes = ammo::CountWrites();
    // (RoundsInHand tells a server's count one higher than the gun has: ammo::Get.)
    const bool magazine = g_handOut.Drop(now, posebridge::MagazinesOut(), g_loaded - 1, loaded - 1);
    const int rounds = magazine ? 0 : brass::Rounds(g_loaded, loaded, writes != g_writes, now - g_triggerAt <= 0.3 && !ammo::M320UpOrRecent());
    g_loaded = loaded, g_writes = writes;
    // ("casings 2", its kind drawable: thrown to be seen, and heard as loose lands it; else unseen.)
    const bool seen = casings::Mode() == 2 && g_gun->kind != brass::kHull && g_gun->kind != brass::k50 && casings::Drawable(emitter->kind);
    if (casings::Mode() == 2)
        casings::TakeShots(emitter);  // (which kind the gun in the hands throws: the game's own of it aren't drawn meanwhile)
    for (int r = 0; r < rounds; ++r) {
        casings::Throw t;
        t.gun = emitter, t.port = port;
        std::memcpy(t.gunRoom, f.gunRoom, sizeof(t.gunRoom));
        std::memcpy(t.roomToArms, f.roomToArms, sizeof(t.roomToArms));
        t.seed = static_cast<uint32_t>(g_random.Next() * 1e9f) + ++g_round;
        casings::Start start;
        if (!casings::ShotStart(t, start))
            continue;
        float at[3], v[3];
        Transform(f.roomToArms, portRoom, at);
        for (int i = 0; i < 3; ++i) {
            at[i] += static_cast<float>(f.origin[i]);
            v[i] = start.velocity[i] + f.walk[i] + f.roomToArms[i * 4] * speed[0] + f.roomToArms[i * 4 + 1] * speed[1] + f.roomToArms[i * 4 + 2] * speed[2];
        }
        if (!seen && g_values.on) {
            g_falls.Throw(now - 0.02 * (rounds - 1 - r), at, v, g_gun->kind);
        } else if (const int id = !seen ? 0 : loose::Flick(*start.spec, start.kind, start.bone, 0, start.velocity, start.axis, start.spin, f)) {
            NewSlot(id);
        }
        if (!g_burst.rounds)
            g_burst.landed = g_falls.landed, g_burst.byFeet = g_falls.byFeet;
        ++g_burst.rounds;
        g_shotAt = now;
    }
}

brass::Ear EarNow(const loose::Frame& f) {
    brass::Ear ear;
    for (int i = 0; i < 3; ++i)
        ear.at[i] = f.eye[i] + static_cast<float>(f.origin[i]);
    // Its right: level, across where it looks.
    if (const float flat = std::sqrt(f.look[0] * f.look[0] + f.look[2] * f.look[2]); flat > 1e-3f)
        ear.right[0] = -f.look[2] / flat, ear.right[1] = 0.0f, ear.right[2] = f.look[0] / flat;
    ear.feet = ear.at[1] - input::StanceEyeHeight();
    ear.roof = g_roof;
    return ear;
}

void Roof(const float* head, double now) {
    if (g_roofRay) {
        ground::SweepHit hit;
        const int back = ground::SweepBack(g_roofRay, hit);
        if (back > 0)
            g_roof = brass::RoofOf(hit.hit, hit.physics);
        if (back || now - g_roofAskedAt > 0.4)
            g_roofRay = 0;
    } else if (now - g_shotAt < 0.5 && now - g_roofAskedAt > 0.5) {
        const float to[3] = {head[0], head[1] + brass::kRoof, head[2]};
        g_roofRay = ground::Way(head, to, landing::kFlags);
        g_roofAskedAt = now;
    }
}

}  // namespace

// The words of the casings seen (casings.h): "casings 2" and the rest, each its default without its line.
void ReadSeen(const char* text) {
    int mode = 1, passes = 6, any = -1, log = 1;
    float speed = 1.0f, spin = 1.0f;
    unsigned mesh[casings::kKinds] = {234, 0, 0, 114};
    for (const char* at = text ? text : ""; *at;) {
        const char* rest = nullptr;
        int kind = -1;
        unsigned count = 0;
        if (brass::Word(at, "casings", &rest))
            sscanf_s(rest, "%d", &mode);
        else if (brass::Word(at, "casingsmesh", &rest) && sscanf_s(rest, "%d %u", &kind, &count) == 2 && kind >= 0 && kind < casings::kKinds)
            mesh[kind] = count;
        else if (brass::Word(at, "casingspasses", &rest))
            sscanf_s(rest, "%d", &passes);
        else if (brass::Word(at, "casingsanycontext", &rest))
            sscanf_s(rest, "%d", &any);
        else if (brass::Word(at, "casingslog", &rest))
            sscanf_s(rest, "%d", &log);
        else if (brass::Word(at, "casingsspeed", &rest))
            sscanf_s(rest, "%f", &speed);
        else if (brass::Word(at, "casingsspin", &rest))
            sscanf_s(rest, "%f", &spin);
        at = std::strchr(at, '\n');
        if (!at)
            break;
        ++at;
    }
    for (int k = 0; k < casings::kKinds; ++k)
        casings::SetMeshCount(k, mesh[k]);
    casings::SetThrow(speed, spin);
    casings::SetPasses(passes);
    if (any >= 0)
        casings::SetAnyContext(any != 0);
    casings::SetLog(log != 0);
    if (mode == 2 || casings::Mode() == 2)  // ("casings 0" and "casings 1" are effects.cpp's)
        casings::SetMode(mode);
}

void ReadWords(const char* text) {
    const brass::Values v = brass::Read(text);
    ReadSeen(text);
    {
        std::lock_guard lock(g_mutex);
        g_read = v;
    }
    g_on.store(v.on, std::memory_order_relaxed);
    g_reads.fetch_add(1, std::memory_order_release);
}
bool Taken(const char* line) { return brass::Taken(line); }

bool Threw(int id) {
    if (g_idAt)
        for (const int i : g_ids)
            if (i == id)
                return true;
    return false;
}

void After(const loose::Result& r, const loose::Frame& f) {
    if (casings::Mode() != 2)
        return;
    casings::SetLoose(r, f);
    if (!g_values.on)
        return;
    const double now = Clock();
    static constexpr brass::Kind kKindOf[casings::kKinds] = {brass::k556, brass::k545, brass::k762, brass::k9};
    for (int h = 0; h < r.hits; ++h) {
        const loose::Hit& hit = r.hit[h];
        if (!casings::IsLooseCasing(hit.kind) || (!hit.first && hit.speed < 0.9f))
            continue;
        for (Touch& t : g_touch) {
            if (t.at > 0.0)
                continue;
            float from[3], to[3];
            for (int i = 0; i < 3; ++i)
                t.p[i] = from[i] = to[i] = hit.at[i] + static_cast<float>(f.origin[i]);
            from[1] += 0.12f, to[1] -= 0.10f;
            t.at = now, t.slot = SlotOf(hit.id), t.kind = kKindOf[hit.kind - casings::kLooseKind];
            t.serial = ground::Way(from, to, kRayFlags, true);
            break;
        }
    }
    for (Touch& t : g_touch) {
        if (!(t.at > 0.0))
            continue;
        ground::SweepHit under;
        const int back = t.serial ? ground::SweepBack(t.serial, under) : -1;
        if (back == 0 && now - t.at < 0.1)
            continue;
        const bool known = back > 0 && under.hit && std::fabs(under.normal[1]) >= brass::kFloor;
        const int hop = brass::TouchOf(back > 0, known, g_down[t.slot]);
        const double at = t.at;
        t.at = 0.0;
        const brass::Ear ear = EarNow(f);
        float to[3] = {t.p[0] - ear.at[0], t.p[1] - ear.at[1], t.p[2] - ear.at[2]};
        const float metres = std::sqrt(to[0] * to[0] + to[1] * to[1] + to[2] * to[2]);
        brass::Play play;
        play.material = known ? under.material : -1, play.physics = known ? under.physics : -1, play.what = known ? under.what : 0;
        play.after = at - g_shotAt;
        std::memcpy(play.at, t.p, sizeof(play.at));
        const brass::Ground on = known ? brass::GroundOf(g_values, under.what, under.physics, under.floor) : ear.roof || hop < 0 ? brass::kHard : brass::kDirt;
        if (!g_mixer.Take(now, t.kind, on, ear.roof, metres, hop, g_values.volume, g_random, play))
            continue;
        if (metres > 0.01f)
            play.pan = std::fmax(-0.8f, std::fmin(0.8f, (to[0] * ear.right[0] + to[1] * ear.right[1] + to[2] * ear.right[2]) / metres));
        sounds::PlayAt(play.clip, play.pan, play.gain, play.pitch, true);
        Played(play, now);
    }
}

void Before(const loose::Frame& f) {
    static bool s_on = false;
    if (!g_on.load(std::memory_order_relaxed)) {
        if (casings::Mode() == 2)
            g_values.on = false, Shots(f, Clock(), ammo::HandSlot()), g_burst = Burst{};
        if (s_on) {
            s_on = false;
            g_falls.Clear();
            g_loaded = -1;
            g_burst = Burst{};
            Log("Brass: off (weapon.txt \"casingclink 0\"): no casing of the mod's is heard");
        }
        return;
    }
    const double now = Clock();
    if (const unsigned reads = g_reads.load(std::memory_order_acquire); reads != g_have || !s_on) {
        std::lock_guard lock(g_mutex);
        if (!s_on || g_read.volume != g_values.volume || g_read.namedCount != g_values.namedCount || g_read.log != g_values.log)
            Log("Brass: on (weapon.txt \"casingclink\"): each round's casing is heard where it lands, with the game's own recordings, volume %.2f, %d grounds named",
                g_read.volume, g_read.namedCount);
        g_values = g_read;
        g_have = reads;
        s_on = true;
    }
    if (g_falls.Away(now)) {  // (this wasn't stepped for a while: a scene, a death, a load)
        g_loaded = -1, g_portCount = 0;
        for (Touch& t : g_touch)
            t.at = 0.0;
    }
    const brass::Ear ear = EarNow(f);
    Shots(f, now, ammo::HandSlot());
    if (!g_burst.rounds)
        return;  // (nothing fired lately: no more than this)
    Roof(ear.at, now);
    g_falls.Step(now, kRays, ear, g_values);
    brass::Play play;
    while (g_falls.Next(now, ear, g_values, g_mixer, g_random, play)) {
        sounds::PlayAt(play.clip, play.pan, play.gain, play.pitch, true);
        Played(play, now);
    }
    const double micros = (Clock() - now) * 1e6;
    g_burst.micros += micros, g_burst.most = std::fmax(g_burst.most, micros), ++g_burst.frames;
    if (now - g_shotAt > 1.5 && !g_falls.Busy())
        SayBurst();
}

}  // namespace brassrun
