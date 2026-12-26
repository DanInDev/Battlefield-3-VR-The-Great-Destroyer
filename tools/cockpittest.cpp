// src/cockpit.h's rules, with no game: the seat told from the vehicle's name, the ride, the wheel, bars, stick and lever, and what goes to the game's pad.
#include <cstdio>
#include <cstring>

#include "../src/cockpit.h"
#include "../src/viewturn.h"

using namespace cockpit;

namespace {
int g_failed = 0;
void Check(bool ok, const char* what) {
    std::printf("%s  %s\n", ok ? "PASS" : "FAIL", what);
    g_failed += ok ? 0 : 1;
}
bool Near(float a, float b, float by = 0.01f) { return std::fabs(a - b) <= by; }
Q Turned(V axis, float angle) {
    const float s = std::sin(angle / 2);
    return {axis.x * s, axis.y * s, axis.z * s, std::cos(angle / 2)};
}
constexpr float kDt = 1.0f / 72.0f;

// A hand on a raked wheel's rim, at an angle (0 the right, 90 degrees the top).
V Rim(const WheelConfig& c, V centre, float angle, float radius = 0.19f) {
    const float r = radius * std::cos(angle), u = radius * std::sin(angle);
    return centre + V{r, u * std::cos(c.rake), -u * std::sin(c.rake)};
}

struct Rig {
    State state;
    Input in;
    Kind kind;
    explicit Rig(Kind k) : kind(k) {
        in.dt = kDt;
        for (Hand& h : in.hand)
            h.tracked = true;
        in.hand[0].at = {-0.6f, -1.2f, 0.3f}, in.hand[1].at = {0.6f, -1.2f, 0.3f};
        Go();
    }
    Out Go(int frames = 1) {
        Out o;
        for (int i = 0; i < frames; ++i)
            o = Step(state, kind, in);
        return o;
    }
};

void Seats() {
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 0, true) == Kind::kCar, "1 the Growler as the log named it: a wheel");
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 1, true) == Kind::kNone, "2 its other seats: no cockpit");
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 0, false) == Kind::kNone, "3 a seat with his own gun: no cockpit");
    Check(KindOf("Vehicles/AH1Z/AH1Z", 0, true) == Kind::kHelicopter && KindOf("Vehicles/Mi28/Mi28", 0, true) == Kind::kHelicopter, "4 the helicopters");
    Check(KindOf("Su-35BM Flanker-E", 0, true) == Kind::kJet && KindOf("F16", 0, true) == Kind::kJet, "5 the jets");
    Check(KindOf("Vehicles/M1A2/M1Abrams", 0, true) == Kind::kTracked && KindOf("Vehicles/LAV25/LAV_AD", 0, true) == Kind::kTracked &&
              KindOf("T90", 0, true) == Kind::kTracked, "6 the armour");
    Check(KindOf("Vehicles/TOW2/TOW2", 0, true) == Kind::kNone && KindOf("Kornet", 0, true) == Kind::kNone &&
              KindOf("Vehicles/Pantsir/Pantsir-S1", 0, true) == Kind::kNone && KindOf("Vehicles/Centurion_C-RAM/Centurion_C-RAM", 0, true) == Kind::kNone,
          "7 what stands still: no cockpit");
    Check(KindOf("vehicles/something_new", 0, true) == Kind::kNone && KindOf(nullptr, 0, true) == Kind::kNone, "8 a name not known, or none: as before");
    Check(Rides(Kind::kTracked) && !Rides(Kind::kNone) && Rides(Kind::kJet), "9 an armoured driver rides in the turret, no cockpit rides nothing");
}

