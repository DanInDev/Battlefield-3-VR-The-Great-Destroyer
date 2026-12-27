// knifehittest: a knife's real swing on a soldier (src/knifehit.h, as knifereact.cpp runs it; docs/research/knife.md section 10):
//   B1  the blade swept against a standing, a crouched and a prone body: met where it crosses, passed by a hand away
//   B2  a slash faster than a frame's step (0.4 m between two frames, through him) is met; the blade alone at either end isn't
//   B3  the first of him it meets: in him, half way to his middle at most
//   B4  feet or middle: a physics' place told by the player's own eye, each pose
//   B5  ... decided once, from him settled and his eye still: a crouch begun mid-swing (the pose not changed yet) never turns it over
//   A1  a stab at the chest from close, outside the aim's 27 degrees: another point of him within it, the nearest first; none for a man at one's feet
//   F1  from behind, from the side, from the front: where the game may play its takedown (past 75 degrees, or his facing not known) kept for it
//   C1  which man to ask about: one a wall was before in this swing last, else the first the sweep comes to; a new swing starts afresh
//   W1  a wall before the point, the soldier's own skin just before it, nothing met
//   P1  the push: as far as the swing's speed is worth, over 60 and 144 pictures a second and the game's 30 steps; never past it by a step
//   P2  a wall behind him: stops, over in its time
//   P3  his own side, or from behind: not a step till the game's hit took health of him; none took: nothing moved, said
//   P4  never pressed: nothing; dead (his physics gone), a scene: over at once
//   P5  the way: the swing's, never toward the player, straight away for a stab with no way of its own
//   P6  how far: 2 m/s to 5 m/s, "knifepush" 0, 2, never over 0.6 m
//   D1  the shot's delay: the game's 0.3 taken, nothing else's value; its impulse alike
//   N1  his bones (knifebones.h) from a made-up image: an arm held out met where the one capsule isn't, the legs' gap passed through, the first of him met
//   N2  not his (old, a number that isn't one, too few, another's list, his body gone): the one capsule
//   R1  a soldier read from a made-up image: proxy, rigid body, out of the world, another's vtable, a number that isn't one
//   X1/X2 the game's code as read, both builds (bf3_mem.exe, bf3_mem_20261210_update.exe beside the test or in KNIFEHIT_DUMPS; SKIP without them)
//   S1  the wiring in src\knifereact.cpp, hands.cpp and skin.cpp; off by default
//   T   a frame's test of 12 soldiers, us; T2 of every bone of theirs

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <fstream>
#include <map>
#include <sstream>
#include <string>
#include <vector>

#include "../src/gamebuild.h"
#include "../src/knifebones.h"
#include "../src/knifehit.h"
#include "../src/knifestrike.h"
#include "owntime.h"

namespace {

int g_counted = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    char detail[600];
    va_list args;
    va_start(args, format);
    std::vsnprintf(detail, sizeof(detail), format, args);
    va_end(args);
    ++g_counted;
    g_failed += !ok;
    std::printf("%s %-3s %s\n         %s\n", ok ? "PASS" : "FAIL", id, what, detail);
}

using knifehit::Man;
Man Soldier(float x, float z, int pose = 0, float fx = 0.0f, float fz = 1.0f) {
    Man m;
    m.entity = 0x1000, m.physics = 0x2000, m.live = true, m.pose = pose, m.health = 100.0f, m.team = 2;
    m.at[0] = x, m.at[1] = 10.0f, m.at[2] = z;
    m.forward[0] = fx, m.forward[2] = fz, m.faced = true;
    return m;
}

