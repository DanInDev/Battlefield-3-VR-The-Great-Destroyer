// The tank missions' other seats and every change between them (src/crewseats.h, and src/crewrun.cpp itself, as src/mountseat.cpp, tankrun.cpp and input.cpp
// run it), without the game: the seats' reads, the controllers and the scenes on scripted frames at 72 Hz, what the mod would send written down.
//   t  the seats told: the drone's whatever its name's end and its entry, the one inside the turret, every other; none by its word at 0
//   w  weapon.txt's words
//   q  the quiet lists
//   u  the use key in the drone's seat: a tap a press, again while held, ten times at most, nothing held as the seat began, a tap refused asked again
//   k  the drone's camera by the right stick
//   c  every seat change of both missions with everything held through it: nothing till it's let go, then all of it the new seat's
//   l  a load straight into each seat; d  a death in each
//   s  a scene that plays on in the seat; h  out of the tank, the moment before the scene and after it
//   p  the flat screen with the drone (podscreen.h): up, down as the seat is left, the tank's controls waiting for it
//   n  a seat not known, said once with its numbers
//   a  the look after a scene that began in a seat (aimback.h)
//   o  the hooks in the other sources
// Usage: crewseatstest. The exit code is the number of failed checks.

#include <windows.h>
#undef near
#undef far

#include <algorithm>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <initializer_list>
#include <iterator>
#include <limits>
#include <string>
#include <vector>

#include "../src/crewrun.cpp"

#include "../src/aimback.h"

// ---- What crewrun.cpp calls, in place of the mod's own ----
namespace {
std::vector<std::string> g_said;
bool g_sceneNow = false, g_screenNow = false, g_tapTakes = true;
int g_taps = 0;
short g_padX = 0, g_padY = 0;
}  // namespace
namespace logx {
void Write(const char* format, ...) {
    char line[2048];
    va_list args;
    va_start(args, format);
    std::vsnprintf(line, sizeof(line), format, args);
    va_end(args);
    g_said.push_back(line);
}
}  // namespace logx
namespace input {
bool InCutscene() { return g_sceneNow; }
bool TapInteract(const char*, const char**, char*, size_t) {
    g_taps += g_tapTakes;
    return g_tapTakes;
}
}  // namespace input
namespace podrun {
podscreen::Show Show() { return podscreen::Show::kEyes; }
bool OneView() { return g_screenNow; }
bool WordOn() { return true; }
}  // namespace podrun
namespace fullcamrun {
bool WordOn() { return false; }
void DroneTrigger(bool) {}
void DroneStick(float, float, short&, short&) {}
std::atomic<bool> g_on{false};
}  // namespace fullcamrun
namespace pad {
bool SetLook(short x, short y) {
    g_padX = x, g_padY = y;
    return true;
}
}  // namespace pad