void Riding() {
    Ride r;
    Check(!StepRide(r, true, false, 0.5f, {1, 2, 3}, false) && !r.on, "10 the head not tracked: not taken yet");
    Check(StepRide(r, true, false, 0.5f, {1, 2, 3}, true) && r.on, "11 taken at the first tracked frame");
    Check(!StepRide(r, true, false, 1.5f, {4, 4, 4}, true) && Near(r.yaw, 0.5f), "12 kept as the head turns");
    Check(StepRide(r, true, true, 1.5f, {4, 4, 4}, true) && Near(r.yaw, 1.5f), "13 taken again at a recenter");
    r = {};
    StepRide(r, true, false, 90 * kDeg, {0, 0, 0}, true);  // faced the room's left (-x)
    const V ahead = ToSeat(r, V{-1, 0, 0});
    Check(Near(ahead.x, 0) && Near(ahead.z, -1), "14 what he faced as he sat down is the seat's ahead");
    // The game's rows are right, up, back. Here an upright vehicle facing -z of a right-handed world, then upside down.
    const float upright[12] = {1, 0, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0}, over[12] = {-1, 0, 0, 0, 0, -1, 0, 0, 0, 0, 1, 0};
    float w[3];
    LeanWorld(upright, {0.1f, 0.2f, -0.3f}, w);
    Check(Near(w[0], 0.1f) && Near(w[1], 0.2f) && Near(w[2], -0.3f), "15 a lean in an upright vehicle");
    LeanWorld(over, {0.1f, 0.2f, -0.3f}, w);
    Check(Near(w[0], -0.1f) && Near(w[1], -0.2f) && Near(w[2], -0.3f), "16 upside down the lean goes with the cabin");
    LeanWorld(upright, {0, 3, 0}, w);
    Check(Near(w[1], kLeanMost), "17 no further than the cabin");
    LeanWorld(upright, {NAN, 0, 0}, w);
    Check(w[0] == 0 && w[1] == 0 && w[2] == 0, "18 a place that is no number moves nothing");
    StepRide(r, false, false, 0, {}, true);
    Check(!r.on, "19 gone as he gets out");
}

// The picture itself (viewturn::Turn with a ride): the vehicle's rows whole, the head on them.
void Picture() {
    // Banked 40 degrees and nose up 20, facing somewhere: rows from a quaternion, as right, up, back.
    const Q body = Mul(Turned({0, 1, 0}, 1.1f), Mul(Turned({1, 0, 0}, 20 * kDeg), Turned({0, 0, 1}, 40 * kDeg)));
    float m[16] = {};
    auto put = [&](float* to, Q q) {
        const V a = Rotate(q, {1, 0, 0}), b = Rotate(q, {0, 1, 0}), c = Rotate(q, {0, 0, 1});
        const V rows[3] = {a, b, c};
        for (int i = 0; i < 3; ++i)
            to[4 * i] = rows[i].x, to[4 * i + 1] = rows[i].y, to[4 * i + 2] = rows[i].z, to[4 * i + 3] = 0;
    };
    auto same = [](const float* a, const float* b) {
        for (int i = 0; i < 12; ++i)
            if (std::fabs(a[i] - b[i]) > 1e-3f)
                return false;
        return true;
    };
    float want[16] = {};
    camera::ViewTurn turn{};
    turn.ride = true, turn.rideYaw = 0.7f, turn.controllerYaw = -2.0f;
    viewturn::Level level{};
    const Q faced = YawTurn(0.7f);
    turn.head[0] = faced.x, turn.head[1] = faced.y, turn.head[2] = faced.z, turn.head[3] = faced.w;
    put(m, body), put(want, body);
    float taken = viewturn::Turn(m, turn, false, 1, false, level);
    Check(same(m, want), "20 facing as he sat down: the vehicle's own camera, its bank and climb whole");
    Check(Near(taken, 0.7f), "21 the yaw taken out is the seat's, not the hand's");
    const Q look = Mul(Turned({0, 1, 0}, 0.5f), Turned({1, 0, 0}, -0.3f));
    const Q head = Mul(faced, look);
    turn.head[0] = head.x, turn.head[1] = head.y, turn.head[2] = head.z, turn.head[3] = head.w;
    put(m, body), put(want, Mul(body, look));
    viewturn::Turn(m, turn, false, 1, false, level);
    Check(same(m, want), "22 a look aside and down is made in the cabin's axes");
    put(m, body), m[3] = 0.5f, m[7] = -0.2f, m[11] = 0.9f;
    viewturn::Turn(m, turn, true, 1, false, level);
    m[3] = m[7] = m[11] = 0;
    Check(same(m, want), "23 a camera with its w lanes filled the same: not made level");
}