void Bodies() {
    float p[3];
    {
        const knifehit::Body stand = knifehit::BodyOf(Soldier(0, -1), 0.0f), crouch = knifehit::BodyOf(Soldier(0, -1, 1), 0.0f),
                             prone = knifehit::BodyOf(Soldier(0, -1, 2, 1, 0), 0.0f);
        const auto at = [&](const knifehit::Body& b, float x, float y, float z) {
            const float g[3] = {x, y, z + 0.2f}, t[3] = {x, y, z};
            return knifehit::Meets(nullptr, nullptr, g, t, b, p);
        };
        const bool ok = at(stand, 0, 11.3f, -0.8f) && !at(stand, 0, 11.3f, -0.6f) && at(stand, 0, 11.75f, -1.0f) && !at(stand, 0, 12.0f, -1.0f) &&
                        at(crouch, 0, 11.0f, -0.9f) && !at(crouch, 0, 11.5f, -1.0f) && at(prone, 0.7f, 10.3f, -1.0f) && !at(prone, 0, 11.0f, -1.0f) &&
                        !at(prone, 0, 10.3f, -0.6f);
        Report("B1", "a standing, a crouched and a prone body met where the blade crosses it, passed by a hand away", ok, "%d", ok);

        const float g0[3] = {-0.5f, 11.3f, -0.8f}, t0[3] = {-0.5f, 11.3f, -1.0f}, g1[3] = {0.5f, 11.3f, -0.8f}, t1[3] = {0.5f, 11.3f, -1.0f};
        float along = 0.0f;
        const bool through = knifehit::Meets(g0, t0, g1, t1, stand, p, &along);
        const bool ends = knifehit::Meets(nullptr, nullptr, g0, t0, stand, p) || knifehit::Meets(nullptr, nullptr, g1, t1, stand, p);
        Report("B2", "a slash through him between two frames met, neither end's blade in him", through && !ends && along > 0.2f && along < 0.4f,
               "met %d at %.2f of the way, an end's %d", through, along, ends);
        knifehit::Meets(g0, t0, g1, t1, stand, p);
        const float d = std::hypot(p[0], p[2] + 1.0f);
        Report("B3", "the point: in him, at most half way out from his middle", d <= 0.5f * stand.radius + 1e-4f && std::fabs(p[1] - 11.3f) < 1e-3f,
               "%.3f m from his middle's line (his half width %.2f), %.2f high", d, stand.radius, p[1] - 10.0f);
    }
    bool ok = true;
    for (int pose = 0; pose < 3; ++pose)
        ok = ok && knifehit::FeetUnder(knifehit::kEye[pose] + (pose == 2 ? 0.03f : 0.1f), pose) == 0.0f &&
             knifehit::FeetUnder(knifehit::kEye[pose] - knifehit::kMiddle[pose], pose) == 1.0f;
    Man mid = Soldier(0, -1);
    mid.at[1] = 10.9f;
    const knifehit::Body b = knifehit::BodyOf(mid, 1.0f);
    ok = ok && std::fabs(b.a[1] - 10.25f) < 1e-3f && std::fabs(b.b[1] - 11.6f) < 1e-3f && knifehit::FeetUnder(std::nanf(""), 0) == 0.0f;
    Report("B4", "a physics' place at the feet or the middle, told by the player's own eye over his, each pose; the body the same either way", ok, "%d", ok);
    // Standing still 1 s (his place his feet), then a crouch: the eye down at once, the pose 0.4 s later. The same from a swing begun in the crouch's way.
    knifehit::Feet f, mid2;
    uint64_t now = 1000;
    for (; now < 2000; now += 14)
        knifehit::FeetLook(f, now, 1.62f, 0, true);
    const bool decided = f.decided && f.share == 0.0f;
    for (int i = 0; i < 40; ++i, now += 14) {
        knifehit::FeetLook(f, now, 1.0f, 0, false);
        knifehit::FeetLook(mid2, now, 1.62f - 0.0155f * i, 0, i > 20);  // (moving, though read as settled)
    }
    const bool held = f.share == 0.0f && !mid2.decided && mid2.share == 0.0f;
    knifehit::Feet m2;
    for (now = 1; now < 1500; now += 14)
        knifehit::FeetLook(m2, now, 0.42f, 1, true);
    Report("B5", "feet or middle decided once, never by a change of stance under way", decided && held && m2.decided && m2.share == 1.0f, "%d %d %d", decided,
           held, m2.decided);
}

void Aim() {
    const float eye[3] = {0, 11.65f, 0}, facing[3] = {0, 0, -1};
    const knifehit::Body body = knifehit::BodyOf(Soldier(0, -0.6f), 0.0f);
    const float met[3] = {0, 11.2f, -0.55f};
    const auto within = [&](const float* at) {
        const float way[3] = {at[0] - eye[0], at[1] - eye[1], at[2] - eye[2]};
        return knifestrike::WithinAim(way, facing, 30.0f);
    };
    float p[3] = {}, was[3] = {};
    int tries = 0;
    bool found = false;
    for (int k = 0; !found && knifehit::AimPoint(body, met, k, p); ++k) {
        found = within(p);
        if (!found)
            std::memcpy(was, p, sizeof(was));
        ++tries;
    }
    const bool nearest = found && !within(met) && p[1] > met[1] && p[1] - was[1] < 0.07f;
    const float foundAt = p[1] - 10.0f;
    const knifehit::Body low = knifehit::BodyOf(Soldier(0, -0.4f, 2, 1, 0), 0.0f);
    const float lowMet[3] = {0, 10.2f, -0.4f};
    bool none = true;
    int ends = 0;
    for (; ends < 200 && knifehit::AimPoint(low, lowMet, ends, p); ++ends)
        none = none && !within(p);
    Report("A1", "a stab at the chest outside the aim's limit: the nearest point of him within it; a man at one's feet has none, and the tries end",
           nearest && none && ends < 60, "found after %d at %.2f m high (the stab %.2f), at one's feet none in %d", tries, foundAt, met[1] - 10.0f, ends);
    const float back[3] = {0, 11.6f, 0};
    const float behind = knifehit::FacingOff(Soldier(0, -1, 0, 0, -1), back), side = knifehit::FacingOff(Soldier(0, -1, 0, 1, 0), back),
                front = knifehit::FacingOff(Soldier(0, -1, 0, 0, 1), back);
    Man blind = Soldier(0, -1);
    blind.faced = false;
    using knifehit::MayTakedown;
    Report("F1", "from behind and his side (past 75 degrees), or his facing not known: kept for the game's takedown; from the front not",
           MayTakedown(behind) && MayTakedown(side) && MayTakedown(76.0f) && MayTakedown(75.0f) && !MayTakedown(front) && !MayTakedown(60.0f) &&
               knifehit::FacingOff(blind, back) < 0 && MayTakedown(knifehit::FacingOff(blind, back)) && MayTakedown(std::nanf("")),
           "%.0f, %.0f, %.0f degrees", behind, side, front);
    {
        knifehit::Refused w;
        knifehit::Refuse(w, 7, 3);
        knifehit::Refuse(w, 7, 3);
        knifehit::Refuse(w, 9, 3);
        using knifehit::Before;
        const bool was = knifehit::WasRefused(w, 7, 3) && knifehit::WasRefused(w, 9, 3) && !knifehit::WasRefused(w, 8, 3) && !knifehit::WasRefused(w, 7, 4) &&
                         !knifehit::WasRefused(w, 0, 3);
        const bool order = Before(false, 0.9f, true, 0.1f) && !Before(true, 0.1f, false, 0.9f) && Before(false, 0.2f, false, 0.5f) && Before(true, 0.2f, true, 0.5f);
        Report("C1", "the man asked about: in the open before one behind a wall, then the first the sweep comes to; a new swing afresh", was && order, "%d %d", was,
               order);
    }
    const float to[3] = {0, 11.65f, -1};
    Report("W1", "a wall before the point stops it; his own skin just before it, and nothing met, don't",
           knifehit::WallBefore(true, 0.5f, eye, to) && !knifehit::WallBefore(true, 0.95f, eye, to) && !knifehit::WallBefore(false, 0.0f, eye, to), "ok");
}