namespace {

int g_failed = 0, g_counted = 0;
void Report(const char* id, const char* what, bool pass, const char* format = "", ...) {
    char numbers[1024];
    va_list args;
    va_start(args, format);
    std::vsnprintf(numbers, sizeof(numbers), format, args);
    va_end(args);
    std::printf("%-4s %-5s %s | %s\n", id, pass ? "PASS" : "FAIL", what, numbers);
    ++g_counted;
    g_failed += !pass;
}
constexpr float kNan = std::numeric_limits<float>::quiet_NaN();
constexpr double kFrame = 1.0 / 72.0;
constexpr char kTank[] = "vehicles/m1a2/m1abrams_sp007_Mesh", kRail[] = "vehicles/m1a2/m1abrams_sp_rail_Mesh", kUav[] = "levels/sp_tank/prefabs/dummy_uav_Mesh";

mountgun::SeatRead ReadOf(const char* name, int entry, bool controls = true, bool known = true, bool vehicle = true) {
    mountgun::SeatRead r;
    r.known = known, r.vehicle = vehicle, r.entry = entry, r.name = name, r.controls = controls;
    return r;
}
const mountgun::SeatRead kFoot = ReadOf(nullptr, -1, false, true, false), kGone = ReadOf(nullptr, -1, false, false, false);
int Said(const char* part) {
    int n = 0;
    for (const std::string& line : g_said)
        n += line.find(part) != std::string::npos;
    return n;
}

// The mod's frame: input.cpp's Sync by the seat the last frame told, then the seat read (mountseat::Frame: tankrun's kind, crewrun's frame).
struct Hands {
    float rightTrigger = 0.0f, leftTrigger = 0.0f, leftGrip = 0.0f, rightGrip = 0.0f, leftX = 0.0f, leftY = 0.0f, rightX = 0.0f, rightY = 0.0f;
};
const Hands kLetGoAll{};
Hands AllHeld() {
    Hands h;
    h.rightTrigger = h.leftTrigger = h.leftGrip = h.rightGrip = h.leftY = h.rightX = 1.0f;
    h.rightY = 0.3f;
    return h;
}
const Hands kAllHeld = AllHeld();
// What a frame sent.
struct Sent {
    bool fire = false, smoke = false, gas = false, turn = false, tap = false, look = false, footFire = false, footWalk = false, footTurn = false, footStance = false;
    bool Any() const { return fire || smoke || gas || turn || tap || look || footFire || footWalk || footTurn || footStance; }
    void Add(const Sent& s) {
        fire |= s.fire, smoke |= s.smoke, gas |= s.gas, turn |= s.turn, tap |= s.tap, look |= s.look;
        footFire |= s.footFire, footWalk |= s.footWalk, footTurn |= s.footTurn, footStance |= s.footStance;
    }
};
struct Mod {
    double now = 5000.0;
    tankseat::Hold hold;
    tankseat::Kind kind = tankseat::Kind::kNone;
    tankseat::Buttons buttons;
    tankseat::Drive drive;
    tankseat::Turret turret;
    Sent sent;
    bool Driving() const { return kind != tankseat::Kind::kNone || crewrun::Drone(); }
    bool Quiet(mountgun::What w) const { return crewrun::Quiet(w) || tankseat::Quiet(Driving() ? tankseat::Kind::kDriver : tankseat::Kind::kNone, w); }
    void Frame(const mountgun::SeatRead& read, const Hands& h, bool scene = false) {
        now += kFrame;
        // Sync.
        sent = Sent{};
        tankseat::ButtonsIn b;
        b.rightTrigger = h.rightTrigger, b.leftTrigger = h.leftTrigger;
        const tankseat::ButtonsOut o = tankseat::RouteButtons(buttons, crewrun::Drives() ? tankseat::Kind::kDriver : tankseat::Kind::kNone, b, now);
        const int taps = g_taps;
        if (crewrun::Listens())
            crewrun::Controls(now, h.rightTrigger, h.leftTrigger, h.leftGrip, h.rightGrip, h.leftX, h.leftY, h.rightX, h.rightY);
        sent.fire = o.fire, sent.smoke = o.smoke, sent.tap = g_taps > taps;
        if (Driving()) {
            if (crewrun::DroneSticks(h.rightX, h.rightY)) {
                sent.look = g_padX || g_padY;
            } else if (crewrun::Drives()) {
                const tankseat::Words w;
                const tankseat::DriveOut d = tankseat::DriveStick(drive, h.leftX, h.leftY, w);
                const tankseat::TurretOut t = tankseat::TurretStick(turret, h.rightX, h.rightY, static_cast<float>(kFrame), w, 0.0f, 0.0f, false);
                sent.gas = d.rt || d.lt || d.steer, sent.turn = t.rx || t.ry;
            } else {
                drive = tankseat::Drive{}, turret = tankseat::Turret{};
            }
        } else if (!g_sceneNow) {
            sent.footFire = h.rightTrigger > 0.6f && !crewrun::FireHeld();
            sent.footWalk = std::fabs(h.leftX) + std::fabs(h.leftY) > 0.2f && !Quiet(mountgun::kWalk);
            sent.footTurn = std::fabs(h.rightX) > 0.2f && !crewrun::TurnHeld();
            sent.footStance = std::fabs(h.rightY) > 0.2f && !Quiet(mountgun::kStance);
        }
        // The seat.
        g_sceneNow = scene;
        const bool known = jetseat::Known(read);
        if (kind != tankseat::Kind::kNone || read.vehicle)
            kind = crewrun::Tank(tankseat::HoldStep(hold, tankseat::Tell(read, true), known, now), read, known, now);
        crewrun::Frame(read, "", read.vehicle ? 0x12345678u : 0u, false, now);
    }
    // Seconds of it; true when anything was sent.
    bool Run(const mountgun::SeatRead& read, const Hands& h, double seconds, bool scene = false) {
        bool any = false;
        for (const double end = now + seconds; now < end;) {
            Frame(read, h, scene);
            any = any || sent.Any();
        }
        return any;
    }
    // The same as the seat changes: its first frame's Sync came before the seat was read again, so it is still the old seat's (what was down stays down 14 ms
    // more, nothing is pressed anew) and isn't counted.
    bool Into(const mountgun::SeatRead& read, const Hands& h, double seconds, bool scene = false) {
        Frame(read, h, scene);
        return Run(read, h, seconds, scene);
    }
    // Every control let go and used again: what of it works.
    Sent Use(const mountgun::SeatRead& read, bool scene = false) {
        Sent all;
        Run(read, kLetGoAll, 0.1, scene);
        for (int i = 0; i < 20; ++i) {
            Frame(read, kAllHeld, scene);
            all.Add(sent);
        }
        Run(read, kLetGoAll, 0.1, scene);
        return all;
    }
};
bool Drivers(const Sent& s) { return s.fire && s.smoke && s.gas && s.turn && !s.tap && !s.look && !s.footFire && !s.footWalk; }
bool Drones(const Sent& s) { return s.tap && s.look && !s.fire && !s.smoke && !s.gas && !s.turn && !s.footFire && !s.footWalk; }
bool OnFoot(const Sent& s) { return s.footFire && s.footWalk && s.footTurn && s.footStance && !s.fire && !s.tap && !s.look && !s.gas; }
void Fresh(Mod& m) {  // out of everything, on foot, nothing held
    g_screenNow = false;
    const double now = m.now + 100.0;
    m.Run(kFoot, kLetGoAll, 1.0);
    m = Mod{};
    m.now = now;
    m.Run(kFoot, kLetGoAll, 0.1);
}

const mountgun::SeatRead kDriverRead = ReadOf(kTank, 0), kRoofRead = ReadOf(kTank, 1), kInsideRead = ReadOf(kTank, 2), kDroneRead = ReadOf(kUav, 1),
                         kRailRead = ReadOf(kRail, 2);
double g_at = 5000.0;  // (one clock through the whole run: crewrun.cpp's state goes on from check to check)
Mod Begin() {
    Mod m;
    m.now = g_at;
    Fresh(m);
    return m;
}
void End(Mod& m) {
    Fresh(m);
    g_at = m.now;
}

// ---- t ----
void Told() {
    const bool drone = TellDrone(kDroneRead, true) && TellDrone(ReadOf("Levels/SP_Tank/Prefabs/DUMMY_UAV_mesh", 1), true) &&
                       TellDrone(ReadOf("levels/sp_tank/uav02_Mesh", 0), true) && TellDrone(ReadOf(kUav, 1, false), true);
    int wrong = 0;
    for (const char* name : {kTank, kRail, "vehicles/f18_sp03/f16_sp_ride_Mesh", "vehicles/humvee/humvee_Mesh", "", static_cast<const char*>(nullptr)})
        wrong += TellDrone(ReadOf(name, 1), true);
    wrong += TellDrone(kDroneRead, false) + TellDrone(ReadOf(kUav, 1, true, false), true) + TellDrone(ReadOf(kUav, 1, true, true, false), true);
    Report("t1", "the drone's seat, a name a little off and another entry too; nothing else, none with droneseat 0", drone && !wrong, "%d wrong", wrong);
    Report("t2", "as expected only: entry 1 of dummy_uav_Mesh, controlled",
           DroneAsExpected(kDroneRead) && !DroneAsExpected(ReadOf(kUav, 0)) && !DroneAsExpected(ReadOf("levels/x/uav_Mesh", 1)) && !DroneAsExpected(ReadOf(kUav, 1, false)));
    const bool inside = TellInside(kInsideRead, true) && TellInside(ReadOf(kTank, 2, false), true);
    wrong = TellInside(kDriverRead, true) + TellInside(kRoofRead, true) + TellInside(ReadOf(kTank, 3), true) + TellInside(kRailRead, true) + TellInside(kInsideRead, false) +
            TellInside(ReadOf(nullptr, 2), true) + TellInside(kFoot, true);
    Report("t3", "the seat inside the turret: the player's tank's entry 2, whoever he controls; not the roof's, not Thunder Run's second tank's, none with quietseat 0",
           inside && !wrong, "%d wrong", wrong);
}

// ---- w ----
void WordsTaken() {
    Words w;
    const bool d = w.drone && w.quiet && !w.log;
    const bool took = ReadWord("droneseat 0", w) && ReadWord("quietseat 0", w) && !w.drone && !w.quiet;
    const bool back = ReadWord("droneseat", w) && ReadWord("quietseat 1", w) && w.drone && w.quiet;
    const bool log = !ReadWord("tanklog 1", w) && w.log;
    const bool others = !ReadWord("tankseat 0", w) && !ReadWord("droneseats 0", w) && !ReadWord("podscreen 0", w) && !ReadWord("", w) && !ReadWord(nullptr, w) && w.drone && w.quiet;
    Report("w1", "droneseat and quietseat on without a line, 0 off; tanklog looked at and left to the tank's reader; no other line taken", d && took && back && log && others,
           "%d %d %d %d %d", d, took, back, log, others);
    // The file read: in force then, said when it changes, a file without the lines the defaults again.
    Mod m = Begin();
    g_said.clear();
    crewrun::WordsRead();
    const int quietly = static_cast<int>(g_said.size());
    crewrun::Word("droneseat 0");
    crewrun::WordsRead();
    m.Run(kDroneRead, kLetGoAll, 0.5);
    const bool off = !crewrun::Drone() && !m.Driving() && !Said("the player looks through the drone");
    crewrun::Word("quietseat 0");
    crewrun::WordsRead();
    m.Run(kInsideRead, kLetGoAll, 0.5);
    const bool offInside = m.kind == tankseat::Kind::kNone && !m.Driving() && !m.Quiet(mountgun::kFreeHands);
    crewrun::WordsRead();
    m.Run(kInsideRead, kLetGoAll, 0.1);
    Report("w2", "off: both seats as before the mod knew them; the defaults back with the lines gone; said as they change, not at a plain start",
           !quietly && off && offInside && m.kind == kInsideKind && Said("weapon.txt droneseat 0") == 1 && Said("(quietseat 0)") == 1, "%d %d %d, %d lines", quietly, off,
           offInside, static_cast<int>(g_said.size()));
    End(m);
}

// ---- q ----
void QuietLists() {
    Mod m = Begin();
    int wrong = 0;
    m.Run(kDroneRead, kLetGoAll, 0.5);
    for (int i = 0; i < mountgun::kWhatCount; ++i) {
        const auto w = static_cast<mountgun::What>(i);
        const bool kept = w == mountgun::kFire || w == mountgun::kUse || w == mountgun::kRecenter || w == mountgun::kSprintKey;
        wrong += m.Quiet(w) == kept;
    }
    Report("q1", "the drone's seat: all quiet but the use button and the recenter (the fire and the sprint are the seat's own rule: nothing)", !wrong, "%d wrong", wrong);
    wrong = 0;
    m.Run(kInsideRead, kLetGoAll, 0.5);
    for (int i = 0; i < mountgun::kWhatCount; ++i)
        wrong += m.Quiet(static_cast<mountgun::What>(i)) != tankseat::Quiet(tankseat::Kind::kDriver, static_cast<mountgun::What>(i));
    int awake = 0;
    for (const mountgun::What w : {mountgun::kFreeHands, mountgun::kHolsters, mountgun::kMagazines, mountgun::kGrenadesByHand, mountgun::kGrenadeKey, mountgun::kJump,
                                   mountgun::kStance, mountgun::kReloadKey, mountgun::kWeaponKeys, mountgun::kWalk})
        awake += !m.Quiet(w);
    Report("q2", "inside the turret: the driver's list, so no hands, holsters, magazines, grenades, jump, stance or reload", !wrong && !awake, "%d wrong, %d awake", wrong, awake);
    const Sent s = m.Use(kInsideRead);
    Report("q3", "... and no control does anything there", !s.Any());
    End(m);
    wrong = 0;
    for (int i = 0; i < mountgun::kWhatCount; ++i)
        wrong += m.Quiet(static_cast<mountgun::What>(i));
    Report("q4", "on foot nothing is quiet", !wrong && !crewrun::Listens() && !crewrun::FireHeld() && !crewrun::TurnHeld(), "%d quiet", wrong);
}

// ---- u ----
void UseKey() {
    Mod m = Begin();
    const auto count = [&](const Hands& h, double seconds) {
        const int was = g_taps;
        m.Run(kDroneRead, h, seconds);
        return g_taps - was;
    };
    Hands trigger, left, right;
    trigger.rightTrigger = 1.0f, left.leftGrip = 1.0f, right.rightGrip = 1.0f;
    count(kLetGoAll, 0.5);
    const int one = count(trigger, 0.2), rest = count(kLetGoAll, 0.5), two = count(left, 0.2);
    count(kLetGoAll, 0.5);
    const int three = count(right, 0.2);
    count(kLetGoAll, 0.5);
    Report("u1", "the right trigger, the left grip, the right grip: a tap a press, none after", one == 1 && rest == 0 && two == 1 && three == 1, "%d %d %d %d", one, rest, two, three);
    const int second = count(trigger, 1.0), on = count(trigger, 10.0);
    count(kLetGoAll, 0.5);
    Report("u2", "held a second: again every 0.35 s; held on, ten times more and that's all", second == 3 && second + on == 11, "%d in 1 s, %d in all", second, second + on);
    Hands leftTrigger;
    leftTrigger.leftTrigger = 1.0f, leftTrigger.leftY = 1.0f;
    const int none = count(leftTrigger, 1.0);
    count(kLetGoAll, 0.5);
    Hands light;
    light.rightTrigger = 0.5f, light.rightGrip = 0.5f;
    const int half = count(light, 0.5);
    Hands broken;
    broken.rightTrigger = kNan, broken.rightGrip = kNan, broken.rightX = kNan;
    const int notNumber = count(broken, 0.5);
    Report("u3", "the left trigger, the left stick, a half pull, a trigger not read: nothing", none == 0 && half == 0 && notNumber == 0, "%d %d %d", none, half, notNumber);
    count(kLetGoAll, 0.5);
    // The key down still (a tap within its last): asked again till it takes, for half a second.
    g_tapTakes = false;
    const int refused = count(trigger, 0.2);
    g_tapTakes = true;
    const int then = count(trigger, 0.05);
    count(kLetGoAll, 0.5);
    g_tapTakes = false;
    count(trigger, 0.1);
    count(kLetGoAll, 0.6);
    g_tapTakes = true;
    const int late = count(kLetGoAll, 0.5);
    Report("u4", "a tap the use key couldn't take yet goes in as soon as it can; not half a second later", refused == 0 && then == 1 && late == 0, "%d %d %d", refused, then, late);
    count(trigger, 0.1);
    crewrun::Release(false);
    const int after = count(trigger, 1.0);
    count(kLetGoAll, 0.1);
    const int fresh = count(trigger, 0.1);
    Report("u5", "the game's window behind another and back: a trigger held through it does nothing till it's let go", after == 0 && fresh == 1, "%d %d", after, fresh);
    End(m);
}

// ---- k ----
// What the game's own curve for the drone (RemoteGunner_Roll) gives for the pad's value, its dead zone taken off first.
float GameTurn(float pad) {
    const float at[] = {0.0f, 0.2f, 0.5f, 0.85f, 1.0f}, gives[] = {0.0f, 0.006f, 0.018f, 0.045f, 0.085f};
    const float x = (pad - 0.30f) / 0.70f;
    for (int i = 1; i < 5; ++i)
        if (x <= at[i])
            return x <= 0.0f ? 0.0f : gives[i - 1] + (gives[i] - gives[i - 1]) * (x - at[i - 1]) / (at[i] - at[i - 1]);
    return gives[4];
}
void Camera() {
    Mod m = Begin();
    Hands h;
    h.rightX = 1.0f;
    m.Run(kDroneRead, kLetGoAll, 0.5);
    m.Frame(kDroneRead, h);
    const int full = g_padX, side = g_padY;
    h.rightX = 0.0f, h.rightY = -0.5f;
    m.Frame(kDroneRead, h);
    const int down = g_padY;
    h.rightY = 0.1f;
    m.Frame(kDroneRead, h);
    const int rest = g_padX | g_padY;
    Report("k1", "the right stick into the pad's: full to the side, half down, at rest inside 0.12", full == 32767 && side == 0 && down < -18000 && down > -21000 && !rest,
           "%d %d, %d, %d", full, side, down, rest);
    float last = 0.0f, step = 0.0f, first = 0.0f;
    bool even = true;
    for (int i = 13; i <= 100; ++i) {
        short x = 0, y = 0;
        DroneStick(i / 100.0f, 0.0f, x, y);
        const float turn = GameTurn(x / 32767.0f) / 0.085f;
        even = even && turn > last && y == 0;
        first = i == 13 ? turn : first;
        step = std::max(step, turn - last);
        last = turn;
    }
    short x = 0, y = 0, x1 = 0, y1 = 0;
    DroneStick(0.3f, 0.3f, x, y);
    DroneStick(kNan, 0.5f, x1, y1);
    Report("k3", "through the game's dead zone and its curve for this seat every push past the rest turns it, more the further, no jump; a slanted push slanted",
           even && first > 0.0f && first < 0.01f && step < 0.04f && last > 0.999f && x == y && x > 0 && !x1 && !y1, "%.3f of its most at 0.13, the largest step %.3f", first,
           step);
    h.rightY = 1.0f;
    m.Frame(kDroneRead, h);
    const bool was = g_padY > 0;
    m.Frame(kDriverRead, h);
    Report("k2", "at rest the frame the seat is left", was && !g_padX && !g_padY, "%d", g_padY);
    m.Run(kDroneRead, kLetGoAll, 0.5);
    m.Frame(kDroneRead, h);
    crewrun::Release(false);  // (another window in front: the stick turns on through the pad, which the game still reads)
    m.Frame(kDroneRead, h);
    const bool on = g_padY > 0;
    crewrun::Release(true);
    m.Frame(kDroneRead, h);
    Report("k4", "another window in front: the camera still turns; no session: at rest till the stick is let go", on && !g_padY, "%d %d", on, g_padY);
    End(m);
}

// ---- c ----
void Changes() {
    const struct {
        const char* id;
        const char* what;
        mountgun::SeatRead from, to;
        bool (*works)(const Sent&);
        const char* said;
    } changes[] = {
        {"c1", "Thunder Run, the driver's seat to the drone's", kDriverRead, kDroneRead, &Drones, "the player looks through the drone"},
        {"c2", "Thunder Run, the drone's back to the driver's", kDroneRead, kDriverRead, &Drivers, "moved from the drone's seat to the tank's driver's seat"},
        {"c3", "Thunder Run, the driver's seat to on foot", kDriverRead, kFoot, &OnFoot, "on foot: what was held"},
        {"c4", "Fear No Evil, the driver's seat to the one inside", kDriverRead, kInsideRead, nullptr, "the player sits inside the tank's turret"},
        {"c5", "the drone's seat to on foot (the mission's end, a load)", kDroneRead, kFoot, &OnFoot, "the player left the drone's seat"},
        {"c6", "inside the turret to on foot", kInsideRead, kFoot, &OnFoot, nullptr},
    };
    for (const auto& c : changes) {
        Mod m = Begin();
        m.Run(c.from, kLetGoAll, 1.0);
        m.Run(c.from, kAllHeld, 0.5);  // (pressed in the old seat)
        g_said.clear();
        const bool through = m.Into(c.to, kAllHeld, 2.0);  // (held through the change)
        const Sent s = m.Use(c.to);
        const bool works = c.works ? c.works(s) : !s.Any();
        const bool said = !c.said || Said(c.said) == 1;
        Report(c.id, c.what, !through && works && said, "held through it: %s; let go and used again: %s; said %d", through ? "SOMETHING" : "nothing", works ? "its own" : "WRONG", said);
        End(m);
    }
    // One control let go at a time: only that one is the player's again.
    Mod m = Begin();
    m.Run(kDriverRead, kLetGoAll, 1.0);
    m.Run(kDriverRead, kAllHeld, 0.5);
    m.Run(kFoot, kAllHeld, 1.0);
    Hands h = kAllHeld;
    h.leftY = 0.0f;
    m.Run(kFoot, h, 0.1);
    m.Frame(kFoot, kAllHeld);
    const bool walk = m.sent.footWalk && !m.sent.footFire && !m.sent.footTurn;
    h = kAllHeld;
    h.rightTrigger = 0.0f;
    m.Run(kFoot, h, 0.1);
    m.Frame(kFoot, kAllHeld);
    const bool notFire = !m.sent.footFire;  // (the left trigger still held: either fires a gun)
    h.leftTrigger = 0.0f;
    m.Run(kFoot, h, 0.1);
    m.Frame(kFoot, kAllHeld);
    Report("c7", "on foot each stick is back as it's let go, the fire once both triggers are", walk && notFire && m.sent.footFire && !m.sent.footTurn, "%d %d %d %d", walk, notFire,
           m.sent.footFire, m.sent.footTurn);
    End(m);
    // The roof's guns have rules of their own (mountseat.cpp's): here only that none of these seats' is left on, and that what was held is still known held.
    const struct {
        const char* id;
        const char* what;
        mountgun::SeatRead from, to;
    } roofs[] = {{"c8", "Thunder Run, on foot to the second tank's roof gun", kFoot, kRailRead},
                 {"c9", "Fear No Evil, inside the turret to the roof's gun", kInsideRead, kRoofRead}};
    for (const auto& c : roofs) {
        Mod r = Begin();
        r.Run(c.from, kLetGoAll, 1.0);
        g_said.clear();
        r.Run(c.to, kLetGoAll, 1.0);
        int quiet = 0;
        for (int i = 0; i < mountgun::kWhatCount; ++i)
            quiet += r.Quiet(static_cast<mountgun::What>(i));
        Report(c.id, c.what, !r.Driving() && !quiet && !crewrun::Listens() && !Said("no rules for"), "nothing of these seats' left on, %d quiet", quiet);
        End(r);
    }
    // And from it: Fear No Evil begins on the roof and goes down into the driver's seat.
    Mod r = Begin();
    r.Run(kRoofRead, kLetGoAll, 1.0);
    r.Run(kRoofRead, kAllHeld, 0.5);
    const bool through = r.Into(kDriverRead, kAllHeld, 2.0);
    Report("c10", "Fear No Evil, the roof's gun to the driver's seat, everything held: nothing till it's let go", !through && Drivers(r.Use(kDriverRead)));
    End(r);
    // A read missed a frame or a tenth of a second in each seat: the seat goes on, nothing starts afresh.
    int broken = 0;
    for (const mountgun::SeatRead& seat : {kDriverRead, kInsideRead, kDroneRead}) {
        Mod q = Begin();
        q.Run(seat, kLetGoAll, 1.0);
        const Seat was = crewrun::SeatNow();
        for (int i = 0; i < 8; ++i) {
            q.Frame(kGone, kLetGoAll);
            broken += crewrun::SeatNow() != was || crewrun::g_waits.load();
        }
        q.Frame(seat, kLetGoAll);
        broken += was == Seat::kNone || crewrun::SeatNow() != was || crewrun::g_waits.load();
        End(q);
    }
    Report("c11", "a seat's read missed for a tenth of a second: the seat goes on", !broken, "%d frames wrong", broken);
}

// ---- l, d ----
void LoadsAndDeaths() {
    const struct {
        const char* load;
        const char* death;
        const char* what;
        mountgun::SeatRead seat;
        Seat is;
        bool (*works)(const Sent&);
    } seats[] = {
        {"l1", "d1", "the driver's seat", kDriverRead, Seat::kDriver, &Drivers},
        {"l2", "d2", "the seat inside", kInsideRead, Seat::kInside, nullptr},
        {"l3", "d3", "the drone's seat", kDroneRead, Seat::kDrone, &Drones},
    };
    for (const auto& s : seats) {
        Mod m = Begin();
        // A load: nothing read for a while, then him in the seat with everything held.
        m.Run(kGone, kLetGoAll, 3.0);
        const bool held = m.Into(s.seat, kAllHeld, 1.0);
        const Sent used = m.Use(s.seat);
        Report(s.load, (std::string("a load straight into ") + s.what + ", everything held").c_str(),
               !held && crewrun::SeatNow() == s.is && (s.works ? s.works(used) : !used.Any()), "%s", held ? "SOMETHING" : "nothing till it's let go");
        // A death there: nothing read for a second and a half (the reload), then him in the seat again, or on foot at a checkpoint.
        m.Run(s.seat, kAllHeld, 0.5);
        m.Run(kGone, kAllHeld, 0.5);
        const bool dead = m.Run(kGone, kAllHeld, 1.0);
        const bool none = !dead && crewrun::SeatNow() == Seat::kNone && !m.Driving();
        const bool again = m.Run(s.seat, kAllHeld, 1.0);
        const Sent second = m.Use(s.seat);
        const bool there = !again && (s.works ? s.works(second) : !second.Any());
        m.Run(s.seat, kAllHeld, 0.5);
        m.Run(kGone, kAllHeld, 1.5);
        const bool foot = m.Run(kFoot, kAllHeld, 1.0);
        const bool onFoot = !foot && OnFoot(m.Use(kFoot));
        Report(s.death, (std::string("a death in ") + s.what + ": the seat again after the reload; on foot after another").c_str(), none && there && onFoot,
               "gone %d, the seat again %d, on foot %d", none, there, onFoot);
        End(m);
    }
}

// ---- s, h ----
void Scenes() {
    Mod m = Begin();
    m.Run(kRoofRead, kLetGoAll, 1.0);
    g_said.clear();
    const bool began = m.Into(kDriverRead, kAllHeld, 0.1), plays = m.Run(kDriverRead, kLetGoAll, 2.0, true), used = m.Use(kDriverRead, true).Any(),
               held = m.Run(kDriverRead, kAllHeld, 1.0, true) || m.Run(kDriverRead, kAllHeld, 1.0);
    const Sent s = m.Use(kDriverRead);
    Report("s1", "Fear No Evil's driver's seat taken in a scene: nothing while it plays whatever is pressed, then what's held once it's let go",
           !began && !plays && !used && !held && Drivers(s) && Said("a scripted scene plays in the tank's driver's seat") == 1 &&
               Said("the scene in the tank's driver's seat is over") == 1,
           "%d %d %d %d, after it %d", began, plays, used, held, Drivers(s));
    m.Run(kInsideRead, kLetGoAll, 1.0);
    m.Run(kDriverRead, kLetGoAll, 0.05);
    const bool early = m.Run(kDriverRead, kAllHeld, 0.1) || m.Run(kDriverRead, kAllHeld, 1.0, true);
    Report("s2", "a scene told a few pictures after the seat changed: a pull in that moment does nothing", !early);
    End(m);

    // Out of the tank: a moment with no scene yet (the level takes the tank away 0.1 s after it), the scene, his rifle in the hand.
    m = Begin();
    m.Run(kDriverRead, kLetGoAll, 1.0);
    int awake = 0, look = 0;
    for (int i = 0; i < 8; ++i) {
        m.Frame(kFoot, kLetGoAll);
        awake += !m.Quiet(mountgun::kFreeHands) + !m.Quiet(mountgun::kHolsters) + !m.Quiet(mountgun::kMagazines) + !m.Quiet(mountgun::kGrenadesByHand);
        look += m.Quiet(mountgun::kLookWrites) + m.Quiet(mountgun::kLookSearch) + m.Quiet(mountgun::kMouseAim);
    }
    Report("h1", "the hatch: out of the seat, before the scene, no hands, holsters, magazines or grenades; the look isn't held", !awake && !look, "%d awake, %d held", awake, look);
    m.Run(kFoot, kLetGoAll, 22.0, true);
    m.Frame(kFoot, kLetGoAll);
    int quiet = 0;
    for (int i = 0; i < mountgun::kWhatCount; ++i)
        quiet += m.Quiet(static_cast<mountgun::What>(i));
    Report("h2", "the first picture after the scene: nothing of these rules holds the hands, the look or the walk", !quiet && !crewrun::Listens(), "%d quiet", quiet);
    m.Run(kDriverRead, kLetGoAll, 1.0);
    m.Run(kDriverRead, kAllHeld, 1.0);
    m.Run(kFoot, kAllHeld, 0.1);
    m.Run(kFoot, kAllHeld, 5.0, true);
    const bool still = m.Run(kFoot, kAllHeld, 1.0);
    Report("h3", "a trigger or a stick held from the seat through the whole scene does nothing after it till it's let go", !still && OnFoot(m.Use(kFoot)));
    End(m);
    // No scene at all (a load on foot): the hands back after the moment.
    m = Begin();
    m.Run(kDriverRead, kLetGoAll, 1.0);
    m.Run(kFoot, kLetGoAll, 0.35);
    Report("h4", "no scene comes: the hands are back in a third of a second", !m.Quiet(mountgun::kFreeHands));
    End(m);
}

// ---- p ----
void Screen() {
    Mod m = Begin();
    podscreen::State state;
    podscreen::In in;
    in.perEye = in.session = in.soldier = true;
    int views = 2;
    double askedAt = 0.0, upAt = 0.0, backAt = 0.0, askedTwoAt = 0.0;
    bool drove = false;
    const auto frame = [&](const mountgun::SeatRead& read, const Hands& h) {
        // (The game builds each frame the way it was asked the frame before.)
        ++in.builds;
        in.builtViews = views;
        in.eyePictures = views == 2 ? 2 : 0;
        in.podSeat = crewrun::Drone();
        in.now = m.now;
        const podscreen::Out out = podscreen::Step(state, in);
        views = out.one ? 1 : 2;
        const bool screen = g_screenNow;
        g_screenNow = out.one || out.show != podscreen::Show::kEyes;
        if (out.event == podscreen::Event::kAskedOne)
            askedAt = m.now;
        if (out.event == podscreen::Event::kScreenUp)
            upAt = m.now;
        if (out.event == podscreen::Event::kAskedTwo)
            askedTwoAt = m.now;
        if (out.event == podscreen::Event::kEyesBack)
            backAt = m.now;
        m.Frame(read, h);
        drove = drove || (screen && m.sent.Any() && read.name == kTank);
    };
    for (int i = 0; i < 72; ++i)
        frame(kDriverRead, kLetGoAll);
    const double at = m.now;
    for (int i = 0; i < 72 * 3; ++i)
        frame(kDroneRead, kLetGoAll);
    const double left = m.now;
    drove = false;
    for (int i = 0; i < 72; ++i)
        frame(kDriverRead, i & 4 ? kAllHeld : kLetGoAll);  // (pumped as it changes)
    Report("p1", "the drone's picture on the flat screen a tenth of a second after its seat, the eyes back a tenth after it's left",
           askedAt >= at && upAt > askedAt && upAt - at < 0.12 && askedTwoAt >= left && backAt > askedTwoAt && backAt - left < 0.12,
           "asked %.0f ms after, up %.0f ms after; the eyes asked %.0f ms after it was left, back %.0f ms after", (askedAt - at) * 1000.0, (upAt - at) * 1000.0,
           (askedTwoAt - left) * 1000.0, (backAt - left) * 1000.0);
    Report("p2", "nothing of the tank's while its screen is still up", !drove && !g_screenNow);
    for (int i = 0; i < 4; ++i)
        frame(kDriverRead, kLetGoAll);
    frame(kDriverRead, kAllHeld);
    frame(kDriverRead, kAllHeld);
    Report("p3", "then the driver's controls again", m.sent.fire && m.sent.gas);
    End(m);
}

// ---- n ----
void Unknown() {
    constexpr char kLine[] = "a seat the mod has no rules for";
    Mod m = Begin();
    g_said.clear();
    const mountgun::SeatRead boat = ReadOf("vehicles/rhib/rhib_Mesh", 3);
    m.Run(boat, kLetGoAll, 5.0);
    int n = Said(kLine);
    const bool numbers = Said("entry 3 of \"vehicles/rhib/rhib_Mesh\"") == 1 && Said("vehicle 12345678") == 1;
    const bool plays = !m.Driving() && !m.Quiet(mountgun::kFreeHands) && !crewrun::Listens();
    Report("n1", "a seat not known: said once with its mesh, entry and vehicle, played as the game has it", n == 1 && numbers && plays, "%d lines", n);
    m.Run(ReadOf("vehicles/rhib/rhib_Mesh", 4), kLetGoAll, 1.0);
    m.Run(kFoot, kLetGoAll, 1.0);
    m.Run(boat, kLetGoAll, 1.0);
    n = Said(kLine);
    g_said.clear();
    m.Run(kFoot, kLetGoAll, 1.0);
    m.Run(ReadOf(nullptr, 0), kLetGoAll, 0.5);
    const int soon = Said(kLine);
    m.Run(ReadOf(nullptr, 0), kLetGoAll, 1.0);
    Report("n2", "another entry of it and a new sitting said too; a mesh not read once it hasn't been for a second", n == 3 && soon == 0 && Said("a mesh not read") == 1, "%d, %d", n,
           soon);
    g_said.clear();
    for (const mountgun::SeatRead& r :
         {kDriverRead, kRoofRead, kInsideRead, kDroneRead, kRailRead, ReadOf("vehicles/f18_sp03/f16_sp_ride_Mesh", 1), ReadOf("vehicles/f18_sp03/f16_sp_ride_Mesh", 2),
          ReadOf("vehicles/car/car_Mesh", 2, false), ReadOf(kTank, 3, false)}) {
        m.Run(kFoot, kLetGoAll, 0.5);
        m.Run(r, kLetGoAll, 2.0);
    }
    Report("n3", "never of the tank's seats, the roof guns', the drone's, the jet's, nor one he keeps his own soldier in (a car's passenger)", !Said(kLine), "%d", Said(kLine));
    m.Run(kFoot, kLetGoAll, 0.5);
    g_said.clear();
    m.Run(ReadOf(kUav, 0), kLetGoAll, 1.0);
    Report("n4", "the drone at another entry: its rules, and the line asks for a report", crewrun::Drone() && Said("please send this line") == 1);
    End(m);
    // The log's second, and none without its word.
    m = Begin();
    g_said.clear();
    m.Run(kDroneRead, kLetGoAll, 5.0);
    const int without = static_cast<int>(g_said.size());
    crewrun::Word("tanklog 1");
    crewrun::WordsRead();
    g_said.clear();
    m.Run(kDroneRead, kLetGoAll, 5.0);
    const int with = Said("the drone's stick into the pad");
    crewrun::WordsRead();
    Report("n5", "a line a second under tanklog 1, none without", without == 1 && with >= 4 && with <= 6, "%d, %d", without, with);
    End(m);
}

// ---- a ----
void LookAfter() {
    // Thunder Run's exit: the level begins in the tank (the follower never saw a soldier on foot), the scene begins in the seat and goes on without it. The
    // first frame of play: his weapon's slot read, the game's camera back on it, or not yet.
    const auto after = [](float cameraOff, int& waited) {
        aimback::Follow f;
        uint64_t t = 1000000;
        for (int i = 0; i < 72 * 30; ++i)
            f.Scene(t += 14);  // (aim::Forget each frame of the seat and the scene)
        aimback::Place p;
        p.why = aimback::Why::kFound;
        p.yaw = 0x2000, p.atYaw = 1.2f, p.atPitch = 0.05f;
        aimback::Now n;
        n.soldier = 0x400000, n.serial = 3, n.haveCamera = true, n.cameraYaw = 1.2f + cameraOff, n.cameraPitch = 0.05f;
        for (waited = 0; waited < 100; ++waited) {
            n.now = t += 14;
            if (f.Step(p, n) == aimback::Go::kTake)
                return f.first;
        }
        return false;
    };
    int on = 0, off = 0;
    const bool at = after(0.05f, on), away = after(0.6f, off);
    Report("a1", "weapon.txt aimback 1: the look is taken on the first frame after a scene that began in the tank; with the game's camera still elsewhere, 0.3 s later at most",
           at && on == 0 && away && off * 14 <= 310, "%d frames, %d frames (%d ms)", on, off, off * 14);
}

// ---- o ----
std::string Source(const char* name) {
    for (const char* root : {"src\\", "..\\src\\"}) {
        std::ifstream in(std::string(root) + name, std::ios::binary);
        if (!in)
            continue;
        std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        text.erase(std::remove(text.begin(), text.end(), '\r'), text.end());
        return text;
    }
    return {};
}
void Hooks() {
    const std::string in = Source("input.cpp"), tank = Source("tankrun.cpp"), head = Source("tankrun.h"), pod = Source("podrun.cpp"), seat = Source("mountseat.cpp"),
                      skin = Source("skin.cpp");
    if (in.empty() || tank.empty() || head.empty() || pod.empty() || seat.empty() || skin.empty()) {
        std::printf("o    SKIP  the sources not read here (run from the project's folder)\n");
        return;
    }
    const auto has = [](const std::string& text, const char* what) { return text.find(what) != std::string::npos; };
    const auto order = [](const std::string& text, std::initializer_list<const char*> parts) {
        size_t at = 0;
        for (const char* part : parts) {
            at = text.find(part, at);
            if (at == std::string::npos)
                return false;
            ++at;
        }
        return true;
    };
    Report("o1", "tankrun: the drone is one of its seats for every gate, its picture and its controls aren't the tank's, the driver's wait",
           has(head, "g_driving.load(std::memory_order_relaxed) || crewrun::Drone()") && has(tank, "crewrun::Tank(HoldStep(g_hold, Tell(read, w.seat), known, now), read, known, now)") &&
               has(tank, "if (!g_driving.load(std::memory_order_relaxed) || !gameRows)") && has(tank, "RouteButtons(g_buttons, crewrun::Drives() ? Kind::kDriver : Kind::kNone, b, now)") &&
               order(tank, {"void Sticks(", "if (!crewrun::Drives()) {", "Send(0, 0, 0, 0, 0);", "DriveStick("}) && has(tank, "crewrun::Quiet(w) || tankseat::Quiet(") &&
               order(tank, {"void Release(", "crewrun::Release(pads);"}));
    Report("o2", "input.cpp: the drone's stick before the tank's, its use key before the mappings, the held fire after every rule of the fire, the held turn after the stick's read",
           order(in, {"void TankSticks(", "if (crewrun::DroneSticks(right.x, right.y))", "tankrun::Sticks(left.x, left.y, right.x, right.y, keys, want);"}) &&
               order(in, {"tankrun::Press(in, &TankKey);", "crewrun::Controls(", "down = FireButton(m, down,", "&& crewrun::FireHeld())", "if (seated && m.action != &g_fire"}) &&
               order(in, {"g_stickTurn = jet != jetseat::Kind::kNone ? 0.0f : stanceQuiet ? rightStick.x : stickzone::Turn(rightStick.x, rightStick.y);", "if (crewrun::TurnHeld())\n        g_stickTurn = 0.0f;"}));
    Report("o3", "podrun.cpp: the screen in the drone's seat too; mountseat.cpp: each frame after the tank's; skin.cpp: the words before the tank's, in force with them",
           has(pod, "mountseat::Jet() == jetseat::Kind::kPod || crewrun::Drone()") && has(pod, "fullcamrun::Frame(PodSeat(), crewrun::Drone(), perEye);") && has(pod, "pod = PodSeat() && !full;") && has(pod, "if (!views || !mainCamera || !PodSeat())") &&
               order(seat, {"tankrun::Frame(read, s.controllable, now, &JetTransform);", "crewrun::Frame(read, s.sid, s.controllable,"}) &&
               has(skin, "crewrun::Word(line) || tankrun::ReadWord(line)") && order(skin, {"crewrun::WordsRead();", "tankrun::ReadEnd();", "crewrun::WordsRead();"}));
}

}  // namespace

int main() {
    Told();
    WordsTaken();
    QuietLists();
    UseKey();
    Camera();
    Changes();
    LoadsAndDeaths();
    Scenes();
    Screen();
    Unknown();
    LookAfter();
    Hooks();
    std::printf("%d checks, %d failed\n", g_counted, g_failed);
    return g_failed;
}
