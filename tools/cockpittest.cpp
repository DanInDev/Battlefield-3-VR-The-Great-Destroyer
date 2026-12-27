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
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 2, true) == Kind::kNone, "2 its passengers' seats: no cockpit");
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 0, false) == Kind::kNone, "3 a seat with his own gun: no cockpit");
    Check(KindOf("Vehicles/AH1Z/AH1Z", 0, true) == Kind::kHelicopter && KindOf("Vehicles/Mi28/Mi28", 0, true) == Kind::kHelicopter, "4 the helicopters");
    Check(KindOf("Su-35BM Flanker-E", 0, true) == Kind::kJet && KindOf("F16", 0, true) == Kind::kJet, "5 the jets");
    Check(KindOf("Vehicles/M1A2/M1Abrams", 0, true) == Kind::kTracked && KindOf("Vehicles/LAV25/LAV_AD", 0, true) == Kind::kTracked &&
              KindOf("T90", 0, true) == Kind::kTracked, "6 the armour");
    Check(KindOf("Vehicles/TOW2/TOW2", 0, true) == Kind::kLauncher && KindOf("Kornet", 0, true) == Kind::kLauncher &&
              KindOf("Vehicles/Pantsir/Pantsir-S1", 0, true) == Kind::kLauncher && KindOf("Vehicles/Centurion_C-RAM/Centurion_C-RAM", 0, true) == Kind::kLauncher,
          "7 a launcher's and a ground anti-air gun's grip");
    Check(KindOf("vehicles/m1a2/m1abrams_Mesh", 1, true) == Kind::kLauncher && KindOf("vehicles/lav25/lav25_Mesh", 1, true) == Kind::kLauncher &&
              KindOf("vehicles/humveearmored/humveearmored_Mesh", 1, true) == Kind::kLauncher && KindOf("vehicles/gaz-3937_vodnik/gaz-3937_vodnik_Mesh", 1, true) == Kind::kLauncher &&
              KindOf("vehicles/humveearmored/spec/humveearmored_hmg_Mesh", 1, true) == Kind::kNone && KindOf("vehicles/lav25/lav25_Mesh", 2, true) == Kind::kNone &&
              KindOf("vehicles/m1a2/m1abrams_Mesh", 0, true) == Kind::kTracked,
          "7d armour's second seat: a roof gun's screen; not the campaign's Humvee gun, nor a firing port");
    Check(PassengerSeat("vehicles/growleritv/growleritv_Mesh", 2) && PassengerSeat("RHIB", 3) && PassengerSeat("vehicles/venom/venom_Mesh", 4) &&
              !PassengerSeat("vehicles/growleritv/growleritv_Mesh", 0) && !PassengerSeat("vehicles/lav25/lav25_Mesh", 2) &&
              !PassengerSeat("vehicles/humveearmored/spec/humveearmored_hmg_Mesh", 2) && OwnHands(Kind::kPassenger) && OwnHands(Kind::kNone) && !OwnHands(Kind::kCar) &&
              KeepsToHull(Kind::kPassenger) && !SightOnGun(Kind::kPassenger) && ActionsIn(Kind::kPassenger, false).knife &&
              DoorSide("vehicles/venom/venom_Mesh", 3) == 1 && DoorSide("vehicles/venom/venom_Mesh", 4) == -1 && DoorSide("RHIB", 3) == 0 &&
              DoorSide("Ka-60", 3) == -1 && DoorSide("Ka-60", 4) == 1 && DoorSide("Ka-60", 1) == 1 && DoorSide("Ka-60", 2) == -1 &&
              !RoofScreen("vehicles/lav25/lav_ad_Mesh", 1) && !RoofScreen("vehicles/humveearmored/humveeasraad_Mesh", 1) && RoofScreen("vehicles/lav25/lav25_Mesh", 1),
          "7e a passenger with his own gun: the picture fixed to the vehicle, his hands his own; no firing port, no campaign ride");
    Check(KindOf("vehicles/aav-7a1/aav-7a1_Mesh", 0, true) == Kind::kCar && KindOf("vehicles/aav-7a1/aav-7a1_Mesh", 1, true) == Kind::kLauncher, "7c an AAV: driven like a car, its turret the second seat's");
    Check(CameraIsTheSeats(true, true) && !CameraIsTheSeats(true, false) && !CameraIsTheSeats(false, true), "7b a seat's camera is the seat's on a server, in the campaign maybe a scene's");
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
    {
        // A head swinging fast: the game hands back the rows of a few builds ago, and some of its own between.
        LeftRows kept;
        float turned[9], old[9] = {};
        for (int i = 0; i < 40; ++i) {
            const float a = 0.05f * static_cast<float>(i), r[9] = {std::cos(a), 0, -std::sin(a), 0, 1, 0, std::sin(a), 0, std::cos(a)};
            std::memcpy(turned, r, sizeof(r));
            kept.Add(turned);
            if (i == 35)
                std::memcpy(old, turned, sizeof(old));
        }
        const float a = 0.05f * 36.5f, own[9] = {std::cos(a), 0, -std::sin(a), 0, 1, 0, std::sin(a), 0, std::cos(a)};
        Check(!RowsLeft(old, turned) && kept.Has(old) && kept.Has(turned) && !kept.Has(own), "28a rows left some builds ago are the mod's too; the gun's own between them are not");
        Check(!LeftRows{}.Has(turned), "28b none left yet: nothing is the mod's");
    }
    {
        // The tank's steps as the bench had them (degrees a picture, 2026-12-26), and a smooth turn, and a hand going to and fro twice a second.
        const float lurching[] = {2.7f, 2.7f, 2.6f, 2.8f, -0.5f, -4.1f, -3.0f, 5.5f, 2.7f, 2.7f, 0.9f, -4.8f, -1.7f, 2.8f, 2.7f, 4.1f, 2.1f, -3.4f, -3.4f, 0.9f};
        const auto turns = [&](auto step) {
            Lurch l;
            float yaw = 3.0f;  // (over the half turn's seam on the way)
            int most = 0, said = 0;
            for (int i = 0; i < 72 * 4; ++i) {
                int times = 0;
                yaw = Wrap(yaw + step(i) * kDeg);
                said += l.Step(yaw, 1 / 72.0f, times);
                most = std::max(most, times);
            }
            return std::pair{said, most};
        };
        const auto bad = turns([&](int i) { return lurching[i % 20]; }), even = turns([](int) { return 0.7f; }),
                   hand = turns([](int i) { return 3.0f * std::cos(i * 2 * kPi * 2 / 72); }), still = turns([](int) { return 0.0f; });
        Check(bad.first >= 3 && bad.second >= 8 && !even.first && !even.second && !hand.first && !still.first,
              "28c a turret pulled back over and over while it turns is told; an even turn, a hand's to and fro and rest are not");
    }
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