// The game's side: 30 steps a second, each taking the velocity added (and clearing it), stopped at a wall.
struct Sim {
    Man m = Soldier(0, -1);
    float add[3] = {};
    float wall = 1e9f;       // how far he can go
    double stepAt = 0.0;
    int given = 0;
    void Till(double t) {
        for (; stepAt <= t; stepAt += 1.0 / 30.0) {
            for (int i = 0; i < 3; ++i)
                m.at[i] += add[i] / 30.0f, add[i] = 0.0f;
            if (m.at[2] < -1.0f - wall)
                m.at[2] = -1.0f - wall;
        }
    }
};
knifehit::PushOut Run(knifehit::Push& p, Sim& s, double fps, double hurtAt, double sceneAt = 1e9, double deadAt = 1e9, double* tookS = nullptr) {
    knifehit::PushOut last;
    knifehit::PushPressed(p, 1000);
    for (double t = 0.0; t < 3.0 && p.on; t += 1.0 / fps) {
        s.Till(t);
        if (t >= hurtAt)
            s.m.health = 0.0f + 60.0f;
        if (t >= deadAt)
            s.m.live = false;
        const knifehit::PushOut o = knifehit::PushStep(p, 1000 + static_cast<uint64_t>(t * 1000.0), true, s.m, t >= sceneAt);
        if (o.give && knifehit::Length(s.add) < 0.01f)
            std::memcpy(s.add, o.velocity, sizeof(s.add)), ++s.given;
        if (o.hurtNow)
            last.hurtNow = true, last.took = o.took, last.hurtMs = o.hurtMs;
        last.end = o.end;
        if (tookS)
            *tookS = t;
    }
    s.Till(4.0);
    return last;
}

void Pushes() {
    const float way[3] = {0, 0, -1};
    {
        bool ok = true;
        char said[300] = "";
        for (const double fps : {60.0, 72.0, 144.0})
            for (const float speed : {2.0f, 3.5f, 6.0f}) {
                Sim s;
                knifehit::Push p;
                knifehit::PushBegin(p, s.m, way, speed, 1.0f, false);
                const knifehit::PushOut o = Run(p, s, fps, 0.08);
                const float moved = -1.0f - s.m.at[2], want = knifehit::PushFar(speed, 1.0f);
                ok = ok && std::fabs(moved - want) < 0.08f && o.end == knifehit::End::kMoved && o.hurtNow && o.took == 40.0f;
                if (fps == 72.0)
                    std::snprintf(said + std::strlen(said), sizeof(said) - std::strlen(said), "%.1f m/s: %.2f m of %.2f in %d steps; ", speed, moved, want, s.given);
            }
        Report("P1", "moved as far as the swing's speed is worth at 60, 72 and 144 pictures a second, never past it by a step's way", ok, "%s", said);
    }
    {
        Sim s;
        s.wall = 0.1f;
        knifehit::Push p;
        double t = 0.0;
        knifehit::PushBegin(p, s.m, way, 5.0f, 1.0f, false);
        const knifehit::PushOut o = Run(p, s, 72.0, 0.08, 1e9, 1e9, &t);
        Report("P2", "a wall behind him: held there, over in its time", o.end == knifehit::End::kTime && t < 0.6 && std::fabs(s.m.at[2] + 1.1f) < 1e-3f,
               "%s after %.2f s", knifehit::EndWord(o.end), t);
    }
    {
        Sim early;
        knifehit::Push p;
        knifehit::PushBegin(p, early.m, way, 3.0f, 1.0f, true);
        knifehit::PushPressed(p, 1000);
        const bool still = !knifehit::PushStep(p, 1200, true, early.m, false).give;
        early.m.health = 50.0f;
        const bool then = knifehit::PushStep(p, 1320, true, early.m, false).give;
        Sim none;
        knifehit::Push q;
        knifehit::PushBegin(q, none.m, way, 3.0f, 1.0f, true);
        const knifehit::PushOut o = Run(q, none, 72.0, 1e9);
        Report("P3", "waiting for the game's hit: no step before it took health, then moved; none took any: nothing moved, said",
               still && then && o.end == knifehit::End::kNoHit && none.given == 0, "%d %d, %s", still, then, knifehit::EndWord(o.end));
    }
    {
        Sim s;
        knifehit::Push p;
        knifehit::PushBegin(p, s.m, way, 3.0f, 1.0f, false);
        const bool unpressed = !knifehit::PushStep(p, 5000, true, s.m, false).give && p.on;
        const knifehit::PushOut dead = Run(p, s, 72.0, 0.05, 1e9, 0.1);
        Sim s2;
        knifehit::Push p2;
        knifehit::PushBegin(p2, s2.m, way, 3.0f, 1.0f, false);
        const knifehit::PushOut scene = Run(p2, s2, 72.0, 1e9, 0.05);
        Report("P4", "never pressed: nothing; dead or a scene: over at once", unpressed && dead.end == knifehit::End::kGone && scene.end == knifehit::End::kScene,
               "%s; %s", knifehit::EndWord(dead.end), knifehit::EndWord(scene.end));
    }
    {
        const float eye[3] = {0, 1.6f, 0}, at[3] = {0, 0, -1}, right[3] = {2, 1, 0}, back[3] = {0.5f, 0, 1}, pull[3] = {0, 0, 1}, down[3] = {0, -1, 0};
        float r[3], b[3], u[3], d[3], n[3];
        knifehit::PushWay(right, eye, at, r);
        knifehit::PushWay(back, eye, at, b);
        knifehit::PushWay(pull, eye, at, u);
        knifehit::PushWay(down, eye, at, d);
        knifehit::PushWay(nullptr, eye, eye, n);
        Report("P5", "the way: a slash's its own, level; never toward the player; none of its own, straight away; on top of him, none",
               r[0] > 0.999f && b[0] > 0.999f && std::fabs(b[2]) < 1e-3f && u[2] < -0.999f && d[2] < -0.999f && n[0] == 0.0f && n[2] == 0.0f, "ok");
    }
    Report("P6", "how far by the speed and \"knifepush\"",
           std::fabs(knifehit::PushFar(2, 1) - 0.204f) < 0.001f && std::fabs(knifehit::PushFar(5, 1) - 0.45f) < 0.001f && knifehit::PushFar(5, 0) == 0.0f &&
               knifehit::PushFar(20, 3) == knifehit::kPushMost && knifehit::PushFast(1) == 1.5f && knifehit::PushFast(9) == 3.0f,
           "2 m/s %.2f m, 5 m/s %.2f m", knifehit::PushFar(2, 1), knifehit::PushFar(5, 1));
    Report("D1", "the shot's delay changed only when it reads as the game's",
           knifehit::DelayGames(0.3f) && !knifehit::DelayGames(0.0f) && !knifehit::DelayGames(knifehit::kFastDelay) && !knifehit::DelayGames(1.0f) &&
               !knifehit::DelayGames(std::nanf("")) && knifehit::kDelayAt == 0xAC && knifehit::kProjectileAt == 0x98 && knifehit::ImpulseGames(20, 100, 1) &&
               !knifehit::ImpulseGames(20, 100, 0) && !knifehit::ImpulseGames(20, 0, 1) && !knifehit::ImpulseGames(std::nanf(""), 100, 1), "ok");
}

