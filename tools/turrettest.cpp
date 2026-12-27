// Every mounted gun's rules (docs/research/mounted_gun.md 20), without the game.
//   d  the gunner's first-person views while his vehicle drives (src/seatdrive.h as src/seatbody.h runs it): the arms' space's origin going from one whole
//      metre to the next over a step of the simulation, 0 to 25 m/s, straight, turning, bouncing, 30 to 144 pictures a second; the old rule shown failing;
//      nobody else's: a gunner a metre beside him, a man running past, his own feet on the ground after he got out
//   p  an eye's arms drawn twice, their depth and their colour (weapon.txt "turretpair"): both views of a pass and every draw of a view alike bit for bit, whatever is
//      built between them; the frame's first view told its build by its rows; the lines of the sources it all hangs on
//   h  the player's own hands there (src/turrethands.h): a free one at its controller in both eyes, closing on the handle in a tenth of a second, going back to its
//      controller as softly as it lets go, never the game's left on a handle
//   g  the arms hung on the gun (src/gunhang.h): a ride whose arms and views are a metre or a step apart in one picture of five, seen by both eyes, on the gun in
//      every picture; his upper arms never before his eyes with the muzzle down
//   k  the gun never lost (src/turrethold.h, src/roofgun.h, a made-up tank and player: tools/roofsim.h): swung 100 degrees round and back in one, two and three
//      seconds, a slow mount, the pitch's stops, a controller lost, a recenter, a scene; why a hand let go
//   t  both triggers
//   c  he stands behind the gun, whatever way his hands turn it
//   r  a recenter of the mod's or of the headset's own, with the gun held or not, a controller unseen, a scene; the words switched in the seat
//   a  every mounted gun alike: the Humvee's and the truck's
//   w  weapon.txt's words
// Usage: turrettest (from the project's folder). The exit code is the number of failed checks.

#include <windows.h>

#include <algorithm>
#include <cstdarg>
#include <cstdio>
#include <string>
#include <vector>

#include "../src/gunhang.h"
#include "../src/mountgun.h"
#include "../src/seatbody.h"
#include "../src/turrethands.h"
#include "../src/turretwords.h"
#include "roofsim.h"

