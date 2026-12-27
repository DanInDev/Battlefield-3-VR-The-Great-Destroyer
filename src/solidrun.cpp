#include "solidrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cfloat>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <mutex>

#include "aim.h"
#include "ammo.h"
#include "at4shot.h"
#include "bulletspeed.h"
#include "camera.h"
#include "collide.h"
#include "ground.h"
#include "gunknockrun.h"
#include "gunshape.h"
#include "input.h"
#include "knifehit.h"
#include "log.h"
#include "foregrips.h"
#include "gunbodies.h"
#include "guntopsrun.h"
#include "loosepushrun.h"
#include "mountseat.h"
#include "palmflatrun.h"
#include "proneaimrun.h"
#include "skin.h"
#include "seenplacesrun.h"
#include "seenplaces.h"
#include "solid.h"
#include "solidhold.h"
#include "solidmenrun.h"
#include "solidwords.h"
#include "togetherpolicy.h"

namespace {

// ---- The words ----
std::atomic<bool> g_any{solid::kGunByDefault || solid::kHandsByDefault || solid::kCornersByDefault}, g_shotOn{solid::kGunByDefault || solid::kCornersByDefault}, g_wayOn{false}, g_waysWritten{false}, g_blind{false};
std::mutex g_mutex;  // the words, the shot and the ways: what more than one caller reads. Never held over a call of skin's, ground's or the log's
solidwords::Words g_words;
bool g_wordsSaid = false;

// ---- The frame's own (hands::Update's thread alone) ----
solid::World g_world;
solid::Switches g_on;     // this frame's words
solid::FrameIn g_in;      // ... and what the gun's step was given: the hands' goes by it
uint32_t g_serial = 0;
bool g_stepped = false;   // Gun has run this frame
bool g_unsent = false;    // rays of it not asked for yet
solidhold::Beside g_beside;  // where each hand is to the gun this frame
std::atomic<float> g_lift[3];
solid::Settled g_blindFire;

// The shot (what the draws read). Under g_mutex.
struct Shot {
    solid::ShotIn in;
    int origin[3] = {};
    bool have = false;
    ULONGLONG at = 0;
};
Shot g_shot;
solid::Start g_startWas = solid::Start::kClear;  // (for the line)
float g_startShort = 0.0f;
bool g_startNew = false;

// ---- One gun's own numbers, worked out once for each ----
struct Shape {
    uint32_t id = 0;
    const loose::Spec* body = nullptr;
    bool haveTip = false, haveUnder = false;
    float tip[3] = {};
    int probes = 0;                         // what may come to lie on something: the handguard's underside first, then the hull's ends and middle
    solid::Probe probe[solid::kProbes];
    int underTries = 0;
    ULONGLONG underAt = 0;
};
Shape g_shape;
guntopsrun::Low g_low;    // ... and all of it from below (weapon.txt "solidtops")
ULONGLONG g_lowAt = 0;
constexpr float kUnderBore = 0.036f;  // a handguard's underside under its bore (the M416's, 73 mm high), till its shape has been asked
constexpr float kUnderAt = 0.6f;      // along the barrel, from the gun's own middle to the muzzle: the handguard
constexpr float kStockFrom = -0.08f;  // behind this of the gun's own middle: its stock

// ---- The lines: events, each kind once a second at most ----
struct Said {
    ULONGLONG at = 0;
    bool Now() {
        const ULONGLONG now = GetTickCount64();
        if (now - at < 1000)
            return false;
        at = now;
        return true;
    }
};

// The muzzle: the furthest forward of the gun's hull (what lies on the ground when it's dropped: its suppressor with it), across the middle of what's that far.
// And its parts that may come to lie on something: the hull's points by where they are along the gun, the muzzle's end, the magazine's stretch, the stock.
void ReadGun(const gunprofile::Profile& p) {
    g_shape = Shape{};
    g_shape.id = p.id;
    g_shape.body = p.body;
    float z = -1.0f;
    if (p.body && p.body->hull && p.body->hullPoints > 0) {
        for (int i = 0; i < p.body->hullPoints; ++i)
            z = std::fmax(z, p.body->hull[i][2]);
        int n = 0;
        for (int i = 0; i < p.body->hullPoints; ++i)
            if (p.body->hull[i][2] > z - 0.02f)
                g_shape.tip[0] += p.body->hull[i][0], g_shape.tip[1] += p.body->hull[i][1], ++n;
        if (n)
            g_shape.tip[0] /= static_cast<float>(n), g_shape.tip[1] /= static_cast<float>(n);
    } else {
        z = p.boxMax[2];
        g_shape.tip[0] = 0.5f * (p.boxMin[0] + p.boxMax[0]), g_shape.tip[1] = 0.5f * (p.boxMin[1] + p.boxMax[1]);
    }
    g_shape.tip[2] = z;
    g_shape.haveTip = solid::Fine(g_shape.tip, 3) && z > 0.1f && z < 2.0f;
    solid::Probe& guard = g_shape.probe[0];
    guard.at[0] = g_shape.tip[0], guard.at[1] = g_shape.tip[1] - kUnderBore, guard.at[2] = z * kUnderAt;
    std::memcpy(guard.points[0], guard.at, sizeof(guard.at));
    guard.n = 1;
    g_shape.probes = 1;
    for (int part = 0; part < 3 && p.body && p.body->hull; ++part) {
        const float from = part == 0 ? 0.5f * z : part == 1 ? kStockFrom : -FLT_MAX, to = part == 0 ? FLT_MAX : part == 1 ? 0.5f * z : kStockFrom;
        solid::Probe q;
        for (int i = 0; i < p.body->hullPoints && q.n < solid::Probe::kMost; ++i) {
            const float* at = p.body->hull[i];
            if (at[2] < from || at[2] >= to || !solid::Fine(at, 3))
                continue;
            std::memcpy(q.points[q.n++], at, sizeof(q.points[0]));
            for (int k = 0; k < 3; ++k)
                q.at[k] += at[k];
        }
        if (!q.n)
            continue;
        for (float& a : q.at)
            a /= static_cast<float>(q.n);
        g_shape.probe[g_shape.probes++] = q;
    }
    if (g_shape.haveTip)
        Log("Solid: the %s: its muzzle at (%.3f %.3f %.3f) of its own; %d parts of it can lie on something", p.name, static_cast<double>(g_shape.tip[0]),
            static_cast<double>(g_shape.tip[1]), static_cast<double>(g_shape.tip[2]), g_shape.probes);
    else
        Log("Solid: the %s: where its muzzle is isn't known: it stops at no wall", p.name);
}

// All of it from below, with what's on it: as it comes into the hands, and as a foregrip goes on it or off.
void ReadLow(const gunprofile::Profile& p, bool again) {
    const ULONGLONG now = GetTickCount64();
    if (!again && now - g_lowAt < 250)
        return;
    g_lowAt = now;
    float bone[3] = {};
    const bool m416 = p.body == &gunbody::kM416 || p.body == &gunbodies::kM416Bare;
    const bool foregrip = !m416 && skin::HeldForegripAt(p.id, bone);  // (of a gun just taken up nothing is known yet: false, and asked again)
    if (!again && foregrip == g_low.foregrip && (!foregrip || solid::Apart(bone, g_low.bone) < 0.002f))
        return;
    const char* shape = m416 ? "m416" : nullptr;
    for (const gunbodies::Body& b : gunbodies::kBodies)
        if (!shape && b.spec == p.body)
            shape = b.shape;
    guntopsrun::Make(g_low, shape, p.body == &gunbody::kM416, foregrip ? bone : nullptr, g_shape.tip[2]);
    g_low.foregrip = foregrip;
    std::memcpy(g_low.bone, bone, sizeof(bone));
    if (g_low.known)
        Log("Solid: the %s from below: known at %d places along it%s%s, its lowest %.1f cm under its bore (weapon.txt solidtops)", p.name, g_low.whole.n, p.body == &gunbody::kM416 ? ", its grenade launcher with it" : "",
            foregrip ? ", its foregrip with it" : "", static_cast<double>(guntopsrun::Deepest(g_low, g_shape.tip[1]) * 100.0f));
    else
        Log("Solid: the %s from below: not measured (%s): it lies on things by its body's own points", p.name, shape ? shape : "no shape of its own");
}

// Its handguard's underside from its shape (gunshape.h), once that's been read: up from under it to where the gun begins.
void ReadUnder() {
    const ULONGLONG now = GetTickCount64();
    if (g_shape.haveUnder || !g_shape.haveTip || g_shape.underTries >= 20 || now - g_shape.underAt < 500)
        return;
    g_shape.underAt = now;
    ++g_shape.underTries;
    for (float y = g_shape.tip[1] - 0.15f; y < g_shape.tip[1]; y += 0.004f) {
        const float p[3] = {g_shape.tip[0], y, g_shape.tip[2] * kUnderAt};
        float d = 1.0f;
        if (gunshape::Distance(p, d) && d < 0.003f) {
            g_shape.probe[0].at[1] = g_shape.probe[0].points[0][1] = y;
            g_shape.haveUnder = true;
            return;
        }
    }
}

const char* KindText(ground::What w) {
    static constexpr const char* kText[] = {"unknown", "terrain", "static", "group", "moving", "breakable", "water", "trigger", "a soldier", "a body"};
    return static_cast<unsigned>(w) < sizeof(kText) / sizeof(kText[0]) ? kText[w] : "unknown";
}
// ... and by which of its shapes: a face only the coarse ones have says so (SweepHit::coarse).
const char* KindText(const solid::Ray& r) {
    static constexpr const char* kText[] = {"unknown", "terrain", "static, its coarse shape", "group, a coarse shape", "moving, its coarse shape", "breakable, its coarse shape"};
    return r.coarse && static_cast<unsigned>(r.what) < sizeof(kText) / sizeof(kText[0]) ? kText[r.what] : KindText(r.what);
}

// Said once a hold is whole (eased in), or as soon as a line may go again: a hold is never left unsaid while it lasts. And once more when what's drawn by it
// changes (the word switched on with the muzzle in the wall already).
void SayContact(const char* what, const solid::Contact& c, bool& heldWas, const char*& saidAs, const solid::Ray& ray, float deep, Said& stopped, Said& let) {
    const bool held = c.pushed > 0.0f;
    if (held && saidAs != what && c.ease >= 1.0f && stopped.Now()) {
        saidAs = what;
        Log("Solid: %s stops at a wall (%s, material %d), %.1f cm back", what, KindText(ray), ray.material, static_cast<double>(c.pushed * 100.0f));
    }
    if (!held)
        saidAs = nullptr;
    if (!held && heldWas) {
        ++g_world.tally.letGo[static_cast<int>(c.why)];
        if (c.why != solid::Why::kHolds && let.Now()) {
            if (c.why == solid::Why::kTooDeep && deep > 0.0f)
                Log("Solid: %s lets go: too deep (%.0f cm)", what, static_cast<double>(deep * 100.0f));
            else
                Log("Solid: %s lets go: %s", what, solid::WhyText(c.why));
        }
    }
    heldWas = held;
}

// What the floor he's on carries: said once it's more than a touch, and once it's nothing again, each once a second at most.
void SayFloor() {
    static bool s_on[3] = {};
    static Said s_said[3];
    static constexpr const char* kWhat[3] = {"the gun", "the left hand", "the right hand"};
    for (int k = 0; k < 3; ++k) {
        const float up = (k == 0 ? g_on.gun : g_on.gun || g_on.hands) ? g_world.lift[k] : 0.0f;
        const bool on = s_on[k] ? up > 0.0f : up > 0.02f;
        if (on == s_on[k] || !s_said[k].Now())
            continue;
        s_on[k] = on;
        const solid::Ray& r = g_world.rays[solid::kFeet];
        if (on)
            Log("Solid: %s lies on the floor he's on (%s, material %d%s), %.0f cm up; that floor %.2f m under the game's eye%s", kWhat[k], g_world.feet.guessed ? "not seen by the rays" : KindText(r),
                r.material, g_in.prone ? "; he lies" : "", static_cast<double>(up * 100.0f), static_cast<double>(g_in.haveShotEye ? g_in.shotEye[1] - g_world.feet.at[1] : 0.0f),
                g_in.aligned > 0.5f ? "; an eye at its sights" : "");
        else
            Log("Solid: %s is off the floor", kWhat[k]);
    }
}

// weapon.txt "solidlog 1": the second's tally.
void SayTally() {
    static ULONGLONG s_at = 0;
    const ULONGLONG now = GetTickCount64();
    if (!g_on.log || !s_at) {
        s_at = g_on.log ? now : 0;
        g_world.tally = solid::Tally{};
        return;
    }
    if (now - s_at < 1000)
        return;
    const solid::Tally t = g_world.tally;
    g_world.tally = solid::Tally{};
    s_at = now;
    char kinds[256] = "none", lets[256] = "never";
    size_t n = 0, m = 0;
    for (int k = 0; k < 10; ++k)
        if (t.kinds[k] && n < sizeof(kinds) - 32)
            n += std::snprintf(kinds + n, sizeof(kinds) - n, "%s%s %u", n ? ", " : "", KindText(static_cast<ground::What>(k)), t.kinds[k]);
    for (int k = 0; k < t.materialCount && n < sizeof(kinds) - 32; ++k)
        n += std::snprintf(kinds + n, sizeof(kinds) - n, "%s%d x%u", k ? ", " : "; materials ", t.materials[k], t.materialHits[k]);
    for (int k = 0; k < static_cast<int>(solid::Why::kWhys); ++k)
        if (t.letGo[k] && m < sizeof(lets) - 64)
            m += std::snprintf(lets + m, sizeof(lets) - m, "%s%s %u", m ? ", " : "", solid::WhyText(static_cast<solid::Why>(k)), t.letGo[k]);
    static int s_tops = 0;
    const int tops = g_world.slide.stay.tops.asked - s_tops;  // (straight down for what the gun lies on, guntops.h)
    s_tops += tops;
    const float rays = static_cast<float>(std::max(1u, t.rays - t.lost)), fans = static_cast<float>(std::max(1u, t.fans));
    Log("Solid: in the last second: %u frames, %u fans back, %u rays (%u lost), %.1f us a ray (%.1f the worst), %.1f us a frame (%.1f the worst); the answers %.1f "
        "frames old, %u fans not taken; %u hits on what only the coarse shapes have; %.1f rays a frame down for what the gun lies on, %u fans' time spent",
        t.frames, t.fans, t.rays, t.lost, static_cast<double>(t.micros / rays), static_cast<double>(t.worstRay), static_cast<double>(t.micros / fans),
        static_cast<double>(t.worstFan), static_cast<double>(t.age / fans), t.notAsked, t.coarse, static_cast<double>(std::max(tops, 0)) / std::max(1u, t.frames), t.spent);
    Log("Solid: the room: moving in %u of those frames; standing, most the room moved in 70 ms %.1f mm, most it turned %.2f degrees; its tilt %.2f degrees at the "
        "most; another head than the last in %u",
        t.moving, static_cast<double>(t.movedStill * 1000.0f), static_cast<double>(t.turnedStill), static_cast<double>(t.tilt), t.whichOther);
    if (t.hits || t.deepest > 0.0f)
        Log("Solid: hits: %s; the muzzle %.0f cm in at the most; let go: %s; now: the gun %s, %.1f cm moved, %.1f cm lifted%s", kinds, static_cast<double>(t.deepest * 100.0f), lets,
            g_world.gun.latched ? "let go of till it's out" : solid::WhyText(g_world.gun.why), static_cast<double>(g_world.gun.pushed * 100.0f),
            static_cast<double>(g_world.rest.pushed * 100.0f), t.self ? "; his own body met by the rays at soldiers (passed by)" : "");
    if (g_on.floor && (t.lifted[0] > 0.0f || t.lifted[1] > 0.0f || t.lifted[2] > 0.0f))
        Log("Solid: on the floor: %s %.2f m under the game's eye; lifted at the most the gun %.1f cm, the left hand %.1f, the right %.1f; now %.1f, %.1f and %.1f; a hand with the gun %.2f and %.2f",
            g_world.feet.guessed ? "not seen, taken to be" : "it's", static_cast<double>(g_in.haveShotEye && g_world.feet.have ? g_in.shotEye[1] - g_world.feet.at[1] : 0.0f),
            static_cast<double>(t.lifted[0] * 100.0f), static_cast<double>(t.lifted[1] * 100.0f), static_cast<double>(t.lifted[2] * 100.0f), static_cast<double>(g_world.lift[0] * 100.0f),
            static_cast<double>(g_world.lift[1] * 100.0f), static_cast<double>(g_world.lift[2] * 100.0f), static_cast<double>(g_world.with[0]), static_cast<double>(g_world.with[1]));
}

// The rays of this frame, all together.
void Send() {
    g_unsent = false;
    g_world.asks = proneaimrun::Ask(g_world.ask, g_world.asks);
    if (palmflatrun::On())
        g_world.asks = palmflatrun::Ask(g_world.ask, g_world.asks);  // (its own rays, after these, in what room the fan has left)
    static uint32_t s_turn = 0;
    static constexpr uint8_t kAhead[5] = {solid::kBarrel, solid::kPalm0, solid::kPalm1, solid::kAhead0, solid::kAhead1};
    if (seenplaces::On())  // (one ray more, further on: whether what's there is drawn is known before the gun or a hand comes to it, seenplaces.h)
        g_world.asks = seenplaces::Ahead(g_world.ask, g_world.asks, ground::kFanMost, s_turn++, solid::kWorldFlags, kAhead, solid::kFeet);
    if (g_world.asks > 0 && !ground::AskFan(g_world.ask, g_world.asks))
        ++g_world.tally.notAsked;
}

// ---- The shot's ways ----
solid::Ways g_ways;                    // under g_mutex
unsigned g_frame = 1;                  // Tick's; under g_mutex
std::atomic<uintptr_t> g_ownPlace{0};  // the shot's data of the gun in the soldier's hands

// How fast a soldier that a ray met goes himself (m/s; under 0 not known yet): by his own place some 50 ms apart, whatever of him the ray met. The speed the game keeps with it is taken from
// the first ray on once one who walks has shown that it's kept for the men a client draws; till then one who kneels or lies and isn't said to go anywhere stands. The render thread's.
float SoldierSpeed(uint32_t physics, ULONGLONG now) {
    struct Man {
        uint32_t physics = 0;
        ULONGLONG at = 0, was = 0;  // last met; when his place was last taken
        float place[3] = {}, speed = -1.0f;
    };
    static Man s_men[8];
    static int s_next = 0;
    static bool s_kept = false;
    static const uint32_t s_vtable = static_cast<uint32_t>(reinterpret_cast<uintptr_t>(GetModuleHandleW(nullptr))) + static_cast<uint32_t>(poseread::kPhysicsVtable);
    const auto read = [](uint32_t at, void* out, size_t size) { return camera::SafeRead(at, out, size); };
    knifehit::Man m;
    if (!knifehit::ReadPhysics(read, physics, s_vtable, m))
        return -1.0f;
    const float told = std::sqrt(m.velocity[0] * m.velocity[0] + m.velocity[1] * m.velocity[1] + m.velocity[2] * m.velocity[2]);
    Man* man = nullptr;
    for (Man& x : s_men)
        if (x.physics == physics)
            man = &x;
    if (!man || now - man->at > 400) {
        if (!man)
            man = &s_men[s_next], s_next = (s_next + 1) % static_cast<int>(std::size(s_men));
        *man = Man{physics, now, now, {m.at[0], m.at[1], m.at[2]}, -1.0f};
    } else if (now - man->was >= 50) {
        const float d[3] = {m.at[0] - man->place[0], m.at[1] - man->place[1], m.at[2] - man->place[2]};
        man->speed = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) / (static_cast<float>(now - man->was) / 1000.0f);
        std::memcpy(man->place, m.at, sizeof(man->place));
        man->was = now;
        if (!s_kept && man->speed > 1.0f && man->speed < 8.0f && std::fabs(told - man->speed) < 0.5f * man->speed) {
            s_kept = true;
            Log("Solid: the game keeps a soldier's own speed (%.1f m/s told, %.1f by his places): taken from the first ray that meets one on", static_cast<double>(told), static_cast<double>(man->speed));
        }
    }
    man->at = now;
    return man->speed >= 0.0f ? man->speed : s_kept || (m.settled && m.pose > 0 && told < 0.3f) ? told : -1.0f;
}
std::atomic<bool> g_testOn{false};     // weapon.txt "cornertest"

