// Whatever is let go of lands on what is there (src/landing.h, src/landingstep.h round src/loose.cpp), without the game: worlds made of boxes and the
// ground, their rays answered 1, 2 or 6 frames late, some lost, twelve a frame at most as the game's (src/ground.cpp), at 40, 60, 72, 90 and 120 frames
// a second; what a ray begun inside something does (nothing, its far side, its far side turned round) each way, as it isn't known of the game's.
//   w1  weapon.txt's words
//   s*  the start: under the ground lying prone, through a floor's slab, into a crate from above and from its side, under a desk's top, into a crate of
//       thin boards; and what must not catch: a rail, a wire fence, a wall reached over (cover), a desk or a shelf the hand is under from the front
//   f*  the fall: the open ground, a crate's edge, stairs, a car's bonnet, sandbags, a shelf, a thin floor at speed, a wall thrown at, several at one
//       place, casings by a wall, a gun; a crate broken away under one lying, a car driven away under one
//   c*  what only the coarse shapes have (src/coarseshape.h), each by itself: sandbags, a metal shelf, a counter, a container, boxes, cars; and where the
//       coarse shape isn't what's drawn: a car's hull, a ramp over stairs, a level's unseen wall
//   n*  no rays at all: the soldier's feet, as before; rays off for a while
//   k*  "landing" turned off and on again while things lie and fall, on one frame kept as hands.cpp keeps it
//   t*  how soon it's put right
//   g*  the game's own proof (weapon.txt "dropgrid", src/dropgrid.h): 24 of 24 lying in a yard of all these, in every way a ray may answer; and with the
//       landing off, what fell through told; magazines under a thin floor told as such, those gone under a bench from its side not
// None may end in anything or under a surface (its middle, and nothing of its outline deeper than 1 cm), nor hang: at rest its middle is over what it
// touches, within 3 cm.
// Prints PASS or FAIL per check; the exit code is the failures. "landingtest s4": that scene alone, every wrong run told; "landingtest s4 12": its run 12
// frame by frame.

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <functional>
#include <string>
#include <vector>

#include "../src/coarseshape.h"
#include "../src/dropgrid.h"
#include "../src/gunbodies.h"
#include "../src/landing.h"
#include "../src/landingstep.h"
#include "../src/loose.h"

namespace {
using landing::V;

int g_failures = 0, g_checks = 0;
void Check(bool ok, const char* format, ...) {
    char what[800];
    va_list args;
    va_start(args, format);
    std::vsnprintf(what, sizeof(what), format, args);
    va_end(args);
    ++g_checks;
    g_failures += !ok;
    std::printf("%s %s\n", ok ? "PASS" : "FAIL", what);
}

// ---------------------------------------------------------------- the world
struct Box {
    V middle, half;
    float yaw = 0.0f, pitch = 0.0f;   // about y, then about its own x
    V velocity;
    bool gone = false;
    // What the game's props differ in (src/coarseshape.h): the shapes it has (1 the detail one, 2 the coarse one, 3 both the same), the prop it's part of
    // (0: its own), whether that's one of a group's, whether it's a mesh the level draws. ghost: nothing's drawn there: a thing may lie in it.
    int shapes = 3, prop = 0;
    bool group = false, drawn = true, ghost = false;
    V X() const { return {std::cos(yaw), 0.0f, -std::sin(yaw)}; }
    V Y() const { return {std::sin(yaw) * std::sin(pitch), std::cos(pitch), std::cos(yaw) * std::sin(pitch)}; }
    V Z() const { return landing::Cross(X(), Y()); }
    V In(V p) const { return {landing::Dot(p - middle, X()), landing::Dot(p - middle, Y()), landing::Dot(p - middle, Z())}; }
};
Box MakeBox(V middle, V half, float yaw = 0.0f, float pitch = 0.0f) {
    Box b;
    b.middle = middle, b.half = half, b.yaw = yaw, b.pitch = pitch;
    return b;
}
struct World {
    std::vector<Box> boxes;
    float ground = 0.0f;   // the terrain's height
    std::function<void(V, V, landing::Met&)> also;  // what else is in the ray's way (tools/solidpropsdrop.cpp)
    int inside = 0;        // a ray begun in a box: 0 goes out of it unseen, 1 its far side with its normal out, 2 with its normal turned to the ray

    // As ground.cpp's CastBoth: the detail shapes, and what only the coarse ones have. down: the ray for the ground under a thing.
    bool Cast(V from, V to, landing::Met& out, bool down = false) const {
        const Box* on = nullptr;
        bool two = false;
        for (const Box& b : boxes)
            two |= b.shapes != 3;
        if (!two)
            return CastOne(from, to, 3, out, on);
        landing::Met detail, coarse;
        const auto hit = [&](V a, V b, int shapes, landing::Met& met) {
            const Box* box = nullptr;
            coarseshape::Hit h;
            h.hit = CastOne(a, b, shapes, met, box);
            landing::Store(met.point, h.point), landing::Store(met.normal, h.normal);
            h.along = met.along, h.entity = !h.hit ? 0 : !box ? 1 : box->group ? 2 : 3 + static_cast<uint32_t>(box->prop ? 1000 + box->prop : box - boxes.data());
            h.drawn = box && box->drawn, h.single = h.drawn && !box->group;
            return h;
        };
        const coarseshape::Hit a = hit(from, to, 1, detail), b = hit(from, to, 2, coarse);
        float f[3], t[3];
        landing::Store(from, f), landing::Store(to, t);
        bool stop = false;
        landing::Met none;
        out = detail;
        if (coarseshape::Worth(a, b, f, t, down ? 0.5f : -0.3f) &&
            coarseshape::Alone(b, [&](const float* p, const float* q, bool fine) { return hit(landing::Load(p), landing::Load(q), fine ? 1 : 2, none); }, stop))
            out = coarse, out.coarse = true;
        return out.hit;
    }
    bool CastOne(V from, V to, int shapes, landing::Met& out, const Box*& on) const {
        out = landing::Met{};
        const V d = to - from;
        float best = 2.0f;
        if (from.y > ground && to.y <= ground) {
            best = (from.y - ground) / (from.y - to.y);
            out.normal = {0.0f, 1.0f, 0.0f}, out.terrain = true;
        } else if (inside && from.y < ground && to.y >= ground) {
            best = (ground - from.y) / (to.y - from.y);
            out.normal = {0.0f, inside == 1 ? 1.0f : -1.0f, 0.0f}, out.terrain = true;
        }
        for (const Box& b : boxes) {
            if (b.gone || !(b.shapes & shapes))
                continue;
            const V o = b.In(from), e = b.In(to);
            const float a[3] = {o.x, o.y, o.z}, c[3] = {e.x - o.x, e.y - o.y, e.z - o.z}, h[3] = {b.half.x, b.half.y, b.half.z};
            float in = -1e9f, leave = 1e9f;
            int inAxis = 0, leaveAxis = 0;
            bool missed = false;
            for (int i = 0; i < 3; ++i) {
                if (std::fabs(c[i]) < 1e-9f) {
                    missed |= std::fabs(a[i]) > h[i];
                    continue;
                }
                const float t0 = (-std::copysign(h[i], c[i]) - a[i]) / c[i], t1 = (std::copysign(h[i], c[i]) - a[i]) / c[i];
                if (t0 > in)
                    in = t0, inAxis = i;
                if (t1 < leave)
                    leave = t1, leaveAxis = i;
            }
            if (missed || in > leave || leave < 0.0f)
                continue;
            const V axes[3] = {b.X(), b.Y(), b.Z()};
            if (in >= 0.0f) {
                if (in <= 1.0f && in < best)
                    best = in, out.normal = axes[inAxis] * -std::copysign(1.0f, c[inAxis]), out.terrain = false, on = &b;
            } else if (inside && leave <= 1.0f && leave < best) {
                best = leave, out.normal = axes[leaveAxis] * (std::copysign(1.0f, c[leaveAxis]) * (inside == 1 ? 1.0f : -1.0f)), out.terrain = false, on = &b;
            }
        }
        if (best <= 1.0f)
            out.hit = true, out.along = best, out.point = from + d * best;
        if (also)
            also(from, to, out);
        return out.hit;
    }
    // How deep a place is in anything (m; below 0: in nothing).
    float Deep(V p) const {
        float most = ground - p.y;
        for (const Box& b : boxes) {
            if (b.gone || b.ghost)
                continue;
            const V o = b.In(p);
            most = std::max(most, std::min({b.half.x - std::fabs(o.x), b.half.y - std::fabs(o.y), b.half.z - std::fabs(o.z)}));
        }
        return most;
    }
};

// The game's rays: asked now, cast by the game's frame after the one asked in (twelve of them, the ground's own six besides), back late frames on.
struct Game {
    World world;
    int late = 1;
    float lost = 0.0f;
    bool dead = false;
    int frame = 0;
    uint32_t serial = 0, random = 12345;
    struct Ray {
        uint32_t serial;
        V from, to;
        int at = 0;       // the frame its answer's here (0: waiting to be cast)
        bool lost = false;
        landing::Met met;
    };
    std::vector<Ray> rays;
    uint32_t asked = 0, refused = 0, down = 0;
    // The rays down for the ground, remembered as long as ground.cpp remembers those of what doesn't move (a crate gone from under one is answered for
    // from memory till then).
    static constexpr float kKept = 20.0f, kNothingKept = 1.5f;
    struct Down {
        V from;
        int at = 0;
        float castAt = 0.0f;
        landing::Met met;
        bool cast = false;
        float Height(V p) const {
            const V& n = met.normal;
            return n.y < 0.3f ? met.point.y : met.point.y - (n.x * (p.x - met.point.x) + n.z * (p.z - met.point.z)) / n.y;
        }
        static bool Here(V a, V b) { return (a.x - b.x) * (a.x - b.x) + (a.z - b.z) * (a.z - b.z) <= 0.04f * 0.04f; }
    };
    std::vector<Down> downs;
    float feet = 0.0f;    // the soldier's feet: the guess
    float fps = 72.0f;
    float Now() const { return static_cast<float>(frame) / fps; }