namespace {

using mountgun::kDeg;
using mountgun::V3;

int g_failed = 0, g_counted = 0;

void Report(const char* id, const char* what, bool pass, const char* format, ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}

// ------------------------------------------------------------------ d: the drive ------------------------------------------------------------------

void RowsLooking(float yaw, float pitch, float rows[9]) {
    const V3 forward = mountgun::Forward(yaw, pitch), back = forward * -1.0f;
    V3 up{0.0f, 1.0f, 0.0f};
    up = up - forward * mountgun::Dot(up, forward);
    up = up * (1.0f / mountgun::Length(up));
    const V3 right{up.y * back.z - up.z * back.y, up.z * back.x - up.x * back.z, up.x * back.y - up.y * back.x};
    const V3 r[3] = {right, up, back};
    for (int i = 0; i < 3; ++i)
        rows[3 * i] = r[i].x, rows[3 * i + 1] = r[i].y, rows[3 * i + 2] = r[i].z;
}

// The game's per-view constants (tools/mountguntest.cpp's MakePerView).
void MakePerView(float* f, const float rows[9], const double eye[3]) {
    for (int i = 0; i < static_cast<int>(viewturn::kPerViewBytes / 4); ++i)
        f[i] = 0.25f * (i % 9);
    float* view = f + viewturn::kViewAt;
    float* p = f + viewturn::kProjectionAt;
    for (int r = 0; r < 3; ++r) {
        for (int i = 0; i < 3; ++i)
            view[4 * r + i] = rows[3 * r + i];
        view[4 * r + 3] = static_cast<float>(-(rows[3 * r] * eye[0] + rows[3 * r + 1] * eye[1] + rows[3 * r + 2] * eye[2]));
    }
    view[12] = view[13] = view[14] = 0.0f;
    view[15] = 1.0f;
    for (int i = 0; i < 16; ++i)
        p[i] = 0.0f;
    p[0] = p[5] = 0.75519f;
    p[10] = -1.0005f, p[11] = -0.06003f, p[14] = -1.0f;
    viewturn::Mul4(p, view, f + viewturn::kViewProjectionAt);
    for (int r = 0; r < 4; ++r) {
        for (int c = 0; c < 3; ++c)
            f[viewturn::kFromEyeAt + 4 * r + c] = p[4 * r] * view[c] + p[4 * r + 1] * view[4 + c] + p[4 * r + 2] * view[8 + c];
        f[viewturn::kFromEyeAt + 4 * r + 3] = p[4 * r + 3];
    }
    for (int i = 0; i < 3; ++i)
        f[viewturn::kEyeAt + i] = static_cast<float>(eye[i]);
}

struct P3 {
    double v[3];
};
// The vehicle's way: speed ahead, a turn, a bounce; the gun swung on it.
struct Way {
    double speed = 0.0, turn = 0.0, bounce = 0.0, heading = 0.7, swing = 0.0;
    double from[3] = {-190.3, 112.4, -1490.7};
    double gunFrom = 0.0, gunTurn = 0.0;  // the gun turned steadily, the vehicle standing: the camera on its arm of a metre
    P3 Vehicle(double t) const {
        P3 p{{from[0], from[1], from[2]}};
        if (std::fabs(turn) < 1e-9) {
            p.v[0] += speed * t * std::sin(heading), p.v[2] += speed * t * std::cos(heading);
        } else {
            p.v[0] += speed / turn * (std::cos(heading) - std::cos(heading + turn * t)), p.v[2] += speed / turn * (std::sin(heading + turn * t) - std::sin(heading));
        }
        p.v[1] += bounce * std::sin(2.0 * 3.14159265 * 2.0 * t);
        return p;
    }
    // The gun's camera on it: 0.9 m off its middle, swung with the gun.
    P3 Camera(double t) const {
        P3 p = Vehicle(t);
        const double yaw = heading + turn * t + swing * std::sin(2.0 * t);
        p.v[0] += 0.9 * std::sin(yaw) * 0.2 + 0.4, p.v[1] += 3.1, p.v[2] += 0.9 * std::cos(yaw) * 0.2 + 0.3;
        if (gunTurn != 0.0)
            p.v[0] = from[0] - 0.9 * std::sin(gunFrom + gunTurn * t), p.v[2] = from[2] - 0.9 * std::cos(gunFrom + gunTurn * t);
        return p;
    }
};
// The arms' space's origin on an axis, the vehicle's own camera at v: the whole metre under it, the level's zero within 20 m of that (armszero.h).
double Whole(double v) { return std::fabs(v) < armszero::kBand ? 0.0 : std::floor(v); }
struct Play {
    Way way;
    double fps = 72.0;
    bool on = true;
    bool zero = true;        // "turretzero"
    double camera = 0.0;     // the view's camera this far off its picture's (m)
    double tooFar = 0.0;     // the most a palm of his stood off the handle, as either eye sees it (m)
    int views = 0, off = 0, left = 0, carried = 0;
    int others = 0;          // 1: a gunner a metre beside him, 2: a man running past at 7 m/s
    int otherViews = 0, taken = 0;
    int farOut = 0, notHis = 0, mains = 0, mainsMissed = 0;  // his views with the origin 5 m and more off; those of them whose gloves aren't known for his; the main views, and those not told as such
};
void Run(Play& p, double seconds) {
    constexpr double kStep = 1.0 / 30.0;
    seatbody::Passes passes;
    seatbody::Build builds[4];
    uint32_t serial = 0, frame = 100;
    for (int n = 0; n < static_cast<int>(seconds * p.fps); ++n) {
        const double t = 1.0 + n / p.fps, drawnAt = t - 1.0 / p.fps;
        const P3 cam = p.way.Camera(t);
        // This picture's build.
        for (int k = 3; k > 0; --k)
            builds[k] = builds[k - 1];
        seatbody::Build& b = builds[0];
        b.have = true;
        const float yaw = static_cast<float>(p.way.heading + 0.3 * std::sin(1.3 * t));
        RowsLooking(yaw, -0.2f, b.rows);
        for (int i = 0; i < 3; ++i) {
            b.game[i] = static_cast<float>(cam.v[i]);
            for (int e = 0; e < 2; ++e)
                b.eye[e][i] = b.game[i] + (i == 1 ? 0.05 : -0.08) + b.rows[i] * (e ? 0.032 : -0.032);
        }
        b.serial = ++serial, b.at = t;
        ++frame;
        const int count = serial < 4 ? static_cast<int>(serial) : 4;
        if (count < 4)
            continue;
        const seatbody::Build& drawn = builds[1];  // (drawing a build behind)
        // The arms' space's origin: whole metres at each step of the simulation, blended from one to the next between them.
        const double step = std::floor(drawnAt / kStep), part = drawnAt / kStep - step;
        const P3 was = p.way.Camera((step - 1.0) * kStep), is = p.way.Camera(step * kStep);
        double origin[3];
        for (int i = 0; i < 3; ++i)
            origin[i] = Whole(was.v[i]) * (1.0 - part) + Whole(is.v[i]) * part;
        float weaponRows[9];
        RowsLooking(yaw + 0.05f, -0.15f, weaponRows);
        const float handle[3] = {0.12f, -0.34f, 0.71f};  // (from the camera)
        passes.drive.on = p.on;
        passes.zero = p.zero;
        for (int pass = 0; pass < 2; ++pass) {
            float f[viewturn::kPerViewBytes / 4];
            // Another man's first-person view in the same space, before his own in one picture, after them in the next.
            const auto stranger = [&] {
                const double run = std::fmod(7.0 * t, 12.0) - 6.0, ahead = p.others == 2 ? run : 0.0, beside = p.others == 2 ? 1.2 : 1.0, up = p.others == 2 ? -1.3 : 0.0;
                const double off3[3] = {beside * std::cos(p.way.heading) + ahead * std::sin(p.way.heading), up, -beside * std::sin(p.way.heading) + ahead * std::cos(p.way.heading)};
                double eye[3];
                for (int i = 0; i < 3; ++i)
                    eye[i] = drawn.game[i] + off3[i] - origin[i];
                MakePerView(f, weaponRows, eye);
                const seatbody::Placed q = seatbody::PlacePerView(f, builds, count, pass, passes, true);
                if (n >= 20)
                    ++p.otherViews, p.taken += q.verdict == seatbody::Verdict::kMoved || q.verdict == seatbody::Verdict::kAtItsEye || q.verdict == seatbody::Verdict::kNoPass;
            };
            seatbody::BeginFrame(passes, frame);
            if (p.others && n % 2)
                stranger();
            for (int k = 0; k < 6; ++k) {
                if (k == 2 && p.others && !(n % 2))
                    stranger();
                seatbody::BeginFrame(passes, frame);
                if (k >= 2) {  // the pass's main views (they name its build and its eye)
                    MakePerView(f, drawn.rows, drawn.eye[pass]);
                    ++p.mains;
                    p.mainsMissed += seatbody::PlacePerView(f, builds, count, pass, passes, true).verdict != seatbody::Verdict::kMainView;
                    continue;
                }
                double eye[3];
                for (int i = 0; i < 3; ++i)
                    eye[i] = drawn.game[i] - origin[i] + p.camera * (i == 0 ? 1.0 : i == 1 ? -0.5 : 0.7);
                MakePerView(f, weaponRows, eye);
                const seatbody::Placed q = seatbody::PlacePerView(f, builds, count, pass, passes, true);
                if (n < 20)
                    continue;  // (the passes and the speed just told)
                ++p.views;
                p.carried += q.carried;
                const bool told = q.verdict == seatbody::Verdict::kMoved || q.verdict == seatbody::Verdict::kAtItsEye;
                p.left += !told;
                // His gloves' first bone, as skin.cpp's PlayersOwn asks: by the origin, else by his view's eye where that is told.
                bool byOrigin = true, byEye = told;
                for (int i = 0; i < 3; ++i) {
                    const double bone = drawn.game[i] + handle[i] - origin[i];
                    byOrigin = byOrigin && std::fabs(bone) < 5.0;
                    byEye = byEye && std::fabs(bone - q.eye[i]) < 5.0;
                }
                p.farOut += !byOrigin, p.notHis += !byOrigin && !byEye;
                viewturn::BodyView v;
                viewturn::ReadPerView(f, v);
                double off = 0.0;
                for (int r = 0; r < 3; ++r) {
                    double seen = 0.0, truth = 0.0;
                    for (int i = 0; i < 3; ++i) {
                        seen += v.rows[3 * r + i] * (drawn.game[i] + handle[i] - origin[i] - v.eye[i]);
                        truth += drawn.rows[3 * r + i] * (drawn.game[i] + handle[i] - drawn.eye[pass][i]);
                    }
                    off += (seen - truth) * (seen - truth);
                }
                off = std::sqrt(off);
                p.tooFar = std::fmax(p.tooFar, off);
                p.off += off > 0.035;
            }
        }
    }
}

void Driving() {
    int runs = 0, off = 0, views = 0, left = 0, carried = 0;
    double worst = 0.0;
    const auto all = [&](double camera, int two) {
        runs = off = views = left = carried = 0;
        worst = 0.0;
        for (double fps : {30.0, 36.0, 60.0, 71.3, 72.0, 90.7, 144.0})
            for (double speed : {0.0, 3.0, 5.0, 7.5, 11.0, 16.0, 20.0, 25.0})
                for (int way = 0; way < 4; ++way)
                    for (double heading : {0.0, 0.7, -2.2}) {
                        Play p;
                        p.fps = fps, p.camera = camera;
                        if (two)
                            p.way.from[0] = -190.3 - 0.9 * 0.2 * std::sin(0.7853981633974483) - 0.4, p.way.from[2] = -1490.3 - 0.9 * 0.2 * std::cos(0.7853981633974483) - 0.3;
                        p.way.speed = speed, p.way.heading = two ? 0.7853981633974483 : heading;
                        p.way.turn = !two && (way == 1 || way == 3) ? 60.0 * kDeg : 0.0;
                        p.way.bounce = way >= 2 ? 0.1 : 0.0;
                        p.way.swing = way == 3 ? 1.0 : 0.0;
                        Run(p, 6.0);
                        ++runs, off += p.off, views += p.views, left += p.left, carried += p.carried;
                        worst = std::fmax(worst, p.tooFar);
                    }
    };
    all(0.0, 0);
    Report("d1", "driving at 0 to 25 m/s, straight, turning 60 degrees a second, bouncing, at 30 to 144 pictures a second, the arms' space going from metre to metre: his palms on the handles, both eyes",
           off <= views / 2000 && carried > views / 50, "%d runs, %d views, %d told between two metres, %d over 3.5 cm off, %d left, %.1f mm the worst", runs, views, carried, off, left, worst * 1000.0);
    all(0.004, 0);
    Report("d2", "the same with the view's own camera 4 mm off the picture's", off <= views / 2000, "%d of %d over 3.5 cm off, %d left, %.1f mm the worst", off, views, left, worst * 1000.0);
    all(0.0, 1);
    Report("d3", "two axes carried on in one step (each up to 3 cm short of its metre)", worst < 0.045 && left == 0, "%d of %d over 3.5 cm off, %d left, %.1f mm the worst", off, views, left, worst * 1000.0);
    Play was;
    was.on = false, was.way.speed = 7.5, was.way.heading = 0.7;
    Run(was, 10.0);
    Play now = was;
    now.on = true, now.views = now.off = now.left = now.carried = 0, now.tooFar = 0.0;
    Run(now, 10.0);
    Report("d4", "the old rule (turretsteady 0) at 7.5 m/s throws the arms up to half a metre in one picture of ten and more, as the film has it; the new one never", was.off > was.views / 12 && was.tooFar > 0.3 && now.off == 0,
           "old %d of %d, %.0f cm the most; new %d", was.off, was.views, was.tooFar * 100.0, now.off);
    // The tank standing, the gun turned slowly and fast over a whole metre along the one axis and the other: the camera hangs a metre behind the pivot.
    {
        int thrown = 0, before = 0, told = 0, seen = 0;
        double most = 0.0;
        for (int axis = 0; axis < 2; ++axis)
            for (double rate : {2.0, 5.0, 15.0, 90.0})
                for (double fps : {36.0, 71.3, 72.0, 90.7})
                    for (int on = 0; on < 2; ++on) {
                        Play p;
                        p.on = on != 0, p.fps = fps;
                        // (the border in the middle of the turn, the gun going across it)
                        const double seconds = 40.0 / rate + 1.5, half = 0.5 * rate * kDeg * seconds;
                        p.way.from[0] = -190.0 + (axis == 0 ? 0.0 : 0.5), p.way.from[2] = -1490.0 + (axis == 0 ? 0.5 : 0.0);
                        p.way.gunTurn = rate * kDeg, p.way.gunFrom = (axis == 0 ? 0.0 : 0.5 * 3.14159265) - half - rate * kDeg;
                        Run(p, seconds);
                        (on ? thrown : before) += p.off;
                        told += p.carried, seen += p.views;
                        most = on ? std::fmax(most, p.tooFar) : most;
                    }
        Report("d5", "the tank standing, the gun turned at 2 to 90 degrees a second over a whole metre: the arms on it all the way, as they weren't before", thrown == 0 && before > 0 && told > 0,
               "%d views, %d told between two metres, %d off (%.1f mm the worst), before %d", seen, told, thrown, most * 1000.0, before);
    }
    double origin[3], off1 = 0.0;
    int going = 0;
    const double game[3] = {100.25, 50.5, -20.75}, his[3] = {0.25, 0.5, 0.0}, others[3] = {-0.65, 1.1, 0.9}, bad[3] = {std::nan(""), 0.0, 0.0}, two[3] = {0.18, 0.5, 0.18}, swung[3] = {0.20, 0.5, -0.70};
    const bool one = seatdrive::Space(0.0, his, game, origin, off1, going) && origin[0] == 100.0 && origin[2] == -20.75 && going == 1;
    Report("d6", "a camera off the picture's on every axis is nobody's of his, two axes at once only driving, a swung gun's lag none of it; no number, none",
           one && !seatdrive::Space(8.0, others, game, origin, off1, going) && !seatdrive::Space(8.0, bad, game, origin, off1, going) && !seatdrive::Space(0.1, two, game, origin, off1, going) &&
               !seatdrive::Space(0.1, swung, game, origin, off1, going),
           "%d", one);
}

// Over the level's zero (armszero.h): along one axis and the other, both ways; standing there, driving with the third axis at it all the while; the middle of the level.
void OverZero() {
    Play was[2], now[2];
    const auto add = [](Play& a, const Play& b) {
        a.views += b.views, a.off += b.off, a.left += b.left, a.farOut += b.farOut, a.notHis += b.notHis, a.mains += b.mains, a.mainsMissed += b.mainsMissed;
        a.tooFar = std::fmax(a.tooFar, b.tooFar);
    };
    int runs = 0;
    for (double fps : {36.0, 60.0, 71.3, 72.0, 90.7, 144.0})
        for (double speed : {0.0, 3.0, 5.9, 12.0, 25.0})
            for (int way = 0; way < 4; ++way)
                for (int where = 0; where < 6; ++where)
                    for (int zero = 0; zero < 2; ++zero) {
                        Play p;
                        p.fps = fps, p.zero = zero != 0, p.way.speed = speed, p.way.heading = 1.5707963 * way + 0.17;
                        p.way.bounce = where == 4 ? 0.1 : 0.0;
                        const double seconds = speed > 0.0 ? std::fmin(56.0 / speed, 12.0) : 1.5, half = 0.5 * speed * seconds;
                        const double x = std::sin(p.way.heading), z = std::cos(p.way.heading);
                        // 0: over z = 0 far from x = 0 (or over x = 0); 1: the same with the way's middle at the band's border; 2: the height near zero, far from both; 3: all three; 4: 1 with a bounce; 5: along a border.
                        const double mid[6][3] = {{435.3, 111.6, 0.4}, {435.3, 111.6, -20.2}, {435.3, 4.1, 300.2}, {0.7, 2.2, -0.6}, {435.3, 111.6, 20.1}, {435.3, 111.6, 19.4}};
                        const bool across = way % 2 != 0 && where != 2;
                        p.way.from[0] = (across ? mid[where][2] : mid[where][0]) - half * x;
                        p.way.from[1] = mid[where][1];
                        p.way.from[2] = (across ? mid[where][0] : mid[where][2]) - half * z;
                        Run(p, seconds + 0.5);
                        add(zero ? now[where == 3] : was[where == 3], p);
                        if (zero && (p.left || p.off || p.notHis) && std::getenv("ZERO_ALL"))
                            std::printf("  %.1f a second, %.1f m/s, way %d, where %d: %d of %d left, %d not known, %d off, %.0f mm\n", fps, speed, way, where, p.left, p.views, p.notHis, p.off, p.tooFar * 1000.0);
                        ++runs;
                    }
    Report("z1", "driving over the level's zero, along it, its height near zero: every view of his told, his arms his own, his palms on the handles", now[0].left == 0 && now[0].notHis == 0 && now[0].off <= now[0].views / 2000 && now[0].farOut > 1000,
           "%d runs, %d views, %d of them more than 5 m from the origin; %d left, %d with arms not known for his, %d over 3.5 cm off, %.1f mm the worst", runs / 2, now[0].views, now[0].farOut, now[0].left, now[0].notHis, now[0].off, now[0].tooFar * 1000.0);
    Report("z2", "... in the middle of the level, where the space is the world itself: the same, and every main view still told as one", now[1].left == 0 && now[1].notHis == 0 && now[1].off <= now[1].views / 2000 && now[1].mainsMissed == 0 && now[0].mainsMissed == 0,
           "%d views, %d left, %d not known, %d off, %.1f mm; the main views missed %d of %d and %d of %d", now[1].views, now[1].left, now[1].notHis, now[1].off, now[1].tooFar * 1000.0, now[1].mainsMissed, now[1].mains, now[0].mainsMissed, now[0].mains);
    Report("z3", "the old rule (turretzero 0) leaves them there, as the film of the highway has it", was[0].left > 1000 && was[0].notHis > 1000, "%d of %d left, %d not known; in the middle %d of %d left, %d main views missed", was[0].left,
           was[0].views, was[0].notHis, was[1].left, was[1].views, was[1].mainsMissed);
    // The highway's own drive: 5.9 m/s, from z = 37 to -26 with x going on by 2.8 m/s.
    Play old, own;
    old.zero = false;
    for (Play* p : {&old, &own}) {
        p->way.speed = 5.9, p->way.heading = 3.14159265 - 0.49;
        p->way.from[0] = 419.2, p->way.from[1] = 108.4, p->way.from[2] = 37.6;
        Run(*p, 12.5);
    }
    Report("z4", "Thunder Run's highway, 14:05:38 to :50: before, some five seconds without his views; now none", old.left > 4.5 * 72 * 4 && old.left < 6.5 * 72 * 4 && own.left == 0 && own.notHis == 0 && own.off == 0,
           "before %d views left (%.1f s), %d not known; now %d, %d, %.1f mm the worst", old.left, old.left / (72.0 * 4.0), old.notHis, own.left, own.notHis, own.tooFar * 1000.0);
    // Others' views near it: a gunner a metre beside him, a man running past.
    int taken[2] = {}, seen = 0;
    for (int who = 1; who <= 2; ++who)
        for (double heading : {0.1, 0.7, 1.2, -2.2})
            for (int zero = 0; zero < 2; ++zero) {
                Play p;
                p.others = who, p.zero = zero != 0, p.way.speed = 5.9, p.way.heading = heading;
                p.way.from[0] = 435.3, p.way.from[1] = 111.6, p.way.from[2] = -5.9 * 6.0 * std::cos(heading);
                Run(p, 12.0);
                taken[zero] += p.taken, seen += zero ? p.otherViews : 0;
            }
    Report("z5", "a gunner a metre beside him and a man running past, over it: hardly ever taken for him", taken[1] <= seen / 200, "%d of %d (before %d)", taken[1], seen, taken[0]);
}

// Nobody else's view taken for his.
void Strangers() {
    int taken[2][2] = {}, seen[2] = {}, off = 0, views = 0;  // [who][the rule: before, now]
    for (int who = 1; who <= 2; ++who)
        for (double speed : {0.0, 3.0, 7.5, 12.0, 20.0})
            for (double heading : {0.1, 0.35, 0.7, 1.2, -0.9, -2.2})  // (a man a whole metre off on every axis to 2 cm can't be told from him: none of these)
                for (int on = 0; on < 2; ++on) {
                    Play p;
                    p.on = on != 0, p.others = who, p.way.speed = speed, p.way.heading = heading;
                    Run(p, 8.0);
                    taken[who - 1][on] += p.taken;
                    if (on)
                        seen[who - 1] += p.otherViews, off += p.off, views += p.views;
                }
    Report("d7", "a gunner a metre beside him, a man running past at 7 m/s, his vehicle standing and driving: hardly ever taken for him, no oftener than before, and his own arms on the gun all the while",
           taken[0][1] <= seen[0] / 1000 && taken[1][1] <= seen[1] / 1000 && taken[0][1] <= taken[0][0] && off <= views / 1000, "the gunner %d of %d (before %d), the runner %d of %d (before %d); his own %d of %d off", taken[0][1], seen[0], taken[0][0],
           taken[1][1], seen[1], taken[1][0], off, views);
    // He got out of a tank driving at 7.5 m/s: his own feet on the ground beside it, builds of the seat still fresh, wherever the whole metres fall.
    int put = 0, places = 0;
    for (int k = 0; k < 400; ++k) {
        seatbody::Passes passes;
        passes.drive.on = true;
        seatbody::Build b[4];
        const double seat[3] = {100.4 + 0.013 * k, 53.2 + 0.007 * k, -20.6 + 0.029 * k};
        for (int i = 3; i >= 0; --i) {
            b[i].have = true, b[i].serial = 9u - i, b[i].at = 2.0 - i / 72.0;
            RowsLooking(0.2f, 0.0f, b[i].rows);
            for (int a = 0; a < 3; ++a)
                b[i].game[a] = b[i].eye[0][a] = b[i].eye[1][a] = seat[a] - (a == 2 ? 7.5 * i / 72.0 : 0.0);
        }
        float f[viewturn::kPerViewBytes / 4];
        seatbody::BeginFrame(passes, 5);
        // (his last view in the seat, then his feet 3.7 m from it)
        const double metres[3] = {std::floor(seat[0]), std::floor(seat[1]), std::floor(seat[2])};
        double eye[3] = {seat[0] - metres[0], seat[1] - metres[1], seat[2] - metres[2]};
        MakePerView(f, b[0].rows, eye);
        seatbody::PlacePerView(f, b, 4, 0, passes, true);
        eye[0] += 2.35, eye[1] -= 1.8, eye[2] += 2.45;
        MakePerView(f, b[0].rows, eye);
        const seatbody::Verdict v = seatbody::PlacePerView(f, b, 4, 0, passes, true).verdict;
        ++places, put += v == seatbody::Verdict::kMoved || v == seatbody::Verdict::kAtItsEye || v == seatbody::Verdict::kNoPass;
    }
    Report("d8", "his own feet on the ground after getting out, 3.7 m from the seat: not put into it", put == 0, "%d of %d places", put, places);
    // A blend three metres from his last view's own space is another man's; after a quarter of a second without one of his it may be his again; none told yet: his.
    seatdrive::Drive d;
    const double near1[3] = {100.4, 50.0, -20.0}, far1[3] = {103.4, 50.0, -20.0};
    const bool first = seatdrive::Follows(d, far1, 5.0, false);
    seatdrive::Told(d, near1, 5.0, true);
    Report("d9", "an origin on its way goes on from where his last view had it: a metre a step of the simulation and no further",
           first && seatdrive::Follows(d, near1, 5.0, false) && !seatdrive::Follows(d, far1, 5.0 + 1.0 / 72.0, false) && !seatdrive::Follows(d, far1, 5.0 + 1.0 / 72.0, true) && seatdrive::Follows(d, far1, 5.25, false), "%d", first);
}

// ------------------------------------------------------------------ h: his own hands ------------------------------------------------------------------

void OwnHands() {
    Report("h1", "the arms' draws are his whatever the stencil holds (2 at a vehicle's gun); with the word off only the arms' on foot",
           turrethands::OwnArms(2, true) && turrethands::OwnArms(32, true) && !turrethands::OwnArms(2, false) && turrethands::OwnArms(32, false), "2 and 32");
    Report("h6", "no hands made for a draw: the game's arms with the mod's hands switched off (Insert), only what holds the gun with them on; with the word off the game's either way",
           turrethands::GamesArms(false, true, false) && !turrethands::GamesArms(false, true, true) && turrethands::GamesArms(false, false, true) && !turrethands::GamesArms(true, true, true) &&
               !turrethands::GamesArms(true, true, false),
           "%d", turrethands::GamesArms(false, true, false));
    // His hands 40 cm before the head, the picture turned and its eyes moved off the game's camera as at the gun; the game's arms somewhere else.
    const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
    seathands::Hands h;
    for (int s = 0; s < 2; ++s) {
        h.seen[s] = true;
        std::memcpy(h.glove[s], one, sizeof(one));
        h.glove[s][3] = s == 0 ? -0.2f : 0.25f, h.glove[s][7] = -0.3f, h.glove[s][11] = -0.4f;
    }
    for (auto& b : h.left)
        std::memcpy(b, one, sizeof(one));
    for (auto& b : h.right)
        std::memcpy(b, one, sizeof(one));
    float palette[dimaarms::kPaletteBones][12], out[dimaarms::kPaletteBones][12];
    for (auto& b : palette) {
        std::memcpy(b, one, sizeof(one));
        b[3] = 1.3f, b[7] = 0.4f, b[11] = 0.9f;
    }
    const dimaarms::Row& gloves = dimaarms::kMarineRows[dimaarms::kGlovesRow];
    float rows[9];
    RowsLooking(0.7f, -0.2f, rows);
    double worst = 0.0;
    int left = 0;
    for (int eye = 0; eye < 2; ++eye) {
        const float along = eye == 0 ? -0.032f : 0.032f;
        double at[3];
        for (int i = 0; i < 3; ++i)
            at[i] = 0.4 + 0.1 * i + rows[i] * along;
        float f[viewturn::kPerViewBytes / 4], toDraw[12];
        MakePerView(f, rows, at);
        viewturn::BodyView v;
        const bool read = viewturn::ReadPerView(f, v) == viewturn::kPerViewOk && seathands::ToDraw(v.rows, v.eye, along, nullptr, toDraw);
        const float open[2] = {};
        const bool made = read && turrethands::ArmBones(h, open, toDraw, gloves.bones, gloves.count, palette[0], out);
        for (int s = 0; s < 2 && made; ++s) {
            // The glove's own origin through this eye's view: where the controller is from this eye.
            float world[3], seen[3];
            const int k = s == 0 ? 1 : 32;
            seathands::At(out[k], seathands::kPalm[s], world);
            for (int r = 0; r < 3; ++r)
                seen[r] = static_cast<float>(rows[3 * r] * (world[0] - at[0]) + rows[3 * r + 1] * (world[1] - at[1]) + rows[3 * r + 2] * (world[2] - at[2]));
            for (int i = 0; i < 3; ++i)
                worst = std::fmax(worst, std::fabs(seen[i] - (h.glove[s][3 + 4 * i] + seathands::kPalm[s][i] - (i == 0 ? along : 0.0f))));
            left += std::memcmp(out[k], palette[k], sizeof(out[k])) == 0;
        }
        worst = made ? worst : 1.0;
    }
    Report("h2", "a hand that doesn't hold is his own, at its controller, in both eyes: none of the game's left on a handle", worst < 0.0002 && left == 0, "%.3f mm off at most, %d the game's",
           worst * 1000.0, left);
    // A take and a let-go at 72 and at 30 pictures a second: the palm from the controller to the handle, never back, all the way in a tenth of a second.
    bool closes = true;
    float took[2] = {}, gave[2] = {}, longest = 0.0f, jump = 0.0f;
    for (int rate = 0; rate < 2; ++rate) {
        const float dt = rate == 0 ? 1.0f / 72.0f : 1.0f / 30.0f;
        float closed[2] = {}, last = -0.2f;
        for (int k = 0; k < 30 && closed[0] < 1.0f; ++k) {
            closed[0] = turrethands::CloseStep(closed[0], true, dt);
            took[rate] += dt;
            closes = closes && turrethands::ArmBones(h, closed, one, gloves.bones, gloves.count, palette[0], out) && out[1][3] >= last && out[32][3] == 0.25f;
            longest = std::fmax(longest, out[1][3] - last);
            last = out[1][3];
        }
        closes = closes && out[1][3] == palette[1][3] && took[rate] <= turrethands::kClose + dt;
        const float way = out[1][3] + 0.2f;
        last = out[1][3];
        for (int k = 0; k < 30 && closed[0] > 0.0f; ++k) {
            closed[0] = turrethands::CloseStep(closed[0], false, dt);
            gave[rate] += dt;
            closes = closes && turrethands::ArmBones(h, closed, one, gloves.bones, gloves.count, palette[0], out) && out[1][3] <= last && out[32][3] == 0.25f;
            longest = std::fmax(longest, last - out[1][3]);
            if (rate == 0)
                jump = std::fmax(jump, (last - out[1][3]) / way);
            last = out[1][3];
        }
        closes = closes && out[1][3] == -0.2f && gave[rate] <= turrethands::kClose + dt;
    }
    Report("h3", "a hand taking its handle closes on it in a tenth of a second, one letting go is back at its controller as softly, never in one jump, the other never stirs",
           closes && jump < 0.25f, "%.0f and %.0f ms there, %.0f and %.0f back, %.0f %% of the way in one picture at 72 a second at the most", took[0] * 1000.0f, took[1] * 1000.0f, gave[0] * 1000.0f,
           gave[1] * 1000.0f, jump * 100.0f);
    // A controller lost: the hand on the gun stays there, a free one isn't drawn; no hands made at all: nothing of the game's but what holds.
    h.seen[0] = h.seen[1] = false;
    const float holds[2] = {1.0f, 0.0f};
    const bool lost = turrethands::ArmBones(h, holds, one, gloves.bones, gloves.count, palette[0], out);
    Report("h4", "a controller lost: a hand on the gun stays on it, a free one is folded away, never the game's in its place",
           lost && std::memcmp(out[1], palette[1], sizeof(out[1])) == 0 && out[32][0] == 0.0f && out[32][5] == 0.0f, "%.1f %.1f", out[1][3], out[32][0]);
    // Nothing of him folded onto the picture's eye: these draws aren't cut at the near plane (skin.cpp's NoNearCut), and a corner at the eye lies anywhere in the
    // picture, black over half of it (the films of 2026-12-23 07:30). Every draw of his arms, each hand seen or not, free or on the gun, his arms solved or not.
    float nearest = 10.0f, apart = 0.0f;
    int folds = 0;
    for (int way = 0; way < 32; ++way) {
        h.seen[0] = (way & 1) != 0, h.seen[1] = (way & 2) != 0;
        const float on[2] = {(way & 4) ? 1.0f : 0.0f, (way & 8) ? 1.0f : 0.0f};
        const bool grips[2] = {on[0] > 0.0f, on[1] > 0.0f};
        h.haveChest = h.arm[0] = h.arm[1] = (way & 16) != 0;
        h.chest[0] = 0.0f, h.chest[1] = -0.24f, h.chest[2] = 0.07f;
        for (int s = 0; s < 2; ++s) {
            for (auto& part : h.forearm[s])
                std::memcpy(part, h.glove[s], sizeof(part));
            std::memcpy(h.fold[s], &h.glove[s][3], sizeof(float)), h.fold[s][1] = h.glove[s][7], h.fold[s][2] = h.glove[s][11];
        }
        for (const dimaarms::Row& row : dimaarms::kMarineRows) {
            float point[2][3] = {};
            for (int eye = 0; eye < 2; ++eye) {
                const float along = eye == 0 ? -0.032f : 0.032f;
                double at[3];
                for (int i = 0; i < 3; ++i)
                    at[i] = 0.4 + 0.1 * i + rows[i] * along;
                float toDraw[12];
                for (int old = 0; old < 2 && seathands::ToDraw(rows, at, along, nullptr, toDraw); ++old) {
                    if (!(old ? roofgun::ArmBones(h, grips, toDraw, row.bones, row.count, palette[0], out)
                              : turrethands::ArmBones(h, on, toDraw, row.bones, row.count, palette[0], out)))
                        nearest = 0.0f;
                    for (int k = 0; k < row.count; ++k) {
                        const seathands::Part part = seathands::PartOf(row.bones[k]);
                        if (part.side >= 0 && (h.seen[part.side] || on[part.side] > 0.0f))
                            continue;
                        const float d[3] = {out[k][3] - static_cast<float>(at[0]), out[k][7] - static_cast<float>(at[1]), out[k][11] - static_cast<float>(at[2])};
                        nearest = std::fmin(nearest, std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]));
                        for (int i = 0; i < 3; ++i)
                            point[eye][i] = out[k][3 + 4 * i];
                        ++folds;
                    }
                }
            }
            for (int i = 0; i < 3; ++i)
                apart = std::fmax(apart, std::fabs(point[0][i] - point[1][i]));
        }
    }
    Report("h5", "his body and a hand not seen fold behind his eyes, the same place for both, never onto one of them", folds > 1000 && nearest > 0.15f && apart < 1e-5f,
           "%d folds, the nearest %.0f cm from the eye, %.4f mm apart between the eyes", folds, nearest * 100.0f, apart * 1000.0f);
}

