#include "landingrun.h"

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <iterator>
#include <mutex>
#include <utility>

#include "dropgrid.h"
#include "ground.h"
#include "input.h"
#include "landing.h"
#include "landingstep.h"
#include "log.h"
#include "looselook.h"
#include "skin.h"

namespace {
using landing::V;

std::mutex g_wordsMutex;
landing::Words g_words;   // as read last
int g_gridAsked = 0;      // "dropgrid N": the N not run yet, 0 none
bool g_gridRead = false;  // the file read once: its N standing there as the game starts isn't run by itself

// All below: the thread hands.cpp steps on.
landing::Stepper g_step;
landing::Grid g_grid;
float g_gridEye[3] = {};  // the soldier's eye as it began
loose::FloorFn g_feet = nullptr;
const loose::Frame* g_frame = nullptr;  // this frame's, while it's stepped
struct Level {
    uint32_t starts = 0, on = 0, before = 0, way = 0, fallen = 0, casings = 0;
} g_level;
float g_sinceTally = 0.0f;
uint32_t g_coarseWas = 0;

const char* KindName(int kind) {
    static const char* const kNames[] = {"something", "terrain", "static", "group", "moving", "breakable", "water", "a trigger", "a character", "a body"};
    return kind >= 0 && kind < static_cast<int>(std::size(kNames)) ? kNames[kind] : "something";
}

// ---------------------------------------------------------------- the game's rays
uint32_t AskRay(void*, V from, V to) {
    const float a[3] = {from.x, from.y, from.z}, b[3] = {to.x, to.y, to.z};
    return ground::Way(a, b, landing::kFlags);
}
int RayBack(void*, uint32_t serial, landing::Met& out) {
    ground::SweepHit hit;
    const int back = ground::SweepBack(serial, hit);
    if (back <= 0)
        return back;
    out = landing::Met{};
    out.hit = hit.hit;
    if (hit.hit) {
        out.point = landing::Load(hit.point), out.normal = landing::Load(hit.normal), out.along = hit.along;
        out.terrain = hit.what == ground::kTerrain, out.kind = hit.what, out.material = hit.material, out.coarse = hit.coarse;
        if (!landing::Fine(out.point) || !landing::Fine(out.normal) || !(landing::Len(out.normal) > 0.5f))
            return -1;
    }
    return 1;
}
bool Unseen(void*, V top, V under, float& height) {
    const float at[3] = {under.x, top.y, under.z};
    return ground::Stood(at, height) && height > under.y;
}
bool NoRays(void*) { return !ground::Casting(); }
const landing::Rays kRays{nullptr, &AskRay, &RayBack, &Unseen, &NoRays};

// The ground straight under a place of the world: ground.cpp's, else the feet (hands.cpp SoldierFloor's guess).
landing::Floor FloorAt(void*, V at, float fresh) {
    landing::Floor out;
    if (!g_frame)
        return out;
    const float origin[3] = {static_cast<float>(g_frame->origin[0]), static_cast<float>(g_frame->origin[1]), static_cast<float>(g_frame->origin[2])};
    const float here[3] = {at.x - origin[0], at.y - origin[1], at.z - origin[2]};
    const V away = landing::Load(origin);
    ground::Plane g[1];
    const int n = ground::Planes(here, origin, g, 1, static_cast<unsigned>(fresh * 1000.0f));
    if (n < 0) {
        out.n = -1;
        return out;
    }
    if (n == 1 && g[0].source != ground::kFeet && g[0].source != ground::kNone && g[0].source != ground::kNothing) {
        out.n = 1, out.point = landing::Load(g[0].point) + away, out.normal = landing::Load(g[0].normal), out.firm = ground::Firm(g[0].source);
        return out;
    }
    loose::Plane p[1];
    if (g_feet && g_feet(nullptr, here, p, 1) == 1)
        out.n = 1, out.point = landing::Load(p[0].point) + away, out.normal = landing::Load(p[0].normal), out.firm = p[0].firm, out.feet = !p[0].firm;
    return out;
}

// ---------------------------------------------------------------- the grid's magazines
int GridLay(void*, V middle, V velocity, float turn, int) {
    if (!g_frame)
        return 0;
    const V at = middle - V{static_cast<float>(g_frame->origin[0]), static_cast<float>(g_frame->origin[1]), static_cast<float>(g_frame->origin[2])};
    const float c = std::cos(turn), s = std::sin(turn);
    const float bone[12] = {c, 0, s, at.x, 0, 1, 0, at.y, -s, 0, c, at.z};
    const int id = skin::LayTestMagazine(bone);
    const float place[3] = {at.x, at.y, at.z}, speed[3] = {velocity.x, velocity.y, velocity.z};
    if (id && !loose::LetGoAt(id, *g_frame, place, speed, 2.0f)) {
        loose::Remove(id);
        return 0;
    }
    return id;
}
void GridRemove(void*, int id) { loose::Remove(id); }
float GridInto(void*, int id, V point, V normal) {
    if (!g_frame)
        return 0.0f;
    const V at = point - V{static_cast<float>(g_frame->origin[0]), static_cast<float>(g_frame->origin[1]), static_cast<float>(g_frame->origin[2])};
    const float on[3] = {at.x, at.y, at.z}, out[3] = {normal.x, normal.y, normal.z};
    return loose::Into(id, *g_frame, on, out);
}
void GridSay(void*, const char* line) { Log("%s", line); }
const landing::Grid::Hooks kHooks{nullptr, &GridLay, &GridRemove, &GridInto, &KindName, &GridSay};

void RunGrid(const loose::Frame& f, bool on) {
    int asked = 0;
    {
        std::lock_guard lock(g_wordsMutex);
        asked = std::exchange(g_gridAsked, 0);
    }
    if (asked) {
        float eye[3];
        static const char* const kStance[] = {"standing", "crouched", "prone"};
        g_grid.Stop(kHooks);
        if (!skin::GameEyeWorld(eye)) {
            Log("Drop grid %d: no soldier's eye known here (not in a level): nothing let go of", asked);
        } else {
            const int stance = std::clamp(input::StanceIndex(), 0, 2);
            g_grid.Begin(asked, landing::Load(eye), eye[1] - input::StanceEyeHeight(), landing::Load(f.look), kStance[stance]);
            std::copy(eye, eye + 3, g_gridEye);
            Log("Drop grid %d: 24 magazines of the gun in the hand let go of round the soldier, %s, within some seconds (landing %d)", asked, kStance[stance], on ? 1 : 0);
        }
    }
    if (!g_grid.Running())
        return;
    // (It judges each from where his eye was as it began: walked off, it told of falls through the road that were none, 2026-12-22 06:01.)
    if (float eye[3]; !skin::GameEyeWorld(eye) || std::hypot(eye[0] - g_gridEye[0], eye[1] - g_gridEye[1], eye[2] - g_gridEye[2]) > 0.5f) {
        g_grid.Stop(kHooks);
        Log("Drop grid: he has moved since it began: stopped, nothing told of it (stand still for ten seconds, then another number)");
        return;
    }
    static loose::Mover s_movers[loose::kMost];
    landing::Thing things[loose::kMost];
    const int n = loose::Movers(f, s_movers, loose::kMost);  // (the big ones come first)
    const V away{static_cast<float>(f.origin[0]), static_cast<float>(f.origin[1]), static_cast<float>(f.origin[2])};
    for (int i = 0; i < n; ++i) {
        things[i].id = s_movers[i].id, things[i].resting = s_movers[i].resting, things[i].half = s_movers[i].half;
        things[i].middle = landing::Load(s_movers[i].middle) + away;
        for (int e = 0; e < 2; ++e)
            things[i].ends[e] = landing::Load(s_movers[i].ends[e]) + away;
    }
    g_grid.Step(kHooks, kRays, things, n, f.dt);
}
}  // namespace