    float Random() {
        random = random * 1664525u + 1013904223u;
        return static_cast<float>(random >> 8) / 16777216.0f;
    }
    void Frame() {
        ++frame;
        int cast = 0;
        for (Ray& r : rays)
            if (!r.at && cast < 12) {
                ++cast;
                r.at = frame + late - 1;
                r.lost = Random() < lost;
                world.Cast(r.from, r.to, r.met);
            }
        rays.erase(std::remove_if(rays.begin(), rays.end(), [&](const Ray& r) { return r.at && frame - r.at > 12; }), rays.end());
        cast = 0;
        for (size_t i = 0; i < downs.size() && cast < 5; ++i)
            if (!downs[i].cast) {
                ++cast, ++down;
                Down d = downs[i];
                d.cast = true, d.castAt = Now(), d.at = frame + late - 1;
                world.Cast(d.from, d.from - V{0.0f, 50.0f, 0.0f}, d.met, true);
                downs[i] = d;
            }
        // (One back takes the place of the last asked there, from about as high.)
        downs.erase(std::remove_if(downs.begin(), downs.end(), [&](const Down& d) {
            if (!d.cast)
                return false;
            if (Now() - d.castAt > (d.met.hit ? kKept : kNothingKept))
                return true;
            for (const Down& n : downs)
                if (n.cast && frame >= n.at && n.castAt > d.castAt && Down::Here(n.from, d.from) && std::fabs(n.from.y - d.from.y) < 0.3f)
                    return true;
            return false;
        }), downs.end());
    }
    static uint32_t Ask(void* me, V from, V to) {
        Game& g = *static_cast<Game*>(me);
        int waiting = 0;
        for (const Ray& r : g.rays)
            waiting += !r.at;
        if (g.dead || waiting >= 28 || landing::Len(to - from) < 0.01f) {
            ++g.refused;
            return 0;
        }
        ++g.asked;
        Ray r;
        r.serial = ++g.serial, r.from = from, r.to = to;
        g.rays.push_back(r);
        return r.serial;
    }
    static int Back(void* me, uint32_t serial, landing::Met& out) {
        Game& g = *static_cast<Game*>(me);
        for (const Ray& r : g.rays)
            if (r.serial == serial) {
                if (!r.at || g.frame < r.at)
                    return 0;
                if (r.lost)
                    return -1;
                out = r.met;
                return 1;
            }
        return -1;
    }
    // ground::Planes' ways: the newest ray cast down here (within 4 cm across, from no lower), known longer than fresh asked for again meanwhile, or the
    // nearest beside it, not firm; else the feet.
    static landing::Floor Floor(void* me, V at, float fresh) {
        Game& g = *static_cast<Game*>(me);
        landing::Floor out;
        Down here, beside;
        bool haveHere = false, haveBeside = false, wanted = false;
        float nearest = 1e9f;
        for (const Down& d : g.downs) {
            const float x = d.from.x - at.x, z = d.from.z - at.z, across = x * x + z * z;
            if (!d.cast || g.frame < d.at) {
                wanted |= Down::Here(d.from, at) && d.from.y >= at.y - 0.02f;
                continue;
            }
            if (Down::Here(d.from, at) && at.y <= d.from.y + 0.02f && (!d.met.hit || at.y >= d.Height(at) - 0.03f) && (!haveHere || d.castAt > here.castAt))
                here = d, haveHere = true;
            if (d.met.hit && across < 0.35f * 0.35f && across < nearest && d.met.normal.y >= 0.3f && at.y <= d.from.y + 0.5f && at.y >= d.Height(at) - 0.03f)
                beside = d, haveBeside = true, nearest = across;
        }
        if (!g.dead && !wanted && (!haveHere || (fresh > 0.0f && g.Now() - here.castAt > fresh)) && g.downs.size() < 512) {
            Down d;
            d.from = at;
            g.downs.push_back(d);
        }
        if (haveHere && !here.met.hit) {
            out.n = -1;
            return out;
        }
        if (haveHere || haveBeside) {
            const Down& d = haveHere ? here : beside;
            out.n = d.met.normal.y > 0.05f ? 1 : 0;
            out.point = {at.x, d.Height(at), at.z}, out.normal = d.met.normal, out.firm = haveHere;
            return out;
        }
        out.n = 1, out.point = {at.x, g.feet, at.z}, out.normal = {0.0f, 1.0f, 0.0f}, out.feet = true;
        return out;
    }
    static bool None(void* me) { return static_cast<Game*>(me)->dead; }
    landing::Rays Rays() { return {this, &Ask, &Back, nullptr, &None}; }
};

// ---------------------------------------------------------------- a run of one scene
struct Drop {
    V eye{0.0f, 1.6f, 0.0f};
    V hand;                      // where it's let go of
    V from;                      // the hand came from here (else down from 0.4 m nearer the eye)
    bool haveFrom = false;
    V velocity;
    float turn = 0.0f, tilt = 0.0f;  // about y, about x
    const char* what = "ak74";
    const loose::Spec* spec = nullptr;
    bool trusted = false;
    float held = 0.0f;           // s: the hand there so long before it opens
    float below = -1e9f;         // Outcome::belowAt: when it was first drawn lower than this
};
struct Setting {
    float fps = 72.0f;
    int late = 1;
    float lost = 0.0f;
    int inside = 0;
};
struct Outcome {
    V middle;
    float deep = -1.0f, middleDeep = -1.0f;  // m, at the end: its corners', its middle's
    bool rest = false, gone = false;
    float off = 0.0f;            // m: how far its middle is out past what it touches (0: it lies as it may)
    int hiddenFrames = 0;        // frames it was drawn with its middle in something, from the first it's in the world
    float jump = 0.0f;           // the furthest it was drawn from the frame before, from the fourth frame on
    uint32_t put = 0, known = 0;
    float belowAt = -1.0f;       // s after it was let go of (Drop::below)
};
void Bone(const Drop& d, float* m) {
    const float cy = std::cos(d.turn), sy = std::sin(d.turn), cx = std::cos(d.tilt), sx = std::sin(d.tilt);
    const float r[12] = {cy, sy * sx, sy * cx, 0, 0, cx, -sx, 0, -sy, cy * sx, cy * cx, 0};
    std::memcpy(m, r, sizeof(r));
}
V Apply(const float* m, V p) {
    return {m[0] * p.x + m[1] * p.y + m[2] * p.z + m[3], m[4] * p.x + m[5] * p.y + m[6] * p.z + m[7], m[8] * p.x + m[9] * p.y + m[10] * p.z + m[11]};
}
// Where it touches: along its sides as its spec gives it (a curved magazine isn't its box), a gun's hull, a round one's box.
std::vector<V> Outline(const loose::Spec& s) {
    std::vector<V> out;
    if (s.round < 0 && s.hull && s.hullPoints > 0) {
        for (int i = 0; i < s.hullPoints; ++i)
            out.push_back({s.hull[i][0], s.hull[i][1], s.hull[i][2]});
        return out;
    }
    const float depth = s.boxMax[2] - s.boxMin[2] - std::fabs(s.sweep), backTop = s.sweep >= 0.0f ? s.boxMin[2] : s.boxMin[2] - s.sweep, length = s.boxMax[1] - s.boxMin[1];
    for (float x : {s.boxMin[0], s.boxMax[0]})
        for (int j = 0; j <= 12; ++j) {
            const float t = static_cast<float>(j) / 12.0f, y = s.boxMax[1] - length * t, b = backTop + s.sweep * t - s.sag * 4.0f * t * (1.0f - t);
            out.push_back({x, y, b});
            out.push_back({x, y, b + depth});
        }
    return out;
}
constexpr int kOrigin[3] = {-608, 57, -2085};  // (a level's own place, so nothing leans on 0)
const V kAway{-608.0f, 57.0f, -2085.0f};

int g_traced = -1;  // "landingtest c4 137": that run of the scene, every frame of it told
bool g_trace = false;
using Each = std::function<void(Game&, float)>;
Outcome RunOne(const World& world, const Drop& d, const Setting& s, float seconds, const Each& each = {}, int copies = 1, std::vector<V>* all = nullptr) {
    static landing::Stepper stepper;
    stepper.Clear();
    loose::Clear();
    Game game;
    game.world = world, game.world.inside = s.inside;
    game.late = s.late, game.lost = s.lost, game.fps = s.fps;
    game.random = 77u + static_cast<uint32_t>(s.fps) * 31u + static_cast<uint32_t>(s.late) * 7u + static_cast<uint32_t>(s.inside);
    game.frame = 1;
    for (Box& b : game.world.boxes)
        b.middle = b.middle + kAway;
    game.world.ground += kAway.y, game.feet += kAway.y;
    const float dt = 1.0f / s.fps;
    const loose::Spec* spec = d.spec ? d.spec : loose::SpecFor(d.what);
    Outcome out;
    if (!spec)
        return out;
    const std::vector<V> outline = Outline(*spec);
    V boxMiddle{0.5f * (spec->boxMax[0] + spec->boxMin[0]), 0.5f * (spec->boxMax[1] + spec->boxMin[1]), 0.5f * (spec->boxMax[2] + spec->boxMin[2])};
    const int reach = static_cast<int>(0.35f * s.fps), before = reach + static_cast<int>(d.held * s.fps);
    const int frames = before + static_cast<int>(seconds * s.fps);
    const V from = d.haveFrom ? d.from : d.hand + landing::Unit(d.eye - d.hand) * 0.4f;
    std::vector<int> ids;
    V last;
    bool haveLast = false;
    int since = 0;
    const landing::Rays rays = game.Rays();
    for (int i = 0; i < frames; ++i) {
        loose::Frame f;
        f.dt = dt;
        f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
        std::memcpy(f.origin, kOrigin, sizeof(kOrigin));
        landing::Store(d.eye, f.eye);
        f.look[2] = 1.0f;
        f.floor = [](void*, const float*, loose::Plane*, int) { return 0; };
        const float x = std::min(static_cast<float>(i) / static_cast<float>(reach), 1.0f);
        const V hand = from + (d.hand - from) * x;
        loose::HandAt& h = f.hands[1];
        h.tracked = h.sensed = true;
        h.room[0] = h.room[5] = h.room[10] = 1.0f;
        h.room[3] = hand.x, h.room[7] = hand.y, h.room[11] = hand.z;
        landing::Store(d.velocity, h.velocity);
        game.Frame();
        if (each)
            each(game, static_cast<float>(i - before) * dt);
        for (Box& b : game.world.boxes)
            b.middle = b.middle + b.velocity * dt;
        if (i >= before && static_cast<int>(ids.size()) < copies && (i - before) % 6 == 0) {
            float bone[12];
            Bone(d, bone);
            const V turned = Apply(bone, boxMiddle);
            bone[3] = d.hand.x - turned.x, bone[7] = d.hand.y - turned.y, bone[11] = d.hand.z - turned.z;
            ids.push_back(d.trusted ? loose::Place(*spec, 1, bone, 5, f) : loose::ReleaseBy(*spec, 1, bone, 5, f, 1));
            if (ids.size() == 1) {  // (its true middle, where its weight is, in its own space)
                static loose::Mover movers[loose::kAll];
                const int n = loose::Movers(f, movers, loose::kAll);
                for (int k = 0; k < n; ++k)
                    if (movers[k].id == ids[0]) {
                        const V p = landing::Load(movers[k].middle) - V{bone[3], bone[7], bone[11]};
                        boxMiddle = {bone[0] * p.x + bone[4] * p.y + bone[8] * p.z, bone[1] * p.x + bone[5] * p.y + bone[9] * p.z, bone[2] * p.x + bone[6] * p.y + bone[10] * p.z};
                    }
            }
        }
        const V eye = d.eye + kAway;
        const float eyeAt[3] = {eye.x, eye.y, eye.z};
        stepper.Before(f, eyeAt, eyeAt, rays, &Game::Floor, &game);
        for (int p = 0; p < stepper.put; ++p)
            stepper.puts[p].why == landing::Put::kStartKnown ? ++out.known : ++out.put;
        const loose::Result& r = loose::Step(f);
        if (g_trace && i >= before) {
            std::printf("    %3d", i - before);
            for (int p = 0; p < stepper.put; ++p)
                std::printf(" PUT why %d on %.3f %.3f %.3f normal %.2f %.2f %.2f, %.1f cm%s", stepper.puts[p].why, stepper.puts[p].point.x - kAway.x, stepper.puts[p].point.y - kAway.y,
                            stepper.puts[p].point.z - kAway.z, stepper.puts[p].normal.x, stepper.puts[p].normal.y, stepper.puts[p].normal.z, stepper.puts[p].deep * 100.0f, stepper.puts[p].met.coarse ? " coarse" : "");
            for (int p = 0; p < r.poses; ++p) {
                const V m = Apply(r.pose[p].bone, boxMiddle);
                std::printf(" at %.3f %.3f %.3f%s", m.x, m.y, m.z, r.pose[p].resting ? " rests" : "");
            }
            std::printf("\n");
        }
        stepper.After(f, rays);
        if (all)
            all->clear();
        for (int p = 0; p < r.poses; ++p) {
            const V middle = Apply(r.pose[p].bone, boxMiddle);
            if (all)
                all->push_back(middle);
            if (ids.empty() || r.pose[p].id != ids[0])
                continue;
            ++since;
            if (i == frames - 1) {
                std::vector<V> touch;
                for (const V& c : outline) {
                    const V at = Apply(r.pose[p].bone, c);
                    const float deep = game.world.Deep(at + kAway);
                    out.deep = std::max(out.deep, deep);
                    if (deep > -0.012f)
                        touch.push_back(at);
                }
                for (int a = 0; a < 24; ++a) {
                    const V way{std::cos(0.2618f * static_cast<float>(a)), 0.0f, std::sin(0.2618f * static_cast<float>(a))};
                    float most = -1e9f;
                    for (const V& t : touch)
                        most = std::max(most, landing::Dot(t - middle, way));
                    out.off = std::max(out.off, -most);
                }
            }
            out.middle = middle, out.middleDeep = game.world.Deep(middle + kAway), out.rest = r.pose[p].resting;
            out.hiddenFrames += out.middleDeep > 0.0f;
            if (out.belowAt < 0.0f && middle.y < d.below)
                out.belowAt = static_cast<float>(i - before) * dt;
            if (haveLast && since > 3)
                out.jump = std::max(out.jump, landing::Len(middle - last));
            last = middle, haveLast = true;
        }
        for (int g = 0; g < r.gone; ++g)
            out.gone |= !ids.empty() && r.goneId[g] == ids[0];
    }
    return out;
}

struct Scene {
    const char* name;
    const char* what;
    World world;
    std::vector<Drop> drops;
    std::function<bool(V)> there;    // where it must lie (its middle)
    float seconds = 4.0f;
    Each each;
    float deepest = 0.01f;
};
const char* g_only = nullptr;
int g_runs = 0;

void Play(const Scene& s) {
    if (g_only && std::strcmp(g_only, s.name) != 0)
        return;
    int runs = 0, bad = 0, moving = 0;
    float deepest = -1.0f, off = 0.0f;
    int hidden = 0, hiddenMost = 0, prompt = 0, promptRuns = 0, promptMost = 0;
    std::string first;
    for (float fps : {40.0f, 60.0f, 72.0f, 90.0f, 120.0f})
        for (int late : {1, 2, 6})
            for (float lost : {0.0f, 0.3f})
                for (int inside : {0, 1, 2})
                    for (size_t k = 0; k < s.drops.size(); ++k) {
                        const Setting set{fps, late, lost, inside};
                        g_trace = runs == g_traced;
                        const Outcome o = RunOne(s.world, s.drops[k], set, s.seconds, s.each);
                        ++runs, ++g_runs;
                        moving += !o.rest && !o.gone;
                        deepest = std::max(deepest, o.deep);
                        hidden += o.hiddenFrames, hiddenMost = std::max(hiddenMost, o.hiddenFrames);
                        if (late <= 2 && lost == 0.0f)
                            prompt += o.hiddenFrames, ++promptRuns, promptMost = std::max(promptMost, o.hiddenFrames);
                        off = std::max(off, o.rest ? o.off : 0.0f);
                        const bool ok = !o.gone && o.middleDeep < 0.0f && o.deep < s.deepest && s.there(o.middle) && (!o.rest || o.off < 0.03f);
                        bad += !ok;
                        if (!ok && (first.empty() || g_only)) {
                            char line[300];
                            std::snprintf(line, sizeof(line), "drop %d at %.0f fps, %d late, %.0f%% lost, inside %d: at %.2f %.3f %.2f, %.1f cm in, %.1f cm past what it touches%s%s (put %u, known %u)",
                                          static_cast<int>(k), fps, late, lost * 100.0f, inside, o.middle.x, o.middle.y, o.middle.z, o.deep * 100.0f, std::min(o.off, 9.0f) * 100.0f,
                                          o.rest ? ", at rest" : "", o.gone ? ", gone" : "", o.put, o.known);
                            first = line;
                            if (g_only)
                                std::printf("  run %d: %s\n", runs - 1, line);
                        }
                    }
    Check(bad == 0, "%s %s: %d runs, %d wrong, the deepest %.1f cm in, the furthest %.1f cm past what it touches, in something %.2f frames each (most %d; no answer lost nor over 2 frames late: %.2f, most %d), %d still moving%s%s", s.name, s.what, runs, bad,
          deepest * 100.0f, std::min(off, 9.0f) * 100.0f, static_cast<float>(hidden) / static_cast<float>(std::max(runs, 1)), hiddenMost, static_cast<float>(prompt) / static_cast<float>(std::max(promptRuns, 1)), promptMost, moving, bad ? "; the first: " : "", first.c_str());
}

Drop At(V eye, V hand, V velocity = {}, float turn = 0.4f, float tilt = 1.3f) {
    Drop d;
    d.eye = eye, d.hand = hand, d.velocity = velocity, d.turn = turn, d.tilt = tilt;
    return d;
}

void Words() {
    landing::Words w = landing::ReadWords("");
    Check(w.on && w.coarse && !w.log && w.grid == 0, "w1 weapon.txt with no line: on, the coarse floors counted, no log, no grid");
    w = landing::ReadWords("landing 0\r\nlandinglog 1\r\n  groundcoarse 0\r\ndropgrid 7\r\nground 1\r\n");
    Check(!w.on && w.log && !w.coarse && w.grid == 7, "w1 each word read");
    Check(!landing::ReadWords("landing 0\r\n").coarse && landing::ReadWords("groundcoarse 1\r\nlanding 0\r\n").coarse && !landing::ReadWords("groundcoarse 0\r\n").coarse &&
              landing::ReadWords("landing 1\r\n").coarse,
          "w2 \"landing 0\" alone takes the coarse shapes' answers with it; \"groundcoarse\" in the file has the last word");
    Check(landing::Taken("landing 0") && landing::Taken("groundcoarse 1\r\n") && landing::Taken("dropgrid 3") && !landing::Taken("ground 1") &&
              !landing::Taken("landings 1") && !landing::Taken("loosewalls 0"),
          "w1 these lines taken, no other's");
}

const V standing{0.0f, 1.6f, 0.0f}, crouched{0.0f, 1.0f, 0.0f}, prone{0.0f, 0.3f, 0.0f};
World Crate() {
    World w;
    w.boxes.push_back(MakeBox({0.0f, 0.5f, 0.8f}, {0.5f, 0.5f, 0.5f}, 0.2f));
    return w;
}

void Starts() {
    const World open;
    {
        Scene s{"s1", "lying prone, let go of 5 to 40 cm under the ground", open};
        for (float under : {0.05f, 0.10f, 0.20f, 0.30f, 0.40f})
            for (float ahead : {0.25f, 0.5f, 0.7f})
                s.drops.push_back(At(prone, {0.1f, -under, ahead}, {}, ahead * 3.0f, under * 5.0f));
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f && m.z < 1.2f; };
        Play(s);
    }
    {
        Scene s{"s2", "the same through a building's floor 20 cm thick, 4 m of air under it", open};
        s.world.ground = -4.0f;
        s.world.boxes.push_back(MakeBox({0.0f, -0.1f, 0.0f}, {5.0f, 0.1f, 5.0f}));
        for (float under : {0.05f, 0.10f, 0.20f, 0.30f, 0.40f})
            for (float ahead : {0.25f, 0.5f})
                for (const V& eye : {prone, crouched})
                    s.drops.push_back(At(eye, {0.1f, -under, ahead}, {}, ahead * 3.0f, under * 5.0f));
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f; };
        Play(s);
        s.name = "s3", s.what = "the same through a floor of boards 2 cm thick";
        s.world.boxes[0] = MakeBox({0.0f, -0.01f, 0.0f}, {5.0f, 0.01f, 5.0f});
        Play(s);
    }
    {
        Scene s{"s4", "a hand pushed into a crate from above", Crate()};
        for (float under : {0.05f, 0.15f, 0.30f, 0.45f})
            for (float ahead : {0.55f, 0.75f, 0.9f})
                s.drops.push_back(At(standing, {0.05f, 1.0f - under, ahead}, {}, under * 9.0f, 1.3f));
        s.there = [](V m) { return m.y > 1.0f && m.y < 1.12f; };
        Play(s);
    }
    {
        Scene s{"s5", "a hand pushed into a tall crate's side", open};
        s.world.boxes.push_back(MakeBox({0.0f, 1.0f, 1.0f}, {0.6f, 1.0f, 0.5f}));
        for (float deep : {0.05f, 0.15f, 0.30f})
            for (float high : {0.6f, 1.0f, 1.3f})
                s.drops.push_back(At(standing, {0.05f, high, 0.5f + deep}, {}, deep * 9.0f, 1.3f));
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f && m.z < 0.5f; };
        Play(s);
    }
    {
        Scene s{"s6", "a hand pushed through a desk's top 3 cm thick", open};
        s.world.boxes.push_back(MakeBox({0.0f, 0.735f, 0.8f}, {0.7f, 0.015f, 0.4f}));
        for (float under : {0.04f, 0.10f, 0.20f, 0.30f})
            for (float ahead : {0.55f, 0.7f})
                s.drops.push_back(At(standing, {0.05f, 0.75f - under, ahead}, {}, under * 9.0f, 1.3f));
        s.there = [](V m) { return m.y > 0.75f && m.y < 0.87f; };
        Play(s);
    }
    {
        Scene s{"s7", "a hand pushed into a crate of boards 2 cm thick, nothing in it", open};
        const float w = 0.5f, t = 0.01f;
        s.world.boxes = {MakeBox({0, 1.2f, 1.0f}, {w, t, w}), MakeBox({0, 0.6f, 1.0f - w}, {w, 0.6f, t}), MakeBox({0, 0.6f, 1.0f + w}, {w, 0.6f, t}),
                         MakeBox({-w, 0.6f, 1.0f}, {t, 0.6f, w}), MakeBox({w, 0.6f, 1.0f}, {t, 0.6f, w})};
        for (float deep : {0.10f, 0.25f})
            for (float high : {0.8f, 1.05f})
                s.drops.push_back(At(crouched, {0.05f, high, 0.5f + deep}, {}, deep * 9.0f, 1.3f));
        s.drops.push_back(At(standing, {0.05f, 1.1f, 0.8f}));
        s.there = [](V m) { return (m.y < 0.12f && m.z < 0.5f) || (m.y > 1.2f && m.y < 1.32f); };
        Play(s);
    }
    {
        Scene s{"s8", "a rail 4 cm thick between the eye and the hand: not caught", open};
        s.world.boxes.push_back(MakeBox({0.0f, 1.05f, 0.45f}, {2.0f, 0.02f, 0.02f}));
        for (float high : {0.52f, 0.65f, 0.8f, 0.95f})
            s.drops.push_back(At(standing, {0.05f, high, 0.45f + (1.05f - high) * 0.45f / 0.55f}));
        s.drops.push_back(At(standing, {0.05f, 1.02f, 0.62f}, {0.0f, 2.0f, 6.0f}));
        s.there = [](V m) { return m.y < 0.12f && m.z > 0.4f; };
        Play(s);
    }
    {
        Scene s{"s9", "a wire fence 1 cm thick between them: not caught", open};
        s.world.boxes.push_back(MakeBox({0.0f, 1.0f, 0.45f}, {3.0f, 1.0f, 0.005f}));
        for (float high : {0.6f, 1.0f, 1.4f})
            s.drops.push_back(At(standing, {0.05f, high, 0.7f}, {0.0f, 0.0f, 1.0f}));
        s.there = [](V m) { return m.y < 0.12f && m.z > 0.45f; };
        Play(s);
    }
    {
        // The wall's top at 1.2 m, 30 cm thick: his eye over it, the hand reaching over and down behind it, or throwing from behind it.
        Scene s{"s10", "reached over a wall, or thrown over it from behind it: not caught", open};
        s.world.boxes.push_back(MakeBox({0.0f, 0.6f, 0.6f}, {3.0f, 0.6f, 0.15f}));
        for (float high : {1.0f, 0.95f}) {
            s.drops.push_back(At(standing, {0.05f, high, high - 0.05f}));
            s.drops.back().haveFrom = true, s.drops.back().from = {0.05f, 1.5f, 0.85f};
        }
        s.drops.push_back(At(standing, {0.25f, 1.45f, 0.35f}, {0.0f, 3.0f, 8.0f}));
        s.drops.push_back(At(standing, {0.25f, 1.30f, 0.40f}, {0.0f, 3.5f, 9.0f}));
        s.there = [](V m) { return m.y < 0.12f && m.z > 0.75f; };
        Play(s);
        Scene c{"s11", "crouched behind a wall, thrown up over it", open};
        c.world.boxes.push_back(MakeBox({0.0f, 0.6f, 0.7f}, {3.0f, 0.6f, 0.15f}));
        c.drops.push_back(At(crouched, {0.2f, 1.35f, 0.35f}, {0.0f, 4.0f, 8.0f}));
        c.there = [](V m) { return m.y < 0.12f && m.z > 0.8f; };
        Play(c);
        c.name = "s12", c.what = "thrown low into the wall: stays on his side";
        c.drops = {At(crouched, {0.2f, 0.8f, 0.35f}, {0.0f, 0.0f, 9.0f}), At(crouched, {0.2f, 0.6f, 0.45f}, {1.0f, -2.0f, 5.0f})};
        c.there = [](V m) { return m.y < 0.12f && m.z < 0.58f; };
        Play(c);
    }
    {
        // The desk's front edge at z 0.4, its top 75 cm up: the hand comes from before it and from below, and is held there.
        Scene s{"s13", "crouched, the hand under a desk's top from its front: what it lets go of falls to the floor", open};
        s.world.boxes.push_back(MakeBox({0.0f, 0.735f, 0.8f}, {0.7f, 0.015f, 0.4f}));
        for (float high : {0.60f, 0.50f})
            for (float ahead : {0.85f, 1.0f}) {
                s.drops.push_back(At(crouched, {0.05f, high, ahead}));
                s.drops.back().haveFrom = true, s.drops.back().from = {0.05f, high - 0.05f, 0.2f}, s.drops.back().held = 1.5f;
            }
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f; };
        Play(s);
        s.name = "s14", s.what = "... and held there, but pushed through its top from above: on it";
        for (Drop& d : s.drops)
            d.from = {0.05f, 0.95f, d.hand.z};
        s.there = [](V m) { return m.y > 0.75f && m.y < 0.87f; };
        Play(s);
        Scene c{"s15", "the hand over a shelf's lower board, another over it, from its front: on the lower one", open};
        c.world.boxes = {MakeBox({0, 0.5f, 0.75f}, {0.6f, 0.01f, 0.2f}), MakeBox({0, 0.9f, 0.75f}, {0.6f, 0.01f, 0.2f}), MakeBox({0, 1.25f, 1.05f}, {2.0f, 1.25f, 0.1f})};
        for (float ahead : {0.68f, 0.75f}) {
            c.drops.push_back(At(standing, {0.05f, 0.70f, ahead}, {}, 0.0f, 1.5f));
            c.drops.back().haveFrom = true, c.drops.back().from = {0.05f, 0.70f, 0.3f}, c.drops.back().held = 1.5f;
        }
        c.there = [](V m) { return m.y > 0.51f && m.y < 0.63f; };
        Play(c);
    }
}