// ------------------------------------------------------------------ g: hung on the gun ------------------------------------------------------------------

// The game's gunner on a made-up tank's gun: every bone of a side one stiff piece, its palm where the game holds the handle, turned as a hand on it.
struct Gunner {
    roofsim::Tank tank;
    mountgun::Geometry g;
    V3 stir;             // the pose's own small move on the gun
    double space[3] = {};  // the arms' space's origin

    explicit Gunner(int mount) {
        tank.mount = mount;
        tank.gunYaw = 0.8f;
        roofgun::GeometryOf(mount, roofgun::Words{}, g);
    }
    // A side's move from the bind space into the arms' space.
    void Side(int s, float* m) const {
        const V3 along = s == 0 ? V3{0.6f, 0.0f, 0.8f} : V3{-0.6f, 0.0f, 0.8f}, up{0.0f, 1.0f, 0.0f}, out = roofgun::Cross(up, along);
        const roofgun::Hull h = tank.Frame();
        const V3 columns[3] = {out, up, along};
        V3 turned[3];
        for (int c = 0; c < 3; ++c)
            turned[c] = roofgun::Unlevel(h.y, mountgun::Turn(tank.gunYaw, mountgun::Tilt(tank.gunPitch, columns[c])));
        const V3 palm = tank.OnGun(g.handle[s] + V3{s == 0 ? 0.03f : -0.03f, 0.02f, -0.05f} + stir);
        const float* p = seathands::kPalm[s];
        const V3 at = palm - (turned[0] * p[0] + turned[1] * p[1] + turned[2] * p[2]);
        const float row[3][3] = {{turned[0].x, turned[1].x, turned[2].x}, {turned[0].y, turned[1].y, turned[2].y}, {turned[0].z, turned[1].z, turned[2].z}};
        const double o[3] = {at.x - space[0], at.y - space[1], at.z - space[2]};
        for (int i = 0; i < 3; ++i) {
            for (int j = 0; j < 3; ++j)
                m[4 * i + j] = row[i][j];
            m[4 * i + 3] = static_cast<float>(o[i]);
        }
    }
    void Palette(const dimaarms::Row& r, float (*out)[12]) const {
        float m[2][12];
        Side(0, m[0]), Side(1, m[1]);
        for (int k = 0; k < r.count; ++k)
            std::memcpy(out[k], m[seathands::PartOf(r.bones[k]).side == 1], sizeof(m[0]));
    }
    // The build the picture is made of: his head behind the gun, looking a little aside.
    gunhang::Picture Build(float look) const {
        gunhang::Picture p;
        p.gun.have = p.gun.gun = p.gun.hull = true;
        p.gun.axis = tank.Ring(), p.gun.up = tank.Frame().y;
        p.gun.gunYaw = tank.gunYaw, p.gun.gunPitch = tank.gunPitch;
        const V3 eye = roofgun::EyeAt(p.gun.axis, p.gun.up, tank.gunYaw, g.eye);
        p.head[0] = eye.x, p.head[1] = eye.y, p.head[2] = eye.z;
        RowsLooking(tank.gunYaw + look, -0.25f, p.rows);
        return p;
    }
};
// A bind point of a bone as a draw's eye sees it (right, up, back).
V3 Seen(const float* bone, const float* bind, const float* rows, const double* eye) {
    float at[3];
    seathands::At(bone, bind, at);
    const float d[3] = {static_cast<float>(at[0] - eye[0]), static_cast<float>(at[1] - eye[1]), static_cast<float>(at[2] - eye[2])};
    return {rows[0] * d[0] + rows[1] * d[1] + rows[2] * d[2], rows[3] * d[0] + rows[4] * d[1] + rows[5] * d[2], rows[6] * d[0] + rows[7] * d[1] + rows[8] * d[2]};
}
int g_dice = 7;
int Dice(int n) {
    g_dice = static_cast<int>((g_dice * 1103515245u + 12345u) & 0x7fffffffu);
    return (g_dice >> 8) % n;
}

