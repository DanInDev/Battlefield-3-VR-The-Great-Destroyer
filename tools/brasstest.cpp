// Each round's casing heard where it lands (src/brass.h), without the game: thrown by the guns' own numbers (casings::ShotStart, src/casings.cpp) into
// worlds made of boxes, answered by rays a frame or two late as the game's are. Where and when the first touch comes, from a gun held level, sideways, high,
// at a wall, over stairs, off a roof's edge; each ground's recording, level and pitch; how many sound in a burst and how loud together; the words; what a
// frame costs. The room is y up, metres: the gun points along -z (its frame x left, y up, z to its muzzle), so its right is +x.
// Usage: brasstest   The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <set>
#include <string>
#include <vector>

#include "../src/ammo.h"
#include "../src/brass.h"
#include "../src/brassrun.h"
#include "../src/casings.h"
#include "../src/ground.h"
#include "../src/input.h"
#include "../src/log.h"
#include "../src/loose.h"
#include "../src/recoilguns.h"
#include "../src/skin.h"
#include "../src/sounds.h"
#include "../src/soundtable.h"
#include "casingstubs.h"

namespace {

int g_failed = 0, g_checks = 0;
void Check(bool ok, const char* what) {
    ++g_checks;
    if (!ok) {
        ++g_failed;
        std::printf("FAIL: %s\n", what);
    }
}

// ---- A world of boxes and the game's rays of it: each answered some frames after it's asked, a few a frame, some lost.
struct Box {
    float lo[3], hi[3];
    int what, physics;
    int floor = 0;  // (floornames::Is: what its mesh's name says)
};
struct World {
    std::vector<Box> boxes;
    int late = 2, room = 12, loseOneIn = 0;
    bool never = false, throughWater = false;
    int frame = 0, asked = 0, askedNow = 0;
    struct Ray {
        uint32_t serial;
        int at;
        bool lost;
        brass::Met met;
    };
    std::vector<Ray> rays;
    void Tick() { ++frame, askedNow = 0; }
    static uint32_t Ask(void* user, const float* from, const float* to) {
        World& w = *static_cast<World*>(user);
        if (w.never || w.askedNow >= w.room)
            return 0;
        ++w.askedNow, ++w.asked;
        Ray r{static_cast<uint32_t>(w.asked), w.frame, w.loseOneIn && w.asked % w.loseOneIn == 0, w.Cast(from, to)};
        w.rays.push_back(r);
        return r.serial;
    }
    static int Back(void* user, uint32_t serial, brass::Met& out) {
        World& w = *static_cast<World*>(user);
        for (size_t i = 0; i < w.rays.size(); ++i)
            if (w.rays[i].serial == serial) {
                if (w.frame - w.rays[i].at < w.late)
                    return 0;
                const Ray r = w.rays[i];
                w.rays.erase(w.rays.begin() + static_cast<long long>(i));
                out = r.met;
                return r.lost ? -1 : 1;
            }
        return -1;
    }
    brass::Rays Rays() { return {this, &Ask, &Back}; }
    brass::Met Cast(const float* a, const float* b) const {
        brass::Met m;
        float best = 1.0f;
        for (const Box& box : boxes) {
            if (throughWater && box.what == brass::kWhatWater)
                continue;
            float in = 0.0f, out = 1.0f;
            int axis = -1;
            bool misses = false;
            for (int i = 0; i < 3 && !misses; ++i) {
                const float d = b[i] - a[i];
                if (std::fabs(d) < 1e-9f) {
                    misses = a[i] < box.lo[i] || a[i] > box.hi[i];
                    continue;
                }
                float t0 = (box.lo[i] - a[i]) / d, t1 = (box.hi[i] - a[i]) / d;
                if (t0 > t1)
                    std::swap(t0, t1);
                if (t0 > in)
                    in = t0, axis = i;
                out = std::fmin(out, t1);
                misses = in > out;
            }
            if (misses || axis < 0 || in >= best)
                continue;
            best = in;
            m = brass::Met{};
            m.hit = true, m.along = in, m.what = box.what, m.physics = box.physics, m.floor = box.floor;
            for (int i = 0; i < 3; ++i)
                m.point[i] = a[i] + (b[i] - a[i]) * in;
            m.normal[axis] = b[axis] > a[axis] ? -1.0f : 1.0f;
        }
        return m;
    }
};

struct Shot {
    float at[3] = {0.0f, 1.4f, 0.0f};  // the gun's frame bone in the room
    float roll = 0.0f, yaw = 0.0f;     // degrees: rolled about the bore, turned about up
};
struct Heard {
    brass::Play play;
    double at;
};
constexpr double kFrame = 1.0 / 72.0;

void GunBone(const Shot& s, float* m) {
    // x left, y up, z forward for a gun along -z: columns (-1 0 0), (0 1 0), (0 0 -1); rolled about its z, then turned about the room's y.
    const float r = s.roll * 0.01745329f, y = s.yaw * 0.01745329f;
    const float cr = std::cos(r), sr = std::sin(r), cy = std::cos(y), sy = std::sin(y);
    const float x[3] = {-cr, sr, 0.0f}, u[3] = {sr, cr, 0.0f}, z[3] = {0.0f, 0.0f, -1.0f};
    const float* c[3] = {x, u, z};
    for (int k = 0; k < 3; ++k) {
        m[k] = cy * c[k][0] + sy * c[k][2];
        m[4 + k] = c[k][1];
        m[8 + k] = -sy * c[k][0] + cy * c[k][2];
    }
    m[3] = s.at[0], m[7] = s.at[1], m[11] = s.at[2];
}

// Rounds of the gun fired at rate a second from there, everything heard.
std::vector<Heard> Fire(World& w, const char* gunName, const Shot& s, int rounds, float rate, brass::Falls& falls, const brass::Values& values, bool roof,
                        uint32_t seed = 7, float hitch = 0.0f) {
    const brass::Gun* gun = brass::GunNamed(gunName);
    const casings::Emitter* e = gun ? casings::EmitterFor(gun->thrower) : nullptr;
    std::vector<Heard> heard;
    if (!e)
        return heard;
    brass::Mixer mixer;
    brass::Random random;
    random.s ^= seed * 2654435761u;
    brass::Ear ear;
    ear.at[0] = s.at[0], ear.at[1] = s.at[1] + 0.15f, ear.at[2] = s.at[2] + 0.2f;
    ear.roof = roof, ear.feet = 0.0f;
    int fired = 0;
    double now = 100.0;
    const double first = now;
    for (int f = 0; f < 72 * 12; ++f) {
        now += kFrame + (hitch > 0.0f && f == 20 ? hitch : 0.0f);
        w.Tick();
        while (fired < rounds && now >= first + fired / rate) {
            casings::Throw t;
            t.gun = e;
            GunBone(s, t.gunRoom);
            for (int i = 0; i < 3; ++i)
                t.roomToArms[i * 5] = 1.0f;
            t.port = gun->ownPort ? gun->port : e->port;
            t.seed = seed * 1000u + static_cast<uint32_t>(fired);
            casings::Start start;
            ++fired;
            if (!casings::ShotStart(t, start))
                continue;
            float at[3];
            for (int i = 0; i < 3; ++i)
                at[i] = t.gunRoom[i * 4] * t.port[0] + t.gunRoom[i * 4 + 1] * t.port[1] + t.gunRoom[i * 4 + 2] * t.port[2] + t.gunRoom[i * 4 + 3];
            falls.Throw(now, at, start.velocity, gun->kind);
        }
        falls.Step(now, w.Rays(), ear, values);
        brass::Play p;
        while (falls.Next(now, ear, values, mixer, random, p))
            heard.push_back({p, now});
    }
    return heard;
}
std::vector<const Heard*> Firsts(const std::vector<Heard>& h) {
    std::vector<const Heard*> r;
    for (const Heard& x : h)
        if (x.play.hop == 0)
            r.push_back(&x);
    return r;
}
Box Floor(float top, int what = brass::kWhatStatic, int physics = 9) { return {{-50, top - 1.0f, -50}, {50, top, 50}, what, physics}; }

void TestWhere() {
    const brass::Values values;
    struct Case {
        const char* what;
        Shot s;
        float least, most, x0, x1;
    };
    Shot level, side, down, high;
    side.roll = 90.0f, down.roll = 180.0f, high.at[1] = 1.95f;
    const Case cases[] = {
        {"the M416 level at 1.4 m: down in 0.55 to 0.95 s, 0.3 to 2.6 m to the right", level, 0.55f, 0.95f, 0.3f, 2.6f},
        {"on its right side: quick to the floor, near under it", side, 0.25f, 0.95f, -1.5f, 1.5f},
        {"upside down: thrown down and to the left", down, 0.20f, 0.60f, -1.6f, 0.0f},
        {"high over a wall's top: later", high, 0.65f, 1.10f, 0.3f, 3.0f},
    };
    for (const Case& c : cases) {
        bool ok = true;
        double sum = 0.0;
        for (uint32_t seed = 1; seed <= 60; ++seed) {
            World w;
            w.boxes = {Floor(0.0f)};
            brass::Falls falls;
            const auto h = Fire(w, "M416", c.s, 1, 10.0f, falls, values, true, seed);
            const auto f = Firsts(h);
            if (f.size() != 1) {
                ok = false;
                continue;
            }
            const brass::Play& p = f[0]->play;
            ok = ok && p.after >= c.least && p.after <= c.most && p.at[0] >= c.x0 && p.at[0] <= c.x1 && std::fabs(p.at[1]) < 0.01f &&
                 std::fabs(f[0]->at - (100.0 + kFrame) - p.after) < 0.02;
            sum += p.after;
            ok = ok && (std::fabs(p.at[0]) < 0.05f || p.pan * p.at[0] > 0.0f);
        }
        Check(ok, c.what);
        std::printf("  %s: %.2f s in the middle\n", c.what, sum / 60.0);
    }
    // At a wall half a metre to the right: a knock on it, down beside it, never through it.
    {
        bool ok = true;
        int knocks = 0;
        for (uint32_t seed = 1; seed <= 60; ++seed) {
            World w;
            w.boxes = {Floor(0.0f), {{0.5f, 0.0f, -5.0f}, {0.7f, 3.0f, 5.0f}, brass::kWhatStatic, 8}};
            brass::Falls falls;
            for (const Heard& x : Fire(w, "M416", level, 1, 10.0f, falls, values, true, seed)) {
                ok = ok && x.play.at[0] <= 0.501f;
                knocks += x.play.hop < 0;
            }
            ok = ok && falls.landed >= 1;
        }
        Check(ok, "at a wall: it stays on this side and lands");
        Check(knocks > 20, "and knocks on the wall, quieter");
    }
    // Over stairs down to the right, each 18 cm: on the step that's there, later than on the flat. Off a high edge: nothing heard, or far.
    {
        bool ok = true;
        std::set<int> steps;
        for (uint32_t seed = 1; seed <= 60; ++seed) {
            World w;
            for (int i = 0; i < 12; ++i)
                w.boxes.push_back({{i * 0.28f, -4.0f, -5.0f}, {i * 0.28f + 0.28f, -0.18f * static_cast<float>(i + 1), 5.0f}, brass::kWhatStatic, 2});
            w.boxes.push_back({{-20.0f, -1.0f, -5.0f}, {0.0f, 0.0f, 5.0f}, brass::kWhatStatic, 2});
            brass::Falls falls;
            const auto h = Fire(w, "M416", level, 1, 10.0f, falls, values, true, seed);
            const auto f = Firsts(h);
            if (f.empty()) {
                ok = false;
                continue;
            }
            const brass::Play& p = f[0]->play;
            const int step = static_cast<int>(p.at[0] / 0.28f);
            const bool riser = std::fabs(p.at[0] / 0.28f - std::round(p.at[0] / 0.28f)) < 0.02f;
            ok = ok && (riser || std::fabs(p.at[1] + 0.18f * static_cast<float>(step + 1)) < 0.01f);
            steps.insert(step);
        }
        Check(ok && steps.size() >= 3, "over stairs: on the step that's under it");
        World w;
        w.boxes = {{{-50, -1, -50}, {0.05f, 0, 50}, brass::kWhatStatic, 2}, Floor(-60.0f)};
        brass::Falls falls;
        const auto h = Fire(w, "M416", level, 5, 10.0f, falls, values, false);
        Check(h.empty() && !falls.Flying(), "off a roof's edge, 60 m down: silent, and let go of");
    }
}

void TestRaysLate() {
    const brass::Values values;
    Shot s;
    {
        World w;
        w.boxes = {Floor(0.0f)};
        w.late = 4, w.room = 2, w.loseOneIn = 5;
        brass::Falls falls;
        const auto f = Fire(w, "M416", s, 1, 10.0f, falls, values, true);
        Check(!f.empty() && std::fabs(f[0].at - 100.0 - kFrame - f[0].play.after) < 0.1, "rays four frames late, two a frame, one in five lost: still in time");
    }
    {
        World w;
        w.never = true;
        brass::Falls falls;
        const auto f = Fire(w, "M416", s, 1, 10.0f, falls, values, true);
        Check(f.size() == 1 && falls.byFeet == 1 && std::fabs(f[0].at - 100.0 - kFrame - f[0].play.after) < 0.12 && std::fabs(f[0].play.at[1]) < 0.01f,
              "no ray ever back: down at the feet's height, in time");
    }
    {
        World w;
        w.boxes = {Floor(0.0f)};
        brass::Falls falls;
        const auto f = Fire(w, "M416", s, 1, 10.0f, falls, values, true, 7, 1.5f);
        Check(f.empty() || f[0].at - 100.0 - f[0].play.after < 0.4, "a frame of a second and a half: nothing long past is played");
    }
    {
        brass::Falls falls;
        const float nan[3] = {std::nanf(""), 0.0f, 0.0f}, v[3] = {1.0f, 1.0f, 1.0f}, wild[3] = {900.0f, 0.0f, 0.0f};
        falls.Throw(1.0, nan, v, brass::k556);
        falls.Throw(1.0, v, wild, brass::k556);
        Check(!falls.Flying(), "broken numbers throw nothing");
    }
}

void TestGrounds() {
    brass::Values v = brass::Read("casingground 22 metal\ncasingground 9 nothing\ncasingground 5 tarmac\r\ncasingground 22 marble\ncasingground 6 earth\n");
    Check(v.namedCount == 4 && brass::GroundOf(v, brass::kWhatGroup, 22) == brass::kMarble && brass::GroundOf(v, brass::kWhatTerrain, 5) == brass::kPavement &&
              brass::GroundOf(v, brass::kWhatStatic, 6) == brass::kDirt, "a physics material named is that ground, the last line's, tarmac and earth by either name");
    v = brass::Values{};
    Check(brass::GroundOf(v, brass::kWhatTerrain, 0) == brass::kDirt && brass::GroundOf(v, brass::kWhatStatic, -1) == brass::kHard &&
              brass::GroundOf(v, brass::kWhatMoving, 255) == brass::kMetal && brass::GroundOf(v, brass::kWhatWater, -1) == brass::kWater,
          "one the table hasn't: by what kind of thing it is");
    Check(brass::GroundOf(v, brass::kWhatTerrain, 17) == brass::kPavement && brass::GroundOf(v, brass::kWhatTerrain, 20) == brass::kGrass &&
              brass::GroundOf(v, brass::kWhatStatic, 13) == brass::kWood && brass::GroundOf(v, brass::kWhatStatic, 14) == brass::kConcrete &&
              brass::GroundOf(v, brass::kWhatStatic, 15) == brass::kCarpet && brass::GroundOf(v, brass::kWhatStatic, 90) == brass::kMetal,
          "a street in the terrain is pavement, a lawn grass; in a house wood, concrete, carpet, metal");
    // Marble and tiles by the name of the floor's mesh (floornames.h): the game's own materials keep them with the concrete.
    Check(brass::GroundOf(v, brass::kWhatGroup, 8, floornames::kMarble) == brass::kMarble && brass::GroundOf(v, brass::kWhatStatic, 9, floornames::kTiles) == brass::kTiles &&
              brass::GroundOf(v, brass::kWhatGroup, 84, floornames::kTiles) == brass::kTiles && brass::GroundOf(v, brass::kWhatStatic, -1, floornames::kMarble) == brass::kMarble,
          "concrete or a hard floor in a marble or a tiled place is marble, tiles");
    Check(brass::GroundOf(v, brass::kWhatGroup, 13, floornames::kTiles) == brass::kWood && brass::GroundOf(v, brass::kWhatGroup, 15, floornames::kMarble) == brass::kCarpet &&
              brass::GroundOf(v, brass::kWhatGroup, 90, floornames::kTiles) == brass::kMetal && brass::GroundOf(v, brass::kWhatTerrain, 200, floornames::kTiles) == brass::kDirt,
          "wood, carpet and metal in there, and the earth, stay what they are");
    Check(brass::GroundOf(brass::Read("casingground 8 wood"), brass::kWhatGroup, 8, floornames::kMarble) == brass::kWood, "weapon.txt's casingground stands over the name");
    Check(floornames::Of("levels/sp_villa/architecture/villa/villa_kitchen_Mesh") == floornames::kTiles &&
              floornames::Of("Levels/SP_Bank/Architecture/Bank_Interior/Bank_VaultRoom_Mesh") == floornames::kMarble &&
              floornames::Of("levels/sp_sniper/architecture/building_destroyed_01/room_01_mesh") == floornames::kMarble,
          "the villa's kitchen is tiled, the bank's vault and Night Shift's ruined house have marble, in either case of letters");
    char longest[200];
    std::memset(longest, 'a', sizeof(longest)), longest[199] = 0;
    Check(floornames::Of("levels/sp_villa/architecture/villa/villa_kitchen2_mesh") == floornames::kNone && floornames::Of("villa_kitchen_mesh") == floornames::kNone &&
              floornames::Of("levels/sp_sniper/architecture/building_destroyed_01/") == floornames::kNone && floornames::Of("") == floornames::kNone &&
              floornames::Of("_mesh") == floornames::kNone && floornames::Of(nullptr) == floornames::kNone && floornames::Of(longest) == floornames::kNone,
          "nothing else is, nor a name that isn't one");
    {
        bool lower = true;
        for (const floornames::Row& r : floornames::kRows) {
            char mesh[128];
            snprintf(mesh, sizeof(mesh), "%s%s_Mesh", r.name, r.name[std::strlen(r.name) - 1] == '/' ? "x" : "");
            lower = lower && floornames::Of(mesh) == r.is && std::strlen(mesh) < 95;
            for (const char* p = r.name; *p; ++p)
                lower = lower && !(*p >= 'A' && *p <= 'Z');
        }
        Check(lower, "every row is found by its own name, and fits what's read of one");
        World w;
        w.boxes = {Floor(0.0f, brass::kWhatGroup, 8)};
        w.boxes[0].floor = floornames::kMarble;
        brass::Falls falls;
        const auto h = Fire(w, "M416", Shot{}, 1, 10.0f, falls, v, true, 7);
        Check(!h.empty() && h[0].play.ground == brass::kMarble && !std::strncmp(h[0].play.clip, "brass_in_", 9), "a casing on the bank's floor rings as on marble");
    }
    // Every ground, one 7.62 casing from a man's standing height: its recording, its level full scale (the loudest 50 ms), its pitch, how long it rings.
    v = brass::Read("casingground 200 dirt\ncasingground 201 gravel\ncasingground 202 grass\ncasingground 203 sand\ncasingground 204 snow\ncasingground 205 carpet\n"
                    "casingground 206 pavement\ncasingground 207 concrete\ncasingground 208 hard\ncasingground 209 tiles\ncasingground 210 marble\n"
                    "casingground 211 wood\ncasingground 212 metal\ncasingground 213 water");
    Check(v.namedCount == brass::kGrounds, "every ground by its name");
    static const char* const kClip[brass::kGrounds] = {"brass_out_", "brass_out_", "brass_out_", "brass_out_", "brass_out_", "brass_out_", "brass_tar_",
                                                       "brass_dry_", "brass_in_",  "brass_in_",  "brass_in_",  "brass_dry_", "brass_dry_", "-"};
    float loud[brass::kGrounds] = {}, most[brass::kGrounds], pitch[brass::kGrounds] = {}, rings[brass::kGrounds] = {};
    bool sets = true, under = true;
    for (int g = 0; g < brass::kGrounds; ++g) {
        most[g] = -99.0f;
        for (uint32_t seed = 1; seed <= 40; ++seed) {
            World w;
            w.boxes = {Floor(0.0f, brass::kWhatStatic, 200 + g)};
            brass::Falls falls;
            const auto h = Fire(w, "G3A3", Shot{}, 1, 10.0f, falls, v, true, seed);
            const auto f = Firsts(h);
            if (g == brass::kWater) {
                sets = sets && h.empty() && falls.landed == 1;
                continue;
            }
            if (f.size() != 1 || std::strncmp(f[0]->play.clip, kClip[g], std::strlen(kClip[g])) != 0) {
                sets = false;
                std::printf("  %s: %zu heard, %s\n", brass::kGroundNames[g], f.size(), f.empty() ? "-" : f[0]->play.clip);
                break;
            }
            const float level = f[0]->play.db - 24.0f;
            loud[g] += level / 40.0f, pitch[g] += f[0]->play.pitch / 40.0f, most[g] = std::fmax(most[g], level);
            rings[g] = brass::kTakes[brass::SetOf(brass::k762, static_cast<brass::Ground>(g), true)].seconds / f[0]->play.pitch;
        }
        under = under && most[g] <= -30.5f;
        std::printf("  %-9s %-12s %6.1f dB in the middle, %6.1f at most, pitch %.2f, %.2f s long\n", brass::kGroundNames[g], kClip[g], g == brass::kWater ? -120.0f : loud[g],
                    most[g], pitch[g], rings[g]);
    }
    Check(sets, "each ground its own recording, water none");
    Check(under, "never too loud: no casing's loudest 50 ms over -30.5 dB full scale at a standing man's feet");
    using namespace brass;
    Check(loud[kTiles] > loud[kConcrete] + 1.0f && loud[kMarble] > loud[kConcrete] + 1.0f && pitch[kTiles] > pitch[kConcrete] + 0.05f && pitch[kMarble] > pitch[kConcrete] + 0.03f &&
              rings[kMarble] > 2.0f * rings[kConcrete] && rings[kTiles] > 2.0f * rings[kConcrete],
          "marble and tiles the brightest and longest, concrete drier");
    Check(loud[kConcrete] > loud[kPavement] + 0.7f && pitch[kPavement] < pitch[kConcrete] && loud[kPavement] > loud[kWood] + 1.0f && pitch[kWood] < 0.85f, "pavement duller, wood hollow and soft");
    Check(loud[kWood] > loud[kDirt] + 2.0f && loud[kDirt] > loud[kGrass] + 6.0f && loud[kDirt] > loud[kSand] + 6.0f && loud[kGrass] < -45.0f && loud[kSand] < -45.0f &&
              loud[kSnow] < -45.0f && loud[kCarpet] < -45.0f, "dirt a dull tick, grass, sand, snow and carpet next to nothing");
    // Under the sky, and the others' own.
    struct Row {
        int physics;
        bool roof;
        const char *gun, *clip;
    };
    bool others = true;
    for (const Row& r : {Row{9, false, "M416", "brass_tar_"}, Row{210, false, "M416", "brass_dry_"}, Row{14, false, "M416", "brass_dry_"}, Row{14, true, "M1014", "brass_hull_"},
                         Row{20, false, "Saiga 12K", "shell_land_"}, Row{9, true, "M82A3", "case_land_"}, Row{13, true, "M9", "brass_dry_"}}) {
        World w;
        w.boxes = {Floor(0.0f, brass::kWhatStatic, r.physics)};
        brass::Falls falls;
        const auto h = Fire(w, r.gun, Shot{}, 1, 10.0f, falls, v, r.roof);
        const bool good = !Firsts(h).empty() && std::strncmp(Firsts(h)[0]->play.clip, r.clip, std::strlen(r.clip)) == 0;
        if (!good)
            std::printf("  %s on %d: %s\n", r.gun, r.physics, h.empty() ? "-" : h[0].play.clip);
        others = others && good;
    }
    Check(others, "no ring under the sky; the hulls and the .50 their own");
    // From the pavement onto the grass beside it: the ground under the casing where it comes down, not where he stands.
    {
        int grass = 0, all = 0;
        bool by = true;
        for (uint32_t seed = 1; seed <= 40; ++seed) {
            World w;
            w.boxes = {{{-50, -1, -50}, {1.0f, 0, 50}, brass::kWhatTerrain, 17}, {{1.0f, -1, -50}, {50, 0, 50}, brass::kWhatTerrain, 20}};
            brass::Falls falls;
            const auto h = Fire(w, "M416", Shot{}, 1, 10.0f, falls, v, false, seed);
            for (const Heard* x : Firsts(h))
                ++all, grass += x->play.ground == brass::kGrass, by = by && (x->play.at[0] > 1.0f) == (x->play.ground == brass::kGrass);
        }
        Check(by && grass > 5 && grass < all, "from the pavement onto the grass beside it: each by where it comes down");
    }
    {
        World w;
        w.boxes = {Floor(0.0f, brass::kWhatWater, -1)};
        brass::Falls falls;
        Check(Fire(w, "M416", Shot{}, 5, 5.0f, falls, v, false).empty() && falls.landed == 5, "water: nothing");
    }
    // The hop: on tiles much quieter than the landing, none on earth.
    float hop = 0.0f, land = 0.0f;
    int hops = 0, earthHops = 0;
    for (uint32_t seed = 1; seed <= 40; ++seed) {
        World w, soft;
        w.boxes = {Floor(0.0f)}, soft.boxes = {Floor(0.0f, brass::kWhatTerrain, 19)};
        brass::Falls a, b;
        for (const Heard& x : Fire(w, "M416", Shot{}, 1, 10.0f, a, v, true, seed))
            (x.play.hop ? hop : land) += x.play.db, hops += x.play.hop == 1;
        for (const Heard& x : Fire(soft, "M416", Shot{}, 1, 10.0f, b, v, false, seed))
            earthHops += x.play.hop != 0;
    }
    Check(hops > 20 && hop / static_cast<float>(hops) < land / 40.0f - 10.0f, "one hop more on tiles, much quieter");
    Check(!earthHops, "none on dirt");
    Check(brass::GroundOf(v, brass::kWhatWater, 2) == brass::kWater, "water is water whatever its record says");
    Check(!brass::RoofOf(false, -1) && brass::RoofOf(true, -1) && brass::RoofOf(true, 14) && !brass::RoofOf(true, 15), "a ceiling is a roof, the sky and a tree's leaves aren't");
    bool down = false;
    const int wall = brass::TouchOf(true, false, down), floor = brass::TouchOf(true, true, down), again = brass::TouchOf(true, true, down);
    bool other = false;
    Check(wall == -1 && floor == 0 && again == 1 && brass::TouchOf(false, false, other) == 0 && other, "a seen casing: a wall a knock, the first floor its landing, then hops; the ray lost, a landing");
}

void TestBursts() {
    const brass::Values values;
    struct Case {
        const char* gun;
        float rate;
        int rounds;
    };
    for (const Case& c : {Case{"M416", 12.5f, 30}, Case{"MP7", 15.8f, 40}, Case{"M240B", 10.8f, 100}, Case{"M1014", 3.7f, 5}, Case{"M16A4", 3.0f, 10}}) {
        int least = 999, most = 0, together = 0;
        double loudest = -99.0;
        bool twice = false;
        for (uint32_t seed = 1; seed <= 20; ++seed) {
            World w;
            w.boxes = {Floor(0.0f)};
            brass::Falls falls;
            const auto h = Fire(w, c.gun, Shot{}, c.rounds, c.rate, falls, values, true, seed);
            const int n = static_cast<int>(Firsts(h).size());
            least = std::min(least, n), most = std::max(most, n);
            double energy = 0.0, at = 0.0;
            for (size_t i = 0; i < h.size(); ++i) {
                energy = energy * std::exp(-(h[i].at - at) / 0.1) + std::pow(10.0, h[i].play.db / 10.0);
                at = h[i].at;
                loudest = std::fmax(loudest, 10.0 * std::log10(energy));
                twice = twice || (i && std::strcmp(h[i].play.clip, h[i - 1].play.clip) == 0);
                int now = 0;
                for (size_t k = 0; k <= i; ++k)
                    now += h[i].at - h[k].at < brass::kSounds;
                together = std::max(together, now);
            }
        }
        std::printf("  %s, %d rounds at %.1f a second on tiles: %d to %d heard, %d at once at most, together %.1f dB beside one clip (%.1f dB full scale)\n", c.gun, c.rounds, c.rate,
                    least, most, together, loudest, loudest - 24.0);
        char what[160];
        const bool slow = c.rate < 5.0f;
        sprintf_s(what, "%s: %s, at most %d at once, together under -26 dB full scale, never a take twice running", c.gun,
                  slow ? "every round heard, but for one that lands with another" : "a trickle: some of them, not all", brass::kMostSounding);
        Check((slow ? least >= c.rounds - 1 : most < c.rounds && least >= c.rounds / 5) && together <= brass::kMostSounding && loudest - 24.0 <= -26.0 && !twice, what);
    }
}

void TestWords() {
    Check(brass::Read("").on == brass::kOnByDefault && brass::Read("").volume == brass::kVolume && brass::Read(nullptr).on == brass::kOnByDefault, "without a line: as the constant says");
    Check(!brass::Read("casings 2\ncasingclink 0\n").on && brass::Read("casingclink 1 0.5").volume == 0.5f && brass::Read("  casingclink 1").on, "off, on, its volume");
    Check(brass::Read("casingclinklog 1").log && brass::Read("casingclinklog 1").on == brass::kOnByDefault, "the log's word is its own");
    Check(brass::Read("casingclink 1 99").volume == 3.0f && brass::Read("casingclink").on == brass::kOnByDefault, "a wild volume held, no number no change");
    Check(brass::Taken("casingclink 0") && brass::Taken(" casingclinklog 1") && brass::Taken("casingground 1 metal") && !brass::Taken("casings 2") &&
              brass::Taken("casingsmesh 1 312") && brass::Taken("casingsspeed 2") && brass::Taken("casingspasses 6") && brass::Taken("casingsspin 1") && brass::Taken("casingslog 0") &&
              brass::Taken("casingsanycontext 1") && !brass::Taken("casingclinks 1"), "its lines are its own, \"casings\" isn't");
    Check(brass::Rounds(30, 29, false, true) == 1 && brass::Rounds(30, 27, false, true) == 3 && !brass::Rounds(30, 26, false, true) && !brass::Rounds(30, 29, true, true) &&
              !brass::Rounds(30, 29, false, false) && !brass::Rounds(-1, 29, false, true) && !brass::Rounds(29, 30, false, true), "the rounds by the count");
    World w;
    w.boxes = {Floor(0.0f)};
    brass::Falls falls;
    Check(Fire(w, "M416", Shot{}, 3, 5.0f, falls, brass::Read("casingclink 1 0"), true).empty(), "volume 0: nothing");
}

void TestGuns() {
    bool named = true, threw = true;
    for (const brass::Gun& g : brass::kGuns) {
        bool found = false;
        for (const recoilguns::Row& r : recoilguns::kRows)
            found = found || std::strcmp(r.name, g.name) == 0;
        if (!found)
            named = false, std::printf("  no gun %s\n", g.name);
        if (!casings::EmitterFor(g.thrower))
            threw = false, std::printf("  no throw %s\n", g.thrower);
    }
    Check(named, "every gun by a name the mod knows");
    Check(threw, "every gun a throw");
    bool own = true;  // a gun the mod holds with a throw of its own is one of them (brassrun.cpp takes its own port before the table's)
    for (const recoilguns::Row& r : recoilguns::kRows)
        if (r.shape && casings::EmitterFor(r.shape) && !brass::GunNamed(r.name))
            own = false, std::printf("  %s throws none\n", r.name);
    Check(own, "every held gun with a port of its own is heard");
    Check(!brass::GunNamed("870 MCS") && !brass::GunNamed("M98B") && !brass::GunNamed("M40A5") && !brass::GunNamed("SV-98") && !brass::GunNamed(".44 Magnum") &&
              !brass::GunNamed("SMAW") && !brass::GunNamed("M320") && !brass::GunNamed("DAO-12") && !brass::GunNamed(nullptr), "none from bolts, pumps, revolvers, launchers");
    bool clips = true;
    for (const brass::Takes& t : brass::kTakes)
        for (int i = 0; i < t.count; ++i) {
            char name[32];
            sprintf_s(name, t.clip, i);
            if (soundtable::Find(name) < 0)
                clips = false, std::printf("  no clip %s\n", name);
        }
    Check(clips, "every take is one the mod cuts from the game's own files");
}

void TestCost() {
    const brass::Values values;
    World w;
    w.boxes = {Floor(0.0f)};
    brass::Falls falls;
    brass::Mixer mixer;
    brass::Random random;
    brass::Ear ear;
    ear.at[1] = 1.6f, ear.roof = true;
    LARGE_INTEGER f, a, b;
    QueryPerformanceFrequency(&f);
    const casings::Emitter* e = casings::EmitterFor("mp7");
    std::vector<double> took;
    double now = 10.0, next = 10.0;
    uint32_t round = 0;
    for (int i = 0; i < 72 * 60; ++i) {
        now += kFrame;
        w.Tick();
        QueryPerformanceCounter(&a);
        for (; now >= next; next += 1.0 / 15.8) {
            casings::Throw t;
            t.gun = e, t.seed = ++round;
            GunBone(Shot{}, t.gunRoom);
            for (int k = 0; k < 3; ++k)
                t.roomToArms[k * 5] = 1.0f;
            casings::Start s;
            casings::ShotStart(t, s);
            const float at[3] = {0.1f, 1.4f, 0.0f};
            falls.Throw(now, at, s.velocity, brass::k9);
        }
        falls.Step(now, w.Rays(), ear, values);
        brass::Play p;
        while (falls.Next(now, ear, values, mixer, random, p)) {
        }
        QueryPerformanceCounter(&b);
        took.push_back(static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(f.QuadPart));
    }
    std::sort(took.begin(), took.end());
    double sum = 0.0;
    for (const double t : took)
        sum += t;
    const double mean = sum / static_cast<double>(took.size()), high = took[took.size() * 99 / 100];
    std::printf("  a minute of 15.8 rounds a second: %.2f us a frame, 99 in 100 under %.2f, %.1f rays a second (the boxes' rays among it)\n", mean, high, w.asked / 60.0);
    Check(mean <= 15.0 && high <= 30.0, "a frame's cost in full auto");
    Check(w.asked / 60.0 < 72.0, "its rays: under one a frame of the twelve there are, in the fastest gun's full auto");
}

// ---- The made-up game round src/brassrun.cpp itself.
struct Played {
    std::string clip;
    float gain, pan;
    double at;
};
struct Game {
    World w;
    double now = 1000.0;
    int loaded = 30;
    unsigned outs = 0;  // magazines taken out by hand on a server
    bool trigger = false;
    int calls = 0;  // anything asked of the game
    int named = 0;  // ... its rays that ask for the mesh's name
    std::vector<Played> played;
    std::vector<std::string> log;
} g_game;

}  // namespace