namespace landingrun {

void ReadWords(const char* text) {
    const landing::Words w = landing::ReadWords(text ? text : "");
    ground::SetCoarse(w.coarse);
    std::lock_guard lock(g_wordsMutex);
    if (w.on != g_words.on)
        Log("Landing: %s%s", w.on ? "on: what is let go of lands on what is there" : "off (landing 0): the ground straight under each thing's middle, as before",
            w.on || !w.coarse ? "" : "; what only the coarse shapes have still counts (groundcoarse 1 stands in the file)");
    if (g_gridRead && w.grid && w.grid != g_words.grid)
        g_gridAsked = w.grid;
    g_gridRead = true;
    g_words = w;
}
bool Taken(const char* line) { return landing::Taken(line); }

void Before(loose::Frame& f, loose::FloorFn feet) {
    landing::Words w;
    {
        std::lock_guard lock(g_wordsMutex);
        w = g_words;
    }
    g_frame = &f, g_feet = feet;
    RunGrid(f, w.on);
    if (!g_step.Switch(w.on, f))
        return;
    float eye[3], body[3];
    for (int i = 0; i < 3; ++i)
        eye[i] = f.eye[i] + static_cast<float>(f.origin[i]);
    if (!skin::GameEyeWorld(body) || !std::isfinite(body[0]) || !std::isfinite(body[1]) || !std::isfinite(body[2]))
        std::copy(eye, eye + 3, body);
    g_step.walls = looselook::Walls();
    g_step.Before(f, eye, body, kRays, &FloorAt, nullptr);
    for (int i = 0; i < g_step.put; ++i) {
        const landing::Put& p = g_step.puts[i];
        const bool start = p.why != landing::Put::kWay, casing = p.casing;
        if (!casing)
            ++(!start ? g_level.way : p.verdict == landing::Verdict::kOn ? g_level.on : g_level.before);
        if (casing ? !w.log : !w.log && !start)
            continue;
        if (start)
            Log("Landing: #%d let go of %.0f cm behind %s (%s, material %d%s) at %.2f %.2f %.2f: %s, %s", p.id, p.deep * 100.0f,
                p.verdict == landing::Verdict::kOn ? "a top" : "a wall", KindName(p.met.kind), p.met.material, p.met.coarse ? ", the coarse shapes' alone" : "", p.point.x, p.point.y,
                p.point.z, p.verdict == landing::Verdict::kOn ? "it lies on it" : "it falls before it",
                p.why == landing::Put::kStartKnown ? "known as the hand opened" : "known a moment later");
        else
            Log("Landing: #%d was %.0f cm past %s (%s, material %d) on its way, before the ray's answer: put back on it", p.id, p.deep * 100.0f,
                p.verdict == landing::Verdict::kOn ? "a top" : "a wall", KindName(p.met.kind), p.met.material);
        if (start && p.why == landing::Put::kStart)
            Log("Landing: #%d: %.0f ms after it was let go of", p.id, p.took * 1000.0f);
    }
}

void After(const loose::Result& r, loose::Frame& f) {
    if (!f.about) {
        g_frame = nullptr;
        return;
    }
    g_step.After(f, kRays);
    g_level.fallen += static_cast<uint32_t>(g_step.keeper.TakeFallen());
    (void)r;
    bool log = false;
    {
        std::lock_guard lock(g_wordsMutex);
        log = g_words.log;
    }
    g_sinceTally += f.dt;
    if (log && g_sinceTally >= 10.0f) {
        const landing::Tally& t = g_step.keeper.tally();
        const uint32_t coarse = ground::CoarseFloors();
        if (t.starts || t.asked)
            Log("Landing: in the last %.0f s %u let go of: %u put on a top, %u before a wall, %u of all those known at once; %u rays along their ways, %u lost; %u answers what only "
                "the coarse shapes have", g_sinceTally, t.starts, t.on, t.before, t.known, t.asked, t.lost, coarse - g_coarseWas);
        g_coarseWas = coarse;
        g_step.keeper.ResetTally();
        g_sinceTally = 0.0f;
    }
    g_frame = nullptr;
}

void LetGo() {
    if (g_level.on || g_level.before || g_level.way || g_level.fallen)
        Log("Landing: this level, or life, over: %u let go of in something put on its top, %u before its side, %u caught on their way; %u fell with nothing under them any ray meets",
            g_level.on, g_level.before, g_level.way, g_level.fallen);
    g_level = Level{};
    g_grid = landing::Grid{};
    g_step.Clear();
}

bool OutOfHand(int side, float* body, const float* centre, float radius) {
    bool on = false;
    {
        std::lock_guard lock(g_wordsMutex);
        on = g_words.on;
    }
    if (!on || !body || !centre || !(radius > 0.0f) || radius > 0.5f)
        return false;
    const V middle{body[0] * centre[0] + body[1] * centre[1] + body[2] * centre[2] + body[3], body[4] * centre[0] + body[5] * centre[1] + body[6] * centre[2] + body[7],
                   body[8] * centre[0] + body[9] * centre[1] + body[10] * centre[2] + body[11]};
    V point, normal;
    landing::Verdict verdict = landing::Verdict::kOpen;
    if (!landing::Fine(middle) || !g_step.keeper.HandMet(side, middle, point, normal, verdict))
        return false;
    const V move = point + normal * (radius + 0.01f) - middle;
    body[3] += move.x, body[7] += move.y, body[11] += move.z;
    Log("Landing: what the %s hand let go of was %.0f cm behind %s: it starts on the near side of it", side == 1 ? "right" : "left", landing::Len(middle - point) * 100.0f,
        verdict == landing::Verdict::kOn ? "a top" : "a wall");
    return true;
}

}  // namespace landingrun