void Hung() {
    const int order[5] = {dimaarms::kForearmsRow, 1, dimaarms::kGlovesRow, dimaarms::kSleevesRow, 4};
    float worst = 0.0f, thrown = 0.0f, apart = 0.0f, quiet = 0.0f, stirred = 0.0f;
    int pictures = 0, off = 0;
    for (int mount = 0; mount < roofgun::kMountCount; ++mount)
        for (int raw = 0; raw < 2; ++raw) {  // (raw: now and then a view with the game's own rows left in it as well)
            Gunner man(mount);
            gunhang::Hang h;
            gunhang::Picture last[4];
            int have = 0;
            for (int k = 0; k < 72 * 20; ++k) {
                man.tank.Run(k / 72.0, 1.0f / 72.0f, 0.5f * std::sin(k * 0.01f), 6.0f);
                man.tank.gunYaw = mountgun::Wrap(man.tank.gunYaw + 0.6f * std::sin(k * 0.013f) / 72.0f);
                man.tank.gunPitch = 0.15f * std::sin(k * 0.02f);
                man.tank.tip = 0.05f * std::sin(k * 0.05f);
                man.stir = V3{0.003f * std::sin(k * 0.3f), 0.002f * std::sin(k * 0.41f), 0.0f};
                for (int i = 3; i > 0; --i)
                    last[i] = last[i - 1];
                last[0] = man.Build(0.3f * std::sin(k * 0.017f));
                have = have < 4 ? have + 1 : 4;
                man.space[0] = std::floor(man.tank.at.x), man.space[1] = std::floor(man.tank.at.y), man.space[2] = std::floor(man.tank.at.z);
                // One picture in five its view's eye a whole metre off, a step or two of the drive off, or both; the first pictures of a seat good.
                double wrong[3] = {};
                const bool bad = k > 20 && Dice(5) == 0;
                if (bad) {
                    const V3 drive = man.tank.Frame().z * (6.0f / 30.0f * static_cast<float>(1 + Dice(2)) * (Dice(2) ? 1.0f : -1.0f));
                    const int kind = Dice(3);
                    if (kind != 1)
                        wrong[Dice(2) * 2] += Dice(2) ? 1.0 : -1.0;
                    if (kind != 0)
                        wrong[0] += drive.x, wrong[1] += drive.y, wrong[2] += drive.z;
                    ++off;
                }
                ++pictures;
                for (int e = 0; e < 2; ++e) {
                    const float along = e == 0 ? -0.032f : 0.032f;
                    const gunhang::Picture& p = last[0];
                    float rows[9];
                    std::memcpy(rows, p.rows, sizeof(rows));
                    const bool own = !(raw && bad && Dice(3) == 0);
                    if (!own)
                        RowsLooking(man.tank.gunYaw + 0.5f, 0.1f, rows);
                    double eye[3], truth[3];
                    for (int i = 0; i < 3; ++i) {
                        truth[i] = p.head[i] + p.rows[i] * along;
                        eye[i] = truth[i] - man.space[i] + wrong[i];
                    }
                    float elbow[2] = {};
                    for (int r = 0; r < 5; ++r) {
                        const dimaarms::Row& row = dimaarms::kMarineRows[order[r]];
                        float palette[dimaarms::kPaletteBones][12];
                        man.Palette(row, palette);
                        float turned = 0.0f;
                        const int at = gunhang::PictureOf(last, have, rows, turned);
                        const gunhang::Moved m = gunhang::Find(h, last[at], turned, man.g, along, true, eye, rows, row.bones, row.count, order[r] == dimaarms::kGlovesRow, palette[0]);
                        const V3 before = Seen(palette[0], seathands::kPalm[seathands::PartOf(row.bones[0]).side == 1], rows, eye);
                        gunhang::Apply(m, eye, row.count, palette[0]);
                        if (k < 20)
                            continue;
                        for (int s = 0; s < 2; ++s) {
                            const int b = order[r] == dimaarms::kGlovesRow ? (s == 0 ? 1 : 32) : gunhang::EntryOf(row.bones, row.count, s);
                            if (b < 0)
                                continue;
                            // Where the palm should be seen: on the gun, by the picture's own eye and rows.
                            float side[12];
                            man.Side(s, side);
                            double good[3] = {truth[0] - man.space[0], truth[1] - man.space[1], truth[2] - man.space[2]};
                            const V3 want = Seen(side, seathands::kPalm[s], p.rows, good), is = Seen(palette[b], seathands::kPalm[s], rows, eye);
                            const float d = mountgun::Length(want - is);
                            worst = std::fmax(worst, d);
                            thrown = std::fmax(thrown, bad ? mountgun::Length(before - want) : 0.0f);
                            if (!bad)
                                quiet = std::fmax(quiet, d);
                            if (order[r] == dimaarms::kGlovesRow || r == 0)
                                elbow[r == 0 ? 0 : 1] = d;
                        }
                    }
                    apart = std::fmax(apart, std::fabs(elbow[0] - elbow[1]));
                }
            }
            stirred = std::fmax(stirred, mountgun::Length(h.usual));
        }
    Report("g1", "a ride whose views stand a whole metre or a step off in one picture of five, now and then with the game's own rows: every one of the arms' draws on the gun in both eyes, in every picture",
           worst < 0.015f && thrown > 1.0f && apart < 0.01f && off > pictures / 7, "%d pictures, %d off by up to %.0f cm: %.1f mm off the gun at the most after it, forearm and glove %.1f mm apart", pictures, off,
           thrown * 100.0f, worst * 1000.0f, apart * 1000.0f);
    Report("g2", "in the good pictures the game's own small moves stay as they are", quiet < 0.0005f, "%.2f mm", quiet * 1000.0f);
    // The seat's first pictures with the arms still in the bind pose; the eyes told the wrong way round once: neither moves anything.
    {
        Gunner man(1);
        gunhang::Hang h;
        const dimaarms::Row& row = dimaarms::kMarineRows[dimaarms::kGlovesRow];
        const gunhang::Picture p = man.Build(0.2f);
        double eye[2][3];
        for (int e = 0; e < 2; ++e)
            for (int i = 0; i < 3; ++i)
                eye[e][i] = p.head[i] + p.rows[i] * (e == 0 ? -0.032f : 0.032f);
        const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        float bind[dimaarms::kPaletteBones][12], palette[dimaarms::kPaletteBones][12];
        for (auto& b : bind)
            std::memcpy(b, one, sizeof(one));
        int moved = 0;
        for (int k = 0; k < 40; ++k)
            moved += gunhang::Find(h, p, 0.0f, man.g, 0.032f, true, eye[1], p.rows, row.bones, row.count, true, bind[0]).any;
        const bool none = !h.have && moved == 0;
        man.Palette(row, palette);
        for (int k = 0; k < 20; ++k)
            gunhang::Find(h, p, 0.0f, man.g, k % 2 ? 0.032f : -0.032f, true, eye[k % 2], p.rows, row.bones, row.count, true, palette[0]);
        const bool swapped = gunhang::Find(h, p, 0.0f, man.g, -0.032f, true, eye[1], p.rows, row.bones, row.count, true, palette[0]).any;
        Report("g3", "the arms' first pose of a seat is learned nothing from; the eyes told the wrong way round for once move nothing", none && h.have && !swapped, "%d moved, %d", moved, swapped);
    }
    // His upper arms: the muzzle brought down by his own hands from the tank's roof, his head where it is: nothing of them within reach of his eyes, no jump, and whole while level.
    {
        const dimaarms::Row& row = dimaarms::kMarineRows[dimaarms::kSleevesRow];
        const float one[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0};
        float nearest = 1e9f, step = 0.0f, last = 1.0f, cloth = 0.0f, level = 0.0f, low = 0.0f;
        bool whole = false, gone = false;
        for (int k = 0; k <= 400; ++k) {
            // (the game's shoulder line comes from 45 cm below the eye to 5 cm above it)
            const double eye[3] = {0.10, 1.4745 + 0.45 - 0.5 * k / 400.0, 0.02};
            float palette[dimaarms::kPaletteBones][12];
            for (auto& b : palette)
                std::memcpy(b, one, sizeof(one));
            const float fold[3] = {static_cast<float>(eye[0]), static_cast<float>(eye[1]) - 0.28f, static_cast<float>(eye[2]) - 0.12f};
            gunhang::Retract(eye, fold, row.bones, row.count, palette[0]);
            // (the cloth across the chest: from the one collar's shoulder to the other's and to where the body folds; how much of the view it takes, seen from the eye)
            {
                float c[3][3];
                seathands::At(palette[dimaarms::IndexIn(row.bones, row.count, 44)], gunhang::kShoulder[0], c[0]);
                seathands::At(palette[dimaarms::IndexIn(row.bones, row.count, 117)], gunhang::kShoulder[1], c[1]);
                std::memcpy(c[2], fold, sizeof(fold));
                V3 v[3];
                for (int i = 0; i < 3; ++i)
                    v[i] = V3{c[i][0] - static_cast<float>(eye[0]), c[i][1] - static_cast<float>(eye[1]), c[i][2] - static_cast<float>(eye[2])}, v[i] = v[i] * (1.0f / mountgun::Length(v[i]));
                const float angle = 2.0f * std::atan2(std::fabs(mountgun::Dot(v[0], roofgun::Cross(v[1], v[2]))), 1.0f + mountgun::Dot(v[0], v[1]) + mountgun::Dot(v[1], v[2]) + mountgun::Dot(v[2], v[0]));
                cloth = std::fmax(cloth, angle), level = k == 0 ? angle : level, low = k >= 160 ? std::fmax(low, angle) : low;
            }
            const float* upper = palette[dimaarms::IndexIn(row.bones, row.count, 45)];
            const float share = upper[0];
            const float e[3] = {static_cast<float>(eye[0]), static_cast<float>(eye[1]), static_cast<float>(eye[2])};
            float a[3], b[3];
            seathands::At(upper, gunhang::kElbow[0], a), seathands::At(upper, gunhang::kShoulder[0], b);
            if (share > 0.0f)
                nearest = std::fmin(nearest, gunhang::FromLine(a, b, e));
            whole = whole || (k == 0 && share == 1.0f);
            gone = k == 400 && share == 0.0f && a[0] == b[0] && std::memcmp(palette[dimaarms::IndexIn(row.bones, row.count, 47)], one, sizeof(one)) == 0;
            step = std::fmax(step, std::fabs(share - last));
            last = share;
        }
        Report("g4", "his upper arms: whole with the gun level, drawn into the elbows as his eyes come near them, nothing of them nearer than 15 cm, the forearms as they are", whole && gone && nearest > 0.15f && step < 0.05f,
               "%.0f cm at the nearest, %.2f of it a step", nearest * 100.0f, step);
        Report("g5", "... and the cloth across his chest goes with the body, never from sleeve to sleeve before his eyes: as ever with the gun level, gone with his shoulders within 25 cm of them", low < 1e-4f && cloth < 1.3f * level,
               "%.2f sr with the gun level, %.2f the most on the way, %.4f from there on", level, cloth, low);
    }
}

// ------------------------------------------------------------------ p: an eye's arms drawn twice ------------------------------------------------------------------

// The game's order at a mounted gun, each eye: the arms' depth, some main views, the arms' colour, more main views. The frame's very first view is the first eye's depth: nothing has
// named its build yet. The builder works on beside it, a build a picture: it comes between any two of its views, earlier and later from picture to picture, and the picture is of the
// newest there is as it begins or of the one before.
struct Twice {
    int eyes = 0, apart = 0;    // the eyes drawn; those whose two views aren't alike bit for bit
    int told = 0, wrong = 0;    // the first eye's depth views; those told with another build than the picture's
    int left = 0;               // views left as the game made them
    double most = 0.0;          // the most a point half a metre before the eye stands apart in the two (m)
};
Twice DrawnTwice(bool pair, bool steady, double speed, double gunTurn, double fps, unsigned seed) {
    Twice out;
    seatbody::Passes passes;
    seatbody::Build ring[4];
    uint32_t serial = 0;
    unsigned dice = seed;
    const auto chance = [&dice](double p) {
        dice = dice * 1103515245u + 12345u;
        return ((dice >> 12) & 0xffff) / 65536.0 < p;
    };
    Way way;
    way.speed = speed, way.turn = 0.1;
    const auto build = [&] {
        for (int k = 3; k > 0; --k)
            ring[k] = ring[k - 1];
        seatbody::Build& b = ring[0];
        const double t = 1.0 + ++serial / fps;
        const P3 cam = way.Camera(t);
        const float yaw = static_cast<float>(way.heading + gunTurn * kDeg * std::sin(0.9 * t));
        b = seatbody::Build{};
        b.have = true, b.haveGameRows = true;
        // (the head trembles and looks a little aside of the gun)
        RowsLooking(yaw + static_cast<float>(0.12 + 0.002 * std::sin(31.0 * t)), -0.2f + static_cast<float>(0.002 * std::sin(23.0 * t)), b.rows);
        RowsLooking(yaw, -0.15f, b.gameRows);
        for (int i = 0; i < 3; ++i) {
            b.game[i] = static_cast<float>(cam.v[i]);
            for (int e = 0; e < 2; ++e)
                b.eye[e][i] = b.game[i] + (i == 1 ? 0.05 : -0.08) + 0.001 * std::sin(17.0 * t + i) + b.rows[i] * (e ? 0.032 : -0.032);
        }
        b.serial = serial, b.at = t;
    };
    for (int k = 0; k < 4; ++k)
        build();
    uint32_t drawnSerial = serial;
    // (in pictures: build n is there at n, some of them early or late; picture m begins at m and a little that wanders)
    double come = 5.0;
    for (uint32_t frame = 5; frame < 5 + 72 * 20; ++frame) {
        const double begins = frame + 0.5 + 0.55 * std::sin(0.037 * frame) + (chance(0.2) ? 0.2 : 0.0);
        const auto arrive = [&](double now) {
            while (come <= now && serial - drawnSerial < 3) {
                build();
                come = serial + 1 + (chance(0.3) ? 0.25 : 0.0);
            }
        };
        arrive(begins);
        // (the next in order; where two have come since, now and then the newest at once)
        drawnSerial = serial - drawnSerial > 1 && chance(0.5) ? serial : std::min(serial, drawnSerial + 1);
        const seatbody::Build drawn = ring[serial - drawnSerial];
        const double step = std::floor(drawn.at * 30.0), part = drawn.at * 30.0 - step;
        const P3 was = way.Camera((step - 1.0) / 30.0), is = way.Camera(step / 30.0);
        double origin[3], arms[3];
        for (int i = 0; i < 3; ++i) {
            origin[i] = std::floor(was.v[i]) * (1.0 - part) + std::floor(is.v[i]) * part;
            arms[i] = static_cast<float>(drawn.game[i] - origin[i]);
        }
        for (int pass = 0; pass < 2; ++pass) {
            float depth[viewturn::kPerViewBytes / 4], colour[viewturn::kPerViewBytes / 4], f[viewturn::kPerViewBytes / 4];
            for (int k = 0; k < 7; ++k) {
                arrive(begins + 0.9 * (7 * pass + k) / 14.0);
                passes.pair = pair, passes.drive.on = steady;
                seatbody::BeginFrame(passes, frame);
                if (k == 0 || k == 3) {
                    float* v = k == 0 ? depth : colour;
                    MakePerView(v, drawn.gameRows, arms);
                    const seatbody::Placed q = seatbody::PlacePerView(v, ring, 4, pass, passes, true);
                    if (frame >= 40) {
                        out.left += q.verdict != seatbody::Verdict::kMoved && q.verdict != seatbody::Verdict::kAtItsEye;
                        if (k == 0 && pass == 0) {
                            ++out.told;
                            // (another build with the gun and the head as they are in the picture's is none the worse)
                            const bool good = q.build >= 0 && (ring[q.build].serial == drawnSerial || (seatbody::RowsOff(ring[q.build].rows, drawn.rows) < 1e-5f && seatbody::RowsOff(ring[q.build].gameRows, drawn.gameRows) < 1e-5f));
                            out.wrong += !good;
                        }
                    }
                } else {
                    MakePerView(f, drawn.rows, drawn.eye[pass]);
                    seatbody::PlacePerView(f, ring, 4, pass, passes, true);
                }
            }
            if (frame < 40)
                continue;
            ++out.eyes;
            out.apart += std::memcmp(depth, colour, sizeof(depth)) != 0;
            viewturn::BodyView a, b;
            viewturn::ReadPerView(depth, a), viewturn::ReadPerView(colour, b);
            double off = 0.0;
            for (int r = 0; r < 3; ++r) {
                double d = 0.0;
                for (int i = 0; i < 3; ++i) {
                    const double p = a.eye[i] - 0.5 * a.rows[6 + i];
                    d += a.rows[3 * r + i] * (p - a.eye[i]) - b.rows[3 * r + i] * (p - b.eye[i]);
                }
                off += d * d;
            }
            out.most = std::fmax(out.most, std::sqrt(off));
        }
    }
    return out;
}

