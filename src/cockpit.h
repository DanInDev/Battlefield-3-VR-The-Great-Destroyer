#pragma once
// A vehicle driven and flown by hand, and the view that rides in it (docs/VEHICLES.md, #24's follow-up). bf3vr.ini "[vehicles] cockpit" or weapon.txt
// "cockpit 1"; off, every seat is as it was.
//
//   - The kind of seat, told from the vehicle's mesh name as the seat's reader has it (seatread.h: "vehicles/growleritv/growleritv_Mesh") and the entry.
//     Only entry 0 of a vehicle the player controls is a driver's; a name not known is no cockpit, so nothing changes in it.
//   - The ride: the vehicle's own camera is the seat, whole (its yaw, pitch and roll), and the head is put on it, turned and moved in the seat's axes: the
//     cabin stands still round the player however the vehicle tips. The way he faced as he sat down is the vehicle's straight ahead.
//   - A wheel: taken by its rim with either grip or both, turned by the hands' own arc, back to straight by itself when let go of. The triggers are the
//     pedals. (From BF4-VR's src/input/drive_wheel.cpp, the same owner's, MIT; new here: the wheel's rake, and a hand that must close on the rim.)
//   - Handlebars (a quad, a motorbike): both grips, the line between the hands turned level, as bars turn.
//   - A flight stick: the right hand closes where it rests and tips from there. Let go, it's centred.
//   - A tank gunner's grip: as the stick, turning the turret and lifting the gun.
//   - A lever: the left hand raises (a helicopter's collective) or pushes (a jet's throttle). Let go, it stays where it was, with a notch at the middle.
//   - The thumbsticks work whatever a hand isn't holding.
//
// Pure: no game, no Windows; tools/cockpittest.cpp. The room's axes are OpenXR's: x right, y up, -z ahead; metres, radians, seconds.
// The pad's axes are measured (docs/VEHICLES.md, docs/research/late-pad.md); where each vehicle's own wheel is isn't yet.

#include <algorithm>
#include <cmath>
#include <cstddef>