struct Image {
    std::map<uint32_t, uint8_t> bytes;
    void Put(uint32_t at, const void* v, size_t n) {
        for (size_t i = 0; i < n; ++i)
            bytes[at + static_cast<uint32_t>(i)] = static_cast<const uint8_t*>(v)[i];
    }
    void W(uint32_t at, uint32_t v) { Put(at, &v, 4); }
    void F(uint32_t at, float x, float y, float z) {
        const float v[3] = {x, y, z};
        Put(at, v, 12);
    }
    bool operator()(uint32_t at, void* out, size_t n) const {
        for (size_t i = 0; i < n; ++i) {
            const auto it = bytes.find(at + static_cast<uint32_t>(i));
            if (it == bytes.end())
                return false;
            static_cast<uint8_t*>(out)[i] = it->second;
        }
        return true;
    }
};

void Reads() {
    constexpr uint32_t kS = 0x10000, kP = 0x20000, kProxy = 0x30000, kPhantom = 0x40000, kMotion = 0x50000, kRigid = 0x60000, kSv = 0xAA00, kPv = 0xBB00;
    Image m;
    const float health = 80.0f;
    m.W(kS, kSv), m.Put(kS + 0x20, &health, 4), m.W(kS + 0xA4, 2), m.W(kS + 0x194, kP);
    m.W(kS + 0xA0, 0x0A5B1230);  // (another thing of his data's: never his side)
    m.W(kP, kPv), m.W(kP + 0x60, kProxy), m.W(kP + 0x78, 1), m.W(kP + 0x7C, 1), m.W(kP + 0xE0, 0), m.F(kP + 0x120, 0.6f, 0.0f, 0.8f);
    m.W(kProxy + 0x60, kPhantom), m.F(kProxy + 0x40, 1, 2, 3), m.W(kPhantom + 0x18, kMotion), m.F(kMotion + 0x30, 5, 6, 7);
    Man a, b, c;
    const bool proxy = knifehit::ReadSoldier(m, kS, kSv, kPv, true, a) && a.live && a.pose == 1 && a.team == 2 && a.health == 80.0f && a.at[2] == 7.0f &&
                       a.velocity[0] == 1.0f && a.faced && std::fabs(a.forward[2] + 0.8f) < 1e-3f && std::fabs(a.forward[0] + 0.6f) < 1e-3f;  // (his front: the other way)
    const bool noTeam = knifehit::ReadSoldier(m, kS, kSv, kPv, false, b) && b.team == -1;
    Image r = m;
    r.W(kP + 0xE0, kRigid), r.F(kRigid + 0x120, 8, 9, 10), r.F(kRigid + 0x1B0, 0, 0, 4), r.W(kP + 0x78, 0);
    const bool rigid = knifehit::ReadSoldier(r, kS, kSv, kPv, true, c) && !c.live && c.at[0] == 8.0f && c.velocity[2] == 4.0f;
    Image other = m, bad = m;
    other.W(kS, kSv + 4);
    bad.F(kMotion + 0x30, std::nanf(""), 0, 0);
    Man d;
    const bool refused = !knifehit::ReadSoldier(other, kS, kSv, kPv, true, d) && !knifehit::ReadSoldier(bad, kS, kSv, kPv, true, d) &&
                         !knifehit::ReadSoldier(m, 0, kSv, kPv, true, d) && !knifehit::Prove(m, kSv, kPv).place;
    Report("R1", "a soldier read by his proxy and by a rigid body; another's vtable, no number, none, no code: refused", proxy && noTeam && rigid && refused,
           "%d %d %d %d", proxy, noTeam, rigid, refused);
}