void Pairs() {
    Twice now, was;
    int runs = 0, still[2] = {}, stillOf = 0;
    for (double speed : {0.0, 3.0, 7.5, 16.0})
        for (double turn : {0.0, 4.0, 60.0})
            for (double fps : {36.0, 72.0, 90.0})
                for (int steady = 0; steady < 2; ++steady)
                    for (int pair = 0; pair < 2; ++pair) {
                        const Twice t = DrawnTwice(pair != 0, steady != 0, speed, turn, fps, 77u + 13u * static_cast<unsigned>(runs));
                        Twice& to = pair ? now : was;
                        to.eyes += t.eyes, to.apart += t.apart, to.most = std::fmax(to.most, t.most);
                        // (without "turretsteady" some are left driving; a gun as still as the ground names no build: its pictures go in order)
                        if (steady && turn > 0.0)
                            to.left += t.left, to.wrong += t.wrong, to.told += t.told;
                        else if (steady)
                            still[pair] += t.wrong, stillOf += pair ? t.told : 0;
                        ++runs;
                    }
    Report("p1", "an eye's arms drawn twice, builds coming between the two at any moment: the second view placed as the first, bit for bit, in every picture, as it wasn't before", now.apart == 0 && was.apart > was.eyes / 100,
           "%d of %d eyes apart (before %d of %d, by up to %.1f mm)", now.apart, now.eyes, was.apart, was.eyes, was.most * 1000.0);
    Report("p2", "the frame's first view, before any main view of it: told its own build by its rows and the pictures' order, where the age alone had the one before it in most of them",
           now.wrong <= now.told / 1000 && was.wrong > was.told / 2 && still[1] < stillOf / 10 && still[0] > stillOf / 2,
           "%d of %d wrong (before %d); the gun as still as the ground: %d of %d (before %d), those whose build was passed over", now.wrong, now.told, was.wrong, still[1], stillOf, still[0]);
    Report("p3", "with the vehicle's drive told none of them is left as another man's", now.left == 0 && was.left > 100, "%d left (before %d)", now.left, was.left);
    // Every draw of a view moved alike: three of the eye's draws before a newer build of the gun comes, three after it, told by the forearms' ends and by the palms.
    {
        float apart = 0.0f, old = 0.0f;
        int pictures = 0, moved = 0, learned = 0;
        for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
            Gunner man(mount);
            gunhang::Hang one, each;
            gunhang::Kept kept;
            for (int k = 0; k < 600; ++k) {
                man.tank.Run(k / 72.0, 1.0f / 72.0f, 0.4f * std::sin(k * 0.01f), 6.0f);
                man.tank.gunYaw = mountgun::Wrap(man.tank.gunYaw + 1.5f * kDeg * std::sin(k * 0.05f));
                man.space[0] = std::floor(man.tank.at.x), man.space[1] = std::floor(man.tank.at.y), man.space[2] = std::floor(man.tank.at.z);
                const gunhang::Picture p = man.Build(0.2f);
                gunhang::Picture next = p;  // (the gun a degree and a half on, the head as it was)
                next.gun.gunYaw += 1.5f * kDeg, next.gun.gunPitch += 0.3f * kDeg;
                const int order[6] = {dimaarms::kForearmsRow, dimaarms::kSleevesRow, 1, dimaarms::kGlovesRow, dimaarms::kForearmsRow, dimaarms::kSleevesRow};
                for (int e = 0; e < 2; ++e) {
                    const float along = e == 0 ? -0.032f : 0.032f;
                    double eye[3];
                    for (int i = 0; i < 3; ++i)
                        eye[i] = p.head[i] + p.rows[i] * along - man.space[i];
                    gunhang::Moved first, firstEach;
                    const gunhang::Hang before = one;
                    for (int r = 0; r < 6; ++r) {
                        const dimaarms::Row& row = dimaarms::kMarineRows[order[r]];
                        float palette[dimaarms::kPaletteBones][12];
                        man.Palette(row, palette);
                        const gunhang::Moved m = gunhang::Once(one, kept, static_cast<uint32_t>(k), r < 3 ? p : next, 0.0f, man.g, along, true, eye, p.rows, row.bones, row.count, order[r] == dimaarms::kGlovesRow, palette[0]);
                        const gunhang::Moved o = gunhang::Find(each, r < 3 ? p : next, 0.0f, man.g, along, true, eye, p.rows, row.bones, row.count, order[r] == dimaarms::kGlovesRow, palette[0]);
                        if (r == 0)
                            first = m, firstEach = o;
                        if (k < 40)
                            continue;
                        const auto far3 = [&](const gunhang::Moved& a, const gunhang::Moved& b) {
                            float x[dimaarms::kPaletteBones][12], y[dimaarms::kPaletteBones][12];
                            man.Palette(row, x), man.Palette(row, y);
                            gunhang::Apply(a, eye, row.count, x[0]), gunhang::Apply(b, eye, row.count, y[0]);
                            float d = 0.0f;
                            for (int i = 0; i < 12; ++i)
                                d = std::fmax(d, std::fabs(x[0][i] - y[0][i]));
                            return d;
                        };
                        apart = std::fmax(apart, far3(first, m)), old = std::fmax(old, far3(firstEach, o));
                        moved += m.any;
                    }
                    learned += std::memcmp(&before.from, &one.from, sizeof(one.from)) != 0 || std::memcmp(&before.usual, &one.usual, sizeof(one.usual)) != 0;
                    ++pictures;
                }
            }
        }
        Report("p4", "all six draws of an eye's arms moved alike, bit for bit, though the gun has turned on by the fourth; the palms' places still learned from the gloves", apart == 0.0f && old > 0.001f && learned > pictures / 4,
               "%d eyes, %.4f mm apart (before %.1f), %d draws moved, learned in %d", pictures, apart * 1000.0f, old * 1000.0f, moved, learned);
    }
    // Both eyes' views left as the game made them, one camera for the two, bit for bit alike: each eye's arms on the gun all the same.
    {
        float most = 0.0f;
        int pictures = 0;
        for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
            Gunner man(mount);
            gunhang::Hang one;
            gunhang::Kept kept;
            for (int k = 0; k < 200; ++k) {
                man.tank.Run(k / 72.0, 1.0f / 72.0f, 0.4f * std::sin(k * 0.01f), 6.0f);
                man.space[0] = std::floor(man.tank.at.x), man.space[1] = std::floor(man.tank.at.y), man.space[2] = std::floor(man.tank.at.z);
                const gunhang::Picture p = man.Build(0.2f);
                const bool left = k % 10 == 9;  // (this picture's two views left so)
                const dimaarms::Row& row = dimaarms::kMarineRows[dimaarms::kGlovesRow];
                float palette[dimaarms::kPaletteBones][12];
                man.Palette(row, palette);
                for (int e = 0; e < 2; ++e) {
                    const float along = e == 0 ? -0.032f : 0.032f;
                    double eye[3];
                    for (int i = 0; i < 3; ++i)
                        eye[i] = p.head[i] + p.rows[i] * (left ? 0.0f : along) - man.space[i];
                    const gunhang::Hang before = one;
                    const gunhang::Moved m = gunhang::Once(one, kept, static_cast<uint32_t>(k), p, 0.0f, man.g, along, true, eye, p.rows, row.bones, row.count, true, palette[0], left ? along : 0.0f);
                    if (!left)
                        continue;
                    gunhang::Hang alone = before;
                    const gunhang::Moved own = gunhang::Find(alone, p, 0.0f, man.g, along, true, eye, p.rows, row.bones, row.count, true, palette[0]);
                    float off = 0.0f;
                    for (int i = 0; i < 3; ++i)
                        off += (m.by[i] - own.by[i]) * (m.by[i] - own.by[i]);
                    most = std::fmax(most, std::sqrt(off)), ++pictures;
                }
            }
        }
        Report("p8", "both eyes' views left as the game made them, alike bit for bit: each eye's arms put on the gun for that eye, the right's never as the left's", most < 0.002f && pictures > 0, "%d eyes, %.1f mm off at the worst", pictures,
               most * 1000.0f);
    }
    // A whole space one metre on is his however soon after the last it comes.
    {
        seatdrive::Drive d;
        d.on = true;
        const double here[3] = {100.0, 50.0, -20.0}, on[3] = {101.0, 50.0, -20.0}, far1[3] = {103.0, 50.0, -20.0};
        seatdrive::Told(d, here, 5.0, true);
        const bool soon = seatdrive::Follows(d, on, 5.004, true) && seatdrive::Follows(d, on, 4.996, true) && seatdrive::Follows(d, on, 5.0, true);
        Report("p5", "a whole space one metre on is his 4 ms after the last, or before it; one three metres on isn't", soon && !seatdrive::Follows(d, far1, 5.004, true) && !seatdrive::Follows(d, on, 5.004, false), "%d", soon);
    }
    // The lines all of it hangs on.
    const auto source = [](const char* name) {
        std::string text;
        if (FILE* f = std::fopen(name, "rb")) {
            char part[65536];
            for (size_t n; (n = std::fread(part, 1, sizeof(part), f)) > 0;)
                text.append(part, n);
            std::fclose(f);
        }
        std::string plain;
        for (char c : text)
            if (c != '\r')
                plain += c;
        return plain;
    };
    const std::string skin = source("src\\skin.cpp"), roof = source("src\\roofrun.cpp"), cam = source("src\\camera.cpp");
    if (skin.empty() || roof.empty() || cam.empty()) {
        std::printf("p6   SKIP  the sources aren't here: run it from the project's folder\n");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    const size_t placed = skin.find("    const seatbody::Placed p = seatbody::PlacePerView(f, builds, count, pass, g_seatPasses, mode == 1, !cockpit::OwnHands(mountseat::Cockpit()));\n"), noted = skin.find("            roofrun::NoteView(g_frameSerial.load(std::memory_order_relaxed), game, middle, b.rows);\n");
    const bool views = has(skin, "    g_seatPasses.pair = turretwords::On(turretwords::kPair) && mountseat::ArmsMode() != 0;") && placed != std::string::npos && noted != std::string::npos && placed < noted;
    const bool hung = has(roof, "        const gunhang::Moved moved = HangOf(row, frame, eye, seen, palette);\n") && has(roof, "            return gunhang::Once(g_hang, g_kept, frame, p, 0.0f, geo, along, eyeKnown,") &&
                      has(roof, "            of = told.have && told.frame == frame ? 0.0f : along;\n") && has(roof, "d.bones, d.count, gloves, palette, of);\n    }\n    return gunhang::Find(");
    // (every draw of a frame by one pair of hands and one head: the frame's first view names its build by the gun's own rows, and what is told then is kept)
    const bool head = has(cam, "    e.jet = g_frameJetOn || turn.seat;\n") && has(roof, "        if (frame != g_eyeFrame || !turretwords::On(turretwords::kPair)) {\n") &&
                      has(roof, "            g_ofFrame.haveOff = camera::HandsOffDrawn(g_ofFrame.off);\n") && !has(roof, "    const bool haveOff = camera::HandsOffDrawn(off);\n");
    const std::string xr = source("src\\xr_runtime.cpp"), in = source("src\\input.cpp");
    const size_t recenter = xr.find("\nvoid Recenter("), moved = xr.find("    input::RoomMoved();"), begins = in.find("void RoomMoved() {\n    for (SteadyState& s : g_steady) {\n");
    Report("p7", "hooked in: a recenter of the room is no slip of the tracking to the hands' steadying", recenter != std::string::npos && moved != std::string::npos && recenter < moved && begins != std::string::npos,
           "%d %d %d", recenter != std::string::npos, moved != std::string::npos, begins != std::string::npos);
    Report("p6", "hooked in: the views, the build each was told with, one move for all of a view's draws, one pair of hands and one head for all of a frame's", views && hung && head, "views %d, hung %d, head %d", views, hung, head);
}

// ------------------------------------------------------------------ k: never lost ------------------------------------------------------------------

constexpr turrethold::Way kWay{true, true, true};

roofsim::Play Seated(int mount, const turrethold::Way& way = kWay, float dt = 1.0f / 72.0f) {
    roofsim::Play p;
    p.words.way = way;
    p.dt = dt;
    p.tank.share = roofgun::kMounts[mount].keeps ? 0.0f : 1.0f;  // (the Abrams' ring keeps its heading: measured 2026-12-22)
    p.AtGun(mount);
    return p;
}
float Smooth01(float t) { return t <= 0.0f ? 0.0f : t >= 1.0f ? 1.0f : t * t * (3.0f - 2.0f * t); }

// The torso swung by turn (degrees) and back, so many seconds each way; how far the gun was behind the hands: the least of the degrees off the hands now and,
// where that is over 6, off where they were a tenth of a second before.
struct Swung {
    float worst = 0.0f, late = 0.0f, end = 0.0f;
    int lost = 0;
};
Swung SwingThere(roofsim::Play& p, float turn, float seconds, float tankTurn = 0.0f, bool nodding = false) {
    Swung out;
    const float gun0 = p.GunYaw(), torso0 = p.torso;
    const int n = static_cast<int>(seconds / p.dt), rest = static_cast<int>(0.5f / p.dt), before = static_cast<int>(0.1f / p.dt + 0.999f);
    std::vector<float> want;
    const float hands0 = p.hand[0].y, hands1 = p.hand[1].y;
    const int lost0 = p.lost;
    for (int k = 0; k < 2 * n + 2 * rest; ++k) {
        const float t = k < n ? Smooth01(static_cast<float>(k) / n) : k < n + rest ? 1.0f : 1.0f - Smooth01(static_cast<float>(k - n - rest) / n);
        p.Swing(torso0 + turn * kDeg * t);
        if (nodding)
            p.hand[0].y = hands0 + 0.12f * std::sin(6.0f * k * p.dt), p.hand[1].y = hands1 + 0.12f * std::sin(6.0f * k * p.dt);
        p.Frame(tankTurn * kDeg);
        want.push_back(gun0 + turn * t);
        const float off = roofsim::Apart(p.GunYaw(), want.back());
        // (behind by no more than a tenth of a second: at or past where the hands were then)
        float lowest = 1e9f, highest = -1e9f;
        for (int b = 0; b <= before && b <= k; ++b)
            lowest = std::fmin(lowest, mountgun::WrapDegrees(want[k - b] - p.GunYaw())), highest = std::fmax(highest, mountgun::WrapDegrees(want[k - b] - p.GunYaw()));
        const float ago = lowest <= 0.0f && highest >= 0.0f ? 0.0f : std::fmin(std::fabs(lowest), std::fabs(highest));
        out.worst = std::fmax(out.worst, off);
        out.late = std::fmax(out.late, std::fmin(off, ago > 1.0f ? off : 0.0f));
    }
    out.end = roofsim::Apart(p.GunYaw(), want.back());
    out.lost = p.lost - lost0;
    return out;
}