void SeatRows() {
    // The game's own camera (the cabin is placed from it): the head alone put on it, its climb left in.
    camera::ViewTurn sits{};
    sits.head[3] = 1.0f, sits.ride = true;
    float climbing[16] = {-1, 0, 0, 0, 0, std::cos(0.3f), std::sin(0.3f), 0, 0, std::sin(0.3f), -std::cos(0.3f), 0, 0, 0, 0, 1}, put[4];
    viewturn::LocalOf(climbing, sits, put);
    Check(Near(put[0], 0) && Near(put[1], 0) && Near(put[2], 0) && Near(std::fabs(put[3]), 1), "27 a climbing seat, the head straight: its camera left as it is");
    sits.ride = false;
    viewturn::LocalOf(climbing, sits, put);
    Check(std::fabs(put[0]) > 0.1f, "27a on foot the pitch is taken out, as ever");
    // The mod's own rows told from the vehicle's: right, up, back.
    const auto rows = [](float yaw, float pitch, float* m) {
        const V right = Rotate(YawTurn(yaw), {1, 0, 0}), up = Rotate(Mul(YawTurn(yaw), Q{std::sin(pitch / 2), 0, 0, std::cos(pitch / 2)}), {0, 1, 0}),
                back = Rotate(Mul(YawTurn(yaw), Q{std::sin(pitch / 2), 0, 0, std::cos(pitch / 2)}), {0, 0, 1});
        const V all[3] = {right, up, back};
        for (int i = 0; i < 3; ++i)
            m[3 * i] = all[i].x, m[3 * i + 1] = all[i].y, m[3 * i + 2] = all[i].z;
    };
    float left[9], again[9], lifted[9], barely[9];
    rows(0.7f, 0, left), rows(0.7f, 0, again), rows(0.7f, 5 * kDeg, lifted), rows(0.7f, 0.02f * kDeg, barely);
    Check(RowsLeft(again, left), "28 the rows the mod left: not the vehicle's");
    Check(!RowsLeft(lifted, left), "29 the same heading, the nose lifted: the vehicle's own, the picture goes with it");
    Check(!RowsLeft(barely, left), "29a ... from the first fiftieth of a degree");
}

