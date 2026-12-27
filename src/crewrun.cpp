#include "crewrun.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

#include "input.h"
#include "jetseat.h"
#include "log.h"
#include "pad.h"
#include "fullcamrun.h"
#include "podrun.h"

namespace crewrun {

std::atomic<int> g_seat{0};
std::atomic<bool> g_waits{false};

}  // namespace crewrun

namespace {

using namespace crewseats;

// The words: taken a line at a time by the reader, in force once the file is read. All here on the render thread, as the reader runs.
Words g_reading, g_words;
bool g_saidWords = false;

tankseat::Kind g_tank = tankseat::Kind::kNone;  // tankrun's kind this frame
tankseat::Hold g_insideHold, g_droneHold;
Gate g_gate;
Strangers g_strangers;
int g_strangersSaid = 0;
constexpr int kMostStrangers = 40;  // lines a run

HeldOver g_heldOver;
UseTaps g_use;
Look g_look;
// (Quiet is asked on any thread.)
std::atomic<bool> g_between{false}, g_leftHeld{false}, g_rightHeld{false}, g_fireHeld{false};

// tanklog's second.
double g_saidAt = 0.0;
int g_presses = 0, g_sentX = 0, g_sentY = 0;

void SayHeld(const HeldOver& was, const HeldOver& is) {
    if (!is.Any() && was.Any())
        Log("Seats: on foot: what was held since the seat is let go, all of it the player's again");
}

}  // namespace

