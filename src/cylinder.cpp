#include "cylinder.h"

#include <algorithm>
#include <cmath>
#include <cstring>

#include "ammozone.h"
#include "mp412rows.h"
#include "taurus44rows.h"

namespace cylinder {

const Gun kTaurus44{
    {taurus44rows::kHinge[0], taurus44rows::kHinge[1]},
    taurus44rows::kOpen,
    {taurus44rows::kAxis[0], taurus44rows::kAxis[1]},
    taurus44rows::kRear,
    taurus44rows::kFront,
    taurus44rows::kRadius,
    taurus44rows::kMiddleZ,
    taurus44rows::kChambers,
    {taurus44rows::kRodTip[0], taurus44rows::kRodTip[1], taurus44rows::kRodTip[2]},
    taurus44rows::kRodTravel,
    taurus44rows::kRodEject,
    taurus44rows::kLoaderSeat,
    taurus44rows::kLoaderPush,
    // (Its middle on its own bone: its parked middle on the frame less its bone's rest, which is a move alone.)
    {taurus44rows::kLoaderParked[0] - taurus44rows::kLoaderRest[0], taurus44rows::kLoaderParked[1] - taurus44rows::kLoaderRest[1],
     taurus44rows::kLoaderParked[2] - taurus44rows::kLoaderRest[2]},
};
const Gun kMp412{
    {mp412rows::kHinge[0], mp412rows::kHinge[1]},
    mp412rows::kOpen,
    {mp412rows::kAxis[0], mp412rows::kAxis[1]},
    mp412rows::kRear,
    mp412rows::kFront,
    mp412rows::kRadius,
    mp412rows::kMiddleZ,
    mp412rows::kChambers,
    {0.0f, 0.0f, 0.0f},
    0.0f,
    0.0f,
    mp412rows::kLoaderSeat,
    mp412rows::kLoaderPush,
    {mp412rows::kLoaderMiddle[0], mp412rows::kLoaderMiddle[1], mp412rows::kLoaderMiddle[2]},
    true,
    {mp412rows::kWeight[0], mp412rows::kWeight[1]},
    mp412rows::kBarrelEnd,
    "MP412",
};
const float kHandInGlove[3] = {0.5363f, 1.0976f, 0.2092f};

namespace {

constexpr float kPi = 3.14159265f;
constexpr float kPress = 0.6f, kLetGo = 0.35f;  // a hand's grip or trigger: pressed past the first, let go under the second (shellload's)
constexpr float kOutFor = 0.2f;                 // s out of use before what the hand has falls
constexpr float kG = 9.81f;
// The crane (or a break's barrel) as a hinge: the cylinder's weight at its middle, its pivot's friction (angular accelerations about the hinge: under kStick it doesn't
// start, moving it's slowed by kSlide and kDrag times its speed): it starts falling open with the gun tipped some 30 degrees to its left, the
// cylinder out (its middle level with the hinge, beside it), as a pivot with a little drag does.
constexpr float kStick = 190.0f, kSlide = 120.0f, kDrag = 6.0f;  // rad/s^2, rad/s^2, 1/s
constexpr float kBounce = 0.15f;      // its speed kept, turned, at the stop out
constexpr float kAccelSmooth = 0.03f; // s: the gun's acceleration felt through this much smoothing (a controller's jitter is no flick)
constexpr float kMostAccel = 400.0f;  // m/s^2: more is a tracking jump, not a move
constexpr float kTakeReach = 0.045f;  // m: a squeeze this near the cylinder's middle takes the crane
constexpr float kTouch = 0.010f;      // m: a finger's or the hand's own thickness against the cylinder and the rod
constexpr float kRodReach = 0.022f;   // m: a touch this near the rod's line (across) pushes it
constexpr float kRodHome = 0.4f;      // m/s: its spring
constexpr float kOnCos = 0.94f;       // the loader's way within 20 degrees of the axis's
constexpr float kOnAcross = 0.012f, kOnShort = 0.03f;   // m: onto the axis within these of it and short of its seat
constexpr float kOffBack = 0.04f, kOffAcross = 0.03f;   // m: off it again
constexpr float kChamber = 60.0f * kPi / 180.0f;
constexpr float kMostSpeed = 40.0f;  // rad/s: the crane's swing at its fastest (a hard flick's)

void Compose(const float* a, const float* b, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = a[i * 4] * b[j] + a[i * 4 + 1] * b[4 + j] + a[i * 4 + 2] * b[8 + j];
        r[i * 4 + 3] = a[i * 4] * b[3] + a[i * 4 + 1] * b[7] + a[i * 4 + 2] * b[11] + a[i * 4 + 3];
    }
    std::memcpy(out, r, sizeof(r));
}
void InvertRigid(const float* m, float* out) {
    float r[12];
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j)
            r[i * 4 + j] = m[j * 4 + i];
        r[i * 4 + 3] = -(m[i] * m[3] + m[4 + i] * m[7] + m[8 + i] * m[11]);
    }
    std::memcpy(out, r, sizeof(r));
}
void Transform(const float* m, const float* p, float* out) {
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i * 4] * p[0] + m[i * 4 + 1] * p[1] + m[i * 4 + 2] * p[2] + m[i * 4 + 3];
    std::memcpy(out, r, sizeof(r));
}
void Rotate(const float* m, const float* v, float* out) {
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i * 4] * v[0] + m[i * 4 + 1] * v[1] + m[i * 4 + 2] * v[2];
    std::memcpy(out, r, sizeof(r));
}
void RotateBack(const float* m, const float* v, float* out) {  // by the rotation's transpose
    float r[3];
    for (int i = 0; i < 3; ++i)
        r[i] = m[i] * v[0] + m[4 + i] * v[1] + m[8 + i] * v[2];
    std::memcpy(out, r, sizeof(r));
}
void Mirror(const float* m, float* out) {
    std::memcpy(out, m, 12 * sizeof(float));
    out[1] = -out[1], out[2] = -out[2], out[3] = -out[3], out[4] = -out[4], out[8] = -out[8];
}
bool Finite(const float* v, int n) {
    for (int i = 0; i < n; ++i)
        if (!std::isfinite(v[i]))
            return false;
    return true;
}
// A turn about z through (cx cy) by -angle (the crane's way out), as a 3x4.
void TurnAbout(float cx, float cy, float angle, float* out) {
    const float c = std::cos(angle), s = std::sin(angle);
    // (x y) -> (c x + s y, -s x + c y) about the point
    const float m[12] = {c, s, 0.0f, cx - (c * cx + s * cy), -s, c, 0.0f, cy - (-s * cx + c * cy), 0.0f, 0.0f, 1.0f, 0.0f};
    std::memcpy(out, m, sizeof(m));
}
// ... and one about x through (y z), the muzzle down (a break's).
void TipAbout(float cy, float cz, float angle, float* out) {
    const float c = std::cos(angle), s = std::sin(angle);
    const float m[12] = {1.0f, 0.0f, 0.0f, 0.0f, 0.0f, c, -s, cy - (c * cy - s * cz), 0.0f, s, c, cz - (s * cy + c * cz)};
    std::memcpy(out, m, sizeof(m));
}
void FromNeck(const Frame& f, const float* gripRoom, float* out) {
    const float forward[3] = {-std::sin(f.yaw), 0.0f, -std::cos(f.yaw)};
    const float right[3] = {std::cos(f.yaw), 0.0f, -std::sin(f.yaw)};
    const float d[3] = {gripRoom[0] - f.neck[0], gripRoom[1] - f.neck[1], gripRoom[2] - f.neck[2]};
    out[0] = d[0] * right[0] + d[2] * right[2];
    out[1] = d[1];
    out[2] = d[0] * forward[0] + d[2] * forward[2];
}