void Wheels() {
    const WheelConfig c;
    Rig rig(Kind::kCar);
    auto hold = [&](float angle) {
        rig.in.hand[0].at = Rim(c, c.centre, kPi + angle), rig.in.hand[1].at = Rim(c, c.centre, angle);
    };
    Out o = rig.Go();
    Check(o.on && o.leftX == 0 && o.leftY == 0 && !o.fire && !o.look, "30 hands off: straight, the trigger not the gun's, the right stick left out");
    hold(0);
    rig.in.hand[0].squeeze = rig.in.hand[1].squeeze = 1;
    o = rig.Go();
    Check(o.took[0] && o.took[1] && o.leftX == 0, "31 both hands on the rim: a click in each, no steer yet");
    for (int i = 1; i <= 45; ++i)
        hold(-i * kDeg), o = rig.Go();
    Check(Near(o.leftX, 45.0f / 135.0f), "32 turned 45 degrees right: a third of the lock, to the right");
    for (int i = 45; i >= -90; --i)
        hold(-i * kDeg), o = rig.Go();
    Check(Near(o.leftX, -90.0f / 135.0f), "33 and 90 left");
    rig.in.hand[1].squeeze = 0, o = rig.Go();
    Check(o.left[1] && !o.left[0] && Near(o.leftX, -90.0f / 135.0f), "34 one hand let go: the wheel stays in the other");
    for (int i = 90; i >= 0; --i)
        rig.in.hand[0].at = Rim(c, c.centre, kPi + i * kDeg), o = rig.Go();
    Check(Near(o.leftX, 0), "35 back to straight with the left hand alone");
    // Hand over hand: 60 degrees, the hand put back, 60 more.
    for (int turnNo = 0; turnNo < 2; ++turnNo) {
        rig.in.hand[1].at = Rim(c, c.centre, 60 * kDeg), rig.in.hand[1].squeeze = 1;
        rig.in.hand[0].squeeze = turnNo ? 1.0f : 0.0f;
        o = rig.Go();
        rig.in.hand[0].squeeze = 0;
        o = rig.Go();
        for (int i = 59; i >= 0; --i)
            rig.in.hand[1].at = Rim(c, rig.state.wheel.centre, i * kDeg), o = rig.Go();
        if (!turnNo) {
            rig.in.hand[0].at = Rim(c, c.centre, kPi), rig.in.hand[0].squeeze = 1, rig.Go();
            rig.in.hand[1].squeeze = 0, rig.Go();
        }
    }
    Check(o.leftX > 0.80f && o.leftX <= 1.0f, "36 hand over hand adds up");
    rig.in.hand[0].squeeze = rig.in.hand[1].squeeze = 0;
    o = rig.Go(15);
    Check(o.leftX > 0.0f && o.leftX < 0.8f, "37 let go: on its way back");
    o = rig.Go(30);
    Check(o.leftX == 0.0f, "38 and straight within the second");
    rig.in.hand[1].at = {0.5f, -0.9f, 0.2f}, rig.in.hand[1].squeeze = 1;
    o = rig.Go();
    rig.in.hand[1].at = Rim(c, c.centre, 0);
    o = rig.Go();
    Check(!o.took[1], "39 a fist closed elsewhere and brought to the wheel doesn't take it");
    rig.in.hand[1].squeeze = 0, rig.in.trigger[1] = 1, rig.in.leftX = 0.8f;
    o = rig.Go();
    Check(Near(o.leftY, 1) && o.leftX > 0.7f, "40 the right trigger drives, the thumb steers with no hand on the wheel");
    rig.in.trigger[0] = 1, rig.in.trigger[1] = 0;
    Check(Near(rig.Go().leftY, -1), "41 the left trigger brakes");
    rig.in.trigger[0] = 0, rig.in.leftY = 1, rig.in.leftX = 0;
    Check(Near(rig.Go().leftY, 1), "42 the thumb drives too");
    Rig closed(Kind::kCar);
    closed.state = {};
    closed.in.hand[1].at = Rim(c, c.centre, 0), closed.in.hand[1].squeeze = 1;
    Check(!closed.Go(3).took[1] && !closed.state.wheel.held[1], "43 a grip already closed as he sits down holds nothing");
    Rig lost(Kind::kCar);
    lost.in.hand[0].at = Rim(c, c.centre, kPi), lost.in.hand[1].at = Rim(c, c.centre, 0);
    lost.in.hand[0].squeeze = lost.in.hand[1].squeeze = 1;
    lost.Go();
    lost.in.hand[1].tracked = false, lost.in.hand[1].at = {9, 9, 9};
    Check(Near(lost.Go(5).leftX, 0), "44 a controller lost doesn't jerk the wheel");
}

void Handlebars() {
    Rig rig(Kind::kBike);
    auto hold = [&](float right) {
        const float x = 0.3f * std::cos(right), z = 0.3f * std::sin(right);
        rig.in.hand[0].at = {-x, -0.4f, -0.45f - z}, rig.in.hand[1].at = {x, -0.4f, -0.45f + z};
    };
    hold(0.1f);  // (taken a little askew: straight all the same)
    rig.in.hand[0].squeeze = rig.in.hand[1].squeeze = 1;
    Check(rig.Go().leftX == 0, "50 the bars taken: straight as they're held");
    hold(0.1f + 17.5f * kDeg);
    Check(Near(rig.Go().leftX, 0.5f), "51 the right hand back: to the right");
    hold(0.1f - 60 * kDeg);
    Check(Near(rig.Go().leftX, -1), "52 no more than all of it");
    rig.in.hand[0].squeeze = 0;
    Check(rig.Go().leftX == 0, "53 one hand off: straight");
}