void NeverLost() {
    float worst = 0.0f, late = 0.0f, end = 0.0f;
    int lost = 0, swings = 0;
    char where[160] = "";
    for (int mount = 0; mount < roofgun::kMountCount; ++mount)
        for (int rate = 0; rate < 3; ++rate)
            for (int hands = 0; hands < 3; ++hands)
                for (int seconds = 1; seconds <= 3; ++seconds)
                    for (int way = -1; way <= 1; way += 2)
                        for (float turning : {0.0f, 25.0f}) {
                            roofsim::Play p = Seated(mount, kWay, rate == 0 ? 1.0f / 72.0f : rate == 1 ? 1.0f / 36.0f : 1.0f / 90.0f);
                            for (int i = 0; i < 2; ++i)
                                p.hand[i] = p.GripInRoom(i);
                            p.Frame();
                            p.squeezed[0] = hands != 2, p.squeezed[1] = hands != 1;
                            p.Frames(static_cast<int>(0.7f / p.dt), turning * kDeg);
                            const Swung s = SwingThere(p, 100.0f * way, static_cast<float>(seconds), turning, true);
                            ++swings;
                            lost += s.lost;
                            end = std::fmax(end, s.end);
                            if (s.late > late)
                                std::snprintf(where, sizeof(where), " (tank %d, rate %d, hands %d, %d s, %+d, the tank turning %.0f)", mount, rate, hands, seconds, way, turning);
                            worst = std::fmax(worst, s.worst), late = std::fmax(late, s.late);
                        }
    Report("k1", "the gun swung 100 degrees round and back in one, two and three seconds, nodding, by both hands or one: no hand lost, never more than 6 degrees or a tenth of a second behind",
           lost == 0 && late <= 6.0f && end < 1.0f, "%d swings, %d lost, %.1f degrees behind at most and %.1f past the tenth of a second%s, %.2f at the end", swings, lost, worst, late, where, end);
    // As before 2026-12-23: the same loses the gun.
    {
        roofsim::Play p = Seated(1, turrethold::Way{});
        p.TakeBoth();
        p.Frames(50);
        int gone = 0;
        for (int k = 0; k < 3; ++k)
            gone += SwingThere(p, k % 2 ? -140.0f : 140.0f, 1.0f).lost;
        Report("k2", "... the way before it lets go of it there, and says it was the distance", gone > 0 && p.why == turrethold::Why::kTooFar, "%d let-gos, %s", gone, turrethold::WhyName(p.why));
    }
    // A mount that turns at 45 degrees a second: the hands stay on it, it comes after them without a jump and stops where they are.
    {
        roofsim::Play p = Seated(1);
        p.tank.fastest = 45.0f, p.tank.most = 45.0f / 72.0f / 0.1083f;
        p.TakeBoth();
        p.Frames(50);
        const float gun0 = p.GunYaw();
        float over = 0.0f, step = 0.0f, last = 0.0f;
        for (int k = 0; k < 72 * 5; ++k) {
            p.Swing(120.0f * kDeg * Smooth01(k / 72.0f));
            p.Frame();
            const float turned = mountgun::Wrap((p.GunYaw() - gun0) * kDeg) / kDeg;
            step = std::fmax(step, std::fabs(turned - last));
            over = std::fmax(over, turned - 120.0f);
            last = turned;
        }
        Report("k3", "a mount slower than his hands: they stay on it, it comes after them at its own speed and stops with them", p.lost == 0 && std::fabs(last - 120.0f) < 1.0f && over < 4.0f && step < 1.0f,
               "%.1f of 120 degrees, %.1f past them at most, %.2f a picture", last, over, step);
    }
    // Pushed past the pitch's stops, then back: with the hands the moment they come back inside.
    {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(50);
        const V3 at[2] = {p.hand[0], p.hand[1]};
        float worstBack = 0.0f, top = 0.0f;
        for (int k = 0; k < 72 * 4; ++k) {
            // (the hands down 35 cm and back up: the muzzle to its stop and off it)
            const float t = k < 72 ? k / 72.0f : k < 144 ? 1.0f : k < 216 ? 1.0f - (k - 144) / 72.0f : 0.0f;
            for (int i = 0; i < 2; ++i)
                p.hand[i] = at[i] + V3{0.0f, -0.35f * t, 0.0f};
            p.Frame();
            top = std::fmax(top, p.GunPitch());
            const float wanted = p.sit.seat.answerPitch / kDeg;
            if (k > 144)
                worstBack = std::fmax(worstBack, std::fabs(p.GunPitch() - mountgun::Clamp(wanted, -19.0f, 19.0f)));
        }
        Report("k4", "pushed past the pitch's stop and back: the gun leaves it with the hands", p.lost == 0 && top > 18.0f && worstBack < 6.0f && std::fabs(p.GunPitch()) < 1.0f, "%.1f up at the stop, %.1f behind at most on the way back, %.2f at the end",
               top, worstBack, p.GunPitch());
    }
    // A controller not seen for a second and a half: still on the gun. For three: off it, and why; seen again with the hand still closed: on it again.
    {
        roofsim::Play p = Seated(0);
        p.TakeBoth();
        p.Frames(50);
        const float yaw = p.GunYaw();
        p.tracked[1] = false;
        p.Frames(108);
        const bool kept = p.lost == 0 && p.sit.seat.holds.hold[1].on && roofsim::Apart(p.GunYaw(), yaw) < 0.3f;
        p.Frames(80);
        const bool off = p.lost == 1 && p.why == turrethold::Why::kLost;
        p.tracked[1] = true;
        p.Frames(3);
        const bool again = p.sit.seat.holds.hold[1].on;
        p.squeezed[1] = false;
        p.Frame();
        Report("k5", "a controller not seen for a second and a half loses nothing; for longer: let go, and taken again as it's seen; an opened grip lets go at once", kept && off && again && p.lost == 2 &&
                   p.why == turrethold::Why::kOpened && !p.sit.seat.holds.hold[1].on, "%d %d %d, %s", kept, off, again, turrethold::WhyName(p.why));
    }
    // A recenter with the gun turned 70 degrees by his turned body: nothing lost, the gun where it was, he faces the way he did, and goes on from there.
    {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(50);
        for (int k = 0; k <= 72; ++k)
            p.Swing(70.0f * kDeg * k / 72.0f), p.Frame();
        p.Frames(30);
        const float yaw = p.GunYaw(), body = p.sit.seat.bodyYaw / kDeg;
        p.Recenter();
        float moved = 0.0f;
        for (int k = 0; k < 72; ++k)
            p.Frame(), moved = std::fmax(moved, roofsim::Apart(p.GunYaw(), yaw));
        const float turned = roofsim::Apart(p.sit.seat.bodyYaw / kDeg, body + 70.0f);
        const Swung s = SwingThere(p, -60.0f, 1.0f);
        Report("k6", "a recenter with the gun in his hands, his body turned 70 degrees: none let go, the gun doesn't move, he faces the way he did", p.lost == 0 && moved < 0.5f && turned < 0.01f && s.late <= 6.0f,
               "%d let go, the gun moved %.2f degrees, his heading %.2f off, then %.1f behind", p.lost, moved, turned, s.late);
    }
    // A scene in the seat with the grips closed all through it: on the gun again by themselves after it.
    {
        roofsim::Play p = Seated(0);
        p.TakeBoth();
        p.Frames(50);
        p.scripted = p.scriptedCamera = true;
        p.Frames(40);
        const bool off = p.lost == 2 && p.why == turrethold::Why::kScene;
        p.tank.gunYaw += 0.15f;  // (it turned the gun a little)
        p.scripted = p.scriptedCamera = false;
        p.Frames(5);
        Report("k7", "a scene of the game's takes the gun; hands closed all through it have it again after it", off && p.sit.seat.holds.hold[0].on && p.sit.seat.holds.hold[1].on, "%d let go", p.lost);
    }
    // Other mice: another player's vehicle sensitivity, and an inverted one.
    {
        float most[3] = {};
        for (int k = 0; k < 3; ++k) {
            roofsim::Play p = Seated(1);
            const float gain = k == 0 ? 0.4f : k == 1 ? 2.5f : 1.0f;
            p.tank.perCount[0] *= gain, p.tank.perCount[1] *= gain;
            if (k == 2)
                p.tank.sign[1] = -p.tank.sign[1];
            p.TakeBoth();
            p.Frames(40);
            SwingThere(p, 40.0f, 1.5f, 0.0f, true);  // (the first swing learns it)
            most[k] = SwingThere(p, 100.0f, 1.5f, 0.0f, true).late + 100.0f * p.lost;
        }
        Report("k8", "another mouse sensitivity (0.4 and 2.5 of it) and an inverted one: learned in the first swing, the next as any", most[0] < 6.0f && most[1] < 6.0f && most[2] < 6.0f, "%.1f, %.1f and %.1f degrees",
               most[0], most[1], most[2]);
    }
}

// The seat's first seconds, the game taking no mouse yet; a gun left alone; a tank that tips.
void LeftAlone() {
    for (int off = 0; off < 2; ++off) {
        roofsim::Play p = Seated(1);
        p.tank.deaf = true;
        p.TakeBoth();
        const float yaw = p.GunYaw();
        for (int k = 0; k < 72 * 7; ++k)
            p.Swing(80.0f * kDeg * std::sin(k * 0.03f)), p.Frame();
        const bool stood = roofsim::Apart(p.GunYaw(), yaw) < 0.1f && p.lost == 0;
        if (off)  // (his hands go away in the dark, or stay where they came to rest)
            p.squeezed[0] = p.squeezed[1] = false, p.Frame();
        else
            p.Frames(110);
        const int before = p.counts[0] + p.counts[1];
        p.tank.deaf = false;
        float ran = 0.0f;
        for (int k = 0; k < 150; ++k)
            p.Frame(), ran = std::fmax(ran, roofsim::Apart(p.GunYaw(), yaw));
        const int sent = p.counts[0] + p.counts[1] - before, let = p.lost;
        if (off)
            p.TakeBoth(), p.Frames(50);
        const Swung s = SwingThere(p, 80.0f, 1.5f);
        if (off)
            Report("k9b", "... let go of meanwhile: nothing is sent, it runs nowhere, and follows as ever once taken again", stood && sent == 0 && ran < 0.1f && s.lost == 0 && s.late <= 6.0f,
                   "%d counts, it ran %.1f degrees, then %.1f behind", sent, ran, s.late);
        else
            Report("k9", "the seat's first seven seconds, the game taking no mouse: his hands stay on the gun wherever they go, and nothing is owed after it: the gun runs nowhere, then follows as ever",
                   stood && let == 0 && ran < 1.5f && s.lost == 0 && s.late <= 6.0f, "%d let go, it ran %.1f degrees, then %.1f behind", let, ran, s.late);
    }
    // Let go in the middle of a swing: it stays there, whatever the tank does.
    {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(50);
        for (int k = 0; k < 36; ++k)
            p.Swing(60.0f * kDeg * k / 36.0f), p.Frame();
        p.squeezed[0] = p.squeezed[1] = false;
        p.Frame();
        const int before = p.counts[0] + p.counts[1];
        p.Frames(12);
        const float yaw = p.GunYaw();
        for (int k = 0; k < 300; ++k)
            p.Frame(30.0f * kDeg);
        Report("k10", "let go of in the middle of a swing it stays where it is while the tank turns under it, nothing sent", p.counts[0] + p.counts[1] == before && roofsim::Apart(p.GunYaw(), yaw) < 0.1f, "%d counts, %.2f degrees",
               p.counts[0] + p.counts[1] - before, roofsim::Apart(p.GunYaw(), yaw));
    }
    // The tank over rough ground: its tipping moves the gun's pitch (kept level by the game, or carried), no count sent for it.
    {
        float gain[2] = {1.0f, 1.0f}, behind = 0.0f;
        int turned = 0, old = 0;
        float oldGain = 1.0f;
        for (int run = 0; run < 3; ++run) {  // (the third: as before)
            roofsim::Play p = Seated(1, run == 2 ? turrethold::Way{} : kWay);
            p.TakeBoth();
            p.Frames(30);
            const V3 at[2] = {p.hand[0], p.hand[1]};
            float tipWas = 0.0f, low = 1.0f;
            for (int k = 0; k < 72 * 20; ++k) {
                const float t = k / 72.0f, tip = (2.5f * std::sin(1.7f * t) + 1.0f * std::sin(5.3f * t)) * kDeg;
                p.tank.tip = tip;
                p.tank.gunPitch += (run == 1 ? 0.6f : -1.0f) * (tip - tipWas) * std::cos(mountgun::Wrap(p.tank.gunYaw - p.tank.yaw));
                tipWas = tip;
                for (int i = 0; i < 2; ++i)
                    p.hand[i] = at[i] + V3{0.0f, 0.04f * std::sin(2.3f * t), 0.0f};
                p.Frame(0.0f, 8.0f);
                const roofgun::Steer& s = p.sit.seat.steer;
                const float g = s.axis[1].gain;
                if (std::fabs(std::log(g)) > std::fabs(std::log(low)))
                    low = g;
                if (run < 2 && k > 72)
                    behind = std::fmax(behind, std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg));
            }
            (run < 2 ? turned : old) += p.sit.seat.steer.turned[1];
            (run < 2 ? gain[run] : oldGain) = low;
        }
        Report("k11", "twenty seconds over rough ground: nothing of the mouse's learned from the tank's tipping, its way never turned round", std::fabs(gain[0] - 1.0f) < 0.12f && std::fabs(gain[1] - 1.0f) < 0.12f && turned == 0 && behind < 5.0f,
               "a count learned as %.2f and %.2f of itself, turned round %d times, %.1f degrees behind at most; before: %.2f, %d", gain[0], gain[1], turned, behind, oldGain, old);
    }
}

// Fifty rides over broken ground, the pitch's tipping never told whole (what the ring takes of it differs), his hands nodding and still by turns: what a count up and
// down is taken for, and what is sent once the tank stands and his hands are still.
void BrokenGround() {
    float low = 1.0f, high = 1.0f, other = 1.0f, off = 0.0f;
    int turned = 0, most = 0, lost = 0, found = 0, upside = 0;
    for (int ride = 0; ride < 50; ++ride) {
        unsigned seed = 7919u * (ride + 1);
        const auto any = [&seed](float from, float to) {
            seed = seed * 1664525u + 1013904223u;
            return from + (to - from) * static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        roofsim::Play p = Seated(1);
        const float mouse = ride % 5 == 4 ? 1.6f : 1.0f;  // (every fifth: a player's faster vehicle mouse, the same both ways)
        p.tank.perCount[0] *= mouse, p.tank.perCount[1] = 0.1085f * mouse;
        const bool inverted = ride % 5 == 3;  // (and every fifth an inverted one)
        if (inverted)
            p.tank.sign[1] = -p.tank.sign[1];
        p.TakeBoth();
        p.Frames(40);
        SwingThere(p, 40.0f, 1.5f);  // (the heading's answer told)
        const V3 at[2] = {p.hand[0], p.hand[1]};
        float tip = 0.0f, tipTo = 0.0f, nod = 0.0f, nodTo = 0.0f, takes = 1.0f;
        for (int k = 0; k < 72 * 25; ++k) {
            if (k % 40 == 0)
                tipTo = any(-3.5f, 3.5f) * kDeg, takes = any(-1.0f, 0.6f);
            if (k % 55 == 0)
                nodTo = any(0.0f, 1.0f) < 0.4f ? nod : any(-0.06f, 0.06f);
            const float was = tip;
            tip += (tipTo - tip) * 0.12f, nod += (nodTo - nod) * 0.15f;
            p.tank.tip = tip;
            p.tank.gunPitch += takes * (tip - was);
            for (int i = 0; i < 2; ++i)
                p.hand[i] = at[i] + V3{0.0f, nod, 0.0f};
            p.Frame(0.0f, 8.0f);
            const float gain = p.sit.seat.steer.axis[1].gain;
            if (mouse == 1.0f)
                low = std::fmin(low, gain), high = std::fmax(high, gain);
        }
        if (mouse != 1.0f)
            other = std::fabs(std::log(p.sit.seat.steer.axis[1].gain / mouse)) > std::fabs(std::log(other)) ? p.sit.seat.steer.axis[1].gain / mouse : other;
        (inverted ? found : turned) += p.sit.seat.steer.turned[1], upside += inverted, lost += p.lost;
        p.Frames(72);
        const int before = p.counts[1];
        p.Frames(72);
        most = std::max(most, p.counts[1] - before);
        off = std::fmax(off, std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg));
    }
    Report("k12", "fifty rides over broken ground: a count up and down is worth what it is sideways, never learned from the ground, its way never turned round, and a still gun on a standing tank is sent nothing", low > 0.85f && high < 1.18f && turned == 0 &&
               most <= 2 && lost == 0 && std::fabs(other - 1.0f) < 0.18f,
           "%.2f to %.2f of itself, with a faster mouse %.2f; turned round %d times, %d counts in the still second at most", low, high, other, turned, most);
    Report("k13", "... an inverted mouse found out there all the same, once a ride, and every gun where his hands have it at the end", found == upside && off < 0.6f, "%d of %d, %.2f degrees off at most", found, upside, off);
}

// Out and back, again and again, as a gunner sweeps a street: between two stops at the same end nearly nothing is left of two hundred degrees asked, and what the game missed on the way (a beat
// that took no mouse, the main turret's start under the ring) is as much again. What a count is worth, once known, is never learned from that; a mouse that's really another is, in two turns.
void OutAndBack() {
    float low = 9.0f, high = 0.0f, behind = 0.0f, other = 1.0f;
    int lost = 0, turned = 0, missed = 0, longest = 0;
    for (int ride = 0; ride < 60; ++ride) {
        unsigned seed = 7019u * (ride + 1);
        const auto any = [&seed](float from, float to) {
            seed = seed * 1664525u + 1013904223u;
            return from + (to - from) * static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        roofsim::Play p = Seated(ride % 2);
        p.TakeBoth();
        p.Frames(40);
        SwingThere(p, 40.0f, 1.2f);
        const float torso = p.torso;
        const bool changed = ride % 6 == 5;  // (the player's own vehicle mouse set to another speed on the way)
        float at = 0.0f;
        int wrong = 0;
        for (int swing = 0; swing < 14; ++swing) {
            if (changed && swing == 6)
                p.tank.perCount[0] *= 1.4f, p.tank.perCount[1] *= 1.4f;
            const float to = swing % 2 ? any(0.0f, 1.5f) : any(97.0f, 101.0f), seconds = any(1.4f, 2.4f);
            // (he hardly stops at the ends; where the mouse is another, he aims for half a second at each)
            const int n = static_cast<int>(seconds * 72.0f), still = static_cast<int>((changed ? any(0.45f, 0.7f) : any(0.0f, 0.45f)) * 72.0f), deafAt = static_cast<int>(any(0.2f, 0.8f) * n);
            const bool deaf = any(0.0f, 1.0f) < 0.4f, carried = any(0.0f, 1.0f) < 0.4f;
            const int deafFor = 2 + static_cast<int>(any(0.0f, 3.9f));
            const float by = any(-3.0f, 3.0f);
            missed += deaf || carried;
            for (int k = 0; k < n + still; ++k) {
                p.tank.deaf = deaf && k >= deafAt && k < deafAt + deafFor;
                if (carried && k >= n / 2 && k < n / 2 + 30)
                    p.tank.gunYaw += by / 30.0f * kDeg;
                p.Swing(torso + (at + (to - at) * Smooth01(static_cast<float>(k) / n)) * kDeg);
                p.Frame();
                const float gain = p.sit.seat.steer.axis[0].gain * 0.1083f / p.tank.perCount[0];
                if (!changed) {
                    low = std::fmin(low, gain), high = std::fmax(high, gain);
                    behind = std::fmax(behind, roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg));
                } else if (swing >= 6 && std::fabs(gain - 1.0f) > 0.08f) {
                    ++wrong;
                }
            }
            at = to;
        }
        if (changed) {
            const float gain = p.sit.seat.steer.axis[0].gain * 0.1083f / p.tank.perCount[0];
            other = std::fabs(gain - 1.0f) > std::fabs(other - 1.0f) ? gain : other, longest = std::max(longest, wrong);
        }
        lost += p.lost, turned += p.sit.seat.steer.turned[0] + p.sit.seat.steer.turned[1];
    }
    Report("k17", "sixty rides of sweeping out and back with beats missed and the ring carried a little: a count stays worth what it was", low > 0.93f && high < 1.07f && lost == 0 && turned == 0 && missed > 200,
           "%.3f to %.3f of itself (%d sweeps with something in them), %.1f degrees behind at most, %d hands lost, turned round %d times", low, high, missed, behind, lost, turned);
    Report("k18", "... and a mouse set to another speed on the way is learned all the same", std::fabs(other - 1.0f) < 0.08f && longest < 72 * 9, "%.3f of what it is at the end, wrong for %.1f s at most", other, longest / 72.0f);
}