struct Hand {
    bool pressed = false, known = false;
};

struct State {
    float swing = 0.0f, speed = 0.0f;  // the crane: radians out, rad/s
    float spin = 0.0f;
    float rod = 0.0f;
    bool latched = true;
    int cases = 0;
    int lastLoaded = -1;
    const Gun* lastGun = nullptr;
    bool away = false;    // no revolver in hand the frames before
    float settle = 0.0f;  // s left after a change of gun in which the count may still be the last gun's: a drop then is no shot
    bool ejectedThisOpen = false;
    bool filled = false;  // this open's speedloader has let its rounds go
    bool wasOut = false;
    // The gun's frame in the room, the last frames: the cylinder's middle's place, to feel its acceleration.
    bool havePrev = false, havePrev2 = false;
    float prev[3] = {}, prev2[3] = {}, prevDt = 0.0f;
    float accel[3] = {};  // smoothed, the room's
    // The crane in the hand.
    int craneBy = -1;
    float craneGrabAngle = 0.0f, craneGrabSwing = 0.0f;
    // The loader.
    Loader loader = Loader::kNone;
    bool loaderFull = false;
    float loaderZ = 0.0f;  // on the cylinder: its middle's z on the frame
    float lastLoaderView[12] = {};
    float lastLoaderRoom[3] = {}, loaderVelocity[3] = {};
    bool haveLastLoader = false;
    float outOfUse = 0.0f;
    Hand hands[2];
};
State g;
float g_inGlove[2][12];
const float (*g_fingers)[12] = nullptr;
bool g_haveHold = false;