void Flying() {
    Rig rig(Kind::kHelicopter);
    Out o = rig.Go();
    Check(o.on && o.look && o.fire && o.rightX == 0 && o.rightY == 0, "60 a helicopter: both sticks its own, the trigger still the gun's");
    const Q rest = Mul(Turned({1, 0, 0}, 0.4f), Turned({0, 1, 0}, 0.3f));  // (however the hand rests)
    rig.in.hand[1].at = {0.2f, -0.55f, -0.25f}, rig.in.hand[1].turn = rest, rig.in.hand[1].squeeze = 1;
    o = rig.Go();
    Check(o.took[1] && o.rightX == 0 && o.rightY == 0, "61 the stick taken: centred as the hand rests");
    rig.in.hand[1].turn = Mul(Turned({1, 0, 0}, -22 * kDeg), rest);
    o = rig.Go();
    Check(Near(o.rightY, 1) && Near(o.rightX, 0, 0.02f), "62 tipped ahead: all of it, and no roll");
    rig.in.hand[1].turn = Mul(Turned({0, 0, 1}, -22 * kDeg), rest);
    o = rig.Go();
    Check(Near(o.rightX, 1) && Near(o.rightY, 0, 0.02f), "63 tipped right: to the right");
    rig.in.hand[1].turn = Mul(Turned({0, 1, 0}, 40 * kDeg), rest);
    o = rig.Go();
    Check(Near(o.rightX, 0, 0.02f) && Near(o.rightY, 0, 0.02f), "64 the wrist twisted: nothing");
    rig.in.hand[1].turn = Mul(Turned({1, 0, 0}, -1 * kDeg), rest);
    Check(rig.Go().rightY == 0, "65 a tremble: nothing");
    rig.in.invertPitch = true, rig.in.hand[1].turn = Mul(Turned({1, 0, 0}, -22 * kDeg), rest);
    Check(Near(rig.Go().rightY, -1), "66 inverted");
    rig.in.invertPitch = false, rig.in.hand[1].squeeze = 0;
    o = rig.Go();
    Check(o.left[1] && o.rightY == 0, "67 let go: centred");
    rig.in.hand[0].at = {-0.3f, -0.6f, -0.1f}, rig.in.hand[0].squeeze = 1;
    rig.Go();
    rig.in.hand[0].at.y += 0.075f;
    Check(Near(rig.Go().leftY, 0.5f), "68 the collective raised half its way");
    rig.in.hand[0].squeeze = 0;
    rig.in.hand[0].at.y = -1.2f;
    Check(Near(rig.Go(100).leftY, 0.5f), "69 and it stays there with the hand gone");
    rig.in.leftY = -1, rig.in.leftX = 1;
    o = rig.Go();
    Check(Near(o.leftY, -1) && Near(o.leftX, 1), "70 the thumb over the lever while it pushes; its sideways the pedals");
    rig.in.leftY = rig.in.leftX = 0;
    Check(Near(rig.Go().leftY, 0.5f), "71 then the lever's again");
    rig.in.hand[0].at.y = -0.6f, rig.in.hand[0].squeeze = 1;
    rig.Go();
    rig.in.hand[0].at.y -= 0.07f;
    o = rig.Go();
    Check(o.leftY == 0 && o.notch, "72 the notch at the middle, felt once");
    Check(!rig.Go().notch, "73 not again while it rests there");
    Rig jet(Kind::kJet);
    jet.in.hand[0].at = {-0.3f, -0.5f, -0.2f}, jet.in.hand[0].squeeze = 1;
    jet.Go();
    jet.in.hand[0].at.z -= 0.15f;
    Check(Near(jet.Go().leftY, 1), "74 a jet's throttle pushed ahead");
    jet.kind = Kind::kHelicopter;
    Check(jet.Go().leftY == 0, "75 another vehicle starts fresh");
}