void Falls() {
    const World open;
    {
        Scene s{"f1", "let go of in the open, dropped and thrown", open};
        for (float high : {0.4f, 1.1f, 1.8f})
            for (float speed : {0.0f, 3.0f, 8.0f})
                s.drops.push_back(At(standing, {0.2f, high, 0.4f}, {0.3f * speed, -0.3f * speed, speed}));
        s.drops.push_back(At(standing, {0.2f, 1.4f, 0.4f}, {0.0f, -8.0f, 1.0f}));
        s.there = [](V m) { return m.y < 0.12f; };
        Play(s);
    }
    {
        Scene s{"f2", "over a crate's edge: on it or beside it", Crate()};
        for (int i = 0; i < 9; ++i)
            s.drops.push_back(At(standing, {0.05f, 1.25f, 0.22f + 0.02f * static_cast<float>(i)}, {}, 0.3f * static_cast<float>(i), 1.3f));
        s.there = [](V m) { return m.y < 0.2f || m.y > 0.97f; };
        s.seconds = 5.0f;
        Play(s);
    }
    {
        Scene s{"f3", "down a flight of stairs", open};
        for (int i = 0; i < 6; ++i) {
            const float n = static_cast<float>(i);
            s.world.boxes.push_back(MakeBox({0.0f, 0.09f * (n + 1.0f), 0.94f + 0.28f * n}, {1.0f, 0.09f * (n + 1.0f), 0.14f}));
            s.drops.push_back(At({0.0f, 2.6f, 2.6f}, {0.1f, 1.7f, 2.2f - 0.11f * n}, {0.0f, 0.0f, -0.6f * n}, 0.5f * n));
        }
        s.there = [](V m) { return m.y > 0.0f; };
        s.seconds = 6.0f;
        Play(s);
    }
    {
        Scene s{"f4", "onto a car's bonnet, and into it", open};
        s.world.boxes.push_back(MakeBox({0.0f, 0.7f, 1.1f}, {0.8f, 0.2f, 0.6f}, 0.0f, 0.14f));
        for (float x : {-0.4f, 0.0f, 0.3f})
            for (float high : {1.4f, 1.0f, 0.80f, 0.70f})
                s.drops.push_back(At(standing, {x, high, 0.9f}, {}, x * 3.0f, 1.4f));
        s.there = [](V m) { return m.y > 0.6f || m.y < 0.12f; };
        s.seconds = 5.0f;
        Play(s);
    }
    {
        Scene s{"f5", "onto sandbags", open};
        for (int row = 0; row < 3; ++row)
            for (int i = -2; i <= 2; ++i) {
                const float n = static_cast<float>(i), up = static_cast<float>(row);
                s.world.boxes.push_back(MakeBox({0.45f * n + (row & 1 ? 0.2f : 0.0f), 0.08f + 0.16f * up, 0.9f + 0.03f * up}, {0.21f, 0.08f, 0.15f}, 0.1f * n,
                                                0.08f * (row & 1 ? n : -n)));
            }
        for (int i = 0; i < 6; ++i) {
            const float n = static_cast<float>(i);
            s.drops.push_back(At(crouched, {-0.5f + 0.2f * n, 0.8f - 0.09f * n, 0.9f}, {}, 0.6f * n));
        }
        s.there = [](V m) { return m.y > 0.0f; };
        s.seconds = 5.0f;
        Play(s);
    }
    {
        Scene s{"f6", "onto a shelf, a board over it and a wall behind it", open};
        s.world.boxes = {MakeBox({0, 1.0f, 0.75f}, {0.6f, 0.01f, 0.15f}), MakeBox({0, 1.4f, 0.75f}, {0.6f, 0.01f, 0.15f}), MakeBox({0, 1.25f, 1.0f}, {2.0f, 1.25f, 0.1f})};
        for (float ahead : {0.70f, 0.75f, 0.80f})
            for (float high : {1.1f, 1.2f, 0.97f})
                s.drops.push_back(At({0.0f, 1.25f, 0.0f}, {0.1f, high, ahead}, {}, 0.0f, 1.5f));
        s.there = [](V m) { return (m.y > 1.0f && m.y < 1.2f) || m.y < 0.12f; };
        Play(s);
    }
    {
        Scene s{"f7", "thrown down at a floor 2 cm thick, 4 m of air under it", open};
        s.world.ground = -4.0f;
        s.world.boxes.push_back(MakeBox({0.0f, -0.01f, 0.0f}, {15.0f, 0.01f, 15.0f}));
        for (float speed : {2.0f, 5.0f, 8.0f, 12.0f})
            for (float ahead : {0.0f, 3.0f})
                s.drops.push_back(At(standing, {0.1f, 1.2f, 0.4f}, {0.0f, -speed, ahead}));
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f; };
        Play(s);
    }
    {
        Scene s{"f8", "thrown at a wall 10 cm thick, from near and far", open};
        s.world.boxes.push_back(MakeBox({0.0f, 1.5f, 1.55f}, {10.0f, 1.5f, 0.05f}));
        for (float speed : {3.0f, 6.0f, 9.0f, 14.0f})
            for (float from : {0.4f, 1.2f, 1.42f})
                s.drops.push_back(At(standing, {0.1f, 1.3f, from}, {speed * 0.4f, speed * 0.1f, speed}));
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.25f && m.z < 1.5f; };
        Play(s);
    }
    {
        Scene s{"f9", "a crate broken away under one lying on it", Crate()};
        s.drops.push_back(At(standing, {0.05f, 1.3f, 0.75f}));
        s.drops.push_back(At(standing, {0.05f, 0.8f, 0.75f}));
        s.each = [](Game& g, float time) { g.world.boxes[0].gone = time > 2.5f; };
        s.seconds = 5.0f;
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f; };
        Play(s);
        s.name = "f10", s.what = "a car driven away under one lying on it";
        s.each = [](Game& g, float time) { g.world.boxes[0].velocity = time > 2.5f ? V{4.0f, 0.0f, 0.0f} : V{}; };
        Play(s);
    }
    {
        Scene s{"f11", "a gun: let go of, under the floor lying prone, into a crate, thrown at a wall", Crate()};
        const gunbodies::Body* ak = gunbodies::For("ak74");
        Check(ak && ak->spec, "f11 the AK's body is there");
        s.world.boxes.push_back(MakeBox({0.0f, 1.5f, -1.5f}, {10.0f, 1.5f, 0.1f}));
        s.drops = {At(standing, {0.6f, 1.2f, -0.2f}, {}, 0.0f, 0.0f), At({1.6f, 0.3f, 0.0f}, {1.6f, -0.2f, 0.5f}, {}, 0.3f, 0.1f), At(standing, {0.05f, 0.85f, 0.8f}, {}, 0.8f, 0.0f),
                   At(standing, {0.3f, 1.3f, -0.6f}, {0.0f, 0.5f, -5.0f}, 0.0f, 0.0f)};
        for (Drop& d : s.drops)
            d.spec = ak ? ak->spec : nullptr;
        s.there = [](V m) { return m.y > -0.05f && m.z > -1.4f; };
        s.seconds = 5.0f;
        Play(s);
    }
}