// What isn't the mouse's doing: a picture or two whose gun is another's (a hitch, another camera's rows), a blow that leaves the gun elsewhere, its own kicks while it fires. The way of an
// axis is never turned round by any of it, and the gun is where the hands have it straight after. (2026-12-23 in the game: both ways turned round in one picture, the gun away for two seconds.)
void NotTheMouse() {
    int turned = 0, lost = 0, cases = 0, fresh = 0;
    float off = 0.0f, ran = 0.0f;
    for (int c = 0; c < 240; ++c) {
        unsigned seed = 6007u * (c + 1);
        const auto any = [&seed](float from, float to) {
            seed = seed * 1664525u + 1013904223u;
            return from + (to - from) * static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        roofsim::Play p = Seated(c % 2);
        const bool young = c % 3 == 0;  // (as the seat begins: nothing of the mouse's known yet)
        p.TakeBoth();
        p.Frames(young ? 4 : 40);
        if (!young)
            SwingThere(p, 40.0f, 1.2f);
        fresh += young;
        const bool swings = c % 4 == 1;
        const float torso = p.torso;
        for (int k = 0; k < 220; ++k) {
            const bool now = k >= 20 && k < 20 + 1 + c % 5;
            p.oddYaw = now ? (c % 7 < 4 ? 1.0f : -1.0f) * any(1.3f, 9.0f) : 0.0f;
            p.oddPitch = now ? (c % 5 < 2 ? 1.0f : -1.0f) * any(1.3f, 6.0f) : 0.0f;
            if (swings)
                p.Swing(torso + 30.0f * kDeg * std::sin(k * 0.05f));
            p.Frame();
            if (k > 20 && !swings)
                ran = std::fmax(ran, std::fmax(roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg), std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg)));
        }
        p.Frames(60);
        off = std::fmax(off, std::fmax(roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg), std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg)));
        turned += p.sit.seat.steer.turned[0] + p.sit.seat.steer.turned[1], lost += p.lost, ++cases;
    }
    Report("k14", "one to five pictures whose gun is another's, at rest, in a swing, as the seat begins: no way turned round, no hand lost, the gun stays with his hands", turned == 0 && lost == 0 && off < 0.5f && ran < 3.0f,
           "%d cases (%d as it begins): turned round %d times, %d hands lost, %.1f degrees away at most, %.2f at the end", cases, fresh, turned, lost, ran, off);
    // A blow: the gun stands 12 degrees aside from one picture to the next and stays there. It comes back to his hands, by the way it always had.
    turned = 0, off = 0.0f;
    float slow = 0.0f;
    for (int c = 0; c < 40; ++c) {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(30);
        SwingThere(p, 40.0f, 1.2f);
        p.Frames(10 + c);
        p.tank.gunYaw += (c % 2 ? 12.0f : -12.0f) * kDeg, p.tank.gunPitch += (c % 4 < 2 ? 4.0f : -4.0f) * kDeg;
        int k = 0;
        for (; k < 200; ++k) {
            p.Frame();
            if (roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg) < 0.6f && std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg) < 0.6f)
                break;
        }
        slow = std::fmax(slow, k * p.dt);
        p.Frames(60);
        off = std::fmax(off, std::fmax(roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg), std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg)));
        turned += p.sit.seat.steer.turned[0] + p.sit.seat.steer.turned[1];
    }
    Report("k15", "a blow that throws the gun 12 degrees aside: it comes back to his hands by itself, its way never turned round", turned == 0 && off < 0.5f && slow < 0.8f, "turned round %d times, back after %.2f s at most, %.2f degrees off", turned, slow, off);
    // Its own kicks: ten shots a second for three seconds, each a jolt up and to a side which the gun half falls back from; his hands still, or swinging it.
    turned = 0, off = 0.0f, lost = 0;
    float low = 1.0f, high = 1.0f, away = 0.0f;
    for (int c = 0; c < 60; ++c) {
        unsigned seed = 4409u * (c + 1);
        const auto any = [&seed](float from, float to) {
            seed = seed * 1664525u + 1013904223u;
            return from + (to - from) * static_cast<float>((seed >> 8) & 0xFFFF) / 65535.0f;
        };
        roofsim::Play p = Seated(c % 2);
        p.TakeBoth();
        p.Frames(30);
        SwingThere(p, 40.0f, 1.2f);
        p.trigger[0] = p.trigger[1] = 1.0f;
        const float torso = p.torso;
        float back[2] = {};
        for (int k = 0; k < 72 * 3; ++k) {
            if (k % 7 == 0) {
                const float side = any(-0.35f, 0.35f), up = any(0.1f, 0.5f);
                p.tank.gunYaw += side * kDeg, p.tank.gunPitch += up * kDeg;
                back[0] -= 0.5f * side, back[1] -= 0.5f * up;
            }
            for (int i = 0; i < 2; ++i) {
                const float by = back[i] * 0.2f;
                (i ? p.tank.gunPitch : p.tank.gunYaw) += by * kDeg, back[i] -= by;
            }
            if (c % 3 == 0)
                p.Swing(torso + 40.0f * kDeg * std::sin(k * 0.04f));
            p.Frame();
            if (c % 3)
                away = std::fmax(away, std::fmax(roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg), std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg)));
            for (int i = 0; i < 2; ++i)
                low = std::fmin(low, p.sit.seat.steer.axis[i].gain), high = std::fmax(high, p.sit.seat.steer.axis[i].gain);
        }
        p.trigger[0] = p.trigger[1] = 0.0f;
        p.Frames(80);
        off = std::fmax(off, std::fmax(roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg), std::fabs(p.GunPitch() - p.sit.seat.answerPitch / kDeg)));
        turned += p.sit.seat.steer.turned[0] + p.sit.seat.steer.turned[1], lost += p.lost;
    }
    Report("k16", "three seconds of fire, every shot a jolt: nothing of the mouse's learned from it, its way never turned round, the gun held where the hands have it", turned == 0 && lost == 0 && off < 0.5f && low > 0.88f && high < 1.14f && away < 3.0f,
           "turned round %d times, a count %.2f to %.2f of itself, %.1f degrees away at most, %.2f at the end", turned, low, high, away, off);
}

// ------------------------------------------------------------------ t: both triggers ------------------------------------------------------------------

void Triggers() {
    // One hand on the gun: its trigger fires, and so does the other's, wherever that hand is; none with no hand on it.
    bool either = true;
    for (int side = 0; side < 2; ++side) {
        roofsim::Play p = Seated(0);
        p.trigger[side] = 1.0f;
        p.Frames(3);
        either = either && !p.fired && !p.sit.seat.holds.hold[side].on;  // (50 cm off)
        p.trigger[side] = 0.0f;
        p.Frame();
        p.hand[side] = p.GripInRoom(side);
        p.Frame();
        p.squeezed[side] = true;
        p.Frames(2);
        for (int t = 0; t < 2; ++t) {
            p.trigger[t] = 1.0f;
            p.Frame();
            either = either && p.fired && !p.sit.seat.holds.hold[side ^ 1].on;
            p.trigger[t] = 0.0f;
            p.Frame();
            either = either && !p.fired;
        }
    }
    Report("t1", "with one hand on the gun either hand's trigger fires; with none on it neither", either, "%s", either ? "both" : "NOT both");
    // A trigger pulled 13 cm from the handle takes it and fires in the same frame; tapped, the hand stays on it; left alone it comes off; 18 cm off, nothing.
    {
        roofsim::Play p = Seated(0);
        p.hand[1] = p.GripInRoom(1, {-0.13f, 0.0f, 0.0f});
        p.Frames(2);
        p.trigger[1] = 1.0f;
        p.Frame();
        const bool at = p.fired && p.sit.seat.holds.hold[1].on;
        int shots = 0;
        for (int k = 0; k < 5; ++k) {
            p.trigger[1] = 0.0f;
            p.Frames(20);
            p.trigger[1] = 1.0f;
            p.Frame();
            shots += p.fired;
        }
        const bool stays = p.lost == 0;
        p.trigger[1] = 0.0f;
        p.Frames(60);
        const bool off = p.lost == 1 && p.why == turrethold::Why::kOpened;
        p.hand[1] = p.GripInRoom(1, {-0.18f, 0.0f, 0.0f});
        p.Frame();
        p.trigger[1] = 1.0f;
        p.Frame();
        const bool none = !p.fired && !p.sit.seat.holds.hold[1].on;
        Report("t2", "a trigger pulled 13 cm from its handle takes it and fires at once, taps keep it, left alone it comes off; at 18 cm nothing", at && stays && shots == 5 && off && none, "%d %d %d %d %d", at, stays,
               shots, off, none);
    }
    // A trigger already pulled as a grip closes on the handle waits to be let go of; the grip opened under a pulled trigger holds on till it's let go.
    {
        roofsim::Play p = Seated(0);
        p.trigger[0] = 1.0f;
        p.Frame();
        p.hand[0] = p.GripInRoom(0);
        p.Frame();
        p.squeezed[0] = true;
        p.Frames(3);
        const bool waits = !p.fired && p.sit.seat.holds.hold[0].on;
        p.trigger[0] = 0.0f;
        p.Frame();
        p.trigger[0] = 1.0f;
        p.Frame();
        const bool fires = p.fired;
        p.squeezed[0] = false;
        p.Frames(10);
        const bool on = p.fired && p.sit.seat.holds.hold[0].on;
        p.trigger[0] = 0.0f;
        p.Frame();
        Report("t3", "a trigger pulled before the grip closed waits to be let go of; the grip opened while it fires doesn't end the burst", waits && fires && on && !p.sit.seat.holds.hold[0].on, "%d %d %d", waits, fires, on);
    }
}

// ------------------------------------------------------------------ w: the words ------------------------------------------------------------------

// ------------------------------------------------------------------ c: behind the gun ------------------------------------------------------------------

// How far across the ground the head is from the gunner's own place at the gun as it stands (m).
float FromBehind(const roofsim::Play& p) {
    mountgun::Geometry g;
    roofgun::GeometryOf(p.tank.mount, p.words, g);
    const V3 up = p.tank.Frame().y;
    const V3 d = roofgun::Level(up, p.headEye - roofgun::EyeAt(p.tank.Ring(), up, p.tank.gunYaw, g.eye));
    return std::sqrt(d.x * d.x + d.z * d.z);
}
void Centred() {
    // Turned 90 degrees by both hands: behind it still; the way before it he sat beside it.
    float at[2] = {}, most[2] = {}, step = 0.0f;
    for (int way = 0; way < 2; ++way)
        for (int mount = 0; mount < roofgun::kMountCount; ++mount) {
            roofsim::Play p = Seated(mount, way ? kWay : turrethold::Way{});
            p.TakeBoth();
            p.Frames(50);
            const float torso = p.torso;
            V3 was = p.headEye;
            for (int k = 0; k <= 144; ++k) {
                p.Swing(torso + 90.0f * kDeg * Smooth01(k / 144.0f));
                p.Frame();
                most[way] = std::fmax(most[way], FromBehind(p));
                step = way ? std::fmax(step, mountgun::Length(p.headEye - was)) : step;
                was = p.headEye;
            }
            p.Frames(36);
            at[way] = std::fmax(at[way], FromBehind(p));
        }
    Report("c1", "a quarter turn round by both hands: he's behind the gun still, all the way round; the way before he ends beside it", at[1] < 0.01f && most[1] < 0.03f && at[0] > 0.12f && step < 0.03f,
           "%.1f cm off (%.1f on the way, %.1f a picture at most), before %.1f", at[1] * 100.0f, most[1] * 100.0f, step * 100.0f, at[0] * 100.0f);
    // Leaning 12 cm aside and 8 back as he takes both: behind it half a second later, gently, the gun standing.
    {
        roofsim::Play p = Seated(1);
        p.headOff = V3{0.12f, 0.0f, 0.08f};
        for (V3& h : p.hand)
            h = h + p.headOff;
        p.Frames(5);
        const float before = FromBehind(p), gun = p.GunYaw(), nose = p.GunPitch();
        p.TakeBoth();
        V3 was = p.headEye;
        float jolt = 0.0f, moved = 0.0f, half = 0.0f;
        for (int k = 0; k < 40; ++k) {
            p.Frame();
            jolt = std::fmax(jolt, mountgun::Length(p.headEye - was));
            was = p.headEye;
            moved = std::fmax(moved, std::fmax(roofsim::Apart(p.GunYaw(), gun), std::fabs(p.GunPitch() - nose)));
            half = k == 16 ? FromBehind(p) : half;
        }
        const float after = FromBehind(p);
        // ... and his head moves freely from there: a lean of his own is his own.
        p.headOff = p.headOff + V3{0.10f, 0.0f, 0.0f};
        p.Frames(30);
        const float own = FromBehind(p);
        Report("c2", "leaning 14 cm off as both hands take it: behind the gun half a second later without a jolt, the gun standing; a lean after that is his own",
               before > 0.13f && half > 0.03f && after < 0.01f && jolt < 0.008f && moved < 0.5f && std::fabs(own - 0.10f) < 0.01f, "%.1f cm, %.1f halfway, %.1f after; %.1f mm a picture, the gun %.2f degrees; then %.1f", before * 100.0f,
               half * 100.0f, after * 100.0f, jolt * 1000.0f, moved, own * 100.0f);
    }
    // One hand: his place goes round with it, and what lies between him and the gunner's place stays as it was.
    {
        roofsim::Play p = Seated(0);
        p.hand[1] = p.GripInRoom(1);
        p.Frame();
        p.squeezed[1] = true;
        p.Frames(20);
        const float before = FromBehind(p);
        const Swung s = SwingThere(p, 80.0f, 1.5f);
        p.Swing(p.torso + 80.0f * kDeg), p.Frames(72);
        const float after = FromBehind(p);
        // The hand off it again, the stick: he goes round by himself, the gun stays.
        p.squeezed[1] = false;
        p.Frames(20);
        const float gun = p.GunYaw(), body = p.sit.seat.bodyYaw / kDeg;
        p.stick = -1.0f * kDeg;
        p.Frames(45);
        p.stick = 0.0f;
        p.Frames(10);
        const bool round = roofsim::Apart(p.sit.seat.bodyYaw / kDeg, body + 45.0f) < 0.5f && roofsim::Apart(p.GunYaw(), gun) < 0.5f;
        Report("c3", "turned by one hand he goes round with it too; with none on it the stick turns him and leaves the gun", s.lost == 0 && std::fabs(after - before) < 0.02f && round, "%.1f and %.1f cm, %d", before * 100.0f,
               after * 100.0f, round);
    }
    // A tank driving and turning under it, shaken: nothing of it in his place.
    {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(50, 0.0f, 8.0f);
        float off = 0.0f;
        for (int k = 0; k < 72 * 6; ++k) {
            p.tank.tip = 4.0f * kDeg * std::sin(k * 0.09f), p.tank.roll = 3.0f * kDeg * std::sin(k * 0.13f);
            p.Frame(30.0f * kDeg * std::sin(k * 0.02f), 9.0f);
            off = std::fmax(off, FromBehind(p));
        }
        Report("c4", "the tank driving, turning and rocking for six seconds: behind the gun all through, no hand off it", off < 0.03f && p.lost == 0, "%.1f cm at most, %d let go", off * 100.0f, p.lost);
    }
}