// A soldier with his 8 capsules at (0, 10, -1), standing, facing the player: his right arm held out to the side, his feet 0.5 m apart.
constexpr uint32_t kBoneSoldier = 0x10000, kBoneList = 0x11000, kBoneOther = 0x12000, kBoneComp = 0x13000, kBoneData = 0x14000, kBoneSkel = 0x15000,
                   kBoneParts = 0x16010, kBoneCaps = 0x18000, kBoneV = 0xCC00;
struct Part {
    float at[3], axis[3], length, radius;
};
Image BoneImage(const Part* bones = nullptr) {
    const Part stands[9] = {{{0.2f, 11.45f, -1}, {1, 0, 0}, 0.28f, 0.1f},    {{-0.2f, 11.45f, -1}, {0, -1, 0}, 0.28f, 0.1f}, {{0, 11.05f, -1}, {0, 1, 0}, 0.3f, 0.25f},
                           {{0, 11.68f, -1}, {0, 1, 0}, 0.01f, 0.17f},      {{0.15f, 10.9f, -1}, {0, -1, 0}, 0.4f, 0.1f},   {{-0.15f, 10.9f, -1}, {0, -1, 0}, 0.4f, 0.1f},
                           {{0.25f, 10.48f, -1}, {0, -1, 0}, 0.43f, 0.1f},  {{-0.25f, 10.48f, -1}, {0, -1, 0}, 0.43f, 0.1f},
                           {{0, 11, -1}, {0, 1, 0}, 0.2f, 0.4f}};  // (the last for men far off alone)
    const Part* parts = bones ? bones : stands;
    Image m;
    const uint32_t zero = 0;
    m.W(kBoneSoldier + 0x08, 1u << 18), m.W(kBoneSoldier + 0x1C, kBoneList);
    m.W(kBoneList, kBoneSoldier), m.W(kBoneList + 4, 2u << 8), m.W(kBoneList + 0x10, kBoneOther), m.W(kBoneList + 0x20, kBoneComp);
    m.W(kBoneOther, 0xDD00), m.W(kBoneComp, kBoneV), m.W(kBoneComp + 0x10, kBoneData), m.W(kBoneComp + 0x40, kBoneCaps);
    m.W(kBoneData + 0x60, kBoneSkel), m.W(kBoneSkel + 0x0C, kBoneParts), m.W(kBoneParts - 4, 9);
    for (uint32_t i = 0; i < 9; ++i) {
        const Part& p = parts[i];
        const uint32_t part = kBoneParts + i * 0x90, cap = kBoneCaps + i * 0x50;
        const float size[2] = {p.length, p.radius};
        const uint8_t hi = i < 8, holds = 1;
        for (uint32_t w = 0; w < 0x50; w += 4)
            m.Put(cap + w, &zero, 4);
        m.Put(part + 0x30, size, 8), m.Put(part + 0x80, &hi, 1), m.Put(cap + 0x40, &holds, 1);
        m.F(cap + 0x10, p.axis[0], p.axis[1], p.axis[2]), m.F(cap + 0x30, p.at[0], p.at[1], p.at[2]);
    }
    return m;
}
void BonesCheck() {
    Man man = Soldier(0, -1);
    man.entity = kBoneSoldier;
    const Image m = BoneImage();
    knifebones::Parts bones;
    const bool read = knifebones::Read(m, man, kBoneV, bones) && bones.count == 8;
    const knifehit::Body one = knifehit::BodyOf(man, 0.0f);
    float p[3] = {}, along = 0.0f;
    const auto meets = [&](float x, float y, bool& whole) {
        const float g[3] = {x, y, -0.8f}, t[3] = {x, y, -1.0f};
        whole = knifehit::Meets(nullptr, nullptr, g, t, one, p);
        return knifebones::Meets(nullptr, nullptr, g, t, bones, p, &along);
    };
    bool wholeArm = false, wholeGap = false, wholeChest = false;
    const bool arm = meets(0.42f, 11.45f, wholeArm), gap = meets(0.0f, 10.4f, wholeGap), chest = meets(0.0f, 11.2f, wholeChest);
    // A slash from the side at his arm's height, 0.6 m between two frames: the arm comes before the chest.
    const float g0[3] = {0.8f, 11.45f, -0.8f}, t0[3] = {0.8f, 11.45f, -1}, g1[3] = {0.2f, 11.45f, -0.8f}, t1[3] = {0.2f, 11.45f, -1};
    const bool slash = knifebones::Meets(g0, t0, g1, t1, bones, p, &along) && p[0] > 0.45f;
    Report("N1", "bone by bone: an arm held out met, between his legs nothing, his chest met; a slash's first of him his arm",
           read && arm && !wholeArm && !gap && wholeGap && chest && wholeChest && slash, "%d bones; arm %d (one capsule %d), the gap %d (%d), slash at %.2f",
           bones.count, arm, wholeArm, gap, wholeGap, p[0]);
    knifebones::Parts none;
    Man away = man;
    away.at[0] = 1.5f;
    Image bad = m, few = m, other = m, gone = m;
    bad.F(kBoneCaps + 0x50 * 2 + 0x30, std::nanf(""), 0, 0);
    const uint8_t no = 0;
    for (uint32_t i = 0; i < 5; ++i)
        few.Put(kBoneCaps + 0x50 * i + 0x40, &no, 1);
    other.W(kBoneList, 0x999);
    for (uint32_t i = 0; i < 8; ++i)
        gone.Put(kBoneCaps + 0x50 * i + 0x40, &no, 1);
    uint32_t found = 0;
    const bool refused = !knifebones::Read(m, away, kBoneV, none) && !knifebones::Read(bad, man, kBoneV, none) && !knifebones::Read(few, man, kBoneV, none) &&
                         !knifebones::Read(other, man, kBoneV, none) && !knifebones::Read(gone, man, kBoneV, none) && !knifebones::Read(m, man, 0, none) &&
                         none.count == 0 && !knifebones::Component(m, kBoneSoldier, 0, &found) && !knifebones::Prove(m, kBoneV);
    Report("N2", "not his own, old, too few, no number, his list another's, nothing proved: none of it", refused, "%d", refused);

    // Men who lie, kneel and bend with the stance "standing" (the game, 2026-12-22, 08:54:46, 08:58:55, 09:00:19): the arms, the spine, the head, the thighs, the shins, as they're
    // drawn. One lies on his back along x, his head 1.3 m from his place; one kneels, sunk together; one stands bent forward, level from the hips, an arm hanging.
    const Part lies[9] = {{{0.95f, 10.15f, -0.78f}, {0, 0, 1}, 0.28f, 0.1f},  {{0.95f, 10.15f, -1.22f}, {0, 0, -1}, 0.28f, 0.1f}, {{0.55f, 10.2f, -1}, {1, 0, 0}, 0.3f, 0.2f},
                          {{1.3f, 10.2f, -1}, {1, 0, 0}, 0.01f, 0.17f},       {{0.3f, 10.15f, -0.88f}, {-1, 0, 0}, 0.4f, 0.1f},   {{0.3f, 10.15f, -1.12f}, {-1, 0, 0}, 0.4f, 0.1f},
                          {{-0.15f, 10.12f, -0.88f}, {-1, 0, 0}, 0.43f, 0.1f}, {{-0.15f, 10.12f, -1.12f}, {-1, 0, 0}, 0.43f, 0.1f}, {{0.4f, 10.2f, -1}, {1, 0, 0}, 0.2f, 0.4f}};
    const Part kneels[9] = {{{0.22f, 10.85f, -0.95f}, {0, -1, 0}, 0.28f, 0.1f}, {{-0.22f, 10.85f, -0.95f}, {0, -1, 0}, 0.28f, 0.1f}, {{0, 10.5f, -1}, {0, 1, 0}, 0.3f, 0.2f},
                            {{0, 11.12f, -0.9f}, {0, 1, 0}, 0.01f, 0.17f},      {{0.12f, 10.45f, -1}, {0, -0.6f, 0.8f}, 0.4f, 0.1f}, {{-0.12f, 10.45f, -1}, {0, -0.6f, 0.8f}, 0.4f, 0.1f},
                            {{0.12f, 10.12f, -0.7f}, {0, 0, -1}, 0.43f, 0.1f},  {{-0.12f, 10.12f, -0.7f}, {0, 0, -1}, 0.43f, 0.1f},  {{0, 10.6f, -1}, {0, 1, 0}, 0.2f, 0.4f}};
    const Part bends[9] = {{{0.2f, 10.95f, -0.45f}, {0, -1, 0}, 0.28f, 0.1f}, {{-0.2f, 10.95f, -0.45f}, {0, -1, 0}, 0.28f, 0.1f}, {{0, 11.0f, -0.9f}, {0, 0, 1}, 0.3f, 0.2f},
                           {{0, 11.0f, -0.2f}, {0, 0, 1}, 0.01f, 0.17f},      {{0.15f, 10.9f, -1}, {0, -1, 0}, 0.4f, 0.1f},       {{-0.15f, 10.9f, -1}, {0, -1, 0}, 0.4f, 0.1f},
                           {{0.15f, 10.48f, -1}, {0, -1, 0}, 0.43f, 0.1f},    {{-0.15f, 10.48f, -1}, {0, -1, 0}, 0.43f, 0.1f},    {{0, 11, -0.8f}, {0, 0, 1}, 0.2f, 0.4f}};
    const auto blade = [&](const Part* how, float x, float y, float z, float dx, float dy, float dz, bool& body) {
        const float g[3] = {x, y, z}, t[3] = {x + dx, y + dy, z + dz};
        knifebones::Parts b;
        body = knifehit::Meets(nullptr, nullptr, g, t, one, p);
        return knifebones::Read(BoneImage(how), man, kBoneV, b, true) && b.count == 8 ? knifebones::Meets(nullptr, nullptr, g, t, b, p, &along) ? 1 : 0 : -1;
    };
    bool up[3] = {}, in[3] = {};
    // A metre over the one lying; 0.2 m before the kneeling one's head; 10 cm beside the bent one's arm, over his place's round shape. Then through each of them.
    const int over = blade(lies, 0.0f, 11.2f, -0.8f, 0, 0, -0.2f, up[0]), before = blade(kneels, 0.0f, 11.5f, -0.85f, 0, 0, -0.2f, up[1]), beside = blade(bends, 0.0f, 11.45f, -0.8f, 0, 0, -0.2f, up[2]);
    const int inHim = blade(lies, 0.7f, 10.5f, -1.0f, 0, -0.25f, 0, in[0]), inHead = blade(kneels, 0.0f, 11.12f, -0.6f, 0, 0, -0.25f, in[1]), inBack = blade(bends, 0.0f, 11.3f, -0.6f, 0, -0.2f, 0, in[2]);
    knifebones::Parts lying;
    const bool thrown = !knifebones::Read(BoneImage(lies), man, kBoneV, lying);  // (as the server's: a part 1.3 m off his place, none of them)
    Man elsewhere = man;
    elsewhere.at[0] = 2.0f;
    const bool notHis = !knifebones::Read(BoneImage(lies), elsewhere, kBoneV, lying, true);
    Report("N3", "men lying, kneeling and bent, their stance \"standing\": a blade over or beside them meets nothing where the one upright shape is met; through them it meets",
           !over && !before && !beside && up[0] && up[1] && up[2] && inHim == 1 && inHead == 1 && inBack == 1 && thrown && notHis,
           "over the one lying %d (the upright shape %d), before the kneeling one's head %d (%d), over the bent one %d (%d); in them %d %d %d; as the server's none %d, another place's none %d",
           over, up[0], before, up[1], beside, up[2], inHim, inHead, inBack, thrown, notHis);
}