void Others() {
    Rig tank(Kind::kTracked);
    tank.in.leftY = 1, tank.in.rightX = 1, tank.in.trigger[1] = 1;
    Out o = tank.Go();
    Check(o.on && Near(o.leftY, 1) && Near(o.rightX, 1) && o.look && o.fire, "80 an armoured driver: a thumb drives, the other turns the turret, the trigger fires");
    tank.in.rightX = 0, tank.in.leftY = 0;
    tank.in.hand[1].tracked = true, tank.in.hand[1].at = {0.2f, -0.5f, -0.3f};
    tank.Go();
    tank.in.hand[1].squeeze = 1;
    o = tank.Go();
    Check(o.took[1] && o.rightX == 0 && o.rightY == 0, "80a his right hand takes the grip: nothing turns yet");
    tank.in.hand[1].turn = {0, 0, -std::sin(11 * kDeg), std::cos(11 * kDeg)};
    o = tank.Go();
    Check(o.rightX > 0.5f && std::fabs(o.rightY) < 0.05f && o.leftX == 0 && o.leftY == 0, "80b tipped right: the turret right, the tracks still");
    tank.in.hand[1].turn = {std::sin(11 * kDeg), 0, 0, std::cos(11 * kDeg)};
    o = tank.Go();
    Check(o.rightY > 0.5f && std::fabs(o.rightX) < 0.05f, "80c tipped back: the gun up");
    tank.in.invertPitch = true;
    Check(tank.Go().rightY < -0.5f, "80d the other way round if asked");
    tank.in.invertPitch = false, tank.in.hand[1].squeeze = 0;
    o = tank.Go();
    Check(o.left[1] && o.rightX == 0 && o.rightY == 0, "80e let go: the turret stands");
    Rig none(Kind::kNone);
    none.in.leftY = 1;
    Check(!none.Go().on, "81 no cockpit: nothing taken over");
    Rig bad(Kind::kJet);
    bad.in.dt = NAN, bad.in.leftX = NAN, bad.in.hand[1].at = {0.2f, -0.5f, -0.2f}, bad.in.hand[1].squeeze = 1;
    bad.Go();
    bad.in.hand[1].turn = {NAN, NAN, NAN, NAN};
    o = bad.Go();
    Check(std::isfinite(o.leftX) && std::isfinite(o.rightX) && std::isfinite(o.rightY), "82 numbers gone wrong never reach the game");
}

void Grips() {
    OwnGrip g;
    Check(!g.Step(false, true), "90 on foot a grip is the body's");
    Check(g.Step(true, false) && g.Step(true, true), "91 in the cockpit it's the cockpit's, open or closed");
    Check(g.Step(false, true) && g.Step(false, true), "92 got out with the hand closed: still not the body's");
    Check(!g.Step(false, false) && !g.Step(false, true), "93 opened once: the body's again");
}

void OwnActions() {
    const HandActions foot = ActionsIn(Kind::kNone, false);
    Check(foot.board && foot.spot && foot.knife, "95 on foot: the scoreboard, spotting and the knife");
    bool board = true, knife = false;
    for (Kind k : {Kind::kCar, Kind::kBike, Kind::kHelicopter, Kind::kJet, Kind::kTracked})
        for (bool holds : {false, true})
            board = board && ActionsIn(k, holds).board, knife = knife || ActionsIn(k, holds).knife;
    Check(board && !knife, "96 in every seat the scoreboard stays, and no thrust is a knife");
    Check(!ActionsIn(Kind::kCar, false).spot && !ActionsIn(Kind::kBike, false).spot, "97 a jeep's and a bike's left trigger is the brake: it spots nothing");
    Check(ActionsIn(Kind::kTracked, false).spot && ActionsIn(Kind::kHelicopter, false).spot && !ActionsIn(Kind::kJet, true).spot,
          "98 elsewhere the free left hand spots, one on the lever doesn't");
}
}  // namespace

int main() {
    Seats();
    Riding();
    Picture();
    SeatRows();
    Wheels();
    Handlebars();
    Flying();
    Others();
    Grips();
    OwnActions();
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
