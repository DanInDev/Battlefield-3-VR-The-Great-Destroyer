#include "gamebase.h"
#include "mountseat.h"

#include <windows.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstring>

#include "camera.h"
#include "config.h"
#include "crewrun.h"
#include "gamebuild.h"
#include "god.h"
#include "gunrumblerun.h"
#include "input.h"
#include "jetcalm.h"
#include "jetlookrun.h"
#include "jetsteer.h"
#include "log.h"
#include "menustate.h"
#include "fullcamrun.h"
#include "podrun.h"
#include "roofrun.h"
#include "seatread.h"
#include "tankrun.h"
#include "togetherpolicy.h"
#include "views.h"

namespace {

using mountgun::kDeg;

// On the gun (weapon.txt "mountgun 1"): the rows the seat needs (its telling and its own view) and the steering's way, the mouse by angle (Uprising's
// run, R5: the mouse sets the ring's angle; mounted_gun.md 4.6 and 11). The rate law's rows (the turret's lag, the pad's table, the game's invert) and
// the handles' (R6) aren't asked: the handles are taken where the hands close until R6 measures them (mountgun::HandleFromHand).
constexpr uint32_t kNeed = mountgun::kNeedMatch | mountgun::kNeedView;
constexpr uint32_t kWay = mountgun::kNeedAngle;

std::atomic<int> g_state{static_cast<int>(mountgun::State::kOnFoot)};
std::atomic<bool> g_inVehicle{false};
std::atomic<cockpit::Kind> g_cockpit{cockpit::Kind::kNone};
std::atomic<int> g_cockpitMode{-1};  // (weapon.txt "cockpit")
std::atomic<int> g_levelHorizon{-1};  // (weapon.txt "horizon")
std::atomic<int> g_darkEdge{-1};  // (weapon.txt "darkedge")
cockpit::Ride g_ride;                // (the headset's thread)
bool g_haveHull = false;  // the vehicle's own turn (Hull), render thread
float g_hull[9] = {};
std::atomic<int> g_wheel{-1};    // cockpit::WheelIndex of the vehicle he drives
std::atomic<int> g_doorSide{0};  // a door gunner's (cockpit::DoorSide), for HullNow; 0: none
std::atomic<bool> g_seatsCamera{false};
std::atomic<uint32_t> g_hullParts{0};  // that vehicle's parts, for HullNow; 0: none the picture keeps to
std::atomic<int> g_seatIndex{-1};
std::atomic<bool> g_drives{false};
// weapon.txt "seatfix": the plain fixes' seats (mountgun::FixSeats: 0 off, 1 every seat the player controls, 2 the Humvee's alone, without the line;
// off till the reader's first read: InVehicle)
std::atomic<int> g_seatFix{static_cast<int>(mountgun::FixSeats::kOff)};
std::atomic<int> g_seatArms{0};            // weapon.txt "seatarms 1" (2: said only): the gunner's own arms for each eye in such a seat (ArmsMode)
std::atomic<bool> g_seatArmsAny{false};    // ... "seatarms N any": in every seat the player controls, not only one told by its measured name (a test)
std::atomic<int> g_armsMode{0};            // ... now: the switch's while the player sits in such a seat (mountgun::ArmsSeat), else 0
int g_saidArms = -1;                       // the seat's seatarms as last said (Frame: 0 not here, else the mode; -1 nothing said since the seat was left)
std::atomic<bool> g_gunOn{false};          // weapon.txt "mountgun 1"
std::atomic<ULONGLONG> g_logUntil{0};      // "mountlog N" (GetTickCount64)
std::atomic<float> g_turnMost{mountgun::kSeatTurnMost};  // "mountturn N"
std::atomic<int> g_testAskMs{-1};          // "mounttest N": its length asked (ms; 0 stop), -1 nothing asked since
std::atomic<bool> g_testAskFire{false};
mountgun::Seat g_seat;
seatread::TypeCache g_types;
enum class Proved { kNotYet, kYes, kNo };
Proved g_proved = Proved::kNotYet;
uint32_t g_base = 0;
bool g_saidOff = false;
bool g_missSaid[8] = {};
char g_name[64] = {};
mountgun::Fire g_fire;
bool g_holding[2] = {};
float g_stick = 0.0f;  // the stick's turn noted this frame (radians, left positive), taken by SeatView
// The seat as last said: its vehicle, entry, whether the player controls it, and its state (a new one said once).
uint32_t g_saidVehicle = 0;
int g_saidEntry = -2;
int g_saidControls = -1;
int g_saidState = -1;
bool g_startFailed = false;  // the gun couldn't be taken up at its climb-in's end (StartGun said why): its seat as before, not a steering stop
// The game's gun on the turret (its weapon camera) read within this (ms) for the steering: the game writes it every frame in the seat (72 a second in
// Uprising's run); a camera frozen longer (a pause, a hitch) is no reading (mountgun::SeatAngleSteer's start again), rather than up to 200 ms of one
// angle the turret has left that a rest would judge as no answer.
constexpr unsigned kGunReadFreshMs = 80;

// What weapon.txt's seatfix does now (its log lines).
const char* FixSaid(mountgun::FixSeats which) {
    switch (which) {
    case mountgun::FixSeats::kNamed:
        return "in the Humvee's gunner seat (a seat told by its vehicle's measured name whose moving-head check has passed) the look's search nudges "
               "nothing and the stance isn't read from the vehicle (seatfix without its line, since 2026-12-02); every other vehicle's seat as before, "
               "Swordbreaker's truck too till its check passes (weapon.txt seatfix 1 for all of them, a test; seatfix 0 none: docs/research/mounted_gun.md "
               "12.1, 17, 18)";
    case mountgun::FixSeats::kEvery:
        return "in every vehicle's seat the player controls (his +0x3D8 the vehicle) the look's search nudges nothing and the stance isn't read from the "
               "vehicle (weapon.txt seatfix 1: the truck's, the jet's and the tank's never run with it, a test there: docs/research/mounted_gun.md 6.1 S7)";
    case mountgun::FixSeats::kOff:
        break;
    }
    return "the vehicles' seats as before 2026-12-02 (the plain fixes off: weapon.txt seatfix 0)";
}

// The gun's runtime: from the climb-in's end till the seat is left (render thread).
struct Runtime {
    int gun = -1;
    mountgun::Geometry geo;
    bool handleRows = false;  // the handles' rows measured (else taken where the hands close)
    mountgun::Body body;
    bool haveCentre = false;  // the head's place in the room as the gun was taken up: the room's centre (RoomToWorld)
    mountgun::V3 centre, lastHead;
    mountgun::Holds holds;
    bool haveAnswer = false;  // the hands' gun (Solve's answer: radians, the game's sense)
    float answerYaw = 0.0f, answerPitch = 0.0f;
    // The game's gun as last read (its camera, radians): the hands' holds go by it on a frame it isn't read (HoldStep), never by a 0 (the review of
    // lane-mount50-1202, its second finding: a pair formed on such a frame had taken the handles' spacing at yaw 0).
    float gunYaw = 0.0f, gunPitch = 0.0f;
    mountgun::Smooth smoothYaw, smoothPitch;
    mountgun::SeatAngles angles;
    double lastAt = -1.0;
    double activeUntil = -1.0;  // steered till then (a hand holding or the stick turning, and a moment after: the last counts' gap closed)
    float ownFov = 0.0f;        // the game's field of view as the gun was taken up: its zoom is narrower
    bool squeezed[2] = {};
    bool zoomSaid = false, behindSaid = false, takeSaid = false;
    // The test (weapon.txt "mounttest"): till then (-1 none), from, with fire; its handles set, the gun's angles it sweeps about.
    double testUntil = -1.0, testFrom = 0.0;
    bool testFire = false, testSet = false;
    float testYaw0 = 0.0f, testPitch0 = 0.0f;
    float testPull = 0.0f;  // its trigger this frame (FireDown)
};
Runtime g_run;

// Going Hunting's jet (src/jetseat.h): the seat told each frame (Frame), the jet's address for the view builder's read of its transform (JetBuild), the
// switches (weapon.txt "jetseat", "jethead").
std::atomic<int> g_jetKind{static_cast<int>(jetseat::Kind::kNone)};
std::atomic<uint32_t> g_jetVehicle{0};
std::atomic<bool> g_jetOn{true};
std::atomic<bool> g_jetHead{true};
std::atomic<int> g_jetMeasure{jetseat::kDefaultSource};  // weapon.txt "jetmeasure": where the back seat's look reads the gimbal (jetseat::LookStep)
std::atomic<ULONGLONG> g_jetLogUntil{0};                  // weapon.txt "jetlog N": a line each build in a jet seat till then (GetTickCount64)
// weapon.txt "jeteye": the back seat's eye at a fixed point of the seat (right, up, forward in the jet: jetseat::SeatEyeMove), the default; "jeteye game"
// at the game camera's place (the first build's). Read by the view builder (JetBuild).
std::atomic<bool> g_jetEyeFixed{true};
std::atomic<float> g_jetEye[3] = {jetseat::kSeatEye[0], jetseat::kSeatEye[1], jetseat::kSeatEye[2]};
std::atomic<int> g_jetSteer{jetsteer::kDefaultRule};  // weapon.txt "jetsteer": the rule the back seat's look is steered by (jetsteer.h, or the second build's)
// One more each time the seat's key changes (Frame: its kind, the jet's address, the player's soldier as the server found it: jetseat::SeatKey): the
// look's steering (JetLook) and the held reading (JetBuild) start afresh.
std::atomic<uint32_t> g_jetSerial{0};
jetseat::SeatKey g_jetKey;  // (Frame's own)
jetseat::Hold g_jetHold;
// The seat as Frame last said it (entered, left).
jetseat::Kind g_jetSaid = jetseat::Kind::kNone;
double g_jetSince = 0.0;
// The last fresh reading of the gimbal, for a held one (jetseat::ReadRows): the view builder's own (JetBuild).
jetseat::Held g_jetHeld;
// What the view builder saw of the jet at its last build (JetBuild), for the steering (JetLook) and the seat's lines: under g_jetSeenLock.
struct JetSeen {
    uint32_t build = 0;     // counts JetBuild's builds in a jet seat
    ULONGLONG at = 0;       // GetTickCount64 of it
    double builtAt = 0.0;   // ... and Seconds() (the jet's turn rate, the line a build)
    jetseat::FrameWhy why = jetseat::FrameWhy::kUnread;
    jetseat::Frame jet;     // the jet's frame (why kOk)
    float rightDot = 0.0f;  // the transform's own right row against the frame's (jetseat::Frame::rightDot)
    float offset[3] = {};   // the game's camera in the jet's frame: right, up, forward (metres)
    bool seated = false;    // ... at the back seat (jetseat::AtSeat: within a metre of its point; the death's camera leaves it)
    bool eyeFixed = false;  // the picture's eye at the seat's point (weapon.txt jeteye: the player's own camera in the back seat) ...
    float eye[3] = {};      // ... that point in the jet's frame: right, up, forward (metres)
    float eyeMove[3] = {};  // ... the world's move to it from the game's camera
    int cameraKind = 0;     // viewturn::Kind of the game's main camera (0 none, 1 the player's, 2 scripted)
    float fov = 0.0f;       // its field of view (radians)
    bool picture = false;   // the jet's picture made for it
    jetseat::Rows rows = jetseat::Rows::kNone;  // its rows: the game's of this build (fresh), the mod's left from the last (left), that held (held)
    bool gimbal = false;    // the gimbal read from them (fresh or held: the player's own camera in the back seat)
    float yaw = 0.0f, pitch = 0.0f;  // ... degrees (jetseat::Gimbal)
    bool weapon = false;    // the weapon camera's rows as the game wrote them, read (camera::GameWeaponRows) ...
    float weaponYaw = 0.0f, weaponPitch = 0.0f;  // ... their gimbal in the jet's frame (degrees),
    double weaponAgeMs = 0.0;  // ... that write's age at the build
};
SRWLOCK g_jetSeenLock = SRWLOCK_INIT;
JetSeen g_jetSeen;
// The steering's own (the render thread's: JetLook).
struct JetRun {
    jetseat::Kind kind = jetseat::Kind::kNone;
    bool steering = false;
    jetseat::Target target;
    jetseat::Look look;      // both axes' steering, the pitch's sector, the builds noted (the jet's calm, the camera's model: jetseat::LookStep)
    uint32_t serial = 0;     // the seat's key as last seen (g_jetSerial): changed, the look starts afresh
    uint32_t lastBuild = 0;
    double saidAt = 0.0;
    int sent[2] = {};        // counts sent since the last line
    int builds = 0;          // builds read since the last line
    int behind = 0;          // frames the counts waited for the game's window since the last line
    int trusted = 0, untrusted = 0, unread = 0;  // fresh builds whose reading for the steering was trusted, not, none, since the last line
    float targetYaw = 0.0f, targetPitch = 0.0f;
    // weapon.txt jetsteer 2, the default (jetsteer.h): its own state, this second's sum, the rule as last seen.
    int rule = jetsteer::kDefaultRule;
    jetsteer::Look observer;
    jetsteer::Second second;
    jetcalm::Head calm;  // weapon.txt jetcalm (jetcalm.h): the head without its tremble, and led by the counts' own lateness
};
JetRun g_jetRun;

// Every read of the game's memory for the seat: guarded (camera::SafeRead), never the first 64 KB.
struct Reader {
    bool operator()(uint32_t address, void* out, size_t size) const {
        return address >= 0x10000 && address <= 0xFFFFFFFFu - static_cast<uint32_t>(size) && camera::SafeRead(address, out, size);
    }
};

// The body's rows of a vehicle's parts, out of the list the game draws by (+0x84 how many, +0x88 where; vehicle-parts.md).
bool ReadHull(uint32_t parts, float (&rows)[9]) {
    const Reader read;
    uint32_t table = 0, drawn[2] = {};
    float part[16];
    static const uint32_t s_table = gamebuild::MapVa(gamebuild::Current(), 0x020841B8);  // (ground.cpp's "something that moves")
    return read(parts, &table, sizeof(table)) && table == s_table && read(parts + 0x84, drawn, sizeof(drawn)) && drawn[0] > 0 && drawn[0] < 1000 && drawn[1] && read(drawn[1], part, sizeof(part)) &&
           cockpit::HullRows(part, rows);
}

double Seconds() {
    static LARGE_INTEGER s_frequency{};
    if (!s_frequency.QuadPart)
        QueryPerformanceFrequency(&s_frequency);
    LARGE_INTEGER now;
    QueryPerformanceCounter(&now);
    return static_cast<double>(now.QuadPart) / static_cast<double>(s_frequency.QuadPart);
}

bool GameInFront() {
    DWORD pid = 0;
    GetWindowThreadProcessId(GetForegroundWindow(), &pid);
    return pid == GetCurrentProcessId();
}

// The jet's transform (16 floats: right, up, forward, place; the run of 2026-12-18): the entity's +0x1C, indexed when bit 0x40000 of its +8 is set (the
// byte at +6, then +0x10 and 0x50 a step), as pickparts.cpp's RawTransform reads a pickup's. Guarded reads alone.
bool JetTransform(uint32_t jet, float* m16) {
    const Reader read;
    uint32_t at = 0, flags = 0;
    if (!jet || !read(jet + 0x1C, &at, sizeof(at)) || !at || !read(jet + 8, &flags, sizeof(flags)))
        return false;
    if (flags & 0x40000) {
        uint8_t index = 0;
        if (!read(at + 6, &index, sizeof(index)))
            return false;
        at = at + 0x10 + 0x50 * index;
    }
    return read(at, m16, 16 * sizeof(float));
}

// What changes in each jet seat, for the line as it's entered.
const char* JetSaid(jetseat::Kind k, bool head) {
    if (k == jetseat::Kind::kBack)
        return head ? "the picture is the jet's frame turned by the head (never made level), the game's look turned to where the head looks by the "
                      "mouse; the right trigger fires, the left the flares (X), the left stick flicked left, right or down the weapons 1, 2, 3; no "
                      "mouse aim, no stick turn, no walk, no stance, no free hands, holsters, grenades, knife or magazines (weapon.txt jetseat 0: as before)"
                    : "the picture is the jet's frame turned by the head (never made level), the game's look turned by the right stick through the pad "
                      "(weapon.txt jethead 0); the right trigger fires, the left the flares (X), the left stick flicked left, right or down the weapons "
                      "1, 2, 3; no mouse aim, no walk, no stance, no free hands, holsters, grenades, knife or magazines (weapon.txt jetseat 0: as before)";
    if (fullcamrun::WordOn())
        return "the pod's camera all round the player at life size, the head free (weapon.txt podfull 1); the right stick aims the pod through the pad's right "
               "stick, the right trigger fires, each pull of the left goes on from life size to the game's view of 24 degrees over the whole view, its close one "
               "of 5, life size again, the left stick's click the infrared (C), flicked left, right or down the weapons 1, 2, 3, the right stick's click held "
               "a recenter; no mouse aim, no walk, no stance, no free hands, holsters, grenades, knife or magazines (weapon.txt jetseat 0: as before)";
    return podrun::WordOn()
               ? "the game's one view goes on a screen in the room (weapon.txt podscreen 1); the right stick aims the pod through the pad's right stick, the "
                 "right trigger fires, each pull of the left changes the zoom, the left stick's click the infrared (C), flicked left, right or down the "
                 "weapons 1, 2, 3, the right stick's click held a recenter; no mouse aim, no walk, no stance, no free hands, holsters, grenades, knife or "
                 "magazines (weapon.txt jetseat 0: as before)"
               : "the right stick aims the pod through the pad's right stick, the right trigger fires, each pull of the left changes the zoom, the left "
                 "stick's click the camera (C), flicked left, right or down the weapons 1, 2, 3; the picture as before (weapon.txt podscreen 0); no mouse "
                 "aim, no walk, no stance, no free hands, holsters, grenades, knife or magazines (weapon.txt jetseat 0: as before)";
}

// Once a run, in the first level: how the gunner's seats are.
void SayOff() {
    const char* from = nullptr;
    if (const char* missing = seatread::FirstUnmeasured(seatread::kLayout, &from))
        Log("Mounted gun: the gunner's seats work as before: the seat isn't read (%s not measured yet: %s)", missing, from);
    for (int i = 0; i < mountgun::kGunCount; ++i) {
        int row = -1;
        mountgun::RowFault fault = mountgun::RowFault::kNone;
        const mountgun::Gun& g = mountgun::kGuns[i];
        const bool tellable = mountgun::RowState(g, mountgun::kRowEntry) == mountgun::RowFault::kNone &&
                              (mountgun::RowState(g, mountgun::kRowVehicle) == mountgun::RowFault::kNone ||
                               mountgun::RowState(g, mountgun::kRowPlace) == mountgun::RowFault::kNone);
        if (!mountgun::Ready(g, kNeed | kWay, &row, &fault) && row >= 0)
            Log("Mounted gun: %s is not steered by the hands: %s %s (%s; docs\\research\\mounted_gun.md 6)", g.name, mountgun::kRowKinds[row].name,
                mountgun::RowFaultName(fault), mountgun::kRowKinds[row].from);
        else if (!tellable)
            Log("Mounted gun: %s is not steered by the hands: its seat can't be told (its entry, and its vehicle's name or its place, not measured yet: R1, R3, R4)",
                g.name);
        else
            Log("Mounted gun: %s is steered by the hands with weapon.txt mountgun 1 (%s; the mouse by angle; the handles taken where the hands close, R6 not "
                "measured)%s",
                g.name, mountgun::RowState(g, mountgun::kRowVehicle) == mountgun::RowFault::kNone ? "told by its entry and its vehicle's name"
                                                                                                  : "told by its entry and its place, its vehicle's name not measured",
                g_gunOn.load(std::memory_order_relaxed) ? ": on" : ": off now, as before");
    }
}

// The gun taken up at the climb-in's end: its geometry (its rows; the handles taken where the hands close while theirs aren't measured), the body at the
// game camera's yaw, the ring's axis from the camera, its rows for the steering.
void StartGun(const mountgun::CameraNow& camera) {
    Runtime& r = g_run;
    const int gun = g_seat.gun;
    r = Runtime{};
    if (gun < 0 || gun >= mountgun::kGunCount)
        return;
    const mountgun::Gun& g = mountgun::kGuns[gun];
    r.handleRows = mountgun::RowState(g, mountgun::kRowHandleLeft) == mountgun::RowFault::kNone &&
                   mountgun::RowState(g, mountgun::kRowHandleRight) == mountgun::RowFault::kNone;
    if (!mountgun::GeometryOf(g, r.geo, r.handleRows)) {
        Log("Mounted gun: %s's geometry not whole from its rows: the seat as before till it's left", g.name);
        mountgun::StopSteering(g_seat, 0, mountgun::SteerStop::kNoAnswer);
        g_startFailed = true;  // (said here: not a steering stop)
        return;
    }
    if (!camera.fresh) {
        // (the climb-in ended by its time with the game's camera not read: no place to take the ring's axis from)
        Log("Mounted gun: %s taken up without the game's camera read: the seat as before till it's left", g.name);
        mountgun::StopSteering(g_seat, 0, mountgun::SteerStop::kNoAnswer);
        g_startFailed = true;  // (said here: not a steering stop)
        return;
    }
    mountgun::BodyAtClimbEnd(r.body, r.geo, camera);
    const bool rows = mountgun::AngleRowsOf(g, 0, r.angles.rows[0]) && mountgun::AngleRowsOf(g, 1, r.angles.rows[1]);
    if (!r.body.have || !rows) {
        Log("Mounted gun: %s taken up without %s: the seat as before till it's left", g.name, r.body.have ? "its steering's rows" : "the game's camera");
        mountgun::StopSteering(g_seat, 0, mountgun::SteerStop::kNoAnswer);
        g_startFailed = true;  // (said here: not a steering stop)
        return;
    }
    r.gun = gun;
    r.ownFov = camera::SourceFov();
    r.gunYaw = camera.yaw, r.gunPitch = camera.pitch;
    const mountgun::V3 eye = mountgun::EyeAt(r.body, r.geo);
    float off = -1.0f;
    if (mountgun::RowState(g, mountgun::kRowPlace) == mountgun::RowFault::kNone) {
        const mountgun::V3 at = mountgun::RowV3(g.m[mountgun::kRowPlace]);
        off = std::sqrt((r.body.ring.x - at.x) * (r.body.ring.x - at.x) + (r.body.ring.z - at.z) * (r.body.ring.z - at.z));
    }
    Log("Mounted gun: on the gun: %s: the body faces yaw %.1f (the game's camera's as the climb-in ended), the eye at (%.3f %.3f %.3f), the ring's axis at "
        "(%.3f %.3f)%s%.3f m from its row's; the handles %s; the stick turns the body at %.0f degrees a second at most",
        g.name, r.body.yaw / kDeg, eye.x, eye.y, eye.z, r.body.ring.x, r.body.ring.z, off >= 0.0f ? ", " : "", off >= 0.0f ? off : 0.0f,
        r.handleRows ? "as their rows have them" : "taken where the hands close (R6 not measured)", g_turnMost.load(std::memory_order_relaxed));
}

// Whether the seat's test may run now: nobody holding the controllers, as a test's X held (inputrules::StepXHold): the stand-in on and neither controller
// giving a place (seen or guessed by the runtime). nullptr: it may; else why not. Its hands replace the player's and its pulls fire the M2 (FireDown):
// never under a player's hands (the review of lane-mount50-1202, its fourth finding).
const char* TestRefused() {
    if (!input::StandInOn())
        return "the stand-in isn't on (weapon.txt standin 1)";
    for (int i = 0; i < 2; ++i) {
        tracking::Record record;
        if (input::TrackingOf(i, record) && (record.state == tracking::State::kSeen || record.state == tracking::State::kGuessed))
            return i ? "the right controller is tracked (someone may hold it)" : "the left controller is tracked (someone may hold it)";
    }
    return nullptr;
}

// The seat's test (weapon.txt "mounttest N [fire]"): both grips held, the hands where the handles are with the gun swept 25 degrees each way (8 s round)
// and 8 up and down (5 s round) about where it stood as the test began, the right trigger pulled at 5-6 s and 12-13 s with "fire". Only with nobody
// holding the controllers (TestRefused: refused, or cut short, said); the stand-in on and the game in front for the fire (input.cpp's film trigger). Asked
// on the gun only (Frame drops one asked off it); a read while it runs leaves its end as it was; "mounttest 0", or its line taken away, stops it. True
// while it runs (n filled).
bool TestStep(double now, const mountgun::CameraNow& c, mountgun::HandsNow& n) {
    Runtime& r = g_run;
    r.testPull = 0.0f;
    const int ask = g_testAskMs.exchange(-1);
    if (ask == 0 && r.testUntil >= 0.0) {
        r.testUntil = -1.0;
        Log("Mounted gun: the seat's test stopped (weapon.txt mounttest 0, or its line taken away)");
    } else if (ask > 0 && r.testUntil < 0.0) {
        if (const char* why = TestRefused()) {
            Log("Mounted gun: the seat's test refused: %s (it is for the headset with nobody in it)", why);
        } else {
            r.testUntil = now + ask / 1000.0;
            r.testFrom = now;
            r.testFire = g_testAskFire.load(std::memory_order_relaxed);
            r.testSet = false;
            Log("Mounted gun: the seat's test for %.0f s: both grips held, the gun swept 25 degrees each way and 8 up and down%s", ask / 1000.0,
                r.testFire ? ", the right trigger pulled at 5-6 s and 12-13 s" : "");
        }
    }
    if (r.testUntil < 0.0)
        return false;
    if (now >= r.testUntil) {
        r.testUntil = -1.0;
        Log("Mounted gun: the seat's test is over");
        return true;  // (this frame nothing held: the holds let go)
    }
    if (const char* why = TestRefused()) {
        r.testUntil = -1.0;
        Log("Mounted gun: the seat's test cut short: %s", why);
        return true;  // (this frame nothing held: the holds let go; the player's own hands from the next)
    }
    if (!c.fresh)
        return true;
    if (!r.testSet) {
        // Its handles 0.45 m ahead of the eye, 0.30 m under it, 0.15 m to each side, where the gun stands now.
        const mountgun::V3 eye = mountgun::EyeAt(r.body, r.geo);
        for (int i = 0; i < 2; ++i) {
            const mountgun::V3 hand = eye + mountgun::Turn(r.body.yaw, {i == 0 ? 0.15f : -0.15f, -0.30f, 0.45f});
            r.geo.handle[i] = mountgun::HandleFromHand(r.geo, r.body.ring, hand, c.yaw, c.pitch);
        }
        r.testYaw0 = c.yaw, r.testPitch0 = c.pitch;
        r.testSet = true;
    }
    const float t = static_cast<float>(now - r.testFrom);
    const float yaw = r.testYaw0 + 25.0f * kDeg * std::sin(2.0f * mountgun::kPi * t / 8.0f);
    const float pitch = mountgun::Clamp(r.testPitch0 + 8.0f * kDeg * std::sin(2.0f * mountgun::kPi * t / 5.0f), r.geo.pitchMin + 2.0f * kDeg,
                                        r.geo.pitchMax - 2.0f * kDeg);
    for (int i = 0; i < 2; ++i) {
        n.at[i] = mountgun::HandleAt(r.geo, r.body.ring, i, yaw, pitch);
        n.tracked[i] = n.squeezed[i] = true;
    }
    if (r.testFire && ((t >= 5.0f && t < 6.0f) || (t >= 12.0f && t < 13.0f))) {
        r.testPull = 1.0f;
        input::SetFilmTrigger(1, 1.0f);  // (with nobody in the headset the fire button goes by a film's trigger: input.cpp's FilmFireDown, the seat's rule)
    }
    return true;
}

}  // namespace