bool Slurp(const std::string& path, std::string& out) {
    std::ifstream f(path, std::ios::binary);
    if (!f)
        return false;
    std::ostringstream s;
    s << f.rdbuf();
    out = s.str();
    std::string t;
    for (const char c : out)
        if (c != '\r')
            t += c;
    out = t;
    return !out.empty();
}
std::string OwnFolder() {
    char self[MAX_PATH] = {};
    GetModuleFileNameA(nullptr, self, MAX_PATH);
    const std::string s = self;
    return s.substr(0, s.find_last_of("\\/") + 1);
}

void Code() {
    constexpr uint32_t kBase = 0x400000;
    char* dumps = nullptr;
    size_t n = 0;
    _dupenv_s(&dumps, &n, "KNIFEHIT_DUMPS");
    const std::string folder = dumps ? std::string(dumps) + "\\" : OwnFolder();
    std::free(dumps);
    for (const gamebuild::Build build : {gamebuild::kOriginal, gamebuild::kUpdate1210}) {
        const bool original = build == gamebuild::kOriginal;
        const char* const id = original ? "X1" : "X2";
        const char* const file = original ? "bf3_mem.exe" : "bf3_mem_20261210_update.exe";
        std::ifstream f(folder + file, std::ios::binary);
        std::vector<char> bytes;
        if (f)
            bytes.assign(std::istreambuf_iterator<char>(f), std::istreambuf_iterator<char>());
        if (bytes.size() < 0x2000000) {
            std::printf("SKIP %-3s no %s beside the test: the game's code not checked\n", id, file);
            continue;
        }
        const auto read = [&](uint32_t at, void* out, size_t size) {
            if (at < kBase || at - kBase > bytes.size() || size > bytes.size() - (at - kBase))
                return false;
            std::memcpy(out, bytes.data() + (at - kBase), size);
            return true;
        };
        const uint32_t soldier = kBase + static_cast<uint32_t>(gamebuild::Rva(0x1CE1268).In(build)),
                       physics = kBase + static_cast<uint32_t>(gamebuild::Rva(0x1C7FBD8).In(build));
        // (The bones' component's vtable by its type's name, as the mod finds it from a soldier's list.)
        uint32_t found[2] = {};  // the server's, and the client's (the men as they're drawn)
        for (size_t at = 0x1C00000; at + 4 < bytes.size() && at < 0x1F00000 && !(found[0] && found[1]); at += 4) {
            uint32_t f0 = 0;
            std::memcpy(&f0, bytes.data() + at, 4);
            if (f0 > kBase + 0x1000 && f0 < kBase + 0x1B00000 && static_cast<uint8_t>(bytes[f0 - kBase]) == 0xB8 &&
                poseread::Word(read, kBase + static_cast<uint32_t>(at) + 4) != 0)
                for (int drawn = 0; drawn < 2; ++drawn)
                    if (!found[drawn] && poseread::TypeNamed(read, kBase + static_cast<uint32_t>(at), drawn ? knifebones::kDrawnType : knifebones::kType))
                        found[drawn] = kBase + static_cast<uint32_t>(at);
        }
        const uint32_t bones = found[0];
        const bool boneCode = bones && knifebones::Prove(read, bones) && !knifebones::Prove(read, soldier) && found[1] && knifebones::Prove(read, found[1], true) &&
                              !knifebones::Prove(read, found[1]) && !knifebones::Prove(read, bones, true) && !knifebones::Prove(read, soldier, true);
        const knifehit::Proof p = knifehit::Prove(read, soldier, physics), wrong = knifehit::Prove(read, soldier + 4, physics);
        Report(id, "the game's code for a soldier's place, side, push and bones as read, and not by a vtable a slot off",
               p.place && p.team && p.push && !wrong.place && boneCode, "%s: place %d, side %d, push %d, bones %d (%08X, the drawn men's %08X); a slot off %d", file,
               p.place, p.team, p.push, boneCode, bones, found[1], wrong.place);
    }
}

