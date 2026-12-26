#pragma once
// A made-up Abrams for the roof gun's tests (tools/roofguntest.cpp, tools/mountguntest.cpp): the tank's transform (it drives, turns and tips), its main
// turret turned any way, the ring and the gun on it by the game's own numbers (src/roofgun.h kMounts, mountgun.h kRoofGuns), the game's camera on the gun with
// the lean its camera config gives it, the mouse turning the ring as the Humvee's was measured (R5: 0.1083 degrees a count, 45 ms later, most of it within
// 50 ms), the ring taking all of the tank's turning, none or some of it. And a player in it: a head, two hands, triggers, grips and the stick, run through the
// very functions src/roofrun.cpp runs: roofgun::SitStep, BuildStep, Step, FireNow.

#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>

#include "../src/roofgun.h"

namespace roofsim {

using mountgun::kDeg;
using mountgun::V3;

inline constexpr const char* kSp007 = "vehicles/m1a2/m1abrams_sp007_Mesh";
inline constexpr const char* kRail = "vehicles/m1a2/m1abrams_sp_rail_Mesh";
inline constexpr const char* kHumvee = "vehicles/humveearmored/spec/humveearmored_hmg_Mesh";
inline constexpr const char* kTruck = "vehicles/technicaltruck/technicaltruck_restricted_Mesh";

inline bool g_ringRead = true;     // the ring's place read from the game's list, as the runtime has it ("turretring"; false: guessed from the camera, as when it can't be read)

struct Tank {
    int mount = 0;                 // roofgun::kMounts
    V3 at{120.0f, 40.0f, -300.0f};
    float yaw = 0.3f, tip = 0.0f, roll = 0.0f;  // radians
    float turret = 0.0f;           // the main turret's turn from the front (right positive)
    float gunYaw = 0.3f;           // the gun's heading, in the hull's level frame (roofgun::GunAngles')
    float gunPitch = 0.0f;
    float lean = 0.0f;             // the camera's along its right (m), eased toward the ring's own turning
    float leanMost = 0.11f;
    float share = 1.0f;            // of the hull's turn the ring takes
    float perCount[2] = {0.1083f, 0.105f};  // degrees
    float sign[2] = {1.0f, -1.0f};
    bool deaf = false;             // the game takes no mouse
    float fastest = 1e9f;          // the ring turns no faster than this (degrees a second)
    float most = 1e9f;             // counts it takes of a frame's (of 200 a hundred were lost: R5)
    struct Moved {
        double at;
        float x, y;
    };
    std::deque<Moved> mouse;
    float owed[2] = {};            // degrees still coming (the answer's tail)

    float Lo() const { return (mount == 2 ? -35.0f : -20.0f) * kDeg; }
    float Hi() const { return (mount == 0 ? 25.0f : mount == 2 ? 35.0f : 20.0f) * kDeg; }

