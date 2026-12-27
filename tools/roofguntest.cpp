// The Abrams' roof .50 (src/roofgun.h: header only, as src/roofrun.cpp runs it; docs/research/roof-gun.md), without the game: a made-up tank and player
// (roofsim.h) run through the seat's own functions frame by frame at 72 Hz.
//   s  the seat told: both missions' rows, every other entry and vehicle none, a seat where he keeps his soldier none, a read missed held 0.25 s, "roofgun 0"
//   g  the geometry from the rows: the eye the camera at rest, the grips ahead of it and within an arm, each mount's ring 0.895 m from the turret's axis
//   h  the tank's transform: a sound one taken, broken ones refused; the ring's level frame there and back
//   f  the ring found from the game's camera whatever way the main turret stands, the camera's lean told from it, a camera away from it told; the ring read
//      in the game's own list of the vehicle's parts, the turret turning under a swinging gun
//   e  the eye on a tank that drives at 11 m/s, turns at 38 degrees a second and tips: on the ring, no swing with the gun
//   t  the hands take the gun without a jump, sweep it, tilt it; one hand; how far behind the gun runs; let go it stays
//   w  the tank turning under it: the ring riding it, keeping its heading, half and half; held and let go; nothing sent on a tank that stands
//   p  the picture: the body's heading whatever the tank and the gun do, the stick's turn, a stick held since before
//   r  the trigger: only a holding hand's, only pulled since
//   c  a scene in the seat: hands off, the gun waits, back the frame it ends; a scene that turns the gun; a scene with an ordinary camera
//   m  another player's mouse: other degrees a count, an inverted axis; a game that takes no mouse; a camera whose numbers don't hold
//   b  the arms' bones; l  weapon.txt's words; x  the wiring, read from the sources; z  the time
// The seat's parts run twice: the ring read, then the camera's guess alone ("turretring 0", or a list that can't be read).
// Usage: roofguntest (from the project's folder: x reads src\). The exit code is the number of failed checks.

#include <windows.h>

#include <cstdarg>
#include <cstdio>
#include <limits>
#include <string>

#include "../src/ringread.h"
#include "roofsim.h"

