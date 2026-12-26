// The head never through a seat's glass or metal (src/seatroom.h) with the rooms measured from the vehicles' meshes (src/seatroomtables.h), and weapon.txt's
// words of it (src/seatroomwords.h). Against the meshes themselves: tools/seatroommake.cpp's "check" (docs/research/seat-rooms.md has its numbers).

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <limits>
#include <random>

#include "../src/gunroom.h"
#include "../src/roofgun.h"
#include "../src/seatroom.h"
#include "../src/seatroomtables.h"
#include "../src/seatroomwords.h"

using namespace seatroom;

namespace {

int g_checks = 0, g_failed = 0;
void Report(const char* id, const char* what, bool ok, const char* format, ...) {
    ++g_checks;
    g_failed += !ok;
    std::printf("%s %s: %s\n     ", ok ? "ok  " : "FAIL", id, what);
    va_list a;
    va_start(a, format);
    std::vprintf(format, a);
    va_end(a);
    std::printf("\n");
}

constexpr float kDeg = 0.01745329f;
void Look(Eyes& e, float yaw, float pitch, float roll) {
    const float cy = std::cos(yaw * kDeg), sy = std::sin(yaw * kDeg), cp = std::cos(pitch * kDeg), sp = std::sin(pitch * kDeg), cr = std::cos(roll * kDeg), sr = std::sin(roll * kDeg);
    const float ahead[3] = {cp * sy, sp, cp * cy}, side[3] = {cy, 0, -sy};
    const float over[3] = {ahead[1] * side[2] - ahead[2] * side[1], ahead[2] * side[0] - ahead[0] * side[2], ahead[0] * side[1] - ahead[1] * side[0]};
    for (int i = 0; i < 3; ++i)
        e.ahead[i] = ahead[i], e.right[i] = side[i] * cr + over[i] * sr, e.up[i] = over[i] * cr - side[i] * sr;
}
float Off(const float* a, const float* b) {
    return std::sqrt((a[0] - b[0]) * (a[0] - b[0]) + (a[1] - b[1]) * (a[1] - b[1]) + (a[2] - b[2]) * (a[2] - b[2]));
}

void Rooms() {
    for (const Named& named : kRooms) {
        const Room& r = *named.room;
        const float* seat = r.seat;
        char id[64];
        // The walls: each turned outward by a unit's length, the seat and the room's middle inside all of them.
        float unit = 0.0f;
        for (int i = 0; i < r.count; ++i)
            unit = std::max(unit, std::fabs(Dot(r.walls[i].n, r.walls[i].n) - 1.0f));
        const float at = Inside(r, seat), mid = Inside(r, r.middle);
        std::snprintf(id, sizeof(id), "%s 1", named.id);
        Report(id, "the walls whole, the seat's eye and the room's middle inside them", unit < 1e-4f && r.count > 6 && r.count <= kMostWalls && at > kSoft && mid >= at - 0.001f,
               "%d walls; the seat's eye %.1f cm inside, the middle %.1f", r.count, at * 100.0f, mid * 100.0f);

        // Every way, 0 to 60 cm, every look: the eyes at least kLeast from everything (inside the room), the corners of their near planes kLeast - kCorner.
        std::mt19937 g(5);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        float least = 9.0f, eyes = 9.0f, tookSmall = 0.0f;
        int n = 0;
        double evals = 0;
        for (int k = 0; k < 60000; ++k) {
            float d[3];
            float l;
            do {
                for (float& x : d)
                    x = u(g);
                l = std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            } while (l > 1.0f || l < 0.05f);
            const float reach = 0.30f + 0.30f * u(g);
            for (float& x : d)
                x *= reach / l;
            Eyes e;
            Look(e, 180.0f * u(g), 88.0f * u(g), 40.0f * u(g));
            Held h;
            if (!Hold(r, e, seat, d, h))
                least = -9.0f;
            least = std::min(least, h.inside);
            const float head[3] = {seat[0] + h.moved[0], seat[1] + h.moved[1], seat[2] + h.moved[2]};
            for (const float a : e.along) {
                const float eye[3] = {head[0] + e.right[0] * a, head[1] + e.right[1] * a, head[2] + e.right[2] * a};
                eyes = std::min(eyes, Inside(r, eye));
            }
            tookSmall = std::max(tookSmall, h.taken - 0.65f);
            ++n, ++evals;
        }
        std::snprintf(id, sizeof(id), "%s 2", named.id);
        Report(id, "a head up to 60 cm away every way, looking every way: both eyes in the room, their near planes with them", least > -0.0001f && eyes > -0.0001f && tookSmall <= 0.0f,
               "%d heads: the eyes %.1f mm inside at the least (10 cm from the nearest thing there), all of it %.1f mm", n, eyes * 1000.0f, least * 1000.0f);

        // No jump: the head along straight ways a millimetre at a time, and turning half a degree at a time where it's held.
        float jump = 0.0f, turnJump = 0.0f, farTurn = 0.0f;
        for (int way = 0; way < 400; ++way) {
            float from[3], to[3];
            const float out = way < 200 ? 0.20f : 0.35f;  // (out of the seat altogether the last half: there only no leap is asked)
            for (int i = 0; i < 3; ++i)
                from[i] = out * u(g), to[i] = out * u(g);
            Eyes e;
            Look(e, 120.0f * u(g), 80.0f * u(g), 20.0f * u(g));
            const float length = std::max(0.001f, Off(from, to));
            const int steps = static_cast<int>(length * 1000.0f) + 1;
            Held was;
            for (int s = 0; s <= steps; ++s) {
                const float k = static_cast<float>(s) / static_cast<float>(steps), m[3] = {from[0] + (to[0] - from[0]) * k, from[1] + (to[1] - from[1]) * k, from[2] + (to[2] - from[2]) * k};
                Held h;
                Hold(r, e, seat, m, h);
                if (s)
                    jump = std::max(jump, Off(h.moved, was.moved));
                was = h;
            }
            const float yaw = 120.0f * u(g), pitch = 70.0f * u(g), dy = u(g), dp = u(g), roll = 10.0f * u(g);
            for (int s = 0; s <= 60; ++s) {
                Look(e, yaw + dy * 0.5f * static_cast<float>(s), std::clamp(pitch + dp * 0.5f * static_cast<float>(s), -88.0f, 88.0f), roll);
                Held h;
                Hold(r, e, seat, from, h);
                if (s)
                    (way < 200 ? turnJump : farTurn) = std::max(way < 200 ? turnJump : farTurn, Off(h.moved, was.moved));
                was = h;
            }
        }
        std::snprintf(id, sizeof(id), "%s 3", named.id);
        Report(id, "no jump: a millimetre of the head's move is a millimetre and a half of the picture's at the most, half a degree of its turn five at the very worst", jump < 0.0017f && turnJump < 0.005f && farTurn < 0.005f,
               "at most %.1f mm for 1 mm of the head; %.1f mm for half a degree up to 20 cm out along each way, %.1f up to 35", jump * 1000.0f, turnJump * 1000.0f, farTurn * 1000.0f);
    }
}

void Jet() {
    const Room& r = kJetBack;
    const float* seat = r.seat;
    // Seated as ever: nothing is taken from him. Leaning further out at the seat's own height the canopy comes down there: he goes under it.
    float near2 = 0.0f, aside = 0.0f, lower = 0.0f;
    int n = 0;
    for (float x = -0.08f; x <= 0.081f; x += 0.04f)
        for (float y = -0.12f; y <= 0.001f; y += 0.04f)
            for (float z = -0.12f; z <= 0.161f; z += 0.04f)
                for (float yaw = -60.0f; yaw <= 60.0f; yaw += 30.0f)
                    for (float pitch = -30.0f; pitch <= 15.0f; pitch += 15.0f) {
                        Eyes e;
                        Look(e, yaw, pitch, 0.0f);
                        const float m[3] = {x, y, z};
                        Held h;
                        Hold(r, e, seat, m, h);
                        if (y < -0.03f && std::fabs(x) < 0.05f && z > -0.07f)
                            near2 = std::max(near2, h.taken);
                        aside = std::max(aside, std::hypot(h.moved[0] - x, h.moved[2] - z)), lower = std::max(lower, y - h.moved[1]), ++n;
                    }
    Report("j1", "leaning about in the seat: one to one near it, and 8 cm to the sides, 12 back, 16 ahead at its own height sideways and ahead still, only lower", near2 < 0.001f && aside < 0.008f && lower < 0.06f,
           "%d places: %.1f mm not let through near it; out there %.1f mm sideways, %.1f cm lower at the most", n, near2 * 1000.0f, aside * 1000.0f, lower * 100.0f);
    // Rising: slower and slower, then standing; the jet goes along. And back down the same way.
    Eyes up;
    Look(up, 0.0f, 80.0f, 0.0f);
    float last = 0.0f, steepest = 0.0f, bend = 0.0f, lastStep = 0.001f, top = 0.0f;
    bool rises = true;
    for (int mm = 1; mm <= 600; ++mm) {
        const float m[3] = {0.0f, 0.001f * static_cast<float>(mm), 0.0f};
        Held h;
        Hold(r, up, seat, m, h);
        const float step = h.moved[1] - last;
        rises = rises && step > -0.0005f;
        steepest = std::max(steepest, step), bend = std::max(bend, std::fabs(step - lastStep));
        last = h.moved[1], lastStep = step, top = std::max(top, h.moved[1]);
    }
    Report("j2", "standing up under the canopy, looking up: eased to a stand, never a knock", rises && steepest < 0.0013f && bend < 0.0002f && top > 0.015f && top < 0.055f && last > top - 0.003f,
           "60 cm up: the picture's eyes rise %.1f cm and stand; its speed never over %.2f of the head's, changing at most %.2f of it in a millimetre", top * 100.0f, steepest * 1000.0f, bend * 1000.0f);
    // Pressed up there, a lean still goes sideways and ahead.
    Eyes ahead;
    Look(ahead, 0.0f, 10.0f, 0.0f);
    Held a, b, c;
    const float at0[3] = {0.0f, 0.15f, 0.0f}, atSide[3] = {0.08f, 0.15f, 0.0f}, atAhead[3] = {0.0f, 0.15f, 0.15f};
    Hold(r, ahead, seat, at0, a), Hold(r, ahead, seat, atSide, b), Hold(r, ahead, seat, atAhead, c);
    Report("j3", "15 cm too high in the seat he leans as ever: sideways and ahead go through", b.moved[0] - a.moved[0] > 0.05f && c.moved[2] - a.moved[2] > 0.12f, "8 cm to the side: %.1f; 15 ahead: %.1f",
           (b.moved[0] - a.moved[0]) * 100.0f, (c.moved[2] - a.moved[2]) * 100.0f);
    // Not told: the move as it is.
    const float nan[3] = {std::numeric_limits<float>::quiet_NaN(), 0.0f, 0.0f}, outside[3] = {-1.02f, 0.57f, 4.07f}, m[3] = {0.0f, 0.4f, 0.0f};
    Held h;
    const bool refused = !Hold(r, ahead, seat, nan, h) && !Hold(r, ahead, outside, m, h) && h.moved[1] == m[1] && h.taken == 0.0f;
    Report("j4", "a number not finite, or a camera outside the seat's room (the climb in, 19:21:56): refused, the move as it was", refused, "%d", refused);
}

// The mounted guns' rooms (gunroom.h): the gun turned up to 60 degrees off the gunner's body and tilted 30 each way about its pivot, the game's camera on it.
void Guns() {
    struct Mount {
        const gunroom::Gun* gun;
        float pivot[3], camera[3], eye[3];  // left, up, ahead: from the ring's axis, from the pivot, from the axis (src/mountgun.h's rows)
    };
    const Mount mounts[] = {{&gunroom::kHumvee, {-0.011f, -0.340f, 0.837f}, {0.0f, 0.340f, -1.005f}, {-0.011f, 0.0f, -0.168f}},
                            {&gunroom::kRoof, {0.0265f, 0.1039f, 0.7812f}, {-0.0116f, 0.3609f, -0.8938f}, {0.0149f, 0.4648f, -0.1126f}},
                            {&gunroom::kTruck, {0.0f, 0.173f, -0.024f}, {0.0f, 0.202f, -0.608f}, {0.0f, 0.375f, -0.632f}}};
    for (const Mount& m : mounts) {
        std::mt19937 g(7);
        std::uniform_real_distribution<float> u(-1.0f, 1.0f);
        float near2 = 9.0f, hull = 9.0f, behind = 9.0f, free_ = 0.0f, jump = 0.0f, clear = 0.0f;
        int n = 0, none = 0, passed = 0;
        // The gun turned (yaw to the right, pitch up, radians): its axes and the game's camera from the gunner's eye.
        struct At {
            float left[3], up[3], ahead[3], camera[3], rows[9];
        };
        const auto turned = [&](float yaw, float pitch) {
            At t;
            const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
            // (the world: x to the viewer's right, y up, z back; his body faces -z)
            const float left[3] = {-cy, 0, sy}, ahead[3] = {-sy * cp, sp, -cy * cp}, up[3] = {sy * sp, cp, cy * sp}, level[3] = {-sy, 0, -cy};
            for (int i = 0; i < 3; ++i) {
                const float pivot = left[i] * m.pivot[0] + (i == 1 ? m.pivot[1] : 0.0f) + level[i] * m.pivot[2];
                const float eye = i == 0 ? -m.eye[0] : i == 1 ? m.eye[1] : -m.eye[2];
                t.camera[i] = pivot + left[i] * m.camera[0] + up[i] * m.camera[1] + ahead[i] * m.camera[2] - eye;
                t.left[i] = left[i], t.up[i] = up[i], t.ahead[i] = ahead[i];
                t.rows[i] = -left[i], t.rows[3 + i] = up[i], t.rows[6 + i] = -ahead[i];
            }
            return t;
        };
        const auto fromGun = [&](const At& t, const float* at) {  // (from its two boxes)
            float least = 9.0f, near_[3];
            const float d[3] = {at[0] - t.camera[0], at[1] - t.camera[1], at[2] - t.camera[2]}, in[3] = {Dot(d, t.left), Dot(d, t.up), Dot(d, t.ahead)};
            for (const gunroom::Box& box : m.gun->box)
                least = std::min(least, gunroom::Away(box, in, near_));
            return least;
        };
        for (int k = 0; k < 40000; ++k) {
            const float yaw = (k % 3 ? 60.0f : 75.0f) * u(g) * kDeg, pitch = (k % 4 ? 15.0f : 30.0f) * u(g) * kDeg;
            const At t = turned(yaw, pitch);
            gunroom::State s;
            gunroom::Walls w;
            ++n;
            Eyes e;
            Look(e, 180.0f * u(g), 88.0f * u(g), 40.0f * u(g));
            // The head as headmove.h lets it: 32 cm about, 18 up, 125 down.
            const float move[3] = {0.32f * u(g), k % 2 ? 0.18f * u(g) : -0.55f + 0.7f * u(g), 0.32f * u(g)};
            Held h;
            if (!gunroom::Hold(s, *m.gun, t.rows, t.camera, e, move, 0.0f, w, h)) {
                ++none;
                continue;
            }
            float wanted = 9.0f;
            for (const float a : e.along) {
                const float eye[3] = {h.moved[0] + e.right[0] * a, h.moved[1] + e.right[1] * a, h.moved[2] + e.right[2] * a};
                near2 = std::min(near2, fromGun(t, eye)), hull = std::min(hull, eye[1] + m.gun->under);
                const float there[3] = {move[0] + e.right[0] * a, move[1] + e.right[1] * a, move[2] + e.right[2] * a};
                wanted = std::min(wanted, std::min(fromGun(t, there), there[1] + m.gun->under));
            }
            // (well clear of all of it where he is: how much is taken of that all the same)
            // (not under the gun over the near hull: there no head is let)
            const float level = std::cos(pitch);
            const auto lid = [&](const float* at) {
                return m.gun->lid > 0.0f ? m.gun->lid - m.gun->lidUp * at[1] - m.gun->lidAhead * (t.ahead[0] * at[0] + t.ahead[2] * at[2]) / level : 9.0f;
            };
            if (lid(move) < 0.232f)
                wanted = 0.0f;  // (... and the lid behind him, an eye's place aside)
            behind = std::min(behind, lid(h.moved) - 0.032f);
            const float d[3] = {move[0] - t.camera[0], move[1] - t.camera[1], move[2] - t.camera[2]};
            if (wanted > 0.20f && (m.gun->under > gunroom::kCrawl || Dot(d, t.up) > -0.39f))
                ++passed, clear = std::max(clear, h.taken);
            if (k % 40 == 0) {
                Eyes level2;
                for (int i = 0; i < 3; ++i)
                    level2.ahead[i] = i == 2 ? -1.0f : 0.0f;
                Held a, b;
                const float small_[3] = {0.05f * u(g), 0.05f * u(g), 0.08f}, more[3] = {move[0] + 0.001f, move[1], move[2]};
                gunroom::State s2;
                gunroom::Hold(s2, *m.gun, t.rows, t.camera, level2, small_, 0.0f, w, a);
                if (std::fabs(yaw) < 0.35f)
                    free_ = std::max(free_, a.taken);
                gunroom::Hold(s2, *m.gun, t.rows, t.camera, e, more, 0.0f, w, b);
                jump = std::max(jump, Off(b.moved, h.moved));
            }
        }
        char id[64];
        std::snprintf(id, sizeof(id), "gun %s", m.gun->name);
        Report(id, "leaning and crouching at the gun, however it's turned: the eyes 10 cm from it and from the hull, no leap", near2 > 0.0999f && hull > 0.0999f && behind > 0.07f && free_ == 0.0f && jump < 0.004f && none <= n / 10000 && clear < 0.03f,
               "%d heads: %.1f cm from the gun and %.1f from the hull at the least; sitting back nothing taken (%.1f mm); 1 mm of the head at most %.1f of the picture; no room to be had %d times; %d with the head itself 20 cm clear of it all: at most %.1f cm taken", n, near2 * 100.0f, hull * 100.0f,
               free_ * 1000.0f, jump * 1000.0f, none, passed, clear * 100.0f);
        // The head held still, leant at the gun, and the gun swung past his face, at 30, 72 and 144 pictures a second: the picture's eye never leaps.
        float leap = 0.0f, close = 9.0f;
        for (const float rate : {30.0f, 72.0f, 144.0f})
            for (const float tilt : {-15.0f, 0.0f, 15.0f})
                for (const float lean : {0.0f, 0.18f}) {
                    gunroom::State s;
                    gunroom::Walls w;
                    Eyes e;
                    for (int i = 0; i < 3; ++i)
                        e.ahead[i] = i == 2 ? -1.0f : 0.0f;
                    const float move[3] = {0.0f, lean > 0.0f ? -0.10f : 0.0f, -lean};
                    float was[3] = {};
                    for (float yaw = -95.0f; yaw < 95.0f; yaw += 60.0f / rate) {
                        const At t = turned(yaw * kDeg, tilt * kDeg);
                        Held h;
                        gunroom::Hold(s, *m.gun, t.rows, t.camera, e, move, 1.0f / rate, w, h);
                        if (yaw > -94.0f)
                            leap = std::max(leap, Off(h.moved, was) * rate);  // (metres a second)
                        std::memcpy(was, h.moved, sizeof(was));
                        for (const float a : e.along) {
                            if (std::fabs(yaw) > 75.0f)
                                continue;  // (further round the gunner goes with it: roofgun.h)
                            const float eye[3] = {h.moved[0] + a, h.moved[1], h.moved[2]};
                            close = std::min(close, fromGun(t, eye));
                        }
                    }
                }
        std::snprintf(id, sizeof(id), "swing %s", m.gun->name);
        Report(id, "the gun swung past his face at 60 degrees a second, the head still: pushed back softly, never a leap", leap < 1.5f && close > 0.09f,
               "the picture's eye at most %.2f m a second; at least %.1f cm from the gun while it swings", leap, close * 100.0f);
    }
    gunroom::State s;
    gunroom::Walls w;
    const float rows[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1}, from[3] = {0, 0, 0}, away[3] = {0, 0, 3}, bad[3] = {std::numeric_limits<float>::quiet_NaN(), 0, 0};
    const bool refused = !gunroom::Make(s, gunroom::kHumvee, nullptr, from, from, 0.01f, w) && !gunroom::Make(s, gunroom::kHumvee, rows, away, from, 0.01f, w) &&
                         !gunroom::Make(s, gunroom::kHumvee, rows, bad, from, 0.01f, w) && !gunroom::Make(s, gunroom::kHumvee, rows, from, bad, 0.01f, w);
    const bool kept = gunroom::Make(s, gunroom::kHumvee, rows, from, from, 0.01f, w) && gunroom::Make(s, gunroom::kHumvee, nullptr, from, from, 0.01f, w);
    Report("gun 0", "a camera elsewhere or a number not finite: no room, the move as it was; a picture without the game's own rows: the gun where it was", refused && kept, "%d %d", refused, kept);
    // Leaning past the truck's gun, 32 cm aside and 25 ahead: 17 cm clear of it.
    {
        gunroom::State t;
        Eyes e;
        for (int i = 0; i < 3; ++i)
            e.ahead[i] = i == 2 ? -1.0f : 0.0f;
        const float past[3] = {-0.32f, 0.0f, -0.25f};
        Held h;
        const bool held = gunroom::Hold(t, gunroom::kTruck, rows, from, e, past, 0.0f, w, h);
        Report("gun 1", "leaning past the truck's gun, 32 cm aside and 25 ahead, 17 cm clear of it: he gets there", held && h.taken < 0.02f, "%.1f cm taken", h.taken * 100.0f);
    }
    // Each vehicle with a gun of roofgun.h's: its own boxes, never another's.
    {
        bool own = true;
        int n = 0;
        for (const roofgun::Mount& m : roofgun::kMounts) {
            const gunroom::Gun* const g = gunroom::OfVehicle(m.vehicle);
            own = own && g == (std::strstr(m.vehicle, "m1a2/") ? &gunroom::kRoof : std::strstr(m.vehicle, "humvee") ? &gunroom::kHumvee : std::strstr(m.vehicle, "technical") ? &gunroom::kTruck : nullptr) && g;
            ++n;
        }
        own = own && gunroom::OfVehicle("vehicles/humveearmored/spec/humveearmored_hmg_Mesh") == &gunroom::kHumvee && gunroom::OfVehicle("vehicles/technicaltruck/technicaltruck_restricted_Mesh") == &gunroom::kTruck &&
              !gunroom::OfVehicle(nullptr) && !gunroom::OfVehicle("vehicles/growler/growler_Mesh");
        Report("gun 2", "every vehicle with a gun of its own has its own gun's boxes; one not measured none", own, "%d vehicles in roofgun.h", n);
    }
}

void WordsOf() {
    char a[] = "ammo 1\nseatroom 0\r\nseatroomlog 1\nother seatroomx 3\n", b[] = "jethands 1\n";
    const Words x = TakeLines(a), y = TakeLines(b), z = TakeLines(nullptr);
    Report("w1", "weapon.txt: on without a line, seatroom 0 off, seatroomlog 1; its lines taken out of the text, the others left", !x.on && x.log && y.on && !y.log && z.on && !std::strstr(a, "seatroom 0") && std::strstr(a, "seatroomx") && std::strstr(a, "ammo 1"),
           "%d %d %d %d %d", x.on, x.log, y.on, y.log, z.on);
}

}  // namespace

int main() {
    Rooms();
    Jet();
    Guns();
    WordsOf();
    std::printf("%d checks, %d failed\n", g_checks, g_failed);
    return g_failed != 0;
}