void Source() {
    std::string react, hands, skin, input;
    bool read = false;
    for (const std::string& root : {OwnFolder() + "..\\src\\", std::string("src\\")})
        read = read || (Slurp(root + "knifereact.cpp", react) && Slurp(root + "hands.cpp", hands) && Slurp(root + "skin.cpp", skin) && Slurp(root + "input.cpp", input));
    const auto has = [](const std::string& s, const char* w) { return s.find(w) != std::string::npos; };
    const auto before = [](const std::string& s, const char* a, const char* b) {
        const size_t i = s.find(a);
        return i != std::string::npos && s.find(b, i) != std::string::npos;
    };
    const bool handsOk = before(hands, "knifereact::Frame(g_strike, in);", "if ((mode == knifestrike::kModeOff && !stabkillrun::On()) || in.hand < 0) {") &&
                         before(hands, "knifereact::Answer(g_strike, i, b, in);", "const bool made = b.status == 1") &&
                         before(hands, "knifereact::AimPoint(b, k, b.point)", "const knifestrike::Out o = stabkillrun::Step(g_strike, in, knifestrike::Step(g_strike, in));") &&
                         before(hands, "knifereact::Blade(g_strike, in);", "knifereact::Struck(o, in);") && has(hands, "knifereact::Pressed(pressed);") &&
                         before(hands, "    knifereact::Always();", "    ReadTuning();\n    ReadPouchTuning();");
    const bool skinOk = has(skin, "knifereact::WordSwing(mode, weaponwords::WordAt(ks + 10, \"prompts\") != nullptr) && !sawKnifeStrike") &&
                        has(skin, "if (knifereact::Word(line)) {") && has(skin, "if (knifereact::WordsEnd(sawKnifeSwing)) {") &&
                        has(skin, "hands::SetKnifeStrike(swings ? knifestrike::kModeAll : knifestrike::kModeOff);");
    const bool reactOk = has(react, "knifehit::Length(add) < 0.01f && WriteFloats(at, o.velocity, 3)") && has(react, "now == l.now)") &&
                         has(react, "if (Fast() && !takedown)") && has(react, "!c.again && in.nowMs >= c.at && in.nowMs - c.at < kHoldMs") &&
                         has(react, "!g_words.early || takedown || !enemy || !g_met.clear") && has(react, "s.armed && !waits") &&
                         has(react, "b.entity = c.entity;") && has(react, "who >= 0 && Body() && BonesOf(near_.man[who], bones)) {\n            b.hit = false;\n            return;") &&
                         has(react, "knifebones::Read(g_read, drawn, v, bones, true)");
    const bool inputOk = has(input, "return KnifeFireOf(o, strike);") && has(input, "KnifeAloneSend(KnifeFireOf(o, strike));") &&
                         before(input, "        KnifeAloneSend(false);\n        KnifeMeleeSend(false);", "knifeswing::Stop(g_knifeSwing);");
    Report("S1", "the wiring, off by default", read && handsOk && skinOk && reactOk && inputOk && !knifehit::kOnByDefault, "read %d, hands %d, skin %d, react %d, input %d",
           read, handsOk, skinOk, reactOk, inputOk);
}