    roofgun::Hull Frame() const {
        // The hull's axes: its yaw about the world's up, then its nose tipped up, then its left side raised.
        const auto turned = [&](V3 v) {
            const V3 rolled{v.x * std::cos(roll) - v.y * std::sin(roll), v.x * std::sin(roll) + v.y * std::cos(roll), v.z};
            return mountgun::Turn(yaw, mountgun::Tilt(tip, rolled));
        };
        roofgun::Hull h;
        h.x = turned({1, 0, 0}), h.y = turned({0, 1, 0}), h.z = turned({0, 0, 1}), h.at = at;
        return h;
    }
    void Transform(float* m16) const {
        const roofgun::Hull h = Frame();
        const V3 rows[4] = {h.x, h.y, h.z, h.at};
        for (int r = 0; r < 4; ++r)
            m16[4 * r] = rows[r].x, m16[4 * r + 1] = rows[r].y, m16[4 * r + 2] = rows[r].z, m16[4 * r + 3] = r == 3 ? 1.0f : 0.0f;
    }
    // The ring's axis point in the world, the truth.
    V3 Ring() const {
        const roofgun::Mount& m = roofgun::kMounts[mount];
        const V3 r = m.turret + mountgun::Turn(turret, m.ring - m.turret);
        return roofgun::OutOfHull(Frame(), r);
    }
    // A direction or a place from the ring's axis at the gun's heading and pitch, in the world.
    V3 OnGun(V3 fromPivot) const {
        mountgun::Geometry g;
        roofgun::GeometryOf(mount, roofgun::Words{}, g);
        return Ring() + roofgun::Unlevel(Frame().y, mountgun::Turn(gunYaw, g.pivot + mountgun::Tilt(gunPitch, fromPivot)));
    }
    V3 Ahead() const { return roofgun::Unlevel(Frame().y, mountgun::Turn(gunYaw, mountgun::Tilt(gunPitch, {0, 0, 1}))); }
    V3 Camera() const {
        mountgun::Geometry g;
        roofgun::GeometryOf(mount, roofgun::Words{}, g);
        return OnGun(g.camera) + roofgun::Unlevel(Frame().y, mountgun::Turn(gunYaw, {-lean, 0.0f, 0.0f}));
    }
    void CameraRows(float* rows9) const {
        const V3 up = Frame().y;
        const V3 right = roofgun::Unlevel(up, mountgun::Turn(gunYaw, {-1, 0, 0})), top = roofgun::Unlevel(up, mountgun::Turn(gunYaw, mountgun::Tilt(gunPitch, {0, 1, 0}))),
                 ahead = Ahead();
        const V3 r[3] = {right, top, ahead * -1.0f};
        for (int i = 0; i < 3; ++i)
            rows9[3 * i] = r[i].x, rows9[3 * i + 1] = r[i].y, rows9[3 * i + 2] = r[i].z;
    }
    void Mouse(double now, int x, int y) {
        if ((x || y) && !deaf)
            mouse.push_back({now, mountgun::Clamp(static_cast<float>(x), -most, most), static_cast<float>(y)});
    }
    // The tank driven for dt: its own turn (radians a second, right positive), its speed ahead.
    void Run(double now, float dt, float turnRate = 0.0f, float speed = 0.0f) {
        while (!mouse.empty() && mouse.front().at + 0.045 <= now) {
            owed[0] += mouse.front().x * perCount[0] * sign[0];
            owed[1] += mouse.front().y * perCount[1] * sign[1];
            mouse.pop_front();
        }
        const float come = 1.0f - std::exp(-dt / 0.02f), x = mountgun::Clamp(owed[0] * come, -fastest * dt, fastest * dt), y = owed[1] * come;
        owed[0] -= x, owed[1] -= y;
        gunYaw = mountgun::Wrap(gunYaw + x * kDeg + share * turnRate * dt);
        gunPitch = mountgun::Clamp(gunPitch + y * kDeg, Lo(), Hi());
        // (the lean goes with the ring's own turning: 0.11 m at 60 degrees a second, held as it is while nothing turns)
        if (std::fabs(x) > 0.02f)
            lean += (mountgun::Clamp(x / dt / 60.0f * leanMost, -leanMost, leanMost) - lean) * (1.0f - std::exp(-dt / 0.15f));
        yaw = mountgun::Wrap(yaw + turnRate * dt);
        const V3 ahead = Frame().z;
        at = at + ahead * (speed * dt);
    }
};

// The player in it.
struct Play {
    Tank tank;
    roofgun::Sitting sit;
    roofgun::Builder builder;
    roofgun::Words words;
    double now = 0.0;
    float dt = 1.0f / 72.0f;
    // The seat as the game's reader has it.
    mountgun::SeatRead read{true, false, -1, nullptr, false};
    uint32_t vehicle = 0;
    unsigned soldier = 1;
    bool scripted = false;   // the game's own scene
    bool scriptedCamera = false;  // ... with a scripted camera (else: an ordinary one, put anywhere: cameraOff)
    V3 cameraOff;            // the camera away from its place (a scene's)
    bool tankRead = true, gunRead = true, ringRead = g_ringRead;
    bool partRead = false;   // which way the gun points read from its own part in the game's list too, as the runtime has it (false: from the game's camera alone, which a blast shakes)
    bool rowsLate = false;   // ... and that camera's rows a frame older than the list
    Tank was;
    float oddYaw = 0.0f, oddPitch = 0.0f;  // degrees: this frame's reading of the gun is another's, so far from it
    bool front = true;
    // The body: the head's place in the room, its lean from the seat's middle (room axes), the hands' places in the room, what they do.
    V3 room{0.2f, 1.1f, -0.1f}, headOff;
    V3 hand[2];
    bool tracked[2] = {true, true};
    bool squeezed[2] = {};
    float trigger[2] = {};
    float torso = 0.0f;      // the body turned in the room (radians, right positive): the hands go round the head with it (Swing)
    float roomYaw = 0.0f;    // the room turned under him this frame (a recenter: left positive; Recenter)
    bool recentred = false;
    bool jumped = false;     // his head elsewhere from one frame to the next, no recenter
    float stick = 0.0f;      // the turn asked this frame (radians, left positive), as the frame's own turn has it
    // What came of it.
    roofgun::Seen seen;
    V3 headEye;              // the head's middle in the world in the last picture
    float bodyShown = 0.0f;  // the body's yaw it was turned by
    bool seatPicture = false;
    roofgun::Out out;
    bool fired = false;
    float apart = 0.0f;      // where he stands (roofgun::Out), for the next build
    V3 shift;
    int lost = 0;            // hands let go of the gun
    turrethold::Why why = turrethold::Why::kNone;  // ... the last one's
    int counts[2] = {};      // all sent, summed by size