namespace crewrun {

tankseat::Kind Tank(tankseat::Kind driver, const mountgun::SeatRead& read, bool known, double now) {
    const tankseat::Kind inside = HoldInside(g_insideHold, TellInside(read, g_words.quiet), known, now);
    return g_tank = driver != tankseat::Kind::kNone ? driver : inside;
}

void Frame(const mountgun::SeatRead& read, const char* sid, uint32_t vehicle, bool elsewhere, double now) {
    if (g_gate.seat == Seat::kNone && !read.vehicle && !g_gate.left) {  // (on foot: nothing else to do)
        StrangerStep(g_strangers, read, vehicle, false, now);
        return;
    }
    const bool known = jetseat::Known(read);
    const bool drone = tankseat::HoldStep(g_droneHold, TellDrone(read, g_words.drone) ? tankseat::Kind::kDriver : tankseat::Kind::kNone, known, now) !=
                       tankseat::Kind::kNone;
    GateIn in;
    in.seat = SeatOf(g_tank, drone);
    in.scene = input::InCutscene();
    in.screen = podrun::Busy();
    in.now = now;
    const GateOut o = GateStep(g_gate, in);
    const bool between = Between(g_gate, in.scene, now);
    if (g_gate.left && !between)
        g_gate.left = false;
    g_between.store(between, std::memory_order_relaxed);
    g_waits.store(o.waits, std::memory_order_relaxed);
    g_seat.store(static_cast<int>(in.seat), std::memory_order_release);
    if (o.changed) {
        const char* name = read.name ? read.name : "(not read)";
        if (o.from == Seat::kDrone) {
            pad::SetLook(0, 0);  // (at rest at once; the pad's right stick its own again 0.25 s on)
            Log("Seats: the player left the drone's seat (%.1f s in it, the use key pressed %d times for him): both eyes back as its screen goes", o.sat, g_presses);
        }
        g_use = UseTaps{};
        g_look = Look{};
        g_presses = g_sentX = g_sentY = 0;
        g_saidAt = now;
        if (in.seat == Seat::kDrone)
            Log("Seats: the player looks through the drone (entry %d of \"%s\" at %08X, he %s%s): %s; the right stick turns its camera, the right trigger or either "
                "grip presses the use key (again every %.2f s while it's held, %d times more at most), the use button does as ever; nothing else does anything, the "
                "zoom is the level's (weapon.txt droneseat 0: as before)",
                read.entry, name, vehicle, read.controls ? "controls it" : "keeps his own soldier",
                DroneAsExpected(read) ? "" : "; expected: entry 1 of dummy_uav_Mesh, controlled: please send this line",
                fullcamrun::WordOn() ? "its camera all round the player at life size (weapon.txt podfull 1), the left trigger its view over the whole view" : podrun::WordOn() ? "its one view on the flat screen in the room, as the jet's pod" : "its picture as before (weapon.txt podscreen 0)", kAgain, kMostAgain);
        else if (in.seat == Seat::kInside)
            Log("Seats: the player sits inside the tank's turret (entry %d of \"%s\" at %08X, he %s): the hands, the holsters and the weapons' keys rest, nothing "
                "fires, the use button does as ever; the picture level and turned by the head, the screen's dark frame and lamps hidden (weapon.txt quietseat 0: "
                "as before)",
                read.entry, name, vehicle, read.controls ? "controls it" : "keeps his own soldier");
        if (in.seat != Seat::kNone && o.from != Seat::kNone)
            Log("Seats: moved from %s to %s: a trigger, a grip or a stick held through it does nothing till it's let go", SeatName(o.from), SeatName(in.seat));
    }
    if (o.sceneBegan)
        Log("Seats: a scripted scene plays in %s: its controls wait for its end", SeatName(in.seat));
    if (o.sceneOver)
        Log("Seats: the scene in %s is over (%.1f s): its controls the player's again, what's held now once it's let go", SeatName(in.seat), o.played);

    const bool handled = elsewhere || TellDrone(read, true) || TellInside(read, true) || RoofGun(read) || tankseat::Tell(read, true) != tankseat::Kind::kNone ||
                         jetseat::Tell(read, true) != jetseat::Kind::kNone;
    const Stranger stranger = StrangerStep(g_strangers, read, vehicle, handled, now);
    if (stranger != Stranger::kNo && g_strangersSaid < kMostStrangers) {
        ++g_strangersSaid;
        Log("Seats: a seat the mod has no rules for: entry %d of \"%s\" (NameSid \"%s\", vehicle %08X), the player controls it: it plays as the game has it. For a "
            "player's report: send this line",
            read.entry, stranger == Stranger::kNamed ? read.name : "a mesh not read", sid && *sid ? sid : "", vehicle);
    }

    if (g_words.log && in.seat != Seat::kNone && now - g_saidAt >= 1.0) {
        g_saidAt = now;
        Log("Seats: %s, %.1f s | controls %s%s | the drone's stick into the pad %d %d, the use key pressed %d times", SeatName(in.seat), now - g_gate.since,
            o.waits ? "waiting" : "live", g_gate.scene ? " (a scene)" : "", g_sentX, g_sentY, g_presses);
    }
}

bool Quiet(mountgun::What w) {
    return crewseats::Quiet(SeatNow(), g_between.load(std::memory_order_relaxed), g_leftHeld.load(std::memory_order_relaxed),
                            g_rightHeld.load(std::memory_order_relaxed), w);
}

bool Listens() { return SeatNow() != crewseats::Seat::kNone || g_heldOver.Any(); }

void Controls(double now, float rightTrigger, float leftTrigger, float leftGrip, float rightGrip, float leftX, float leftY, float rightX, float rightY) {
    const bool seated = SeatNow() != crewseats::Seat::kNone;
    const HeldOver was = g_heldOver;
    HeldStep(g_heldOver, seated, rightTrigger, leftTrigger, std::sqrt(leftX * leftX + leftY * leftY), std::sqrt(rightX * rightX + rightY * rightY));
    if (!seated)
        SayHeld(was, g_heldOver);
    g_fireHeld.store(!seated && (g_heldOver.on[kRightTrigger] || g_heldOver.on[kLeftTrigger]), std::memory_order_relaxed);
    g_leftHeld.store(!seated && g_heldOver.on[kLeftStick], std::memory_order_relaxed);
    g_rightHeld.store(!seated && g_heldOver.on[kRightStick], std::memory_order_relaxed);
    if (Drone()) {
        fullcamrun::DroneTrigger(leftTrigger > 0.5f);  // (weapon.txt podfull: its view over the whole view, and back)
        if (UseStep(g_use, g_waits.load(std::memory_order_relaxed), rightTrigger, leftGrip, rightGrip, now) &&
            input::TapInteract("the drone's seat (the right trigger or a grip)")) {
            Pressed(g_use, now);
            ++g_presses;
        }
    }
}

bool DroneSticks(float rightX, float rightY) {
    if (!Drone())
        return false;
    short x = 0, y = 0;
    if (LookStep(g_look, g_waits.load(std::memory_order_relaxed), rightX, rightY))
        DroneStick(rightX, rightY, x, y);
    if (fullcamrun::On() && (x || y))
        fullcamrun::DroneStick(rightX, rightY, x, y);
    g_sentX = x, g_sentY = y;
    pad::SetLook(x, y);
    return true;
}

bool FireHeld() { return g_fireHeld.load(std::memory_order_relaxed); }
bool TurnHeld() { return g_rightHeld.load(std::memory_order_relaxed); }

void Release(bool sticks) {
    g_use = UseTaps{};
    if (sticks)
        g_look = Look{};
}

bool Word(const char* line) { return ReadWord(line, g_reading); }

void WordsRead() {
    const Words was = g_words;
    g_words = g_reading;
    g_reading = Words{};
    if (g_saidWords ? was.drone == g_words.drone && was.quiet == g_words.quiet : g_words.drone && g_words.quiet) {
        g_saidWords = true;  // (as by default, or as before: nothing to say)
        return;
    }
    g_saidWords = true;
    Log("Seats: Thunder Run's drone %s (weapon.txt droneseat %d); the seat inside Fear No Evil's turret %s (quietseat %d)",
        g_words.drone ? "on the flat screen, by the right stick" : "as before", g_words.drone, g_words.quiet ? "quiet" : "as before", g_words.quiet);
}

}  // namespace crewrun