// The angle of a point about the hinge (radians, less the further out), on the frame.
float AngleAbout(const Gun& gun, const float* p) {
    if (gun.breaks)
        return -std::atan2(p[2] - gun.hinge[1], p[1] - gun.hinge[0]);
    return std::atan2(p[1] - gun.hinge[1], p[0] - gun.hinge[0]);
}

}  // namespace

void CraneMove(const Gun& gun, float swing, float* out) {
    if (gun.breaks)
        TipAbout(gun.hinge[0], gun.hinge[1], swing, out);
    else
        TurnAbout(gun.hinge[0], gun.hinge[1], swing, out);
}

void CylinderMove(const Gun& gun, float swing, float spin, float* out) {
    float crane[12], own[12];
    CraneMove(gun, swing, crane);
    TurnAbout(gun.axis[0], gun.axis[1], spin, own);
    Compose(crane, own, out);
}

void RodMove(const Gun& gun, float swing, float rod, float* out) {
    float crane[12];
    CraneMove(gun, swing, crane);
    const float back[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, -rod};
    Compose(crane, back, out);
}

void PlaceAt(const Gun& gun, float swing, const float* home, float* out) {
    float crane[12];
    CraneMove(gun, swing, crane);
    Transform(crane, home, out);
}

void WayOut(const Gun& gun, float z, float* out) {
    if (gun.breaks)
        out[0] = 0.0f, out[1] = -(z - gun.hinge[1]), out[2] = gun.axis[1] - gun.hinge[0];
    else
        out[0] = gun.axis[1] - gun.hinge[1], out[1] = -(gun.axis[0] - gun.hinge[0]), out[2] = 0.0f;
}

void AxisAt(const Gun& gun, float swing, float* xy) {
    float crane[12];
    CraneMove(gun, swing, crane);
    const float home[3] = {gun.axis[0], gun.axis[1], 0.0f};
    float at[3];
    Transform(crane, home, at);
    xy[0] = at[0], xy[1] = at[1];
}

void LoaderOnAxis(const Gun& gun, float swing, float z, float* out) {
    float crane[12];
    CraneMove(gun, swing, crane);
    const float home[3] = {gun.axis[0], gun.axis[1], z};
    float target[3];
    Transform(crane, home, target);
    float turned[3];
    Rotate(crane, gun.loaderMiddle, turned);
    std::memcpy(out, crane, sizeof(float) * 12);
    out[3] = target[0] - turned[0], out[7] = target[1] - turned[1], out[11] = target[2] - turned[2];
}

void GloveFor(int side, const float* loaderView, float* glove) {
    float inverse[12];
    InvertRigid(g_inGlove[side & 1], inverse);
    Compose(loaderView, inverse, glove);
}