#include <cstdarg>
namespace brassrun {
double TestClock() { return g_game.now; }
bool TestTrigger() { return g_game.trigger; }
}  // namespace brassrun
namespace logx {
void Write(const char* format, ...) {
    char line[1024];
    va_list args;
    va_start(args, format);
    vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_game.log.push_back(line);
}
}  // namespace logx
namespace ground {
uint32_t Way(const float* from, const float* to, uint32_t flags, bool named) {
    ++g_game.calls;
    g_game.named += named;
    g_game.w.throughWater = (flags & 0x04u) != 0;  // (ground.cpp: 0x04 not water)
    return World::Ask(&g_game.w, from, to);
}
int SweepBack(uint32_t serial, SweepHit& out) {
    brass::Met m;
    const int back = World::Back(&g_game.w, serial, m);
    if (back <= 0)
        return back;
    out = SweepHit{};
    out.hit = m.hit, out.along = m.along, out.what = static_cast<What>(m.what), out.material = m.material, out.physics = m.physics, out.micros = 18.0f;
    out.floor = static_cast<uint8_t>(m.floor);
    std::memcpy(out.point, m.point, sizeof(out.point));
    std::memcpy(out.normal, m.normal, sizeof(out.normal));
    return 1;
}
}  // namespace ground
namespace sounds {
void PlayAt(const char* name, float pan, float gain, float, bool) { ++g_game.calls, g_game.played.push_back({name, gain, pan, g_game.now}); }
void Preload(const char*) { ++g_game.calls; }
}  // namespace sounds
namespace posebridge {
unsigned MagazinesOut() { return g_game.outs; }
}  // namespace posebridge
namespace ammo {
bool RoundsInHand(int& loaded) {
    ++g_game.calls;
    loaded = g_game.loaded;
    return true;
}
bool M320UpOrRecent() { return false; }
unsigned CountWrites() { return 0; }
int HandSlot() { return 0; }
const recoilguns::Row* RowInSlot(int) {
    for (const recoilguns::Row& r : recoilguns::kRows)
        if (std::strcmp(r.name, "M416") == 0)
            return &r;
    return nullptr;
}
}  // namespace ammo
namespace skin {
bool LauncherInHand() { return false; }
bool TrainPistolInHand() { return false; }
bool RifleInHand() { return true; }
const char* HeldShape() { return nullptr; }
}  // namespace skin
namespace input {
float StanceEyeHeight() { return 1.6f; }
}  // namespace input