// The owner, 2026-12-22 01:54: "Sandbags, shelves, counters, containers, boxes, cars.. man ALL OF IT". Each with the shapes it has in the game's files:
// let go of over it, by a hand pushed into it, and thrown at it.
Box Shaped(Box b, int shapes, int prop = 0, bool group = false) {
    b.shapes = shapes, b.prop = prop, b.group = group;
    return b;
}
void Coarse() {
    const World open;
    for (const bool group : {false, true}) {
        const char* const how = group ? ", one of the level's groups" : "";
        char what[6][160];
        const auto say = [&](int i, const char* text) { std::snprintf(what[i], sizeof(what[i]), "%s%s", text, how); return what[i]; };
        {
            Scene s{"c1", say(0, "sandbags in a wall (sandbags_wall_straight, the coarse shape alone): over it, a hand in it, thrown at it"), open};
            for (int row = 0; row < 3; ++row)
                for (int i = -2; i <= 2; ++i)
                    s.world.boxes.push_back(Shaped(MakeBox({0.45f * static_cast<float>(i) + (row & 1 ? 0.2f : 0.0f), 0.15f + 0.30f * static_cast<float>(row), 0.9f}, {0.215f, 0.15f, 0.2f}, 0.03f * static_cast<float>(i)),
                                                   2, 1, group));
            s.drops = {At(standing, {0.1f, 1.15f, 0.9f}), At(standing, {0.1f, 0.8f, 0.88f}), At(crouched, {0.1f, 0.6f, 0.85f}), At(standing, {0.0f, 1.2f, 0.35f}, {0.0f, 0.0f, 5.0f}),
                       At(prone, {0.1f, 0.2f, 0.8f})};
            s.there = [](V m) { return m.y > 0.0f && (m.y > 0.89f || m.z < 0.75f || m.z > 1.05f); };
            s.seconds = 5.0f;
            Play(s);
        }
        {
            Scene s{"c2", say(1, "a metal shelf (metalshelf_01, the coarse shape alone): on its boards"), open};
            for (float high : {0.4f, 0.9f, 1.4f})
                s.world.boxes.push_back(Shaped(MakeBox({0.0f, high, 0.8f}, {0.6f, 0.015f, 0.22f}), 2, 2, group));
            s.world.boxes.push_back(MakeBox({0.0f, 1.5f, 1.15f}, {3.0f, 1.5f, 0.1f}));  // (the wall it stands at: both shapes)
            for (float high : {1.05f, 0.95f, 0.85f})
                s.drops.push_back(At({0.0f, 1.25f, 0.0f}, {0.1f, high, 0.78f}, {}, 0.0f, 1.5f));
            s.there = [](V m) { return m.y > 0.915f && m.y < 1.05f; };
            Play(s);
        }
        {
            Scene s{"c9", "a single sandbag, 14 cm thick, on the ground and on a pavement of the same group (sandbags_single, the coarse shape alone): on it", open};
            s.world.boxes.push_back(Shaped(MakeBox({-0.4f, 0.07f, 0.6f}, {0.26f, 0.07f, 0.20f}, 0.3f), 2, 0, group));
            s.world.boxes.push_back(Shaped(MakeBox({0.7f, 0.08f, 0.7f}, {0.6f, 0.08f, 1.5f}), 3, 0, group));
            s.world.boxes.push_back(Shaped(MakeBox({0.7f, 0.23f, 0.6f}, {0.26f, 0.07f, 0.20f}, -0.2f), 2, 0, group));
            s.drops = {At(standing, {-0.4f, 0.4f, 0.6f}), At(standing, {-0.4f, 0.08f, 0.6f}), At(standing, {0.7f, 0.6f, 0.6f}), At(prone, {-0.4f, 0.05f, 0.58f}), At(crouched, {0.7f, 0.22f, 0.6f})};
            s.there = [](V m) { return m.x < 0.05f ? m.y > 0.14f && m.y < 0.27f : m.y > 0.30f && m.y < 0.43f; };
            Play(s);
        }
        {
            Scene s{"c3", say(2, "a counter (me_cafewallcounter_01, the coarse shape alone): on its top, or before it"), open};
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.5f, 0.9f}, {1.2f, 0.5f, 0.3f}), 2, 0, group));
            s.drops = {At(standing, {0.1f, 1.2f, 0.9f}), At(standing, {0.1f, 0.9f, 0.85f}), At(standing, {0.1f, 0.6f, 0.85f})};
            s.there = [](V m) { return (m.y > 1.0f && m.y < 1.12f) || (m.y < 0.12f && m.z < 0.6f); };  // (the last goes in by its front, 11 cm under its top)
            Play(s);
        }
        {
            Scene s{"c4", say(3, "a container's side, 2.4 m high (container_red, the coarse shape alone): before it"), open};
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 1.2f, 1.8f}, {3.0f, 1.2f, 1.2f}), 2, 0, group));
            s.drops = {At(standing, {0.1f, 1.0f, 0.75f}), At(standing, {0.1f, 1.3f, 0.70f}), At(standing, {0.0f, 1.3f, 0.35f}, {0.0f, 1.0f, 7.0f}), At(prone, {0.1f, 0.25f, 0.7f}),
                       At(standing, {0.0f, 0.5f, 0.3f}, {0.0f, 0.0f, 4.0f})};
            s.there = [](V m) { return m.y > 0.0f && m.y < 0.25f && m.z < 0.6f; };
            Play(s);
        }
        {
            Scene s{"c5", say(4, "cardboard boxes (cardboardbox_01, the coarse shape alone), on the ground and on a desk"), open};
            s.world.boxes.push_back(Shaped(MakeBox({-0.4f, 0.2f, 0.7f}, {0.25f, 0.2f, 0.2f}, 0.3f), 2, 0, group));
            s.world.boxes.push_back(MakeBox({0.7f, 0.735f, 0.7f}, {0.5f, 0.015f, 0.4f}));
            s.world.boxes.push_back(Shaped(MakeBox({0.7f, 0.95f, 0.7f}, {0.25f, 0.2f, 0.2f}, 0.1f), 2, 0, group));
            s.drops = {At(standing, {-0.4f, 0.6f, 0.7f}), At(standing, {-0.4f, 0.3f, 0.7f}), At(standing, {0.7f, 1.3f, 0.7f}), At(standing, {0.7f, 1.05f, 0.7f}), At(crouched, {-0.4f, 0.35f, 0.65f})};
            s.there = [](V m) { return m.x < 0.15f ? m.y > 0.4f && m.y < 0.52f : m.y > 1.15f && m.y < 1.27f; };
            Play(s);
        }
        {
            // A car parked: its body as bullets hit it, and one hull round it all, half a metre over its bonnet.
            Scene s{"c6", say(5, "a car (both shapes, the coarse one a hull well off its bonnet): on the drawn bonnet, not on the hull"), open};
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.55f, 1.2f}, {0.85f, 0.35f, 0.7f}), 1, 6, group));
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.95f, 2.6f}, {0.8f, 0.45f, 0.8f}), 1, 6, group));
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.8f, 1.95f}, {0.9f, 0.6f, 1.5f}), 2, 6, group));
            s.world.boxes.back().ghost = true;
            s.drops = {At(standing, {0.1f, 1.5f, 1.0f}), At(standing, {0.1f, 1.1f, 0.9f}), At(standing, {0.1f, 0.75f, 0.85f}), At(standing, {0.0f, 1.45f, 0.35f}, {0.0f, 1.0f, 4.0f})};
            s.there = [](V m) { return (m.y > 0.9f && m.y < 1.05f && m.z < 1.85f) || (m.y < 0.12f && m.z < 0.5f); };
            Play(s);
        }
    }
    {
        Scene s{"c7", "stairs as they're drawn with a coarse ramp over them: on the steps", open};
        for (int i = 0; i < 6; ++i) {
            const float n = static_cast<float>(i);
            s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.09f * (n + 1.0f), 0.94f + 0.28f * n}, {1.0f, 0.09f * (n + 1.0f), 0.14f}), 1, 7));
            s.drops.push_back(At({0.0f, 2.6f, 2.6f}, {0.1f, 1.7f, 2.2f - 0.11f * n}, {}, 0.5f * n));
        }
        s.world.boxes.push_back(Shaped(MakeBox({0.0f, 0.60f, 1.65f}, {1.0f, 0.02f, 1.1f}, 0.0f, -0.57f), 2, 7));
        s.world.boxes.back().ghost = true;
        s.there = [](V m) { return m.y > 0.0f; };
        s.seconds = 6.0f;
        Play(s);
    }
    {
        Scene s{"c8", "an unseen wall of the level's, 3 m high: thrown through it, let go of beyond it", open};
        s.world.boxes.push_back(Shaped(MakeBox({0.0f, 1.5f, 0.8f}, {5.0f, 1.5f, 0.1f}), 2));
        s.world.boxes.back().drawn = false, s.world.boxes.back().ghost = true;
        s.drops = {At(standing, {0.1f, 1.3f, 0.4f}, {0.0f, 1.0f, 6.0f}), At(standing, {0.1f, 1.0f, 1.0f}, {0.0f, 0.0f, 1.0f})};
        s.there = [](V m) { return m.y > 0.0f && m.y < 0.12f && m.z > 0.9f; };
        Play(s);
        // Nor its top: nothing drawn there.
        Scene low{"c11", "an unseen block of the level's, 1 m, 40 cm and 3 m high: dropped over it, thrown at it, lobbed onto it: on the ground", open};
        low.there = [](V m) { return m.y > 0.0f && m.y < 0.12f; };
        for (float high : {1.0f, 0.4f, 3.0f}) {
            low.world.boxes = {Shaped(MakeBox({0.0f, 0.5f * high, 0.8f}, {2.0f, 0.5f * high, 0.4f}), 2)};
            low.world.boxes.back().drawn = false, low.world.boxes.back().ghost = true;
            low.drops = high > 2.0f ? std::vector<Drop>{At(standing, {0.1f, 1.3f, 0.35f}, {0.0f, 7.0f, 0.4f})}
                                    : std::vector<Drop>{At(standing, {0.1f, high + 0.3f, 0.7f}), At(standing, {0.1f, 0.5f * high, 0.7f}), At(standing, {0.1f, 1.0f, 0.3f}, {0.0f, -2.0f, 4.0f})};
            Play(low);
        }
        for (const bool group : {false, true}) {
            s.name = "c10", s.what = group ? "... the same, the house one of a group" : "a window in a house's wall, 1.2 m wide, filled in its coarse shape: thrown out of it";
            s.world.boxes = {Shaped(MakeBox({0.0f, 0.45f, 0.8f}, {4.0f, 0.45f, 0.1f}), 1, 8, group), Shaped(MakeBox({0.0f, 2.55f, 0.8f}, {4.0f, 0.45f, 0.1f}), 1, 8, group),
                             Shaped(MakeBox({-2.3f, 1.5f, 0.8f}, {1.7f, 0.6f, 0.1f}), 1, 8, group), Shaped(MakeBox({2.3f, 1.5f, 0.8f}, {1.7f, 0.6f, 0.1f}), 1, 8, group),
                             Shaped(MakeBox({0.0f, 1.5f, 0.8f}, {4.0f, 1.5f, 0.1f}), 2, 8, group)};
            s.world.boxes.back().ghost = true;
            s.drops = {At(standing, {0.1f, 1.5f, 0.4f}, {0.0f, 1.5f, 6.0f}), At(standing, {0.0f, 1.3f, 1.05f}, {0.0f, 0.0f, 1.0f})};
            Play(s);
        }
    }
}