void Time() {
    std::vector<Man> men;
    for (int i = 0; i < 12; ++i)
        men.push_back(Soldier(-2.0f + 0.3f * i, -2.0f, i % 3));
    // (The best of 40 short runs, by the thread's own time: a machine busy with other work isn't the blade's time.)
    int met = 0;
    const double us = owntime::Quickest(40, 500, [&](int i) {
        const float x = 0.004f * (i % 500), g0[3] = {x, 11, -1.6f}, t[3] = {x, 11, -1.8f}, g1[3] = {x + 0.1f, 11, -1.6f}, t1[3] = {x + 0.1f, 11, -1.8f};
        float p[3];
        for (const Man& m : men)
            met += knifehit::Meets(g0, t, g1, t1, knifehit::BodyOf(m, 0.0f), p);
    });
    // His bones read and tried, 12 men's worth of a frame, from this test's own image (a map: far slower than the game's memory).
    knifebones::Parts bones;
    Man boned = Soldier(0, -1);
    boned.entity = kBoneSoldier;
    knifebones::Read(BoneImage(), boned, kBoneV, bones);
    const double ub = owntime::Quickest(40, 100, [&](int k) {
        const float x = 0.02f * (k % 100) - 1.0f, g0[3] = {x, 11, -1.6f}, t[3] = {x, 11, -1.8f}, g1[3] = {x + 0.1f, 11, -1.6f}, t1[3] = {x + 0.1f, 11, -1.8f};
        float p[3], s = 0.0f;
        for (int i = 0; i < 12; ++i)
            met += knifebones::Meets(g0, t, g1, t1, bones, p, &s);
    });
    Report("T2", "... and against every bone of 12 soldiers under 120 us", ub < 120.0, "%.2f us", ub);
    Report("T", "a frame's blade against 12 soldiers under 20 us", us < 20.0, "%.2f us (%d met)", us, met);
}

}  // namespace

int main() {
    Bodies();
    Aim();
    Pushes();
    Reads();
    BonesCheck();
    Code();
    Source();
    Time();
    std::printf("\nknifehittest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