namespace {

loose::Frame Standing() {
    loose::Frame f;
    f.dt = static_cast<float>(kFrame);
    for (int i = 0; i < 3; ++i)
        f.roomToArms[i * 5] = 1.0f;
    f.gun = true;
    GunBone(Shot{}, f.gunRoom);
    f.eye[1] = 1.6f, f.eye[2] = 0.2f, f.look[2] = -1.0f;
    return f;
}
void Frames(double seconds, const loose::Result* first = nullptr) {
    static const loose::Result kNone{};
    const loose::Frame f = Standing();
    for (double until = g_game.now + seconds; g_game.now < until; first = nullptr) {
        g_game.now += kFrame;
        g_game.w.Tick();
        brassrun::Before(f);
        brassrun::After(first ? *first : kNone, f);
    }
}
void Tap() {  // one round, the trigger let go of at once
    g_game.trigger = true;
    --g_game.loaded;
    Frames(0.04);
    g_game.trigger = false;
}
void Place(std::vector<Box> boxes) {
    g_game.trigger = false;
    Frames(4.0);  // (whatever was before is over)
    g_game.w = World{};
    g_game.w.boxes = std::move(boxes);
    g_game.loaded = 1000;
    Frames(0.1);
    g_game.played.clear(), g_game.log.clear();
}
int Clips(const char* start) {
    int n = 0;
    for (const Played& p : g_game.played)
        n += p.clip.rfind(start, 0) == 0;
    return n;
}
const std::string* Line(const char* with) {
    for (const std::string& l : g_game.log)
        if (l.find(with) != std::string::npos)
            return &l;
    return nullptr;
}
bool Off(int calls) { return g_game.calls == calls && g_game.played.empty() && g_game.log.empty(); }

void TestRun() {
    const Box ceiling7{{-50, 7.0f, -50}, {50, 7.3f, 50}, brass::kWhatStatic, 14};
    // Off: nothing asked of the game, nothing played, nothing said; a frame a flag's read.
    brassrun::ReadWords("casingclink 0\n");
    g_game.w.boxes = {Floor(0.0f)};
    g_game.log.clear();
    const int before = g_game.calls;
    for (int i = 0; i < 10; ++i)
        Tap(), Frames(0.3);
    Check(Off(before), "the word off from the start: no ray, no count read, no sound, no line");
    LARGE_INTEGER hz, a, b;
    QueryPerformanceFrequency(&hz);
    {
        const loose::Frame f = Standing();
        const loose::Result none{};
        QueryPerformanceCounter(&a);
        for (int i = 0; i < 100000; ++i)
            brassrun::Before(f), brassrun::After(none, f);
        QueryPerformanceCounter(&b);
        const double us = static_cast<double>(b.QuadPart - a.QuadPart) * 10.0 / static_cast<double>(hz.QuadPart);
        std::printf("  off: %.3f us a frame\n", us);
        Check(us < 1.0 && Off(before), "off: a frame costs a flag's read");
    }
    brassrun::ReadWords("");
    Check(brassrun::Taken("casingsspin 2") && !brassrun::Taken("casings 2"), "its lines taken");
    // Single shots on a hard floor in a hall with its ceiling 7 m up: each lands with the room's ring, most hop once more, much quieter.
    Place({Floor(0.0f), ceiling7});
    for (int i = 0; i < 20; ++i)
        Tap(), Frames(2.5);
    Check(Clips("brass_in_") == static_cast<int>(g_game.played.size()) && g_game.played.size() >= 30 && g_game.played.size() <= 40, "taps in a high hall: the room's ring, and a hop after most");
    std::printf("  20 taps in a hall 7 m high: %zu sounds\n  %s\n", g_game.played.size(), Line("1 rounds") ? Line("1 rounds")->c_str() : "(no line)");
    Check(Line("1 rounds of the M416 (5.56): 1 casings down, 1 heard") && Line("under a roof") && Line("on the game's thread"), "the log's line, the rays' own time in it");
    Place({Floor(0.0f)});
    for (int i = 0; i < 5; ++i)
        Tap(), Frames(2.5);
    Check(Clips("brass_tar_") == static_cast<int>(g_game.played.size()) && Clips("brass_tar_") >= 5, "the same under the sky: no ring");
    // The bank's floor: concrete by the game's own material, marble by the name of its mesh: it rings, where bare concrete under the same roof gives its first touch alone.
    int ring[2] = {}, dry[2] = {};
    for (int k = 0; k < 2; ++k) {
        Box floor = Floor(0.0f, brass::kWhatGroup, 8);
        floor.floor = k ? floornames::kMarble : floornames::kNone;
        g_game.named = 0;
        Place({floor, ceiling7});
        for (int i = 0; i < 5; ++i)
            Tap(), Frames(2.5);
        ring[k] = Clips("brass_in_"), dry[k] = Clips("brass_dry_");
    }
    Check(!ring[0] && dry[0] >= 5 && ring[1] >= 5 && !dry[1] && g_game.named > 0 && Line("marble"), "a marble floor by its mesh's name rings, bare concrete doesn't; the log says marble");
    // Knee-deep water over concrete: nothing.
    Place({Floor(-0.4f, brass::kWhatStatic, 2), {{-50, -0.4f, -50}, {50, 0.0f, 50}, brass::kWhatWater, -1}});
    for (int i = 0; i < 10; ++i)
        Tap(), Frames(2.5);
    Check(g_game.played.empty() && Line("1 casings down, 0 heard"), "water over concrete: the water's, nothing heard");
    // A window over the street, a fall of 11.6 m: longer than the 1.5 s the log's line waits, each heard all the same.
    Place({Floor(-10.2f, brass::kWhatStatic, 17)});
    for (int i = 0; i < 10; ++i)
        Tap(), Frames(4.0);
    int heard = 0;
    for (const Played& p : g_game.played)
        heard += p.gain > 0.0f;
    std::printf("  10 taps 11.6 m over the street: %d sounds, the first %.2f s after its round\n", heard, g_game.played.empty() ? 0.0 : g_game.played[0].at - g_game.now + 40.4);
    Check(heard >= 10 && !Line("0 casings down"), "from high up: each heard, and counted");
    // Fired, then a scene for 3 s (not stepped) with the casing in the air and its ray not back: nothing of it after.
    Place({Floor(0.0f)});
    for (int i = 0; i < 10; ++i) {
        Tap();
        g_game.now += 3.0;
        g_game.w.rays.clear();  // (an answer is kept 0.4 s: ground.cpp)
        Frames(1.0);
    }
    Check(g_game.played.empty(), "a scene right after a shot: no clink of it when it's over");
    // A server's magazine out by hand right after a shot (#34), 4 left in the gun: told one higher, 5, then 2 (the chambered round).
    int clinks[2] = {};
    for (const int told : {0, 1}) {
        Place({Floor(0.0f)});
        g_game.loaded = 6;
        Frames(0.1);
        Tap();
        g_game.outs += told;
        Frames(0.1);
        g_game.loaded = 2;
        Frames(4.0);
        clinks[told] = static_cast<int>(g_game.played.size());
    }
    Check(clinks[1] > 0 && clinks[0] > clinks[1], "a magazine out by hand after a shot: the shot's casing alone is heard, the count's drop throws none");
    // Seen ones: a wall's touch in the air is a knock, the floor after it the landing, whole; then a hop.
    Place({Floor(0.0f), {{0.5f, 0.0f, -5.0f}, {0.7f, 3.0f, 5.0f}, brass::kWhatStatic, 8}});
    brassrun::ReadWords("casings 2\n");
    bool knock = true, land = true, hop = true;
    for (int i = 0; i < 20; ++i) {
        loose::Result r;
        r.hits = 1;
        r.hit[0].id = 500 + i, r.hit[0].kind = casings::kLooseKind, r.hit[0].speed = 2.5f, r.hit[0].first = true;
        const float at[3][3] = {{0.49f, 0.8f, -0.4f}, {0.40f, 0.005f, -0.4f}, {0.35f, 0.005f, -0.4f}};
        float gain[3] = {};
        for (int k = 0; k < 3; ++k) {
            std::memcpy(r.hit[0].at, at[k], sizeof(at[k]));
            const size_t n = g_game.played.size();
            Frames(1.0, &r);
            gain[k] = g_game.played.size() == n + 1 ? g_game.played.back().gain : -1.0f;
            r.hit[0].first = false;
        }
        // (Whole: 0.15 at the volume 1, and what goes with it at the volume without a number.)
        knock = knock && gain[0] > 0.0f && gain[0] < 0.6f * gain[1], land = land && gain[1] > 0.15f * brass::kVolume, hop = hop && gain[2] > 0.0f && gain[2] < 0.4f * gain[1];
    }
    Check(knock && land && hop, "a seen casing off a wall: a knock, then its landing whole, then a hop");
    brassrun::ReadWords("casings 1\n");
    // Full auto, 12.5 a second: the render thread's part of it, all of brassrun.cpp's.
    Place({Floor(0.0f)});
    g_game.trigger = true;
    double most = 0.0, sum = 0.0, next = g_game.now;
    const loose::Frame f = Standing();
    const loose::Result none{};
    const int frames = 72 * 30, asked = g_game.w.asked;
    for (int i = 0; i < frames; ++i) {
        g_game.now += kFrame;
        g_game.w.Tick();
        for (; g_game.now >= next; next += 0.08)
            --g_game.loaded;
        QueryPerformanceCounter(&a);
        brassrun::Before(f), brassrun::After(none, f);
        QueryPerformanceCounter(&b);
        const double us = static_cast<double>(b.QuadPart - a.QuadPart) * 1e6 / static_cast<double>(hz.QuadPart);
        sum += us, most = std::fmax(most, us);
    }
    g_game.trigger = false;
    std::printf("  brassrun.cpp in half a minute of full auto: %.2f us a frame, %.0f at most, %zu sounds of %d rounds, %.2f rays a frame\n", sum / frames, most, g_game.played.size(),
                1000 - g_game.loaded, static_cast<double>(g_game.w.asked - asked) / frames);
    Check(sum / frames <= 15.0, "full auto through brassrun.cpp: under 15 us a frame");
    // Off again: said once, then nothing.
    Place({Floor(0.0f)});
    brassrun::ReadWords("casingclink 0");
    Frames(0.1);
    Check(Line("Brass: off") && g_game.log.size() == 1, "off: said once");
    g_game.log.clear();
    const int after = g_game.calls;
    for (int i = 0; i < 5; ++i)
        Tap(), Frames(0.5);
    Check(Off(after), "and nothing more");
}

}  // namespace

int main() {
    TestWords();
    TestGuns();
    TestWhere();
    TestRaysLate();
    TestGrounds();
    TestBursts();
    TestCost();
    TestRun();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed;
}