void Several() {
    std::vector<V> all;
    const Outcome o = RunOne(Crate(), At(standing, {0.05f, 0.85f, 0.8f}), {}, 6.0f, {}, 8, &all);
    float nearest = 1e9f;
    int on = 0;
    for (size_t i = 0; i < all.size(); ++i) {
        on += all[i].y > 1.0f || (all[i].y > 0.0f && all[i].y < 0.12f);
        for (size_t j = i + 1; j < all.size(); ++j)
            nearest = std::min(nearest, landing::Len(all[i] - all[j]));
    }
    Check(all.size() == 8 && on == 8 && nearest > 0.015f && o.middleDeep < 0.0f, "f12 eight let go of at one place in a crate: %d lying on it or beside it, the nearest two %.1f cm apart",
          on, nearest * 100.0f);
}

// A long burst's casings beside a wall, prone.
void Casings() {
    const loose::Spec* spec = loose::SpecFor("556");
    World w;
    w.boxes.push_back(MakeBox({0.7f, 1.5f, 0.0f}, {0.1f, 1.5f, 5.0f}));
    static landing::Stepper stepper;
    for (float fps : {40.0f, 72.0f, 120.0f})
        for (int late : {1, 6}) {
            stepper.Clear();
            loose::Clear();
            Game game;
            game.world = w, game.late = late, game.lost = 0.1f, game.fps = fps;
            const landing::Rays rays = game.Rays();
            int under = 0, count = 0;
            double micros = 0.0, most = 0.0;
            const int frames = static_cast<int>(8.0f * fps);
            float next = 0.0f;
            for (int i = 0; i < frames; ++i) {
                loose::Frame f;
                f.dt = 1.0f / fps;
                f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
                f.eye[1] = 0.3f, f.look[2] = 1.0f;
                f.floor = [](void*, const float*, loose::Plane*, int) { return 0; };
                game.Frame();
                const float time = static_cast<float>(i) / fps;
                while (time < 6.0f && next <= time) {
                    next += 1.0f / 13.0f;
                    const float bone[12] = {1, 0, 0, 0.12f, 0, 1, 0, 0.28f, 0, 0, 1, 0.3f};
                    const float velocity[3] = {2.6f, 1.2f, 0.3f * std::sin(time * 9.0f)}, axis[3] = {0, 1, 0};
                    loose::Flick(*spec, 2, bone, 0, velocity, axis, 20.0f, f);
                }
                const float eye[3] = {0.0f, 0.3f, 0.0f};
                const auto begun = std::chrono::steady_clock::now();
                stepper.Before(f, eye, eye, rays, &Game::Floor, &game);
                const loose::Result& r = loose::Step(f);
                stepper.After(f, rays);
                const double took = std::chrono::duration<double, std::micro>(std::chrono::steady_clock::now() - begun).count();
                micros += took, most = std::max(most, took);
                if (i == frames - 1)
                    for (int p = 0; p < r.poses; ++p) {
                        const V at{r.pose[p].bone[3], r.pose[p].bone[7], r.pose[p].bone[11]};
                        ++count;
                        under += at.y < -0.005f || at.x > 0.6f;
                    }
            }
            Check(count > 60 && under == 0,
                  "f13 a burst's casings beside a wall lying prone, %.0f fps, %d late: %d lying, %d under the ground or through the wall; %u rays (%.1f a frame), %.0f us a frame, %.0f at most",
                  fps, late, count, under, game.asked, static_cast<float>(game.asked) / static_cast<float>(frames), micros / frames, most);
        }
}