bool WriteFloats(uintptr_t place, const float* what, size_t size) {
    __try {
        std::memcpy(reinterpret_cast<void*>(place), what, size);
        return true;
    } __except (EXCEPTION_EXECUTE_HANDLER) {
        return false;
    }
}
uintptr_t PointerAt(uintptr_t place) {
    uint32_t p = 0;
    return place && camera::SafeRead(place, &p, sizeof(p)) ? p : 0;
}

// The gun's own aim is past the look's limit, by a hand's (never the head's, a knife's or a seat's).
bool PastTheLimit() {
    const aim::Sourced s = aim::LastSource();
    return s.clamped && s.writes && GetTickCount64() - s.at < 100 &&
           (s.source == aim::Source::kHands || s.source == aim::Source::kTwoHands || s.source == aim::Source::kRightController);
}

// A test's evidence, a line for each round fired in it (its gun's loaded count gone down, +0xF4: ammo.cpp's): what the gun's own data held then, read back
// from the game. And, once a test, that it writes nothing (the gun's own place not among those the bullets' writers know, or no gun's).
void SayTest(uintptr_t firing, uintptr_t place) {
    static int s_loaded = -1;
    static uintptr_t s_firing = 0;
    static ULONGLONG s_from = 0;
    static bool s_none = false;
    if (!g_testOn.load(std::memory_order_relaxed)) {
        s_firing = 0, s_loaded = -1, s_from = 0, s_none = false;
        return;
    }
    const ULONGLONG now = GetTickCount64();
    if (!s_from)
        s_from = now;
    int ways = 0;
    {
        std::lock_guard lock(g_mutex);
        for (const solid::Ways::One& o : g_ways.of)
            ways += o.place && !(solid::Straight(o.way) && solid::NoAcross(o.across));
    }
    if (!ways && !s_none && now - s_from > 1500) {
        s_none = true;
        Log("Corner: the test writes NOTHING: %s", place ? "the gun in hand's own place isn't among those its bullets' start is written to (or the way asked for is straight ahead)" : "no gun's own data found");
    }
    int loaded = -1;
    if (!firing || !camera::SafeRead(firing + 0xF4, &loaded, sizeof(loaded)))
        loaded = -1;
    if (firing == s_firing && loaded >= 0 && loaded < s_loaded) {
        float shot[11] = {};
        if (place && camera::SafeRead(place, shot, sizeof(shot)))
            Log("Corner: a round fired in the test (%d left): its gun's data at %p has the way (%.3f %.3f %.3f), the start (%.3f %.3f %.3f), the speed (%.1f %.1f %.1f); ways written at %d place%s",
                loaded, reinterpret_cast<void*>(place), static_cast<double>(shot[4]), static_cast<double>(shot[5]), static_cast<double>(shot[6]), static_cast<double>(shot[0]),
                static_cast<double>(shot[1]), static_cast<double>(shot[2]), static_cast<double>(shot[8]), static_cast<double>(shot[9]), static_cast<double>(shot[10]), ways, ways == 1 ? "" : "s");
        else
            Log("Corner: a round fired in the test (%d left): its gun's data couldn't be read; ways written at %d places", loaded, ways);
    }
    s_firing = firing;
    s_loaded = loaded;
}

}  // namespace