// ------------------------------------------------------------------ r: recenters, scenes, the words live ------------------------------------------------------------------

// How far the middle of his two hands is from the middle of the two handles as the gun stands (m).
float HandsOff(const roofsim::Play& p) {
    const V3 d = (p.hand[0] + p.hand[1]) * 0.5f - (p.GripInRoom(0) + p.GripInRoom(1)) * 0.5f;
    return mountgun::Length(d);
}
void Recenters() {
    // Beside the room's middle as he takes it (the shift takes that off), let go, recentered: behind the gun still, a scene of the game's over it or not.
    float off[2] = {};
    for (int scene = 0; scene < 2; ++scene) {
        roofsim::Play p = Seated(1);
        p.headOff = V3{0.20f, 0.0f, 0.10f};
        for (V3& h : p.hand)
            h = h + p.headOff;
        p.Frames(5);
        p.TakeBoth();
        p.Frames(50);
        p.squeezed[0] = p.squeezed[1] = false;
        p.Frames(20);
        const float before = FromBehind(p);
        p.scripted = p.scriptedCamera = scene != 0;
        p.Frames(scene ? 10 : 0);
        p.Recenter();
        p.Frames(scene ? 10 : 0);
        p.scripted = p.scriptedCamera = false;
        p.Frames(20);
        off[scene] = std::fmax(before, FromBehind(p));
    }
    Report("r1", "22 cm beside the room's middle as both hands took it, let go, then a recenter, in play or in a scene: he stays behind the gun", off[0] < 0.01f && off[1] < 0.01f, "%.1f and %.1f cm", off[0] * 100.0f, off[1] * 100.0f);
    // The headset's own recenter: its room has moved before the mod reads it, so only where his head looked in the mod's own room tells the turn.
    float view = 0.0f, hands = 0.0f, moved = 0.0f;
    int lost = 0;
    for (float turn : {70.0f, -40.0f, 160.0f}) {
        roofsim::Play p = Seated(1);
        turrethold::Room room;
        p.TakeBoth();
        p.Frames(50);
        for (int k = 0; k <= 72; ++k)
            p.Swing(turn * kDeg * k / 72.0f), p.Frame();
        p.Frames(30);
        const float gun = p.GunYaw(), body = p.sit.seat.bodyYaw / kDeg, half = -0.5f * p.torso;  // (left positive)
        const float before = HandsOff(p);
        turrethold::NoteHead(room, turrethold::YawOf(0.0f, std::sin(half), 0.0f, std::cos(half)));
        turrethold::NoteMoved(room);
        p.Recenter();
        const bool told = turrethold::TakeMoved(room, p.roomYaw);
        for (int k = 0; k < 40; ++k)
            p.Frame(), moved = std::fmax(moved, roofsim::Apart(p.GunYaw(), gun));
        view = std::fmax(view, told ? roofsim::Apart(p.sit.seat.bodyYaw / kDeg, body + turn) : 180.0f);
        hands = std::fmax(hands, std::fabs(HandsOff(p) - before)), lost += p.lost;
    }
    Report("r2", "the headset's own recenter with the gun held, his body turned: he looks where he looked, his hands stay at the handles, the gun stands", view < 0.05f && hands < 0.01f && moved < 0.5f && lost == 0,
           "his view %.2f degrees off, his hands %.1f cm, the gun %.2f degrees, %d let go", view, hands * 100.0f, moved, lost);
    {
        turrethold::Room room;
        float turned = 1.0f;
        const bool none = !turrethold::TakeMoved(room, turned) && turned == 0.0f;
        turrethold::NoteHead(room, 0.5f);
        turrethold::NoteMoved(room), turrethold::NoteMoved(room);  // (twice between two frames: the second from straight ahead)
        const bool once = turrethold::TakeMoved(room, turned) && std::fabs(turned - 0.5f) < 1e-6f && !turrethold::TakeMoved(room, turned);
        Report("r3", "a recenter's turn is told once, the same one twice between two frames once", none && once, "%d %d", none, once);
    }
    // The right controller out of sight as he recenters, seen again a second later: the gun never swings.
    {
        roofsim::Play p = Seated(1);
        p.TakeBoth();
        p.Frames(50);
        for (int k = 0; k <= 72; ++k)
            p.Swing(70.0f * kDeg * k / 72.0f), p.Frame();
        p.Frames(30);
        const float gun = p.GunYaw(), nose = p.GunPitch();
        p.tracked[1] = false;
        p.Frames(20);
        p.Recenter();
        float swung = 0.0f;
        for (int k = 0; k < 144; ++k) {
            p.tracked[1] = k >= 72;
            p.Frame();
            swung = std::fmax(swung, std::fmax(roofsim::Apart(p.GunYaw(), gun), std::fabs(p.GunPitch() - nose)));
        }
        Report("r4", "a holding controller out of sight as he recenters, seen again a second later: the gun stands all the while", swung < 0.7f && p.lost == 0, "%.2f degrees, %d let go", swung, p.lost);
    }
    // The head 20 cm aside from one frame to the next with no recenter: his place stays, the hands' places are taken afresh.
    {
        roofsim::Play p = Seated(1);
        p.headOff = V3{0.12f, 0.0f, 0.08f};
        for (V3& h : p.hand)
            h = h + p.headOff;
        p.Frames(5);
        p.TakeBoth();
        p.Frames(50);
        const V3 shift = p.sit.seat.hands.shift;
        const float gun = p.GunYaw(), body = p.sit.seat.bodyYaw;
        p.headOff = p.headOff + V3{0.20f, 0.0f, 0.0f};
        for (V3& h : p.hand)
            h = h + V3{0.20f, 0.0f, 0.0f};
        p.jumped = true;
        p.Frames(40);
        Report("r5", "his head 20 cm aside between two frames with no recenter: nothing of his place jumps with it, no hand off, the gun stands",
               mountgun::Length(p.sit.seat.hands.shift - shift) < 1e-5f && p.sit.seat.bodyYaw == body && p.lost == 0 && roofsim::Apart(p.GunYaw(), gun) < 0.7f, "%.1f cm, the gun %.2f degrees", mountgun::Length(p.sit.seat.hands.shift - shift) * 100.0f,
               roofsim::Apart(p.GunYaw(), gun));
    }
    // A scene that turns the gun 25 degrees, the grips closed through it, he leans meanwhile: behind the gun half a second after it, gently.
    {
        roofsim::Play p = Seated(0);
        p.TakeBoth();
        p.Frames(50);
        p.scripted = p.scriptedCamera = true;
        p.Frames(10);
        const bool dropped = !p.sit.seat.hands.held && !p.sit.seat.hands.both;
        p.tank.gunYaw += 25.0f * kDeg;
        p.Frames(10);
        p.scripted = p.scriptedCamera = false;
        p.Frame();
        for (int i = 0; i < 2; ++i)
            p.hand[i] = p.GripInRoom(i);
        V3 was = p.headEye;
        float step = 0.0f;
        for (int k = 0; k < 60; ++k) {
            p.Frame();
            step = std::fmax(step, k ? mountgun::Length(p.headEye - was) : 0.0f);
            was = p.headEye;
        }
        Report("r6", "a scene that turned the gun 25 degrees, the grips closed all through it: behind the gun half a second later, without a jolt", dropped && roofgun::Holding(p.sit.seat) && FromBehind(p) < 0.01f && step < 0.006f,
               "%d, %.1f cm off, %.1f mm a picture", dropped, FromBehind(p) * 100.0f, step * 1000.0f);
    }
    // "turrethold" switched on in the seat, the tank turning: as a seat begun with it. Off: the count and the holds of the way before.
    {
        float behind = 0.0f;
        roofsim::Play p = Seated(1, {false, true, true});
        const bool old = p.sit.seat.steer.rows[1].perCount == roofgun::kPitchBefore;
        p.TakeBoth();
        p.Frames(20);
        p.words.way = kWay;
        p.Frames(100);
        for (int k = 0; k < 200; ++k)
            p.Frame(25.0f * kDeg), behind = std::fmax(behind, roofsim::Apart(p.GunYaw(), p.sit.seat.answerYaw / kDeg));
        const bool now = p.sit.seat.steer.share == 0.0f && p.sit.seat.steer.rows[1].perCount == roofgun::kPerCount[1];
        p.words.way = {false, true, true};
        p.Frame();
        const bool again = p.sit.seat.steer.rows[1].perCount == roofgun::kPitchBefore;
        const float body = p.sit.seat.bodyYaw;
        p.Swing(p.torso + 30.0f * kDeg), p.Frame();
        p.Recenter();
        p.Frame();
        Report("r7", "turrethold switched on in the seat: the ring's share and the count at once as in a seat begun with it; switched off: the count of before, and a recenter doesn't turn him", old && now && again && behind < 1.0f && p.sit.seat.bodyYaw == body,
               "%d %d %d, %.2f degrees behind", old, now, again, behind);
    }
}

// ------------------------------------------------------------------ a: every gun alike ------------------------------------------------------------------

void EveryGun() {
    // The Humvee's and the truck's told as guns of these, "turretall 0" leaves them to the way before; the tank's never touched by it.
    int told = 0, left = 0, tanks = 0;
    for (int m = 0; m < roofgun::kMountCount; ++m)
        for (int all = 0; all < 2; ++all) {
            roofsim::Play p;
            p.words.way = kWay, p.words.all = all != 0;
            p.AtGun(m);
            const bool gun = p.sit.key.kind == roofgun::Kind::kGun && p.sit.key.mount == m;
            (m < roofgun::kTankMounts ? tanks : all ? told : left) += gun;
        }
    Report("a1", "the Humvee's and the truck's guns are held as the tank's; \"turretall 0\" leaves those two as before", told == 2 && left == 0 && tanks == 4, "%d %d %d", told, left, tanks);
    // The ring on the vehicle itself: where the data has it, whatever way the gun points and the camera leans; a camera elsewhere isn't the gunner's.
    float off = 0.0f, lean = 0.0f;
    bool away = true;
    for (int m = roofgun::kTankMounts; m < roofgun::kMountCount; ++m)
        for (int k = 0; k < 36; ++k) {
            roofsim::Tank t;
            t.mount = m, t.gunYaw = k * 10.0f * kDeg, t.gunPitch = 0.2f * std::sin(k * 1.0f), t.lean = 0.1f * std::sin(k * 0.7f);
            mountgun::Geometry g;
            roofgun::GeometryOf(m, roofgun::Words{}, g);
            const roofgun::Hull h = t.Frame();
            const V3 cam = roofgun::IntoHull(h, t.Camera());
            const float yaw = mountgun::Wrap(t.gunYaw - t.yaw);
            roofgun::AxisFit f;
            const V3 ring = roofgun::FitAxis(f, roofgun::kMounts[m], g, cam, yaw, t.gunPitch, 1.0f / 72.0f);
            off = std::fmax(off, mountgun::Length(roofgun::OutOfHull(h, ring) - t.Ring()) + std::fabs(f.off) + std::fabs(f.tall));
            lean = std::fmax(lean, std::fabs(f.lean - t.lean));
            roofgun::FitAxis(f, roofgun::kMounts[m], g, cam + V3{0.0f, 0.0f, 0.6f}, yaw, t.gunPitch, 1.0f / 72.0f);
            away = away && roofgun::Away(f);
        }
    Report("a2", "a ring on the vehicle itself found at once, the camera's lean told from it; the camera 60 cm off it is a scene's", off < 0.001f && lean < 0.001f && away, "%.2f mm, %.2f mm, %d", off * 1000.0f, lean * 1000.0f, away);
    // One of each picked up as the player finds it: a trigger at its handle, the other hand's grip, a quarter turn, a recenter, off.
    bool works = true;
    for (int m = roofgun::kTankMounts; m < roofgun::kMountCount; ++m) {
        roofsim::Play p = Seated(m);
        p.hand[1] = p.GripInRoom(1, {-0.08f, 0.0f, -0.05f});
        p.Frame();
        p.trigger[1] = 1.0f;
        p.Frame();
        works = works && p.fired;
        p.hand[0] = p.GripInRoom(0);
        p.Frame();
        p.squeezed[0] = p.squeezed[1] = true;
        p.Frames(40);
        p.trigger[1] = 0.0f;
        p.Swing(p.torso + 90.0f * kDeg);
        p.Frames(72);
        p.Recenter();
        p.Frames(30);
        works = works && p.lost == 0 && FromBehind(p) < 0.012f;
        p.squeezed[0] = p.squeezed[1] = false;
        p.Frames(3);
        works = works && p.lost == 2 && !roofgun::Holding(p.sit.seat);
    }
    Report("a3", "at each: a trigger takes it and fires, the other hand joins, a quarter turn, a recenter, both off", works, "%s", works ? "both" : "NOT both");
}

void WordsRead() {
    char text[] = "mountgun 1\nturretsteady 0\nroofgun 1\n";
    const turretwords::Words w = turretwords::Take(text), none = turretwords::Take(nullptr);
    bool all = true;
    for (bool on : none.on)
        all = all && on;
    Report("w1", "every word on without its line, off with 0, its line taken out of the text", all && !w.on[turretwords::kSteady] && !std::strstr(text, "turretsteady") &&
               std::strstr(text, "mountgun 1\n") && std::strstr(text, "roofgun 1"), "%s", all ? "on" : "NOT all on");
}

}  // namespace

int main() {
    if (std::getenv("ZERO_ALL")) {  // (the level's zero alone, each drive with a view missed)
        OverZero();
        return g_failed ? 1 : 0;
    }
    Driving();
    OverZero();
    Strangers();
    OwnHands();
    Hung();
    Pairs();
    NeverLost();
    LeftAlone();
    BrokenGround();
    OutAndBack();
    NotTheMouse();
    Triggers();
    Centred();
    Recenters();
    EveryGun();
    WordsRead();
    std::printf("turrettest: %d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