void SetHold(const float* loaderInGlove, const float (*fingers)[12]) {
    std::memcpy(g_inGlove[0], loaderInGlove, sizeof(g_inGlove[0]));
    Mirror(g_inGlove[0], g_inGlove[1]);
    g_fingers = fingers;
    g_haveHold = true;
}

void Clear() {
    const float (*fingers)[12] = g_fingers;
    const Gun* gun = g.lastGun;
    g = State{};
    g_fingers = fingers;
    g.lastGun = gun;
}

bool Holding() {
    return g.loader == Loader::kInHand || g.loader == Loader::kOnCylinder || g.craneBy >= 0;
}

Result Update(const Frame& f) {
    Result r;
    const Gun* gun = f.gun;
    if (!gun || !g_haveHold) {
        g.away = true;
        r.state = "no gun";
        return r;
    }
    const float dt = std::clamp(f.dt, 0.0f, 0.1f);
    const int work = f.gunHand == 0 ? 1 : 0;
    r.side = work;
    // ---- Out of use ----
    if (!f.active || f.gameReload) {
        g.outOfUse += dt;
        if (f.gameReload) {
            // (The game's own reload: its own cylinder, home and full after it, no cases.)
            g.swing = 0.0f, g.speed = 0.0f, g.rod = 0.0f, g.latched = true, g.cases = 0, g.craneBy = -1, g.ejectedThisOpen = false, g.filled = false;
            g.lastLoaded = f.loaded;
        }
        if (g.outOfUse >= kOutFor && g.loader != Loader::kNone) {
            r.letGo = g.haveLastLoader;
            std::memcpy(r.dropView, g.lastLoaderView, sizeof(r.dropView));
            std::memcpy(r.dropVelocityRoom, g.loaderVelocity, sizeof(r.dropVelocityRoom));
            g.loader = Loader::kNone;
            g.loaderFull = false;
        }
        g.havePrev = g.havePrev2 = false;
        g.hands[0].known = g.hands[1].known = false;
        r.swing = g.swing, r.spin = g.spin, r.rod = g.rod, r.latched = g.latched, r.cases = g.cases;
        r.state = f.gameReload ? "the game's own reload" : "out of use";
        return r;
    }
    g.outOfUse = 0.0f;
    r.active = true;
    // ---- The count: shots turn the cylinder and leave cases ----
    if (gun != g.lastGun || g.away)  // (or the same one back after another gun)
        g.settle = g.lastGun ? 0.5f : 0.0f, g.lastGun = gun, g.away = false;
    g.settle = std::fmax(g.settle - dt, 0.0f);
    if (g.lastLoaded >= 0 && f.loaded < g.lastLoaded && g.latched && g.settle <= 0.0f) {
        const int shots = g.lastLoaded - f.loaded;
        g.cases = std::min(g.cases + shots, gun->chambers);
        g.spin = std::fmod(g.spin + shots * kChamber, 2.0f * kPi);
    }
    g.lastLoaded = f.loaded;
    // ---- The hands ----
    bool fresh[2] = {false, false}, letGo[2] = {false, false};
    for (int s = 0; s < 2; ++s) {
        const HandIn& in = f.hand[s];
        Hand& h = g.hands[s];
        const float most = std::max(in.squeeze, in.trigger);
        const bool tracked = in.tracked && Finite(in.glove, 12) && Finite(in.gripRoom, 3);
        if (!tracked) {
            h.known = false;
            continue;
        }
        const bool was = h.pressed;
        h.pressed = was ? most > kLetGo : most > kPress;
        if (h.known) {
            fresh[s] = h.pressed && !was;
            letGo[s] = !h.pressed && was;
        }
        h.known = true;
    }
    float toGun[12];
    InvertRigid(f.gunPose, toGun);
    const bool gunOk = f.gunTracked && Finite(f.gunPose, 12);
    const HandIn& in = f.hand[work];
    const bool workTracked = in.tracked && Finite(in.glove, 12);
    // The hand at work's touches on the frame.
    float touchOn[4][3];
    int touches = 0;
    if (gunOk && workTracked) {
        for (int i = 0; i < std::min(in.touches, 4); ++i)
            if (Finite(in.touch[i], 3))
                Transform(toGun, in.touch[i], touchOn[touches++]);
        if (!touches) {
            float middle[3];
            float bind[3] = {work == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
            Transform(in.glove, bind, middle);
            Transform(toGun, middle, touchOn[touches++]);
        }
    }
    float handOn[3] = {};  // the hand's middle on the frame
    if (gunOk && workTracked) {
        float middle[3];
        const float bind[3] = {work == 1 ? -kHandInGlove[0] : kHandInGlove[0], kHandInGlove[1], kHandInGlove[2]};
        Transform(in.glove, bind, middle);
        Transform(toGun, middle, handOn);
    }
    // ---- The latch ----
    const bool home = g.swing <= 1e-4f;
    if (home && g.latched && f.releaseHeld) {
        g.latched = false;
        r.released = true;
    } else if (home && !g.latched && !f.releaseHeld && g.craneBy < 0 && std::fabs(g.speed) < 1e-3f && !g.wasOut) {
        g.latched = true;  // (the release let go of with the cylinder never out: it latches again)
    }
    // What swings, about its middle, home on the frame: the cylinder's; a break's barrel too.
    const float swingMiddle[3] = {gun->axis[0], gun->breaks ? gun->weight[0] : gun->axis[1], gun->breaks ? gun->weight[1] : gun->middleZ};
    // ---- The gun's own moves felt at that middle (the room's) ----
    float roomPose[12];
    Compose(f.headPose, f.gunPose, roomPose);
    float middleHome[3];
    {
        float m[3];
        PlaceAt(*gun, g.swing, swingMiddle, m);
        Transform(roomPose, m, middleHome);
    }
    if (gunOk && Finite(roomPose, 12) && dt > 1e-4f) {
        if (g.havePrev && g.havePrev2 && g.prevDt > 1e-4f) {
            float a[3];
            bool sane = true;
            for (int i = 0; i < 3; ++i) {
                const float v1 = (middleHome[i] - g.prev[i]) / dt, v0 = (g.prev[i] - g.prev2[i]) / g.prevDt;
                a[i] = (v1 - v0) / (0.5f * (dt + g.prevDt));
                sane = sane && std::isfinite(a[i]) && std::fabs(a[i]) < kMostAccel;
            }
            const float k = std::min(dt / kAccelSmooth, 1.0f);
            for (int i = 0; i < 3 && sane; ++i)
                g.accel[i] += (a[i] - g.accel[i]) * k;
        }
        std::memcpy(g.prev2, g.prev, sizeof(g.prev2));
        std::memcpy(g.prev, middleHome, sizeof(g.prev));
        g.havePrev2 = g.havePrev;
        g.havePrev = true;
        g.prevDt = dt;
    }
    // ---- The crane ----
    const float swingWas = g.swing;
    if (!g.latched && gunOk) {
        // In the hand: a squeeze on the cylinder takes it; it turns about the hinge with the hand.
        if (g.craneBy < 0 && fresh[work] && workTracked && !in.busy && g.loader == Loader::kNone) {
            // (By the cylinder's middle; a break's anywhere from the cylinder's rear to the barrel's end.)
            float crane[12], back[12], home[3];
            CraneMove(*gun, g.swing, crane);
            InvertRigid(crane, back);
            Transform(back, handOn, home);
            const float at = gun->breaks ? std::clamp(home[2], gun->rear, gun->barrelEnd) : gun->middleZ;
            const float d[3] = {home[0] - gun->axis[0], home[1] - gun->axis[1], home[2] - at};
            if (std::sqrt(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]) < kTakeReach) {
                g.craneBy = work;
                g.craneGrabAngle = AngleAbout(*gun, handOn);
                g.craneGrabSwing = g.swing;
                r.spentSqueeze = true;
            }
        }
        if (g.craneBy >= 0 && (letGo[g.craneBy] || !f.hand[g.craneBy].tracked)) {
            g.craneBy = -1;
        }
        if (g.craneBy >= 0) {
            float da = AngleAbout(*gun, handOn) - g.craneGrabAngle;
            while (da > kPi)
                da -= 2.0f * kPi;
            while (da < -kPi)
                da += 2.0f * kPi;
            const float want = std::clamp(g.craneGrabSwing - da, 0.0f, gun->open);  // (out is about -z)
            g.speed = dt > 1e-4f ? (want - g.swing) / dt : 0.0f;
            g.swing = want;
        } else {
            // Free: a hinge. The force per kilogram the cylinder feels on the frame: gravity less the frame's own acceleration there.
            const float gRoom[3] = {0.0f, -kG, 0.0f};
            const float feltRoom[3] = {gRoom[0] - g.accel[0], gRoom[1] - g.accel[1], gRoom[2] - g.accel[2]};
            float felt[3];
            RotateBack(roomPose, feltRoom, felt);
            // Along the middle's way out, over its arm: a crane's about -z, a break's about +x.
            float at[3];
            PlaceAt(*gun, g.swing, swingMiddle, at);
            const float ra = gun->breaks ? at[1] - gun->hinge[0] : at[0] - gun->hinge[0], rb = gun->breaks ? at[2] - gun->hinge[1] : at[1] - gun->hinge[1];
            const float r2 = std::max(ra * ra + rb * rb, 1e-6f);
            const float push = gun->breaks ? (ra * felt[2] - rb * felt[1]) / r2 : -(ra * felt[1] - rb * felt[0]) / r2;
            float accel = push - kDrag * g.speed;
            if (std::fabs(g.speed) < 1e-3f) {
                if (std::fabs(push) < kStick)
                    accel = 0.0f, g.speed = 0.0f;
                else
                    accel -= std::copysign(kSlide, push);
            } else {
                accel -= std::copysign(kSlide, g.speed);
            }
            g.speed = std::clamp(g.speed + accel * dt, -kMostSpeed, kMostSpeed);
            g.swing += g.speed * dt;
            // Pushed by the hand at work (not taking it): the cylinder moves away from what would go into it.
            if (workTracked && g.loader == Loader::kNone) {
                for (int t = 0; t < touches; ++t) {
                    float crane[12], back[12], p[3];  // (the touch where it would be with the cylinder home)
                    CraneMove(*gun, g.swing, crane);
                    InvertRigid(crane, back);
                    Transform(back, touchOn[t], p);
                    if (p[2] < gun->rear - kTouch || p[2] > (gun->breaks ? gun->barrelEnd : gun->front) + kTouch)
                        continue;
                    const float dx = gun->axis[0] - p[0], dy = gun->axis[1] - p[1], dist = std::sqrt(dx * dx + dy * dy);
                    const float depth = gun->radius + kTouch - dist;
                    if (depth <= 0.0f || dist < 1e-5f)
                        continue;
                    const float nx = dx / dist, ny = dy / dist;
                    float way[3];
                    WayOut(*gun, p[2], way);
                    const float along = nx * way[0] + ny * way[1];  // its way per radian out, along the push
                    if (std::fabs(along) < 0.3f * std::sqrt(way[0] * way[0] + way[1] * way[1] + way[2] * way[2]))
                        continue;  // (pushed towards the hinge: it doesn't turn)
                    const float move = std::clamp(depth / along, -0.3f, 0.3f);
                    g.swing += move;
                    if (dt > 1e-4f)
                        g.speed = std::copysign(std::min(std::max(std::fabs(g.speed), std::fabs(move) / dt), kMostSpeed), move);
                }
            }
            if (g.swing >= gun->open) {
                g.swing = gun->open;
                if (g.speed > 0.0f)
                    g.speed = -g.speed * kBounce;
            }
        }
        if (g.swing <= 0.0f) {
            g.swing = 0.0f;
            const bool cameHome = swingWas > 1e-4f;
            if (g.speed < 0.0f)
                g.speed = 0.0f;
            if ((cameHome || g.wasOut) && !f.releaseHeld && g.craneBy < 0) {
                g.latched = true;
                g.wasOut = false;
                r.closed = true;
                g.filled = false;
                if (gun->breaks)
                    g.ejectedThisOpen = false;
            }
        }
    }
    if (g.swing > 0.05f)
        g.wasOut = true;
    if (g.swing >= gun->open - 1e-4f && swingWas < gun->open - 1e-4f)
        r.swungOut = true;
    const bool open = g.swing >= 0.8f * gun->open;
    // ---- The ejector rod ----
    float pushedTo = 0.0f;
    if (!gun->breaks && open && workTracked && gunOk && g.loader == Loader::kNone && g.craneBy < 0) {
        float crane[12], tip[3];
        CraneMove(*gun, g.swing, crane);
        Transform(crane, gun->rodTip, tip);
        for (int t = 0; t < touches; ++t) {
            const float* p = touchOn[t];
            const float across = std::hypot(p[0] - tip[0], p[1] - tip[1]);
            const float back = tip[2] - p[2] + kTouch * 0.5f;  // (the rod's tip at where it is drawn)
            if (across < kRodReach && back > -0.03f && back < gun->rodTravel + 0.01f)
                pushedTo = std::max(pushedTo, std::clamp(back, 0.0f, gun->rodTravel));
        }
    }
    g.rod = pushedTo > g.rod ? pushedTo : std::max(pushedTo, g.rod - kRodHome * dt);
    // (A break's extractor throws them as it opens.)
    if (open && (gun->breaks || g.rod >= gun->rodEject) && !g.ejectedThisOpen) {
        g.ejectedThisOpen = true;
        g.filled = false;
        if (f.loaded > 0 || g.cases > 0) {
            r.ejected = true;
            r.ejectedLive = f.loaded;
            r.ejectedCases = g.cases;
        }
        g.cases = 0;
    }
    // ---- The speedloader ----
    float loaderView[12] = {};
    bool haveLoaderView = false;
    const bool empty = f.loaded <= 0 && g.cases <= 0;
    if (g.loader == Loader::kNone && fresh[work] && !r.spentSqueeze && workTracked && !in.busy && g.craneBy < 0) {
        float fromNeck[3];
        FromNeck(f, in.gripRoom, fromNeck);
        const bool atBelly = f.haveBody && (in.forceBelly || ammozone::Inside(fromNeck));
        if (atBelly) {
            r.squeezed = true;
            if (f.spare <= 0) {
                r.note = "no rounds left";
            } else if (!empty) {
                r.note = f.loaded > 0 ? "rounds still in the cylinder (eject them first)" : "cases still in the cylinder (eject them first)";
            } else {
                g.loader = Loader::kInHand;
                g.loaderFull = true;
                r.took = true;
                r.spentSqueeze = true;
                r.squeezed = false;
            }
        }
    }
    if (g.loader != Loader::kNone && workTracked) {
        // Where the hand has it.
        Compose(in.glove, g_inGlove[work], loaderView);
        haveLoaderView = true;
        if (letGo[work]) {
            float fromNeck[3];
            FromNeck(f, in.gripRoom, fromNeck);
            const bool atBelly = f.haveBody && (in.forceBelly || ammozone::Inside(fromNeck, ammozone::kPutBackMore));
            if (atBelly) {
                r.putBack = true;
            } else {
                r.letGo = true;
                std::memcpy(r.dropView, loaderView, sizeof(r.dropView));
                std::memcpy(r.dropVelocityRoom, g.loaderVelocity, sizeof(r.dropVelocityRoom));
            }
            if (g.loader == Loader::kOnCylinder)
                r.offCylinder = true;
            g.loader = Loader::kNone;
            g.loaderFull = false;
            haveLoaderView = false;
        }
    }
    if (g.loader != Loader::kNone && haveLoaderView && gunOk) {
        float onGun[12];
        Compose(toGun, loaderView, onGun);
        // (Where it would be with the cylinder home: its line along the gun's z then.)
        float crane[12], back[12], onHome[12];
        CraneMove(*gun, g.swing, crane);
        InvertRigid(crane, back);
        Compose(back, onGun, onHome);
        float middle[3], way[3];
        Transform(onHome, gun->loaderMiddle, middle);
        const float z[3] = {0.0f, 0.0f, 1.0f};
        Rotate(onHome, z, way);
        const float across = std::hypot(middle[0] - gun->axis[0], middle[1] - gun->axis[1]);
        const float seat = gun->middleZ - gun->loaderSeat;
        if (g.loader == Loader::kInHand) {
            if (open && g.loaderFull && empty && way[2] > kOnCos && across < kOnAcross && middle[2] > seat - kOnShort && middle[2] < seat + gun->loaderPush) {
                g.loader = Loader::kOnCylinder;
                g.loaderZ = std::min(middle[2], seat);
                r.onCylinder = true;
            }
        } else {
            if (!open || across > kOffAcross || middle[2] < seat - kOffBack) {
                g.loader = Loader::kInHand;
                r.offCylinder = true;
            } else {
                g.loaderZ = std::clamp(middle[2], seat - kOffBack, seat + gun->loaderPush);
                if (g.loaderFull && g.loaderZ >= seat + 0.8f * gun->loaderPush) {
                    g.loaderFull = false;
                    r.loaded = true;
                    r.loadedRounds = std::min(f.spare, gun->chambers);
                    g.filled = true;
                    if (!gun->breaks)
                        g.ejectedThisOpen = false;  // (a break's: only once it has been shut, or it'd throw these out again)
                }
            }
        }
    }
    // ---- What the hand and the drawing get ----
    if (g.loader == Loader::kOnCylinder) {
        LoaderOnAxis(*gun, g.swing, g.loaderZ, r.loaderOnGun);
        float view[12];
        Compose(f.gunPose, r.loaderOnGun, view);
        std::memcpy(r.loaderView, view, sizeof(view));
        float glove[12];
        GloveFor(work, view, glove);
        Compose(toGun, glove, r.gloveOnGun);
        r.gloveBlend = 1.0f;
    } else if (g.loader == Loader::kInHand && haveLoaderView) {
        std::memcpy(r.loaderInGlove, g_inGlove[work], sizeof(r.loaderInGlove));
        std::memcpy(r.loaderView, loaderView, sizeof(r.loaderView));
    }
    if (g.loader != Loader::kNone) {
        r.fingers = g_fingers;
        r.fingersShare = 1.0f;
        // Its speed in the room, for a fall.
        float room[3];
        const float* m = r.loaderView;
        const float at[3] = {m[3], m[7], m[11]};
        Transform(f.headPose, at, room);
        if (g.haveLastLoader && dt > 1e-4f)
            for (int i = 0; i < 3; ++i) {
                const float v = (room[i] - g.lastLoaderRoom[i]) / dt;
                g.loaderVelocity[i] = std::clamp(v, -3.0f, 3.0f);
            }
        std::memcpy(g.lastLoaderRoom, room, sizeof(room));
        std::memcpy(g.lastLoaderView, r.loaderView, sizeof(g.lastLoaderView));
        g.haveLastLoader = true;
    } else {
        g.haveLastLoader = false;
    }
    r.loader = g.loader;
    r.loaderFull = g.loaderFull;
    r.chambersFull = g.swing > 0.0f && (g.filled || (!g.ejectedThisOpen && (f.loaded > 0 || g.cases > 0)));
    r.holding = Holding();
    r.swing = g.swing;
    r.spin = g.spin;
    r.rod = g.rod;
    r.latched = g.latched;
    r.outOfBattery = !g.latched;
    r.cases = g.cases;
    r.state = g.latched ? "latched" : g.swing <= 1e-4f ? "released" : open ? "open" : "swinging";
    return r;
}

}  // namespace cylinder