// How soon one falls on, once what it lies on is gone: the ray of its ground remembered for 20 s, as the game's of a mesh is.
void Gone() {
    int runs = 0, bad = 0;
    float most = 0.0f;
    for (float fps : {40.0f, 60.0f, 72.0f, 90.0f, 120.0f})
        for (int late : {1, 2})
            for (float turn : {0.0f, 0.7f, 1.4f}) {
                Drop d = At(standing, {0.05f, 1.2f, 0.75f}, {}, turn);
                d.below = 0.95f;
                const Outcome o = RunOne(Crate(), d, {fps, late, 0.0f, 0}, 8.0f, [](Game& g, float time) { g.world.boxes[0].gone = time > 4.0f; });
                ++runs, bad += !(o.belowAt > 4.0f && o.belowAt < 4.75f), most = std::max(most, o.belowAt - 4.0f);
            }
    Check(bad == 0, "f14 a crate shot away under one lying: it's 5 cm lower within %.2f s (%d of %d runs over 0.75 s, or before)", most, bad, runs);
}

// "landing" written into weapon.txt while things lie and fall: one frame kept from frame to frame, as hands.cpp keeps it (src/landingrun.cpp's own calls).
void Switched() {
    static landing::Stepper stepper;
    for (float fps : {40.0f, 72.0f, 120.0f}) {
        stepper.Clear();
        loose::Clear();
        Game game;
        game.world = Crate(), game.fps = fps;
        const landing::Rays rays = game.Rays();
        loose::Frame f;  // (kept)
        f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
        f.eye[1] = 1.0f, f.look[2] = 1.0f;
        const float eye[3] = {0.0f, 1.0f, 0.0f};
        float lowest = 1e9f, moved = 0.0f;
        V behind;
        int ids[3] = {}, lying = 0;
        const auto drop = [&](V at) {
            const float bone[12] = {1, 0, 0, at.x, 0, 1, 0, at.y, 0, 0, 1, at.z}, still[3] = {}, axis[3] = {1, 0, 0};
            return loose::Flick(*loose::SpecFor("ak74"), 1, bone, 5, still, axis, 0.5f, f);
        };
        const int frames = static_cast<int>(9.0f * fps);
        for (int i = 0; i < frames; ++i) {
            const float time = static_cast<float>(i) / fps;
            f.dt = 1.0f / fps;
            f.floorUser = &game;
            f.floor = [](void* me, const float* at, loose::Plane* planes, int) {
                const landing::Floor floor = Game::Floor(me, landing::Load(at), 0.0f);
                if (floor.n < 1)
                    return floor.n;
                planes[0] = loose::Plane{};
                landing::Store(floor.point, planes[0].point), landing::Store(floor.normal, planes[0].normal);
                planes[0].firm = floor.firm;
                return 1;
            };
            game.Frame();
            const bool on = time < 1.5f || time > 5.0f;
            if (!ids[0] && time > 0.1f)
                ids[0] = drop({0.9f, 1.1f, 0.4f});   // (landing on: in the open)
            if (!ids[1] && time > 1.6f)
                ids[1] = drop({-0.9f, 1.1f, 0.4f});  // (turned off: the same)
            if (!ids[2] && time > 1.7f)
                ids[2] = drop({0.0f, 0.4f, 1.8f});   // (... and one behind the crate, out of the eye's sight when it's turned on again)
            if (stepper.Switch(on, f))
                stepper.Before(f, eye, eye, rays, &Game::Floor, &game);
            const loose::Result& r = loose::Step(f);
            if (f.about)
                stepper.After(f, rays);
            lying = 0;
            static loose::Mover movers[loose::kAll];
            const int n = loose::Movers(f, movers, loose::kAll);
            (void)r;
            for (int p = 0; p < n; ++p) {
                const V at = landing::Load(movers[p].middle);
                lowest = std::min(lowest, at.y);
                lying += movers[p].resting;
                if (movers[p].id == ids[2]) {
                    if (time > 4.8f && time < 5.0f)
                        behind = at;
                    if (time > 5.0f)
                        moved = std::max(moved, landing::Len(at - behind));
                }
            }
        }
        Check(lying == 3 && lowest > 0.0f && moved < 0.02f,
              "k1 \"landing\" 1, 0, 1 as it runs, %.0f fps: %d of 3 lying, the lowest any was %.2f m, one behind a crate moved %.1f cm as it came on again", fps, lying, lowest, moved * 100.0f);
    }
}