namespace {

using mountgun::kDeg;
using mountgun::V3;
using roofgun::Kind;
using roofsim::Apart;
using roofsim::Play;

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[768];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

mountgun::SeatRead Read(int entry, const char* name, bool controls = true) { return {true, true, entry, name, controls}; }

void SeatTold() {
    using roofgun::Tell;
    int m = 9;
    const bool both = Tell(Read(1, roofsim::kSp007), &m) == Kind::kGun && m == 0 && Tell(Read(2, roofsim::kRail), &m) == Kind::kGun && m == 1 &&
                      Tell(Read(2, roofsim::kSp007), &m) == Kind::kQuiet && m == 0 && Tell(Read(1, roofsim::kHumvee), &m) == Kind::kGun && m == 2 &&
                      Tell(Read(1, roofsim::kTruck), &m) == Kind::kGun && m == 3;
    int others = 0;
    for (int e = -1; e < 8; ++e) {
        others += e != 1 && e != 2 && Tell(Read(e, roofsim::kSp007)) != Kind::kNone;
        others += e != 2 && Tell(Read(e, roofsim::kRail)) != Kind::kNone;
        others += Tell(Read(e, "vehicles/humveearmored_spec/humveearmored_hmg_Mesh")) != Kind::kNone;
        others += Tell(Read(e, "vehicles/m1a2/m1abrams_Mesh")) != Kind::kNone;
        others += Tell(Read(e, nullptr)) != Kind::kNone;
        others += Tell(Read(e, roofsim::kSp007, false)) != Kind::kNone;
        others += e != 1 && (Tell(Read(e, roofsim::kHumvee)) != Kind::kNone || Tell(Read(e, roofsim::kTruck)) != Kind::kNone);
    }
    const mountgun::SeatRead foot{true, false, -1, nullptr, false}, missed{false, true, 1, roofsim::kSp007, true};
    Report("s1", "the roof gun of both tanks, the quiet seat, the Humvee's and the truck's guns, and nothing else",
           both && others == 0 && Tell(foot) == Kind::kNone && Tell(missed) == Kind::kNone && roofgun::AtRoofGun(Read(1, roofsim::kSp007)) &&
               !roofgun::AtRoofGun(Read(2, roofsim::kSp007)),
           "%d others taken", others);
    roofgun::Told t;
    roofgun::TellStep(t, Read(1, roofsim::kSp007), true, 10.0);
    roofgun::TellStep(t, missed, true, 10.2);
    const bool held = t.kind == Kind::kGun;
    roofgun::TellStep(t, Read(1, nullptr), true, 10.24);
    const bool named = t.kind == Kind::kGun;
    roofgun::TellStep(t, missed, true, 10.3);
    const bool gone = t.kind == Kind::kNone;
    roofgun::TellStep(t, Read(1, roofsim::kSp007), false, 11.0);
    Report("s2", "a read missed holds the seat a quarter of a second; roofgun 0 none at once", held && named && gone && t.kind == Kind::kNone, "%d %d %d", held, named,
           gone);
}

void GeometryRows() {
    for (int m = 0; m < roofgun::kTankMounts; ++m) {
        mountgun::Geometry g;
        const bool ok = roofgun::GeometryOf(m, roofgun::Words{}, g);
        const V3 cam = g.pivot + g.camera, grip = g.pivot + g.handle[0] - g.eye, other = g.pivot + g.handle[1] - g.eye;
        const V3 arm = roofgun::kMounts[m].ring - roofgun::kMounts[m].turret;
        const float r = std::sqrt(arm.x * arm.x + arm.z * arm.z);
        Report(m ? "g2" : "g1", "the rows: the eye at the camera's rest, the grips 0.44 m ahead and 0.27 m under it, the ring 0.895 m from the turret's axis",
               ok && mountgun::Length(cam - g.eye) < 0.001f && std::fabs(grip.z - 0.44f) < 0.01f && std::fabs(grip.y + 0.275f) < 0.01f && grip.x > other.x &&
                   std::fabs(grip.x - other.x - 0.127f) < 0.001f && std::fabs(r - 0.895f) < 0.002f && g.pitchMin < 0.0f && g.pitchMax > 0.0f,
               "eye off %.4f, the left grip (left %.3f, up %.3f, ahead %.3f) from it, r %.4f, pitch %.0f to %.0f", mountgun::Length(cam - g.eye), grip.x, grip.y,
               grip.z, r, g.pitchMin / kDeg, g.pitchMax / kDeg);
    }
    for (int m = roofgun::kTankMounts; m < roofgun::kMountCount; ++m) {
        // (the Humvee's M2 hangs 1.3 cm left of its camera; the truck's grips are 19 cm apart and nearer)
        mountgun::Geometry g;
        const bool ok = roofgun::GeometryOf(m, roofgun::Words{}, g), hmg = m == 2;
        const V3 cam = g.pivot + g.camera, grip = g.pivot + g.handle[0] - g.eye, other = g.pivot + g.handle[1] - g.eye;
        Report(hmg ? "g4" : "g5", hmg ? "the Humvee's rows: the eye at the camera's rest, the M2's grips where the tank's are from it" : "the truck's rows: the same, its own grips",
               ok && mountgun::Length(cam - g.eye) < 0.001f && std::fabs(grip.z - (hmg ? 0.417f : 0.343f)) < 0.01f && std::fabs(grip.y - (hmg ? -0.26f : -0.181f)) < 0.01f &&
                   std::fabs(grip.x - other.x - (hmg ? 0.127f : 0.19f)) < 0.001f && std::fabs(grip.x + other.x) < 0.03f && g.pitchMin < 0.0f && g.pitchMax > 0.0f,
               "eye off %.4f, the left grip (left %.3f, up %.3f, ahead %.3f) from it, pitch %.0f to %.0f", mountgun::Length(cam - g.eye), grip.x, grip.y, grip.z, g.pitchMin / kDeg,
               g.pitchMax / kDeg);
    }
    roofgun::Words w;
    w.grips[0] = 0.02f, w.grips[1] = 0.03f, w.grips[2] = -0.05f, w.eye[1] = 0.04f;
    mountgun::Geometry a, b;
    roofgun::GeometryOf(0, roofgun::Words{}, a);
    roofgun::GeometryOf(0, w, b);
    const V3 dl = b.handle[0] - a.handle[0], dr = b.handle[1] - a.handle[1], de = b.eye - a.eye;
    Report("g3", "roofplace moves both grips alike (outward each) and the eye",
           std::fabs(dl.x - 0.02f) < 1e-5f && std::fabs(dr.x + 0.02f) < 1e-5f && std::fabs(dl.y - 0.03f) < 1e-5f && std::fabs(dl.z + 0.05f) < 1e-5f &&
               std::fabs(de.y - 0.04f) < 1e-5f && !roofgun::GeometryOf(7, w, b) && !roofgun::GeometryOf(-1, w, b),
           "left %+.3f, right %+.3f", dl.x, dr.x);
}

void Hulls() {
    roofsim::Tank t;
    t.tip = 8.0f * kDeg, t.roll = -6.0f * kDeg, t.yaw = 2.0f;
    float m[16];
    t.Transform(m);
    roofgun::Hull h;
    const bool ok = roofgun::HullOf(m, t.at + V3{1, 3, 0}, h);
    const V3 p{0.3f, 2.5f, -0.7f};
    const float back = mountgun::Length(roofgun::IntoHull(h, roofgun::OutOfHull(h, p)) - p);
    int taken = 0;
    for (int k = 0; k < 6; ++k) {
        float b[16];
        std::memcpy(b, m, sizeof(b));
        V3 eye = t.at + V3{1, 3, 0};
        if (k == 0) b[5] = NAN;
        if (k == 1) b[8] *= 1.2f, b[9] *= 1.2f, b[10] *= 1.2f;
        if (k == 2) std::memcpy(b + 4, b + 8, 12);
        if (k == 3) eye = t.at + V3{40, 0, 0};
        if (k == 4) b[4] = -b[4], b[5] = -b[5], b[6] = -b[6];
        if (k == 5) std::memset(b, 0, sizeof(b));
        roofgun::Hull x;
        taken += roofgun::HullOf(b, eye, x);
    }
    Report("h1", "the tank's transform: a sound one taken, broken, far and upside-down ones refused", ok && back < 1e-4f && taken == 0, "%d broken ones taken", taken);
    // The mirrored first row (a transform whose x points right) gives the same hull.
    float r[16];
    std::memcpy(r, m, sizeof(r));
    r[0] = -r[0], r[1] = -r[1], r[2] = -r[2];
    roofgun::Hull mirrored;
    const bool same = roofgun::HullOf(r, t.at, mirrored) && mountgun::Length(mirrored.x - h.x) < 1e-5f;
    const V3 up = h.y, v{0.4f, -0.2f, 0.9f};
    const V3 there = roofgun::Unlevel(up, v);
    const float round = mountgun::Length(roofgun::Level(up, there) - v), upTo = mountgun::Length(roofgun::Unlevel(up, {0, 1, 0}) - up);
    Report("h2", "its axes whichever way the first row points; the ring's level frame there and back", same && round < 1e-5f && upTo < 1e-5f, "%.6f %.6f", round, upTo);
}

void RingFound() {
    mountgun::Geometry g;
    roofgun::GeometryOf(0, roofgun::Words{}, g);
    const roofgun::Mount& m = roofgun::kMounts[0];
    // Every way of the turret and the gun, the camera straight: the ring exactly, from the first build.
    float worst = 0.0f, worstLean = 0.0f, worstStep = 0.0f;
    for (int turret = -180; turret < 180; turret += 15)
        for (int gun = -180; gun < 180; gun += 10)
            for (const float lean : {0.0f, 0.11f, -0.11f}) {
                const V3 truth = m.turret + mountgun::Turn(turret * kDeg, m.ring - m.turret);
                const auto camera = [&](float yaw, float by) {
                    return truth + roofgun::CameraFromAxis(g, yaw, 0.1f) + mountgun::Turn(yaw, {-by, 0.0f, 0.0f});
                };
                roofgun::AxisFit f;
                V3 at = roofgun::FitAxis(f, m, g, camera(gun * kDeg, lean), gun * kDeg, 0.1f, 0.0f);
                const float off = mountgun::Length(at - truth);
                if (lean == 0.0f)
                    worst = std::fmax(worst, off);
                else
                    worstLean = std::fmax(worstLean, off);
                // The gun swung on over 60 degrees with the lean held: the axis settles on the truth and never jumps.
                V3 was = at;
                for (int k = 1; k <= 120; ++k) {
                    at = roofgun::FitAxis(f, m, g, camera((gun + 0.5f * k) * kDeg, lean), (gun + 0.5f * k) * kDeg, 0.1f, 1.0f / 72.0f);
                    worstStep = std::fmax(worstStep, mountgun::Length(at - was));
                    was = at;
                }
            }
    Report("f1", "the ring from the camera at the first build, whatever way the turret and the gun stand", worst < 0.002f && worstLean < 0.25f,
           "the worst %.1f mm; leaning 11 cm as the seat begins %.1f mm", worst * 1000.0f, worstLean * 1000.0f);
    Report("f2", "... and never a jump as the gun swings on (the picture's step a build)", worstStep < 0.10f, "%.1f mm", worstStep * 1000.0f);
    // The turret at the front, settled, then the gun swung to and fro with its lean: how far the axis wanders.
    roofgun::AxisFit f;
    const V3 home = m.ring;
    float wander = 0.0f, step = 0.0f, lean = 0.0f;
    V3 was = home;
    for (int k = 0; k < 72 * 20; ++k) {
        const float rate = 60.0f * std::sin(k / 72.0f * 1.3f), yaw = 90.0f * std::sin(k / 72.0f * 0.7f) * kDeg;
        lean += (rate / 60.0f * 0.11f - lean) * 0.09f;
        const V3 cam = home + roofgun::CameraFromAxis(g, yaw, 0.0f) + mountgun::Turn(yaw, {-lean, 0.0f, 0.0f});
        const V3 at = roofgun::FitAxis(f, m, g, cam, yaw, 0.0f, 1.0f / 72.0f);
        wander = std::fmax(wander, mountgun::Length(at - home));
        step = std::fmax(step, mountgun::Length(at - was));
        was = at;
    }
    Report("f3", "the camera leaning with the gun's swings doesn't carry the ring along", wander < 0.02f && step < 0.004f, "off %.1f mm at most, a build's step %.2f mm",
           wander * 1000.0f, step * 1000.0f);
    // A turret that turns while he's on it is followed.
    float behind = 0.0f;
    roofgun::AxisFit s;
    for (int k = 0; k < 72 * 6; ++k) {
        const float turret = std::fmin(k / 72.0f * 20.0f, 60.0f) * kDeg, yaw = turret + 0.3f;
        const V3 truth = m.turret + mountgun::Turn(turret, m.ring - m.turret);
        const V3 at = roofgun::FitAxis(s, m, g, truth + roofgun::CameraFromAxis(g, yaw, 0.0f), yaw, 0.0f, 1.0f / 72.0f);
        behind = std::fmax(behind, mountgun::Length(at - truth));
    }
    Report("f4", "the main turret turned under him: the ring followed", behind < 0.05f, "%.1f mm behind at most", behind * 1000.0f);
    roofgun::AxisFit a;
    roofgun::FitAxis(a, m, g, home + roofgun::CameraFromAxis(g, 0.2f, 0.0f), 0.2f, 0.0f, 0.01f);
    const bool here = !roofgun::Away(a);
    roofgun::FitAxis(a, m, g, home + roofgun::CameraFromAxis(g, 0.2f, 0.0f) + V3{0.0f, -0.6f, 0.0f}, 0.2f, 0.0f, 0.01f);
    const bool low = roofgun::Away(a);
    const float kept = a.turret;
    roofgun::FitAxis(a, m, g, home + roofgun::CameraFromAxis(g, 0.2f, 0.0f) + V3{1.0f, 0.0f, 1.0f}, 0.2f, 0.0f, 0.01f);
    const bool across = roofgun::Away(a) && a.turret == kept;
    // One on the ring's circle, but where the turret would have had to jump to: a scene's as well, till it has stood there a second (or a scripted scene is just over).
    const auto jumped = [&](float turret) { return m.turret + mountgun::Turn(turret, m.ring - m.turret) + roofgun::CameraFromAxis(g, 0.2f, 0.0f); };
    int waited = 0;
    bool waits = false;
    do {
        roofgun::FitAxis(a, m, g, jumped(1.5f), 0.2f, 0.0f, 0.01f);
        waits = roofgun::Away(a);
    } while (waits && ++waited < 500);
    roofgun::AxisFit n;
    roofgun::FitAxis(n, m, g, jumped(0.0f), 0.2f, 0.0f, 0.01f);
    n.anew = true;
    roofgun::FitAxis(n, m, g, jumped(1.5f), 0.2f, 0.0f, 0.01f);
    Report("f5", "a camera that isn't at the gunner's place is told, nothing learned from it; the turret elsewhere from one build to the next taken after a second, "
                 "or at once after a scripted scene",
           here && low && across && waited > 90 && waited < 110 && !roofgun::Away(n) && std::fabs(n.turret - 1.5f) < 1e-3f, "%d %d %d, %d builds", here, low, across, waited);
}

// The game's list of a made-up tank's parts: the hull's own, the main turret (turned) under a holder that stands off, the ring on it under one more, the gun; and others beside them.
struct Parts {
    static constexpr int kCount = 10;
    uint8_t entries[ringread::kEntry * kCount] = {};
    float own[16 * kCount] = {};
    void Put(int part, int parent, V3 at, float yaw = 0.0f, float pitch = 0.0f) {
        entries[ringread::kEntry * part + 12] = 0xFF, entries[ringread::kEntry * part + 13] = static_cast<uint8_t>(parent);
        const auto turned = [&](V3 v) { return mountgun::Turn(yaw, mountgun::Tilt(pitch, v)); };
        const V3 rows[4] = {turned({1, 0, 0}), turned({0, 1, 0}), turned({0, 0, 1}), at};
        for (int r = 0; r < 4; ++r)
            own[16 * part + 4 * r] = rows[r].x, own[16 * part + 4 * r + 1] = rows[r].y, own[16 * part + 4 * r + 2] = rows[r].z, own[16 * part + 4 * r + 3] = r == 3 ? 1.0f : 0.0f;
    }
    // A part's place in the world, as the game writes it: its own times its parent's, up to the hull.
    V3 World(int part, const roofgun::Hull& h) const {
        V3 at{own[16 * part + 12], own[16 * part + 13], own[16 * part + 14]};
        for (int p = ringread::ParentOf(entries, part); p != 0xFF; p = ringread::ParentOf(entries, p)) {
            const float* q = own + 16 * p;
            at = V3{at.x * q[0] + at.y * q[4] + at.z * q[8] + q[12], at.x * q[1] + at.y * q[5] + at.z * q[9] + q[13], at.x * q[2] + at.y * q[6] + at.z * q[10] + q[14]};
        }
        return roofgun::OutOfHull(h, at);
    }
    // Which way a part points in the vehicle's space (its third axis times its parents').
    V3 Ahead(int part) const {
        V3 v{own[16 * part + 8], own[16 * part + 9], own[16 * part + 10]};
        for (int p = ringread::ParentOf(entries, part); p != 0xFF; p = ringread::ParentOf(entries, p)) {
            const float* q = own + 16 * p;
            v = V3{v.x * q[0] + v.y * q[4] + v.z * q[8], v.x * q[1] + v.y * q[5] + v.z * q[9], v.x * q[2] + v.y * q[6] + v.z * q[10]};
        }
        return v;
    }
};

void HandsFor(Play& p, float yawDeg, float pitchDeg, int side);

void RingRead() {
    // Found by the files' own numbers alone, whatever way the turret and the ring have turned by then; its place in the world the tank's own.
    float off = 0.0f;
    int missed = 0, taken = 0, gunMissed = 0, gunTaken = 0;
    for (int m = 0; m < roofgun::kTankMounts; ++m)
        for (int k = 0; k < 24; ++k) {
            const roofgun::Mount& mount = roofgun::kMounts[m];
            const V3 arm = mount.ring - mount.turret, half{0.1f, 0.2f, -0.3f};
            const float turret[3] = {mount.turret.x, mount.turret.y, mount.turret.z}, on[3] = {arm.x, arm.y, arm.z};
            roofsim::Tank t;
            t.mount = m, t.turret = (k * 15.0f - 180.0f) * kDeg, t.yaw = k * 0.7f, t.tip = 0.05f * std::sin(k * 1.0f), t.roll = 0.04f * std::cos(k * 1.3f);
            Parts p;
            p.Put(0, 0xFF, {0.0f, 0.0f, 0.0f});
            p.Put(1, 0, {0.8f, 1.1f, 2.0f});           // (the driver's)
            p.Put(2, 0, half, 0.0f);                   // (a holder off the middle)
            p.Put(3, 2, mount.turret - half, t.turret);
            p.Put(4, 3, {0.0f, 0.3f, 1.5f}, 0.2f);     // (the cannon's)
            p.Put(5, 3, {arm.x, 0.0f, arm.z});
            p.Put(6, 5, {0.0f, arm.y, 0.0f}, 1.0f);    // (the ring, turned by its own gunner)
            p.Put(7, 6, {0.0f, 0.2f, 0.4f});
            p.Put(8, 0, {-0.5f, 1.5f, -2.0f});
            mountgun::Geometry geo;
            roofgun::GeometryOf(m, roofgun::Words{}, geo);
            const float gun[3] = {geo.pivot.x, geo.pivot.y, geo.pivot.z};
            p.Put(9, 6, geo.pivot);                    // (the gun on it, that goes up and down)
            const ringread::Found f = ringread::Find(Parts::kCount, p.entries, p.own, turret, on);
            missed += f.turret != 3 || f.ring != 6;
            // The gun itself, asked for by its pivot from the ring's axis; one that stands elsewhere, or not on this ring: the ring alone.
            const ringread::Found all = ringread::Find(Parts::kCount, p.entries, p.own, turret, on, gun);
            gunMissed += all.turret != 3 || all.ring != 6 || all.gun != 9;
            for (int no = 0; no < 2; ++no) {
                Parts without = p;
                without.Put(9, no ? 3 : 6, geo.pivot + V3{0.0f, no ? 0.0f : 0.05f, 0.0f});
                const ringread::Found alone = ringread::Find(Parts::kCount, without.entries, without.own, turret, on, gun);
                gunTaken += alone.ring != 6 || alone.gun >= 0;
            }
            if (f.ring >= 0)
                off = std::fmax(off, mountgun::Length(p.World(f.ring, t.Frame()) - t.Ring()));
            // Another vehicle's list, one whose parents run in a circle, one cut short: none.
            Parts other = p;
            other.Put(5, 3, {arm.x, 0.0f, arm.z + 0.1f});
            taken += ringread::Find(Parts::kCount, other.entries, other.own, turret, on).ring >= 0;
            Parts round = p;
            round.entries[ringread::kEntry * 2 + 13] = 3;
            taken += ringread::Find(Parts::kCount, round.entries, round.own, turret, on).ring >= 0;
            taken += ringread::Find(6, p.entries, p.own, turret, on).ring >= 0;
            Parts broken = p;
            broken.own[16 * 5 + 12] = std::numeric_limits<float>::quiet_NaN();
            taken += ringread::Find(Parts::kCount, broken.entries, broken.own, turret, on).ring >= 0;
        }
    Report("f6", "the turret and the ring found in the vehicle's list by where the files have them, its place in the world the tank's own; in no other list", missed == 0 && off < 1e-3f && taken == 0,
           "%d missed, %.2f mm off, %d taken for it", missed, off * 1000.0f, taken);
    Report("f9", "the gun on that ring found by its pivot; where none stands there, the ring alone", gunMissed == 0 && gunTaken == 0, "%d missed, %d taken for it", gunMissed, gunTaken);
    // Thunder Run's highway: the turret swung to and fro under him by its own gunner, up to 40 degrees a second, while he swings the gun: he stands on the ring all the way.
    float at[2] = {}, step[2] = {};
    int away[2] = {}, unread = 0;
    for (int read = 0; read < 2; ++read) {
        Play p;
        p.ringRead = read != 0;
        p.AtGun(1);
        p.TakeBoth();
        const float yaw0 = p.GunYaw();
        V3 was = roofgun::IntoHull(p.tank.Frame(), p.seen.b.axis) - roofgun::IntoHull(p.tank.Frame(), p.tank.Ring());
        for (int f = 1; f <= 72 * 40; ++f) {
            const float t = f / 72.0f, rate = 40.0f * kDeg * std::sin(0.37f * t) * (std::fmod(t, 7.0f) < 5.0f ? 1.0f : 0.0f);
            p.tank.turret = mountgun::Wrap(p.tank.turret + rate / 72.0f);
            HandsFor(p, yaw0 + 80.0f * std::sin(0.9f * t), 5.0f * std::sin(1.1f * t), -1);
            p.Frame(0.1f * std::sin(0.2f * t), 9.0f);
            const V3 now = p.seen.b.axis - p.tank.Ring();
            at[read] = std::fmax(at[read], mountgun::Length(now));
            step[read] = std::fmax(step[read], mountgun::Length(now - was));
            was = now;
            away[read] += p.seen.away;
            unread += read && !p.seen.ringRead;
        }
    }
    Report("f7", "the main turret turning under a swinging gun: he stands on the ring to the millimetre and it's never taken for a scene; by the camera's guess he stood far beside it", at[1] < 0.001f && step[1] < 0.001f && away[1] == 0 &&
               unread == 0 && at[0] > 0.10f,
           "%.2f mm off, %d frames a scene's; guessed %.0f cm and %d", at[1] * 1000.0f, away[1], at[0] * 100.0f, away[0]);
    // Not to be read for a moment, or read wrong: the guess goes on from where the ring last was, and no jump comes of it.
    Play p;
    p.AtGun(1);
    p.TakeBoth();
    float jump = 0.0f, wrong = 0.0f;
    V3 was = p.seen.b.axis - p.tank.Ring();
    for (int f = 1; f <= 72 * 20; ++f) {
        const float t = f / 72.0f;
        p.tank.turret = 1.2f * std::sin(0.4f * t);
        p.ringRead = f % 50 > 3;
        p.Frame(0.0f, 9.0f);
        const V3 now = p.seen.b.axis - p.tank.Ring();
        jump = std::fmax(jump, mountgun::Length(now - was)), wrong = std::fmax(wrong, mountgun::Length(now));
        was = now;
    }
    const V3 beside = roofgun::kMounts[1].ring + V3{0.0f, 0.0f, 0.2f}, low = roofgun::kMounts[1].ring + V3{0.0f, -0.3f, 0.0f};
    const bool refused = roofgun::OnCircle(roofgun::kMounts[1], roofgun::kMounts[1].ring) && !roofgun::OnCircle(roofgun::kMounts[1], low) && !roofgun::OnCircle(roofgun::kMounts[1], beside) &&
                         !roofgun::OnCircle(roofgun::kMounts[1], V3{});
    Report("f8", "four pictures in fifty without it: the guess goes on from where it was; a place off its circle is refused", jump < 0.03f && wrong < 0.03f && refused, "%.1f mm the worst step, %.1f mm off, %d", jump * 1000.0f,
           wrong * 1000.0f, refused);
}

// A gun whose ring stands on the vehicle itself (the Humvee's, the truck's): a made-up vehicle with holders at the very point the gun turns up and down on, that turn with it and never tip, one
// fast to the hull there, and the gun's own with more parts on it. The gun's own is told by the game's camera, once tipped and held; never before, never by a shaken camera, never another's.
void PartOfAGunAlone() {
    int right[2] = {}, early = 0, wrong = 0, nonesTold = 0, given = 0, asked[2] = {};
    float latest = 0.0f;
    for (int m = roofgun::kTankMounts; m < roofgun::kMountCount; ++m)
        for (int start = 0; start < 24; ++start)
            for (int without = 0; without < 2; ++without) {
                const roofgun::Mount& mount = roofgun::kMounts[m];
                mountgun::Geometry geo;
                roofgun::GeometryOf(m, roofgun::Words{}, geo);
                const float ring[3] = {mount.ring.x, mount.ring.y, mount.ring.z}, gun[3] = {geo.pivot.x, geo.pivot.y, geo.pivot.z};
                roofsim::Tank t;
                t.mount = m, t.yaw = 0.3f * start, t.tip = 0.03f * std::sin(start * 1.0f), t.roll = 0.03f * std::cos(start * 1.7f);
                const roofgun::Hull hull = t.Frame();
                const V3 half{geo.pivot.x, 0.5f * geo.pivot.y, 0.0f};
                const auto list = [&](float yaw, float pitch) {
                    Parts p;
                    p.Put(0, 0xFF, {0.0f, 0.0f, 0.0f});
                    p.Put(1, 0, {0.6f, 1.0f, 0.4f});                                      // (the driver's)
                    p.Put(2, 0xFF, mount.ring, yaw);                                       // the ring
                    p.Put(3, 2, half);
                    p.Put(4, 3, geo.pivot - half);                                         // (a holder there: it turns, it never tips)
                    p.Put(5, 0, mount.ring + geo.pivot);                                   // (fast to the hull, at the same place while the gun looks ahead)
                    p.Put(6, 3, geo.pivot - half, 0.0f, without ? 0.0f : pitch);            // the gun
                    p.Put(7, 6, {0.0f, 0.0f, 0.0f}, 1.2f);                                 // (its belt's lid: another way round)
                    p.Put(8, 6, {0.0f, 0.1f, 0.9f});
                    p.Put(9, 0, {-0.5f, 1.5f, -2.0f});
                    return p;
                };
                const float yaw0 = 0.5f * start;
                Parts p = list(yaw0, 0.0f);
                ringread::Asked a;
                asked[m - roofgun::kTankMounts] = ringread::AskOnCircle(Parts::kCount, p.entries, p.own, ring, gun, a);
                float yaw = yaw0, pitch = 0.0f;
                for (int f = 0; f < 72 * 60; ++f) {
                    const float s = f / 72.0f;
                    // Level and turned about for 4 s; then up and down too, held now and then for half a second; the camera shaken every 7 s.
                    const float when = std::fmod(s, 2.0f);
                    if (when < 1.5f || s < 4.0f)
                        yaw = yaw0 + 0.8f * std::sin(1.1f * s), pitch = s < 4.0f ? 0.0f : 0.25f * std::sin(0.9f * s);
                    p = list(yaw, pitch);
                    float ahead[ringread::kAsked][3];
                    for (int i = 0; i < a.count; ++i) {
                        const V3 v = roofgun::OutOfHull(hull, p.Ahead(a.part[i])) - roofgun::OutOfHull(hull, V3{});
                        ahead[i][0] = v.x, ahead[i][1] = v.y, ahead[i][2] = v.z;
                    }
                    const float shake = std::fmod(s, 7.0f) < 0.6f ? 0.09f * std::sin(40.0f * s) : 0.0f;
                    const V3 c = roofgun::OutOfHull(hull, mountgun::Turn(yaw + shake, mountgun::Tilt(pitch - shake, {0, 0, 1}))) - roofgun::OutOfHull(hull, V3{});
                    const float camera[3] = {c.x, c.y, c.z}, up[3] = {hull.y.x, hull.y.y, hull.y.z};
                    const bool told = ringread::Watch(a, ahead, camera, up);
                    if (told) {
                        const bool is = !without && a.told >= 0 && a.part[a.told] == 6;
                        right[m - roofgun::kTankMounts] += is, wrong += !is && !without, nonesTold += without;
                        early += s < 4.0f;
                        latest = std::fmax(latest, s);
                    }
                }
                given += without && a.none;
            }
    // The Humvee's and the truck's gun on a list that has none there: nobody asked.
    Parts far_;
    for (int i = 0; i < Parts::kCount; ++i)
        far_.Put(i, 0xFF, {0.3f * i, 1.0f, 0.2f});
    ringread::Asked none;
    const float ring[3] = {0.0f, 1.9f, -0.1f}, gun[3] = {0.0f, 0.5f, 0.8f};
    const int nobody = ringread::AskOnCircle(Parts::kCount, far_.entries, far_.own, ring, gun, none);
    Report("f14", "a gun with no turret under it: its own part told from its holders by the game's camera, once tipped and held; never while level, never by a shaken camera; where none tips, given up",
           right[0] == 24 && right[1] == 24 && wrong == 0 && early == 0 && nonesTold == 0 && given == 48 && nobody == 0 && asked[0] >= 3 && asked[1] >= 3,
           "%d and %d of 24 right, %d wrong, %d too early, the latest after %.1f s; %d and %d parts asked; without it %d told, %d of 48 given up; elsewhere %d asked", right[0], right[1], wrong, early, latest,
           asked[0], asked[1], nonesTold, given, nobody);
    // Told in another game: believed at once in a list as long as then, where that very part is on the circle; never another's.
    ringread::Asked a;
    a.count = 3, a.part[0] = 4, a.part[1] = 11, a.part[2] = 12;
    ringread::Asked empty;
    const bool at = ringread::AsTold(a, 97, 97, 11) && ringread::AsTold(a, 39, 39, 12);
    const bool other = ringread::AsTold(a, 96, 97, 11) || ringread::AsTold(a, 97, 97, 13) || ringread::AsTold(empty, 97, 97, 11) || ringread::AsTold(a, 97, 0, 0) || ringread::AsTold(a, 0, 0, 0);
    Report("f17", "... as told in another game of the same vehicle: believed at once, but only in a list as long, and standing where the gun turns", at && !other, "%s, elsewhere %s", at ? "believed" : "NOT believed",
           other ? "BELIEVED" : "not");
}

// A blast beside the tank: the game's camera on the gun shaken this way and that for a quarter of a second, the gun itself standing still (2026-12-23, Thunder Run: up to 8 degrees, his
// gloves up to 9 cm off the handles, the gun sent after it). With the gun's own part read besides: nothing of it reaches the hands or the steering. And without a blast that part is never
// asked, however fast the gun is swung, the two of one moment or a frame apart.
void BlastsAt(const char* id, int mount) {
    float off[2] = {}, wrong[2] = {}, told = 0.0f;
    int begun[2] = {}, sent[2] = {}, unread = 0;
    for (int part = 0; part < 2; ++part)
        for (int c = 0; c < 48; ++c) {
            Play p;
            p.partRead = part != 0;
            p.words.way.keep = p.words.way.trigger = p.words.way.centre = true;  // ("turrethold", as it is on)
            p.AtGun(mount);
            p.TakeBoth();
            // Swung to and fro first (its count known then), and held still.
            const float yaw0 = p.GunYaw();
            for (int f = 1; f <= 72 * 3; ++f)
                HandsFor(p, yaw0 + 40.0f * std::sin(2.0944f * f / 72.0f), 6.0f * std::sin(2.0944f * f / 72.0f), -1), p.Frame();
            p.Frames(72);
            const int before[2] = {p.counts[0], p.counts[1]};
            const float yaw = 6.0f * std::cos(0.7f * c), pitch = 8.0f * std::sin(0.7f * c), hz = 2.0f + 0.17f * c;
            for (int f = 0; f < 72 * 2; ++f) {
                const float t = f / 72.0f, fade = std::exp(-t / 0.15f);
                p.oddYaw = yaw * std::cos(6.2832f * hz * t) * fade, p.oddPitch = pitch * std::cos(6.2832f * hz * t) * fade;
                p.Frame();
                off[part] = std::fmax(off[part], std::fmax(roofsim::Apart(p.seen.b.gunYaw / kDeg, p.GunYaw()), std::fabs(p.seen.b.gunPitch / kDeg - p.GunPitch())));
                told = std::fmax(told, part ? p.seen.shaken : 0.0f);
                unread += part && !p.seen.ringRead && mount < roofgun::kTankMounts;
            }
            begun[part] += p.sit.seat.steer.begun;
            sent[part] += p.counts[0] - before[0] + p.counts[1] - before[1];
            for (int i = 0; i < 2; ++i)
                wrong[part] = std::fmax(wrong[part], std::fabs(p.sit.seat.steer.axis[i].gain * p.sit.seat.steer.rows[i].perCount / p.tank.perCount[i] - 1.0f));
        }
    Report(id, "a blast shakes the game's camera on the gun, the gun held still: its own part read too, it is where it stands and left there; by the camera alone it was taken for elsewhere and pushed about",
           off[1] < 0.3f && begun[1] == 0 && sent[1] <= 4 * 48 && wrong[1] < 0.06f && unread == 0 && told > 5.0f && off[0] > 5.0f && sent[0] > 480,
           "%.2f degrees off, %d times begun again, %d counts sent in 48 of them; by the camera %.1f, %d and %d (shaken by up to %.1f)", off[1], begun[1], sent[1], off[0], begun[0], sent[0], told);
}
void Blasts() {
    BlastsAt("f10", 1);
    BlastsAt("f15", 2);  // (the Humvee's: 2026-12-23 13:43, Uprising: the gun 8 degrees up and 2 down in his hands for 1.3 s)
    BlastsAt("f16", 3);  // (the truck's)
    int asked = 0;
    float fastest = 0.0f, apart = 0.0f;
    for (int late = 0; late < 2; ++late) {
        Play p;
        p.partRead = true, p.rowsLate = late != 0;
        p.words.way.keep = p.words.way.trigger = p.words.way.centre = true;
        p.AtGun(1);
        p.TakeBoth();
        const float yaw0 = p.GunYaw();
        float was = yaw0;
        for (int f = 1; f <= 72 * 24; ++f) {
            const float t = f / 72.0f, quick = t < 4.0f ? 1.0f : 4.0f;
            HandsFor(p, yaw0 + 60.0f * std::sin(quick * t), 6.0f * std::sin(1.3f * quick * t), -1);
            p.tank.turret = 0.8f * std::sin(0.5f * t), p.tank.tip = 0.03f * std::sin(3.0f * t);
            p.Frame(0.3f * std::sin(0.4f * t), 12.0f);
            asked += p.seen.part, apart = std::fmax(apart, p.seen.shaken);
            fastest = std::fmax(fastest, roofsim::Apart(p.GunYaw(), was) * 72.0f), was = p.GunYaw();
        }
    }
    Report("f12", "... and no blast, the gun swung as fast as he can and the tank driving over a bumpy bend: the camera believed as before, a frame older than the part or not", asked == 0 && fastest > 150.0f,
           "%d times the part's; the two %.1f degrees apart at most, the gun %.0f degrees a second", asked, apart, fastest);
}

// A hitch: one picture that took 90 ms and more, the game's camera's rows then too old to be this build's gun (2026-12-23, Thunder Run: for that one picture the arms hung on none, and were
// turned by how far his head had turned since the ride began, both across his view). The gun's own part is as fresh as the build: the picture has its gun all the same, right where it points,
// and the steering waits for the next as before (a count's worth learned from such a picture was 6 % off).
void Hitches() {
    float off[2] = {}, wrong[2] = {};
    int without[2] = {}, begun[2] = {};
    for (int part = 0; part < 2; ++part) {
        Play p;
        p.partRead = part != 0;
        p.words.way.keep = p.words.way.trigger = p.words.way.centre = true;
        p.AtGun(1);
        p.TakeBoth();
        const float yaw0 = p.GunYaw();
        float t = 0.0f;
        for (int f = 1; f <= 72 * 40; ++f) {
            const bool late = f > 72 * 6 && f % 97 == 0;
            p.dt = late ? 0.09f + 0.02f * std::fmod(0.37f * f, 1.0f) : 1.0f / 72.0f, p.gunRead = !late;
            t += p.dt;
            HandsFor(p, yaw0 + 50.0f * std::sin(1.4f * t), 6.0f * std::sin(1.9f * t), -1);
            p.Frame(0.2f * std::sin(0.3f * t), 10.0f);
            without[part] += late && !p.seen.b.gun;
            if (late && p.seen.b.gun)
                off[part] = std::fmax(off[part], std::fmax(roofsim::Apart(p.seen.b.gunYaw / kDeg, p.GunYaw()), std::fabs(p.seen.b.gunPitch / kDeg - p.GunPitch())));
            if (f > 72 * 6)
                wrong[part] = std::fmax(wrong[part], std::fabs(p.sit.seat.steer.axis[0].gain * p.sit.seat.steer.rows[0].perCount / p.tank.perCount[0] - 1.0f));
        }
        begun[part] = p.sit.seat.steer.begun;
    }
    Report("f13", "a picture that took 100 ms, the game's camera then too old: the picture has it by its own part, right where it points, the steering waits for the next; without that part none is made up",
           without[1] == 0 && without[0] > 20 && off[1] < 0.3f && wrong[1] < 0.05f,
           "%d of them without a gun, %.2f degrees off, a count's worth %.1f %% off, begun again %d times; by the camera alone %d without, %.1f %%, %d", without[1], off[1], wrong[1] * 100.0f, begun[1], without[0],
           wrong[0] * 100.0f, begun[0]);
}

// Swung to and fro, 0.45 s between the ways, and in it a blast (the camera alone shaken, the gun's direction taken from it), so that the steering begins again on the way: no count is learned
// from such a stretch (2026-12-23, Thunder Run: taken for 1.41 times its worth at the next rest, the gun twice as far behind his hands for 48 seconds).
void BegunOnTheWay() {
    struct Shake {
        float at, yaw, pitch, hz, lasts, more;
    };
    float worst = 0.0f;
    int begun = 0;
    for (int c = 0; c < 200; ++c) {
        // (the first the worst of 5000 tried by chance)
        const Shake q = c == 0 ? Shake{7.07f, -4.8f, 6.3f, 5.8f, 0.26f, -0.66f}
                               : Shake{3.0f + 0.043f * c, 6.0f * std::cos(1.3f * c), 8.0f * std::sin(1.3f * c), 2.0f + 0.04f * c, 0.08f + 0.001f * c, 0.8f * std::cos(0.9f * c)};
        Play p;
        p.tank.share = 0.0f, p.tank.perCount[1] = 0.1085f;
        p.words.way.keep = p.words.way.trigger = p.words.way.centre = true;
        p.AtGun(1);
        p.TakeBoth();
        p.Frames(40);
        const float torso0 = p.torso, high[2] = {p.hand[0].y, p.hand[1].y};
        for (float t = 0.0f; t < 16.0f; t += p.dt) {
            float u = t, a = 0.0f, from = 0.0f, to = 100.0f;
            for (const float s : {3.0f, 3.0f, 2.0f, 2.0f, 1.0f, 1.0f}) {
                const float x = mountgun::Clamp(u / s, 0.0f, 1.0f);
                a = from + (to - from) * x * x * (3.0f - 2.0f * x);
                if (u < s + 0.45f)
                    break;
                u -= s + 0.45f, std::swap(from, to);
            }
            p.Swing(torso0 + a * kDeg);
            for (int i = 0; i < 2; ++i)
                p.hand[i].y = high[i] + 0.001f * std::sin(6.2832f * 1.7f * t + 2.0f + i);
            const float s = t - q.at, fade = s >= 0.0f && s < 4.0f * q.lasts ? std::exp(-s / q.lasts) : 0.0f;
            p.oddYaw = q.yaw * (q.more + std::sin(6.2832f * q.hz * s)) * fade, p.oddPitch = q.pitch * (q.more + std::cos(6.2832f * q.hz * s)) * fade;
            p.Frame();
            if (s >= 0.0f)
                worst = std::fmax(worst, std::fabs(p.sit.seat.steer.axis[0].gain - 1.0f));
        }
        begun += p.sit.seat.steer.begun > 0;
    }
    Report("f11", "swung to and fro, the reading shaken so that the steering begins again on the way: no count learned from that stretch", worst < 0.05f && begun >= 10,
           "%.1f %% off at most, begun again in %d of 200", worst * 100.0f, begun);
}

void EyeOnTheMove() {
    for (int m = 0; m < 2; ++m) {
        Play p;
        p.tank.turret = 25.0f * kDeg;
        p.AtGun(m);
        const float body = p.sit.seat.bodyYaw;
        float worst = 0.0f, turned = 0.0f, bodyMoved = 0.0f, height = 0.0f;
        for (int k = 0; k < 72 * 12; ++k) {
            const float t = k / 72.0f;
            p.tank.tip = 8.0f * kDeg * std::sin(t * 0.9f), p.tank.roll = 5.0f * kDeg * std::sin(t * 1.7f);
            p.Frame(38.0f * kDeg * std::sin(t * 0.5f), 11.0f);
            // The truth: the ring's own place, the eye 11 cm behind it and 46 cm up, faced the body's way.
            const V3 truth = p.tank.Ring() + roofgun::Unlevel(p.tank.Frame().y, mountgun::Turn(body, p.sit.seat.geo.eye));
            worst = std::fmax(worst, mountgun::Length(p.seen.b.eye - truth));
            height = std::fmax(height, std::fabs((p.seen.b.eye - truth).y));
            bodyMoved = std::fmax(bodyMoved, Apart(p.sit.seat.bodyYaw / kDeg, body / kDeg));
            turned = std::fmax(turned, Apart(p.tank.yaw / kDeg, 0.3f / kDeg));
        }
        Report(m ? "e2" : "e1", "the eye on the driving, turning, tipping tank: on the ring; the picture's heading never moves",
               worst < 0.03f && bodyMoved < 0.001f && turned > 60.0f, "off %.1f mm at most (up %.1f), the tank turned %.0f degrees, the picture %.3f", worst * 1000.0f,
               height * 1000.0f, turned, bodyMoved);
    }
}

// Both hands (or one) where the gun at a heading and a pitch would have its grips.
void HandsFor(Play& p, float yawDeg, float pitchDeg, int side = -1) {
    for (int i = 0; i < 2; ++i)
        if (side < 0 || side == i)
            p.hand[i] = p.RoomOf(p.tank.Ring() + roofgun::Unlevel(p.tank.Frame().y, mountgun::HandleAt(p.sit.seat.geo, V3{}, i, yawDeg * kDeg, pitchDeg * kDeg)));
}

void HandsOnIt() {
    for (int m = 0; m < 2; ++m) {
        Play p;
        p.AtGun(m);
        const float yaw0 = p.GunYaw(), pitch0 = p.GunPitch();
        p.TakeBoth();
        const bool took = p.sit.seat.holds.hold[0].on && p.sit.seat.holds.hold[1].on;
        p.Frames(36);
        const float jump = std::fmax(Apart(p.GunYaw(), yaw0), std::fabs(p.GunPitch() - pitch0));
        // Both hands carried round the ring: 60 degrees to the right and 12 up, over a second, then held; back again, and there once more. The first push of
        // all is a probe (two degrees of it, then its answer awaited: another player's mouse); every one after it runs behind by the mouse's own delay.
        float behind = 0.0f, first = 0.0f, wantedYaw = yaw0, wantedPitch = pitch0;
        for (int way = 0; way < 3; ++way) {
            for (int k = 1; k <= 72; ++k) {
                const float f = way == 1 ? 1.0f - k / 72.0f : k / 72.0f;
                wantedYaw = yaw0 + 60.0f * f, wantedPitch = pitch0 + 12.0f * f;
                HandsFor(p, wantedYaw, wantedPitch);
                p.Frame();
                float& worst = way == 0 ? first : behind;
                worst = std::fmax(worst, Apart(p.GunYaw(), wantedYaw));
            }
            p.Frames(30);
        }
        const float left = Apart(p.GunYaw(), wantedYaw), leftPitch = std::fabs(p.GunPitch() - wantedPitch);
        Report(m ? "t2" : "t1", "both hands: no jump as they take it, the gun with them through 60 degrees in a second, there when they stop",
               took && jump < 0.15f && behind < 7.0f && first < 18.0f && left < 0.3f && leftPitch < 0.3f,
               "jump %.2f; behind %.1f degrees at most (%.0f ms; the very first push %.1f), then %.2f and %.2f off", jump, behind, behind / 60.0f * 1000.0f, first, left,
               leftPitch);
        // Let go: it stays, whatever the hands do then.
        p.squeezed[0] = p.squeezed[1] = false;
        const int sent = p.counts[0] + p.counts[1];
        for (int k = 0; k < 144; ++k) {
            p.hand[0] = p.room + V3{-0.3f, -0.4f, 0.1f * std::sin(k * 0.3f)}, p.hand[1] = p.GripInRoom(1, {0.0f, 0.05f * std::sin(k * 0.2f), 0.0f});
            p.Frame();
        }
        Report(m ? "t4" : "t3", "let go: the gun stays where he left it, a hand waved at the grip moves nothing",
               Apart(p.GunYaw(), wantedYaw) < 0.4f && std::fabs(p.GunPitch() - wantedPitch) < 0.4f, "%.2f and %.2f off, %d counts",
               Apart(p.GunYaw(), wantedYaw), std::fabs(p.GunPitch() - wantedPitch), p.counts[0] + p.counts[1] - sent);
    }
    // One hand, either: it steers by itself; the other hand joining moves nothing.
    float one[2] = {}, joined = 0.0f;
    bool reach = true;
    for (int side = 0; side < 2; ++side) {
        Play p;
        p.AtGun(0);
        const float yaw0 = p.GunYaw();
        p.hand[side] = p.GripInRoom(side);
        p.Frame();
        p.squeezed[side] = true;
        p.Frame();
        reach = reach && p.sit.seat.holds.hold[side].on && !p.sit.seat.holds.hold[1 - side].on;
        for (int k = 1; k <= 72; ++k) {
            HandsFor(p, yaw0 - 35.0f * k / 72.0f, 0.0f, side);
            p.Frame();
        }
        p.Frames(30);
        one[side] = Apart(p.GunYaw(), yaw0 - 35.0f);
        const float before = p.GunYaw();
        p.hand[1 - side] = p.GripInRoom(1 - side, {0.03f, 0.02f, -0.05f});
        p.Frame();
        p.squeezed[1 - side] = true;
        p.Frames(40);
        reach = reach && p.sit.seat.holds.hold[1 - side].on;
        joined = std::fmax(joined, Apart(p.GunYaw(), before));
    }
    Report("t5", "one hand steers, the left or the right; the second one joining moves nothing", reach && one[0] < 0.4f && one[1] < 0.4f && joined < 0.2f,
           "the left %.2f off, the right %.2f, joining %.2f", one[0], one[1], joined);
    // Out of reach, and pulled off.
    Play p;
    p.AtGun(0);
    p.hand[0] = p.GripInRoom(0, {0.20f, 0.0f, 0.0f});
    p.Frame();
    p.squeezed[0] = true;
    p.Frames(10);
    const bool distant = !p.sit.seat.holds.hold[0].on;
    p.hand[0] = p.GripInRoom(0);
    p.Frames(10);
    const bool slid = !p.sit.seat.holds.hold[0].on;  // (a fist closed elsewhere and brought there takes nothing)
    p.squeezed[0] = false;
    p.Frame();
    p.squeezed[0] = true;
    p.Frame();
    const bool on = p.sit.seat.holds.hold[0].on;
    p.tank.deaf = true;
    p.hand[0] = p.hand[0] + V3{-0.4f, 0.3f, 0.0f};
    p.Frame();
    // One of the two opens, their spread 2 cm other than as they took it: the gun stays, the one that is left has it as before, and the opened one coming back moves nothing either.
    float hop = 0.0f, after = 0.0f, back = 0.0f, spread = 0.0f;
    for (int mount = 0; mount < 4; ++mount)
        for (int opens = 0; opens < 2; ++opens)
            for (int way = 0; way < 3; ++way) {
                Play q;
                q.words = roofgun::Words{};
                q.words.way = turrethold::Way{true, true, true};
                q.AtGun(mount);
                q.TakeBoth();
                q.Frames(72);
                const V3 by = way == 0 ? V3{0.02f, 0.0f, 0.0f} : way == 1 ? V3{0.0f, 0.02f, 0.0f} : V3{0.0f, 0.0f, 0.02f};
                for (int k = 0; k < 36; ++k)
                    q.hand[opens] = q.hand[opens] + by * (1.0f / 36.0f), q.Frame();
                q.Frames(72);
                for (int again = 0; again < 3; ++again) {  // (three times over: nothing adds up)
                    const float yaw = q.GunYaw(), pitch = q.GunPitch();
                    q.squeezed[opens] = false;
                    for (int k = 0; k < 72; ++k)
                        q.Frame(), hop = std::fmax(hop, std::fmax(Apart(q.GunYaw(), yaw), Apart(q.GunPitch(), pitch)));
                    q.squeezed[opens] = true;
                    for (int k = 0; k < 72; ++k)
                        q.Frame(), back = std::fmax(back, std::fmax(Apart(q.GunYaw(), yaw), Apart(q.GunPitch(), pitch)));
                }
                q.squeezed[opens] = false;
                q.Frames(36);
                const float yaw = q.GunYaw(), at = q.torso / roofsim::kDeg;
                for (int k = 0; k < 72; ++k)
                    q.Swing(q.torso + 20.0f / 72.0f * roofsim::kDeg), q.Frame();
                q.Frames(72);
                const float off = std::fabs(Apart(q.GunYaw(), yaw) - std::fabs(q.torso / roofsim::kDeg - at));
                after = std::fmax(after, off);
                ++spread;
            }
    Report("t9", "one of two hands opens, their spread 2 cm changed since they took it, at all four guns: the gun stays; the other still swings it; the first one back moves nothing", hop < 0.25f && back < 0.25f && after < 0.6f,
           "%.2f degrees as it opens, %.2f as it's back, %.2f off after 20 degrees with the one left (%.0f runs)", hop, back, after, spread);
    Report("t6", "20 cm off a grip a squeeze takes nothing, nor a fist brought to it; a hand 40 cm away from its hold lets go",
           distant && slid && on && !p.sit.seat.holds.hold[0].on, "%d %d %d", distant, slid, on);
    // The head leaning about while the hands hold still: the gun doesn't stir.
    Play q;
    q.AtGun(0);
    q.TakeBoth();
    q.Frames(36);
    const float before = q.GunYaw(), beforeUp = q.GunPitch();
    float stirred = 0.0f;
    for (int k = 0; k < 216; ++k) {
        q.headOff = {0.12f * std::sin(k * 0.09f), 0.05f * std::sin(k * 0.13f), 0.10f * std::sin(k * 0.06f)};
        q.Frame();
        stirred = std::fmax(stirred, std::fmax(Apart(q.GunYaw(), before), std::fabs(q.GunPitch() - beforeUp)));
    }
    Report("t7", "the head leaning 12 cm about while the hands are still moves the gun by nothing", stirred < 0.15f, "%.2f degrees at most", stirred);
    // Up and down to near its stops.
    Play s;
    s.AtGun(0);
    s.TakeBoth();
    const float yaw0 = s.GunYaw();
    for (int k = 0; k <= 108; ++k)
        HandsFor(s, yaw0, 23.5f * k / 108.0f), s.Frame();
    s.Frames(36);
    const float top = s.GunPitch();
    for (int k = 0; k <= 180; ++k)
        HandsFor(s, yaw0, 23.5f - 42.0f * k / 180.0f), s.Frame();
    s.Frames(36);
    Report("t8", "to 23.5 degrees up and 18.5 down with the hands", std::fabs(top - 23.5f) < 0.6f && std::fabs(s.GunPitch() + 18.5f) < 0.6f, "%.1f, %.1f", top, s.GunPitch());
}

void TankTurning() {
    const char* ids[3][2] = {{"w1", "w2"}, {"w3", "w4"}, {"w5", "w6"}};
    const float shares[3] = {1.0f, 0.0f, 0.5f};
    for (int s = 0; s < 3; ++s) {
        const auto rate = [](float t) { return 38.0f * kDeg * (std::fmod(t, 8.0f) < 4.0f ? 1.0f : -1.0f) * std::fmin(1.0f, std::fmod(t, 4.0f) * 2.0f); };
        // Nobody holds it: 38 degrees a second one way and the other for 20 s.
        Play p;
        p.tank.share = shares[s];
        p.AtGun(0);
        const float yaw0 = p.GunYaw();
        float off = 0.0f, late = 0.0f;
        for (int k = 0; k < 72 * 20; ++k) {
            p.Frame(rate(k / 72.0f), 5.0f);
            off = std::fmax(off, Apart(p.GunYaw(), yaw0));
            if (k > 72 * 6)
                late = std::fmax(late, Apart(p.GunYaw(), yaw0));
        }
        p.Frames(72);
        const float left = Apart(p.GunYaw(), yaw0);
        Report(ids[s][0],
               s == 0   ? "the tank turning at 38 degrees a second, the ring riding it: a gun left alone keeps its heading in the world"
               : s == 1 ? "... the ring keeping its heading by itself: told within seconds, and left alone"
                        : "... the ring taking half of it",
               late < 3.5f && off < 12.0f && left < 0.6f, "%.1f off at most, %.1f once told, %.2f at the end; the share told %.2f", off, late, left,
               p.sit.seat.steer.share);
        // Held with both hands still in the room: the same, and the picture still.
        Play q;
        q.tank.share = shares[s];
        q.AtGun(0);
        q.TakeBoth();
        const float held = q.GunYaw();
        float offHeld = 0.0f, lateHeld = 0.0f;
        for (int k = 0; k < 72 * 20; ++k) {
            q.Frame(rate(k / 72.0f), 5.0f);
            offHeld = std::fmax(offHeld, Apart(q.GunYaw(), held));
            if (k > 72 * 6)
                lateHeld = std::fmax(lateHeld, Apart(q.GunYaw(), held));
        }
        Report(ids[s][1], "... held by both hands, still", lateHeld < 3.5f && offHeld < 5.0f && q.sit.seat.holds.hold[0].on && q.sit.seat.holds.hold[1].on,
               "%.1f off at most, %.1f once told; the share told %.2f", offHeld, lateHeld, q.sit.seat.steer.share);
    }
    // On a tank that stands, a gun nobody holds is never sent anything: triggers pulled, hands about, grips squeezed away from it, the stick turned.
    Play p;
    p.AtGun(1);
    const float yaw0 = p.GunYaw(), pitch0 = p.GunPitch();
    bool fired = false;
    p.Frame();
    for (int k = 0; k < 72 * 20; ++k) {
        p.trigger[k / 40 % 2] = k % 40 < 20 ? 1.0f : 0.0f;
        p.squeezed[k / 90 % 2] = k % 90 < 45;
        p.hand[0] = p.room + V3{-0.4f, -0.2f, -0.2f}, p.hand[1] = p.room + V3{0.4f, -0.2f, -0.2f};
        p.stick = k % 200 < 60 ? 0.005f * (k % 400 < 200 ? 1.0f : -1.0f) : 0.0f;  // (never so far round that a grip comes into a hand)
        p.Frame();
        fired = fired || p.fired;
    }
    Report("w7", "no hand on it: 20 s of triggers, grips and stick neither move it nor fire it",
           p.counts[0] + p.counts[1] == 0 && !fired && Apart(p.GunYaw(), yaw0) < 1e-3f && std::fabs(p.GunPitch() - pitch0) < 1e-3f, "%d counts sent, %s",
           p.counts[0] + p.counts[1], fired ? "fired" : "never fired");
    // Something of the game's own moves it (no turn of the tank): its new place is the one kept, never fought.
    p.tank.gunYaw += 40.0f * kDeg;
    p.Frames(144);
    Report("w8", "moved by the game itself with the tank still: left there, nothing sent", p.counts[0] == 0 && Apart(p.GunYaw(), yaw0 + 40.0f) < 1e-3f, "%d counts",
           p.counts[0]);
}

void Picture() {
    Play p;
    p.tank.gunYaw = 1.2f;
    p.Sit(1, roofsim::kSp007, 0x20000000u);
    int first = -1;
    for (int k = 0; k < 20 && first < 0; ++k) {
        p.Frame();
        if (p.out.on)
            first = k;
    }
    p.Frame();
    Report("p1", "straight into the seat (a save loaded there): the picture the gunner's within two frames, facing the gun's heading",
           first >= 0 && first <= 1 && p.seatPicture && Apart(p.sit.seat.bodyYaw / kDeg, 1.2f / kDeg) < 0.01f, "frame %d, facing %.1f", first, p.sit.seat.bodyYaw / kDeg);
    // The stick held as he sits down turns nothing till let go; then it turns the body at its own rate; hands on the gun carry it round.
    Play q;
    q.tank.gunYaw = q.tank.yaw;
    q.Sit(1, roofsim::kSp007, 0x20000000u);
    q.stick = 0.05f;
    q.Frames(72);
    const float held = Apart(q.sit.seat.bodyYaw / kDeg, 0.3f / kDeg);
    q.stick = 0.0f;
    q.Frame();
    q.TakeBoth();
    const float gun0 = q.GunYaw(), body0 = q.sit.seat.bodyYaw / kDeg;
    q.stick = -0.01f;  // (to the right: 41 degrees a second at 72 Hz)
    float most = 0.0f, was = body0;
    for (int k = 0; k < 72; ++k) {
        q.Frame();
        most = std::fmax(most, Apart(q.sit.seat.bodyYaw / kDeg, was));
        was = q.sit.seat.bodyYaw / kDeg;
    }
    q.stick = 0.0f;
    q.Frames(36);
    const float turned = mountgun::Wrap(q.sit.seat.bodyYaw - body0 * kDeg) / kDeg, gun = mountgun::Wrap((q.GunYaw() - gun0) * kDeg) / kDeg;
    Report("p2", "a stick held since before the seat turns nothing till let go; then it turns him, and the gun in his hands with him",
           held < 1e-3f && turned > 25.0f && std::fabs(gun - turned) < 0.6f && most < 90.0f / 72.0f + 0.01f, "held %.3f; he turned %.1f right, the gun %.1f", held, turned, gun);
    // The gun carried 100 degrees round by the hands: his facing is his own.
    Play r;
    r.AtGun(0);
    r.TakeBoth();
    const float body = r.sit.seat.bodyYaw;
    for (int k = 1; k <= 144; ++k) {
        HandsFor(r, body / kDeg + 100.0f * k / 144.0f, 0.0f);
        r.Frame();
    }
    r.Frames(20);
    Report("p3", "the gun carried 100 degrees round by the hands: the picture never turns with it",
           r.sit.seat.bodyYaw == body && Apart(r.GunYaw(), body / kDeg + 100.0f) < 0.5f, "the gun %.1f from him", Apart(r.GunYaw(), body / kDeg));
}

void Trigger() {
    Play p;
    p.AtGun(0);
    p.TakeBoth();
    p.Frame();
    p.trigger[1] = 1.0f;
    p.Frame();
    const bool right = p.fired;
    p.trigger[1] = 0.0f, p.trigger[0] = 1.0f;
    p.Frame();
    const bool left = p.fired;
    p.squeezed[0] = false;  // (the firing hand lets go: the fire ends with it)
    p.Frame();
    const bool ended = !p.fired;
    p.hand[0] = p.GripInRoom(0);
    p.squeezed[0] = true;   // (and takes it again, its trigger still pulled: nothing till it's let go)
    p.Frames(3);
    const bool waits = p.sit.seat.holds.hold[0].on && !p.fired;
    p.trigger[0] = 0.0f;
    p.Frame();
    p.trigger[0] = 1.0f;
    p.Frame();
    const bool again = p.fired;
    p.trigger[0] = p.trigger[1] = 0.0f;
    p.squeezed[1] = false;
    p.Frame();
    p.trigger[1] = 1.0f;    // (the free hand's trigger, the other holding)
    p.Frames(2);
    Report("r1", "either holding hand's trigger fires; a free hand's never; a hand that takes it with its trigger pulled waits till it's let go",
           right && left && ended && waits && again && !p.fired, "%d %d %d %d %d %d", right, left, ended, waits, again, !p.fired);
}

// The scene over: the picture's eye the seat's again, the hands at the grips.
void AfterScene(Play& p) {
    p.scripted = false;
    p.cameraOff = {};
    p.headEye = p.tank.Ring() + roofgun::Unlevel(p.tank.Frame().y, mountgun::Turn(p.sit.seat.bodyYaw, p.sit.seat.geo.eye));
    p.bodyShown = p.sit.seat.bodyYaw;
    for (int i = 0; i < 2; ++i)
        p.hand[i] = p.GripInRoom(i);
}

void Scenes() {
    for (int kind = 0; kind < 2; ++kind) {
        // kind 0: a scripted camera; 1: an ordinary one, away from the seat (the climb-out through the hatch).
        Play p;
        p.AtGun(0);
        p.TakeBoth();
        p.trigger[1] = 1.0f;
        p.Frame();
        const bool firing = p.fired;
        p.scripted = true;
        p.scriptedCamera = kind == 0;
        const int sent = p.counts[0] + p.counts[1];
        bool on = false, fired = false, held = false;
        for (int k = 0; k < 144; ++k) {
            if (kind == 1)
                p.cameraOff = {0.3f, -1.0f, 0.4f};
            for (V3& h : p.hand)
                h = p.room + V3{0.3f * std::sin(k * 0.1f), -0.4f, -0.3f};
            p.Frame();
            on = on || p.out.on, fired = fired || p.fired, held = held || p.sit.seat.holds.hold[0].on || p.sit.seat.holds.hold[1].on;
        }
        const int during = p.counts[0] + p.counts[1] - sent;
        // Its end: the hands at the grips again, still squeezed, the trigger still pulled.
        AfterScene(p);
        p.Frame();
        const bool back = p.out.on && p.out.sceneOver && p.sit.seat.holds.hold[0].on && p.sit.seat.holds.hold[1].on;
        const bool quiet = !p.fired;
        p.Frames(10);
        const bool still = !p.fired;
        p.trigger[1] = 0.0f;
        p.Frame();
        p.trigger[1] = 1.0f;
        p.Frame();
        Report(kind ? "c2" : "c1", kind ? "a scene with an ordinary camera, told by its place: the same" :
               "a scene in the seat: nothing held, steered or fired; over, the hands on the gun that very frame, the trigger held through it waiting",
               firing && !on && !fired && !held && during == 0 && back && quiet && still && p.fired, "on %d, fired %d, held %d, %d counts in it; back %d, quiet %d %d, fires again %d",
               on, fired, held, during, back, quiet, still, p.fired);
    }
    // A scene that turns the gun away: he faces it again after; one that doesn't: his own facing kept.
    Play p;
    p.AtGun(0);
    p.scripted = p.scriptedCamera = true;
    p.Frames(30);
    p.tank.gunYaw += 100.0f * kDeg;
    p.Frames(30);
    p.scripted = false;
    p.Frame();
    const bool faced = p.out.faced && Apart(p.sit.seat.bodyYaw / kDeg, p.GunYaw()) < 0.01f;
    p.Frame();
    p.stick = -0.02f;
    p.Frames(30);
    const float body = p.sit.seat.bodyYaw;
    p.scripted = true;
    p.Frames(30);
    p.scripted = false;
    p.Frame();
    const float kept = Apart(p.sit.seat.bodyYaw / kDeg, body / kDeg);
    p.Frames(10);  // (the stick still held from before the scene: nothing)
    Report("c3", "a scene that turned the gun is faced after it, any other keeps his facing; the stick held through it does nothing",
           faced && Apart(body / kDeg, p.GunYaw()) > 10.0f && kept < 1e-3f && Apart(p.sit.seat.bodyYaw / kDeg, body / kDeg) < 1e-3f, "faced %d, %.3f", faced, kept);
}

void OtherMice() {
    float left[4] = {};
    int turns = 0;
    for (int k = 0; k < 4; ++k) {
        Play p;
        if (k == 0)
            p.tank.perCount[0] = 0.393f, p.tank.perCount[1] = 0.382f;  // (the jet's on this PC)
        if (k == 1)
            p.tank.perCount[0] = 0.05f, p.tank.perCount[1] = 0.05f;
        if (k == 2)
            p.tank.sign[1] = 1.0f;  // (the vertical inverted)
        if (k == 3)
            p.tank.sign[0] = -1.0f;
        p.AtGun(0);
        p.TakeBoth();
        const float yaw0 = p.GunYaw();
        float yaw = yaw0, pitch = 0.0f;
        for (int f = 1; f <= 72 * 5; ++f) {
            yaw = yaw0 + 25.0f * std::sin(f / 72.0f), pitch = 8.0f * std::sin(f / 72.0f * 1.3f);
            HandsFor(p, yaw, pitch);
            p.Frame();
        }
        p.Frames(36);
        left[k] = std::fmax(Apart(p.GunYaw(), yaw), std::fabs(p.GunPitch() - pitch));
        turns += p.sit.seat.steer.turned[0] + p.sit.seat.steer.turned[1];
    }
    Report("m1", "another player's mouse: 0.39 and 0.05 degrees a count learned, an inverted axis turned round once",
           left[0] < 0.6f && left[1] < 0.6f && left[2] < 0.6f && left[3] < 0.6f && turns == 2, "%.2f %.2f %.2f %.2f off after 5 s; %d turned round", left[0], left[1], left[2],
           left[3], turns);
    // The mouse's answer is kept for the next seat: another life, the first push there no probe any more.
    {
        Play p;
        p.tank.perCount[0] = 0.393f;
        p.AtGun(0);
        p.TakeBoth();
        const float yaw0 = p.GunYaw();
        for (int f = 1; f <= 72; ++f)
            HandsFor(p, yaw0 + 20.0f * std::sin(f / 72.0f * 3.14159f), 0.0f), p.Frame();
        p.squeezed[0] = p.squeezed[1] = false;
        p.Frames(20);
        p.soldier = 2;
        p.Frames(5);
        const bool fresh = !p.sit.seat.holds.hold[0].on && p.sit.answer.known[0];
        p.TakeBoth();
        const float yaw1 = p.GunYaw();
        float behind = 0.0f;
        for (int f = 1; f <= 72; ++f) {
            HandsFor(p, yaw1 + 60.0f * f / 72.0f, 0.0f);
            p.Frame();
            behind = std::fmax(behind, Apart(p.GunYaw(), yaw1 + 60.0f * f / 72.0f));
        }
        Report("m0", "what a count turns is kept from seat to seat: after a reload the first push follows at once", fresh && behind < 7.0f, "%.1f degrees behind at most",
               behind);
    }
    // The game takes no mouse for 4 s (a pause it holds itself), then does: the gun comes to the hands.
    Play p;
    p.AtGun(0);
    p.TakeBoth();
    p.Frames(20);
    p.tank.deaf = true;
    const float yaw0 = p.GunYaw();
    int stops = 0;
    for (int f = 1; f <= 72 * 4; ++f) {
        HandsFor(p, yaw0 + 10.0f, 0.0f);
        p.Frame();
        stops += p.out.stopped[0] == mountgun::SteerStop::kNoAnswer;
    }
    const int sent = p.counts[0];
    p.tank.deaf = false;
    p.Frames(144);
    const float came = Apart(p.GunYaw(), yaw0 + 10.0f);
    Report("m2", "a game that takes no mouse for a while: few counts sent into it, the gun with the hands once it does", stops >= 1 && sent < 800 && came < 0.6f,
           "%d stops, %d counts, then %.2f off", stops, sent, came);
    // The game's window behind: nothing sent.
    p.front = false;
    const int was = p.counts[0];
    HandsFor(p, yaw0 - 10.0f, 0.0f);
    p.Frames(72);
    // The tank not read: the ring from the camera alone; numbers that don't hold: the same after 8 s.
    Play c;
    c.tankRead = false;
    c.AtGun(0);
    const bool alone = c.out.on && mountgun::Length(c.seen.b.axis - c.tank.Ring()) < 0.02f;
    c.TakeBoth();
    const bool holds = c.sit.seat.holds.hold[0].on;
    Play n;
    n.cameraOff = {0.0f, 0.5f, 0.0f};
    n.AtGun(0);
    const bool scene = !n.out.on && n.seen.away;
    n.Frames(72 * 8);
    Report("m3", "its window behind: nothing sent; the tank not read: the ring from the camera; numbers that don't hold: the camera's own place after 8 s",
           p.counts[0] == was && alone && holds && scene && n.out.on && n.seen.cameraOnly, "%d %d %d %d", alone, holds, scene, n.out.on);
}

void Bones() {
    seathands::Hands h;
    h.seen[0] = h.seen[1] = true;
    const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    for (int s = 0; s < 2; ++s) {
        std::memcpy(h.glove[s], one, sizeof(one));
        h.glove[s][3] = s ? 0.25f : -0.25f, h.glove[s][11] = -0.4f;
    }
    for (auto& b : h.left)
        std::memcpy(b, one, sizeof(one));
    for (auto& b : h.right)
        std::memcpy(b, one, sizeof(one));
    float palette[dimaarms::kPaletteBones][12], out[dimaarms::kPaletteBones][12];
    for (auto& b : palette) {
        std::memcpy(b, one, sizeof(one));
        b[3] = 7.0f;
    }
    const double eye[3] = {0.1, 0.2, 0.3};
    const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
    float toDraw[12];
    seathands::ToDraw(rows, eye, 0.0f, nullptr, toDraw);
    bool ok = true;
    int kept = 0, own = 0, folded = 0;
    for (int way = 0; way < 4; ++way) {
        const bool grips[2] = {(way & 1) != 0, (way & 2) != 0};
        for (int r = 0; r < dimaarms::kRowCount; ++r) {
            const dimaarms::Row& row = dimaarms::kMarineRows[r];
            ok = roofgun::ArmBones(h, grips, toDraw, row.bones, row.count, palette[0], out) && ok;
            for (int k = 0; k < row.count; ++k) {
                const seathands::Part part = seathands::PartOf(row.bones[k]);
                const bool same = std::memcmp(out[k], palette[k], sizeof(out[k])) == 0;
                // (Between his shoulders, with no arm solved under and behind his eyes, and never at the eye: these draws aren't cut at the near plane.)
                const float away = std::sqrt((out[k][3] - 0.1f) * (out[k][3] - 0.1f) + (out[k][7] - 0.2f) * (out[k][7] - 0.2f) + (out[k][11] - 0.3f) * (out[k][11] - 0.3f));
                const bool at = out[k][0] == 0.0f && out[k][5] == 0.0f && std::fabs(out[k][3] - 0.1f - seathands::kNape[0]) < 1e-6f &&
                                std::fabs(out[k][7] - 0.2f - seathands::kNape[1]) < 1e-6f && std::fabs(out[k][11] - 0.3f - seathands::kNape[2]) < 1e-6f && away > 0.2f;
                if (part.side >= 0 && grips[part.side])
                    ok = ok && same, ++kept;
                else if (part.side < 0)
                    ok = ok && at, ++folded;
                else
                    ok = ok && !same, ++own;
            }
        }
    }
    h.seen[0] = false;
    const bool none[2] = {};
    roofgun::ArmBones(h, none, toDraw, dimaarms::kMarineRows[0].bones, 45, palette[0], out);
    const bool gone = out[1][0] == 0.0f && out[1][3] == 0.1f && std::fabs(out[1][7] - 0.2f - seathands::kNape[1]) < 1e-6f && out[32][0] != 0.0f;
    h.glove[1][3] = NAN;
    const bool refused = !roofgun::ArmBones(h, none, toDraw, dimaarms::kMarineRows[0].bones, 45, palette[0], out);
    Report("b1", "the arms' bones: a hand on the gun and its arm the game's own, a free one the player's, the body behind his eyes and never on them, an unseen hand too",
           ok && kept > 0 && own > 0 && folded > 0 && gone && refused, "%d kept, %d own, %d folded", kept, own, folded);
}

void WordsRead() {
    char text[] = "hands 1\r\nroofgun 0\r\nrooflog 1\nroofplace 0.01 -0.02 0.03 0 0.05\nseatarms 1\n";
    const std::string before = text;
    const roofgun::Words w = roofgun::TakeLines(text);
    const bool read = !w.on && w.log && w.grips[0] == 0.01f && w.grips[1] == -0.02f && w.grips[2] == 0.03f && w.eye[0] == 0.0f && w.eye[1] == 0.05f && w.eye[2] == 0.0f;
    const bool rest = std::strstr(text, "hands 1") && std::strstr(text, "seatarms 1") && !std::strstr(text, "roofplace") && std::strlen(text) == before.size();
    const roofgun::Words none = roofgun::TakeLines(nullptr);
    char odd[] = "roofplace nan 9 -9\nroofgun\n";
    const roofgun::Words o = roofgun::TakeLines(odd);
    Report("l1", "weapon.txt: roofgun, rooflog, roofplace read and taken out, the rest left; without lines on, nothing moved",
           read && rest && roofgun::SameWords(none, roofgun::Words{}) && none.on && o.on && o.grips[0] == 0.0f && o.grips[1] == 0.5f && o.grips[2] == -0.5f,
           "on %d log %d", w.on, w.log);
}

std::string Source(const char* path) {
    std::string out;
    FILE* f = nullptr;
    if (fopen_s(&f, path, "rb") != 0 || !f)
        return out;
    static char s_piece[65536];
    for (size_t n; (n = std::fread(s_piece, 1, sizeof(s_piece), f)) > 0;)
        for (size_t i = 0; i < n; ++i)
            if (s_piece[i] != '\r')
                out += s_piece[i];
    std::fclose(f);
    return out;
}

void Wired() {
    struct Line {
        const char *file, *text;
    };
    const Line lines[] = {
        {"src\\mountseat.cpp", "    roofrun::Frame(read, s.controllable);"},
        {"src\\mountseat.cpp", "mountgun::FixSeat(g_seat, fixSeats) || roofrun::InSeat()"},
        {"src\\mountseat.cpp", "g_armsMode.store(roofrun::AtGun() ? 1 : arms"},
        {"src\\mountseat.cpp", "g_state.store(static_cast<int>(roofrun::With(g_seat.state))"},
        {"src\\mountseat.cpp", "    if (roofrun::InSeat())\n        return roofrun::SeatView(stick, head, headKnown, cutscene);"},
        {"src\\mountseat.cpp", "    if (roofrun::InSeat())\n        return roofrun::FireDown(trigger);"},
        {"src\\views.cpp", "const bool seat = roofrun::BuildEye(game, camera::FrameSeatEye(seatEye), seatEye);"},
        {"src\\views.cpp", "headmove::Build(roofrun::WalkEye(seat ? seatEye : gameEye), gameBack, rowsStale, headMove)"},
        {"src\\hands.cpp", "        if (roofrun::AtGun())\n            RoofHands(head);"},
        {"src\\skin.cpp", "roofrun::ReadWords(nullptr);"},
        {"src\\skin.cpp", "roofrun::ReadWords(text);"},
        {"src\\skin.cpp", "if (roofrun::AtGun() && DrawRoofArms(which, ctx, count, start, base, key))"},
        {"src\\roofrun.cpp", "roofgun::SitStep("},
        {"src\\roofrun.cpp", "        if (ringread::AsTold(b.asked, n, kToldGun[index].parts, kToldGun[index].part)) {"},
        {"src\\roofrun.cpp", "roofgun::BuildStep("},
        {"src\\roofrun.cpp", "roofgun::Step("},
        {"src\\roofrun.cpp", "roofgun::FireNow("},
    };
    const std::string seat = Source("src\\mountseat.cpp");
    if (seat.empty()) {
        std::printf("x1   SKIP  the wiring: src\\ isn't here\n");
        return;
    }
    int missing = 0;
    const char* first = "";
    for (const Line& l : lines)
        if (Source(l.file).find(l.text) == std::string::npos) {
            if (!missing++)
                first = l.text;
        }
    // The seat's order in the frame: told before the fixes and the state that go by it.
    const size_t told = seat.find("roofrun::Frame(read"), fixes = seat.find("|| roofrun::InSeat();"), state = seat.find("roofrun::With(g_seat.state)");
    Report("x1", "the wiring: the seat, the view, the eye, the fire, the hands, the arms' draws, the words", missing == 0 && told < fixes && fixes < state, "%d missing %s",
           missing, first);
}

// The gun's own frame in the head's space (GunInHead: where a free hand meets its metal, roofrun.cpp's GunInRoom): any point on it seen where InGun and the head's own axes have it.
void GunSeen() {
    float worst = 0.0f, turned = 0.0f;
    unsigned seed = 7;
    const auto any = [&](float from, float to) {
        seed = seed * 1664525u + 1013904223u;
        return from + (to - from) * static_cast<float>(seed >> 8) / 16777216.0f;
    };
    const auto unit = [](V3 v) { return v * (1.0f / mountgun::Length(v)); };
    const auto cross = [](V3 p, V3 q) { return V3{p.y * q.z - p.z * q.y, p.z * q.x - p.x * q.z, p.x * q.y - p.y * q.x}; };
    for (int m = 0; m < roofgun::kMountCount; ++m) {
        mountgun::Geometry geo;
        roofgun::GeometryOf(m, roofgun::Words{}, geo);
        for (int k = 0; k < 500; ++k) {
            roofgun::Build b;
            b.have = b.gun = true;
            b.up = unit(V3{any(-0.3f, 0.3f), 1.0f, any(-0.3f, 0.3f)});
            b.axis = V3{any(-1900.0f, 1900.0f), any(-50.0f, 300.0f), any(-1900.0f, 1900.0f)};
            b.gunYaw = any(-3.1f, 3.1f), b.gunPitch = any(-0.4f, 0.4f);
            // a head somewhere by it, turned and tilted any way
            const V3 eye = b.axis + V3{any(-1.0f, 1.0f), any(-0.5f, 1.5f), any(-1.0f, 1.0f)};
            const V3 back = unit(V3{any(-1.0f, 1.0f), any(-0.8f, 0.8f), any(-1.0f, 1.0f) + 0.01f});
            const V3 right = unit(cross(unit(V3{any(-0.4f, 0.4f), 1.0f, any(-0.4f, 0.4f)}), back)), up = cross(back, right);
            const float rows[9] = {right.x, right.y, right.z, up.x, up.y, up.z, back.x, back.y, back.z}, at[3] = {eye.x, eye.y, eye.z};
            float inHead[12];
            roofgun::GunInHead(b, geo, rows, at, inHead);
            const V3 off{any(-1.0f, 1.0f), any(-1.0f, 1.0f), any(-1.0f, 1.0f)};  // (a place in the world, from the eye)
            const V3 p = roofgun::InGun(b, geo, eye - b.axis + off);
            const float want[3] = {mountgun::Dot(off, right), mountgun::Dot(off, up), mountgun::Dot(off, back)};
            for (int i = 0; i < 3; ++i) {
                const float* r = inHead + 4 * i;
                worst = std::fmax(worst, std::fabs(r[0] * p.x + r[1] * p.y + r[2] * p.z + r[3] - want[i]));
                turned = std::fmax(turned, std::fabs(r[0] * r[0] + r[1] * r[1] + r[2] * r[2] - 1.0f));
            }
        }
    }
    Report("x2", "the gun's own frame in the head's space: every point where the gun's law and the head have it", worst < 0.0005f && turned < 0.001f, "%.3f mm off at the most, its axes %.5f from one long",
           worst * 1000.0f, turned);
}

void Time() {
    Play p;
    p.AtGun(0);
    p.TakeBoth();
    const auto spent = [] {  // (this thread's own time: the machine may be busy)
        FILETIME a, b, kernel, user;
        GetThreadTimes(GetCurrentThread(), &a, &b, &kernel, &user);
        return (static_cast<double>((static_cast<unsigned long long>(user.dwHighDateTime) << 32) | user.dwLowDateTime) +
                static_cast<double>((static_cast<unsigned long long>(kernel.dwHighDateTime) << 32) | kernel.dwLowDateTime)) / 10.0;
    };
    const double t0 = spent();
    p.Frames(20000, 0.2f, 5.0f);
    const double us = (spent() - t0) / 20000.0;
    Report("z1", "a frame's work, the made-up tank's with it", us < 100.0, "%.1f us", us);
}

}  // namespace

int main() {
    SeatTold();
    GeometryRows();
    Hulls();
    RingFound();
    RingRead();
    PartOfAGunAlone();
    Blasts();
    Hitches();
    BegunOnTheWay();
    for (const bool read : {true, false}) {
        std::printf("-- the ring %s\n", read ? "read" : "guessed from the camera");
        roofsim::g_ringRead = read;
        EyeOnTheMove();
        HandsOnIt();
        TankTurning();
        Picture();
        Trigger();
        Scenes();
        OtherMice();
    }
    roofsim::g_ringRead = true;
    Bones();
    WordsRead();
    Wired();
    GunSeen();
    Time();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