namespace solidrun {

void ReadWords(const char* text) {
    solidwords::Words w = solidwords::Read(text);
    w.on.whole = guntopsrun::Read(text);  // ("solidtops 0/1", on with no line: guntops.h)
    solidwords::Words was;
    bool said = false;
    {
        std::lock_guard lock(g_mutex);
        was = g_words;
        g_words = w;
        said = g_wordsSaid;
        g_wordsSaid = said || w.on.Any();
    }
    g_shotOn.store(w.on.gun || w.on.corners, std::memory_order_relaxed);
    g_wayOn.store(w.test || (w.on.corners && solid::kCornerWay), std::memory_order_relaxed);
    g_testOn.store(w.test, std::memory_order_relaxed);
    if (!w.on.corners)
        g_blind.store(false, std::memory_order_relaxed);
    g_any.store(w.on.Any(), std::memory_order_relaxed);
    const bool changed = w.on.gun != was.on.gun || w.on.hands != was.on.hands || w.on.corners != was.on.corners || w.on.log != was.on.log ||
                         (w.on.Any() && (w.on.soldiers != was.on.soldiers || w.on.floor != was.on.floor || w.on.walk != was.on.walk)) || (w.on.Any() && (w.on.gunMost != was.on.gunMost || w.on.restMost != was.on.restMost || w.on.handMost != was.on.handMost));
    if (w.on.whole != was.on.whole)
        Log("Solid: the gun on tops of every kind: %s (weapon.txt solidtops)", w.on.whole ? "by all of it, whatever hangs lowest, slits and edges glided over" : "by four places of it alone, as before");
    if (changed || (!said && w.on.Any()))
        Log("Solid world: the gun %s%s (%.0f cm at the most, %.0f onto a floor, a desk, cover), the hands %s (%.0f cm), round corners %s, soldiers %s, the floor he's on %s%s", w.on.gun ? "on" : "off", !w.on.gun ? "" : w.on.walk ? ", walking too" : ", standing only",
            static_cast<double>(w.on.gunMost * 100.0f), static_cast<double>(w.on.restMost * 100.0f), w.on.hands ? "on" : palmflatrun::On() ? "on by palmflat" : "off",
            static_cast<double>(w.on.handMost * 100.0f), w.on.corners ? "on" : "off",
            w.on.soldiers == 0 ? "not solid" : w.on.soldiers == 1 ? "solid" : "and bodies solid",
            w.on.floor ? "carries them however deep" : "as any other top",
            !w.on.log ? "" : w.on.gun || w.on.hands || w.on.corners ? "; its log on" : "; its log on: its rays asked and tallied, nothing moved");
    if (w.test != was.test || w.yaw != was.yaw || w.pitch != was.pitch || w.everyPlace != was.everyPlace || w.turnWay != was.turnWay || w.turnSpeed != was.turnSpeed) {
        if (w.test)
            Log("Corner: a test asked for: the shot's way %.1f degrees right and %.1f up of the aim, %s%s (weapon.txt cornertest); a round counts only where its own line below has %s",
                static_cast<double>(w.yaw), static_cast<double>(w.pitch), w.everyPlace ? "at every place known" : "at the gun in hand's own place",
                !w.turnSpeed ? "" : w.turnWay ? ", by its way and its speed" : ", by its speed alone", !w.turnSpeed ? "that way" : w.turnWay ? "that way and that speed" : "that speed");
        else
            Log("Corner: the test off");
    }
}

bool Taken(const char* line) {
    return solidwords::Taken(line) || guntopsrun::Taken(line);
}

bool Any() {
    if (!togetherpolicy::On(togetherpolicy::Feature::kSolidWorld))
        return false;
    return g_any.load(std::memory_order_relaxed) || palmflatrun::On();  // (weapon.txt "palmflat 1" brings the free hands' stops with it)
}

bool Gun(const GunIn& in, float move[3]) {
    move[0] = move[1] = move[2] = 0.0f;
    g_stepped = false;
    if (!in.headPose || !in.fromHead)
        return false;
    {
        std::lock_guard lock(g_mutex);
        g_on = g_words.on;
    }
    g_on.hands = g_on.hands || palmflatrun::On();
    const ULONGLONG now = GetTickCount64();
    solid::FrameIn& f = g_in;
    f = solid::FrameIn{};
    f.dt = in.seconds;
    f.now = now;
    f.gap = g_serial == 0 || in.serial - g_serial != 1;
    g_beside = solidhold::Near(false, nullptr, nullptr, nullptr, in.away, in.on, in.idle, false);
    g_serial = in.serial;
    std::memcpy(f.headPose, in.headPose, sizeof(f.headPose));
    std::memcpy(f.fromHead, in.fromHead, sizeof(f.fromHead));
    static float s_seenFrom[12], s_seenOrigin[3];
    if (skin::LatestSeenFrom(s_seenFrom, s_seenOrigin))
        f.seenFrom = s_seenFrom, f.seenOrigin = s_seenOrigin;
    if (in.scene || input::InCutscene() || input::QteFightLive() || input::QteAnyLive())
        f.shut = solid::Why::kScene;
    else if (mountseat::InVehicle() || input::OnFoot() != 1)
        f.shut = solid::Why::kSeat;
    // The gun: only as the profile knows it (its hull, its grip), in a hand.
    if (in.inHand && in.profile && in.profile->pose != gunprofile::Pose::kNone && in.id && in.profile->id == in.id && in.pose && in.eyes && in.grip) {
        if (g_shape.id != in.id || g_shape.body != in.profile->body)
            ReadGun(*in.profile), ReadLow(*in.profile, true);
        f.gun = g_shape.haveTip;
        f.gunId = in.id;
        std::memcpy(f.gunPose, in.pose, sizeof(f.gunPose));
        std::memcpy(f.tip, g_shape.tip, sizeof(f.tip));
        f.grip[0] = g_shape.tip[0], f.grip[1] = g_shape.tip[1], f.grip[2] = in.grip[2];  // (on the bore's line, so the ray lies in the barrel)
        std::memcpy(f.shotAt, g_shape.tip, sizeof(f.shotAt));
        if (skin::SightNow s; skin::Sight(s) && s.id == in.id) {
            std::memcpy(f.shotAt, s.line, sizeof(f.shotAt));
            f.aligned = solid::Aligned(in.eyes, s.line, std::tan(s.up * solid::kPi / 180.0f), s.rearZ);
            f.roomToEyes = solid::RoomToEyes(in.eyes, s.line, std::tan(s.up * solid::kPi / 180.0f), s.rearZ, std::fmax(g_on.gunHeld, g_on.gunMost));
        } else {
            // (Its sights not known, a launcher's: never pushed back along an eye that's near its line.)
            const float line[3] = {g_shape.tip[0], g_shape.tip[1] + 0.06f, g_shape.tip[2]};
            f.roomToEyes = solid::RoomToEyes(in.eyes, line, 0.0f, std::fmax(in.eyes[0][2], in.eyes[1][2]) + 0.001f, std::fmax(g_on.gunHeld, g_on.gunMost));
        }
        if ((g_on.restMost > 0.0f || g_on.floor) && (g_on.gun || g_on.log) && g_shape.haveTip) {
            if (!in.shown)
                ReadUnder();
            f.probes = g_shape.probes;
            std::copy(g_shape.probe, g_shape.probe + g_shape.probes, f.probe);
            if (g_on.whole && g_on.walk)
                ReadLow(*in.profile, false), guntopsrun::Into(g_low, f);
        }
        // (A hand at work by it, at its magazine, its handle, its ports: the gun is where the hands hold it. One with nothing to do goes with it.)
        g_beside = solidhold::Near(true, in.pose, in.profile->boxMin, in.profile->boxMax, in.away, in.on, in.idle, in.busy);
        f.beside = g_beside.most;
        if (g_beside.shut)
            f.gunShut = solid::Why::kReload;
        f.haveShoulder = in.haveShoulder;
        std::memcpy(f.shoulder, in.shoulder, sizeof(f.shoulder));
    }
    f.haveShotEye = skin::GameShotEye(f.shotEye);
    f.prone = input::BodyPose() == 2;
    f.flyingTo = in.flyingTo;
    f.together = in.together;
    f.self = input::PlayerPhysics();  // (0 not known: no soldier's solid then, he may be the player's own)
    static ground::FanAnswer s_answer;
    const bool back = ground::FanBack(s_answer);
    solidmenrun::Look(f, f.haveShotEye ? f.shotEye : nullptr);  // (weapon.txt "solidmen": other men at their drawn bodies, solidmen.h)
    for (int i = 0; back && i < s_answer.n; ++i)
        if (ground::SweepHit& h = s_answer.hit[i]; !s_answer.lost[i] && h.hit && h.what == ground::kCharacter && h.entity && h.entity != f.self)
            h.speed = SoldierSpeed(h.entity, s_answer.at);
    if (back)
        solidmenrun::Answered(s_answer, f.self);
    if (back && palmflatrun::On())
        palmflatrun::Answered(s_answer);
    proneaimrun::Gun(g_world, f, in, back ? &s_answer : nullptr, g_on.gun && g_on.floor);  // (lying, at the sights: turned about the eye out of the ground, weapon.txt "proneaim")
    bool moved = solid::StepGun(g_world, g_on, f, back ? &s_answer : nullptr, move);
    moved = solidmenrun::Gun(g_world, f, in, g_on.gun && g_on.soldiers, moved, move);
    if (back && f.dt > 1e-4f && now >= s_answer.at)
        g_world.tally.age += static_cast<float>(now - s_answer.at) / 1000.0f / f.dt;
    g_stepped = true;
    g_unsent = true;
    // What the draws read of it.
    bool blind = false;
    solid::Start how = solid::Start::kClear;
    if (g_world.shotHave && g_on.corners) {
        how = solid::ShotStart(g_world.shot).how;
        blind = how == solid::Start::kBlind || PastTheLimit();
    }
    const bool blindNow = solid::Settle(g_blindFire, blind, f.dt) && g_on.corners;
    g_blind.store(blindNow, std::memory_order_relaxed);
    {
        std::lock_guard lock(g_mutex);
        g_shot.have = g_world.shotHave && (g_on.gun || g_on.corners);
        g_shot.in = g_world.shot;
        std::memcpy(g_shot.origin, g_world.room.origin, sizeof(g_shot.origin));
        g_shot.at = now;
    }
    // Its lines.
    static bool s_held = false, s_rested = false, s_blindWas = false;
    static const char* s_saidAs = nullptr;
    static Said s_stop, s_let, s_restStop, s_blindSaid;
    SayContact(g_on.gun ? "the gun" : "the gun (not moved: solidgun is off)", g_world.gun, s_held, s_saidAs, g_world.rays[g_world.gunBy], g_world.gunDepth, s_stop, s_let);
    const bool rests = g_world.rest.pushed > 0.0f;
    if (rests && !s_rested && g_on.gun && g_world.rest.ease >= 1.0f && s_restStop.Now())
        Log("Solid: the gun rests on something under it (%s, material %d; its part %d), %.1f cm up", KindText(g_world.rays[g_world.restBy]), g_world.rays[g_world.restBy].material,
            g_world.restBy - solid::kUnder, static_cast<double>(g_world.rest.pushed * 100.0f)), s_rested = true;
    if (!rests)
        s_rested = false;
    // (On a top, the hand down through it: gunstay.h.)
    static bool s_stays = false;
    static float s_deepest = 0.0f;
    static ULONGLONG s_from = 0;
    static Said s_staySaid, s_stayOff;
    const solid::Stay& stay = g_world.slide.stay;
    s_deepest = stay.have ? std::max(s_deepest, stay.up) : s_deepest;
    if (stay.have && stay.up > 0.08f && !s_stays && g_on.gun && s_staySaid.Now()) {
        const solid::Ray& r = g_world.rays[solid::kUnder + std::max(stay.by, 0)];
        Log("Solid: the gun stays on the top it came down on (%s, material %d; its part %d), the hand %.0f cm under where that has it", KindText(r), r.material, stay.by, static_cast<double>(stay.up * 100.0f));
        s_stays = true, s_from = now;
    }
    if (!stay.have && s_stays && s_stayOff.Now()) {
        Log("Solid: the gun is off that top: %s; the hand was %.0f cm under it at the most, %.1f s", stay.why[0] ? stay.why : "another gun, or none", static_cast<double>(s_deepest * 100.0f), static_cast<double>(now - s_from) * 0.001);
        s_stays = false;
    }
    if (!stay.have && !s_stays)
        s_deepest = 0.0f;
    if (blindNow && !s_blindWas && s_blindSaid.Now())
        Log("Corner: the gun fired round a corner: a hip shot's scatter (%s)",
            how == solid::Start::kBlind ? "the hand past what the head can't see round" : "the gun past the aim's limit");
    s_blindWas = blindNow;
    SayTally();
    return moved;
}

bool Hands(const HandIn in[2], bool moved[2], float move[2][3], float lift[3][3]) {
    for (int side = 0; side < 2; ++side) {
        moved[side] = false;
        move[side][0] = move[side][1] = move[side][2] = 0.0f;
    }
    for (int k = 0; k < 3; ++k)
        lift[k][0] = lift[k][1] = lift[k][2] = 0.0f;
    if (!g_stepped)
        return false;
    g_stepped = false;
    bool lifted = false;
    if (g_on.gun || g_on.hands || g_on.log) {
        int count = 0;
        const collide::Sphere* spheres = collide::Spheres(count);
        solid::HandIn both[2];
        for (int side = 0; side < 2; ++side) {
            const HandIn& h = in[side];
            solid::HandIn& q = both[side];
            const HandIn& o = in[1 - side];
            const solidhold::Glove own{h.free, h.holds, h.knife, h.onGun, h.drawn && h.glove && h.bones && spheres && count > 0 && count <= solid::kSpheresMost, h.onto};
            solidhold::Give(own, {o.free, o.holds, o.knife, o.onGun, o.drawn, o.onto}, g_in.gun, g_in.flyingTo, g_beside, side, o.drawn ? solid::Apart(h.palm, o.palm) : FLT_MAX, q);
            q.haveShoulder = h.haveShoulder;
            std::memcpy(q.shoulder, h.shoulder, sizeof(q.shoulder));
            std::memcpy(q.palm, h.palm, sizeof(q.palm));
            std::memcpy(q.wrist, h.wrist, sizeof(q.wrist));
            std::memcpy(q.velocity, h.velocity, sizeof(q.velocity));
            q.spheres = q.drawn ? count : 0;
            for (int i = 0; i < q.spheres; ++i) {
                float at[3];
                solid::Place(h.bones[spheres[i].bone], spheres[i].centre, at);
                solid::Place(h.glove, at, q.centre[i]);
                q.radius[i] = spheres[i].radius;
            }
        }
        proneaimrun::Gloves(both);
        solid::StepFloor(g_world, g_on, g_in, both);
        // (Straight up is the room's up too: the head's own turn alone, whatever the way into the world.)
        for (int k = 0; k < 3; ++k) {
            const float up[3] = {0.0f, k == 0 && !g_on.gun ? 0.0f : !g_on.gun && !g_on.hands ? 0.0f : g_world.lift[k], 0.0f};
            if (up[1] > 0.0f && solid::Fine(up, 3) && solid::Fine(g_in.headPose, 12))
                solid::TurnBack(g_in.headPose, up, lift[k]), lifted = true;
            g_lift[k].store(up[1], std::memory_order_relaxed);
        }
        solid::StepCarried(g_world, g_in, both);
        for (int k = 0; k < 3; ++k)  // (a reload at a wall: the gun, the hands at it and what's in them out of it together)
            if (float by[3]; solid::CarriedBy(g_world, k, by)) {
                for (int i = 0; i < 3; ++i)
                    lift[k][i] += by[i];
                lifted = true;
            }
        SayFloor();
        static bool s_held[2] = {};
        static const char* s_saidAs[2] = {};
        static Said s_stop[2], s_let[2];
        for (int side = 0; side < 2 && (g_on.hands || g_on.log); ++side) {
            moved[side] = solid::StepHand(g_world, g_on, g_in, side, both[side], move[side]);
            if (loosepushrun::Holds(side)) {  // (it carries a thing the game moves and is drawn on that, palmflatrun.cpp: not put off it again: weapon.txt "loosegrab 1")
                moved[side] = s_held[side] = false, s_saidAs[side] = nullptr;
                move[side][0] = move[side][1] = move[side][2] = 0.0f;
                continue;
            }
            if (moved[side] && !in[side].free) {  // (it holds something: the glove and that go together, in the draws alone, as onto a floor)
                for (int i = 0; i < 3; ++i)
                    lift[1 + side][i] += move[side][i], move[side][i] = 0.0f;
                moved[side] = false, lifted = true;
            }
            static constexpr const char* kWhat[2][2] = {{"the left hand", "the left hand (not moved: solidhands is off)"},
                                                        {"the right hand", "the right hand (not moved: solidhands is off)"}};
            if (in[side].free && palmflatrun::Slides() && !solid::AtSoldiers(g_world.handBy[side])) {
                // (At the world a free hand has one hold, palmslide.h's, and its own lines. At a soldier, that knows nothing of those, this one, and it goes on from there.)
                moved[side] = s_held[side] = false, s_saidAs[side] = nullptr;
                move[side][0] = move[side][1] = move[side][2] = 0.0f;
                continue;
            }
            SayContact(kWhat[side][g_on.hands ? 0 : 1], g_world.hands[side], s_held[side], s_saidAs[side], g_world.rays[g_world.handBy[side]], 0.0f, s_stop[side],
                       s_let[side]);
        }
        for (int side = 0; side < 2; ++side)
            moved[side] = solid::GoWithGun(g_world, both[side], move[side]) || moved[side];  // (beside the gun, or easing onto or off it: with it)
    }
    if (palmflatrun::On())
        palmflatrun::Hands(g_world, g_in, g_on.handMost, in, moved, move);
    for (int side = 0; side < 2; ++side)
        g_world.byFaces[side] = palmflatrun::On() && palmflatrun::ByFaces(side);
    if (g_on.hands && g_on.soldiers)
        lifted = solidmenrun::Hands(g_world, g_in, in, moved, move, lift) || lifted;
    Send();
    gunknock::Step(g_world, g_in, in, g_beside);  // (the held gun knocks on what it hits: gunknock.h)
    return lifted;
}

float Lift(int which) {
    return which >= 0 && which < 3 && Any() ? g_lift[which].load(std::memory_order_relaxed) : 0.0f;
}

void ShotFrom(const float* seen, const float* point, const float* eye, float* d) {
    if (!g_shotOn.load(std::memory_order_relaxed) || !seen || !point || !eye || !d)
        return;
    std::lock_guard lock(g_mutex);
    if (!g_shot.have || GetTickCount64() - g_shot.at > 100 || !solid::Fine(d, 3) || !solid::Fine(eye, 3) || !solid::Fine(seen, 12))
        return;
    // This draw's own eye, muzzle and barrel; the hand, the head and the walls as the hands' step had them (a frame at most between).
    solid::ShotIn q = g_shot.in;
    for (int i = 0; i < 3; ++i) {
        q.eye[i] = eye[i] - static_cast<float>(g_shot.origin[i]);
        q.muzzle[i] = q.eye[i] + d[i];
    }
    if (solid::Apart(q.muzzle, g_shot.in.muzzle) > 0.35f)
        return;  // (another gun's draw, or he's been put somewhere else)
    const float ahead[3] = {0.0f, 0.0f, 1.0f};
    solid::Turn(seen, ahead, q.forward);
    const float unit = solid::Length(q.forward);
    if (!(unit > 0.5f && unit < 2.0f))
        return;
    for (float& f : q.forward)
        f /= unit;
    const solid::ShotOut o = solid::ShotStart(q);
    if (o.how != g_startWas && o.shortBy > 0.05f)
        g_startNew = true;
    g_startWas = o.how;
    g_startShort = o.shortBy;
    if (o.how != solid::Start::kShort && o.how != solid::Start::kBefore && o.how != solid::Start::kCamera)
        return;  // (at the muzzle: as it was, to the bit)
    for (int i = 0; i < 3; ++i)
        d[i] = o.how == solid::Start::kCamera ? 0.0f : o.start[i] - q.eye[i];
}

bool Blind() {
    return g_blind.load(std::memory_order_relaxed);
}

void Straighten(uintptr_t place, float* there) {
    if (!g_waysWritten.load(std::memory_order_relaxed) || !there)
        return;
    std::lock_guard lock(g_mutex);
    solid::Straighten(g_ways, place, there);
}

void WriteWay(uintptr_t place, const float* there, const float* seen, float up, float right) {
    if (!g_wayOn.load(std::memory_order_relaxed) || !place || !there || !seen)
        return;
    solidwords::Words w;
    {
        std::lock_guard lock(g_mutex);
        w = g_words;
    }
    if (!(w.test && w.everyPlace) && place != g_ownPlace.load(std::memory_order_relaxed))
        return;
    float way[3] = {0.0f, 0.0f, 1.0f}, across[2] = {};
    if (w.test) {
        const float yaw = w.yaw * solid::kPi / 180.0f, pitch = w.pitch * solid::kPi / 180.0f;
        if (w.yaw != 0.0f || w.pitch != 0.0f)  // (left, up, forward: at4shot.h)
            way[0] = -std::sin(yaw) * std::cos(pitch), way[1] = std::sin(pitch), way[2] = std::cos(yaw) * std::cos(pitch);
        if (w.turnSpeed)
            solid::AcrossOf(way, there[10], across);
        if (!w.turnWay)
            way[0] = way[1] = 0.0f, way[2] = 1.0f;
    } else if (PastTheLimit()) {
        float onFrame[3], line[3], yaw = 0.0f, pitch = 0.0f, eyeUp[3];
        at4shot::SightsLineOnFrame(up, right, onFrame);
        solid::Turn(seen, onFrame, line);
        if (!camera::GameWeaponFrame(yaw, pitch, eyeUp) || !solid::WayOf(line, yaw, pitch, eyeUp, way))
            way[0] = way[1] = 0.0f, way[2] = 1.0f;
    }
    // (there, straightened: the place holds the last way written, or the game's own.)
    bool write = false, writeAcross = false;
    {
        std::lock_guard lock(g_mutex);
        const solid::Ways::One* o = solid::WayAt(g_ways, place);
        const bool acrossWas = o && !solid::NoAcross(o->across);
        const bool wanted = !solid::Straight(way) || (o && !solid::Straight(o->way));  // (straight already: nothing to write)
        writeAcross = !solid::NoAcross(across) || acrossWas;
        write = (wanted || writeAcross) && there[4] == 0.0f && there[5] == 0.0f && there[6] == 1.0f && (!writeAcross || (there[8] == 0.0f && there[9] == 0.0f)) &&
                solid::NoteWay(g_ways, place, way, g_frame, across);
    }
    if (!write)
        return;
    g_waysWritten.store(true, std::memory_order_relaxed);
    if (!WriteFloats(place + 16, way, sizeof(way)) || (writeAcross && !WriteFloats(place + 32, across, sizeof(across)))) {
        std::lock_guard lock(g_mutex);
        if (solid::Ways::One* o = solid::WayAt(g_ways, place))
            *o = solid::Ways::One{};
        return;
    }
    static uintptr_t s_place = 0;
    static Said s_said;
    if (place != s_place && s_said.Now()) {
        s_place = place;
        if (writeAcross)
            Log("Corner: the shot's speed at %p written (%.1f %.1f %.1f) (left, up, forward of the aim), its way (%.3f %.3f %.3f)", reinterpret_cast<void*>(place), static_cast<double>(across[0]),
                static_cast<double>(across[1]), static_cast<double>(there[10]), static_cast<double>(way[0]), static_cast<double>(way[1]), static_cast<double>(way[2]));
        else
            Log("Corner: the shot's way at %p written (%.3f %.3f %.3f) (left, up, forward of the aim)", reinterpret_cast<void*>(place), static_cast<double>(way[0]),
                static_cast<double>(way[1]), static_cast<double>(way[2]));
    }
}

void Tick() {
    if (g_unsent) {  // (hands::Update left before the hands' own: the gun's rays all the same)
        g_stepped = false;
        if (Any())
            Send();
        g_unsent = false;
    }
    if (g_shotOn.load(std::memory_order_relaxed)) {
        solid::Start how = solid::Start::kClear;
        float by = 0.0f;
        bool say = false;
        {
            std::lock_guard lock(g_mutex);
            say = g_startNew, how = g_startWas, by = g_startShort;
            g_startNew = false;
        }
        static Said s_said;
        if (say && by > 0.05f && s_said.Now())
            Log("Corner: the shot starts %.0f cm short of the muzzle: a wall between (%s)", static_cast<double>(by * 100.0f), solid::StartText(how));
    }
    const bool wayOn = g_wayOn.load(std::memory_order_relaxed);
    if (!wayOn)
        SayTest(0, 0);  // (a test over: its numbers forgotten)
    if (!wayOn && !g_waysWritten.load(std::memory_order_relaxed))
        return;
    if (wayOn) {
        const uintptr_t firing = ammo::FiringOf(ammo::HandSlot());
        const uintptr_t data = PointerAt(firing ? firing + at4shot::kStateData : 0);
        const uintptr_t fire = PointerAt(data ? data + at4shot::kPrimaryFire : 0);
        g_ownPlace.store(fire ? fire + bulletspeed::kShotAt : 0, std::memory_order_relaxed);
        SayTest(firing, fire ? fire + bulletspeed::kShotAt : 0);
    }
    // The ways nobody has written for two frames, given back: only over exactly what the mod left there.
    solid::Ways::One old[solid::Ways::kMost];
    int count = 0;
    bool left = false;
    {
        std::lock_guard lock(g_mutex);
        ++g_frame;
        for (solid::Ways::One& o : g_ways.of) {
            if (!o.place)
                continue;
            if (g_frame - o.frame > 2) {
                old[count++] = o;
                o = solid::Ways::One{};
            } else {
                left = true;
            }
        }
    }
    int given = 0;
    for (int i = 0; i < count; ++i) {
        static constexpr float kStraight[3] = {0.0f, 0.0f, 1.0f};
        static constexpr float kNone[2] = {0.0f, 0.0f};
        float now[3];
        bool back = false;
        if (!solid::Straight(old[i].way) && camera::SafeRead(old[i].place + 16, now, sizeof(now)) && std::memcmp(now, old[i].way, sizeof(now)) == 0)
            back = WriteFloats(old[i].place + 16, kStraight, sizeof(kStraight));
        if (!solid::NoAcross(old[i].across) && camera::SafeRead(old[i].place + 32, now, sizeof(old[i].across)) && std::memcmp(now, old[i].across, sizeof(old[i].across)) == 0)
            back = WriteFloats(old[i].place + 32, kNone, sizeof(kNone)) || back;
        given += back;
    }
    static Said s_said;
    if (given && s_said.Now())
        Log("Corner: the shot's way given back to the game at %d place%s", given, given == 1 ? "" : "s");
    g_waysWritten.store(left, std::memory_order_relaxed);
}

}  // namespace solidrun