    void Sit(int entry, const char* name, uint32_t at) {
        read = {true, true, entry, name, true};
        vehicle = at;
    }
    void OnFoot() {
        read = {true, false, -1, nullptr, false};
        vehicle = 0;
    }
    bool Gun() const { return sit.key.kind == roofgun::Kind::kGun; }

    // Where a world place is in the room, by the last picture.
    V3 RoomOf(V3 world) const {
        const V3 v = mountgun::Turn(-bodyShown, world - headEye);
        return room + headOff + V3{-v.x, v.y, -v.z};
    }
    V3 WorldOf(V3 inRoom) const {
        const V3 d = inRoom - (room + headOff);
        return headEye + mountgun::Turn(bodyShown, {-d.x, d.y, -d.z});
    }
    // A hand put on the gun's grip as the game has it now (aside: metres off it, the gun's frame).
    V3 GripInRoom(int side, V3 aside = {}) const {
        mountgun::Geometry g;
        roofgun::GeometryOf(tank.mount, words, g);
        return RoomOf(tank.OnGun(g.handle[side] + aside));
    }

    void Frame(float turnRate = 0.0f, float speed = 0.0f) {
        now += dt;
        tank.Run(now, dt, turnRate, speed);
        // (mountseat::Frame) the seat; (views.cpp) the build; (xr_runtime.cpp) the frame's step; (input.cpp) the fire.
        if (roofgun::SitStep(sit, read, vehicle, soldier, words, now))
            builder = roofgun::Builder{};
        out = roofgun::Out{};
        const float body = sit.seat.bodyYaw;
        if (Gun()) {
            roofgun::BuildIn in;
            in.camera = tank.Camera() + cameraOff;
            in.scripted = scripted && scriptedCamera;
            in.bodyYaw = body;
            in.gun = gunRead;
            Tank shown = rowsLate && was.mount == tank.mount ? was : tank;
            was = tank;
            shown.gunYaw += oddYaw * kDeg, shown.gunPitch += oddPitch * kDeg;
            shown.CameraRows(in.rows);
            in.tank = tankRead;
            tank.Transform(in.m16);
            in.ring = tankRead && ringRead && tank.mount < roofgun::kTankMounts;
            in.ringAt = tank.Ring();
            in.part = tankRead && partRead && (in.ring || tank.mount >= roofgun::kTankMounts);  // (a gun with no turret under it: its own part alone)
            in.ahead = tank.Ahead();
            in.now = now;
            in.apart = apart, in.shift = shift;
            seen = roofgun::BuildStep(builder, roofgun::kMounts[sit.key.mount], sit.seat.geo, in);
            seatPicture = sit.seat.facing && seen.b.have && !in.scripted;
            const V3 eye = seatPicture ? seen.b.eye : in.camera;
            headEye = eye + mountgun::Turn(body, {-headOff.x, headOff.y, -headOff.z});
            bodyShown = body;
            roofgun::In s;
            s.now = now;
            s.dt = dt;
            s.scripted = (scripted && scriptedCamera) || seen.away;
            s.build = seen.b;
            if (seen.b.have) {
                s.head = roofgun::HeadInBody(seen.b, headEye);
                s.haveHead = true;
            }
            for (int i = 0; i < 2; ++i) {
                s.hand[i].tracked = tracked[i];
                s.hand[i].at = hand[i] - (room + headOff);
                s.hand[i].squeezed = squeezed[i];
            }
            s.stick = stick;
            s.steer = front;
            s.way = sit.way;
            for (int i = 0; i < 2; ++i)
                s.pull[i] = trigger[i];
            s.recentred = recentred, s.roomTurned = roomYaw;
            recentred = false, roomYaw = 0.0f;
            s.jumped = jumped, jumped = false;
            out = roofgun::Step(sit.seat, s);
            apart = out.apart, shift = out.shift;
            for (int i = 0; i < 2; ++i)
                lost += out.letGo[i], why = out.letGo[i] ? out.why[i] : why;
            if (front)
                tank.Mouse(now, out.counts[0], out.counts[1]);
            counts[0] += std::abs(out.counts[0]), counts[1] += std::abs(out.counts[1]);
        } else {
            seatPicture = false;
        }
        fired = roofgun::FireNow(sit, trigger);
    }
    void Frames(int n, float turnRate = 0.0f, float speed = 0.0f) {
        for (int i = 0; i < n; ++i)
            Frame(turnRate, speed);
    }
    // The torso turned in the room to an angle: head and hands round the head's middle (no neck: the head stays).
    void Swing(float to) {
        const float by = to - torso;
        torso = to;
        for (V3& h : hand) {
            const V3 d = h - (room + headOff);
            const V3 v = mountgun::Turn(by, {-d.x, d.y, -d.z});
            h = room + headOff + V3{-v.x, v.y, -v.z};
        }
    }
    // The room placed afresh under his head, facing where his torso does.
    void Recenter() {
        for (V3& h : hand) {
            const V3 d = h - (room + headOff);
            const V3 v = mountgun::Turn(-torso, {-d.x, d.y, -d.z});
            h = V3{-v.x, v.y, -v.z};
        }
        room = headOff = V3{};
        roomYaw = -torso;
        torso = 0.0f;
        recentred = true;
    }
    // Sat at the gun and settled: the seat, the picture, a second.
    void AtGun(int mount) {
        tank.mount = mount;
        tank.gunYaw = tank.yaw;
        Sit(roofgun::kMounts[mount].gun, roofgun::kMounts[mount].vehicle, 0x20000000u);
        for (V3& h : hand)
            h = room + V3{0.0f, -0.5f, 0.0f};
        Frames(72);
    }
    void TakeBoth() {
        for (int i = 0; i < 2; ++i)
            hand[i] = GripInRoom(i);
        Frame();
        squeezed[0] = squeezed[1] = true;
        Frame();
    }
    float GunYaw() const { return tank.gunYaw / kDeg; }
    float GunPitch() const { return tank.gunPitch / kDeg; }
};

inline float Apart(float aDeg, float bDeg) { return std::fabs(mountgun::Wrap((aDeg - bDeg) * kDeg)) / kDeg; }

}  // namespace roofsim