// No rays to be had: turned off, left off for the session, or resting 5 s after a fault. From the first frame the feet hold what's let go of.
void RaysGone() {
    static landing::Stepper stepper;
    for (const bool back : {false, true})
        for (float from : {0.25f, -0.20f}) {
            stepper.Clear();
            loose::Clear();
            Game game;
            game.dead = true;
            const landing::Rays rays = game.Rays();
            float y = -9.0f, lowest = 1e9f, moved = 0.0f;
            V rest;
            for (int i = 0; i < 600; ++i) {
                loose::Frame f;
                f.dt = 1.0f / 72.0f;
                f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
                f.eye[1] = 0.3f, f.look[2] = 1.0f;
                f.floor = [](void*, const float*, loose::Plane*, int) { return 0; };
                game.dead = !back || i < 360;
                game.Frame();
                if (i == 2) {
                    const float bone[12] = {1, 0, 0, 0.1f, 0, 0.27f, -0.96f, from, 0, 0.96f, 0.27f, 0.4f}, still[3] = {}, axis[3] = {1, 0, 0};
                    loose::Flick(*loose::SpecFor("ak74"), 1, bone, 5, still, axis, 0.5f, f);
                }
                const float eye[3] = {0.0f, 0.3f, 0.0f};
                stepper.Before(f, eye, eye, rays, &Game::Floor, &game);
                const loose::Result& r = loose::Step(f);
                stepper.After(f, rays);
                if (!r.poses)
                    continue;
                static loose::Mover movers[loose::kAll];
                if (!loose::Movers(f, movers, loose::kAll))
                    continue;
                const V at = landing::Load(movers[0].middle);
                y = at.y;
                if (i > 3)
                    lowest = std::min(lowest, at.y);
                if (i == 355)
                    rest = at;
                if (i > 355)
                    moved = std::max(moved, landing::Len(at - rest));
            }
            Check(lowest > 0.0f && y > 0.0f && y < 0.12f && moved < 0.02f,
                  "n2 lying prone with no rays%s, let go of %.2f m %s the floor: never lower than %.2f m, lies at %.2f, moved %.1f cm after", back ? " for the first 5 s" : "", std::fabs(from),
                  from > 0.0f ? "over" : "under", lowest, y, moved * 100.0f);
        }
}

// No rays at all (off, a level whose world isn't found): the feet hold it, as before.
void NoRays() {
    static landing::Stepper stepper;
    stepper.Clear();
    loose::Clear();
    Game game;
    game.dead = true;
    const landing::Rays rays = game.Rays();
    float y = -9.0f;
    for (int i = 0; i < 300; ++i) {
        loose::Frame f;
        f.dt = 1.0f / 72.0f;
        f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
        f.eye[1] = 1.6f, f.look[2] = 1.0f;
        f.floor = [](void*, const float*, loose::Plane*, int) { return 0; };
        game.Frame();
        if (i == 2) {
            const float bone[12] = {1, 0, 0, 0.1f, 0, 1, 0, 1.1f, 0, 0, 1, 0.4f}, still[3] = {}, axis[3] = {1, 0, 0};
            loose::Flick(*loose::SpecFor("ak74"), 1, bone, 5, still, axis, 0.5f, f);
        }
        const float eye[3] = {0.0f, 1.6f, 0.0f};
        stepper.Before(f, eye, eye, rays, &Game::Floor, &game);
        const loose::Result& r = loose::Step(f);
        stepper.After(f, rays);
        if (r.poses)
            y = r.pose[0].bone[7];
    }
    Check(y > -0.05f && y < 0.3f, "n1 no ray ever answered: it lies at the soldier's feet's height (its bone at y %.2f)", y);
}