// A wheel measured in its vehicle (#162): one hand anywhere on the drawn rim takes it and turns it by as much as it goes round, two hands taken high on
// it leave its middle where it is, and by the guessed place the boat's rim was out of reach.
void DrawnWheels() {
    Check(WheelIndex("vehicles/growleritv/growleritv_Mesh") == 0 && WheelIndex("Vehicles/VDV Buggy/x") == 1 && WheelIndex("vehicles/RHIB/RHIB_Mesh") == 2 &&
              WheelIndex("vehicles/m1a2/x") == -1 && WheelIndex(nullptr) == -1 && !WheelOf(-1).measured,
          "45 the vehicles' wheels by their names; another's, or none, keeps the guess");
    for (int k = 0; k < static_cast<int>(std::size(kWheels)); ++k) {
        const WheelConfig c = WheelOf(k);
        bool all = true, turns = true;
        for (int from = 0; from < 360; from += 30) {
            Rig rig(Kind::kCar);
            rig.in.wheel = c;
            rig.in.hand[1].at = Rim(c, c.centre, from * kDeg, 0.175f), rig.in.hand[1].squeeze = 1;
            all = all && rig.Go().took[1];
            Out o;
            for (int i = 1; i <= 90; ++i)
                rig.in.hand[1].at = Rim(c, c.centre, (from - i) * kDeg, 0.175f), o = rig.Go();
            turns = turns && Near(o.leftX, 90.0f / 135.0f);
        }
        Check(all && turns, "46 one hand takes the drawn rim all round and a quarter turn steers two thirds of the lock");
        Rig two(Kind::kCar);
        two.in.wheel = c;
        two.in.hand[0].at = Rim(c, c.centre, 130 * kDeg, 0.175f), two.in.hand[1].at = Rim(c, c.centre, 50 * kDeg, 0.175f);
        two.in.hand[0].squeeze = two.in.hand[1].squeeze = 1;
        two.Go();
        two.in.hand[0].squeeze = 0;
        two.Go();
        Out o;
        for (int i = 1; i <= 45; ++i)
            two.in.hand[1].at = Rim(c, c.centre, (50 - i) * kDeg, 0.175f), o = two.Go();
        Check(Near(o.leftX, 45.0f / 135.0f), "47 both hands high on it, one let go: still turned about its own middle");
    }
    const WheelConfig boat = WheelOf(2);
    Rig guess(Kind::kCar);
    guess.in.hand[1].at = Rim(boat, boat.centre, -90 * kDeg, 0.175f), guess.in.hand[1].squeeze = 1;
    Check(!guess.Go().took[1], "48 by the guess the boat's rim was out of reach at its bottom");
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

// A roof gunner: the picture on the vehicle's body whatever way his gun swings, and the gun led to where the hand points.
void Gunner() {
    Check(KindOf("vehicles/growleritv/growleritv_Mesh", 1, true) == Kind::kGunner && KindOf("vehicles/rhib/rhib_Mesh", 1, true) == Kind::kGunner && KindOf("vehicles/rhib/rhib_Mesh", 2, false) == Kind::kNone && KindOf("vehicles/humvee/humvee_Mesh", 1, true) == Kind::kNone &&
              KindOf("vehicles/ah1z/ah1z_Mesh", 1, true) == Kind::kHelmet && KindOf("vehicles/mi28/mi28_Mesh", 1, true) == Kind::kHelmet &&
              KindOf("vehicles/mi28/mi28_Mesh", 2, true) == Kind::kNone && KindOf("vehicles/growleritv/growleritv_Mesh", 2, true) == Kind::kNone,
          "100 the Growler's second seat is a roof gunner's, an attack helicopter's its gunner's, no other vehicle's");
    // As read in the game (2026-12-26): the body ahead (0.39, -0.019, -0.92); its rows are left, up, ahead.
    const float n = std::sqrt(0.39f * 0.39f + 0.019f * 0.019f + 0.92f * 0.92f);
    const V ahead{0.39f / n, -0.019f / n, -0.92f / n};
    const float flat = std::sqrt(ahead.x * ahead.x + ahead.z * ahead.z);
    const V left{ahead.z / flat, 0, -ahead.x / flat};
    const V up{ahead.y * left.z - ahead.z * left.y, ahead.z * left.x - ahead.x * left.z, ahead.x * left.y - ahead.y * left.x};
    const float part[16] = {left.x, left.y, left.z, 0, up.x, up.y, up.z, 0, ahead.x, ahead.y, ahead.z, 0, 5, 6, 7, 1};
    float hull[9];
    Check(up.y > 0.9f && HullRows(part, hull) && Near(hull[6], -ahead.x) && Near(hull[8], -ahead.z) && Near(hull[0], -left.x), "101 the body's rows as a camera's");
    float mirrored[16];
    std::memcpy(mirrored, part, sizeof(mirrored));
    mirrored[0] = -mirrored[0], mirrored[2] = -mirrored[2];
    float none[16] = {};
    Check(!HullRows(mirrored, hull) && !HullRows(none, hull), "102 rows that are no turn are refused");
    HullRows(part, hull);
    // The game's angles for a gun: yaw = atan2(back x, -back z), so ahead is (-sin yaw, sin pitch, cos yaw).
    const auto gunAt = [&](float right, float lift) {
        const V f{std::sin(right) * std::cos(lift), std::sin(lift), -std::cos(right) * std::cos(lift)};
        const V w{f.x * hull[0] + f.y * hull[3] + f.z * hull[6], f.x * hull[1] + f.y * hull[4] + f.z * hull[7], f.x * hull[2] + f.y * hull[5] + f.z * hull[8]};
        return GunInHull(hull, std::atan2(-w.x, w.z), std::asin(w.y));
    };
    Check(Near(gunAt(0, 0).right, 0) && Near(gunAt(0.5f, 0.2f).right, 0.5f) && Near(gunAt(0.5f, 0.2f).up, 0.2f) && Near(gunAt(-2.0f, 0).right, -2.0f),
          "103 where the gun points, in the vehicle's axes");
    // The picture: whatever way the game's camera stands, a straight head looks along the body.
    camera::ViewTurn turn{};
    turn.head[3] = 1.0f, turn.ride = true, turn.hull = true;
    std::memcpy(turn.hullRows, hull, sizeof(hull));
    bool along = true, whole = true;
    for (float yaw = -3.1f; yaw < 3.2f; yaw += 0.31f)
        for (float pitch : {-0.6f, 0.0f, 0.4f}) {
            const float cy = std::cos(yaw), sy = std::sin(yaw), cp = std::cos(pitch), sp = std::sin(pitch);
            float m[16] = {cy, 0, -sy, 0, sy * sp, cp, cy * sp, 0, sy * cp, -sp, cy * cp, 0, 1, 2, 3, 1}, local[4];
            viewturn::LocalOf(m, turn, local);
            whole = whole && Near(local[0] * local[0] + local[1] * local[1] + local[2] * local[2] + local[3] * local[3], 1);
            viewturn::TurnLocal(m, local);
            for (int i = 0; i < 9; ++i)
                along = along && Near(m[i / 3 * 4 + i % 3], hull[i], 0.002f);
        }
    Check(along && whole, "104 the gun swung anywhere: the picture stays along the vehicle");
    // The head on top of it: 30 degrees left of the body, from a camera swung 90 aside.
    const Q aside = YawTurn(30 * kDeg);
    turn.head[0] = aside.x, turn.head[1] = aside.y, turn.head[2] = aside.z, turn.head[3] = aside.w;
    float m[16] = {0, 0, -1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1}, local[4];
    viewturn::LocalOf(m, turn, local);
    viewturn::TurnLocal(m, local);
    const V look = Rotate(aside, {0, 0, -1});
    const V want{look.x * hull[0] + look.z * hull[6], look.x * hull[1] + look.z * hull[7], look.x * hull[2] + look.z * hull[8]};
    Check(Near(-m[8], want.x) && Near(-m[9], want.y) && Near(-m[10], want.z), "105 the head turned aside looks that far off the vehicle's ahead");

    // The gun follows: a game's gun of 120 degrees a second at full stick.
    // A helicopter's gunner (#155): the gun goes where he looks, whatever the helicopter's tilt; held by a hand, where that points.
    {
        const auto look = [&](float right, float lift) { return LookInHull(hull, hull, Mul(Turned({0, 1, 0}, -right), Turned({1, 0, 0}, lift))); };
        const float level[9] = {1, 0, 0, 0, 1, 0, 0, 0, 1};
        float banked[9] = {std::cos(0.5f), std::sin(0.5f), 0, -std::sin(0.5f), std::cos(0.5f), 0, 0, 0, 1};
        const Aim tipped = LookInHull(banked, level, Turned({1, 0, 0}, -35 * kDeg));
        Check(Near(look(0.6f, 0).right, 0.6f) && Near(look(0.6f, -0.5f).right, 0.6f) && Near(look(0.6f, -0.5f).up, -0.5f) && Near(look(0, 0).up, 0),
              "132 where the head looks, in the helicopter's axes");
        const float cu = std::cos(tipped.up);
        const V back{std::sin(tipped.right) * cu, std::sin(tipped.up), -std::cos(tipped.right) * cu};
        Check(std::fabs(tipped.right) > 0.2f && Near(back.x * banked[0] + back.y * banked[3], 0, 0.001f) &&
                  Near(back.x * banked[1] + back.y * banked[4], std::sin(-35 * kDeg), 0.001f),
              "133 ... with the picture levelled in a bank: down is the world's down, the gun turned aside for it");
        Rig rig(Kind::kHelmet);
        Aim gun{};
        const auto play = [&](int frames) {
            Out o;
            for (int i = 0; i < frames; ++i) {
                rig.in.gunKnown = rig.in.lookKnown = true, rig.in.gun = gun;
                o = rig.Go();
                gun.right = Wrap(gun.right + o.rightX * 120 * kDeg * kDt), gun.up += o.rightY * 120 * kDeg * kDt;
            }
            return o;
        };
        rig.in.look = {40 * kDeg, -35 * kDeg};
        Out o = play(1);
        Check(o.on && o.look && o.fire && o.rightX == 1 && o.rightY == -1 && !o.took[0] && !o.took[1], "134 he looks right and down: the gun after him, the trigger fires");
        play(144);
        Check(Near(gun.right, 40 * kDeg, 0.01f) && Near(gun.up, -35 * kDeg, 0.01f), "135 ... and it stops where he looks");
        rig.in.hand[1].points = Turned({0, 1, 0}, 0.3f), rig.in.hand[1].squeeze = 1;
        o = play(1);
        rig.in.look = {-1.0f, 0.3f};
        rig.in.hand[1].points = Turned({0, 1, 0}, 0.3f - 20 * kDeg);
        play(144);
        Check(o.took[1] && Near(gun.right, 60 * kDeg, 0.01f) && Near(gun.up, -35 * kDeg, 0.01f), "136 held: the hand points it, wherever he looks");
        rig.in.hand[1].squeeze = 0;
        play(288);
        Check(Near(gun.right, -1.0f, 0.01f) && Near(gun.up, 0.3f, 0.01f), "137 let go: back to where he looks");
        // The helicopter turning 75 degrees a second to the left, the gun still in the world but for the stick: it keeps up with the look.
        {
            Slide slide;
            float yaw = 0.0f, gunYaw = 0.0f, worst = 0.0f;  // (as the game's angles: ahead is (-sin, 0, cos))
            rig.in.look = {};
            for (int i = 0; i < 288; ++i) {
                yaw += 75 * kDeg * kDt;
                const float turned[9] = {std::cos(yaw), 0, -std::sin(yaw), 0, 1, 0, std::sin(yaw), 0, std::cos(yaw)};
                const float gy = kPi - gunYaw;
                rig.in.gunKnown = rig.in.lookKnown = true;
                rig.in.gun = GunInHull(turned, gy, 0), rig.in.slide = slide.Step(turned, gy, 0, kDt);
                gunYaw -= rig.Go().rightX * kChinSpeed * kDt;
                if (i > 144)
                    worst = std::max(worst, std::fabs(rig.in.gun.right));
            }
            Check(worst < 1.5f * kDeg, "140 the helicopter turning fast: the gun keeps up with the look");
            rig.in.slide = {};
        }
        // A gun that turns 100 degrees to either side and no further.
        const auto stops = [&](int frames) {
            for (int i = 0; i < frames; ++i) {
                rig.in.gunKnown = rig.in.lookKnown = true, rig.in.gun = gun;
                const Out s = rig.Go();
                gun.right = std::clamp(gun.right + s.rightX * 88 * kDeg * kDt, -100 * kDeg, 100 * kDeg), gun.up += s.rightY * 88 * kDeg * kDt;
            }
        };
        gun = {-100 * kDeg, 0}, rig.in.look = {90 * kDeg, 0};
        stops(432);
        Check(Near(gun.right, 90 * kDeg, 0.01f), "141 at its stop on the left, he looks far right: it comes round by the front");
        gun = {-100 * kDeg, 0}, rig.in.hand[1].points = Q{}, rig.in.hand[1].squeeze = 1;
        stops(1);
        rig.in.hand[1].points = Turned({0, 1, 0}, -170 * kDeg);
        stops(432);
        Check(Near(gun.right, 70 * kDeg, 0.01f), "142 ... and so led by the hand");
        rig.in.hand[1].squeeze = 0, gun = {100 * kDeg, 0}, rig.in.look = {100 * kDeg, 0};
        stops(5);
        rig.in.hand[1].points = Q{}, rig.in.hand[1].squeeze = 1;
        stops(1);
        rig.in.hand[1].points = Turned({0, 1, 0}, -90 * kDeg);
        stops(432);
        Check(Near(gun.right, 100 * kDeg, 0.01f), "142b taken at its stop and the hand turned on past it: it stays there");
        rig.in.hand[1].squeeze = 0, gun = {}, rig.in.look = {40 * kDeg, -75 * kDeg};
        stops(432);
        Check(Near(gun.right, 40 * kDeg, 0.01f) && Near(gun.up, -70 * kDeg, 0.01f), "143 he looks 75 degrees down: it still turns with him, 70 down at the most");
        rig.in.gunKnown = rig.in.lookKnown = false;
        o = rig.Go();
        Check(o.rightX == 0 && o.rightY == 0, "138 the gun or the look not known: it rests");
        Check(KeepsToHull(Kind::kHelmet) && SightOnGun(Kind::kHelmet) && SightOnGun(Kind::kTracked) && !SightOnGun(Kind::kGunner) && !SightOnGun(Kind::kHelicopter),
              "139 his picture keeps to the helicopter, his sight to the gun");
    }
    Check(KindOf("vehicles/venom/venom_Mesh", 1, true) == Kind::kGunner && KindOf("vehicles/venom/venom_Mesh", 2, true) == Kind::kGunner &&
              KindOf("vehicles/venom/venom_Mesh", 0, true) == Kind::kHelicopter && KindOf("vehicles/venom/venom_Mesh", 3, false) == Kind::kNone && !DoorGun("vehicles/ah1z/ah1z_Mesh", 1),
          "144 a transport helicopter's door guns");
    {
        bool out = DoorSide("vehicles/venom/venom_Mesh", 0) == 0 && DoorSide("vehicles/ah1z/ah1z_Mesh", 1) == 0;
        for (int side : {1, -1})
            for (float lift : {0.0f, 0.3f}) {
                const V f{side * std::cos(lift), std::sin(lift), 0};  // straight out of that door, in the helicopter's axes
                const V w{f.x * hull[0] + f.y * hull[3], f.x * hull[1] + f.y * hull[4], f.x * hull[2] + f.y * hull[5]};
                const float yaw = std::atan2(-w.x, w.z), pitch = std::asin(w.y);
                float rows[9];
                std::memcpy(rows, hull, sizeof(rows));
                const int found = DoorSide("vehicles/venom/venom_Mesh", side > 0 ? 1 : 2);
                FaceOut(rows, found);
                const Aim now = GunInHull(rows, yaw, pitch);
                const V r{rows[0], rows[1], rows[2]}, u{rows[3], rows[4], rows[5]}, b{rows[6], rows[7], rows[8]};
                const V was{hull[0], hull[1], hull[2]}, wasUp{hull[3], hull[4], hull[5]}, wasBack{hull[6], hull[7], hull[8]};
                const auto det = [](V p, V q, V s) { return p.x * (q.y * s.z - q.z * s.y) - p.y * (q.x * s.z - q.z * s.x) + p.z * (q.x * s.y - q.y * s.x); };
                out = out && found == side && Near(now.right, 0) && Near(now.up, lift) && Near(det(r, u, b), det(was, wasUp, wasBack));
            }
        Check(out, "145 a door gunner's ahead is out of his door, whichever side");
    }
    // The helicopter turning 45 degrees a second, a door gun held 20 degrees aside by the hand: it stays there; and it never leans on its stop.
    for (bool door : {true, false}) {
        Rig rig(Kind::kGunner);
        Slide slide;
        rig.in.door = door;
        float yaw = 0.0f, gunYaw = 0.0f, worst = 0.0f;
        for (int i = 0; i < 432; ++i) {
            yaw += i > 144 ? 45 * kDeg * kDt : 0.0f;
            const float turned[9] = {std::cos(yaw), 0, -std::sin(yaw), 0, 1, 0, std::sin(yaw), 0, std::cos(yaw)};
            const float gy = kPi - gunYaw;
            rig.in.hand[1].squeeze = i > 5 ? 1.0f : 0.0f, rig.in.hand[1].points = Turned({0, 1, 0}, i > 10 ? -20 * kDeg : 0.0f);
            rig.in.gunKnown = true, rig.in.gun = GunInHull(turned, gy, 0), rig.in.slide = slide.Step(turned, gy, 0, kDt);
            gunYaw -= rig.Go().rightX * kRoofSpeed * kDt;
            if (i > 216)
                worst = std::max(worst, std::fabs(rig.in.gun.right - 20 * kDeg));
        }
        Check(worst < 1.5f * kDeg, door ? "146 the helicopter turning, a door gun held aside: it stays there" : "147 the jeep turning, its roof gun held aside: it stays there");
    }
    Rig roof(Kind::kGunner);
    Aim gun{0.4f, 0.0f};
    const auto play = [&](int frames) {
        Out o;
        for (int i = 0; i < frames; ++i) {
            roof.in.gunKnown = true, roof.in.gun = gun;
            o = roof.Go();
            gun.right = Wrap(gun.right + o.rightX * 120 * kDeg * kDt), gun.up += o.rightY * 120 * kDeg * kDt;
        }
        return o;
    };
    roof.in.leftY = 1;
    Out o = play(5);
    Check(o.on && o.look && o.fire && o.leftY == 0 && o.rightX == 0 && gun.right == 0.4f, "106 no hand on the gun: it rests, the trigger fires");
    roof.in.leftY = 0;
    roof.in.hand[1].points = Turned({0, 1, 0}, 0.3f), roof.in.hand[1].squeeze = 1;
    o = play(1);
    Check(o.took[1] && o.rightX == 0 && o.rightY == 0, "107 taken wherever the hand points: nothing jumps");
    roof.in.hand[1].points = Turned({0, 1, 0}, 0.3f - 30 * kDeg);
    o = play(1);
    Check(o.rightX == 1, "108 the hand turned 30 degrees right: full speed to the right");
    play(144);
    Check(Near(gun.right, 0.4f + 30 * kDeg, 0.01f) && Near(gun.up, 0, 0.01f), "109 ... and it stops 30 degrees further right");
    roof.in.hand[1].points = Mul(Turned({0, 1, 0}, 0.3f - 30 * kDeg), Turned({1, 0, 0}, 15 * kDeg));
    play(144);
    Check(Near(gun.up, 15 * kDeg, 0.01f) && Near(gun.right, 0.4f + 30 * kDeg, 0.01f), "110 lifted 15 degrees: the gun lifts as much");
    roof.in.gunKnown = false;
    Check(roof.Go().rightX == 0, "111 the gun not read for a moment: it rests");
    roof.in.hand[1].squeeze = 0;
    o = play(1);
    Check(o.left[1] && o.rightX == 0, "112 let go: it stays");
    gun.right = 170 * kDeg, roof.in.hand[1].points = {}, roof.in.hand[1].squeeze = 1;
    play(1);
    roof.in.hand[1].points = Turned({0, 1, 0}, -20 * kDeg);
    play(144);
    Check(Near(Wrap(gun.right - 190 * kDeg), 0, 0.01f), "113 over the back the short way");
}

void OwnActions() {
    const HandActions foot = ActionsIn(Kind::kNone, false);
    Check(foot.board && foot.spot && foot.knife, "95 on foot: the scoreboard, spotting and the knife");
    bool board = true, knife = false;
    for (Kind k : {Kind::kCar, Kind::kBike, Kind::kHelicopter, Kind::kJet, Kind::kTracked, Kind::kGunner})
        for (bool holds : {false, true})
            board = board && ActionsIn(k, holds).board, knife = knife || ActionsIn(k, holds).knife;
    Check(KeepsToHull(Kind::kCar) && KeepsToHull(Kind::kBike) && KeepsToHull(Kind::kHelicopter) && KeepsToHull(Kind::kJet) && KeepsToHull(Kind::kGunner) &&
              !KeepsToHull(Kind::kTracked) && !KeepsToHull(Kind::kLauncher) && !KeepsToHull(Kind::kNone),
          "114 the picture keeps to the vehicle in every seat but a turret's");
    // #149: yaw, pitch up and roll (right side down) as rows.
    const auto tipped = [](float yaw, float pitch, float roll, float (&rows)[9]) {
        const V f{std::sin(yaw) * std::cos(pitch), std::sin(pitch), -std::cos(yaw) * std::cos(pitch)}, flat{std::cos(yaw), 0, std::sin(yaw)};
        const V lift{-std::sin(yaw) * std::sin(pitch), std::cos(pitch), std::cos(yaw) * std::sin(pitch)};
        const float c = std::cos(roll), s = std::sin(roll);
        const float out[9] = {flat.x * c - lift.x * s, flat.y * c - lift.y * s, flat.z * c - lift.z * s, lift.x * c + flat.x * s, lift.y * c + flat.y * s,
                              lift.z * c + flat.z * s, -f.x, -f.y, -f.z};
        std::copy(out, out + 9, rows);
    };
    float rows[9], was[9];
    tipped(1.0f, 0.4f, 0.7f, rows);
    std::copy(rows, rows + 9, was);
    Steady(rows, 0.0f);
    Check(std::equal(rows, rows + 9, was), "116 no level horizon asked for: the vehicle's rows untouched");
    Steady(rows, 1.0f);
    Check(Near(rows[4], 1) && Near(rows[1], 0) && Near(rows[7], 0) && Near(rows[6], -std::sin(1.0f)) && Near(rows[8], std::cos(1.0f)),
          "117 all of it: level, the same heading");
    tipped(-2.0f, 0.0f, 0.6f, rows);
    Steady(rows, 0.5f);
    Check(Near(rows[4], std::cos(0.3f)) && Near(rows[1], -std::sin(0.3f)), "118 half of it: half the bank");
    bool turns = true, smooth = true;
    for (int kind = 0; kind < 2; ++kind) {
        for (int i = 0; i <= 720; ++i) {
            const float a = i * 0.5f * kDeg;  // (a loop, then a full roll)
            tipped(0.3f, kind ? 0.1f : std::asin(std::sin(a)), kind ? a : std::cos(a) < 0 ? 180 * kDeg : 0, rows);
            if (!kind && std::cos(a) < 0)
                tipped(0.3f + 180 * kDeg, std::asin(std::sin(a)), 180 * kDeg, rows);
            Steady(rows, 1.0f);
            float part[16] = {-rows[0], -rows[1], -rows[2], 0, rows[3], rows[4], rows[5], 0, -rows[6], -rows[7], -rows[8], 0}, back[9];
            turns = turns && HullRows(part, back);
            for (int k = 0; i && k < 9; ++k)
                smooth = smooth && std::fabs(rows[k] - was[k]) < 0.16f;
            std::copy(rows, rows + 9, was);
        }
    }
    Check(turns, "119 through a loop and a roll it stays a turn");
    Check(smooth, "120 ... and jumps nowhere");
    // #150: a vehicle turning at so many degrees a second for so long, 72 pictures a second, every third one read twice.
    EdgeDark edge;
    float heading = 0;
    const auto turning = [&](float rate, float seconds) {
        float dark = edge.now, now[9];
        for (int i = 0; i < static_cast<int>(seconds * 72); ++i) {
            heading += i % 3 == 1 ? 0 : (i % 3 == 2 ? 2 : 1) * rate * kDeg / 72;
            tipped(heading, 0, 0, now);
            dark = StepEdgeDark(edge, now, 1.0f / 72);
        }
        return dark;
    };
    Check(turning(0, 1) == 0 && turning(6, 2) == 0, "121 standing or in a gentle bend: no dark edge");
    Check(turning(60, 0.5f) > 0.9f, "122 a fast turn: dark within half a second");
    const float after = turning(0, 0.2f), later = turning(0, 3);
    Check(after > 0.5f && later == 0, "123 out of the turn it clears slowly, and wholly");
    Check(turning(24, 2) > 0.4f && turning(24, 1) < 0.6f, "124 half as fast: half as dark");
    turning(0, 4);
    heading += 90 * kDeg;
    bool calm = turning(0, 0.1f) == 0;
    heading += 10 * kDeg;
    calm = calm && turning(0, 0.1f) == 0;
    Check(calm, "125 another seat, faced elsewhere, or its direction read another way: no flash");
    turning(60, 1);
    for (int i = 0; i < 300; ++i)
        StepEdgeDark(edge, nullptr, 1.0f / 72);
    Check(edge.now == 0, "126 out of the vehicle: gone");
    const float level[9] = {-1, 0, 0, 0, 1, 0, 0, 0, -1};  // (looks where the game's angles are 0)
    const float quarter = 1.5707963f;
    Check(BodyFits(level, 0, 0) && BodyFits(level, 0.14f, -0.12f) && !BodyFits(level, quarter, 0) && !BodyFits(level, 0, quarter) && !BodyFits(level, 2 * quarter, 0),
          "115 a part that doesn't look where the driver does is not taken for the vehicle");
    Check(board && !knife, "96 in every seat the scoreboard stays, and no thrust is a knife");
    Check(!ActionsIn(Kind::kCar, false).spot && !ActionsIn(Kind::kBike, false).spot, "97 a jeep's and a bike's left trigger is the brake: it spots nothing");
    Check(ActionsIn(Kind::kTracked, false).spot && ActionsIn(Kind::kHelicopter, false).spot && !ActionsIn(Kind::kJet, true).spot,
          "98 elsewhere the free left hand spots, one on the lever doesn't");
}

// The game's sight, hung before the face, put in the seat (#152).
void SightInSeat() {
    // A seat tipped and turned, a head turned 30 degrees and tipped in it, the eyes 63 mm apart.
    const auto rowsOf = [](Q q, float (&out)[9]) {
        const V r = Rotate(q, {1, 0, 0}), u = Rotate(q, {0, 1, 0}), b = Rotate(q, {0, 0, 1});
        const float all[9] = {r.x, r.y, r.z, u.x, u.y, u.z, b.x, b.y, b.z};
        for (int i = 0; i < 9; ++i)
            out[i] = all[i];
    };
    const Q seat = Mul(YawTurn(1.1f), Q{std::sin(0.15f), 0, 0, std::cos(0.15f)}), head = Mul(seat, Mul(YawTurn(0.52f), Q{0, 0, std::sin(0.1f), std::cos(0.1f)}));
    FaceView v;
    rowsOf(seat, v.seat);
    rowsOf(head, v.rows);
    const V middle{-116.7f, 145.9f, 739.9f}, half = Rotate(head, {0.0315f, 0, 0});
    const V eyes[2] = {middle - half, middle + half};
    for (int e = 0; e < 2; ++e)
        v.eye[e][0] = eyes[e].x, v.eye[e][1] = eyes[e].y, v.eye[e][2] = eyes[e].z;
    // A mesh at a place in some frame at that eye, half its size, its right and back the other way round.
    const auto mesh = [&](Q frame, V eye, V at, float (&m)[12]) {
        const V c[4] = {Rotate(frame, {-0.5f, 0, 0}), Rotate(frame, {0, 0.5f, 0}), Rotate(frame, {0, 0, -0.5f}), eye + Rotate(frame, at)};
        for (int i = 0; i < 4; ++i)
            m[i] = c[i].x, m[4 + i] = c[i].y, m[8 + i] = c[i].z;
    };
    bool right = true;
    for (int e = 0; e < 2; ++e) {
        float hung[12], want[12];
        mesh(head, eyes[e], {0, -0.01f, -0.22f}, hung);
        mesh(seat, eyes[e], {0, -0.01f, -0.22f}, want);
        int eye = -1;
        right = right && FaceApart(hung, v, eye) < 0.0005f && eye == e;
        FaceToSeat(hung, v, e);
        for (int i = 0; i < 12; ++i)
            right = right && std::fabs(hung[i] - want[i]) < 0.0003f;
    }
    Check(right, "127 a sight hung before each eye, the head turned and tipped: where the seat has it, its size kept");
    float other[12];
    int eye = 0;
    mesh(seat, eyes[0], {0, 0, -0.22f}, other);
    Check(FaceApart(other, v, eye) > kFaceAlike, "128 a thing near the eye that stands in the cabin is left alone");
    mesh(head, eyes[0], {0, 0, -3}, other);
    Check(FaceApart(other, v, eye) > kFaceAlike, "129 one turned as the head is, but metres off, too");
    mesh(Mul(head, YawTurn(0.01f)), eyes[0], {0, 0, -0.22f}, other);
    Check(FaceApart(other, v, eye) > kFaceAlike, "130 and one half a degree askew (a hand, a gun)");
    // (#163) The arms drawn go with the hands wherever they work a vehicle; not on foot, a passenger's (his own, as on foot) or at a gun's grips.
    bool follow = true;
    for (Kind k : {Kind::kCar, Kind::kBike, Kind::kTracked, Kind::kHelicopter, Kind::kJet, Kind::kHelmet})
        follow = follow && ArmsFollow(k);
    for (Kind k : {Kind::kNone, Kind::kPassenger, Kind::kGunner, Kind::kLauncher})
        follow = follow && !ArmsFollow(k);
    bool rims = true;
    for (int i = 0; i < static_cast<int>(std::size(kWheels)); ++i) {
        const WheelConfig c = WheelOf(i);
        for (float around = 0.0f; around < 6.2f; around += 0.7f) {
            // (a place on the rim stays; one closed 5 cm outside it and 6 cm before its face comes back to it)
            const V face{0.0f, std::sin(c.rake), std::cos(c.rake)}, out{std::cos(around), std::sin(around) * std::cos(c.rake), -std::sin(around) * std::sin(c.rake)};
            const V rim = c.centre + out * c.rim;
            rims = rims && Length(OnRim(c, rim) - rim) < 1e-4f && Length(OnRim(c, rim + out * 0.05f + face * 0.06f) - rim) < 1e-4f;
        }
    }
    const V loose{0.1f, -0.4f, -0.3f};
    Check(rims && Length(OnRim(WheelOf(-1), loose) - loose) < 1e-6f && Length(OnRim(WheelOf(0), WheelOf(0).centre) - WheelOf(0).centre) < 1e-6f,
          "162 a hand on the wheel is drawn on its rim; one not measured, or a hand at its middle, stays where it is");
    cockpit::StickHand hand;
    const Kind heli = Kind::kHelicopter;
    const bool stick = !hand.Step(heli, false, 0.1f) && hand.Step(heli, true, 0.2f) && hand.Step(heli, true, 0.9f) && !hand.Step(heli, false, 0.2f) &&  // near: till let go
                       !hand.Step(heli, true, 0.6f) && !hand.Step(heli, true, 0.1f) && !hand.Step(heli, false, 0.1f) &&  // far: not on it, nor once nearer
                       !hand.Step(heli, true, -1.0f) && !hand.Step(heli, false, 0.1f) && !hand.Step(Kind::kCar, true, 0.1f);  // not known; a car's wheel
    V place{};
    Check(StickIndex("vehicles/f18-f/f18_Mesh") == 0 && StickIndex("vehicles/mi28/mi28_Mesh") == 1 && StickIndex("vehicles/ah1z/ah1z_Mesh") == -1 && StickAt(0, 1, place) &&
              place.y == kSticks[0].stick.y && StickAt(0, 0, place) && place.x < 0.0f && !StickAt(-1, 0, place) && !StickAt(99, 0, place) &&
              !StickAt(StickIndex("vehicles/su-35bm-e/su-35bm-e_Mesh"), 1, place) && StickAt(StickIndex("vehicles/z11w/z-11w_Mesh"), 0, place),
          "164 the drawn sticks by the aircraft's name: the stick between the knees, the lever to the left; the AH-1Z's none (the game's own hands hold them)");
    Check(stick, "164 a pilot's hand that takes a control near the drawn one is drawn on it till it lets go; one that closes far off never");
    Check(follow, "163 the arms follow the hands at a vehicle's controls, not at a gun's grips");
    float zero[12] = {};
    zero[3] = v.eye[0][0], zero[7] = v.eye[0][1], zero[11] = v.eye[0][2];
    Check(FaceApart(zero, v, eye) > kFaceAlike, "131 and one of no size");
}
}  // namespace

int main() {
    Seats();
    Riding();
    Picture();
    SeatRows();
    Wheels();
    DrawnWheels();
    Handlebars();
    Flying();
    Others();
    Grips();
    OwnActions();
    Gunner();
    SightInSeat();
    std::printf("%d failed\n", g_failed);
    return g_failed;
}