namespace mountseat {

void Frame() {
    // The reader off for the run (unmeasured, or not borne out) and said so: nothing more of the game is read here, the seat stays on foot (the second
    // review's nit: the player chain had been read every frame after it).
    if (g_proved == Proved::kNo && g_saidOff)
        return;
    const uintptr_t soldier = god::PlayerClientSoldier();  // (in a level: the soldier on foot, the vehicle seated)
    if (!g_saidOff && soldier) {
        g_saidOff = true;
        SayOff();
    }
    if (g_proved == Proved::kNotYet && soldier) {
        g_base = static_cast<uint32_t>(gamebase::Base());
        const seatread::Proofs p = seatread::Prove(Reader(), g_base, seatread::kLayout);
        g_proved = p.ok ? Proved::kYes : Proved::kNo;
        if (p.ok)
            Log("Mounted gun: the seat is read from the game (the local player's attached controllable +0x%X, its entry +0x%X, the controllable it controls "
                "+0x%X, a %s's data +0x%X, its mesh's name; %d pieces of code borne out): %s",
                seatread::kLayout.attached.value, seatread::kLayout.entry.value, seatread::kLayout.controlled.value, seatread::kLayout.vehicleType.value,
                seatread::kLayout.data.value, seatread::kLayout.codeCount,
                FixSaid(static_cast<mountgun::FixSeats>(g_seatFix.load(std::memory_order_relaxed))));
        else if (!p.unmeasured)
            Log("Mounted gun: %s isn't as this bf3.exe has it (%s; looked for at %08X): the seat isn't read this run, the vehicles' seats work as before",
                p.failed, gamebuild::Name(gamebuild::Current()), p.at);
    }
    mountgun::SeatRead read;
    seatread::Seat s;
    if (g_proved == Proved::kYes) {
        s = seatread::Read(Reader(), g_base, seatread::kLayout, g_types);
        read.known = s.ok;
        read.vehicle = s.vehicle;
        read.controls = s.controls;
        read.entry = s.entry;
        if (s.vehicle && s.named) {
            std::memcpy(g_name, s.name, sizeof(g_name));
            read.name = g_name;
        }
        const int m = static_cast<int>(s.miss);
        if (s.miss != seatread::Miss::kNone && s.miss != seatread::Miss::kNoPlayer && m >= 0 && m < 8 && !g_missSaid[m]) {
            g_missSaid[m] = true;
            Log("Mounted gun: %s (said once a run): %s", seatread::MissName(s.miss),
                s.vehicle ? "a vehicle's seat all the same, never a gun's by its name" : "taken as no seat");
        }
    }
    // The game's camera as it made it, for the climb-in's end and the gun's place: its angles (the weapon camera as the game wrote it, camera.cpp), its
    // place (the main camera as the game built it, views.cpp); never a scripted camera's (the climb-in's own scene).
    mountgun::CameraNow camera;
    {
        float yaw = 0.0f, pitch = 0.0f;
        views::BuiltCameras built;
        if (!input::InCutscene() && camera::GameWeaponAngles(yaw, pitch) && views::LastCameras(built) && GetTickCount64() - built.at <= 150) {
            camera.fresh = true;
            camera.yaw = yaw, camera.pitch = pitch;
            camera.place = {built.gameEye[0], built.gameEye[1], built.gameEye[2]};
        }
    }
    mountgun::SeatRules rules;
    rules.need = kNeed;
    rules.way = kWay;
    rules.built = g_gunOn.load(std::memory_order_relaxed);
    const double now = static_cast<double>(GetTickCount64()) / 1000.0;
    if (togetherpolicy::On(togetherpolicy::Feature::kCampaignSeats))
        roofrun::Frame(read, s.controllable);  // (the Abrams' roof gun and the seat inside its turret: roofgun.h)
    const mountgun::State before = g_seat.state;
    mountgun::SeatStep(g_seat, read, camera, now, mountgun::kGuns, mountgun::kGunCount, rules);
    // The plain fixes (weapon.txt "seatfix"): only in a seat whose vehicle the player controls (his +0x3D8 the vehicle), never where he keeps his soldier;
    // without the line only in the seat told by its vehicle's measured name (the Humvee's), "seatfix 1" in every such seat (mountgun::FixSeat).
    const auto fixSeats = static_cast<mountgun::FixSeats>(g_seatFix.load(std::memory_order_relaxed));
    const bool fixes = mountgun::FixSeat(g_seat, fixSeats) || roofrun::InSeat();
    // The cockpit (cockpit.h): the plain fixes are its too, whatever seatfix says.
    {
        static cockpit::Kind s_kind = cockpit::Kind::kNone;
        static ULONGLONG s_readAt = 0;
        const ULONGLONG at = GetTickCount64();
        const int mode = g_cockpitMode.load(std::memory_order_relaxed);
        cockpit::Kind kind = s_kind;
        static ULONGLONG s_seenAt = 0;
        if (s.ok)
            g_seatsCamera.store(cockpit::CameraIsTheSeats(togetherpolicy::Current() == togetherpolicy::Mode::kTogether, s.vehicle), std::memory_order_relaxed), s_seenAt = at;
        else if (at - s_seenAt > 250)
            g_seatsCamera.store(false, std::memory_order_relaxed);
        if (mode == 0 || (mode < 0 && !config::Get().vehicleCockpit))
            kind = cockpit::Kind::kNone;
        else if (s.ok && !(s.vehicle && s.controls && !s.named))
            kind = !s.vehicle                                        ? cockpit::Kind::kNone
                   : s.controls                                     ? cockpit::KindOf(s.name, s.entry, true)
                   : g_seatsCamera.load(std::memory_order_relaxed) && cockpit::PassengerSeat(s.name, s.entry) ? cockpit::Kind::kPassenger
                                                                    : cockpit::Kind::kNone,
            g_wheel.store(kind == cockpit::Kind::kCar ? cockpit::WheelIndex(s.name)
                          : kind == cockpit::Kind::kHelicopter || kind == cockpit::Kind::kJet ? cockpit::StickIndex(s.name) : -1, std::memory_order_relaxed), s_readAt = at;
        else if (at - s_readAt > 250)
            kind = cockpit::Kind::kNone;
        if (kind != s_kind)
            Log("Cockpit: %s%s%s", kind == cockpit::Kind::kNone ? "left" : cockpit::KindName(kind), kind == cockpit::Kind::kNone ? "" : ": ",
                kind == cockpit::Kind::kNone ? "" : s.name);
        s_kind = kind;
        // (docs/research/vehicle-parts.md: the first part is the body, a roof gun's turn isn't in it. From the list the game draws by, new each frame:
        // the parts' own rows are the physics step's, 30 a second, and a picture on them turned in jerks, 2026-12-26.)
        g_haveHull = false;
        uint32_t hullParts = 0;
        int doorSide = 0;
        // ("cockpit 2": the game's own camera for drivers and pilots, sway and all, to compare in the headset.)
        if (cockpit::KeepsToHull(kind) && (mode != 2 || cockpit::GunSwings(kind)) && s.ok && s.controllable) {
            const Reader read4;
            uint32_t parts = 0;
            cockpit::Aim off;
            bool offKnown = false;
            g_haveHull = read4(s.controllable + 0xF8, &parts, sizeof(parts)) && ReadHull(parts, g_hull);
            if (float yaw = 0.0f, pitch = 0.0f; g_haveHull && !cockpit::GunSwings(kind) && camera::GameWeaponAngles(yaw, pitch)) {
                g_haveHull = cockpit::BodyFits(g_hull, yaw, pitch);
                off = cockpit::GunInHull(g_hull, yaw, pitch), offKnown = true;
            }
            // A door gunner faces out of his door.
            doorSide = cockpit::DoorSide(s.name, s.entry);
            cockpit::FaceOut(g_hull, doorSide);
            hullParts = g_haveHull ? parts : 0;
            // Said once a seat, a second in (at the first frame the game's camera isn't in the seat yet).
            static std::uintptr_t s_seat = 0;
            static ULONGLONG s_seatAt = 0;
            static bool s_said = false;
            if (s.controllable != s_seat)
                s_seat = s.controllable, s_seatAt = at, s_said = false;
            if (!s_said && at - s_seatAt > 1000) {
                s_said = true;
                char where[80] = "";
                if (offKnown)
                    snprintf(where, sizeof(where), "; the game's camera looks %.0f right, %.0f up of it", off.right / cockpit::kDeg, off.up / cockpit::kDeg);
                Log("Cockpit: the vehicle's own direction %s%s", g_haveHull ? "is read: the picture keeps to it" : "can't be read or isn't where the game's camera looks: the picture stays with the game's camera", where);
            }
        }
        // A helicopter's gunner whose helicopter's direction can't be read has no gun to lead (cockpit.h): after a second his seat is as before, till he leaves it.
        {
            static ULONGLONG s_since = 0;
            static bool s_without = false;
            if (kind != cockpit::Kind::kHelmet)
                s_since = 0, s_without = false;
            else if (g_haveHull)
                s_since = at;
            else if (!s_since)
                s_since = at;
            else if (!s_without && at - s_since > 1000) {
                s_without = true;
                Log("Cockpit: the helicopter's own direction can't be read: this gunner's seat aims as before");
            }
            if (s_without)
                kind = cockpit::Kind::kNone;
        }
        g_doorSide.store(doorSide, std::memory_order_relaxed);
        g_hullParts.store(hullParts, std::memory_order_relaxed);
        g_cockpit.store(kind, std::memory_order_relaxed);
    }
    g_inVehicle.store(fixes || !cockpit::OwnHands(g_cockpit.load(std::memory_order_relaxed)), std::memory_order_relaxed);
    {
        // (A look that couldn't be read keeps the last for a moment: the throttle doesn't stutter.)
        static ULONGLONG s_droveAt = 0;
        const ULONGLONG at = GetTickCount64();
        const bool drives = read.vehicle && read.controls && read.entry == 0;
        if (drives)
            s_droveAt = at;
        static ULONGLONG s_seatAt = 0;
        if (s.ok) {
            g_seatIndex.store(s.vehicle ? s.entry : -1, std::memory_order_relaxed);
            s_seatAt = at;
        } else if (at - s_seatAt > 250) {
            g_seatIndex.store(-1, std::memory_order_relaxed);
        }
        g_drives.store(drives || (s_droveAt && !read.known && at - s_droveAt < 250), std::memory_order_relaxed);
    }
    // Going Hunting's jet (jetseat.h; weapon.txt "jetseat 0" none): the back seat or the pod's, told by the jet's mesh and the entry; a read missed a
    // moment held, a vehicle's seat read without its entry or name as well (jetseat::Known). Every gate reads it through Quiet and InVehicle; the view
    // builder reads the jet's transform from its vehicle (JetBuild), kept from the last read that told it.
    const bool jetKnown = jetseat::Known(read);
    const jetseat::Kind jet = jetseat::HoldStep(g_jetHold, jetseat::Tell(read, g_jetOn.load(std::memory_order_relaxed) && togetherpolicy::On(togetherpolicy::Feature::kCampaignSeats)), jetKnown, now);
    if (jet != jetseat::Kind::kNone && jetKnown && s.vehicle)
        g_jetVehicle.store(s.controllable, std::memory_order_relaxed);
    else if (jet == jetseat::Kind::kNone)
        g_jetVehicle.store(0, std::memory_order_relaxed);
    g_jetKind.store(static_cast<int>(jet), std::memory_order_relaxed);
    // The seat's key (its kind, the jet's address, the soldier as the game's server found it: a new life, a checkpoint's load, a level): changed, the
    // look starts afresh everywhere (the first build kept what it had learned across a death's reload, -0.025 and 2.000 degrees a count).
    {
        jetseat::SeatKey key;
        key.kind = jet;
        key.vehicle = g_jetVehicle.load(std::memory_order_relaxed);
        key.soldier = god::SoldierSerial();
        if (jetseat::SeatKeyChanged(g_jetKey, key)) {
            g_jetKey = key;
            g_jetSerial.fetch_add(1, std::memory_order_release);
            jetcalm::g_weapon.store(0, std::memory_order_relaxed);
        }
    }
    if (jet != g_jetSaid) {
        const double at = Seconds();
        if (g_jetSaid != jetseat::Kind::kNone)
            Log("Jet: the player left %s (%.1f s in it): the seat's handling off%s", jetseat::KindName(g_jetSaid), at - g_jetSince,
                jet == jetseat::Kind::kNone ? ", everything as before" : "");
        if (jet != jetseat::Kind::kNone)
            Log("Jet: the player sits in %s (entry %d of \"%s\" at %08X, his +0x3D8 %08X): %s", jetseat::KindName(jet), read.entry,
                read.name ? read.name : "(not read)", s.controllable, s.controlled, JetSaid(jet, g_jetHead.load(std::memory_order_relaxed)));
        g_jetSaid = jet;
        g_jetSince = at;
    }
    if (togetherpolicy::On(togetherpolicy::Feature::kCampaignSeats))
        tankrun::Frame(read, s.controllable, now, &JetTransform);  // (Thunder Run's tank: tankseat.h, weapon.txt "tankseat")
    if (togetherpolicy::On(togetherpolicy::Feature::kCampaignSeats))
        crewrun::Frame(read, s.sid, s.controllable, g_seat.seen >= 0 || jet != jetseat::Kind::kNone, now);  // (the drone, every seat change: crewseats.h)
    // The gunner's arms for each eye (weapon.txt "seatarms"): in a seat the player controls told by its vehicle's measured name (the Humvee's), or with
    // "any" in every seat he controls, whatever seatfix says (skin.cpp's SeatBody); said once a seat while the switch is on.
    const int armsAsked = g_seatArms.load(std::memory_order_relaxed);
    // In a cockpit seat (#140) too: the driver's own body and hands had no depth beside the wheel they hold (#161).
    const bool cockpitSeat = !cockpit::OwnHands(g_cockpit.load(std::memory_order_relaxed));
    const int arms = cockpitSeat || mountgun::ArmsSeat(g_seat, g_seatArmsAny.load(std::memory_order_relaxed)) ? armsAsked : 0;
    g_armsMode.store(roofrun::AtGun() ? 1 : arms, std::memory_order_relaxed);
    if (!mountgun::ControlsVehicle(g_seat) || !armsAsked || roofrun::InSeat()) {
        g_saidArms = -1;
    } else if (arms != g_saidArms) {
        g_saidArms = arms;
        if (arms)
            // (which way it came: the proven seat's by default, or the test word "any": the truck's told by its name but not proven yet is a test too,
            // never "measured" alone: the review of lane-next-1202, its third finding)
            Log("Mounted gun: seatarms %d in this seat (%s): the gunner's own first-person arms %s", arms,
                cockpitSeat ? "a cockpit's: on by default"
                : mountgun::ArmsSeat(g_seat, false)
                    ? "told by its vehicle's measured name, its moving-head check passed: on by default"
                : mountgun::NamedNotProven(g_seat)
                    ? "seatarms ... any: a test; told by its vehicle's name from the game's data, its moving-head check not passed yet, docs/research/mounted_gun.md 18"
                    : "not told by a measured name: seatarms ... any, a test",
                arms == 1 ? "placed for each eye" : "worked out and said, nothing moved");
        else if (mountgun::NamedNotProven(g_seat))
            Log("Mounted gun: seatarms %d not here by default: this seat (%s, entry %d of %s) is told by its vehicle's name but its moving-head check hasn't "
                "passed yet, the gunner's arms as the game draws them (weapon.txt seatarms %d any and seatfix 1 for that check: "
                "docs/research/mounted_gun.md 18)",
                armsAsked, g_seat.seen >= 0 ? mountgun::kGuns[g_seat.seen].name : "a gun's seat", read.entry, read.name ? read.name : "a vehicle not named",
                armsAsked);
        else
            Log("Mounted gun: seatarms %d not here: this seat (entry %d of %s) isn't told by a measured vehicle name, the gunner's arms as the game draws them "
                "(weapon.txt seatarms %d any for a test in it)",
                armsAsked, read.entry, read.name ? read.name : "a vehicle not named", armsAsked);
    }
    // A new seat said once (a vehicle's, with its names: R3's way to the vehicle's name; who the player controls in it), and every change of the seat's state.
    if (s.vehicle && (s.controllable != g_saidVehicle || s.entry != g_saidEntry || static_cast<int>(s.controls) != g_saidControls)) {
        g_saidVehicle = s.controllable, g_saidEntry = s.entry, g_saidControls = s.controls;
        Log("Mounted gun: a vehicle's seat: entry %d of a %s at %08X (its data %08X), its mesh \"%s\", its NameSid \"%s\"; the player's +0x3D8 %08X: %s%s",
            s.entry, seatread::kLayout.vehicleType.value, s.controllable, s.data, s.named ? s.name : "(not read)", s.sid[0] ? s.sid : "", s.controlled,
            !s.controls                              ? "he keeps his own soldier there (the look and the stance as on foot, whatever seatfix says)"
            : fixes                                  ? "he controls the vehicle (seatfix: the look's search nudges nothing in it, the stance isn't read from it)"
            : fixSeats == mountgun::FixSeats::kOff ? "he controls the vehicle (the plain fixes off: weapon.txt seatfix 0, as before)"
            : mountgun::NamedNotProven(g_seat)     ? "he controls the vehicle (the plain fixes not in this seat by default: told by its vehicle's name, its "
                                                     "moving-head check not passed yet, as before; weapon.txt seatfix 1 for that check: "
                                                     "docs/research/mounted_gun.md 18)"
                                                   : "he controls the vehicle (the plain fixes not in this seat: it isn't told by a measured vehicle name, "
                                                     "as before; weapon.txt seatfix 1 for every seat he controls, a test)",
            g_seat.seen >= 0 ? "" : "; no gun's, as before");
    } else if (!s.vehicle && read.known) {
        g_saidVehicle = 0, g_saidEntry = -2, g_saidControls = -1;
    }
    const int stateNow = static_cast<int>(g_seat.state);
    if ((g_seat.changed || stateNow != g_saidState) && !roofrun::InSeat()) {
        g_saidState = stateNow;
        const char* gunName = g_seat.seen >= 0 ? mountgun::kGuns[g_seat.seen].name : "the gun";
        if (g_seat.state == mountgun::State::kOtherSeat && g_seat.stopped != mountgun::SteerStop::kNone && g_startFailed)
            Log("Mounted gun: %s's seat works as before till it's left (not taken up: said above)", gunName);
        else if (g_seat.state == mountgun::State::kOtherSeat && g_seat.stopped != mountgun::SteerStop::kNone)
            Log("Mounted gun: the steering stopped on the %s: %s: %s's seat works as before till it's left", g_seat.stoppedAxis == 1 ? "pitch" : "yaw",
                mountgun::SteerStopName(g_seat.stopped), gunName);
        else if (g_seat.state == mountgun::State::kOtherSeat && g_seat.placeRefused && g_seat.refusedAtStart && g_seat.seen >= 0) {
            // (the player's last eye on foot, where he got in from: StartNear)
            const mountgun::V3 at = mountgun::RowV3(mountgun::kGuns[g_seat.seen].m[mountgun::kRowPlace]), foot = g_seat.footPlace;
            if (g_seat.haveFoot)
                Log("Mounted gun: %s's seat by its entry, but the player didn't get in from near its place (his eye on foot %.1f m across and %+.1f m up from "
                    "it, %.1f s before the seat): another vehicle's, as before till it's left",
                    gunName, std::sqrt((foot.x - at.x) * (foot.x - at.x) + (foot.z - at.z) * (foot.z - at.z)), foot.y - at.y, g_seat.since - g_seat.footAt);
            else
                Log("Mounted gun: %s's seat by its entry, but no eye on foot read before it (a level begun in the seat): another vehicle's, as before till it's "
                    "left",
                    gunName);
        } else if (g_seat.state == mountgun::State::kOtherSeat && g_seat.placeRefused)
            Log("Mounted gun: %s's seat by its entry, but the game's camera isn't at its place as the climb-in ends%s: another vehicle's, as before till it's "
                "left",
                gunName, camera.fresh ? "" : " (the camera not read then)");
        else if (g_seat.state == mountgun::State::kOtherSeat && g_seat.seen >= 0 && g_seat.missing >= 0)
            Log("Mounted gun: %s's seat (entry %d), kept as before: %s %s", gunName, read.entry, mountgun::kRowKinds[g_seat.missing].name,
                mountgun::RowFaultName(g_seat.fault));
        else if (g_seat.state == mountgun::State::kOtherSeat && g_seat.seen >= 0)
            Log("Mounted gun: %s's seat (entry %d), kept as before (weapon.txt mountgun 1 steers it by the hands)", gunName, read.entry);
        else if (g_seat.state == mountgun::State::kOtherSeat)
            Log("Mounted gun: a vehicle's seat (entry %d of %s): no gun's, as before", read.entry, read.name ? read.name : "a vehicle not named");
        else
            Log("Mounted gun: %s%s%s", mountgun::StateName(g_seat.state), g_seat.gun >= 0 ? ": " : "", g_seat.gun >= 0 ? mountgun::kGuns[g_seat.gun].name : "");
    }
    if (g_seat.climbEnded)
        StartGun(camera);
    if (g_seat.state != mountgun::State::kGun && (g_run.gun >= 0 || before == mountgun::State::kGun)) {
        g_run = Runtime{};  // (the seat left, or as before: nothing of the gun's kept)
        g_holding[0] = g_holding[1] = false;
    }
    if (g_seat.stopped == mountgun::SteerStop::kNone)
        g_startFailed = false;  // (on foot, or a fresh seat: the stop StartGun made went with the seat)
    // A seat's test asked while not on the gun (weapon.txt mounttest read on foot, in the climb-in, in another seat, after a stop): dropped, said; never
    // kept to start under the next take-up's hands (the review of lane-mount50-1202, its fourth and eighth findings). Asked again once on the gun.
    if (g_seat.state != mountgun::State::kGun) {
        const int ask = g_testAskMs.exchange(-1);
        if (ask > 0)
            Log("Mounted gun: the seat's test asked while not on the gun: dropped (write mounttest again once the log says \"on the gun\")");
    }
    g_state.store(static_cast<int>(roofrun::With(g_seat.state)), std::memory_order_relaxed);
    gunrumblerun::Frame(read, s.controllable, g_seat.seen >= 0);  // (its shots in the hands: gunrumble.h)
}

mountgun::State State() {
    return static_cast<mountgun::State>(g_state.load(std::memory_order_relaxed));
}

int Gun() {
    return State() == mountgun::State::kGun ? g_seat.gun : -1;
}

bool Seated() {
    return mountgun::InSeat(State());
}

bool Quiet(mountgun::What w) {
    if (tankrun::Quiet(w))
        return true;
    return jetseat::SeatQuiet(State(), Jet(), w);
}

jetseat::Kind Jet() {
    return static_cast<jetseat::Kind>(g_jetKind.load(std::memory_order_relaxed));
}

uint32_t JetSerial() {
    return g_jetSerial.load(std::memory_order_acquire);
}

bool JetHead() {
    return g_jetHead.load(std::memory_order_relaxed);
}

bool JetBuild(const float* gameRows, int cameraKind, bool rowsLeft, float fov, jetseat::Frame& frame, float* eyeMove) {
    eyeMove[0] = eyeMove[1] = eyeMove[2] = 0.0f;
    const jetseat::Kind kind = Jet();
    // (the seat's key changed since the last build: a new jet, a checkpoint's load, the seat left: nothing held from before)
    static uint32_t s_serial = 0;
    if (const uint32_t serial = g_jetSerial.load(std::memory_order_acquire); serial != s_serial) {
        s_serial = serial;
        g_jetHeld = jetseat::Held{};
    }
    if (kind == jetseat::Kind::kNone || !gameRows) {
        g_jetHeld.have = false;  // (nothing held from one seat to the next)
        return tankrun::Build(gameRows, cameraKind, rowsLeft, frame, fov);  // (Thunder Run's tank: its level picture)
    }
    const float eye[3] = {gameRows[12], gameRows[13], gameRows[14]};
    float m[16] = {};
    jetseat::Frame f;
    const uint32_t jet = g_jetVehicle.load(std::memory_order_relaxed);
    const jetseat::FrameWhy why = JetTransform(jet, m) ? jetseat::FrameOf(m, eye, jetseat::HandOf(gameRows), f) : jetseat::FrameWhy::kUnread;
    const bool ok = why == jetseat::FrameWhy::kOk;
    JetSeen seen;
    seen.why = why;
    seen.cameraKind = cameraKind;
    seen.fov = fov;
    if (ok) {
        seen.jet = f;
        seen.rightDot = f.rightDot;
        jetseat::CameraInJet(f, eye, seen.offset);
        seen.seated = jetseat::AtSeat(seen.offset);
    }
    // The gimbal: the player's own camera of this build at the seat, in the jet's frame (never a scripted one's, nor the death's camera away from the
    // seat). The rows the mod left at the build before (the game didn't build its camera) read none, unless the jet hasn't moved since the last fresh
    // reading: that one held (jetseat::ReadRows; a still deck).
    {
        const float rows9[9] = {gameRows[0], gameRows[1], gameRows[2], gameRows[4], gameRows[5], gameRows[6], gameRows[8], gameRows[9], gameRows[10]};
        seen.rows = jetseat::ReadRows(g_jetHeld, ok && kind == jetseat::Kind::kBack && cameraKind == 1 && seen.seated, rowsLeft, f, rows9, seen.yaw,
                                      seen.pitch);
        seen.gimbal = seen.rows == jetseat::Rows::kFresh || seen.rows == jetseat::Rows::kHeld;
    }
    // The weapon camera as the game wrote it (where it aims and fires: camera.cpp never turns it in a jet seat), in the jet's frame: weapon.txt
    // jetmeasure 2's reading, and the line a build's.
    if (ok) {
        float weapon[9];
        double age = 0.0;
        if (camera::GameWeaponRows(weapon, age) && jetseat::Gimbal(f, weapon, seen.weaponYaw, seen.weaponPitch)) {
            seen.weapon = true;
            seen.weaponAgeMs = age;
        }
    }
    seen.picture = ok && kind == jetseat::Kind::kBack && jetseat::PictureFor(cameraKind, eye, f);
    // The eye (weapon.txt jeteye, the default): the player's own camera's picture from the seat's fixed point, not the game camera's place (a scripted
    // cockpit shot keeps its camera's place; a game camera over a metre from the point keeps its own: jetseat::SeatEyeMove).
    for (int i = 0; i < 3; ++i)
        seen.eye[i] = g_jetEye[i].load(std::memory_order_relaxed);
    if (seen.picture && cameraKind == 1 && g_jetEyeFixed.load(std::memory_order_relaxed))
        seen.eyeFixed = jetseat::SeatEyeMove(f, eye, seen.eye, seen.eyeMove);
    seen.at = GetTickCount64();
    seen.builtAt = Seconds();
    AcquireSRWLockExclusive(&g_jetSeenLock);
    seen.build = g_jetSeen.build + 1;
    g_jetSeen = seen;
    ReleaseSRWLockExclusive(&g_jetSeenLock);
    if (!seen.picture)
        return false;
    frame = f;
    if (seen.eyeFixed)
        for (int i = 0; i < 3; ++i)
            eyeMove[i] = seen.eyeMove[i];
    return true;
}

bool PodCamera(const float* gameRows, float out[5]) {
    if (Jet() != jetseat::Kind::kPod || !gameRows)
        return false;
    const float eye[3] = {gameRows[12], gameRows[13], gameRows[14]};
    const float rows9[9] = {gameRows[0], gameRows[1], gameRows[2], gameRows[4], gameRows[5], gameRows[6], gameRows[8], gameRows[9], gameRows[10]};
    float m[16] = {};
    jetseat::Frame f;
    if (!JetTransform(g_jetVehicle.load(std::memory_order_relaxed), m) || jetseat::FrameOf(m, eye, jetseat::HandOf(gameRows), f) != jetseat::FrameWhy::kOk ||
        !jetseat::Gimbal(f, rows9, out[0], out[1]))
        return false;
    jetseat::CameraInJet(f, eye, out + 2);
    return true;
}

bool PodFrame(const float* gameRows, jetseat::Frame& f) {
    if (Jet() != jetseat::Kind::kPod || !gameRows)
        return false;
    const float eye[3] = {gameRows[12], gameRows[13], gameRows[14]};
    float m[16] = {};
    return JetTransform(g_jetVehicle.load(std::memory_order_relaxed), m) && jetseat::FrameOf(m, eye, jetseat::HandOf(gameRows), f) == jetseat::FrameWhy::kOk;
}

// weapon.txt "jetlog N": a line for each build in a jet seat (JetLook, the builds it reads fresh): the jet's attitude and turn, the camera's gimbal and its
// rows, the model's and its residual, the weapon camera's and its age, the game camera's place in the jet and the eye's, and in the back seat steering
// the head's target, the command, the counts sent at this build, the reading the steering was given and where from, and what the steering did (own: the
// same said by jetsteer.h's rule, JetObserve, instead).
static void SayJetBuild(const JetSeen& seen, const jetseat::LookOut& o, const JetRun& j, bool steer, const char* own = nullptr) {
    char jet[96] = "the jet's frame not read";
    if (seen.why == jetseat::FrameWhy::kOk) {
        float yaw = 0.0f, pitch = 0.0f, roll = 0.0f;
        jetseat::JetAngles(seen.jet, yaw, pitch, roll);
        std::snprintf(jet, sizeof(jet), "the jet yaw %+.2f pitch %+.2f roll %+.2f", yaw, pitch, roll);
    }
    char turn[96] = "its turn not known yet";
    if (o.turnKnown)
        std::snprintf(turn, sizeof(turn), "turning %.1f deg/s (%.2f degrees over 10 builds: %s)", o.turnRate, o.turnDegrees, o.calm ? "calm" : "not calm");
    char camera[128];
    if (seen.gimbal)
        std::snprintf(camera, sizeof(camera), "the camera's gimbal yaw %+.2f pitch %+.2f (%s%s)", seen.yaw, seen.pitch, jetseat::RowsName(seen.rows),
                      o.heldStale ? ", refused: counts sent since" : "");
    else
        std::snprintf(camera, sizeof(camera), "the camera's gimbal not read (%s%s)", jetseat::RowsName(seen.rows),
                      seen.rows == jetseat::Rows::kLeft ? ": the mod's rows, the jet moved"
                      : seen.cameraKind != 1          ? ": not the player's camera"
                      : !seen.seated                  ? ": the camera away from the seat"
                                                      : "");
    char model[128] = "the model not yet";
    if (o.predicted && o.residual)
        std::snprintf(model, sizeof(model), "the model yaw %+.2f pitch %+.2f, residual %+.2f %+.2f (%s)", o.predictedYaw, o.predictedPitch, o.residualYaw,
                      o.residualPitch, o.borneOut ? "borne out" : "not borne out");
    else if (o.predicted)
        std::snprintf(model, sizeof(model), "the model yaw %+.2f pitch %+.2f", o.predictedYaw, o.predictedPitch);
    char weapon[96] = "the weapon camera not read";
    if (seen.weapon)
        std::snprintf(weapon, sizeof(weapon), "the weapon camera's gimbal yaw %+.2f pitch %+.2f (written %.1f ms before)", seen.weaponYaw, seen.weaponPitch,
                      seen.weaponAgeMs);
    char place[160];
    if (seen.eyeFixed)
        std::snprintf(place, sizeof(place), "the game camera in the jet right %+.3f up %.3f forward %.3f, the eye at the seat's right %+.3f up %.3f forward %.3f",
                      seen.offset[0], seen.offset[1], seen.offset[2], seen.eye[0], seen.eye[1], seen.eye[2]);
    else
        std::snprintf(place, sizeof(place), "the game camera in the jet right %+.3f up %.3f forward %.3f, the eye there", seen.offset[0], seen.offset[1],
                      seen.offset[2]);
    char look[512] = "";
    if (steer && !own) {
        char reading[96] = "no reading";
        if (o.reading != jetseat::Reading::kNone)
            std::snprintf(reading, sizeof(reading), "the reading %s, %s: yaw %+.2f pitch %+.2f", jetseat::ReadingName(o.reading), jetseat::SourceName(o.used),
                          o.angleYaw, o.anglePitch);
        // (what each axis did at this build: started, a rest judged and its ratio, learned, a stop found, started again where the camera stands, quiet,
        // waiting on a limit, the allowance's cut)
        char did[2][96] = {};
        for (int a = 0; a < 2; ++a) {
            const jetseat::SteerOut& s = a ? o.pitch : o.yaw;
            int used = 0;
            const auto add = [&](const char* format, auto... args) {
                if (used < static_cast<int>(sizeof(did[a])))
                    used += std::snprintf(did[a] + used, sizeof(did[a]) - used, format, args...);
            };
            if (s.started)
                add(" started");
            if (s.judged)
                add(" judged %.2f", s.ratio);
            if (s.learned)
                add(" learned");
            if (s.stopped)
                add(" stop");
            if (s.rebased)
                add(" rebased");
            if (s.quiet)
                add(" quiet");
            if (s.waiting)
                add(" waiting");
            if (s.cut)
                add(" cut");
        }
        std::snprintf(look, sizeof(look),
                      " | the target yaw %+.2f pitch %+.2f | the command yaw %+.2f pitch %+.2f | counts %+d %+d | %s%s%s | degrees a count %.3f %.3f | "
                      "yaw:%s pitch:%s",
                      j.targetYaw, j.targetPitch, j.look.yaw.command, j.look.pitch.command, o.yaw.counts, o.pitch.counts, reading,
                      j.look.yaw.have && j.look.pitch.have ? "" : " (the steering stopped till a trusted, settled reading)",
                      o.allowed ? "" : " (no counts: not the player's camera at the seat, a cutscene, or the game behind)", j.look.yaw.perCount * j.look.yaw.sign,
                      j.look.pitch.perCount * j.look.pitch.sign, did[0][0] ? did[0] : " -", did[1][0] ? did[1] : " -");
    }
    Log("Jet build %u at %.3f s: %s, %s | %s | %s | %s | %s%s", seen.build, seen.builtAt, jet, turn, camera, own ? "the model not used" : model, weapon, place,
        own ? own : look);
}

// weapon.txt jetsteer 2 (jetsteer.h): the back seat's look steered at this build (in: LookStep's own input), the counts to send in LookOut's own places.
// With jetlog the build's line: the second build's front (the jet, its turn, the cameras), then the base off the jet, the reading in it and how far it is
// from what the counts should show, where the head wants the gimbal, the command, the counts, the degrees a count, the aim off the head.
static jetseat::LookOut JetObserve(JetRun& j, const JetSeen& seen, const jetseat::LookIn& in, const float head[4]) {
    float headYaw = 0.0f, headPitch = 0.0f;
    jetseat::HeadAngles(head, headYaw, headPitch);
    const bool had[2] = {j.observer.gain[0].sure, j.observer.gain[1].sure};
    float aimYaw = headYaw, aimPitch = headPitch;
    if (jetcalm::g_on.load(std::memory_order_relaxed)) {
        double yaw = 0.0, pitch = 0.0;
        if (in.fresh)
            jetcalm::HeadStep(j.calm, headYaw, headPitch, in.builtAt);
        jetcalm::Led(j.calm, yaw, pitch);
        if (j.calm.have)
            aimYaw = static_cast<float>(yaw), aimPitch = static_cast<float>(pitch);
    }
    jetlookrun::Lead(aimYaw, aimPitch, headYaw, in.cameraYaw);  // (the checklist's two looks: the camera ahead of the head while one is asked for, jetlook.h)
    jetsteer::Out o = jetsteer::Step(j.observer, in, aimYaw, aimPitch);
    if (o.aim) {  // (off the head itself, not where it is led to)
        double aim[3], own[3];
        jetsteer::Direction(in.cameraYaw, in.cameraPitch, aim);
        jetsteer::Direction(headYaw, headPitch, own);
        o.off = jetsteer::Between(aim, own);
    }
    jetseat::LookOut out;
    out.allowed = in.allowed;
    out.yaw.counts = o.counts[0], out.pitch.counts = o.counts[1];
    if (!in.fresh)
        return out;
    jetsteer::SecondAdd(j.second, o);
    const jetsteer::Gain* const g = j.observer.gain;
    if (g[0].sure && g[1].sure && !(had[0] && had[1]))
        Log("Jet: the head's steering has the game's degrees a count: yaw %+.3f, pitch %+.3f (from %d and %d turns; it began with %+.3f and %+.3f)", g[0].perCount,
            g[1].perCount, g[0].taught, g[1].taught, g[0].start, g[1].start);
    if (GetTickCount64() < g_jetLogUntil.load(std::memory_order_relaxed)) {
        jetseat::LookIn note = in;
        note.steer = false;
        const jetseat::LookOut front = jetseat::LookStep(j.look, note);  // (the front's own: the jet's turn over ten builds; nothing steered by it)
        char reading[128] = "no reading in the base";
        if (o.read)
            std::snprintf(reading, sizeof(reading), "the reading in the base yaw %+.2f pitch %+.2f (%s), off the counts' by %+.2f %+.2f", o.angle[0], o.angle[1],
                          o.whole ? "taken whole" : "followed", o.error[0], o.error[1]);
        char aim[48] = "the aim not known";
        if (o.aim)
            std::snprintf(aim, sizeof(aim), "the aim %.2f off the head", o.off);
        char text[640];
        std::snprintf(text, sizeof(text),
                      " | the target yaw %+.2f pitch %+.2f | %s | the base off the jet yaw %+.2f pitch %+.2f roll %+.2f | %s | the wanted yaw %+.2f pitch %+.2f | "
                      "the command yaw %+.2f pitch %+.2f | counts %+d %+d | degrees a count %.3f %.3f (%s %s)%s%s%s | %s",
                      headYaw, headPitch, aim, o.lag[0], o.lag[1], o.lag[2], reading, o.want[0], o.want[1], o.command[0], o.command[1], o.counts[0], o.counts[1],
                      g[0].perCount, g[1].perCount, g[0].sure ? "learned" : "not yet", g[1].sure ? "learned" : "not yet",
                      o.stopped[0] ? " | no answer in yaw: a limit" : "", o.stopped[1] ? " | no answer in pitch: a limit" : "",
                      o.jump ? " | the jet's frame jumped: the one before kept" : "", jetsteer::WhyName(o.why));
        SayJetBuild(seen, front, j, true, text);
    }
    return out;
}
// Its part of the second's line: the head, the aim's angle off it over the second (its middle and its worst), the counts sent and why none, the degrees a
// count.
static void SayJetObserve(JetRun& j, const float head[4], char* text, size_t size) {
    float headYaw = 0.0f, headPitch = 0.0f, middle = 0.0f, worst = 0.0f;
    jetseat::HeadAngles(head, headYaw, headPitch);
    char aim[96] = "the aim not known";
    if (jetsteer::SecondRead(j.second, middle, worst))
        std::snprintf(aim, sizeof(aim), "the aim off the head %.1f degrees in the middle, %.1f at worst", middle, worst);
    const jetsteer::Why why = jetsteer::SecondWhy(j.second);
    const jetsteer::Gain* const g = j.observer.gain;
    std::snprintf(text, size, " | the head yaw %.1f pitch %.1f | %s | counts sent %d %d%s%s | degrees a count %.3f %.3f (%s %s)%s", headYaw, headPitch, aim,
                  j.sent[0], j.sent[1], why == jetsteer::Why::kSent ? "" : ": none, ", why == jetsteer::Why::kSent ? "" : jetsteer::WhyName(why), g[0].perCount,
                  g[1].perCount, g[0].sure ? "learned" : "not yet", g[1].sure ? "learned" : "not yet", j.behind ? " | the game's window behind another" : "");
    j.second = jetsteer::Second{};
}

void JetLook(const float head[4], bool cutscene) {
    JetRun& j = g_jetRun;
    const jetseat::Kind kind = Jet();
    const bool steer = kind == jetseat::Kind::kBack && JetHead();
    const double now = Seconds();
    const uint32_t serial = g_jetSerial.load(std::memory_order_acquire);
    const int rule = g_jetSteer.load(std::memory_order_relaxed);
    if (rule != j.rule) {
        j.rule = rule;
        j.serial = serial - 1;  // (weapon.txt jetsteer changed: the look from the start, by the other rule)
    }
    const bool observed = steer && rule == jetsteer::kObserver;
    if (kind != j.kind || steer != j.steering || serial != j.serial) {
        // A seat taken (or left, or the look's switch changed), a new jet, a checkpoint's load (the seat's key: Frame): everything of the look from the
        // start (jetseat::LookReset): both axes' degrees a count and ways back to the rules', the commands, the stops, the pitch's sector, the builds noted;
        // the steering from where the camera stands at the next trusted, settled reading.
        if (kind != jetseat::Kind::kNone && j.kind != jetseat::Kind::kNone && j.steering && steer && (j.look.yaw.started || j.look.pitch.started))
            Log("Jet: the look starts afresh (%s): the degrees a count back to %.2f and %.2f from %.3f and %.3f", kind != j.kind ? "the seat changed"
                : "a new jet or a checkpoint's load", jetseat::YawRules().startPerCount, -jetseat::PitchRules().startPerCount,
                j.look.yaw.perCount * j.look.yaw.sign, j.look.pitch.perCount * j.look.pitch.sign);
        j.kind = kind;
        j.steering = steer;
        j.serial = serial;
        j.target = jetseat::Target{};
        jetseat::LookReset(j.look);
        if (observed && j.kind != jetseat::Kind::kNone && j.observer.begun)
            Log("Jet: the head's steering starts afresh (a seat taken, a new jet or a checkpoint's load): the degrees a count from %+.3f (%s) and %+.3f (%s)",
                j.observer.gain[0].perCount, j.observer.gain[0].sure ? "learned: kept" : "not learned: from the start's",
                j.observer.gain[1].perCount, j.observer.gain[1].sure ? "learned: kept" : "not learned: from the start's");
        jetsteer::Reset(j.observer);
        j.second = jetsteer::Second{};
        j.saidAt = now;
        j.sent[0] = j.sent[1] = j.builds = j.behind = 0;
        j.trusted = j.untrusted = j.unread = 0;
    }
    if (kind == jetseat::Kind::kNone)
        return;
    JetSeen seen;
    AcquireSRWLockShared(&g_jetSeenLock);
    seen = g_jetSeen;
    ReleaseSRWLockShared(&g_jetSeenLock);
    const bool fresh = seen.build != j.lastBuild && GetTickCount64() - seen.at <= 150;
    j.lastBuild = seen.build;
    j.builds += fresh;
    // The build (if fresh) and the steering (jetseat::LookStep): the reading from the player's own camera alone, trusted only with the jet calm (or the
    // model borne out); counts only with the game's window in front (the mouse would move the desktop's), the player's own camera and no scripted picture.
    jetseat::LookIn in;
    in.fresh = fresh;
    in.frameRead = seen.why == jetseat::FrameWhy::kOk;
    in.jet = seen.jet;
    in.builtAt = seen.builtAt;
    in.cameraKind = seen.cameraKind;
    in.seated = seen.seated;
    in.rows = seen.rows;
    in.cameraYaw = seen.yaw, in.cameraPitch = seen.pitch;
    in.weapon = seen.weapon;
    in.weaponYaw = seen.weaponYaw, in.weaponPitch = seen.weaponPitch;
    in.weaponAgeMs = seen.weaponAgeMs;
    in.scripted = cutscene;
    in.steer = steer;
    in.source = g_jetMeasure.load(std::memory_order_relaxed);
    in.now = now;
    const bool front = !steer || GameInFront();
    in.allowed = front && !cutscene && !menustate::Up();  // (behind the game's menu the mouse is its pointer's)
    if (steer) {
        float headYaw = 0.0f, headPitch = 0.0f;
        jetseat::HeadAngles(head, headYaw, headPitch);
        jetseat::TargetStep(j.target, headYaw, headPitch, j.targetYaw, j.targetPitch);
        in.targetYaw = j.targetYaw, in.targetPitch = j.targetPitch;
        j.behind += !front;
    }
    const jetseat::LookOut o = observed ? JetObserve(j, seen, in, head) : jetseat::LookStep(j.look, in);
    if (steer) {
        if ((o.yaw.counts || o.pitch.counts) && o.allowed) {
            INPUT input{};
            input.type = INPUT_MOUSE;
            input.mi.dx = o.yaw.counts;
            input.mi.dy = o.pitch.counts;
            input.mi.dwFlags = MOUSEEVENTF_MOVE;
            SendInput(1, &input, sizeof(input));
            j.sent[0] += o.yaw.counts;
            j.sent[1] += o.pitch.counts;
        }
        if (fresh) {
            j.trusted += o.reading == jetseat::Reading::kTrusted;
            j.untrusted += o.reading == jetseat::Reading::kUntrusted;
            j.unread += o.reading == jetseat::Reading::kNone;
        }
    }
    if (fresh && !observed && GetTickCount64() < g_jetLogUntil.load(std::memory_order_relaxed))
        SayJetBuild(seen, o, j, steer);
    // Once a second in a jet seat: the transform read, the camera in the jet, the gimbal, the head's target, the counts, the degrees a count, the readings,
    // the stops, the camera.
    if (now - j.saidAt >= 1.0) {
        j.saidAt = now;
        const char* camera = seen.cameraKind == 1 ? (seen.seated || seen.why != jetseat::FrameWhy::kOk ? "the player's" : "the player's, away from the seat")
                             : seen.cameraKind == 2 ? "scripted"
                                                    : "not a camera";
        char gimbal[64] = "not read";
        if (seen.gimbal)
            std::snprintf(gimbal, sizeof(gimbal), "yaw %.1f pitch %.1f (%s)", seen.yaw, seen.pitch, jetseat::RowsName(seen.rows));
        char look[400] = "";
        if (observed) {
            SayJetObserve(j, head, look, sizeof(look));
        } else if (kind == jetseat::Kind::kBack && steer) {
            const jetseat::SteerAxis& y = j.look.yaw;
            const jetseat::SteerAxis& p = j.look.pitch;
            char stops[96] = "";
            if (y.haveStopLow || y.haveStopHigh || p.haveStopLow || p.haveStopHigh)
                std::snprintf(stops, sizeof(stops), " | stops held: yaw %s%s, pitch %s%s", y.haveStopLow ? "low " : "", y.haveStopHigh ? "high" : "",
                              p.haveStopLow ? "low " : "", p.haveStopHigh ? "high" : "");
            std::snprintf(look, sizeof(look),
                          " | the head's target yaw %.1f pitch %.1f | counts sent %d %d | degrees a count %.3f %.3f (%s %s) | readings %d trusted, %d "
                          "untrusted, %d none (jetmeasure %d)%s%s",
                          j.targetYaw, j.targetPitch, j.sent[0], j.sent[1], y.perCount * y.sign, p.perCount * p.sign, y.confirmed ? "learned" : "not yet",
                          p.confirmed ? "learned" : "not yet", j.trusted, j.untrusted, j.unread, jetseat::SourceOf(in.source), stops,
                          j.behind ? " | the game's window behind another" : "");
        } else if (kind == jetseat::Kind::kBack) {
            std::snprintf(look, sizeof(look), " | the look by the right stick (jethead 0)");
        }
        Log("Jet: %s | the jet's transform %s (its right row %+.2f) | the camera in the jet: right %.2f up %.2f forward %.2f%s | gimbal %s%s | the camera: "
            "%s, %.1f degrees%s | builds %d",
            jetseat::KindName(kind), jetseat::FrameWhyName(seen.why), seen.rightDot, seen.offset[0], seen.offset[1], seen.offset[2],
            seen.eyeFixed ? " (the eye at the seat's point)" : "", gimbal, look, camera, seen.fov / mountgun::kDeg,
            seen.picture ? ", the jet's picture" : ", the picture as before", j.builds);
        j.sent[0] = j.sent[1] = j.builds = j.behind = 0;
        j.trusted = j.untrusted = j.unread = 0;
    }
}

bool Drives() {
    return g_drives.load(std::memory_order_relaxed);
}

int SeatIndex() {
    return g_seatIndex.load(std::memory_order_relaxed);
}

bool InVehicle() {
    if (tankrun::Driving())
        return true;
    return jetseat::InVehicle(g_inVehicle.load(std::memory_order_relaxed), Jet());
}

cockpit::Kind Cockpit() {
    return g_cockpit.load(std::memory_order_relaxed);
}

int WheelIndex() {
    return g_wheel.load(std::memory_order_relaxed);
}

bool HullNow(float (&rows)[9]) {
    const uint32_t parts = g_hullParts.load(std::memory_order_relaxed);
    if (!parts || !ReadHull(parts, rows))
        return false;
    cockpit::FaceOut(rows, g_doorSide.load(std::memory_order_relaxed));
    return true;
}

bool Hull(float (&rows)[9]) {
    if (g_haveHull)
        std::copy(g_hull, g_hull + 9, rows);
    return g_haveHull;
}

int LevelHorizon() {
    const int line = g_levelHorizon.load(std::memory_order_relaxed);
    return line >= 0 ? line : config::Get().vehicleLevelHorizon;
}

void SetLevelHorizon(int percent) {
    percent = percent < 0 ? -1 : std::min(percent, 100);
    if (g_levelHorizon.exchange(percent) != percent)
        Log("Cockpit: %d percent of the vehicle's pitch and roll left out of the picture", LevelHorizon());
}

int DarkEdge() {
    const int line = g_darkEdge.load(std::memory_order_relaxed);
    return line >= 0 ? line : config::Get().vehicleDarkEdge;
}

void SetDarkEdge(int percent) {
    percent = percent < 0 ? -1 : std::min(percent, 100);
    if (g_darkEdge.exchange(percent) != percent)
        Log("Cockpit: the view's edge darkened by up to %d percent while the vehicle turns", DarkEdge());
}

void SetCockpit(int mode) {
    if (g_cockpitMode.exchange(mode) != mode)
        Log("Cockpit: %s", mode < 0 ? "as bf3vr.ini has it" : mode ? "on (weapon.txt)" : "off (weapon.txt)");
}

bool AtDoor() {
    return g_doorSide.load(std::memory_order_relaxed) != 0;
}

bool CameraIsTheSeats() {
    return g_seatsCamera.load(std::memory_order_relaxed);
}

const cockpit::Ride& StepRide(bool riding, bool again, float headYaw, const float head[3], bool tracked) {
    const bool was = g_ride.on;
    if (cockpit::StepRide(g_ride, riding, again, headYaw, {head[0], head[1], head[2]}, tracked))
        Log("Cockpit: %s: the vehicle's straight ahead is where the head faces (%.0f degrees in the room)", was ? "recentered" : "sat down",
            headYaw * 57.29578f);
    return g_ride;
}

const cockpit::Ride& RideNow() {
    return g_ride;
}

namespace {
cockpit::Aim g_look;
ULONGLONG g_lookAt = 0;
}  // namespace
void NoteLook(cockpit::Aim look) {
    g_look = look, g_lookAt = GetTickCount64();
}
bool Look(cockpit::Aim& look) {
    look = g_look;
    return g_lookAt && GetTickCount64() - g_lookAt < 250 && std::isfinite(look.right) && std::isfinite(look.up);
}

int ArmsMode() {
    return g_armsMode.load(std::memory_order_relaxed);
}

void NoteStickTurn(float radians) {
    if (std::isfinite(radians))
        g_stick += radians;  // (the body's turn about the ring's axis: SeatView; never the mouse's, which turns the ring here)
}

View SeatView(const float head[3], bool headKnown, bool cutscene) {
    View v;
    Runtime& r = g_run;
    const float stick = g_stick;
    g_stick = 0.0f;
    if (roofrun::InSeat())
        return roofrun::SeatView(stick, head, headKnown, cutscene);
    if (State() != mountgun::State::kGun || r.gun < 0 || !r.body.have)
        return v;
    if (cutscene) {
        // (The game draws from a scripted camera while on the gun: its scene as every scene, the cutscene rules; nothing steered, nothing held.)
        r.lastAt = -1.0;
        r.holds = mountgun::Holds{};
        return v;
    }
    const double now = Seconds();
    float dt = r.lastAt >= 0.0 ? static_cast<float>(now - r.lastAt) : 0.0f;
    r.lastAt = now;
    if (!(dt > 0.0f && dt < 0.25f))
        dt = 0.0f;
    if (headKnown && head && std::isfinite(head[0]) && std::isfinite(head[1]) && std::isfinite(head[2])) {
        const mountgun::V3 at{head[0], head[1], head[2]};
        if (!r.haveCentre) {
            r.centre = at;
            r.haveCentre = true;
        } else if (mountgun::Length(at - r.lastHead) > 0.25f) {
            // The room moved under the head in a frame (a recenter): its centre taken again, and the hands let go, to take the gun again where they are
            // (their offsets were the old room's: kept, the gun would jump).
            r.centre = at;
            r.holds = mountgun::Holds{};
            Log("Mounted gun: the room moved under the head (a recenter): the hands take the gun again where they are");
        }
        r.lastHead = at;
    }
    // The game's gun now (its camera as the game wrote it, within kGunReadFreshMs); the last one read kept for the hands' holds on a frame without it.
    mountgun::CameraNow c;
    {
        float yaw = 0.0f, pitch = 0.0f;
        if (camera::GameWeaponAnglesWithin(yaw, pitch, kGunReadFreshMs)) {
            c.fresh = true;
            c.yaw = yaw, c.pitch = pitch;
            r.gunYaw = yaw, r.gunPitch = pitch;
        }
    }
    // The stick: the body about the ring's axis at the seat's own rate (left positive: the game's yaw grows turning right), the gun's target with it.
    const float turn = dt > 0.0f ? mountgun::SeatTurn(stick, dt, r.geo, g_turnMost.load(std::memory_order_relaxed)) : 0.0f;
    const bool wasHolding = r.holds.hold[0].on || r.holds.hold[1].on;
    if (turn != 0.0f) {
        r.body.yaw = mountgun::Wrap(r.body.yaw - turn);
        if (r.haveAnswer && !wasHolding)
            r.answerYaw = mountgun::Wrap(r.answerYaw - turn);
    }
    // The hands: the controllers in the room through the body (the test's scripted ones instead while it runs).
    mountgun::HandsNow n;
    if (!TestStep(now, c, n)) {
        for (int i = 0; i < 2; ++i) {
            XrPosef pose{};
            const bool tracked = r.haveCentre && input::HandPose(i, pose);
            n.tracked[i] = tracked;
            if (tracked)
                n.at[i] = mountgun::RoomToWorld(r.body, r.geo, {pose.position.x, pose.position.y, pose.position.z}, r.centre);
            // (A grip not read this frame keeps its last state: a frame of nothing known is never a let-go, input.h's SqueezeRead.)
            if (input::SqueezeRead(i))
                r.squeezed[i] = input::Squeeze(i) > (r.squeezed[i] ? 0.4f : 0.6f);
            n.squeezed[i] = r.squeezed[i];
        }
    }
    // A hand closing takes its handle where it closes while the handles' rows aren't measured (R6); none with the game's gun not read this frame.
    for (int i = 0; i < 2; ++i) {
        if (r.holds.hold[i].on)
            continue;
        if (!c.fresh)
            n.squeezed[i] = false;
        else if (!r.handleRows && n.squeezed[i] && n.tracked[i] && mountgun::Finite(n.at[i]))
            r.geo.handle[i] = mountgun::HandleFromHand(r.geo, r.body.ring, n.at[i], c.yaw, c.pitch);
    }
    mountgun::HoldRules holdRules;
    holdRules.own = !r.handleRows;
    const mountgun::HoldEvents e = mountgun::HoldStep(r.holds, n, r.geo, r.body.ring, r.gunYaw, r.gunPitch, r.body.yaw, holdRules);
    const bool holding = r.holds.hold[0].on || r.holds.hold[1].on;
    gunrumble::Holds(r.holds.hold[0].on, r.holds.hold[1].on);
    for (int i = 0; i < 2; ++i)
        e.took[i] ? gunrumble::Took(i) : e.letGo[i] ? gunrumble::Left(i) : void();
    if ((e.took[0] || e.took[1]) && !wasHolding && c.fresh) {
        // From the gun as the game has it as the first hand closes: nothing jumps.
        r.answerYaw = c.yaw, r.answerPitch = c.pitch;
        r.haveAnswer = true;
        r.smoothYaw = mountgun::Smooth{}, r.smoothPitch = mountgun::Smooth{};
        if (!r.takeSaid) {
            r.takeSaid = true;
            Log("Mounted gun: the %s hand takes the gun (%s)", e.took[0] ? "left" : "right", r.handleRows ? "its handle's row" : "its handle where it closed");
        }
    }
    if (!r.haveAnswer && c.fresh) {
        r.answerYaw = c.yaw, r.answerPitch = c.pitch;
        r.haveAnswer = true;
    }
    if (holding && r.haveAnswer)
        mountgun::Solve(r.geo, r.body.ring, r.holds, n.at, r.answerYaw, r.answerPitch);
    const float targetYaw = mountgun::SmoothStep(r.smoothYaw, r.answerYaw, dt, true);
    const float targetPitch = mountgun::SmoothStep(r.smoothPitch, r.answerPitch, dt, false);
    // The game's turret steered to it by the mouse, by angle: while a hand holds or the stick turns, and a moment after; never with the game's window
    // behind (the mouse would move the desktop's), nor with the game's own zoom on (it cuts the turret's input to 0.4: the degrees a count would be
    // learned wrong); the game's zoom never magnifies the headset's picture (the eyes are built at the mod's own field of view: R2).
    if (holding || turn != 0.0f)
        r.activeUntil = now + 0.3;
    const bool front = GameInFront();
    const float fov = camera::SourceFov();
    const bool zoomed = r.ownFov > 0.0f && fov > 0.0f && fov < 0.8f * r.ownFov;
    if (zoomed != r.zoomSaid) {
        r.zoomSaid = zoomed;
        if (zoomed)
            Log("Mounted gun: the game's zoom is on (its field of view %.0f degrees, the seat's own %.0f): the steering waits, the headset's picture as it was",
                fov / kDeg, r.ownFov / kDeg);
        else
            Log("Mounted gun: the game's zoom is off: the steering goes on");
    }
    if (!front && now < r.activeUntil && !r.behindSaid) {
        r.behindSaid = true;
        Log("Mounted gun: the game's window isn't in front: the gun's steering waits (its mouse would move the desktop's)");
    } else if (front) {
        r.behindSaid = false;
    }
    const bool allowed = now < r.activeUntil && front && !zoomed && r.haveAnswer && !menustate::Up();  // (behind the game's menu the mouse is its pointer's)
    const mountgun::SeatAngleOut o = mountgun::SeatAngleSteer(g_seat, r.angles, targetYaw, targetPitch, c, now, allowed);
    if ((o.counts[0] || o.counts[1]) && front) {
        INPUT in{};
        in.type = INPUT_MOUSE;
        in.mi.dx = o.counts[0];
        in.mi.dy = o.counts[1];
        in.mi.dwFlags = MOUSEEVENTF_MOVE;
        SendInput(1, &in, sizeof(in));
    }
    if (GetTickCount64() < g_logUntil.load(std::memory_order_relaxed)) {
        Log("Mounted gun: target %.2f %.2f | game %.2f %.2f%s | gap %.2f %.2f | sent %d %d | degrees a count x%.2f x%.2f | hands %c%c%s | body %.1f%s%s",
            targetYaw / kDeg, targetPitch / kDeg, c.yaw / kDeg, c.pitch / kDeg, c.fresh ? "" : " (stale)", o.gap[0], o.gap[1], o.counts[0], o.counts[1],
            r.angles.axis[0].gain, r.angles.axis[1].gain, r.holds.hold[0].on ? 'L' : '-', r.holds.hold[1].on ? 'R' : '-', r.testUntil >= 0.0 ? " (test)" : "",
            r.body.yaw / kDeg, allowed ? "" : " | held", o.stopped ? " | stopped" : "");
    }
    v.on = true;
    v.bodyYaw = r.body.yaw;
    const mountgun::V3 eye = mountgun::EyeAt(r.body, r.geo);
    v.eye[0] = eye.x, v.eye[1] = eye.y, v.eye[2] = eye.z;
    return v;
}

bool FireDown(const float trigger[2], const float squeeze[2]) {
    if (roofrun::InSeat())
        return roofrun::FireDown(trigger);
    float pull[2] = {trigger[0], trigger[1]}, grip[2] = {squeeze[0], squeeze[1]};
    if (g_run.testUntil >= 0.0 && !TestRefused()) {
        // (the seat's test: its grips held, its right trigger; never with a controller tracked, even the frame before SeatView cuts it short)
        grip[0] = grip[1] = 1.0f;
        pull[0] = 0.0f;
        pull[1] = g_run.testPull;
    }
    for (int i = 0; i < 2; ++i) {
        const float s = grip[i];
        g_holding[i] = s > (g_holding[i] ? 0.4f : 0.6f);
    }
    return mountgun::FireStep(g_fire, pull, g_holding);
}

void SetGun(bool on) {
    if (g_gunOn.exchange(on, std::memory_order_relaxed) != on)
        Log("Mounted gun: the gun in a gunner's seat %s", on ? "steered by the hands (weapon.txt mountgun 1: the Humvee's M2 from Uprising's run; never run in the "
                                                             "game before: docs/research/mounted_gun.md 6 and 7)"
                                                           : "as before (mountgun 0, or no line)");
}

void SetSeatFix(mountgun::FixSeats which) {
    const int w = static_cast<int>(which);
    if (g_seatFix.exchange(w, std::memory_order_relaxed) != w)
        Log("Mounted gun: %s", FixSaid(which));
}

void SetSeatArms(int mode, bool anySeat) {
    const int m = mode == 1 || mode == 2 ? mode : 0;
    const bool any = m != 0 && anySeat;
    const bool changed = g_seatArms.exchange(m, std::memory_order_relaxed) != m;
    if ((g_seatArmsAny.exchange(any, std::memory_order_relaxed) != any || changed) && m)
        Log("Mounted gun: %s, the gunner's own first-person arms %s",
            any ? "in any vehicle's seat the player controls (weapon.txt seatarms ... any: a test; the jet's and the tank's not proven)"
                : "in a seat the player controls told by its vehicle's measured name whose moving-head check has passed (the Humvee's M2; other seats as "
                  "the game draws them, Swordbreaker's truck too till its check passes: seatarms ... any for a test there)",
            m == 1 ? "seen from each eye's own place, told by their place (on by default since 2026-12-02: the game draws them from one place for both "
                     "eyes; weapon.txt seatarms 0 brings back the game's flat arms: docs/research/mounted_gun.md 14, 16)"
                   : "as the game draws them, each eye's place worked out and said, nothing moved (weapon.txt seatarms 2: a measure)");
    else if (changed)
        Log("Mounted gun: in a vehicle's seat the player controls, the gunner's own first-person arms as the game draws them, flat (weapon.txt seatarms 0)");
}

void SetLog(float seconds) {
    const float s = std::isfinite(seconds) ? mountgun::Clamp(seconds, 0.0f, 120.0f) : 0.0f;
    g_logUntil.store(s > 0.0f ? GetTickCount64() + static_cast<ULONGLONG>(s * 1000.0f) : 0, std::memory_order_relaxed);
}

void SetTurnMost(float degreesPerSecond) {
    const float d = std::isfinite(degreesPerSecond) && degreesPerSecond > 0.0f ? mountgun::Clamp(degreesPerSecond, 20.0f, 270.0f) : mountgun::kSeatTurnMost;
    if (g_turnMost.exchange(d, std::memory_order_relaxed) != d)
        Log("Mounted gun: the stick turns the body in a gun's seat at %.0f degrees a second at most", d);
}

void SetJetSeat(bool on) {
    if (g_jetOn.exchange(on, std::memory_order_relaxed) != on)
        Log("Jet: Going Hunting's seats %s", on ? "handled (weapon.txt jetseat 1, the default): the back seat's picture the jet's frame turned by the head, "
                                                  "its look by the head, the triggers and the left stick the jet's"
                                                : "as before (weapon.txt jetseat 0): an ordinary vehicle's seat");
}

void SetJetHead(bool on) {
    if (g_jetHead.exchange(on, std::memory_order_relaxed) != on)
        Log("Jet: the back seat's look %s", on ? "follows the head (weapon.txt jethead 1, the default: the game's camera turned by the mouse to where the head "
                                                 "looks in the jet)"
                                               : "by the right stick through the pad's right stick (weapon.txt jethead 0)");
}

void SetJetMeasure(int source) {
    const int s = jetseat::SourceOf(source);
    if (g_jetMeasure.exchange(s, std::memory_order_relaxed) != s)
        Log("Jet: the back seat's look reads the gimbal from %s (weapon.txt jetmeasure %d%s)",
            s == 0   ? "the game camera's rows as they read, trusted only with the jet calm (the first build's reading)"
            : s == 2 ? "the weapon camera's rows as the game wrote them, within 30 ms of their write, trusted only with the jet calm"
                     : "the game camera's rows, in a turn de-biased by a model of its 10-frame filter (the command plus the reading less the model's), "
                       "trusted with the jet calm or the model borne out",
            s, s == jetseat::kDefaultSource ? ", the default" : "");
}

void SetJetEye(bool fixed, float right, float up, float forward) {
    if (!std::isfinite(right) || !std::isfinite(up) || !std::isfinite(forward)) {
        right = jetseat::kSeatEye[0], up = jetseat::kSeatEye[1], forward = jetseat::kSeatEye[2];
    }
    right = mountgun::Clamp(right, -1.0f, 1.0f), up = mountgun::Clamp(up, 0.0f, 3.0f), forward = mountgun::Clamp(forward, 0.0f, 6.0f);
    const bool was = g_jetEyeFixed.exchange(fixed, std::memory_order_relaxed);
    const float before[3] = {g_jetEye[0].exchange(right, std::memory_order_relaxed), g_jetEye[1].exchange(up, std::memory_order_relaxed),
                             g_jetEye[2].exchange(forward, std::memory_order_relaxed)};
    if (was == fixed && (!fixed || (before[0] == right && before[1] == up && before[2] == forward)))
        return;
    if (fixed)
        Log("Jet: the back seat's eye at the seat's point right %.2f up %.2f forward %.2f m in the jet (weapon.txt jeteye%s), the head's own place on top; "
            "the game camera's sway in the jet left out (the helmet's sight hangs from the game's camera and moves with it)",
            right, up, forward,
            right == jetseat::kSeatEye[0] && up == jetseat::kSeatEye[1] && forward == jetseat::kSeatEye[2] ? ": the default" : "");
    else
        Log("Jet: the back seat's eye at the game camera's place with the head's on top (weapon.txt jeteye game: the first build's)");
}

void SetJetSteer(int rule) {
    const int r = rule == jetsteer::kSecondBuild ? jetsteer::kSecondBuild : jetsteer::kDefaultRule;
    if (g_jetSteer.exchange(r, std::memory_order_relaxed) != r)
        Log("Jet: the back seat's look is steered %s",
            r == jetsteer::kObserver ? "in turns too: the camera's own trailing of the jet worked out, its reading followed all the time (weapon.txt jetsteer 2, the "
                                       "default)"
                                     : "by the second build's rule, its reading taken only with the jet calm (weapon.txt jetsteer 1, for comparing)");
}

void SetJetLog(float seconds) {
    const float s = std::isfinite(seconds) ? mountgun::Clamp(seconds, 0.0f, 600.0f) : 0.0f;
    g_jetLogUntil.store(s > 0.0f ? GetTickCount64() + static_cast<ULONGLONG>(s * 1000.0f) : 0, std::memory_order_relaxed);
    if (s > 0.0f)
        Log("Jet: a line for each build in a jet seat for the next %.0f s (weapon.txt jetlog; 600 s at most)", s);
    else
        Log("Jet: the line for each build stopped (weapon.txt jetlog 0)");
}

void StartTest(float seconds, bool fire) {
    const int ms = std::isfinite(seconds) && seconds > 0.0f ? static_cast<int>(mountgun::Clamp(seconds, 1.0f, 120.0f) * 1000.0f) : 0;
    g_testAskFire.store(fire, std::memory_order_relaxed);
    g_testAskMs.store(ms, std::memory_order_relaxed);
}

}  // namespace mountseat