void HowSoon() {
    const World open;
    int runs = 0, atOnce = 0, most = 0;
    for (float fps : {40.0f, 60.0f, 72.0f, 90.0f, 120.0f})
        for (int late : {1, 2})
            for (float under : {0.05f, 0.15f, 0.30f}) {
                const Outcome o = RunOne(open, At(prone, {0.1f, -under, 0.5f}), {fps, late, 0.0f, 0}, 2.0f);
                ++runs, atOnce += o.hiddenFrames == 0, most = std::max(most, o.hiddenFrames);
            }
    Check(atOnce == runs, "t1 lying prone, let go of under the ground: on it the very frame it's let go of in %d of %d (the most frames under it: %d)", atOnce, runs, most);
    // A hand going into the ground at 3 m/s and letting go there at once.
    runs = atOnce = most = 0;
    float jump = 0.0f;
    for (float fps : {40.0f, 60.0f, 72.0f, 90.0f, 120.0f})
        for (int late : {1, 2}) {
            Drop d = At(prone, {0.1f, -0.25f, 0.5f});
            d.haveFrom = true, d.from = {0.1f, 0.8f, 0.5f};
            const Outcome o = RunOne(open, d, {fps, late, 0.0f, 0}, 2.0f);
            ++runs, atOnce += o.hiddenFrames == 0, most = std::max(most, o.hiddenFrames), jump = std::max(jump, o.jump);
        }
    Check(most <= 6, "t2 a hand going into the ground at 3 m/s as it lets go: at once in %d of %d, the most frames under it %d, the furthest it's drawn in one frame after that %.1f cm", atOnce,
          runs, most, jump * 100.0f);
    Drop d = At(standing, {0.05f, 0.8f, 0.8f});
    d.trusted = true;
    const Outcome o = RunOne(Crate(), d, {}, 0.05f);
    Check(o.put == 0 && o.known == 0, "t3 one laid back where it lay before (a scene's gun) isn't moved");
}
// The drop grid in a yard: a crate, a wall, a desk, a car, a fence, a rail; the soldier standing, crouched, prone.
struct GridRun {
    Game* game;
    loose::Frame* frame;
    std::vector<std::string> said;
};
void Grids() {
    World yard;
    yard.boxes = {MakeBox({0.0f, 0.5f, 1.3f}, {0.5f, 0.5f, 0.5f}, 0.2f),   MakeBox({0.0f, 1.5f, -2.0f}, {4.0f, 1.5f, 0.1f}),
                  MakeBox({1.4f, 0.735f, 0.3f}, {0.4f, 0.015f, 0.7f}),     MakeBox({-1.7f, 0.7f, 0.4f}, {0.6f, 0.2f, 1.0f}, 0.0f, 0.1f),
                  MakeBox({1.1f, 1.0f, -1.2f}, {0.8f, 1.0f, 0.005f}, 0.3f), MakeBox({0.0f, 0.05f, 2.4f}, {1.0f, 0.05f, 0.3f})};
    World deck;  // a floor of boards 3 m over the ground
    deck.ground = -3.0f;
    deck.boxes = {MakeBox({0.0f, -0.01f, 0.0f}, {6.0f, 0.01f, 6.0f}), MakeBox({0.6f, 0.4f, 0.9f}, {0.3f, 0.4f, 0.3f})};
    static landing::Stepper stepper;
    static landing::Grid grid;
    static const landing::Grid::Hooks hooks{
        nullptr,
        [](void* me, V middle, V velocity, float turn, int) {
            loose::Frame& f = *static_cast<GridRun*>(me)->frame;
            const V at = middle - kAway;
            const float bone[12] = {std::cos(turn), 0, std::sin(turn), at.x, 0, 1, 0, at.y, -std::sin(turn), 0, std::cos(turn), at.z};
            const float place[3] = {at.x, at.y, at.z}, speed[3] = {velocity.x, velocity.y, velocity.z};
            const int id = loose::Place(*loose::SpecFor("ak74"), 1, bone, 5, f);
            return id && loose::LetGoAt(id, f, place, speed, 2.0f) ? id : 0;
        },
        [](void*, int id) { loose::Remove(id); },
        [](void* me, int id, V point, V normal) {
            const V at = point - kAway;
            const float on[3] = {at.x, at.y, at.z}, out[3] = {normal.x, normal.y, normal.z};
            return loose::Into(id, *static_cast<GridRun*>(me)->frame, on, out);
        },
        [](int) { return "a box"; },
        [](void* me, const char* line) { static_cast<GridRun*>(me)->said.push_back(line); }};
    // fallen: the world as the magazines feel it, another than the grid's rays see (the landing off).
    auto run = [&](const World& world, float eyeAt, const Setting& s, bool on, GridRun& told, const World* fallen = nullptr) {
        stepper.Clear();
        loose::Clear();
        Game game, felt;
        for (Game* g : {&game, &felt}) {
            g->world = g == &felt && fallen ? *fallen : world;
            g->world.inside = s.inside, g->late = s.late, g->lost = s.lost, g->fps = s.fps;
            for (Box& b : g->world.boxes)
                b.middle = b.middle + kAway;
            g->world.ground += kAway.y, g->feet = kAway.y - (g == &felt && fallen ? 100.0f : 0.0f);  // (... and no guess of his feet's puts one on the floor)
        }
        told.game = &game;
        landing::Grid::Hooks h = hooks;
        h.user = &told;
        const V eye = kAway + V{0.0f, eyeAt, 0.0f};
        grid.Begin(1, eye, kAway.y, {0.0f, 0.0f, 1.0f}, "standing");
        float seconds = 0.0f;
        for (int i = 0; i < static_cast<int>(40.0f * s.fps) && grid.Running(); ++i, seconds += 1.0f / s.fps) {
            loose::Frame f;
            f.dt = 1.0f / s.fps;
            f.roomToArms[0] = f.roomToArms[5] = f.roomToArms[10] = 1.0f;
            std::memcpy(f.origin, kOrigin, sizeof(kOrigin));
            f.eye[1] = eyeAt, f.look[2] = 1.0f;
            f.floorUser = fallen ? &felt : &game;
            f.floor = [](void* me, const float* at, loose::Plane* planes, int) {  // (the landing off: the ground under its middle, as before it)
                const landing::Floor floor = Game::Floor(me, landing::Load(at) + kAway, 0.0f);
                if (floor.n < 1)
                    return floor.n;
                planes[0] = loose::Plane{};
                landing::Store(floor.point - kAway, planes[0].point), landing::Store(floor.normal, planes[0].normal);
                planes[0].firm = floor.firm;
                return 1;
            };
            game.Frame();
            felt.Frame();
            told.frame = &f;
            const landing::Rays rays = game.Rays();
            static loose::Mover movers[loose::kMost];
            landing::Thing things[loose::kMost];
            const int n = loose::Movers(f, movers, loose::kMost);
            for (int k = 0; k < n; ++k) {
                things[k].id = movers[k].id, things[k].resting = movers[k].resting, things[k].half = movers[k].half;
                things[k].middle = landing::Load(movers[k].middle) + kAway;
                for (int e = 0; e < 2; ++e)
                    things[k].ends[e] = landing::Load(movers[k].ends[e]) + kAway;
            }
            grid.Step(h, rays, things, n, f.dt);
            const float at[3] = {eye.x, eye.y, eye.z};
            if (on)
                stepper.Before(f, at, at, rays, &Game::Floor, &game);
            loose::Step(f);
            if (on)
                stepper.After(f, rays);
        }
        return seconds;
    };
    int runs = 0, wrong = 0, lying = 0, fellOff = 0, letOff = 0;
    float longest = 0.0f;
    std::string first;
    for (const World* world : {&yard, &deck})
        for (float eye : {1.6f, 1.0f, 0.3f})
            for (float fps : {40.0f, 72.0f, 120.0f})
                for (int late : {1, 3})
                    for (int inside : {0, 1, 2}) {
                        GridRun told{};
                        longest = std::max(longest, run(*world, eye, {fps, late, 0.1f, inside}, true, told));
                        const landing::Grid::Totals& t = grid.totals();
                        ++runs, lying += t.lying;
                        if (t.let != 24 || t.lying != 24 || t.deepest > 0.01f) {
                            ++wrong;
                            for (const std::string& line : told.said)
                                if (first.empty() || g_only)
                                    first += "\n    " + line;
                        }
                        if (fps == 72.0f && late == 1) {
                            GridRun off{};
                            run(*world, eye, {fps, late, 0.0f, inside}, false, off);
                            const landing::Grid::Totals& o = grid.totals();
                            fellOff += o.fell + o.inside, letOff += o.let;
                            if (inside == 0 && world == &yard && eye < 0.5f && !told.said.empty())
                                for (const std::string& line : told.said)
                                    std::printf("     %s\n", line.c_str());
                        }
                    }
    Check(wrong == 0, "g1 the drop grid in a yard and on a deck, standing, crouched and prone: %d of %d lying on what is there, %d of %d grids wrong, %.0f s the longest%s%.600s", lying,
          runs * 24, wrong, runs, longest, first.empty() ? "" : "; the first:", first.c_str());
    Check(fellOff > letOff / 10, "g2 with the landing off (as before it) the same grids tell %d of %d fallen through or inside something", fellOff, letOff);
    // Every magazine on the ground under a floor 2 cm thick: none may be told as lying.
    for (float gap : {0.07f, 0.12f, 0.16f, 0.27f, 0.45f, 0.90f}) {
        World floor, under;
        floor.ground = under.ground = -gap;
        floor.boxes = {MakeBox({0.0f, -0.01f, 0.0f}, {15.0f, 0.01f, 15.0f})};
        int let = 0, lay = 0, fell = 0;
        std::string line;
        for (float eye : {1.6f, 1.0f, 0.3f})
            for (int inside : {0, 1, 2}) {
                GridRun told{};
                run(floor, eye, {72.0f, 1, 0.0f, inside}, false, told, &under);
                const landing::Grid::Totals& t = grid.totals();
                let += t.let, lay += t.lying, fell += t.fell + t.inside;
                if (t.lying && line.empty() && !told.said.empty())
                    line = told.said[told.said.size() > 1 ? told.said.size() - 2 : 0];
            }
        Check(let == 9 * 24 && lay == 0 && fell == let, "g3 every magazine %.0f cm under the top of a thin floor: %d let go of, %d told as fallen through, %d as lying%s%.300s", gap * 100.0f, let,
              fell, lay, line.empty() ? "" : "; ", line.c_str());
    }
    // Benches 30 cm high all round: those that go under one from its side lie there, and aren't told as fallen through it.
    World benches;
    for (int i = 0; i < 8; ++i) {
        const float a = 0.7854f * static_cast<float>(i);
        benches.boxes.push_back(MakeBox({1.5f * std::sin(a), 0.29f, 1.5f * std::cos(a)}, {0.35f, 0.01f, 0.25f}, a));
        benches.boxes.push_back(MakeBox({2.6f * std::sin(a), 0.5f, 2.6f * std::cos(a)}, {1.2f, 0.5f, 0.05f}, a));
    }
    int let = 0, lay = 0, below = 0;
    first.clear();
    for (float eye : {1.6f, 1.0f, 0.3f})
        for (float fps : {40.0f, 72.0f})
            for (int inside : {0, 1, 2}) {
                GridRun told{};
                run(benches, eye, {fps, 1, 0.0f, inside}, true, told);
                const landing::Grid::Totals& t = grid.totals();
                let += t.let, lay += t.lying, below += t.unseen;
                for (const std::string& line : told.said)
                    if (t.lying != 24 && (first.empty() || g_only))
                        first += "\n    " + line;
            }
    Check(lay == let && let == 18 * 24 && below > 0, "g4 among benches 30 cm high: %d of %d lying, %d of them behind or under something by an open way%.600s", lay, let, below, first.c_str());
}
}  // namespace

// The floor he walks on, its two shapes a little apart (coarseshape::Walked): the higher, coarse one is where things lie; a table's, a ramp's, one too far up, under or not told isn't.
void Street() {
    const auto at = [](float y, float up) {
        coarseshape::Hit h;
        h.hit = true, h.point[1] = y, h.normal[1] = up, h.entity = 7;
        return h;
    };
    const float feet = -0.144f, nan = std::nanf("");
    coarseshape::Hit none;
    Check(coarseshape::Walked(at(-0.164f, 1.0f), at(-0.144f, 1.0f), feet) && coarseshape::Walked(at(-0.164f, 0.98f), at(-0.130f, 0.99f), feet + 0.25f), "s1 the street outside Comrades' lobby: where he stands");
    Check(!coarseshape::Walked(at(0.80f, 1.0f), at(0.82f, 1.0f), feet) && !coarseshape::Walked(at(-0.164f, 1.0f), at(-0.144f, 0.93f), feet) && !coarseshape::Walked(at(-0.164f, 0.93f), at(-0.144f, 1.0f), feet),
          "s2 a table's box, a ramp over steps: the detail");
    Check(!coarseshape::Walked(at(-0.164f, 1.0f), at(-0.100f, 1.0f), feet) && !coarseshape::Walked(at(-0.164f, 1.0f), at(-0.161f, 1.0f), feet) && !coarseshape::Walked(at(-0.144f, 1.0f), at(-0.164f, 1.0f), feet),
          "s3 6 cm up, 3 mm, under it: the detail");
    Check(!coarseshape::Walked(at(-0.164f, 1.0f), at(-0.144f, 1.0f), nan) && !coarseshape::Walked(none, at(-0.144f, 1.0f), feet) && !coarseshape::Walked(at(-0.164f, 1.0f), none, feet), "s4 his feet's height not known, one of the two not met: the detail");
}

int main(int argc, char** argv) {
    if (argc > 1)
        g_only = argv[1];
    if (argc > 2)
        g_traced = std::atoi(argv[2]);
    if (!g_only)
        Words();
    Starts();
    Falls();
    Coarse();
    if (!g_only)
        Several(), Casings(), NoRays(), HowSoon(), Street();
    if (!g_only || !std::strcmp(g_only, "f14"))
        Gone();
    if (!g_only || !std::strcmp(g_only, "k1"))
        Switched();
    if (!g_only || !std::strcmp(g_only, "n2"))
        RaysGone();
    if (!g_only || !std::strcmp(g_only, "g1"))
        Grids();
    std::printf("%d checks, %d failed (%d runs)\n", g_checks, g_failures, g_runs);
    return g_failures;
}
