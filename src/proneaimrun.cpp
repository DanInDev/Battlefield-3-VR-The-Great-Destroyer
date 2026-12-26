#include "proneaimrun.h"

#include <windows.h>

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstring>

#include "camera.h"
#include "gunshape.h"
#include "log.h"
#include "gunbody.h"
#include "proneaim.h"
#include "skin.h"

namespace proneaimrun {
namespace {

std::atomic<bool> g_on{proneaim::kOnByDefault}, g_views{true};

// The view's (hands::Update writes the first two, the view build the third).
std::atomic<float> g_viewUp{0.0f}, g_viewShown{0.0f};
std::atomic<ULONGLONG> g_viewAt{0};
std::atomic<bool> g_viewCut{false};  // a scene's camera took it off at once (the view build): begun again from none (hands::Update takes this back)
constexpr ULONGLONG kViewStale = 250;  // ms without a frame of the hands: down again by itself

// ---- hands::Update's thread alone ----
proneaim::State g_state;
proneaim::In g_in;
proneaim::Out g_out;
proneaim::Prop g_prop;
double g_eye[3] = {};      // the head's middle in the world, for the ray up
float g_seenUp = 0.0f;    // how far up that was
bool g_ran = false;       // Gun has run this frame
bool g_asks = false;      // its rays are wanted
float g_drawn[12] = {};   // the gun as drawn (the head's space), once Put has it
bool g_haveDrawn = false;

// The gun's own places: its hull's points, then its underside every few centimetres of its length, read from its shape one a frame (gunshape.h).
constexpr int kStations = 32, kHullMost = 64;
constexpr float kStationEvery = 0.045f;
struct Places {
    uint32_t id = 0;
    const loose::Spec* body = nullptr;
    int hull = 0, next = 0, known = 0;
    float from = 0.0f, low = 0.0f, high = 0.0f, across = 0.0f, tries = 0.0f;
    ULONGLONG triedAt = 0;
};
Places g_places;
constexpr int kGloveFrom = kHullMost + kStations;
constexpr float kGloveUnder = 0.06f;
static_assert(kGloveFrom + 2 * solid::kSpheresMost <= proneaim::kPointsMost);

void ReadPlaces(uint32_t id, const loose::Spec& body) {
    g_places = Places{};
    g_places.id = id, g_places.body = &body;
    for (float& r : g_in.round)
        r = -1.0f;
    float least[3] = {FLT_MAX, FLT_MAX, FLT_MAX}, most[3] = {-FLT_MAX, -FLT_MAX, -FLT_MAX};
    for (int i = 0; i < body.hullPoints && g_places.hull < kHullMost; ++i) {
        const float* at = body.hull[i];
        if (!solid::Fine(at, 3))
            continue;
        std::memcpy(g_in.at[g_places.hull], at, sizeof(g_in.at[0]));
        g_in.round[g_places.hull++] = proneaim::kClear;
        for (int k = 0; k < 3; ++k)
            least[k] = std::fmin(least[k], at[k]), most[k] = std::fmax(most[k], at[k]);
    }
    g_places.from = least[2] + 0.5f * kStationEvery, g_places.low = least[1] - 0.02f, g_places.high = most[1], g_places.across = 0.5f * (least[0] + most[0]);
}
// (Up from under it to where it begins there; none where it isn't. Its shape not read yet: again half a second on.)
void ReadStation() {
    Places& p = g_places;
    if (p.next >= kStations || !p.hull)
        return;
    const ULONGLONG now = GetTickCount64();
    if (p.triedAt && now - p.triedAt < 500)
        return;
    const float z = p.from + static_cast<float>(p.next) * kStationEvery;
    bool any = false;
    for (float y = p.low; y < p.high; y += 0.006f) {
        const float at[3] = {0.0f, y, z};
        float d = 1.0f;
        if (!gunshape::Distance(at, d))
            continue;
        any = true;
        if (d < 0.004f) {
            const int k = kHullMost + p.next;
            std::memcpy(g_in.at[k], at, sizeof(at));
            g_in.round[k] = proneaim::kClear;
            ++p.known;
            break;
        }
    }
    p.triedAt = !any && !p.known && p.tries < 20.0f ? (p.tries += 1.0f, now) : 0;
    if (!p.triedAt)
        ++p.next;
}

// The lines.
struct Told {
    bool on = false;
    ULONGLONG since = 0, last = 0, saidAt = 0, unknownAt = 0;
    float most = 0.0f, lifted = 0.0f, up = 0.0f;
    double micros = 0.0;
    float dearest = 0.0f;
    int frames = 0;
};
Told g_told;
constexpr float kDegrees = 57.29578f;

// The view's own step, every frame there is.
void StepView(float share, float dt, ULONGLONG now) {
    const float shown = g_viewShown.load(std::memory_order_relaxed);
    const bool cut = g_viewCut.load(std::memory_order_acquire);
    if (cut || now - g_viewAt.load(std::memory_order_relaxed) > kViewStale)  // (gone down by itself meanwhile, or taken off: on from there)
        g_prop.now = g_prop.goal = cut ? 0.0f : shown, g_prop.speed = 0.0f;
    const float up = proneaim::StepProp(g_prop, share > 0.0f ? g_out.need : -FLT_MAX, shown, g_views.load(std::memory_order_relaxed) ? share : 0.0f, dt, now);
    g_viewUp.store(up, std::memory_order_relaxed);
    g_viewAt.store(now, std::memory_order_relaxed);
    if (cut)
        g_viewCut.store(false, std::memory_order_release);
}

void Say(float micros, const char* why, ULONGLONG now) {
    Told& t = g_told;
    const bool turns = g_out.share >= 1.0f && (g_out.angle > 0.0087f || g_out.lift > 0.004f || g_prop.now > 0.01f);
    if (turns)
        t.last = now;
    if (t.on) {
        t.most = std::fmax(t.most, g_out.angle), t.lifted = std::fmax(t.lifted, g_out.lift);
        t.up = std::fmax(t.up, g_prop.now);
        t.micros += micros, t.dearest = std::fmax(t.dearest, micros), ++t.frames;
    }
    if (turns && !t.on && now - t.saidAt > 1000) {
        float eye[3] = {};
        solid::Place(g_in.toWorld, g_out.about, eye);
        const double at[2] = {g_in.origin[0] + static_cast<double>(eye[0]), g_in.origin[2] + static_cast<double>(eye[2])};
        const float over = static_cast<float>(g_in.origin[1] + static_cast<double>(eye[1]) - static_cast<double>(proneaim::Plane(g_state.ground, at[0], at[1])));
        const float none[3] = {};
        const float* place = g_out.touch >= 0 && g_out.touch < g_in.n ? g_in.at[g_out.touch] : none;
        Log("Prone aim: the ground turns the gun up %.1f degrees about the eye at its sights (that eye %.0f cm over it; %s at (%.3f %.3f %.3f) of the gun is what touches, %.1f cm under it as the hands have it), lifted %.1f cm besides, the view %.1f cm up so far; %s%s (weapon.txt proneaim 0: "
            "lifted away from the eye, as before)",
            static_cast<double>(g_out.angle * kDegrees), static_cast<double>(over * 100.0f), g_out.touch >= kGloveFrom ? "a glove" : "its place", static_cast<double>(place[0]), static_cast<double>(place[1]), static_cast<double>(place[2]),
            static_cast<double>(g_out.asked * 100.0f), static_cast<double>(g_out.lift * 100.0f), static_cast<double>(g_prop.now * 100.0f), g_in.both ? "both hands on it" : "one hand on it", g_in.magnified ? ", a magnified sight" : "");
        t = Told{};
        t.on = true, t.since = t.last = t.saidAt = now;
    }
    if (t.on && !turns && (g_out.share <= 0.0f || now - t.last > 700)) {
        Log("Prone aim: over after %.1f s: %s; turned %.1f degrees at the most, lifted %.1f cm, the view up %.1f cm; %.0f us a frame (%.0f the dearest)", static_cast<double>(t.last - t.since) * 0.001, why, static_cast<double>(t.most * kDegrees), static_cast<double>(t.lifted * 100.0f), static_cast<double>(t.up * 100.0f),
            t.micros / std::max(t.frames, 1), static_cast<double>(t.dearest));
        t.on = false;
    }
}

}  // namespace

void ReadWords(char* text) {
    const int word = proneaim::WordIn(text);
    const bool on = word != 0, view = word != 2;
    if (g_views.exchange(view, std::memory_order_relaxed) != view && on)
        Log("Prone aim: the view %s", view ? "goes up with the gun as a man props himself up on his elbows, 10 cm at the most" : "stays where it is (weapon.txt proneaim 2)");
    if (g_on.exchange(on, std::memory_order_relaxed) != on)
        Log("Prone aim: %s", on ? "on (weapon.txt proneaim 1, or no line): lying with an eye at the sights, the ground turns the gun about the eye"
                                : "off (weapon.txt proneaim 0): the ground lifts the gun, as before");
}

void Gun(const solid::World& w, solid::FrameIn& f, const solidrun::GunIn& in, const ground::FanAnswer* back, bool on) {
    g_ran = g_asks = g_haveDrawn = false;
    const bool wanted = on && g_on.load(std::memory_order_relaxed) && f.prone && f.gun && f.shut == solid::Why::kHolds && in.profile && in.profile->body;
    if (!wanted && g_state.share <= 0.0f && !g_told.on && (g_state.eyeSinks >= 1.0f || !(f.aligned > 0.0f) || !f.gun || f.shut != solid::Why::kHolds)) {  // (getting up at the sights: till solid.h's own give there is back)
        g_state.drawnN = 0;
        g_state.mapAt = 0, g_state.eyeSinks = 1.0f;
        g_out = proneaim::Out{};
        StepView(0.0f, f.dt, f.now);
        return;
    }
    if (!g_on.load(std::memory_order_relaxed) || !on || !f.gun || f.shut != solid::Why::kHolds || !in.profile || !in.profile->body) {  // (another gun, none, a scene: at once)
        g_state = proneaim::State{};
        g_out = proneaim::Out{};
        StepView(0.0f, f.dt, f.now);
        Say(0.0f, !f.gun ? "no gun in hand" : f.shut != solid::Why::kHolds ? "a scene, or a seat" : "switched off", f.now);
        return;
    }
    LARGE_INTEGER t0, t1, every;
    QueryPerformanceCounter(&t0);
    if (g_places.id != in.id || g_places.body != in.profile->body) {
        ReadPlaces(in.id, *in.profile->body);
        g_state.drawnN = g_state.wasN = g_state.wayN = 0;
    }
    if (!in.shown)
        ReadStation();
    const float* held = in.held ? in.held : in.pose;
    g_in.dt = f.dt, g_in.now = f.now, g_in.gap = f.gap;
    std::memcpy(g_in.pose, held, sizeof(g_in.pose));
    std::memcpy(g_in.eyes, in.eyes, sizeof(g_in.eyes));
    if (skin::SightNow s; skin::Sight(s) && s.id == in.id) {
        std::memcpy(g_in.line, s.line, sizeof(g_in.line));
        g_in.slope = std::tan(s.up * solid::kPi / 180.0f), g_in.rearZ = s.rearZ, g_in.magnified = s.power > 1.01f;
    } else {  // (its sights not known, a launcher's: as solidrun.cpp has it)
        g_in.line[0] = f.tip[0], g_in.line[1] = f.tip[1] + 0.06f, g_in.line[2] = f.tip[2];
        g_in.slope = 0.0f, g_in.rearZ = std::fmax(in.eyes[0][2], in.eyes[1][2]) + 0.001f, g_in.magnified = false;
    }
    g_in.both = in.on[0] && in.on[1];
    g_in.works = in.busy ? 0.0f : FLT_MAX;
    g_in.aligned = f.aligned;
    g_in.lies = f.prone, g_in.falls = proneaim::Falls(g_prop, f.dt);
    g_in.n = kGloveFrom + 2 * solid::kSpheresMost;
    for (int side = 0; side < 2; ++side)
        if (!in.on[side])
            for (int i = 0; i < solid::kSpheresMost; ++i)
                g_in.round[kGloveFrom + side * solid::kSpheresMost + i] = -1.0f;
    proneaim::Under(g_state, w.feet.have, w.feet.guessed, w.feet.at, w.feet.slope);
    for (int i = 0; back && i < back->n; ++i)
        proneaim::Answer(g_state, back->asked[i], back->hit[i], back->lost[i], back->at), proneaim::AnswerUp(g_prop, back->asked[i], back->hit[i], back->lost[i], back->at);
    g_in.live = proneaim::Map(g_state, w, f, g_in.toWorld, g_in.origin);
    g_out = proneaim::Step(g_state, g_in);
    g_ran = true;
    g_seenUp = g_viewShown.load(std::memory_order_relaxed);
    for (int i = 0; i < 3; ++i)
        g_eye[i] = g_in.origin[i] + static_cast<double>(g_in.toWorld[i * 4 + 3]);
    const double without[3] = {g_eye[0], g_eye[1] - static_cast<double>(g_seenUp), g_eye[2]};
    proneaim::Going(g_prop, without, g_in.live, f.dt);
    StepView(g_out.at, f.dt, f.now);
    g_asks = g_state.close && f.prone;
    f.propped = g_out.leaves, f.eyeSinks = g_out.eyeSinks;
    if (g_out.share > 0.0f && (g_out.angle > 0.0f || g_out.lift > 0.0f)) {
        float turned[12];
        solid::Then(g_out.turn, f.gunPose, turned);
        for (int i = 0; i < 3; ++i)
            turned[i * 4 + 3] += g_out.up[i];
        if (solid::Fine(turned, 12))
            std::memcpy(f.unturned, f.gunPose, sizeof(f.unturned)), f.turned = true, std::memcpy(f.gunPose, turned, sizeof(f.gunPose));
        else
            g_out = proneaim::Out{}, f.propped = 0.0f;
    }
    QueryPerformanceCounter(&t1), QueryPerformanceFrequency(&every);
    if (g_asks && f.prone && g_in.live && !g_state.ground.have && f.now - g_told.unknownAt > 10000) {
        g_told.unknownAt = f.now;
        Log("Prone aim: the ground under him isn't known yet: the gun as the hands have it, or lifted as before");
    }
    Say(static_cast<float>(static_cast<double>(t1.QuadPart - t0.QuadPart) * 1e6 / static_cast<double>(every.QuadPart)),
        !f.prone ? "he's up" : in.busy ? "a hand at work on it" : g_out.share <= 0.0f ? "the eye's off the sights" : "the gun's over the ground by itself", f.now);
}

bool Put(float drawn[12], bool moved, float move[3], float turn[4]) {
    turn[0] = turn[1] = turn[2] = 0.0f, turn[3] = 1.0f;
    if (!g_ran)
        return moved;
    g_ran = false;
    if (!moved)
        move[0] = move[1] = move[2] = 0.0f;
    const bool turns = g_out.share > 0.0f && (g_out.angle > 0.0f || g_out.lift > 0.0f);
    if (turns) {
        if (g_out.angle > 0.0f) {
            float after[12], by[4];
            proneaim::OwnTurn(drawn, g_out.axis, g_out.angle, by);
            solid::Then(g_out.turn, drawn, after);
            if (solid::Fine(after, 12)) {
                std::memcpy(drawn, after, sizeof(after));
                std::memcpy(turn, by, sizeof(by));
            }
        }
        for (int i = 0; i < 3; ++i)
            move[i] += g_out.up[i];
    }
    std::memcpy(g_drawn, drawn, sizeof(g_drawn));
    for (int i = 0; i < 3; ++i)
        g_drawn[i * 4 + 3] += move[i];
    g_haveDrawn = solid::Fine(g_drawn, 12);
    return moved || turns;
}

void Gloves(const solid::HandIn both[2]) {
    if (!g_haveDrawn)
        return;
    g_haveDrawn = false;
    for (int side = 0; side < 2; ++side) {
        const solid::HandIn& h = both[side];
        const bool on = h.on && h.drawn && h.spheres > 0 && h.spheres <= solid::kSpheresMost;
        float low = FLT_MAX;
        for (int i = 0; i < solid::kSpheresMost; ++i) {
            const int k = kGloveFrom + side * solid::kSpheresMost + i;
            float& round = g_in.round[k];
            round = -1.0f;
            if (!on || i >= h.spheres || !solid::Fine(h.centre[i], 3) || !std::isfinite(h.radius[i]))
                continue;
            const float d[3] = {h.centre[i][0] - g_drawn[3], h.centre[i][1] - g_drawn[7], h.centre[i][2] - g_drawn[11]};
            solid::TurnBack(g_drawn, d, g_in.at[k]);
            round = h.radius[i] + proneaim::kGloveClear;
            low = std::fmin(low, g_in.at[k][1] - round);
        }
        // (Its underside, the lowest of every 3 cm across and along: what's higher never touches first.)
        for (int i = 0; i < solid::kSpheresMost; ++i) {
            const int k = kGloveFrom + side * solid::kSpheresMost + i;
            const float own = g_in.at[k][1] - g_in.round[k];
            if (g_in.round[k] < 0.0f)
                continue;
            bool under = own > low + kGloveUnder;
            for (int j = 0; j < solid::kSpheresMost && !under; ++j) {
                const int o = kGloveFrom + side * solid::kSpheresMost + j;
                const float dx = g_in.at[o][0] - g_in.at[k][0], dz = g_in.at[o][2] - g_in.at[k][2];
                under = o != k && g_in.round[o] >= 0.0f && dx * dx + dz * dz < 0.02f * 0.02f && g_in.at[o][1] - g_in.round[o] < own - 0.002f;
            }
            if (under)
                g_in.round[k] = -1.0f;
        }
    }
}

int Ask(ground::Segment* out, int count) {
    if (!g_asks)
        return count;
    g_asks = false;
    if (g_views.load(std::memory_order_relaxed) && g_in.live && count < ground::kFanMost && proneaim::AskUp(g_prop, g_eye, g_seenUp, out[count]))
        ++count;
    return count + proneaim::Ask(g_state, out + count, ground::kFanMost - count);
}

bool View(float move[3], bool moved) {
    static ULONGLONG s_at = 0;
    static float s_shown = 0.0f;
    const ULONGLONG now = GetTickCount64();
    const float dt = std::fmin(static_cast<float>(now - s_at) * 0.001f, 0.1f);
    s_at = now;
    float right[3], back[3];
    camera::ViewTurn turn{};
    bool scene = false;
    const bool body = camera::FrameBody(right, back, scene, turn);
    scene = body && scene;
    if (scene && s_shown > 0.0f)
        g_viewCut.store(true, std::memory_order_release);
    const bool cut = g_viewCut.load(std::memory_order_acquire);
    s_shown = proneaim::Shown(s_shown, g_viewUp.load(std::memory_order_relaxed), now - g_viewAt.load(std::memory_order_relaxed) <= kViewStale, scene, cut, dt);
    g_viewShown.store(s_shown, std::memory_order_relaxed);
    if (s_shown <= 0.0f)
        return moved;
    if (!moved)
        move[0] = move[1] = move[2] = 0.0f;
    move[1] += s_shown;
    if (body)
        camera::NoteBodyMove(move);  // (the game's own body goes up with him: noted again, headmove::Build had it without this)
    return true;
}

bool Rests() { return g_out.share > 0.0f && (g_out.angle > 0.001f || g_out.lift > 0.001f); }

}  // namespace proneaimrun