namespace cockpit {

constexpr float kPi = 3.14159265358979f;
constexpr float kDeg = kPi / 180.0f;

struct V {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};
struct Q {
    float x = 0.0f, y = 0.0f, z = 0.0f, w = 1.0f;
};
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float Length(V a) { return std::sqrt(a.x * a.x + a.y * a.y + a.z * a.z); }
inline Q Mul(Q a, Q b) {
    return {a.w * b.x + a.x * b.w + a.y * b.z - a.z * b.y, a.w * b.y - a.x * b.z + a.y * b.w + a.z * b.x,
            a.w * b.z + a.x * b.y - a.y * b.x + a.z * b.w, a.w * b.w - a.x * b.x - a.y * b.y - a.z * b.z};
}
inline Q Conj(Q q) { return {-q.x, -q.y, -q.z, q.w}; }
inline V Rotate(Q q, V v) {
    const Q r = Mul(Mul(q, Q{v.x, v.y, v.z, 0.0f}), Conj(q));
    return {r.x, r.y, r.z};
}
inline Q YawTurn(float yaw) { return {0.0f, std::sin(yaw / 2), 0.0f, std::cos(yaw / 2)}; }
inline float Wrap(float a) { return std::remainder(a, 2.0f * kPi); }
inline float Finite(float v) { return std::isfinite(v) ? v : 0.0f; }
inline float Unit(float v) { return std::clamp(Finite(v), -1.0f, 1.0f); }

// ------------------------------------------------------------------- the seat -------------------------------------------------------------------

enum class Kind : unsigned char { kNone, kCar, kBike, kTracked, kHelicopter, kJet, kGunner, kLauncher, kHelmet, kPassenger };
inline const char* KindName(Kind k) {
    switch (k) {
    case Kind::kNone: return "no cockpit";
    case Kind::kCar: return "a wheel";
    case Kind::kBike: return "handlebars";
    case Kind::kTracked: return "an armoured driver's";
    case Kind::kHelicopter: return "a helicopter's stick and collective";
    case Kind::kJet: return "a jet's stick and throttle";
    case Kind::kGunner: return "a roof gun, aimed by the hand";
    case Kind::kLauncher: return "a ground gun's grip";
    case Kind::kPassenger: return "a passenger's seat, his own gun aimed by the hand";
    case Kind::kHelmet: return "a helicopter's gunner, his gun aimed by the look or a hand";
    }
    return "?";
}

// part in name, whatever the letters' case (part itself in small letters).
inline bool Has(const char* name, const char* part) {
    for (; *name; ++name) {
        size_t i = 0;
        while (part[i] && name[i] && (name[i] >= 'A' && name[i] <= 'Z' ? name[i] + ('a' - 'A') : name[i]) == part[i])
            ++i;
        if (!part[i])
            return true;
    }
    return false;
}

// (The growler's name is the log's of 2026-12-26; the others are the vehicles' folders as the level's list has them (AH1Z, Mi28, M1A2, LAV25 ...) or as
// the game calls them, not all seen: one that isn't matched is no cockpit, as before. Told in order: "su-25" before any shorter word.)
struct Named {
    const char* part;
    Kind kind;
};
inline constexpr Named kNames[] = {
    // Launchers on the ground: the sight tube at the eye turns with them, as a turret's sight box does (the TOW's seen 2026-12-26; the Kornet's taken to be the same).
    {"tow2", Kind::kLauncher}, {"kornet", Kind::kLauncher},
    // Air defence on the ground: the gunner's screen at the eye turns with the gun (seen 2026-12-26, #151).
    {"c-ram", Kind::kLauncher}, {"pantsir", Kind::kLauncher},
    // Bars.
    {"quadbike", Kind::kBike}, {"kawasaki", Kind::kBike}, {"klr650", Kind::kBike}, {"dirtbike", Kind::kBike},
    // Tracks, and wheeled armour with a turret: the driver aims the gun.
    {"m1a2", Kind::kTracked}, {"m1abrams", Kind::kTracked}, {"t90", Kind::kTracked}, {"t-90", Kind::kTracked}, {"lav25", Kind::kTracked},
    {"lav_ad", Kind::kTracked}, {"btr90", Kind::kTracked}, {"btr-90", Kind::kTracked}, {"bmp2", Kind::kTracked}, {"bmp-2", Kind::kTracked},
    {"9k22", Kind::kTracked}, {"tunguska", Kind::kTracked}, {"m1128", Kind::kTracked}, {"sprut", Kind::kTracked},
    // Helicopters.
    {"ah1z", Kind::kHelicopter}, {"mi28", Kind::kHelicopter}, {"mi-28", Kind::kHelicopter}, {"ah6", Kind::kHelicopter}, {"z-11", Kind::kHelicopter},
    {"z11", Kind::kHelicopter}, {"venom", Kind::kHelicopter}, {"uh1y", Kind::kHelicopter}, {"ka-60", Kind::kHelicopter}, {"ka60", Kind::kHelicopter},
    // Jets.
    {"f16", Kind::kJet}, {"f18", Kind::kJet}, {"f35", Kind::kJet}, {"a10", Kind::kJet}, {"a-10", Kind::kJet}, {"su-25", Kind::kJet}, {"su25", Kind::kJet},
    {"su-35", Kind::kJet}, {"su35", Kind::kJet},
    // Wheels.
    {"growler", Kind::kCar}, {"vdv", Kind::kCar}, {"humvee", Kind::kCar}, {"hmmwv", Kind::kCar}, {"vodnik", Kind::kCar}, {"rhib", Kind::kCar}, {"aav", Kind::kCar},
    {"dpv", Kind::kCar}, {"skidloader", Kind::kCar},
};

// A transport helicopter's door guns, its second and third seat (the Venom's seen 2026-12-26; the Ka-60's taken to be the same).
inline bool DoorGun(const char* name, int entry) { return name && (entry == 1 || entry == 2) && (Has(name, "venom") || Has(name, "ka-60") || Has(name, "ka60")); }
// The gun on the roof of armour worked from a screen inside, its second seat: the picture turns with the gun, as a turret's (the M1 Abrams', the LAV-25's, the
// armoured Humvee's and the Vodnik's seen 2026-12-26, #159; the others taken to be the same). Not the campaign's own builds ("spec"): its Humvee's gunner
// stands at a real gun, mountgun.h's.
inline bool RoofScreen(const char* name, int entry) {
    if (!name || entry != 1 || Has(name, "spec") || Has(name, "hmg") || Has(name, "lav_ad") || Has(name, "asraad"))
        return false;  // (the last two are anti-air builds in another's folder: their second seats weren't seen)
    for (const char* part : {"m1a2", "m1abrams", "t90", "t-90", "lav25", "bmp2", "bmp-2", "btr90", "btr-90", "humveearmored", "vodnik"})
        if (Has(name, part))
            return true;
    return false;
}
// controls: he controls the vehicle he sits in (seatread::Seat::controls); entry 0 the driver.
inline Kind KindOf(const char* name, int entry, bool controls) {
    if (!name || !controls)
        return Kind::kNone;
    // The gun on an open jeep's roof: the Growler's second seat (seen 2026-12-26) and the VDV buggy's; the one on a boat's bow. Not the Humvee's: mountgun.h's.
    // An AAV's driver has a periscope and no gun: the turret is the second seat's (2026-12-26).
    if (DoorGun(name, entry))
        return Kind::kGunner;
    // An attack helicopter's second seat: the gun under its nose (the Mi-28's seen 2026-12-26, #155; the AH-1Z's taken to be the same).
    if (entry == 1)
        return Has(name, "growler") || Has(name, "vdv") || Has(name, "rhib")     ? Kind::kGunner
               : Has(name, "aav") || RoofScreen(name, entry)                      ? Kind::kLauncher
               : Has(name, "ah1z") || Has(name, "mi28") || Has(name, "mi-28") ? Kind::kHelmet
                                                                                 : Kind::kNone;
    if (entry != 0)
        return Kind::kNone;
    for (const Named& n : kNames)
        if (Has(name, n.part))
            return n.kind;
    return Kind::kNone;
}
// A seat where he keeps his own gun: an open or windowed vehicle's, past those with something of their own (#160). On a server only: the campaign's rides are scenes.
// Not armour's: its passengers have the vehicle's firing ports.
inline bool PassengerSeat(const char* name, int entry) {
    if (!name || entry < 1 || Has(name, "spec"))
        return false;
    for (const char* part : {"growler", "vdv", "rhib", "humvee", "vodnik", "venom", "ka-60", "ka60", "quadbike", "ah6", "z-11", "z11"})
        if (Has(name, part))
            return true;
    return false;
}
// Whether the camera of this seat is the seat's own though it carries the numbers a cutscene's is told by (viewturn::IsScriptedCamera: leftovers in its rows'
// fourth column). A boat's and an AAV's do, at the wheel (2026-12-26, #157): taken for a cutscene's the ride was a film, and the hands took nothing. On a
// server no scene plays in a seat, so there it's every seat's; the campaign's seats have scenes, and stay as they were.
inline bool CameraIsTheSeats(bool server, bool inSeat) { return server && inSeat; }
// The seats whose picture rides whole with the vehicle: every one told. An armoured driver sits in the turret: his camera and the closed sight box round
// it turn with the gun, so riding with it keeps the box still before his face.
inline bool Rides(Kind k) { return k != Kind::kNone; }
// ... and those whose picture keeps to the vehicle's body, not to the game's camera. A roof gunner's camera swings with his gun, and the world with it. A
// driver's sways up to 6 degrees against his jeep and a pilot's takes out an eighth of the pitch and bank (2026-12-26): the cabin swam. Not in a turret.
inline bool KeepsToHull(Kind k) { return Rides(k) && k != Kind::kTracked && k != Kind::kLauncher; }
// ... whose HUD keeps to the game's own camera, not to the body: the sight stands where the gun points.
inline bool SightOnGun(Kind k) { return Rides(k) && (!KeepsToHull(k) || k == Kind::kHelmet); }
// ... and whose gun swings apart from the body as a rule, so that the two pointing elsewhere says nothing against the body's rows.
inline bool GunSwings(Kind k) { return k == Kind::kGunner || k == Kind::kHelmet || k == Kind::kPassenger; }
// ... and where the hands are his own: his gun, his places on the body, his grenades, as on foot.
inline bool OwnHands(Kind k) { return k == Kind::kNone || k == Kind::kPassenger; }
// ... and where the arms of the driver's own body, as drawn, are led by his hands (#163). Not at a gun's grips: there the game's arms hold what the hand aims.
inline bool ArmsFollow(Kind k) { return !OwnHands(k) && k != Kind::kGunner && k != Kind::kLauncher; }
// A pilot's hand that has taken the stick, the collective or the throttle: drawn on the drawn one, as the game's own pilot holds it and moves it (#164), when
// it closed near it; one that closed far off is drawn where it is (the control works wherever the hand closes). Decided as it takes hold, kept till it lets go.
constexpr float kNearStick = 0.35f;  // metres from the game's own hand on the control
struct StickHand {
    bool held = false, on = false;
    bool Step(Kind k, bool holds, float gap) {  // gap: from the hand to the game's own, below 0 not known
        const bool now = holds && (k == Kind::kHelicopter || k == Kind::kJet);
        if (now && !held)
            on = gap >= 0.0f && gap < kNearStick;
        held = now;
        return on = on && now;
    }
};

// A vehicle part's transform in the game's memory (docs/research/vehicle-parts.md: four rows of four, left, up, ahead, place) as a camera's nine numbers:
// right, up, back. False: not a turn.
inline bool HullRows(const float* part, float (&rows)[9]) {
    const V a{part[0], part[1], part[2]}, b{part[4], part[5], part[6]}, c{part[8], part[9], part[10]};
    const auto dot = [](V p, V q) { return p.x * q.x + p.y * q.y + p.z * q.z; };
    const auto isAbout = [](float v, float to) { return std::fabs(v - to) < 0.02f; };  // (never true of a NaN)
    if (!isAbout(dot(a, a), 1) || !isAbout(dot(b, b), 1) || !isAbout(dot(c, c), 1) || !isAbout(dot(a, b), 0) || !isAbout(dot(b, c), 0) || !isAbout(dot(a, c), 0))
        return false;
    const V cross{a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x};
    if (!isAbout(dot(cross, c), 1))
        return false;
    const float out[9] = {-a.x, -a.y, -a.z, b.x, b.y, b.z, -c.x, -c.y, -c.z};
    std::copy(out, out + 9, rows);
    return true;
}
// Where the gun points in the vehicle's axes (radians, right and up positive), from the game's own angles for it (the weapon camera's: yaw turning left
// positive from +z, pitch up).
struct Aim {
    float right = 0.0f, up = 0.0f;
};
inline Aim AimOf(V ahead) { return {std::atan2(ahead.x, -ahead.z), std::asin(std::clamp(Finite(ahead.y), -1.0f, 1.0f))}; }
inline Aim GunInHull(const float (&hull)[9], float yaw, float pitch) {
    const V f{-std::sin(yaw) * std::cos(pitch), std::sin(pitch), std::cos(yaw) * std::cos(pitch)};
    return AimOf({f.x * hull[0] + f.y * hull[1] + f.z * hull[2], f.x * hull[3] + f.y * hull[4] + f.z * hull[5], f.x * hull[6] + f.y * hull[7] + f.z * hull[8]});
}
// Where the head looks in the body's axes: head its turn in the seat, shown the rows the picture is made from (the body's, or levelled).
inline Aim LookInHull(const float (&hull)[9], const float (&shown)[9], Q head) {
    const V f = Rotate(head, {0.0f, 0.0f, -1.0f});
    const V w{f.x * shown[0] + f.y * shown[3] + f.z * shown[6], f.x * shown[1] + f.y * shown[4] + f.z * shown[7], f.x * shown[2] + f.y * shown[5] + f.z * shown[8]};
    return AimOf({w.x * hull[0] + w.y * hull[1] + w.z * hull[2], w.x * hull[3] + w.y * hull[4] + w.z * hull[5], w.x * hull[6] + w.y * hull[7] + w.z * hull[8]});
}
// A level horizon for who gets queasy ([vehicles] level_horizon, #149): share of the vehicle's pitch and roll taken out of its rows (right, up, back), 0 none,
// 1 all: the horizon stays level and the cabin tips round him. Its heading stays. Fades out as the nose nears straight up or down (70 to 85 degrees) and as
// the vehicle nears its side (60 to 90) and over: there is no level that a loop or a roll doesn't jump through.
inline void Steady(float (&rows)[9], float share) {
    const V ahead{-rows[6], -rows[7], -rows[8]};
    const float flat = std::sqrt(ahead.x * ahead.x + ahead.z * ahead.z);
    const auto fade = [](float v, float none, float full) { return std::clamp((v - none) / (full - none), 0.0f, 1.0f); };
    share = std::clamp(Finite(share), 0.0f, 1.0f) * fade(flat, 0.087f, 0.34f) * fade(rows[4], 0.0f, 0.5f);
    if (!(share > 0.0f))
        return;
    // The turn from the level rows (same heading) to the vehicle's, as an axis and an angle, and only a part of it kept.
    const V b{-ahead.x / flat, 0.0f, -ahead.z / flat}, r{b.z, 0.0f, -b.x};
    const float level[9] = {r.x, r.y, r.z, 0.0f, 1.0f, 0.0f, b.x, b.y, b.z};
    float t[3][3];  // (each vehicle row in the level frame)
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            t[i][j] = rows[3 * i] * level[3 * j] + rows[3 * i + 1] * level[3 * j + 1] + rows[3 * i + 2] * level[3 * j + 2];
    V axis{t[1][2] - t[2][1], t[2][0] - t[0][2], t[0][1] - t[1][0]};
    const float sine = std::sqrt(axis.x * axis.x + axis.y * axis.y + axis.z * axis.z);
    if (sine < 1e-5f)
        return;  // (level already)
    const float angle = std::atan2(sine, t[0][0] + t[1][1] + t[2][2] - 1.0f) * (1.0f - share);
    axis = {axis.x / sine, axis.y / sine, axis.z / sine};
    const float s = std::sin(angle), c = std::cos(angle);
    for (int i = 0; i < 3; ++i) {
        // (Rodrigues: the level frame's own axis i turned by that angle, then out into the world.)
        const V e{i == 0 ? 1.0f : 0.0f, i == 1 ? 1.0f : 0.0f, i == 2 ? 1.0f : 0.0f};
        const float along = (i == 0 ? axis.x : i == 1 ? axis.y : axis.z) * (1.0f - c);
        const V n{e.x * c + (axis.y * e.z - axis.z * e.y) * s + axis.x * along, e.y * c + (axis.z * e.x - axis.x * e.z) * s + axis.y * along,
                  e.z * c + (axis.x * e.y - axis.y * e.x) * s + axis.z * along};
        for (int k = 0; k < 3; ++k)
            rows[3 * i + k] = n.x * level[k] + n.y * level[3 + k] + n.z * level[6 + k];
    }
}

// The view's edge darkened while the vehicle turns ([vehicles] dark_edge, #150): how much, 0 to 1. Nothing below 8 degrees a second, all of it from 40;
// it comes within a tenth of a second or so and leaves over half a second. A step faster than any vehicle turns (360 degrees a second, and 2 for a late
// picture) is another seat, or its direction read another way, not a turn.
struct EdgeDark {
    bool have = false;
    float rows[9] = {};
    float rate = 0.0f, now = 0.0f;
};
// rows: the picture's own turn without the head (right, up, back); null: no vehicle.
inline float StepEdgeDark(EdgeDark& e, const float* rows, float dt) {
    if (!(dt > 0.0f))
        return e.now;
    dt = std::min(dt, 0.1f);
    float turned = 0.0f;
    if (rows && e.have) {
        // (By the difference of the rows, not by an arc cosine: a tenth of a degree would drown in a float's rounding.)
        float sum = 0.0f;
        for (int i = 0; i < 9; ++i)
            sum += (rows[i] - e.rows[i]) * (rows[i] - e.rows[i]);
        turned = 2.0f * std::asin(std::min(std::sqrt(sum / 8.0f), 1.0f)) / kDeg;
        if (!(turned <= 360.0f * dt + 2.0f))
            turned = 0.0f, e.rate = 0.0f;
    }
    e.have = rows != nullptr;
    if (rows)
        std::copy(rows, rows + 9, e.rows);
    else
        e.rate = 0.0f;
    e.rate += (turned / dt - e.rate) * (1.0f - std::exp(-dt / 0.08f));
    const float want = std::clamp((e.rate - 8.0f) / 32.0f, 0.0f, 1.0f);
    e.now += (want - e.now) * (1.0f - std::exp(-dt / (want > e.now ? 0.1f : 0.5f)));
    if (!(e.now >= 0.004f) && want <= 0.0f)
        e.now = 0.0f;
    return e.now;
}

// Whether these rows are a driver's or a pilot's vehicle at all: his camera looks along it (the game's sway is under 10 degrees). In a vehicle whose first
// part is something else (a jet's, a boat's weren't looked at) the picture then stays with the game's camera, as before.
inline bool BodyFits(const float (&hull)[9], float yaw, float pitch) {
    const Aim off = GunInHull(hull, yaw, pitch);
    return std::fabs(off.right) < 0.52f && std::fabs(off.up) < 0.52f;  // (30 degrees)
}

// Multiplayer's own hand actions (mpactions.h) left to who sits here. The scoreboard's button always. Spotting, a free left hand pointed and its
// trigger pulled: not where that trigger is the brake, nor with that hand on the controls. The knife's thrust: on foot only.
struct HandActions {
    bool board = true, spot = true, knife = true;
};
inline HandActions ActionsIn(Kind k, bool leftHolds) {
    if (OwnHands(k))
        return {};
    return {true, k != Kind::kCar && k != Kind::kBike && !leftHolds, false};
}

// ------------------------------------------------------------------- the ride -------------------------------------------------------------------

// Where the player sat down: the vehicle's straight ahead and its eye, in the room.
struct Ride {
    bool on = false;
    float yaw = 0.0f;
    V at;
};
// The head's place taken as he sits down, and again after a recenter; kept while it lasts. headYaw: turning left positive. True as it's taken.
inline bool StepRide(Ride& r, bool riding, bool again, float headYaw, V head, bool tracked) {
    if (!riding) {
        r = {};
        return false;
    }
    if (r.on && !again)
        return false;
    if (!tracked || !std::isfinite(headYaw) || !std::isfinite(Length(head))) {
        return false;  // (not known this frame: at the next)
    }
    r.on = true, r.yaw = headYaw, r.at = head;
    return true;
}
// A place and a turn of the room in the seat's axes: from the eye as he sat down, -z the vehicle's ahead.
inline V ToSeat(const Ride& r, V p) { return Rotate(YawTurn(-r.yaw), p - r.at); }
inline Q ToSeat(const Ride& r, Q q) { return Mul(YawTurn(-r.yaw), q); }

// Whether a camera's rows as built (nine numbers) are the ones the mod left in it at the last build, not the vehicle's own of this one: every one of them
// the same. Never by the heading alone, as on foot (headmove::ArmRowsStale): a gun lifted, a nose pulled up or a roll keeps the heading, and the picture
// stood still while the cabin tipped out of it (the bench, 2026-12-26).
inline bool RowsLeft(const float* built, const float* left) {
    for (int i = 0; i < 9; ++i)
        if (!(std::fabs(built[i] - left[i]) < 2e-5f))
            return false;
    return true;
}

// ---- The game's own sight and screens (#152) ----
// The game hangs a vehicle's sight, its pitch lines and an anti-air gun's black screen before its camera: a mesh a hand's breadth from each eye, placed by that
// camera, which the mod has turned to the head. A built picture: its camera's rows as drawn (right, up, back), the seat's own, and where each eye was.
struct FaceView {
    float rows[9] = {}, seat[9] = {}, eye[2][3] = {};
};
constexpr float kFaceReach = 0.6f;    // metres from the eye
constexpr float kFaceAlike = 0.002f;  // how near its axes must be to the picture's: a tenth of a degree
// How far a mesh's axes (rows of three with its place fourth, any size, either way round) are from that picture's: the largest part; 9 for one that isn't before
// an eye. eye: which.
inline float FaceApart(const float* m, const FaceView& v, int& eye) {
    float best = 9.0f;
    for (int e = 0; e < 2; ++e) {
        const float d[3] = {m[3] - v.eye[e][0], m[7] - v.eye[e][1], m[11] - v.eye[e][2]};
        const float far2 = d[0] * d[0] + d[1] * d[1] + d[2] * d[2];
        if (!(far2 < kFaceReach * kFaceReach))
            continue;
        const float aside = std::fabs(d[0] * v.rows[0] + d[1] * v.rows[1] + d[2] * v.rows[2]);
        if (aside < best)
            best = aside, eye = e;
    }
    if (best >= 9.0f)
        return 9.0f;
    float apart = 0.0f;
    for (int a = 0; a < 3; ++a) {
        const float size = std::sqrt(m[a] * m[a] + m[4 + a] * m[4 + a] + m[8 + a] * m[8 + a]);
        if (!(size > 1e-6f) || !std::isfinite(size))
            return 9.0f;
        const float way = m[a] * v.rows[3 * a] + m[4 + a] * v.rows[3 * a + 1] + m[8 + a] * v.rows[3 * a + 2] < 0.0f ? -size : size;
        for (int i = 0; i < 3; ++i)
            apart = std::max(apart, std::fabs(m[4 * i + a] / way - v.rows[3 * a + i]));
    }
    return apart;
}
// Such a mesh turned about that eye from the head's direction to the seat's.
inline void FaceToSeat(float* m, const FaceView& v, int eye) {
    float turn[3][3];
    for (int i = 0; i < 3; ++i)
        for (int j = 0; j < 3; ++j)
            turn[i][j] = v.seat[i] * v.rows[j] + v.seat[3 + i] * v.rows[3 + j] + v.seat[6 + i] * v.rows[6 + j];
    for (int c = 0; c < 4; ++c) {
        float p[3];
        for (int i = 0; i < 3; ++i)
            p[i] = m[4 * i + c] - (c == 3 ? v.eye[eye][i] : 0.0f);
        for (int i = 0; i < 3; ++i)
            m[4 * i + c] = turn[i][0] * p[0] + turn[i][1] * p[1] + turn[i][2] * p[2] + (c == 3 ? v.eye[eye][i] : 0.0f);
    }
}

// A door gunner sits facing out of his door: for him the helicopter's rows turned a quarter to that side, 1 its right, -1 its left, 0 not a door's seat. The
// Venom's second seat is at the right door, its third at the left (seen 2026-12-26). By the seat, not by where the gun points: that may be anywhere, let go.
// The two passengers behind them face out of a door too: in the Venom the fourth seat right, the fifth left; in the Ka-60 the other way about (both seen the same
// day, #160).
inline int DoorSide(const char* name, int entry) {
    const bool behind = (entry == 3 || entry == 4) && DoorGun(name, 1);
    const int side = entry % 2 ? 1 : -1;
    return DoorGun(name, entry) ? side : behind ? (Has(name, "venom") ? side : -side) : 0;
}
inline void FaceOut(float (&rows)[9], int side) {
    if (!side)
        return;
    const float s = side > 0 ? 1.0f : -1.0f;
    for (int i = 0; i < 3; ++i) {
        const float right = rows[i], back = rows[6 + i];
        rows[i] = s * back, rows[6 + i] = -s * right;
    }
}

// The rows the mod left in the camera at its last builds. The game hands back not only the last one's: with the head turning fast an older one's came, was
// taken for the gun's own direction, and straight ahead jumped 46 degrees and stayed 21 off (the C-RAM, 2026-12-26).
struct LeftRows {
    static constexpr int kKept = 32;  // (over 0.2 s of builds)
    float rows[kKept][9] = {};
    int count = 0, next = 0;
    void Add(const float* r) {
        for (int i = 0; i < 9; ++i)
            rows[next][i] = r[i];
        next = (next + 1) % kKept;
        count = std::min(count + 1, kKept);
    }
    bool Has(const float* built) const {
        for (int i = 0; i < count; ++i)
            if (RowsLeft(built, rows[i]))
                return true;
        return false;
    }
};

// A turret's or gun's own direction lurching while it turns one way (#154): in some sessions on a server the client turns it four times too fast and is
// pulled back about ten times a second. Told from the direction as the game gives it each picture, a turn back of over a degree and on again counted once.
struct Lurch {
    static constexpr float kBack = 1.0f * kDeg, kSpan = 1.0f;  // (a turn back at least this far in one second's steps)
    static constexpr int kMany = 5;                            // turns back in a second: no hand on a grip does that, the bench's lurch 8 to 10
    float yaw = 0.0f, back = 0.0f, on = 0.0f, time = 0.0f;
    int turns = 0;
    bool known = false, backing = false;
    // now: this picture's direction (radians); dt since the last (s). True once a second at most, while it lurches; times: how many turns back in it.
    bool Step(float now, float dt, int& times) {
        times = 0;
        if (!std::isfinite(now) || !std::isfinite(dt) || dt < 0.0f || dt > 0.5f || !known) {
            *this = Lurch{};
            yaw = std::isfinite(now) ? now : 0.0f, known = std::isfinite(now);
            return false;
        }
        const float step = Wrap(now - yaw);
        yaw = now;
        // (on: the way this second goes as a whole; a step against it is a turn back)
        on += step, time += dt;
        const bool against = step * on < 0.0f;
        back = against ? back + std::fabs(step) : 0.0f;
        if (against && !backing && back > kBack)
            backing = true, ++turns;
        else if (!against)
            backing = false;
        if (time < kSpan)
            return false;
        times = turns;
        on = 0.0f, time = 0.0f, turns = 0, back = 0.0f, backing = false;
        return times >= kMany;
    }
};

// How far the head may go from the seat's eye (metres): past it the picture stays, so nobody leans out through the vehicle's skin.
constexpr float kLeanMost = 0.5f;
// The head's move in the seat put on the vehicle's camera (rows right, up, back, four floats each, as the game built it): the world's.
inline void LeanWorld(const float* rows, V seat, float* world) {
    const float reach = Length(seat);
    if (!std::isfinite(reach)) {
        world[0] = world[1] = world[2] = 0.0f;
        return;
    }
    if (reach > kLeanMost)
        seat = seat * (kLeanMost / reach);
    for (int i = 0; i < 3; ++i)
        world[i] = seat.x * rows[i] + seat.y * rows[4 + i] + seat.z * rows[8 + i];
}

// ------------------------------------------------------------------- the hands ------------------------------------------------------------------

// One hand in the seat's axes.
struct Hand {
    bool tracked = false;
    float squeeze = 0.0f;
    V at;
    Q turn;
    Q points;  // where its controller points (the aim pose; the grip's own ahead is tilted far down from it)
};
// A grip closed past kClose and open under kOpen; fresh the frame it closes. A hand that came into the seat closed has closed on nothing.
constexpr float kClose = 0.6f, kOpen = 0.4f;
struct Grip {
    bool closed = false, known = false;
};
inline bool StepGrip(Grip& g, const Hand& h) {
    const bool was = g.closed;
    g.closed = h.tracked && Finite(h.squeeze) > (was ? kOpen : kClose);
    const bool fresh = g.closed && !was && g.known;
    g.known = true;
    return fresh;
}

struct Box {
    V least, most;
};
inline bool In(const Box& b, V p) {
    return p.x >= b.least.x && p.x <= b.most.x && p.y >= b.least.y && p.y <= b.most.y && p.z >= b.least.z && p.z <= b.most.z;
}

struct WheelConfig {
    V centre{0.0f, -0.35f, -0.42f};  // from the eye; a guess (WheelOf has the measured ones), so two hands on it show where it is
    float rake = 25.0f * kDeg;       // its top leans away from the driver
    float reach = 0.34f;             // a hand closes on it within this of its middle
    float least = 0.05f;             // a hand nearer the middle than this turns nothing
    float lock = 135.0f * kDeg;      // turned this far, the game's whole steering
    float back = 300.0f * kDeg;      // its way back to straight, a second
    bool measured = false;           // the drawn wheel's own: it stays there, wherever on its rim the hands hold it
    float rim = 0.0f;                // the drawn rim's radius (0: not measured)
};
// The drawn wheels, from both eyes' pictures of each driver's seat (2026-12-26, #162: a ring fitted to the rim, to some 5 pixels of 2900, about a
// centimetre): the middle from the driver's eye, and the rake. Their rims are 16 to 22 cm out.
struct WheelPlace {
    const char* part;
    V centre;
    float rake;
    float rim;
};
inline constexpr WheelPlace kWheels[] = {
    {"growler", {0.08f, -0.47f, -0.29f}, 17.0f * kDeg, 0.165f},
    {"vdv", {0.01f, -0.32f, -0.28f}, 31.0f * kDeg, 0.176f},
    {"rhib", {0.00f, -0.60f, -0.20f}, 28.0f * kDeg, 0.185f},
    {"humvee", {0.00f, -0.41f, -0.19f}, 19.0f * kDeg, 0.173f}, {"hmmwv", {0.00f, -0.41f, -0.19f}, 19.0f * kDeg, 0.173f},
    {"vodnik", {0.01f, -0.53f, -0.37f}, 49.0f * kDeg, 0.218f},
};
// The wheel of the vehicle of this name: which of kWheels, -1 none measured.
inline int WheelIndex(const char* name) {
    for (int i = 0; name && i < static_cast<int>(std::size(kWheels)); ++i)
        if (Has(name, kWheels[i].part))
            return i;
    return -1;
}
inline WheelConfig WheelOf(int index) {
    WheelConfig c;
    if (index >= 0 && index < static_cast<int>(std::size(kWheels)))
        c.centre = kWheels[index].centre, c.rake = kWheels[index].rake, c.rim = kWheels[index].rim, c.measured = true;
    return c;
}
// The drawn stick and collective or throttle of a pilot's seat (#164), each its grip's middle from the pilot's eye, from both eyes' pictures (2026-12-27; the
// AH-1Z's have the game's own hands on them: StickHand). They barely move when flown.
struct StickPlace {
    const char* part;
    V stick, lever;
};
inline constexpr StickPlace kSticks[] = {
    {"f18", {0.00f, -0.53f, -0.08f}, {-0.29f, -0.62f, 0.07f}},
    {"mi28", {0.00f, -0.59f, -0.17f}, {-0.25f, -0.58f, -0.08f}},
    {"su-35", {}, {-0.45f, -0.41f, -0.10f}},  // (its model has no stick)
    {"venom", {0.00f, -0.45f, -0.45f}, {}},   // (the lever beside the pilot is on the right, the other seat's)
    {"ka-60", {-0.03f, -0.39f, -0.34f}, {-0.31f, -0.78f, -0.23f}},
    {"z-11", {0.05f, -0.49f, -0.47f}, {-0.20f, -0.82f, -0.37f}},  // (its lever to some 5 cm: it's in the dark)
    {"ah6", {0.00f, -0.52f, -0.27f}, {-0.24f, -0.78f, -0.23f}},
};
inline int StickIndex(const char* name) {
    for (int i = 0; name && i < static_cast<int>(std::size(kSticks)); ++i)
        if (Has(name, kSticks[i].part))
            return i;
    return -1;
}
// The drawn control of a side (0 the lever, 1 the stick) of the aircraft of that index; false: not measured.
inline bool StickAt(int index, int side, V& at) {
    if (index < 0 || index >= static_cast<int>(std::size(kSticks)))
        return false;
    const V& place = side == 1 ? kSticks[index].stick : kSticks[index].lever;
    if (place.y == 0.0f)
        return false;  // (none drawn there)
    at = place;
    return true;
}
struct Wheel {
    V centre;
    bool held[2] = {};
    bool pair = false;
    bool placed = false;  // its middle taken from the hands, till both let go
    float hand[2] = {}, line = 0.0f;
    float angle = 0.0f;  // turning left positive
};
// A place on the wheel's own face: right, and up along its rake.
inline void OnFace(const WheelConfig& c, V from, float& right, float& up) {
    right = from.x;
    up = from.y * std::cos(c.rake) - from.z * std::sin(c.rake);
}
// The place on the drawn rim nearest to a hand's (#163: a hand that holds the wheel is drawn there, however near it closed); p itself where it's not known.
inline V OnRim(const WheelConfig& c, V p) {
    float right, up;
    OnFace(c, p - c.centre, right, up);
    const float out = std::hypot(right, up);
    if (!(c.rim > 0.0f) || !(out > 0.01f))
        return p;
    right *= c.rim / out, up *= c.rim / out;
    return {c.centre.x + right, c.centre.y + up * std::cos(c.rake), c.centre.z - up * std::sin(c.rake)};
}
// fresh: a grip closed this frame. Returns the steering, right positive.
inline float StepWheel(Wheel& w, const WheelConfig& c, const Hand (&hands)[2], const Grip (&grips)[2], const bool (&fresh)[2], float dt) {
    if (!w.held[0] && !w.held[1])
        w.centre = c.centre;
    float right[2], up[2], turn = 0.0f;
    bool was[2] = {w.held[0], w.held[1]};
    for (int h = 0; h < 2; ++h) {
        if (!grips[h].closed)
            w.held[h] = false;
        else if (fresh[h] && Length(hands[h].at - w.centre) <= c.reach)
            w.held[h] = true;
    }
    const bool pair = w.held[0] && w.held[1];
    if (pair && !w.placed && !c.measured) {
        // Both on it: its middle is between them, whatever the drawn wheel's place. Only the first time since it was free: hand over hand the two
        // meet on one side of it, and their middle is not its own.
        w.centre = (hands[0].at + hands[1].at) * 0.5f;
        w.placed = true;
    }
    for (int h = 0; h < 2; ++h)
        OnFace(c, hands[h].at - w.centre, right[h], up[h]);
    if (pair) {
        const float line = std::atan2(up[1] - up[0], right[1] - right[0]);
        if (w.pair)
            turn = Wrap(line - w.line);
        w.line = line;
    }
    for (int h = 0; h < 2; ++h) {
        const bool usable = w.held[h] && std::hypot(right[h], up[h]) >= c.least;
        const float around = usable ? std::atan2(up[h], right[h]) : 0.0f;
        if (usable && was[h] && !pair && !w.pair)
            turn = Wrap(around - w.hand[h]);
        w.hand[h] = usable ? around : w.hand[h];
    }
    w.pair = pair;
    if (w.held[0] || w.held[1]) {
        w.angle = std::clamp(w.angle + Finite(turn), -c.lock, c.lock);
    } else {
        const float back = std::min(std::fabs(w.angle), c.back * dt);
        w.angle -= w.angle > 0.0f ? back : -back;
        w.centre = c.centre;
        w.placed = false;
    }
    return -w.angle / c.lock;
}

// Handlebars: the line from the left hand to the right one, seen from above, against the seat's own right.
struct Bars {
    bool held = false;
    float from = 0.0f;
};
constexpr float kBarsMost = 35.0f * kDeg;
inline float StepBars(Bars& b, const Hand (&hands)[2], const Grip (&grips)[2]) {
    const V line = hands[1].at - hands[0].at;
    if (!grips[0].closed || !grips[1].closed || std::hypot(line.x, line.z) < 0.15f) {
        b.held = false;
        return 0.0f;
    }
    // (Turned right, the right hand comes back towards the rider: +z.)
    const float yaw = std::atan2(line.z, line.x);
    if (!b.held)
        b.held = true, b.from = yaw;
    return std::clamp(Wrap(yaw - b.from) / kBarsMost, -1.0f, 1.0f);
}

// A flight stick: how far the hand has tipped since it closed. forward and right, each -1 to 1.
struct Stick {
    bool held = false;
    Q from;
};
constexpr Box kStickBox{{-0.35f, -0.95f, -0.75f}, {0.50f, -0.12f, 0.12f}};
constexpr float kStickDead = 1.5f * kDeg, kStickMost = 22.0f * kDeg, kStickCurve = 0.35f;
// Nothing in the dead zone, all at most, finer near the middle.
inline float StickShape(float angle) {
    const float a = std::fabs(Finite(angle));
    if (a <= kStickDead)
        return 0.0f;
    const float s = std::min(1.0f, (a - kStickDead) / (kStickMost - kStickDead));
    const float out = s * (1.0f - kStickCurve) + s * s * s * kStickCurve;
    return angle < 0.0f ? -out : out;
}
inline void StepStick(Stick& s, const Hand& hand, const Grip& grip, bool fresh, float& forward, float& right) {
    forward = right = 0.0f;
    if (!grip.closed)
        s.held = false;
    else if (fresh && In(kStickBox, hand.at))
        s.held = true, s.from = hand.turn;
    if (!s.held)
        return;
    const V up = Rotate(Mul(hand.turn, Conj(s.from)), {0.0f, 1.0f, 0.0f});
    forward = StickShape(std::atan2(-up.z, up.y));
    right = StickShape(std::atan2(up.x, up.y));
}

// A gun that goes where the hand points: from where each pointed as the grip closed, so nothing jumps. The game's gun has only a speed (the pad's right
// stick), so the stick pushes until it's there, the harder the further off.
struct Pointed {
    bool held = false;
    Aim hand, gun;
};
constexpr float kGunFull = 14.0f * kDeg, kGunThere = 0.25f * kDeg;  // full speed from this far off; there within this
constexpr float kGunLeast = 0.25f;  // under about 0.15 the game moves a vehicle's gun not at all: it stood 2 degrees short (the bench, 2026-12-26)
constexpr float kGunUpMost = 70.0f * kDeg;                        // (a hand pointed straight up has no heading)
inline float GunSpeed(float off) {
    const float a = std::fabs(Finite(off));
    return a <= kGunThere ? 0.0f : std::copysign(kGunLeast + (1.0f - kGunLeast) * std::min(1.0f, a / kGunFull), off);
}
// around: the gun turns all the way round, so the short way may lead behind; else it goes back through the front, never to its stop and on against it.
inline void StepPointed(Pointed& p, const Hand& hand, const Grip& grip, bool fresh, bool known, Aim gun, bool around, float& right, float& up) {
    right = up = 0.0f;
    if (!grip.closed) {
        p.held = false;
        return;
    }
    const Aim now = AimOf(Rotate(hand.points, {0.0f, 0.0f, -1.0f}));
    if (fresh && known && std::fabs(now.up) < kGunUpMost)
        p.held = true, p.hand = now, p.gun = gun;
    if (!p.held || !known || std::fabs(now.up) >= kGunUpMost)
        return;  // (not known this moment: the gun rests)
    // (With stops: turned past one the hand leans on it, never round to the other side.)
    const float turned = Wrap(now.right - p.hand.right), to = around ? Wrap(p.gun.right + turned) : p.gun.right + turned;
    right = GunSpeed(around ? Wrap(to - gun.right) : to - gun.right);
    up = GunSpeed(p.gun.up + now.up - p.hand.up - gun.up);
}

// A helicopter's gun is kept still in the world by the game, so with the helicopter turning (75 degrees a second in a bank, 2026-12-26) it hung 9 to 12
// degrees behind the look. How fast the direction it points slides in the vehicle's axes, from the body's rows of this frame and the last, smoothed.
struct Slide {
    bool have = false;
    float hull[9] = {};
    Aim rate;
    Aim Step(const float (&now)[9], float yaw, float pitch, float dt) {
        if (have && dt > 0.0005f && dt < 0.1f) {
            const Aim a = GunInHull(now, yaw, pitch), b = GunInHull(hull, yaw, pitch);
            const float part = dt / (dt + 0.07f), most = 3.5f;  // (200 degrees a second: more is the body read anew elsewhere, not turned)
            const float right = Wrap(a.right - b.right) / dt, up = (a.up - b.up) / dt;
            if (std::fabs(right) < most && std::fabs(up) < most)
                rate.right += (right - rate.right) * part, rate.up += (up - rate.up) * part;
        } else {
            rate = {};
        }
        std::copy(now, now + 9, hull);
        have = true;
        return rate;
    }
};
constexpr float kRoofSpeed = 73.0f * kDeg;  // a roof gun's and a door gun's
constexpr float kChinSpeed = 88.0f * kDeg;  // the Mi-28's gun at full stick, a second (measured)

// A lever that stays where it's left: -1 to 1, a notch at 0.
struct Lever {
    bool held = false;
    float hand = 0.0f, from = 0.0f;
    float at = 0.0f;
};
constexpr Box kLeverBox{{-0.70f, -0.95f, -0.70f}, {0.10f, -0.12f, 0.25f}};
constexpr float kLeverTravel = 0.15f;  // metres from the notch to either end
constexpr float kNotch = 0.10f;
// raised: up is more (a collective); else ahead is more (a throttle).
inline float StepLever(Lever& l, const Hand& hand, const Grip& grip, bool fresh, bool raised) {
    const float along = raised ? hand.at.y : -hand.at.z;
    if (!grip.closed)
        l.held = false;
    else if (fresh && In(kLeverBox, hand.at))
        l.held = true, l.hand = along, l.from = l.at;
    if (l.held)
        l.at = std::clamp(l.from + Finite(along - l.hand) / kLeverTravel, -1.0f, 1.0f);
    return std::fabs(l.at) < kNotch ? 0.0f : l.at;
}

// ------------------------------------------------------------------ all of it -------------------------------------------------------------------

struct Input {
    Hand hand[2];                     // left, right, in the seat's axes
    float trigger[2] = {};
    float leftX = 0.0f, leftY = 0.0f, rightX = 0.0f, rightY = 0.0f;  // the thumbsticks
    float dt = 0.0f;
    bool invertPitch = false;
    bool gunKnown = false;            // where the game's gun points in the vehicle's axes (a roof gunner's), read this frame
    Aim gun;
    bool lookKnown = false;           // where the head looks in the same axes (a helicopter's gunner's)
    Aim look;
    Aim slide;                        // how fast a gun that stays still in the world slides in those axes, radians a second, the helicopter turning (Slide)
    bool door = false;                // a door gun: it has stops
    WheelConfig wheel;                // where the car's or the boat's wheel is
};
struct Out {
    bool on = false;             // the game's sticks are these
    float leftX = 0.0f, leftY = 0.0f, rightX = 0.0f, rightY = 0.0f;
    bool look = false;           // rightX and rightY are the vehicle's (else the right stick isn't sent)
    bool fire = true;            // the right trigger is still the gun's
    bool took[2] = {}, left[2] = {};  // a hand closed on a control, or let go of one, this frame (its click)
    bool notch = false;          // the lever came into its notch in the hand
};
struct State {
    Kind kind = Kind::kNone;
    Grip grip[2];
    Wheel wheel;
    Bars bars;
    Stick stick;
    Lever lever;
    Pointed gun[2];
    bool holds[2] = {};
    bool notched = true;
};
constexpr float kThumbDead = 0.12f, kPedalDead = 0.05f;
inline float Thumb(float v) {
    const float a = std::fabs(Unit(v));
    return a <= kThumbDead ? 0.0f : std::copysign((a - kThumbDead) / (1.0f - kThumbDead), v);
}
inline float Pedal(float v) {
    const float a = std::clamp(Finite(v), 0.0f, 1.0f);
    return a <= kPedalDead ? 0.0f : (a - kPedalDead) / (1.0f - kPedalDead);
}
// The larger of the two: a thumbstick left alone never takes away from a control.
inline float Either(float a, float b) { return std::fabs(a) >= std::fabs(b) ? a : b; }

// A grip closed in the cockpit is the cockpit's till it opens, also once he has got out: the places on the body (the sling, the hip, the knife, the
// grenade) lie where the stick and the lever are taken, and a hand still closed as he stands beside the vehicle takes nothing there either.
struct OwnGrip {
    bool own = false;
    bool Step(bool rides, bool closed) {
        own = rides || (own && closed);
        return own;
    }
};

inline Out Step(State& s, Kind kind, const Input& in) {
    Out out;
    if (kind != s.kind) {
        s = {};
        s.kind = kind;
    }
    if (kind == Kind::kNone)
        return out;
    const float dt = std::clamp(Finite(in.dt), 0.0f, 0.1f);
    bool fresh[2];
    for (int h = 0; h < 2; ++h)
        fresh[h] = StepGrip(s.grip[h], in.hand[h]);
    bool holds[2] = {};
    out.on = true;
    out.leftX = Thumb(in.leftX), out.leftY = Thumb(in.leftY);
    switch (kind) {
    case Kind::kCar:
    case Kind::kBike: {
        float steer = 0.0f;
        if (kind == Kind::kCar) {
            steer = StepWheel(s.wheel, in.wheel, in.hand, s.grip, fresh, dt);
            holds[0] = s.wheel.held[0], holds[1] = s.wheel.held[1];
        } else {
            steer = StepBars(s.bars, in.hand, s.grip);
            holds[0] = holds[1] = s.bars.held;
        }
        out.leftX = holds[0] || holds[1] ? steer : Either(out.leftX, steer);
        out.leftY = Either(Pedal(in.trigger[1]) - Pedal(in.trigger[0]), out.leftY);
        out.fire = false;  // (the right trigger is the throttle)
        break;
    }
    case Kind::kHelicopter:
    case Kind::kJet: {
        float forward = 0.0f, right = 0.0f;
        StepStick(s.stick, in.hand[1], s.grip[1], fresh[1], forward, right);
        const float lever = StepLever(s.lever, in.hand[0], s.grip[0], fresh[0], kind == Kind::kHelicopter);
        holds[0] = s.lever.held, holds[1] = s.stick.held;
        const bool notched = lever == 0.0f;
        out.notch = s.lever.held && notched && !s.notched;
        s.notched = notched;
        // The left stick's sideways are the pedals (yaw); its up and down the lever while the thumb pushes.
        out.leftY = out.leftY != 0.0f ? out.leftY : lever;
        // Ahead on the stick puts the nose down: the pad's stick pushed up, as the game has it unless inverted.
        const float pitch = Either(forward, Thumb(in.rightY));
        out.rightX = Either(right, Thumb(in.rightX));
        out.rightY = in.invertPitch ? -pitch : pitch;
        out.look = true;
        break;
    }
    case Kind::kLauncher:
    case Kind::kTracked: {
        // A gunner's grip: the right hand closes where it rests; tipped to a side the turret turns that way, the further the faster, tipped back the gun
        // lifts. The left thumb drives and the right trigger fires.
        float forward = 0.0f, right = 0.0f;
        StepStick(s.stick, in.hand[1], s.grip[1], fresh[1], forward, right);
        holds[1] = s.stick.held;
        if (kind == Kind::kLauncher)
            out.leftX = out.leftY = 0.0f;  // (nothing to drive)
        out.rightX = Either(right, Thumb(in.rightX));
        out.rightY = Either(in.invertPitch ? forward : -forward, Thumb(in.rightY));
        out.look = true;
        break;
    }
    case Kind::kGunner: {
        // The hand whose grip closes on the gun points it; the right one when both do. The right thumb turns it too.
        float right[2], up[2];
        for (int h = 0; h < 2; ++h) {
            StepPointed(s.gun[h], in.hand[h], s.grip[h], fresh[h], in.gunKnown, in.gun, !in.door, right[h], up[h]);
            // (A hand on the gun keeps it with the vehicle; let go, it stays where it points in the world, as the game has it.)
            if (s.gun[h].held && in.gunKnown)
                right[h] -= Finite(in.slide.right) / kRoofSpeed, up[h] -= Finite(in.slide.up) / kRoofSpeed;
            holds[h] = s.gun[h].held;
        }
        const int h = holds[1] || !holds[0] ? 1 : 0;
        out.leftX = out.leftY = 0.0f;
        out.rightX = Either(right[h], Thumb(in.rightX));
        out.rightY = Either(up[h], Thumb(in.rightY));
        out.look = true;
        break;
    }
    case Kind::kHelmet: {
        // The gun goes where he looks, as with a helmet sight; while a hand holds it, where that hand points, and the eyes are free.
        float right[2], up[2];
        for (int h = 0; h < 2; ++h) {
            StepPointed(s.gun[h], in.hand[h], s.grip[h], fresh[h], in.gunKnown, in.gun, false, right[h], up[h]);
            holds[h] = s.gun[h].held;
        }
        const int h = holds[1] || !holds[0] ? 1 : 0;
        if (!holds[h] && in.lookKnown && in.gunKnown) {
            // (Not Wrap: from its stop on one side to a look at the other the short way lies behind, where the gun can't go. Looking steeper than it is led,
            // it still turns with him, but not straight down, where "aside" means nothing.)
            up[h] = GunSpeed(std::clamp(in.look.up, -kGunUpMost, kGunUpMost) - in.gun.up);
            if (std::fabs(in.look.up) < 85.0f * kDeg)
                right[h] = GunSpeed(in.look.right - in.gun.right);
        }
        out.leftX = out.leftY = 0.0f;
        out.rightX = in.gunKnown ? right[h] - Finite(in.slide.right) / kChinSpeed : 0.0f;
        out.rightY = in.gunKnown ? up[h] - Finite(in.slide.up) / kChinSpeed : 0.0f;
        out.look = true;
        break;
    }
    case Kind::kNone: break;
    }
    for (int h = 0; h < 2; ++h) {
        out.took[h] = holds[h] && !s.holds[h];
        out.left[h] = !holds[h] && s.holds[h];
        s.holds[h] = holds[h];
    }
    out.leftX = Unit(out.leftX), out.leftY = Unit(out.leftY), out.rightX = Unit(out.rightX), out.rightY = Unit(out.rightY);
    return out;
}

}  // namespace cockpit
